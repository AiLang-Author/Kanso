// Kernel TID of the calling thread without a syscall per call. gettid() is a
// real syscall; hot paths (semaphores record latest_holder) call this instead.
#ifndef RENKU_CORE_CURRENT_TID_H
#define RENKU_CORE_CURRENT_TID_H

#include <sys/types.h>

namespace renku {

pid_t CurrentTid();

}  // namespace renku

#endif  // RENKU_CORE_CURRENT_TID_H
