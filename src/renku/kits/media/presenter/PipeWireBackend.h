// One playback stream and one capture stream. The process callback
// fills the playback buffer from mix_fill. Capture is dropped.
#ifndef RENKU_PIPEWIRE_BACKEND_H
#define RENKU_PIPEWIRE_BACKEND_H

#include <OS.h>

#include <stdint.h>

namespace renku {
namespace media {

struct PwBackend;

typedef void (*PwFill)(int16_t* frames, uint32_t frameCount, void* cookie);
typedef void (*PwClock)(uint32_t position, uint32_t rate, void* cookie);

status_t pw_backend_open(PwBackend** out, PwFill fill, PwClock clock,
	void* cookie);

void pw_backend_close(PwBackend* backend);

}  // namespace media
}  // namespace renku

#endif
