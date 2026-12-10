// Kernel TID of the calling thread without a syscall per call. gettid() is a
// real syscall; hot paths (semaphores record latest_holder) call this instead.
#ifndef KANSO_CORE_CURRENT_TID_H
#define KANSO_CORE_CURRENT_TID_H

#include <sys/types.h>

namespace kanso {

pid_t CurrentTid();

}  // namespace kanso

#endif  // KANSO_CORE_CURRENT_TID_H
