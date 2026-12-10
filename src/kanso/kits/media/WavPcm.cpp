#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "WavPcm.h"

#include <errno.h>
#include <string.h>
#include <unistd.h>

#include <fcntl.h>

namespace kanso {
namespace media {

namespace {

constexpr size_t kHeaderBytes = 44;

void
put16(uint8_t* p, uint16_t value)
{
	p[0] = static_cast<uint8_t>(value);
	p[1] = static_cast<uint8_t>(value >> 8);
}

void
put32(uint8_t* p, uint32_t value)
{
	p[0] = static_cast<uint8_t>(value);
	p[1] = static_cast<uint8_t>(value >> 8);
	p[2] = static_cast<uint8_t>(value >> 16);
	p[3] = static_cast<uint8_t>(value >> 24);
}

uint16_t
get16(const uint8_t* p)
{
	return static_cast<uint16_t>(p[0] | (p[1] << 8));
}

uint32_t
get32(const uint8_t* p)
{
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16)
		| ((uint32_t)p[3] << 24);
}

status_t
write_all(int fd, const void* data, size_t size)
{
	const uint8_t* p = static_cast<const uint8_t*>(data);
	while (size > 0) {
		ssize_t wrote = ::write(fd, p, size);
		if (wrote < 0) {
			if (errno == EINTR)
				continue;
			return B_FROM_POSIX_ERROR(errno);
		}
		if (wrote == 0)
			return B_IO_ERROR;
		p += wrote;
		size -= static_cast<size_t>(wrote);
	}
	return B_OK;
}

status_t
read_all(int fd, void* data, size_t size)
{
	uint8_t* p = static_cast<uint8_t*>(data);
	while (size > 0) {
		ssize_t got = ::read(fd, p, size);
		if (got < 0) {
			if (errno == EINTR)
				continue;
			return B_FROM_POSIX_ERROR(errno);
		}
		if (got == 0)
			return B_IO_ERROR;
		p += got;
		size -= static_cast<size_t>(got);
	}
	return B_OK;
}

status_t
pwrite_all(int fd, const void* data, size_t size, off_t offset)
{
	const uint8_t* p = static_cast<const uint8_t*>(data);
	while (size > 0) {
		ssize_t wrote = ::pwrite(fd, p, size, offset);
		if (wrote < 0) {
			if (errno == EINTR)
				continue;
			return B_FROM_POSIX_ERROR(errno);
		}
		if (wrote == 0)
			return B_IO_ERROR;
		p += wrote;
		size -= static_cast<size_t>(wrote);
		offset += wrote;
	}
	return B_OK;
}

void
clear(WavPcm* out)
{
	out->fd = -1;
	out->rate = 0;
	out->channels = 0;
	out->frames = 0;
}

}  // namespace

status_t
wav_create(WavPcm* out, const char* path, uint32_t rate, uint32_t channels)
{
	if (out == nullptr || path == nullptr || rate == 0 || channels == 0
		|| channels > 65535
		|| static_cast<uint64_t>(rate) * channels * 2 > UINT32_MAX)
		return B_BAD_VALUE;
	clear(out);

	int fd = ::open(path, O_CREAT | O_TRUNC | O_RDWR | O_CLOEXEC, 0644);
	if (fd < 0)
		return B_FROM_POSIX_ERROR(errno);

	uint8_t header[kHeaderBytes];
	memset(header, 0, sizeof(header));
	memcpy(header + 0, "RIFF", 4);
	memcpy(header + 8, "WAVE", 4);
	memcpy(header + 12, "fmt ", 4);
	put32(header + 16, 16);
	put16(header + 20, 1);
	put16(header + 22, static_cast<uint16_t>(channels));
	put32(header + 24, rate);
	put32(header + 28, rate * channels * 2);
	put16(header + 32, static_cast<uint16_t>(channels * 2));
	put16(header + 34, 16);
	memcpy(header + 36, "data", 4);

	status_t error = write_all(fd, header, sizeof(header));
	if (error != B_OK) {
		::close(fd);
		return error;
	}
	out->fd = fd;
	out->rate = rate;
	out->channels = channels;
	return B_OK;
}

status_t
wav_write(WavPcm* out, const int16_t* frames, uint32_t frameCount)
{
	if (out == nullptr || out->fd < 0 || (frames == nullptr && frameCount > 0))
		return B_BAD_VALUE;
	if (frameCount == 0)
		return B_OK;

	uint64_t bytes = static_cast<uint64_t>(out->frames) * out->channels * 2;
	uint64_t more = static_cast<uint64_t>(frameCount) * out->channels * 2;
	if (bytes + more > UINT32_MAX)
		return B_BAD_VALUE;

	status_t error = write_all(out->fd, frames, static_cast<size_t>(more));
	if (error != B_OK)
		return error;
	out->frames += frameCount;
	return B_OK;
}

status_t
wav_close(WavPcm* out)
{
	if (out == nullptr)
		return B_BAD_VALUE;
	if (out->fd < 0)
		return B_OK;

	uint32_t dataBytes = out->frames * out->channels * 2;
	uint8_t size[4];
	put32(size, dataBytes + 36);
	status_t error = pwrite_all(out->fd, size, 4, 4);
	if (error == B_OK) {
		put32(size, dataBytes);
		error = pwrite_all(out->fd, size, 4, 40);
	}
	if (::close(out->fd) < 0 && error == B_OK)
		error = B_FROM_POSIX_ERROR(errno);
	out->fd = -1;
	return error;
}

status_t
wav_read(const char* path, uint32_t* rate, uint32_t* channels, int16_t* samples,
	uint32_t capacity, uint32_t* outFrames)
{
	if (path == nullptr || rate == nullptr || channels == nullptr
		|| outFrames == nullptr)
		return B_BAD_VALUE;

	int fd = ::open(path, O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return B_FROM_POSIX_ERROR(errno);

	uint8_t header[kHeaderBytes];
	status_t error = read_all(fd, header, sizeof(header));
	if (error != B_OK) {
		::close(fd);
		return error;
	}
	if (memcmp(header + 0, "RIFF", 4) != 0 || memcmp(header + 8, "WAVE", 4) != 0
		|| memcmp(header + 12, "fmt ", 4) != 0
		|| memcmp(header + 36, "data", 4) != 0 || get32(header + 16) != 16
		|| get16(header + 20) != 1 || get16(header + 34) != 16) {
		::close(fd);
		return B_BAD_VALUE;
	}

	uint32_t fileChannels = get16(header + 22);
	uint32_t fileRate = get32(header + 24);
	uint32_t dataBytes = get32(header + 40);
	uint32_t block = fileChannels * 2;
	if (fileChannels == 0 || fileRate == 0 || block == 0
		|| get16(header + 32) != block
		|| get32(header + 28) != fileRate * block || (dataBytes % block) != 0) {
		::close(fd);
		return B_BAD_VALUE;
	}

	uint32_t frames = dataBytes / block;
	*rate = fileRate;
	*channels = fileChannels;
	*outFrames = frames;
	if (samples == nullptr) {
		::close(fd);
		return B_OK;
	}
	if (frames > capacity) {
		::close(fd);
		return B_BUFFER_OVERFLOW;
	}
	error = read_all(fd, samples, dataBytes);
	::close(fd);
	return error;
}

}  // namespace media
}  // namespace kanso
