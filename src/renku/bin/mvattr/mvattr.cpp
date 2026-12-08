/*
 * Copyright 2012, Axel Dörfler, axeld@pinc-software.de.
 * Distributed under the terms of the MIT License.
 */


#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <fs_attr.h>
#include <syscalls.h>

#include <vector>


static struct option const kLongOptions[] = {
	{"help", no_argument, 0, 'h'},
	{"force", no_argument, 0, 'f'},
	{"cross-file", no_argument, 0, 'x'},
	{"verbose", no_argument, 0, 'v'},
	{NULL}
};

// command flags
#define FLAG_VERBOSE				1
#define FLAG_FORCE					2
#define FLAG_DO_NOT_FOLLOW_LINKS	4


extern const char *__progname;
static const char *kProgramName = __progname;

status_t
moveAttribute(const char* fromFile, const char* fromAttr, const char* toFile,
	const char* toAttr, uint32 flags)
{
	// fs_fopen_attr would return a kernel attribute fd. Renku stores
	// attributes as xattrs and has no such fd; read and write the bytes.
	int fromFileFD = _kern_open(AT_FDCWD, fromFile, O_RDONLY, 0);
	if (fromFileFD < 0)
		return fromFileFD;

	int toFileFD = fromFileFD;
	if (strcmp(fromFile, toFile) != 0) {
		toFileFD = _kern_open(AT_FDCWD, toFile, O_RDONLY, 0);
		if (toFileFD < 0) {
			_kern_close(fromFileFD);
			return toFileFD;
		}
	}

	status_t result = B_OK;
	attr_info fromInfo;
	if (fs_stat_attr(fromFileFD, fromAttr, &fromInfo) != 0) {
		// TODO: optionally fail
		if ((flags & FLAG_VERBOSE) != 0)
			fprintf(stderr, "Warning: file \"%s\" does not have attribute "
				"\"%s\"\n", fromFile, fromAttr);
		result = B_OK;
	} else {
		attr_info toInfo;
		if ((flags & FLAG_FORCE) == 0
			&& fs_stat_attr(toFileFD, toAttr, &toInfo) == 0) {
			result = B_FILE_EXISTS;
		} else {
			if ((flags & FLAG_FORCE) != 0
				&& strcmp(fromAttr, toAttr) != 0)
				fs_remove_attr(toFileFD, toAttr);

			std::vector<char> bytes(static_cast<size_t>(fromInfo.size));
			ssize_t got = fromInfo.size == 0 ? 0
				: fs_read_attr(fromFileFD, fromAttr, fromInfo.type, 0,
					bytes.data(), bytes.size());
			if (got < 0) {
				result = errno;
			} else {
				ssize_t wrote = fs_write_attr(toFileFD, toAttr, fromInfo.type,
					0, got == 0 ? NULL : bytes.data(),
					static_cast<size_t>(got));
				if (wrote != got) {
					fs_remove_attr(toFileFD, toAttr);
					result = wrote < 0 ? errno : B_IO_ERROR;
				} else if (fs_remove_attr(fromFileFD, fromAttr) < 0) {
					result = errno;
				}
			}
		}
	}

	if (toFileFD != fromFileFD)
		_kern_close(toFileFD);
	_kern_close(fromFileFD);
	return result;
}


status_t
moveAttributes(const char* fromFile, const char* toFile,
	const char* attrPattern, uint32 flags)
{
	// TODO: implement me (with pattern support)
	return EXIT_FAILURE;
}


status_t
renameAttribute(const char* fileName, const char* fromAttr, const char* toAttr,
	uint32 flags)
{
	if ((flags & FLAG_VERBOSE) != 0)
		printf("Rename attribute: %s\n", fileName);

	status_t status = moveAttribute(fileName, fromAttr, fileName, toAttr,
		flags);
	if (status != B_OK) {
		fprintf(stderr, "%s: Could not rename attribute for file \"%s\": %s\n",
			kProgramName, fileName, strerror(status));
	}
	return status;
}


void
usage(int returnValue)
{
	fprintf(stderr, "usage: %s [-fPv] attr-from attr-to file1 [file2...]\n"
		"   or: %s -x[fPv] <attr-pattern> from-file to-file\n\n"
		"\t-f|--force       Overwrite existing attributes\n"
		"\t-P               Don't resolve links\n"
		"\t-x|--cross-file  Moves the attributes to another file\n"
		"\t-v|--verbose     Verbose output\n",
		kProgramName, kProgramName);

	exit(returnValue);
}


int
main(int argc, char** argv)
{
	uint32 flags = 0;
	bool crossFile = false;

	int c;
	while ((c = getopt_long(argc, argv, "hfxPv", kLongOptions, NULL)) != -1) {
		switch (c) {
			case 0:
				break;
			case 'f':
				flags |= FLAG_FORCE;
				break;
			case 'x':
				crossFile = true;
				break;
			case 'P':
				flags |= FLAG_DO_NOT_FOLLOW_LINKS;
				break;
			case 'v':
				flags |= FLAG_VERBOSE;
				break;
			case 'h':
				usage(EXIT_SUCCESS);
				break;
			default:
				usage(EXIT_FAILURE);
				break;
		}
	}

	if (argc - optind < 3)
		usage(EXIT_FAILURE);

	if (crossFile) {
		const char* attrPattern = argv[optind++];
		const char* fromFile = argv[optind++];
		const char* toFile = argv[optind++];

		return moveAttributes(fromFile, toFile, attrPattern, flags);
	}

	const char* fromAttr = argv[optind++];
	const char* toAttr = argv[optind++];
	int returnCode = EXIT_SUCCESS;

	for (int i = optind; i < argc; i++) {
		if (renameAttribute(argv[i], fromAttr, toAttr, flags) != B_OK)
			returnCode = EXIT_FAILURE;
	}

	return returnCode;
}
