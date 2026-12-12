/* Parent side of the guest jail check. Links libkanso.
 * gcc -O2 -o vfs-m-launch sandbox_launch.c -I.../libs/include/flat -lkanso
 */
#include <OS.h>
#include <image.h>

#include <stdio.h>

extern char** environ;

int
main(int argc, char** argv)
{
	if (argc < 2) {
		fprintf(stderr, "usage: vfs-m-launch program [args...]\n");
		return 2;
	}
	thread_id id = load_image(argc - 1, (const char**)&argv[1],
		(const char**)environ);
	if (id < 0) {
		printf("load_image %d\n", (int)id);
		return 1;
	}
	printf("pid %d\n", (int)id);
	status_t resumed = resume_thread(id);
	printf("resume %d\n", (int)resumed);
	status_t code = -1;
	status_t waited = wait_for_thread(id, &code);
	printf("wait %d status %d\n", (int)waited, (int)code);
	return waited == 0 ? 0 : 1;
}
