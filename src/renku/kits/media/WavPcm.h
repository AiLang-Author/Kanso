// 16-bit PCM wav. The header is the 44-byte layout QEMU's wav audiodev writes.
#ifndef RENKU_WAV_PCM_H
#define RENKU_WAV_PCM_H

#include <OS.h>

#include <stdint.h>

namespace renku {
namespace media {

struct WavPcm {
	int			fd;
	uint32_t	rate;
	uint32_t	channels;
	uint32_t	frames;
};

status_t wav_create(WavPcm* out, const char* path, uint32_t rate,
	uint32_t channels);
status_t wav_write(WavPcm* out, const int16_t* frames, uint32_t frameCount);
status_t wav_close(WavPcm* out);

// samples may be null to read only the header. capacity is in frames.
// *outFrames is the frame count in the file.
status_t wav_read(const char* path, uint32_t* rate, uint32_t* channels,
	int16_t* samples, uint32_t capacity, uint32_t* outFrames);

}  // namespace media
}  // namespace renku

#endif
