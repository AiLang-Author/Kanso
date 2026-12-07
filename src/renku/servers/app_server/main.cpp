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
	if (status == B_OK)
		server->Run();

	return status == B_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
