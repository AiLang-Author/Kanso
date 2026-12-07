#ifndef RENKU_LOADER_ERROR_H
#define RENKU_LOADER_ERROR_H

#include <SupportDefs.h>

#include <string>

// Missing libraries for Tracker's launch alert. glibc ld.so lists NEEDED
// objects and exits before main when LD_TRACE_LOADED_OBJECTS=1 is set on a
// copy of the environment. The process environ is not changed.
// details is "liba.so, libb.so", the shape the alert interpolates.
status_t RenkuLoaderErrorDetails(const char* path, std::string& details);

#endif
