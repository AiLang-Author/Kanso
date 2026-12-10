// Cursor square plus colored blocks for Kanso key codes. Esc quits.
// Do not run this on a live desktop session. KD_GRAPHICS and writes to
// /dev/fb0 can hang the display. There is no font yet.

#include "ConsoleGuard.h"
#include "FBDevice.h"
#include "InputManager.h"

#include <cerrno>
#include <cstdio>
#include <cstring>

#include <sys/epoll.h>

namespace {

const int kCursor = 10;
const uint32_t kBg = 0xff1a1a1au;

const char* ErrName(int rc) {
	if (rc < 0)
		return strerror(-rc);
	return strerror(0);
}

uint32_t Rgb(uint8_t r, uint8_t g, uint8_t b) {
	return 0xff000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

void Fill(kanso::FBDevice& fb, int x, int y, int w, int h, uint32_t color) {
	if (x < 0) {
		w += x;
		x = 0;
	}
	if (y < 0) {
		h += y;
		y = 0;
	}
	if (x + w > fb.Width())
		w = fb.Width() - x;
	if (y + h > fb.Height())
		h = fb.Height() - y;
	if (w <= 0 || h <= 0)
		return;
	int stride = fb.BackBufferStride() / 4;
	uint32_t* px = fb.BackBuffer();
	for (int row = y; row < y + h; row++) {
		uint32_t* line = px + row * stride + x;
		for (int col = 0; col < w; col++)
			line[col] = color;
	}
}

struct Demo {
	kanso::FBDevice* fb;
	int x;
	int y;
	int keyN;
	bool quit;
	bool dirty;
	bool drawKey;
	uint32_t keyColor;
	int keyX;
	int keyY;
};

void OnEvent(const kanso::InputEvent& ev, void* user) {
	Demo* demo = static_cast<Demo*>(user);
	if (ev.type == kanso::InputEvent::KeyDown && ev.kansoKey == 0x01) {
		demo->quit = true;
		return;
	}
	if (ev.type == kanso::InputEvent::KeyDown) {
		demo->drawKey = true;
		demo->keyX = 8 + (demo->keyN % 48) * 12;
		demo->keyY = 8 + (demo->keyN / 48) * 12;
		demo->keyN++;
		uint32_t code = ev.kansoKey;
		demo->keyColor = Rgb((uint8_t)(code * 37), (uint8_t)(code * 17),
			(uint8_t)(255 - (code & 0xff)));
	}
	if (ev.type == kanso::InputEvent::MouseMove
		|| ev.type == kanso::InputEvent::MouseAbs
		|| ev.type == kanso::InputEvent::MouseButton
		|| ev.type == kanso::InputEvent::Wheel) {
		demo->x = (int)(ev.absX + 0.5f);
		demo->y = (int)(ev.absY + 0.5f);
		demo->dirty = true;
	}
}

kanso::Rect Square(int x, int y) {
	kanso::Rect r;
	r.left = x;
	r.top = y;
	r.right = x + kCursor;
	r.bottom = y + kCursor;
	return r;
}

}  // namespace

int main() {
	kanso::FBDevice fb;
	kanso::ConsoleGuard console;
	kanso::InputManager input;

	int rc = fb.Open("/dev/fb0");
	if (rc != 0) {
		fprintf(stderr, "kanso-hwdemo: /dev/fb0: %s\n", ErrName(rc));
		return 1;
	}
	rc = console.Activate("/dev/tty0");
	if (rc != 0) {
		fprintf(stderr, "kanso-hwdemo: KD_GRAPHICS: %s\n", ErrName(rc));
		return 1;
	}
	rc = input.Open("/dev/input");
	if (rc != 0) {
		fprintf(stderr, "kanso-hwdemo: /dev/input: %s\n", ErrName(rc));
		return 1;
	}
	input.SetScreen(fb.Width(), fb.Height());
	input.PlacePointer(fb.Width() / 2, fb.Height() / 2);

	Demo demo;
	memset(&demo, 0, sizeof(demo));
	demo.fb = &fb;
	demo.x = input.PointerX();
	demo.y = input.PointerY();
	Fill(fb, 0, 0, fb.Width(), fb.Height(), kBg);
	Fill(fb, demo.x, demo.y, kCursor, kCursor, Rgb(255, 255, 255));
	fb.Flush(nullptr, 0);

	int prevX = demo.x;
	int prevY = demo.y;
	while (!demo.quit) {
		epoll_event ee;
		memset(&ee, 0, sizeof(ee));
		int n = epoll_wait(input.Fd(), &ee, 1, 32);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (n > 0)
			input.Dispatch(&OnEvent, &demo);
		if (demo.quit)
			break;

		kanso::Rect rects[3];
		int count = 0;
		if (demo.dirty) {
			Fill(fb, prevX, prevY, kCursor, kCursor, kBg);
			rects[count++] = Square(prevX, prevY);
			Fill(fb, demo.x, demo.y, kCursor, kCursor, Rgb(255, 255, 255));
			rects[count++] = Square(demo.x, demo.y);
			prevX = demo.x;
			prevY = demo.y;
			demo.dirty = false;
		}
		if (demo.drawKey) {
			Fill(fb, demo.keyX, demo.keyY, kCursor, kCursor, demo.keyColor);
			kanso::Rect key = Square(demo.keyX, demo.keyY);
			rects[count++] = key;
			demo.drawKey = false;
		}
		if (count > 0) {
			fb.Flush(rects, count);
			fb.WaitVSync();
		}
	}
	return 0;
}
