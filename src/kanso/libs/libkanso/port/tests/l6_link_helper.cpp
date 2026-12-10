// Clean-process peer for LinkSender memfd tests. The parent forks and execs
// this binary so the child does not inherit ports, mutexes, or cached sockets.
#include <LinkSender.h>

#include <OS.h>

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>

#ifndef MFD_CLOEXEC
#define MFD_CLOEXEC 0x0001U
#endif

namespace {

void
Fill(std::vector<uint8_t>* buf)
{
	for (size_t i = 0; i < buf->size(); i++)
		(*buf)[i] = static_cast<uint8_t>(i * 131u + 17u);
}

status_t
SendBytes(BPrivate::LinkSender& sender, int32 code, size_t size)
{
	std::vector<uint8_t> buf(size);
	Fill(&buf);
	status_t status = sender.StartMessage(code);
	if (status != B_OK)
		return status;
	return sender.Attach(buf.data(), buf.size());
}

int
Attach(int argc, char** argv)
{
	if (argc != 4)
		return 2;
	team_id team = static_cast<team_id>(std::strtol(argv[2], nullptr, 10));
	port_id port = static_cast<port_id>(std::strtol(argv[3], nullptr, 10));
	BPrivate::LinkSender sender(port);
	sender.SetTargetTeam(team);
	status_t status = SendBytes(sender, 'S', 10);
	if (status == B_OK)
		status = SendBytes(sender, 'M', 40 * 1024);
	if (status == B_OK)
		status = SendBytes(sender, 'L', 4 * 1024 * 1024);
	if (status == B_OK)
		status = sender.Flush();
	if (status != B_OK) {
		std::fprintf(stderr, "attach %d\n", static_cast<int>(status));
		return 1;
	}
	std::printf("sent\n");
	std::fflush(stdout);
	return 0;
}

int
Die(int argc, char** argv)
{
	if (argc != 4)
		return 2;
	team_id team = static_cast<team_id>(std::strtol(argv[2], nullptr, 10));
	port_id port = static_cast<port_id>(std::strtol(argv[3], nullptr, 10));
	BPrivate::LinkSender sender(port);
	sender.SetTargetTeam(team);
	std::printf("started\n");
	std::fflush(stdout);
	// Queued, never flushed. The receiver must time out, not hang.
	SendBytes(sender, 'L', 4 * 1024 * 1024);
	_exit(0);
}

int
Chunk(int argc, char** argv)
{
	if (argc != 4)
		return 2;
	team_id team = static_cast<team_id>(std::strtol(argv[2], nullptr, 10));
	port_id port = static_cast<port_id>(std::strtol(argv[3], nullptr, 10));

	int fd = static_cast<int>(::syscall(SYS_memfd_create, "l6-chunk",
		MFD_CLOEXEC));
	if (fd < 0)
		return 1;
	if (::ftruncate(fd, 4096) != 0)
		return 1;
	void* mapped = ::mmap(nullptr, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (mapped == MAP_FAILED)
		return 1;
	std::memset(mapped, 0x11, 4096);

	BPrivate::LinkSender sender(port);
	sender.SetTargetTeam(team);
	uint32 id = 1;
	uint32 size = 4096;
	status_t status = sender.StartMessage('CHNK');
	if (status == B_OK)
		status = sender.Attach(id);
	if (status == B_OK)
		status = sender.Attach(size);
	if (status == B_OK)
		status = sender.AttachFile(fd);
	if (status == B_OK)
		status = sender.Flush();
	if (status != B_OK) {
		std::fprintf(stderr, "chunk %d\n", static_cast<int>(status));
		return 1;
	}
	std::printf("sent\n");
	std::fflush(stdout);

	char go = 0;
	if (::read(STDIN_FILENO, &go, 1) != 1)
		return 1;
	unsigned saw = static_cast<unsigned>(static_cast<uint8_t*>(mapped)[0]);
	std::printf("saw %u\n", saw);
	std::fflush(stdout);
	::munmap(mapped, 4096);
	::close(fd);
	return 0;
}

}  // namespace

int
main(int argc, char** argv)
{
	if (argc < 2)
		return 2;
	if (std::strcmp(argv[1], "attach") == 0)
		return Attach(argc, argv);
	if (std::strcmp(argv[1], "die") == 0)
		return Die(argc, argv);
	if (std::strcmp(argv[1], "chunk") == 0)
		return Chunk(argc, argv);
	return 2;
}
