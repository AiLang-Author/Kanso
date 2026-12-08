// Renku-only volume queries (not part of Haiku's fs_info.h API).
#ifndef _RENKU_VOLUME_H
#define _RENKU_VOLUME_H

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

// True when this dev_t is a desktop disk: the volume mounted at "/", or
// another non-pseudo mount whose mountinfo root is "/" (not a bind or a
// subtree, and not a second mount of a device already listed).
// Implemented in librenku (fs/volume.cpp, rules in fs/desktop_volume.h).
bool renku_volume_on_desktop(dev_t dev);

#ifdef __cplusplus
}
#endif

#endif  // _RENKU_VOLUME_H
