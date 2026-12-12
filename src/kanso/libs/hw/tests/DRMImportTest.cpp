#include "DRMDevice.h"

#include <cerrno>
#include <cstring>

#include <fcntl.h>
#include <unistd.h>

#include <drm_fourcc.h>
#include <xf86drm.h>
#include <xf86drmMode.h>

#include <gtest/gtest.h>

// Opens the primary node, imports a dumb buffer through a dma-buf, and
// releases it. It does not call SetMaster, SetCrtc, or PageFlip. Show and
// Hide must fail with -EPERM before any ioctl that could change the CRTC.

namespace {

const char* kCard = "/dev/dri/card0";
const int kSlots = 4;

struct CrtcSnap {
	uint32_t id;
	uint32_t fb;
	uint32_t x;
	uint32_t y;
	uint32_t clock;
	uint16_t hdisplay;
	uint16_t vdisplay;
	int valid;
};

struct Exporter {
	int fd;
	Exporter() : fd(-1) {}
	~Exporter() {
		if (fd >= 0)
			close(fd);
	}
	Exporter(const Exporter&) = delete;
	Exporter& operator=(const Exporter&) = delete;
};

struct Dumb {
	int fd;
	uint32_t handle;
	uint32_t pitch;
	uint32_t width;
	uint32_t height;
	int prime;
	Dumb()
		: fd(-1), handle(0), pitch(0), width(0), height(0), prime(-1) {}
	~Dumb() {
		if (prime >= 0)
			close(prime);
		if (fd >= 0 && handle != 0)
			drmModeDestroyDumbBuffer(fd, handle);
	}
	Dumb(const Dumb&) = delete;
	Dumb& operator=(const Dumb&) = delete;
};

int ReadCrtcs(int fd, CrtcSnap* out, int cap, int* count) {
	*count = 0;
	drmModeRes* res = drmModeGetResources(fd);
	if (res == nullptr)
		return -errno;
	int n = 0;
	for (int i = 0; i < res->count_crtcs && n < cap; i++) {
		drmModeCrtc* crtc = drmModeGetCrtc(fd, res->crtcs[i]);
		if (crtc == nullptr)
			continue;
		out[n].id = crtc->crtc_id;
		out[n].fb = crtc->buffer_id;
		out[n].x = crtc->x;
		out[n].y = crtc->y;
		out[n].clock = crtc->mode.clock;
		out[n].hdisplay = crtc->mode.hdisplay;
		out[n].vdisplay = crtc->mode.vdisplay;
		out[n].valid = crtc->mode_valid ? 1 : 0;
		n++;
		drmModeFreeCrtc(crtc);
	}
	drmModeFreeResources(res);
	*count = n;
	return 0;
}

bool SameCrtcs(const CrtcSnap* a, int aCount, const CrtcSnap* b, int bCount) {
	if (aCount != bCount)
		return false;
	for (int i = 0; i < aCount; i++) {
		if (a[i].id != b[i].id || a[i].fb != b[i].fb || a[i].x != b[i].x
			|| a[i].y != b[i].y || a[i].clock != b[i].clock
			|| a[i].hdisplay != b[i].hdisplay || a[i].vdisplay != b[i].vdisplay
			|| a[i].valid != b[i].valid)
			return false;
	}
	return true;
}

bool NativeSize(const CrtcSnap* snaps, int count, uint32_t* width,
	uint32_t* height) {
	for (int i = 0; i < count; i++) {
		if (snaps[i].valid && snaps[i].hdisplay != 0 && snaps[i].vdisplay != 0) {
			*width = snaps[i].hdisplay;
			*height = snaps[i].vdisplay;
			return true;
		}
	}
	return false;
}

// simpledrm accepts a framebuffer only at the firmware mode size, and it
// does not list ARGB8888. A dumb buffer of any other size fails AddFB2
// before a page flip is involved.
bool PlaneHasFormat(int fd, uint32_t format) {
	drmModePlaneRes* planes = drmModeGetPlaneResources(fd);
	if (planes == nullptr)
		return false;
	bool found = false;
	for (uint32_t i = 0; i < planes->count_planes && !found; i++) {
		drmModePlane* plane = drmModeGetPlane(fd, planes->planes[i]);
		if (plane == nullptr)
			continue;
		for (uint32_t f = 0; f < plane->count_formats; f++) {
			if (plane->formats[f] == format)
				found = true;
		}
		drmModeFreePlane(plane);
	}
	drmModeFreePlaneResources(planes);
	return found;
}

int MakeDumb(int fd, uint32_t width, uint32_t height, Dumb* out) {
	uint32_t handle = 0;
	uint32_t pitch = 0;
	uint64_t size = 0;
	int rc = drmModeCreateDumbBuffer(fd, width, height, 32, 0, &handle,
		&pitch, &size);
	if (rc != 0)
		return rc < 0 ? rc : -errno;
	int prime = -1;
	rc = drmPrimeHandleToFD(fd, handle, DRM_CLOEXEC | DRM_RDWR, &prime);
	if (rc != 0) {
		drmModeDestroyDumbBuffer(fd, handle);
		return rc < 0 ? rc : -errno;
	}
	out->fd = fd;
	out->handle = handle;
	out->pitch = pitch;
	out->width = width;
	out->height = height;
	out->prime = prime;
	return 0;
}

}  // namespace

TEST(DRMImport, RoundTripDoesNotModeset) {
	kanso::DRMDevice dev;
	int rc = dev.Open(kCard);
	if (rc != 0)
		GTEST_SKIP() << "open " << kCard << ": " << std::strerror(-rc);
	if (drmIsMaster(dev.Fd()) != 0) {
		dev.Close();
		GTEST_SKIP() << kCard << " opened as master";
	}

	Exporter exp;
	exp.fd = open(kCard, O_RDWR | O_CLOEXEC);
	if (exp.fd < 0)
		GTEST_SKIP() << "export open: " << std::strerror(errno);

	CrtcSnap before[16];
	CrtcSnap after[16];
	int beforeCount = 0;
	int afterCount = 0;
	rc = ReadCrtcs(dev.Fd(), before, 16, &beforeCount);
	if (rc != 0)
		GTEST_SKIP() << "read crtcs: " << std::strerror(-rc);
	uint32_t width = 0;
	uint32_t height = 0;
	if (!NativeSize(before, beforeCount, &width, &height))
		GTEST_SKIP() << "no active mode to size the buffer";

	Dumb buf;
	rc = MakeDumb(exp.fd, width, height, &buf);
	if (rc != 0)
		GTEST_SKIP() << dev.Driver() << " dumb/prime: " << std::strerror(-rc);
	ASSERT_GE(buf.pitch, buf.width * 4u);

	uint32_t fb = 1;
	rc = dev.ImportScanout(buf.prime, buf.width, buf.height, buf.width * 4u - 1,
		0, &fb);
	EXPECT_EQ(rc, -EINVAL);
	EXPECT_EQ(fb, 1u);

	rc = dev.ImportScanout(buf.prime, buf.width, buf.height, buf.pitch,
		DRM_FORMAT_RGB565, &fb);
	EXPECT_EQ(rc, -EINVAL);

	rc = dev.ImportScanout(buf.prime, buf.width, buf.height, buf.pitch, 0,
		nullptr);
	EXPECT_EQ(rc, -EINVAL);

	rc = dev.ImportScanout(buf.prime, buf.width, buf.height, buf.pitch, 0, &fb);
	ASSERT_EQ(rc, 0) << dev.Driver() << " " << std::strerror(-rc);
	EXPECT_NE(fb, 0u);
	EXPECT_FALSE(dev.ScanningImported());

	uint32_t again = 0;
	rc = dev.ImportScanout(buf.prime, buf.width, buf.height, buf.pitch,
		DRM_FORMAT_XRGB8888, &again);
	EXPECT_EQ(rc, -EEXIST);
	EXPECT_EQ(again, 0u);

	// Not master. These return before a page flip.
	EXPECT_EQ(dev.ShowScanout(fb), -EPERM);
	EXPECT_EQ(dev.HideScanout(), -EPERM);
	EXPECT_FALSE(dev.ScanningImported());
	EXPECT_EQ(drmIsMaster(dev.Fd()), 0);

	rc = ReadCrtcs(dev.Fd(), after, 16, &afterCount);
	ASSERT_EQ(rc, 0);
	EXPECT_TRUE(SameCrtcs(before, beforeCount, after, afterCount));

	EXPECT_EQ(dev.ReleaseScanout(0), -ENOENT);
	EXPECT_EQ(dev.ReleaseScanout(fb), 0);
	EXPECT_EQ(dev.ReleaseScanout(fb), -ENOENT);

	if (PlaneHasFormat(dev.Fd(), DRM_FORMAT_ARGB8888)) {
		rc = dev.ImportScanout(buf.prime, buf.width, buf.height, buf.pitch,
			DRM_FORMAT_ARGB8888, &fb);
		ASSERT_EQ(rc, 0) << dev.Driver() << " argb " << std::strerror(-rc);
		EXPECT_EQ(dev.ReleaseScanout(fb), 0);
	}

	Dumb extra[kSlots];
	uint32_t ids[kSlots];
	for (int i = 0; i < kSlots; i++) {
		rc = MakeDumb(exp.fd, width, height, &extra[i]);
		ASSERT_EQ(rc, 0) << std::strerror(-rc);
		ids[i] = 0;
		rc = dev.ImportScanout(extra[i].prime, extra[i].width, extra[i].height,
			extra[i].pitch, 0, &ids[i]);
		ASSERT_EQ(rc, 0) << "slot " << i << " " << std::strerror(-rc);
	}
	uint32_t full = 0;
	rc = dev.ImportScanout(buf.prime, buf.width, buf.height, buf.pitch, 0,
		&full);
	EXPECT_EQ(rc, -ENOSPC);

	EXPECT_EQ(dev.ReleaseScanout(ids[0]), 0);
	rc = dev.ImportScanout(buf.prime, buf.width, buf.height, buf.pitch, 0,
		&full);
	ASSERT_EQ(rc, 0);
	EXPECT_EQ(dev.ReleaseScanout(full), 0);
	for (int i = 1; i < kSlots; i++)
		EXPECT_EQ(dev.ReleaseScanout(ids[i]), 0);

	rc = ReadCrtcs(dev.Fd(), after, 16, &afterCount);
	ASSERT_EQ(rc, 0);
	EXPECT_TRUE(SameCrtcs(before, beforeCount, after, afterCount));
	EXPECT_EQ(drmIsMaster(dev.Fd()), 0);
}

TEST(DRMImport, CloseDropsImport) {
	kanso::DRMDevice dev;
	int rc = dev.Open(kCard);
	if (rc != 0)
		GTEST_SKIP() << "open " << kCard << ": " << std::strerror(-rc);
	if (drmIsMaster(dev.Fd()) != 0) {
		dev.Close();
		GTEST_SKIP() << kCard << " opened as master";
	}

	Exporter exp;
	exp.fd = open(kCard, O_RDWR | O_CLOEXEC);
	if (exp.fd < 0)
		GTEST_SKIP() << "export open: " << std::strerror(errno);

	CrtcSnap before[16];
	CrtcSnap after[16];
	int beforeCount = 0;
	int afterCount = 0;
	rc = ReadCrtcs(dev.Fd(), before, 16, &beforeCount);
	if (rc != 0)
		GTEST_SKIP() << "read crtcs: " << std::strerror(-rc);
	uint32_t width = 0;
	uint32_t height = 0;
	if (!NativeSize(before, beforeCount, &width, &height))
		GTEST_SKIP() << "no active mode to size the buffer";

	Dumb buf;
	rc = MakeDumb(exp.fd, width, height, &buf);
	if (rc != 0)
		GTEST_SKIP() << "dumb/prime: " << std::strerror(-rc);

	uint32_t fb = 0;
	rc = dev.ImportScanout(buf.prime, buf.width, buf.height, buf.pitch, 0, &fb);
	ASSERT_EQ(rc, 0) << std::strerror(-rc);
	dev.Close();
	EXPECT_EQ(dev.ImportScanout(buf.prime, buf.width, buf.height, buf.pitch, 0,
		&fb), -EBADF);

	rc = ReadCrtcs(exp.fd, after, 16, &afterCount);
	ASSERT_EQ(rc, 0);
	EXPECT_TRUE(SameCrtcs(before, beforeCount, after, afterCount));
}
