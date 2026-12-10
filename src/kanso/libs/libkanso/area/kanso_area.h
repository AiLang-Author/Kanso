/* Cross-process area hooks for lane L6.
 * Areas stay process-local. A memfd moves over a socket; the receiver imports
 * it here. kanso_area_fd() returns the area's own memfd — do not close it.
 */
#ifndef KANSO_AREA_H
#define KANSO_AREA_H

#include <OS.h>

#ifdef __cplusplus
extern "C" {
#endif

area_id kanso_area_import(int fd, const char* name, void** address,
	uint32 addressSpec, uint32 protection);

/* >= 0: the area's memfd (not a dup). < 0: a status_t, area unknown. */
int kanso_area_fd(area_id id);

#ifdef __cplusplus
}
#endif

#endif
