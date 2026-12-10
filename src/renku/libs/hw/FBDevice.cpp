#include "FBDevice.h"
#include "FramebufferPick.h"

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <fcntl.h>
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

namespace renku {
namespace {

void Paint32(fb_var_screeninfo* v) {
	v->bits_per_pixel = 32;
	v->red.offset = 16;
	v->red.length = 8;
	v->red.msb_right = 0;
	v->green.offset = 8;
	v->green.length = 8;
	v->green.msb_right = 0;
	v->blue.offset = 0;
	v->blue.length = 8;
	v->blue.msb_right = 0;
	v->transp.offset = 24;
	v->transp.length = 8;
	v->transp.msb_right = 0;
	v->activate = FB_ACTIVATE_NOW;
}

void Paint16(fb_var_screeninfo* v) {
	v->bits_per_pixel = 16;
	v->red.offset = 11;
	v->red.length = 5;
	v->red.msb_right = 0;
	v->green.offset = 5;
	v->green.length = 6;
	v->green.msb_right = 0;
	v->blue.offset = 0;
	v->blue.length = 5;
	v->blue.msb_right = 0;
	v->transp.offset = 0;
	v->transp.length = 0;
	v->transp.msb_right = 0;
	v->activate = FB_ACTIVATE_NOW;
}

void SetSize(fb_var_screeninfo* v, int width, int height) {
	v->xres = (uint32_t)width;
	v->yres = (uint32_t)height;
	v->xres_virtual = (uint32_t)width;
	v->yres_virtual = (uint32_t)height;
	v->activate = FB_ACTIVATE_NOW;
}

int CommitMode(int fd, fb_var_screeninfo* want, fb_var_screeninfo* got,
	fb_fix_screeninfo* fix) {
	if (ioctl(fd, FBIOPUT_VSCREENINFO, want) != 0)
		return -1;
	if (ioctl(fd, FBIOGET_VSCREENINFO, got) != 0)
		return -1;
	if (ioctl(fd, FBIOGET_FSCREENINFO, fix) != 0)
		return -1;
	return 0;
}

int FbIndex(const char* path, unsigned* index) {
	static const char prefix[] = "/dev/fb";
	if (path == nullptr || std::strncmp(path, prefix, sizeof(prefix) - 1) != 0)
		return -1;
	const char* p = path + sizeof(prefix) - 1;
	if (*p < '0' || *p > '9')
		return -1;
	unsigned value = 0;
	for (; *p >= '0' && *p <= '9'; p++) {
		value = value * 10u + (unsigned)(*p - '0');
	}
	if (*p != '\0')
		return -1;
	*index = value;
	return 0;
}

int ReadGraphicsEdid(const char* fbPath, unsigned char* buf, size_t cap) {
	unsigned index = 0;
	if (FbIndex(fbPath, &index) != 0)
		return 0;
	static const char* fmts[] = {
		"/sys/class/graphics/fb%u/device/edid",
		"/sys/class/graphics/fb%u/edid",
		nullptr
	};
	char path[128];
	for (int i = 0; fmts[i] != nullptr; i++) {
		std::snprintf(path, sizeof(path), fmts[i], index);
		int fd = ::open(path, O_RDONLY | O_CLOEXEC);
		if (fd < 0)
			continue;
		ssize_t n = ::read(fd, buf, cap);
		::close(fd);
		if (n > 0)
			return (int)n;
	}
	return 0;
}

int ChannelsEmpty(const fb_var_screeninfo& v) {
	return v.red.length == 0 && v.green.length == 0 && v.blue.length == 0;
}

void AdoptRgb332(fb_var_screeninfo* v) {
	v->red.offset = 5;
	v->red.length = 3;
	v->red.msb_right = 0;
	v->green.offset = 2;
	v->green.length = 3;
	v->green.msb_right = 0;
	v->blue.offset = 0;
	v->blue.length = 2;
	v->blue.msb_right = 0;
	v->transp.offset = 0;
	v->transp.length = 0;
	v->transp.msb_right = 0;
}

int Program332(int fd) {
	uint16_t red[256];
	uint16_t green[256];
	uint16_t blue[256];
	for (int i = 0; i < 256; i++) {
		red[i] = (uint16_t)((((i >> 5) & 7) * 65535) / 7);
		green[i] = (uint16_t)((((i >> 2) & 7) * 65535) / 7);
		blue[i] = (uint16_t)(((i & 3) * 65535) / 3);
	}
	fb_cmap cmap;
	std::memset(&cmap, 0, sizeof(cmap));
	cmap.start = 0;
	cmap.len = 256;
	cmap.red = red;
	cmap.green = green;
	cmap.blue = blue;
	if (ioctl(fd, FBIOPUTCMAP, &cmap) != 0)
		return -1;
	return 0;
}

bool TryModes(int fd, const fb_var_screeninfo& original, const fb_var_screeninfo& raised,
	bool didRaise, fb_var_screeninfo* got, fb_fix_screeninfo* fix) {
	fb_var_screeninfo want;
	if (didRaise) {
		want = raised;
		Paint32(&want);
		if (CommitMode(fd, &want, got, fix) == 0)
			return true;
		want = raised;
		Paint16(&want);
		if (CommitMode(fd, &want, got, fix) == 0)
			return true;
	}
	want = original;
	Paint32(&want);
	if (CommitMode(fd, &want, got, fix) == 0)
		return true;
	want = original;
	Paint16(&want);
	if (CommitMode(fd, &want, got, fix) == 0)
		return true;
	return false;
}

void FillFormat(NativePixelFormat* fmt, const fb_var_screeninfo& var) {
	fmt->bitsPerPixel = (int)var.bits_per_pixel;
	fmt->red.offset = var.red.offset;
	fmt->red.length = var.red.length;
	fmt->red.msbRight = var.red.msb_right;
	fmt->green.offset = var.green.offset;
	fmt->green.length = var.green.length;
	fmt->green.msbRight = var.green.msb_right;
	fmt->blue.offset = var.blue.offset;
	fmt->blue.length = var.blue.length;
	fmt->blue.msbRight = var.blue.msb_right;
	fmt->alpha.offset = var.transp.offset;
	fmt->alpha.length = var.transp.length;
	fmt->alpha.msbRight = var.transp.msb_right;
}

}  // namespace

int QueryFramebuffer(const char* path, FbMode* out) {
	if (path == nullptr || out == nullptr)
		return -EINVAL;
	int fd = ::open(path, O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return -errno;

	fb_fix_screeninfo fix;
	fb_var_screeninfo var;
	memset(&fix, 0, sizeof(fix));
	memset(&var, 0, sizeof(var));
	if (ioctl(fd, FBIOGET_FSCREENINFO, &fix) < 0) {
		int err = -errno;
		::close(fd);
		return err;
	}
	if (ioctl(fd, FBIOGET_VSCREENINFO, &var) < 0) {
		int err = -errno;
		::close(fd);
		return err;
	}
	::close(fd);

	memset(out, 0, sizeof(*out));
	out->width = (int)var.xres;
	out->height = (int)var.yres;
	out->bitsPerPixel = (int)var.bits_per_pixel;
	out->lineLength = (int)fix.line_length;
	out->xOffset = (int)var.xoffset;
	out->yOffset = (int)var.yoffset;
	out->redOffset = (int)var.red.offset;
	out->redLength = (int)var.red.length;
	out->greenOffset = (int)var.green.offset;
	out->greenLength = (int)var.green.length;
	out->blueOffset = (int)var.blue.offset;
	out->blueLength = (int)var.blue.length;
	out->transpOffset = (int)var.transp.offset;
	out->transpLength = (int)var.transp.length;
	memcpy(out->id, fix.id, 16);
	out->id[16] = '\0';
	return 0;
}

FBDevice::FBDevice()
	: fd_(-1),
	  map_(nullptr),
	  mapLen_(0),
	  back_(nullptr),
	  width_(0),
	  height_(0),
	  lineLength_(0),
	  backStride_(0),
	  xOffset_(0),
	  yOffset_(0),
	  bytesPerPixel_(0),
	  format_(),
	  modeChanged_(false),
	  ownMap_(false),
	  savedVar_(nullptr) {
	memset(&format_, 0, sizeof(format_));
}

FBDevice::~FBDevice() {
	Close();
}

void FBDevice::Close() {
	if (map_ != nullptr && ownMap_)
		munmap(map_, mapLen_);
	map_ = nullptr;
	mapLen_ = 0;
	ownMap_ = false;
	free(back_);
	back_ = nullptr;
	if (fd_ >= 0 && modeChanged_ && savedVar_ != nullptr)
		ioctl(fd_, FBIOPUT_VSCREENINFO, savedVar_);
	modeChanged_ = false;
	if (fd_ >= 0) {
		::close(fd_);
		fd_ = -1;
	}
	free(savedVar_);
	savedVar_ = nullptr;
	width_ = 0;
	height_ = 0;
	lineLength_ = 0;
	backStride_ = 0;
	bytesPerPixel_ = 0;
}

int FBDevice::Open(const char* path) {
	Close();
	if (path == nullptr || path[0] == '\0')
		return -EINVAL;

	int fd = ::open(path, O_RDWR | O_CLOEXEC);
	if (fd < 0)
		return -errno;
	fd_ = fd;

	fb_fix_screeninfo fix;
	fb_var_screeninfo var;
	memset(&fix, 0, sizeof(fix));
	memset(&var, 0, sizeof(var));
	if (ioctl(fd_, FBIOGET_FSCREENINFO, &fix) < 0
		|| ioctl(fd_, FBIOGET_VSCREENINFO, &var) < 0) {
		int err = -errno;
		Close();
		return err;
	}

	savedVar_ = malloc(sizeof(fb_var_screeninfo));
	if (savedVar_ == nullptr) {
		Close();
		return -ENOMEM;
	}
	memcpy(savedVar_, &var, sizeof(var));

	fb_var_screeninfo raised = var;
	bool didRaise = false;
	if (FramebufferModeIsFallback((int)var.xres, (int)var.yres)) {
		unsigned char edid[512];
		int n = ReadGraphicsEdid(path, edid, sizeof(edid));
		FramebufferMode mode;
		FramebufferPreferredMode(n > 0 ? edid : nullptr, (size_t)(n > 0 ? n : 0),
			&mode);
		if (mode.width != (int)var.xres || mode.height != (int)var.yres) {
			SetSize(&raised, mode.width, mode.height);
			didRaise = true;
		}
	}
	if (!TryModes(fd_, var, raised, didRaise, &var, &fix)) {
		if (ioctl(fd_, FBIOGET_VSCREENINFO, &var) < 0
			|| ioctl(fd_, FBIOGET_FSCREENINFO, &fix) < 0) {
			int err = -errno;
			Close();
			return err;
		}
	}
	if (var.bits_per_pixel == 8 && ChannelsEmpty(var)) {
		if (Program332(fd_) == 0)
			AdoptRgb332(&var);
	}

	modeChanged_ = memcmp(savedVar_, &var, sizeof(var)) != 0;
	FillFormat(&format_, var);
	width_ = (int)var.xres;
	height_ = (int)var.yres;
	lineLength_ = (int)fix.line_length;
	xOffset_ = (int)var.xoffset;
	yOffset_ = (int)var.yoffset;
	bytesPerPixel_ = renku::BytesPerPixel(format_);

	if (width_ <= 0 || height_ <= 0 || width_ > 16384 || height_ > 16384
		|| lineLength_ <= 0 || fix.smem_len == 0) {
		Close();
		return -EINVAL;
	}
	if (bytesPerPixel_ == 0) {
		Close();
		return -EOPNOTSUPP;
	}

	mapLen_ = fix.smem_len;
	map_ = mmap(nullptr, mapLen_, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, 0);
	if (map_ == MAP_FAILED) {
		map_ = nullptr;
		int err = -errno;
		Close();
		return err;
	}
	ownMap_ = true;

	backStride_ = width_ * 4;
	back_ = static_cast<uint32_t*>(calloc(1, (size_t)width_ * (size_t)height_ * 4u));
	if (back_ == nullptr) {
		Close();
		return -ENOMEM;
	}
	return 0;
}

int FBDevice::AttachMemory(void* front, size_t frontLen, int width, int height,
	const NativePixelFormat& format, int lineLength) {
	Close();
	if (front == nullptr || width <= 0 || height <= 0)
		return -EINVAL;
	int bpp = renku::BytesPerPixel(format);
	if (bpp == 0)
		return -EOPNOTSUPP;
	if (lineLength < width * bpp)
		return -EINVAL;
	if (frontLen < (size_t)lineLength * (size_t)height)
		return -EINVAL;

	format_ = format;
	width_ = width;
	height_ = height;
	lineLength_ = lineLength;
	bytesPerPixel_ = bpp;
	map_ = front;
	mapLen_ = frontLen;
	ownMap_ = false;
	backStride_ = width * 4;
	back_ = static_cast<uint32_t*>(calloc(1, (size_t)width * (size_t)height * 4u));
	if (back_ == nullptr) {
		Close();
		return -ENOMEM;
	}
	return 0;
}

int FBDevice::Flush(const Rect* rects, int count) {
	if (map_ == nullptr || back_ == nullptr)
		return -ENODEV;
	if (bytesPerPixel_ == 0)
		return -EOPNOTSUPP;
	if (height_ <= 0 || width_ <= 0)
		return -EINVAL;

	size_t origin = (size_t)yOffset_ * (size_t)lineLength_
		+ (size_t)xOffset_ * (size_t)bytesPerPixel_;
	size_t last = origin + (size_t)(height_ - 1) * (size_t)lineLength_
		+ (size_t)width_ * (size_t)bytesPerPixel_;
	if (origin >= mapLen_ || last > mapLen_)
		return -EINVAL;

	uint8_t* dst = static_cast<uint8_t*>(map_) + origin;
	return BlitRects(format_, back_, backStride_, dst, lineLength_, width_,
		height_, rects, count);
}

int FBDevice::WaitVSync() {
	if (fd_ < 0)
		return -ENODEV;
	__u32 crt = 0;
	if (ioctl(fd_, FBIO_WAITFORVSYNC, &crt) < 0)
		return -errno;
	return 0;
}

}  // namespace renku
