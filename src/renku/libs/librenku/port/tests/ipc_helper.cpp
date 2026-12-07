// Clean-process peer for the L6 cross-process tests. The parent forks and
// execs this binary so the child does not inherit the parent's ports,
// mutexes, or cached sockets.
#include "port/Port.h"

#include <Message.h>
#include <MessagePrivate.h>
#include <Messenger.h>
#include <MessengerPrivate.h>
#include <OS.h>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>

namespace {

constexpr bigtime_t kTimeout = 3000000;

status_t
Reply(BMessage* message, uint32 what)
{
	BMessage reply(what);
	reply.AddInt32("from", 2);
	BMessenger none;
	return message->SendReply(&reply, none, kTimeout);
}

int
Peer(int argc, char** argv)
{
	if (argc != 4) {
		std::fprintf(stderr, "usage: peer <team> <port>\n");
		return 2;
	}
	BMessage::Private::StaticInit();
	team_id parentTeam = static_cast<team_id>(std::strtol(argv[2], nullptr, 10));
	port_id parentPort = static_cast<port_id>(std::strtol(argv[3], nullptr, 10));

	port_id mine = create_port(8, "l6-peer");
	if (mine < 0) {
		std::fprintf(stderr, "create_port %d\n", static_cast<int>(mine));
		return 1;
	}

	std::atomic<bool> stop{false};
	std::atomic<bool> bigOk{false};
	std::thread reader([&] {
		while (!stop.load()) {
			ssize_t size = port_buffer_size_etc(mine, B_RELATIVE_TIMEOUT, 200000);
			if (size == B_TIMED_OUT || size == B_WOULD_BLOCK || size == B_INTERRUPTED)
				continue;
			if (size < 0)
				break;
			std::vector<char> buf(static_cast<size_t>(size > 0 ? size : 1));
			int32 code = 0;
			ssize_t got = read_port(mine, &code, buf.data(), static_cast<size_t>(size));
			if (got < 0)
				break;
			if (got == 0)
				continue;
			BMessage message;
			if (message.Unflatten(buf.data(), static_cast<ssize_t>(got)) != B_OK)
				continue;
			if (message.what == 'QUIT') {
				stop.store(true);
				break;
			}
			if (message.what == 'PING') {
				Reply(&message, 'ACK1');
				continue;
			}
			if (message.what == 'BIG!') {
				const void* data = nullptr;
				ssize_t bytes = 0;
				if (message.FindData("blob", B_RAW_TYPE, &data, &bytes) != B_OK
					|| bytes <= 40 * 1024) {
					Reply(&message, 'BADB');
					continue;
				}
				const char* raw = static_cast<const char*>(data);
				bool ok = raw[0] == 'A' && raw[bytes - 1] == 'Z';
				bigOk.store(ok);
				Reply(&message, ok ? 'ACKB' : 'BADB');
			}
		}
	});

	std::printf("ready %d %d\n", static_cast<int>(::getpid()), static_cast<int>(mine));
	std::fflush(stdout);

	BMessenger parent;
	BMessenger::Private(parent).SetTo(parentTeam, parentPort, B_PREFERRED_TOKEN);
	BMessage ping('PING');
	ping.AddInt32("from", 1);
	BMessage reply;
	status_t status = parent.SendMessage(&ping, &reply, kTimeout, kTimeout);
	std::printf("child_ping %d %u\n", static_cast<int>(status),
		status == B_OK ? reply.what : 0);
	std::fflush(stdout);

	for (int i = 0; i < 50 && !bigOk.load(); i++)
		::usleep(100000);
	bool big = bigOk.load();
	std::printf("child_big %d\n", big ? 1 : 0);
	std::fflush(stdout);

	stop.store(true);
	write_port(mine, 0, nullptr, 0);
	reader.join();
	delete_port(mine);
	return status == B_OK && reply.what == 'ACK1' && big ? 0 : 1;
}

int
Find(int argc, char** argv)
{
	if (argc != 3) {
		std::fprintf(stderr, "usage: find <name>\n");
		return 2;
	}
	port_id id = find_port(argv[2]);
	port_info info;
	status_t status = _get_port_info(id, &info, sizeof(info));
	std::printf("found %d %d %d\n", static_cast<int>(id), static_cast<int>(status),
		status == B_OK ? static_cast<int>(info.team) : -1);
	std::fflush(stdout);
	return id >= 0 && status == B_OK ? 0 : 1;
}

int
Uid(int argc, char** argv)
{
	if (argc != 4) {
		std::fprintf(stderr, "usage: uid <team> <port>\n");
		return 2;
	}
	if (::seteuid(65534) != 0) {
		std::printf("uid_send skip\n");
		std::fflush(stdout);
		return 0;
	}
	team_id team = static_cast<team_id>(std::strtol(argv[2], nullptr, 10));
	port_id port = static_cast<port_id>(std::strtol(argv[3], nullptr, 10));
	const char byte = 'x';
	status_t first = renku::ipc::SendToPort(team, port, 1, &byte, 1, 0, 0,
		nullptr, 0);
	status_t second = renku::ipc::SendToPort(team, port, 1, &byte, 1, 0, 0,
		nullptr, 0);
	std::printf("uid_send %d %d\n", static_cast<int>(first), static_cast<int>(second));
	std::fflush(stdout);
	return 0;
}

}  // namespace

int
main(int argc, char** argv)
{
	if (argc < 2)
		return 2;
	if (std::strcmp(argv[1], "peer") == 0)
		return Peer(argc, argv);
	if (std::strcmp(argv[1], "find") == 0)
		return Find(argc, argv);
	if (std::strcmp(argv[1], "uid") == 0)
		return Uid(argc, argv);
	std::fprintf(stderr, "unknown mode %s\n", argv[1]);
	return 2;
}
