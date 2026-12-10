#include "InputProtocolEventStream.h"

#include <new>
#include <string.h>

#include <errno.h>
#include <poll.h>
#include <sys/eventfd.h>
#include <sys/socket.h>
#include <unistd.h>

#include <TypeConstants.h>


InputProtocolEventStream::InputProtocolEventStream()
	:
	fLatestMouseMoved(NULL),
	fListen(-1),
	fConn(-1),
	fQuitFd(-1),
	fScreenWidth(0),
	fScreenHeight(0),
	fQuitting(false),
	fScreenValid(false)
{
	fQuitFd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
	BindService();
}


InputProtocolEventStream::InputProtocolEventStream(int connectedFd)
	:
	fLatestMouseMoved(NULL),
	fListen(-1),
	fConn(connectedFd),
	fQuitFd(-1),
	fScreenWidth(0),
	fScreenHeight(0),
	fQuitting(false),
	fScreenValid(false)
{
	fQuitFd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
}


InputProtocolEventStream::~InputProtocolEventStream()
{
	DropClient();
	if (fListen >= 0)
		close(fListen);
	if (fQuitFd >= 0)
		close(fQuitFd);
}


bool
InputProtocolEventStream::BindService()
{
	int fd = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
	if (fd < 0)
		return false;

	sockaddr_un addr;
	socklen_t len = kanso_input_socket_address(&addr, getuid());
	if (len == 0 || bind(fd, (sockaddr*)&addr, len) < 0 || listen(fd, 1) < 0) {
		close(fd);
		return false;
	}
	fListen = fd;
	return true;
}


bool
InputProtocolEventStream::IsValid()
{
	return fListen >= 0 || fConn >= 0;
}


void
InputProtocolEventStream::SendQuit()
{
	fQuitting = true;
	if (fQuitFd >= 0) {
		uint64_t one = 1;
		ssize_t wrote = write(fQuitFd, &one, sizeof(one));
		(void)wrote;
	}
}


void
InputProtocolEventStream::DropClient()
{
	if (fConn >= 0)
		close(fConn);
	fConn = -1;
}


void
InputProtocolEventStream::SendScreen()
{
	if (fConn < 0 || !fScreenValid)
		return;
	kanso_input_screen packet;
	memset(&packet, 0, sizeof(packet));
	packet.magic = KANSO_INPUT_SCREEN_MAGIC;
	packet.version = KANSO_INPUT_VERSION;
	packet.type = KANSO_INPUT_SCREEN_BOUNDS;
	packet.width = fScreenWidth;
	packet.height = fScreenHeight;
	ssize_t sent = send(fConn, &packet, sizeof(packet), MSG_NOSIGNAL);
	if (sent != (ssize_t)sizeof(packet))
		DropClient();
}


void
InputProtocolEventStream::UpdateScreenBounds(BRect bounds)
{
	fScreenWidth = (int32)bounds.IntegerWidth() + 1;
	fScreenHeight = (int32)bounds.IntegerHeight() + 1;
	if (fScreenWidth < 1)
		fScreenWidth = 1;
	if (fScreenHeight < 1)
		fScreenHeight = 1;
	fScreenValid = true;
	SendScreen();
}


void
InputProtocolEventStream::Accept()
{
	if (fListen < 0)
		return;
	int fd = accept4(fListen, NULL, NULL, SOCK_CLOEXEC | SOCK_NONBLOCK);
	if (fd < 0)
		return;
	DropClient();
	fConn = fd;
	SendScreen();
}


void
InputProtocolEventStream::NoteMouseMoved(BMessage* message)
{
	if (message != NULL && message->what == B_MOUSE_MOVED)
		fLatestMouseMoved = message;
}


void
InputProtocolEventStream::Enqueue(const kanso_input_event& event)
{
	if (event.bytes_len > 6)
		return;

	BMessage* message = new(std::nothrow) BMessage(event.what);
	if (message == NULL)
		return;

	message->AddInt64("when", event.when_us);
	message->AddInt32("modifiers", (int32)event.modifiers);

	bool keyEvent = event.what == B_KEY_DOWN || event.what == B_KEY_UP
		|| event.what == B_UNMAPPED_KEY_DOWN || event.what == B_UNMAPPED_KEY_UP;
	bool mouseEvent = event.what == B_MOUSE_MOVED || event.what == B_MOUSE_DOWN
		|| event.what == B_MOUSE_UP || event.what == B_MOUSE_WHEEL_CHANGED;

	if (event.what == B_MODIFIERS_CHANGED)
		message->AddInt32("be:old_modifiers", event.old_modifiers);
	if (keyEvent)
		message->AddInt32("key", (int32)event.key);
	if (event.raw_char != -1)
		message->AddInt32("raw_char", event.raw_char);
	if (event.key_repeat != 0)
		message->AddInt32("be:key_repeat", event.key_repeat);
	if (mouseEvent)
		message->AddInt32("buttons", event.buttons);
	if (event.what == B_MOUSE_DOWN && event.clicks != 0)
		message->AddInt32("clicks", event.clicks);
	if (event.what == B_MOUSE_MOVED) {
		message->AddInt32("be:delta_x", event.delta_x);
		message->AddInt32("be:delta_y", event.delta_y);
		message->AddInt32("x", event.delta_x);
		message->AddInt32("y", event.delta_y);
	}
	if (mouseEvent)
		message->AddPoint("where", BPoint(event.where_x, event.where_y));
	if (event.what == B_MOUSE_WHEEL_CHANGED) {
		message->AddFloat("be:wheel_delta_x", event.wheel_x);
		message->AddFloat("be:wheel_delta_y", event.wheel_y);
	}
	if (event.bytes_len > 0) {
		char text[7];
		memcpy(text, event.bytes, event.bytes_len);
		text[event.bytes_len] = '\0';
		message->AddData("bytes", B_STRING_TYPE, text,
			(ssize_t)event.bytes_len + 1);
		for (uint8_t i = 0; i < event.bytes_len; i++)
			message->AddInt8("byte", (int8)event.bytes[i]);
	}
	if (keyEvent)
		message->AddData("states", B_UINT8_TYPE, event.states,
			(ssize_t)sizeof(event.states));

	NoteMouseMoved(message);
	fEvents.AddMessage(message);
}


void
InputProtocolEventStream::ReadPacket()
{
	if (fConn < 0)
		return;

	uint8_t buffer[12 + KANSO_INPUT_MAX_BATCH * sizeof(kanso_input_event)];
	ssize_t got = recv(fConn, buffer, sizeof(buffer), 0);
	if (got == 0 || (got < 0 && errno != EAGAIN && errno != EWOULDBLOCK)) {
		DropClient();
		return;
	}
	if (got < (ssize_t)sizeof(kanso_input_batch_header))
		return;

	kanso_input_batch_header header;
	memcpy(&header, buffer, sizeof(header));
	if (header.magic != KANSO_INPUT_BATCH_MAGIC)
		return;
	if (header.version != KANSO_INPUT_VERSION)
		return;
	if (header.count == 0 || header.count > KANSO_INPUT_MAX_BATCH)
		return;
	ssize_t need = (ssize_t)sizeof(header)
		+ (ssize_t)header.count * (ssize_t)sizeof(kanso_input_event);
	if (got < need)
		return;

	const uint8_t* cursor = buffer + sizeof(header);
	for (uint16_t i = 0; i < header.count; i++) {
		kanso_input_event event;
		memcpy(&event, cursor, sizeof(event));
		cursor += sizeof(event);
		Enqueue(event);
	}
}


bool
InputProtocolEventStream::Pop(BMessage** _event)
{
	if (_event == NULL || fEvents.IsEmpty())
		return false;
	*_event = fEvents.NextMessage();
	return true;
}


void
InputProtocolEventStream::DiscardQueued()
{
	while (!fEvents.IsEmpty())
		delete fEvents.NextMessage();
	fLatestMouseMoved = NULL;
}


bool
InputProtocolEventStream::GetNextEvent(BMessage** _event)
{
	if (_event == NULL)
		return false;

	for (;;) {
		if (fQuitting)
			return false;
		if (Pop(_event))
			return true;
		if (fConn < 0 && fListen < 0)
			return false;

		pollfd fds[3];
		int count = 0;
		int quitIndex = -1;
		int listenIndex = -1;
		int connIndex = -1;
		if (fQuitFd >= 0) {
			quitIndex = count;
			fds[count].fd = fQuitFd;
			fds[count].events = POLLIN;
			fds[count].revents = 0;
			count++;
		}
		if (fConn >= 0) {
			connIndex = count;
			fds[count].fd = fConn;
			fds[count].events = POLLIN;
			fds[count].revents = 0;
			count++;
		} else if (fListen >= 0) {
			listenIndex = count;
			fds[count].fd = fListen;
			fds[count].events = POLLIN;
			fds[count].revents = 0;
			count++;
		}
		if (count == 0)
			return false;

		int rc = poll(fds, count, -1);
		if (rc < 0) {
			if (errno == EINTR)
				continue;
			return false;
		}
		if (quitIndex >= 0 && (fds[quitIndex].revents & POLLIN) != 0)
			return false;
		if (listenIndex >= 0 && (fds[listenIndex].revents & POLLIN) != 0)
			Accept();
		if (connIndex >= 0 && (fds[connIndex].revents & (POLLIN | POLLHUP)) != 0)
			ReadPacket();
	}
}


status_t
InputProtocolEventStream::InsertEvent(BMessage* event)
{
	if (event == NULL)
		return B_BAD_VALUE;
	NoteMouseMoved(event);
	fEvents.AddMessage(event);
	return B_OK;
}


BMessage*
InputProtocolEventStream::PeekLatestMouseMoved()
{
	return fLatestMouseMoved;
}
