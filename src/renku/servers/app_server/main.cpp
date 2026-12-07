#include "AppServer.h"

#include <MessagePrivate.h>

#include <stdlib.h>

#include <OS.h>


int
main(int argc, char** argv)
{
	(void)argc;
	(void)argv;
	// ld.so does not run libbe's initialize_before. The block cache has to
	// exist before the first BMessage allocation.
	BMessage::Private::StaticInit();
	srand(real_time_clock_usecs());

	status_t status;
	AppServer* server = new AppServer(&status);
	if (status != B_OK)
		return EXIT_FAILURE;

	// glibc exits the whole process when main returns. Haiku only exits
	// that thread, and BLooper::Run() returns as soon as the looper thread
	// is running. Wait so app_server stays up until the looper exits.
	thread_id thread = server->Run();
	if (thread < B_OK)
		return EXIT_FAILURE;
	status_t threadStatus = B_OK;
	while (wait_for_thread(thread, &threadStatus) == B_INTERRUPTED)
		;
	return threadStatus == B_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
