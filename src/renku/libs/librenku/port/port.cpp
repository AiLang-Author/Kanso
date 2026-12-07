// Process-local Haiku ports. Semantics follow the kernel port.cpp paths
// the public API actually exposes: capacity, close vs delete, timeouts.
// Writers block on a private futex. The epoll fd is only a doorbell for
// later wait_for_objects; it is not the writer wait.
#include "port/Port.h"

#include "core/IdTable.h"
#include "core/Timeout.h"

#include <OS.h>

#include <linux/futex.h>
#include <signal.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <climits>
#include <cstdint>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <new>
#include <vector>

namespace {

constexpr int32 kMaxPorts = 4096;
constexpr int32 kMaxQueueLength = 4096;
constexpr size_t kMaxMessageSize = 256 * 1024;

// Kernel-only read flag (private/kernel/port.h). Honored so a peek does
// not consume the message. Not a public header constant.
constexpr uint32 kPeekPortMessage = 0x100;

struct Message {
	int32 code = 0;
	uid_t sender = 0;
	gid_t senderGroup = 0;
	team_id senderTeam = -1;
	std::vector<uint8_t> bytes;

	Message() = default;
	Message(const Message&) = delete;
	Message& operator=(const Message&) = delete;
	Message(Message&&) noexcept = default;
	Message& operator=(Message&&) noexcept = default;
};

struct Waiter {
	std::atomic<uint32_t> flag{0};
	Waiter* next = nullptr;
	Waiter* prev = nullptr;
	bool queued = false;
};

struct WaitQueue {
	Waiter* head = nullptr;
	Waiter* tail = nullptr;

	void Enqueue(Waiter* w)
	{
		w->next = nullptr;
		w->prev = tail;
		w->queued = true;
		if (tail != nullptr)
			tail->next = w;
		else
			head = w;
		tail = w;
	}

	void Remove(Waiter* w)
	{
		if (!w->queued)
			return;
		if (w->prev != nullptr)
			w->prev->next = w->next;
		else
			head = w->next;
		if (w->next != nullptr)
			w->next->prev = w->prev;
		else
			tail = w->prev;
		w->next = nullptr;
		w->prev = nullptr;
		w->queued = false;
	}
};

struct Port {
	std::mutex mu;
	WaitQueue readers;
	WaitQueue writers;
	std::deque<Message> messages;
	port_id id = -1;
	team_id owner = -1;
	char name[B_OS_NAME_LENGTH] = {};
	int32 capacity = 0;
	// Free write slots. Waiters decrement it (may go negative) so a slot
	// freed by a reader is handed to the oldest waiter, not a barging writer.
	int32 writeCount = 0;
	int32 totalCount = 0;
	bool closed = false;
	bool deleted = false;
	bool readable = false;
	int eventFd = -1;
	int epollFd = -1;

	~Port()
	{
		if (epollFd >= 0)
			::close(epollFd);
		if (eventFd >= 0)
			::close(eventFd);
	}
};

struct Registry {
	std::mutex mu;
	int32_t next = 1;
	bool seeded = false;
	renku::IdTable<Port> ports;
};

Registry&
Reg()
{
	static Registry registry;
	return registry;
}

int
FutexWait(std::atomic<uint32_t>* addr, uint32_t expected, const renku::Deadline& deadline)
{
	int op = FUTEX_WAIT_BITSET | FUTEX_PRIVATE_FLAG;
	const struct timespec* ts = nullptr;
	struct timespec abs;
	if (!deadline.IsInfinite()) {
		abs = deadline.AbsTimespec();
		ts = &abs;
		if (deadline.clock == CLOCK_REALTIME)
			op |= FUTEX_CLOCK_REALTIME;
	}
	if (::syscall(SYS_futex, addr, op, expected, ts, nullptr,
			FUTEX_BITSET_MATCH_ANY) == 0)
		return 0;
	return errno;
}

void
FutexWake(std::atomic<uint32_t>* addr)
{
	::syscall(SYS_futex, addr, FUTEX_WAKE | FUTEX_PRIVATE_FLAG, 1, nullptr,
		nullptr, 0);
}

void
WakeOne(WaitQueue& queue)
{
	if (queue.head == nullptr)
		return;
	Waiter* waiter = queue.head;
	queue.Remove(waiter);
	waiter->flag.store(1, std::memory_order_release);
	FutexWake(&waiter->flag);
}

void
WakeAll(WaitQueue& queue)
{
	while (queue.head != nullptr)
		WakeOne(queue);
}

// lock is held. On B_OK the waiter was removed by the waker. On any other
// status the waiter is no longer queued. Unlock goes through `lock` so the
// unique_lock stays in sync with the mutex.
status_t
Wait(std::unique_lock<std::mutex>& lock, WaitQueue& queue,
	const renku::Deadline& deadline, uint32 flags)
{
	if (deadline.IsPoll())
		return B_WOULD_BLOCK;

	Waiter self;
	queue.Enqueue(&self);
	for (;;) {
		if (self.flag.load(std::memory_order_acquire) != 0)
			return B_OK;
		if (deadline.Expired()) {
			queue.Remove(&self);
			return B_TIMED_OUT;
		}

		lock.unlock();
		int err = FutexWait(&self.flag, 0, deadline);
		lock.lock();

		if (self.flag.load(std::memory_order_acquire) != 0)
			return B_OK;
		if (err == EINTR
			&& (flags & (B_CAN_INTERRUPT | B_KILL_CAN_INTERRUPT)) != 0) {
			queue.Remove(&self);
			return B_INTERRUPTED;
		}
		if (err == ETIMEDOUT) {
			queue.Remove(&self);
			return B_TIMED_OUT;
		}
		// EAGAIN, restarted EINTR, or a spurious wake: try again.
	}
}

void
CopyName(char* dest, const char* src)
{
	if (src == nullptr)
		src = "unnamed port";
	size_t i = 0;
	for (; i + 1 < B_OS_NAME_LENGTH && src[i] != '\0'; ++i)
		dest[i] = src[i];
	dest[i] = '\0';
}

void
SetReadable(Port& port)
{
	if (port.readable)
		return;
	uint64_t one = 1;
	for (;;) {
		ssize_t wrote = ::write(port.eventFd, &one, sizeof(one));
		if (wrote == static_cast<ssize_t>(sizeof(one)) || errno != EINTR)
			break;
	}
	port.readable = true;
}

void
SetUnreadable(Port& port)
{
	if (!port.readable)
		return;
	uint64_t value = 0;
	for (;;) {
		ssize_t got = ::read(port.eventFd, &value, sizeof(value));
		if (got >= 0 || errno != EINTR)
			break;
	}
	port.readable = false;
}

std::shared_ptr<Port>
Lookup(port_id id)
{
	if (id <= 0)
		return nullptr;
	return Reg().ports.Lookup(id);
}

bool
TeamExists(team_id team)
{
	if (team == ::getpid())
		return true;
	if (team <= 0)
		return false;
	if (::kill(team, 0) == 0)
		return true;
	return errno == EPERM;
}

void
FillInfo(const Port& port, port_info* info)
{
	info->port = port.id;
	info->team = port.owner;
	info->capacity = port.closed ? 0 : port.capacity;
	info->queue_count = static_cast<int32>(port.messages.size());
	info->total_count = port.totalCount;
	std::memcpy(info->name, port.name, B_OS_NAME_LENGTH);
}

status_t
MakePort(int32 capacity, const char* name, std::shared_ptr<Port>* out)
{
	auto port = std::make_shared<Port>();
	port->capacity = capacity;
	port->writeCount = capacity;
	port->owner = ::getpid();
	CopyName(port->name, name);

	port->eventFd = ::eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
	if (port->eventFd < 0)
		return B_FROM_POSIX_ERROR(errno);
	port->epollFd = ::epoll_create1(EPOLL_CLOEXEC);
	if (port->epollFd < 0)
		return B_FROM_POSIX_ERROR(errno);

	epoll_event event = {};
	event.events = EPOLLIN;
	event.data.fd = port->eventFd;
	if (::epoll_ctl(port->epollFd, EPOLL_CTL_ADD, port->eventFd, &event) != 0)
		return B_FROM_POSIX_ERROR(errno);

	*out = std::move(port);
	return B_OK;
}

ssize_t
CopyOut(const Message& message, int32* code, void* buffer, size_t bufferSize)
{
	if (code != nullptr)
		*code = message.code;
	size_t bytes = message.bytes.size();
	if (bufferSize < bytes)
		bytes = bufferSize;
	if (bytes > 0 && buffer != nullptr)
		std::memcpy(buffer, message.bytes.data(), bytes);
	return static_cast<ssize_t>(bytes);
}

// lock held. Returns with a message at the head, still queued.
status_t
WaitForMessage(Port& port, std::unique_lock<std::mutex>& lock,
	const renku::Deadline& deadline, uint32 flags)
{
	if (port.deleted)
		return B_BAD_PORT_ID;
	if (port.closed && port.messages.empty())
		return B_BAD_PORT_ID;

	while (port.messages.empty()) {
		if (port.deleted || port.closed)
			return B_BAD_PORT_ID;
		if (deadline.IsPoll())
			return B_WOULD_BLOCK;
		status_t status = Wait(lock, port.readers, deadline, flags);
		if (port.deleted || (port.closed && port.messages.empty()))
			return B_BAD_PORT_ID;
		if (status != B_OK)
			return status;
	}
	return B_OK;
}

}  // namespace

namespace renku {
namespace ipc {

int
PortEpollFd(port_id id)
{
	std::shared_ptr<Port> port = Lookup(id);
	if (port == nullptr)
		return -1;
	return port->epollFd;
}

}  // namespace ipc
}  // namespace renku

extern "C" port_id
create_port(int32 capacity, const char* name)
{
	if (capacity < 1 || capacity > kMaxQueueLength)
		return B_BAD_VALUE;

	std::shared_ptr<Port> port;
	status_t made = MakePort(capacity, name, &port);
	if (made != B_OK)
		return made;

	Registry& registry = Reg();
	std::lock_guard<std::mutex> lock(registry.mu);
	if (!registry.seeded) {
		uint32_t randomId = 1;
		::syscall(SYS_getrandom, &randomId, sizeof(randomId), 0);
		int32_t next = static_cast<int32_t>((randomId % 2000000000u) + 1);
		if (next <= 0)
			next = 1;
		registry.next = next;
		registry.seeded = true;
	}
	if (registry.ports.Count() >= static_cast<size_t>(kMaxPorts))
		return B_NO_MORE_PORTS;

	for (;;) {
		int32_t id = registry.next;
		registry.next = registry.next == INT32_MAX ? 1 : registry.next + 1;
		port->id = id;
		if (registry.ports.AddWithId(id, port))
			return id;
	}
}

extern "C" status_t
close_port(port_id id)
{
	std::shared_ptr<Port> port = Lookup(id);
	if (port == nullptr)
		return B_BAD_PORT_ID;

	std::lock_guard<std::mutex> lock(port->mu);
	if (port->deleted)
		return B_BAD_PORT_ID;
	port->closed = true;
	port->capacity = 0;
	WakeAll(port->readers);
	WakeAll(port->writers);
	return B_OK;
}

extern "C" status_t
delete_port(port_id id)
{
	std::shared_ptr<Port> port = Reg().ports.Remove(id);
	if (port == nullptr)
		return B_BAD_PORT_ID;

	std::lock_guard<std::mutex> lock(port->mu);
	port->deleted = true;
	port->closed = true;
	WakeAll(port->readers);
	WakeAll(port->writers);
	return B_OK;
}

extern "C" status_t
write_port_etc(port_id id, int32 code, const void* buffer, size_t bufferSize,
	uint32 flags, bigtime_t timeout)
{
	if (id < 0)
		return B_BAD_PORT_ID;
	if ((buffer == nullptr && bufferSize > 0) || bufferSize > kMaxMessageSize)
		return B_BAD_VALUE;

	std::shared_ptr<Port> port = Lookup(id);
	if (port == nullptr)
		return B_BAD_PORT_ID;

	renku::Deadline deadline = renku::MakeDeadline(flags, timeout);
	std::unique_lock<std::mutex> lock(port->mu);
	if (port->deleted || port->closed)
		return B_BAD_PORT_ID;

	if (port->writeCount <= 0) {
		if (deadline.IsPoll())
			return B_WOULD_BLOCK;
		port->writeCount--;
		status_t status = Wait(lock, port->writers, deadline, flags);
		if (port->deleted || port->closed)
			return B_BAD_PORT_ID;
		if (status != B_OK) {
			port->writeCount++;
			return status;
		}
	} else {
		port->writeCount--;
	}

	Message message;
	message.code = code;
	message.sender = ::geteuid();
	message.senderGroup = ::getegid();
	message.senderTeam = ::getpid();
	try {
		if (bufferSize > 0) {
			message.bytes.resize(bufferSize);
			std::memcpy(message.bytes.data(), buffer, bufferSize);
		}
	} catch (const std::bad_alloc&) {
		port->writeCount++;
		WakeOne(port->writers);
		return B_NO_MEMORY;
	}

	bool wasEmpty = port->messages.empty();
	port->messages.push_back(std::move(message));
	if (wasEmpty)
		SetReadable(*port);
	WakeOne(port->readers);
	return B_OK;
}

extern "C" status_t
write_port(port_id id, int32 code, const void* buffer, size_t bufferSize)
{
	return write_port_etc(id, code, buffer, bufferSize, 0, 0);
}

extern "C" ssize_t
read_port_etc(port_id id, int32* code, void* buffer, size_t bufferSize,
	uint32 flags, bigtime_t timeout)
{
	if (id < 0)
		return B_BAD_PORT_ID;
	if ((buffer == nullptr && bufferSize > 0) || timeout < 0)
		return B_BAD_VALUE;

	bool peek = (flags & kPeekPortMessage) != 0;
	std::shared_ptr<Port> port = Lookup(id);
	if (port == nullptr)
		return B_BAD_PORT_ID;

	renku::Deadline deadline = renku::MakeDeadline(flags, timeout);
	std::unique_lock<std::mutex> lock(port->mu);

	status_t status = WaitForMessage(*port, lock, deadline, flags);
	if (status != B_OK)
		return status;

	if (peek) {
		ssize_t copied = CopyOut(port->messages.front(), code, buffer, bufferSize);
		WakeOne(port->readers);
		return copied;
	}

	Message message = std::move(port->messages.front());
	port->messages.pop_front();
	port->totalCount++;
	port->writeCount++;
	if (port->messages.empty())
		SetUnreadable(*port);
	WakeOne(port->writers);
	lock.unlock();
	return CopyOut(message, code, buffer, bufferSize);
}

extern "C" ssize_t
read_port(port_id id, int32* code, void* buffer, size_t bufferSize)
{
	return read_port_etc(id, code, buffer, bufferSize, 0, 0);
}

extern "C" status_t
_get_port_message_info_etc(port_id id, port_message_info* info, size_t infoSize,
	uint32 flags, bigtime_t timeout)
{
	if (info == nullptr || infoSize != sizeof(port_message_info))
		return B_BAD_VALUE;
	if (id < 0)
		return B_BAD_PORT_ID;

	std::shared_ptr<Port> port = Lookup(id);
	if (port == nullptr)
		return B_BAD_PORT_ID;

	renku::Deadline deadline = renku::MakeDeadline(flags, timeout);
	std::unique_lock<std::mutex> lock(port->mu);
	status_t status = WaitForMessage(*port, lock, deadline, flags);
	if (status != B_OK)
		return status;

	const Message& head = port->messages.front();
	info->size = head.bytes.size();
	info->sender = head.sender;
	info->sender_group = head.senderGroup;
	info->sender_team = head.senderTeam;
	// Kernel notifies one reader: we looked, but did not take the message.
	WakeOne(port->readers);
	return B_OK;
}

extern "C" ssize_t
port_buffer_size_etc(port_id id, uint32 flags, bigtime_t timeout)
{
	port_message_info info;
	status_t status = _get_port_message_info_etc(id, &info, sizeof(info), flags,
		timeout);
	if (status != B_OK)
		return status;
	return static_cast<ssize_t>(info.size);
}

extern "C" ssize_t
port_buffer_size(port_id id)
{
	return port_buffer_size_etc(id, 0, 0);
}

extern "C" ssize_t
port_count(port_id id)
{
	std::shared_ptr<Port> port = Lookup(id);
	if (port == nullptr)
		return B_BAD_PORT_ID;
	std::lock_guard<std::mutex> lock(port->mu);
	if (port->deleted)
		return B_BAD_PORT_ID;
	return static_cast<ssize_t>(port->messages.size());
}

extern "C" status_t
_get_port_info(port_id id, port_info* info, size_t size)
{
	if (info == nullptr || size != sizeof(port_info))
		return B_BAD_VALUE;
	std::shared_ptr<Port> port = Lookup(id);
	if (port == nullptr)
		return B_BAD_PORT_ID;
	std::lock_guard<std::mutex> lock(port->mu);
	if (port->deleted)
		return B_BAD_PORT_ID;
	FillInfo(*port, info);
	return B_OK;
}

extern "C" status_t
_get_next_port_info(team_id team, int32* cookie, port_info* info, size_t size)
{
	if (info == nullptr || size != sizeof(port_info) || cookie == nullptr
		|| team < 0)
		return B_BAD_VALUE;

	team_id self = ::getpid();
	if (team != 0 && team != self) {
		if (!TeamExists(team))
			return B_BAD_TEAM_ID;
		return B_BAD_PORT_ID;
	}

	int32 seen = 0;
	int32 want = *cookie;
	int32_t cursor = 0;
	while (std::shared_ptr<Port> port = Reg().ports.NextAfter(&cursor)) {
		std::lock_guard<std::mutex> lock(port->mu);
		if (port->deleted || port->closed)
			continue;
		if (seen == want) {
			FillInfo(*port, info);
			*cookie = seen + 1;
			return B_OK;
		}
		++seen;
	}
	return B_BAD_PORT_ID;
}

extern "C" status_t
set_port_owner(port_id id, team_id team)
{
	if (id < 0)
		return B_BAD_PORT_ID;
	std::shared_ptr<Port> port = Lookup(id);
	if (port == nullptr)
		return B_BAD_PORT_ID;

	std::lock_guard<std::mutex> lock(port->mu);
	if (port->deleted)
		return B_BAD_PORT_ID;
	if (team == port->owner || team == B_CURRENT_TEAM)
		return B_OK;
	if (team < 0)
		return B_BAD_TEAM_ID;
	// Ports die with the process. There is no cross-team transfer.
	return B_NOT_SUPPORTED;
}
