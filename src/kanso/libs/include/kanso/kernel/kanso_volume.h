// Kanso-only volume queries (not part of Kanso's fs_info.h API).
#ifndef _KANSO_VOLUME_H
#define _KANSO_VOLUME_H

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

// True when this dev_t is a desktop disk: the volume mounted at "/", or
// another non-pseudo mount whose mountinfo root is "/" (not a bind or a
// subtree, and not a second mount of a device already listed).
// Implemented in libkanso (fs/volume.cpp, rules in fs/desktop_volume.h).
bool kanso_volume_on_desktop(dev_t dev);

#ifdef __cplusplus
}
#endif

#endif  // _KANSO_VOLUME_H
