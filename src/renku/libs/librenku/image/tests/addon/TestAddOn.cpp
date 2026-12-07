#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

#include <image.h>

/* ELF constructor runs inside dlopen, then load_add_on calls the Haiku hooks.
 * Expected log: C (ctor), B (initialize_before), A (initialize_after),
 * b (terminate_before), a (terminate_after), D (dtor on dlclose).
 */

static void
record(char mark)
{
	const char* path = getenv("L4_ADDON_LOG");
	if (path == nullptr || path[0] == '\0')
		return;
	int fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
	if (fd < 0)
		return;
	ssize_t wrote = write(fd, &mark, 1);
	(void)wrote;
	close(fd);
}

__attribute__((constructor)) static void
l4_ctor()
{
	record('C');
}

__attribute__((destructor)) static void
l4_dtor()
{
	record('D');
}

extern "C" __attribute__((visibility("default"))) void
initialize_before(image_id)
{
	record('B');
}

extern "C" __attribute__((visibility("default"))) void
initialize_after(image_id)
{
	record('A');
}

extern "C" __attribute__((visibility("default"))) void
terminate_before(image_id)
{
	record('b');
}

extern "C" __attribute__((visibility("default"))) void
terminate_after(image_id)
{
	record('a');
}

extern "C" __attribute__((visibility("default"), used)) int
l4_text_symbol(void)
{
	return 42;
}

extern "C" __attribute__((visibility("default"), used)) int l4_data_symbol = 7;
