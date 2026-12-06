// Read-only mode query, or a console test pattern.
// On a machine that is already running a desktop, only --info is safe.
// KD_GRAPHICS plus writing /dev/fb0 can hang the display.

#include "ConsoleGuard.h"
#include "FBDevice.h"

#include <cerrno>
#include <cstdio>
#include <cstring>

#include <poll.h>
#include <unistd.h>

namespace {

void Usage() {
	fprintf(stderr,
		"usage: renku-fbtest [--info] [device]\n"
		"  --info   print the mode and exit without touching the console\n"
		"  device   framebuffer node (default /dev/fb0)\n");
}

const char* ErrName(int rc) {
	if (rc < 0)
		return strerror(-rc);
	return strerror(0);
}

void PrintMode(const char* path, const renku::FbMode& mode) {
	printf("device: %s\n", path);
	printf("id: %s\n", mode.id);
	printf("size: %dx%d\n", mode.width, mode.height);
	printf("bpp: %d\n", mode.bitsPerPixel);
	printf("stride: %d\n", mode.lineLength);
	printf("offset: %d,%d\n", mode.xOffset, mode.yOffset);
	printf("red: offset %d length %d\n", mode.redOffset, mode.redLength);
	printf("green: offset %d length %d\n", mode.greenOffset, mode.greenLength);
	printf("blue: offset %d length %d\n", mode.blueOffset, mode.blueLength);
	printf("transp: offset %d length %d\n", mode.transpOffset, mode.transpLength);
	fflush(stdout);
}

uint32_t Rgb(uint8_t r, uint8_t g, uint8_t b) {
	return 0xff000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

void Fill(renku::FBDevice& fb, int x, int y, int w, int h, uint32_t color) {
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

void DrawPattern(renku::FBDevice& fb) {
	const int w = fb.Width();
	const int h = fb.Height();
	Fill(fb, 0, 0, w, h, Rgb(0, 0, 0));

	const uint32_t bars[] = {
		Rgb(255, 0, 0),
		Rgb(0, 255, 0),
		Rgb(0, 0, 255),
		Rgb(255, 255, 255),
		Rgb(0, 0, 0),
		Rgb(0, 255, 255),
		Rgb(255, 0, 255),
		Rgb(255, 255, 0)
	};
	const int barBottom = h * 2 / 3;
	const int barW = w / 8;
	for (int i = 0; i < 8; i++) {
		int x = i * barW;
		int span = (i == 7) ? (w - x) : barW;
		Fill(fb, x, 0, span, barBottom, bars[i]);
	}
	for (int x = 0; x < w; x++) {
		uint8_t g = (uint8_t)((x * 255) / (w > 1 ? w - 1 : 1));
		Fill(fb, x, barBottom, 1, h - barBottom, Rgb(g, g, g));
	}
	Fill(fb, 0, 0, w, 1, Rgb(255, 255, 255));
	Fill(fb, 0, h - 1, w, 1, Rgb(255, 255, 255));
	Fill(fb, 0, 0, 1, h, Rgb(255, 255, 255));
	Fill(fb, w - 1, 0, 1, h, Rgb(255, 255, 255));
}

int RunInfo(const char* path) {
	renku::FbMode mode;
	int rc = renku::QueryFramebuffer(path, &mode);
	if (rc != 0) {
		fprintf(stderr, "renku-fbtest: %s: %s\n", path, ErrName(rc));
		if (rc == -EACCES)
			fprintf(stderr, "renku-fbtest: access denied. Not using sudo.\n");
		return 1;
	}
	PrintMode(path, mode);
	return 0;
}

int RunPattern(const char* path) {
	// FBDevice is declared first so the console returns to text before unmap.
	renku::FBDevice fb;
	renku::ConsoleGuard console;
	int rc = fb.Open(path);
	if (rc != 0) {
		fprintf(stderr, "renku-fbtest: %s: %s\n", path, ErrName(rc));
		return 1;
	}
	rc = console.Activate("/dev/tty0");
	if (rc != 0) {
		fprintf(stderr, "renku-fbtest: KD_GRAPHICS: %s\n", ErrName(rc));
		return 1;
	}
	DrawPattern(fb);
	rc = fb.Flush(nullptr, 0);
	if (rc != 0) {
		fprintf(stderr, "renku-fbtest: flush: %s\n", ErrName(rc));
		return 1;
	}
	fprintf(stderr, "renku-fbtest: pattern up, waiting for a key or 10s\n");
	pollfd pfd;
	pfd.fd = STDIN_FILENO;
	pfd.events = POLLIN;
	int pr = poll(&pfd, 1, 10000);
	if (pr > 0) {
		char buf[32];
		if (read(STDIN_FILENO, buf, sizeof(buf)) < 0)
			return 0;
	}
	return 0;
}

}  // namespace

int main(int argc, char** argv) {
	bool info = false;
	const char* path = "/dev/fb0";
	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--info") == 0)
			info = true;
		else if (strcmp(argv[i], "--help") == 0) {
			Usage();
			return 0;
		} else if (argv[i][0] == '-') {
			Usage();
			return 2;
		} else {
			path = argv[i];
		}
	}
	if (info)
		return RunInfo(path);
	return RunPattern(path);
}
