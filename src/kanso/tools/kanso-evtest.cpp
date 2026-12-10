// List evdev nodes and print InputEvents as they arrive.
// --grab is opt-in and releases itself after 10 seconds.
// Do not pass --grab on a machine you are using: it locks the keyboard.

#include "FBDevice.h"
#include "InputManager.h"

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstring>

#include <sys/epoll.h>
#include <unistd.h>

namespace {

volatile sig_atomic_t g_stop = 0;

void OnStop(int) {
	g_stop = 1;
}

void Usage() {
	fprintf(stderr,
		"usage: kanso-evtest [--grab]\n"
		"  --grab   EVIOCGRAB every device, forced release after 10s\n");
}

const char* ErrName(int rc) {
	if (rc < 0)
		return strerror(-rc);
	return strerror(0);
}

const char* TypeName(kanso::InputEvent::Type type) {
	switch (type) {
		case kanso::InputEvent::KeyDown:
			return "KeyDown";
		case kanso::InputEvent::KeyUp:
			return "KeyUp";
		case kanso::InputEvent::MouseMove:
			return "MouseMove";
		case kanso::InputEvent::MouseAbs:
			return "MouseAbs";
		case kanso::InputEvent::MouseButton:
			return "MouseButton";
		case kanso::InputEvent::Wheel:
			return "Wheel";
	}
	return "?";
}

void OnEvent(const kanso::InputEvent& ev, void*) {
	printf("%s t=%llu kanso=0x%04x mod=0x%08x dx=%d dy=%d abs=%.1f,%.1f btn=0x%x wheel=%.3f,%.3f\n",
		TypeName(ev.type),
		(unsigned long long)ev.timeUs,
		ev.kansoKey,
		ev.modifiers,
		ev.dx,
		ev.dy,
		ev.absX,
		ev.absY,
		ev.buttons,
		ev.wheelX,
		ev.wheelY);
	fflush(stdout);
}

void InstallStopSignals() {
	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sigemptyset(&sa.sa_mask);
	sa.sa_handler = OnStop;
	sigaction(SIGINT, &sa, nullptr);
	sigaction(SIGTERM, &sa, nullptr);
	sigaction(SIGALRM, &sa, nullptr);
}

}  // namespace

int main(int argc, char** argv) {
	bool grab = false;
	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--grab") == 0)
			grab = true;
		else if (strcmp(argv[i], "--help") == 0) {
			Usage();
			return 0;
		} else {
			Usage();
			return 2;
		}
	}

	kanso::InputManager input;
	int rc = input.Open("/dev/input");
	if (rc != 0) {
		fprintf(stderr, "kanso-evtest: /dev/input: %s\n", ErrName(rc));
		if (rc == -EACCES)
			fprintf(stderr, "kanso-evtest: access denied. Not using sudo.\n");
		return 1;
	}
	if (input.DeviceCount() == 0 && input.DeniedCount() > 0) {
		fprintf(stderr,
			"kanso-evtest: access denied to %d event device(s). "
			"The user must be in the input group. Not using sudo.\n",
			input.DeniedCount());
		return 1;
	}

	kanso::FbMode mode;
	int screenW = 1920;
	int screenH = 1080;
	if (kanso::QueryFramebuffer("/dev/fb0", &mode) == 0
		&& mode.width > 0 && mode.height > 0) {
		screenW = mode.width;
		screenH = mode.height;
	}
	input.SetScreen(screenW, screenH);

	printf("screen: %dx%d\n", screenW, screenH);
	printf("devices: %d denied: %d\n", input.DeviceCount(), input.DeniedCount());
	for (int i = 0; i < input.DeviceCount(); i++) {
		const kanso::EvdevDevice* dev = input.DeviceAt(i);
		if (dev == nullptr)
			continue;
		printf("%s  %s  bus=%04x vendor=%04x product=%04x  \"%s\"  mt=%d\n",
			dev->Path(),
			kanso::DeviceKindName(dev->Kind()),
			dev->Bus(),
			dev->Vendor(),
			dev->Product(),
			dev->Name(),
			dev->HasMultitouch() ? 1 : 0);
	}
	fflush(stdout);

	InstallStopSignals();
	if (grab) {
		rc = input.GrabAll(true);
		if (rc != 0) {
			input.GrabAll(false);
			fprintf(stderr, "kanso-evtest: grab: %s\n", ErrName(rc));
			return 1;
		}
		alarm(10);
		fprintf(stderr, "kanso-evtest: grabbed, auto-release in 10s\n");
	}

	while (!g_stop) {
		epoll_event ee;
		memset(&ee, 0, sizeof(ee));
		int n = epoll_wait(input.Fd(), &ee, 1, 500);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			fprintf(stderr, "kanso-evtest: epoll: %s\n", strerror(errno));
			break;
		}
		if (n > 0) {
			rc = input.Dispatch(&OnEvent, nullptr);
			if (rc != 0) {
				fprintf(stderr, "kanso-evtest: dispatch: %s\n", ErrName(rc));
				break;
			}
		}
	}
	if (grab)
		input.GrabAll(false);
	return 0;
}
