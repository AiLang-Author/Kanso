#include "core/CurrentTid.h"

#include <pthread.h>
#include <unistd.h>

namespace kanso {
namespace {

thread_local pid_t tCachedTid = 0;

// fork() copies the forking thread's thread_local into the child, where the
// thread has a new TID.
void
ResetAfterFork()
{
	tCachedTid = 0;
}

struct ForkHook {
	ForkHook() { pthread_atfork(nullptr, nullptr, ResetAfterFork); }
} sForkHook;

}  // namespace

pid_t
CurrentTid()
{
	if (tCachedTid == 0)
		tCachedTid = gettid();
	return tCachedTid;
}

}  // namespace kanso
