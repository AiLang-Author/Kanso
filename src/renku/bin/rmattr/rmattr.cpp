/*
 * Copyright 2001-2009, Haiku, Inc. All Rights Reserved.
 * Distributed under the terms of the MIT License.
 *
 * Authors:
 *		Jérôme Duval, jerome.duval@free.fr
 *		Axel Dörfler, axeld@pinc-software.de
 */

/*! Remove an attribute from a file */

#include <fs_attr.h>
#include <syscalls.h>

#include <errno.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


extern const char *__progname;
const char *kProgramName = __progname;


void
usage()
{
	printf("usage: %s [-P] [-p] attr filename1 [filename2...]\n"
		"\t'attr' is the name of an attribute of the file\n"
		"\t-P : Don't resolve links\n"
		"\tIf '-p' is specified, 'attr' is regarded as a pattern.\n", kProgramName);

	exit(1);	
}


int
remove_attribute(int fd, const char* attribute, bool isPattern)
{
	if (!isPattern)
		return fs_remove_attr(fd, attribute);

	// glibc glob reads d_name at the glibc offset. Renku's dirent is the
	// Haiku layout, so the pattern is matched on fs_read_attr_dir names.
	DIR* dir = fs_fopen_attr_dir(fd);
	if (dir == NULL)
		return -1;

	bool error = false;
	while (struct dirent* entry = fs_read_attr_dir(dir)) {
		if (fnmatch(attribute, entry->d_name, 0) != 0)
			continue;
		if (fs_remove_attr(fd, entry->d_name) != 0)
			error = true;
	}
	fs_close_attr_dir(dir);
	return error ? -1 : 0;
}


int
main(int argc, const char **argv)
{
	bool isPattern = false;
	bool resolveLinks = true;

	/* get all options */

	while (*++argv) {
		const char *arg = *argv;
		argc--;
		if (*arg != '-')
			break;
		if (!strcmp(arg, "-P"))
			resolveLinks = false;
		else if (!strcmp(arg, "-p"))
			isPattern = true;
	}

	// Make sure we have the minimum number of arguments.
	if (argc < 2)
		usage();

	for (int32 i = 1; i < argc; i++) {
		int fd = _kern_open(AT_FDCWD, argv[i],
			O_RDONLY | (resolveLinks ? 0 : O_NOTRAVERSE), 0);
		if (fd < 0) {
			fprintf(stderr, "%s: can\'t open file %s to remove attribute: %s\n", 
				kProgramName, argv[i], strerror(fd));
			return 1;
		}

		if (remove_attribute(fd, argv[0], isPattern) != B_OK) {
			fprintf(stderr, "%s: error removing attribute %s from %s: %s\n", 
				kProgramName, argv[0], argv[i], strerror(errno));
		}

		_kern_close(fd);
	}

	return 0;
}
