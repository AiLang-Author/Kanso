// Play one int16 period on an ALSA hw device and read how many frames
// the device has consumed. rate, channels, and frames are the values the
// device accepted.
#ifndef RENKU_ALSA_PERIOD_H
#define RENKU_ALSA_PERIOD_H

#include <OS.h>

#include <stdint.h>

struct _snd_pcm;

namespace renku {
namespace media {

struct AlsaPeriod {
	_snd_pcm*	pcm;
	uint32_t	rate;
	uint32_t	channels;
	uint32_t	frames;
	uint32_t	written;
};

status_t alsa_open(AlsaPeriod* out, const char* device, uint32_t rate,
	uint32_t channels, uint32_t frames);

status_t alsa_write(AlsaPeriod* out, const int16_t* frames, uint32_t frameCount);

// Frames the device has consumed: written minus the delay still queued.
status_t alsa_position(AlsaPeriod* out, uint32_t* frames);

// Drains the queued frames, then closes.
void alsa_close(AlsaPeriod* out);

}  // namespace media
}  // namespace renku

#endif
