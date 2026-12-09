// Process-wide table of Haiku file descriptors.
// Files and directories use the real Linux fd (so fcntl(F_SETFD) in the kits
// hits the right description). Symlink (O_NOTRAVERSE) and attribute-directory
// descriptors use a virtual fd that is not a kernel fd.
// Lookup returns a shared_ptr: close unpublishes the id, and an in-flight
// call keeps the Linux fd open until it drops the pointer.
#ifndef RENKU_FS_DESCRIPTORS_H
#define RENKU_FS_DESCRIPTORS_H

#include <sys/types.h>

#include <memory>
#include <mutex>
#include <string>

#include <SupportDefs.h>

struct dirent;

namespace renku {
namespace fs {

struct QueryCursor;

enum class Kind {
	File,
	Dir,
	Symlink,
	AttrDir,
	Query
};

struct Descriptor {
	Kind kind = Kind::File;
	int public_fd = -1;
	int linux_fd = -1;
	int file_fd = -1;
	std::string path;
	dev_t dev = 0;
	ino_t ino = 0;
	std::mutex pos_lock;
	off_t pos = 0;

	// Attribute directory listing (Kind::AttrDir).
	std::string listing;
	size_t listing_index = 0;
	bool listing_valid = false;
	std::mutex attr_lock;

	// Volume query (Kind::Query). The cursor walks on read.
	std::shared_ptr<QueryCursor> query;

	~Descriptor();
};

std::shared_ptr<Descriptor> lookup(int fd);

// Takes ownership of linux_fd on success. On failure the caller still owns it.
int adopt_fd(Kind kind, int linux_fd, const std::string& path, dev_t dev, ino_t ino);

int add_symlink(const std::string& path, dev_t dev, ino_t ino);

int add_attr_dir(int file_fd, const std::string& path, dev_t dev, ino_t ino);

int add_query(std::shared_ptr<QueryCursor> cursor, const std::string& path,
	dev_t dev);

status_t close_fd(int fd);

int dup_descriptor(int fd);

// After _kern_rename, keep stored paths pointed at the new location.
void retarget_descriptor_paths(const std::string& from, const std::string& to);

// Attribute directory listing. Defined in fs_attr.cpp.
ssize_t read_attr_dir(Descriptor& descriptor, struct dirent* buffer,
	size_t bufferSize, uint32 maxCount);

}  // namespace fs
}  // namespace renku

#endif  // RENKU_FS_DESCRIPTORS_H
