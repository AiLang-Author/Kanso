// Mixes connection rings into one device period. PipeWire and exclusive
// ALSA do not run at the same time.
#ifndef RENKU_PRESENTER_ENGINE_H
#define RENKU_PRESENTER_ENGINE_H

#include "DeviceTimeSource.h"

#include <OS.h>

namespace renku {
namespace media {

enum EngineBackend {
	kEngineAlsa = 1,
	kEnginePipeWire = 2
};

status_t engine_start(EngineBackend backend, DeviceTimeSource* clock,
	const char* alsaDevice);

}  // namespace media
}  // namespace renku

#endif
