// Every playback and capture device stays in the graph. The routing
// rule only picks the default. A DAW can open any other device.
#ifndef RENKU_AUDIO_GRAPH_H
#define RENKU_AUDIO_GRAPH_H

#include "AudioRoute.h"

namespace renku {
namespace media {

// Writes the catalog, per-output volumes, and, when hardware is true,
// the PipeWire conf and the default-sink links. hardware false is the
// fixture path: no sound card and no PipeWire.
void graph_apply(RouteCatalog* catalog, bool hardware);

}  // namespace media
}  // namespace renku

#endif
