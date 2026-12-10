/*
 * net_server process. AOS Init starts it with KANSO_NET_SERVER_CONFIGURE=1
 * because the init namespace matches pid 1. Without that variable, Run()
 * configures only when this process is not in pid 1's network namespace,
 * so a stray launch on a desktop does not change the host network.
 */
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "KansoNetServer.h"


int
main(int argc, char** argv)
{
	(void)argc;
	(void)argv;

	NetServer server;
	status_t status = server.Run();
	if (status == B_NOT_ALLOWED) {
		fprintf(stderr, "net_server: not configuring this network namespace\n");
		return 0;
	}
	if (status != B_OK) {
		fprintf(stderr, "net_server: %s\n", strerror(status));
		return 1;
	}

	/* Run() serves until the process is killed. StopService joins. */
	for (;;)
		pause();
	return 0;
}
