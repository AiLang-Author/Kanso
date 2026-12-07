#include "FBDevice.h"

#include <cerrno>
#include <cstdlib>
#include <cstring>

#include <fcntl.h>
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

namespace renku {
namespace {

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

	fb_var_screeninfo want = var;
	want.bits_per_pixel = 32;
	want.red.offset = 16;
	want.red.length = 8;
	want.red.msb_right = 0;
	want.green.offset = 8;
	want.green.length = 8;
	want.green.msb_right = 0;
	want.blue.offset = 0;
	want.blue.length = 8;
	want.blue.msb_right = 0;
	want.transp.offset = 24;
	want.transp.length = 8;
	want.transp.msb_right = 0;
	want.activate = FB_ACTIVATE_NOW;
	if (ioctl(fd_, FBIOPUT_VSCREENINFO, &want) == 0) {
		if (ioctl(fd_, FBIOGET_VSCREENINFO, &var) < 0
			|| ioctl(fd_, FBIOGET_FSCREENINFO, &fix) < 0) {
			int err = -errno;
			Close();
			return err;
		}
	} else if (ioctl(fd_, FBIOGET_VSCREENINFO, &var) < 0
		|| ioctl(fd_, FBIOGET_FSCREENINFO, &fix) < 0) {
		int err = -errno;
		Close();
		return err;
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
