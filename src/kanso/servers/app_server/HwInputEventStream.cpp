#include "HwInputEventStream.h"

#include "../../libs/hw/InputManager.h"

#include <new>

#include <errno.h>
#include <poll.h>
#include <sys/eventfd.h>
#include <unistd.h>


HwInputEventStream::HwInputEventStream(kanso::InputManager* manager)
	:
	fManager(manager),
	fLatestMouseMoved(NULL),
	fLastButtons(0),
	fQuitFd(-1),
	fQuitting(false)
{
	fQuitFd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
}


HwInputEventStream::~HwInputEventStream()
{
	if (fQuitFd >= 0)
		close(fQuitFd);
}


bool
HwInputEventStream::IsValid()
{
	if (fManager == NULL)
		return true;
	return fManager->Fd() >= 0;
}


void
HwInputEventStream::SendQuit()
{
	fQuitting = true;
	if (fQuitFd >= 0) {
		uint64_t one = 1;
		ssize_t wrote = write(fQuitFd, &one, sizeof(one));
		(void)wrote;
	}
}


void
HwInputEventStream::UpdateScreenBounds(BRect bounds)
{
	if (fManager == NULL)
		return;
	int width = (int)bounds.IntegerWidth() + 1;
	int height = (int)bounds.IntegerHeight() + 1;
	if (width < 1)
		width = 1;
	if (height < 1)
		height = 1;
	fManager->SetScreen(width, height);
}


void
HwInputEventStream::OnInput(const kanso::InputEvent& event, void* user)
{
	static_cast<HwInputEventStream*>(user)->HandleInput(event);
}


void
HwInputEventStream::NoteMouseMoved(BMessage* message)
{
	if (message != NULL && message->what == B_MOUSE_MOVED)
		fLatestMouseMoved = message;
}


void
HwInputEventStream::HandleInput(const kanso::InputEvent& event)
{
	BMessage* message = NULL;
	switch (event.type) {
		case kanso::InputEvent::KeyDown:
		case kanso::InputEvent::KeyUp:
			message = new(std::nothrow) BMessage(
				event.type == kanso::InputEvent::KeyDown
					? (uint32)B_KEY_DOWN : (uint32)B_KEY_UP);
			if (message == NULL)
				return;
			message->AddInt64("when", (int64)event.timeUs);
			message->AddInt32("key", (int32)event.kansoKey);
			message->AddInt32("modifiers", (int32)event.modifiers);
			break;

		case kanso::InputEvent::MouseMove:
		case kanso::InputEvent::MouseAbs:
			message = new(std::nothrow) BMessage(B_MOUSE_MOVED);
			if (message == NULL)
				return;
			message->AddInt64("when", (int64)event.timeUs);
			message->AddInt32("buttons", (int32)event.buttons);
			message->AddPoint("where", BPoint(event.absX, event.absY));
			message->AddInt32("be:delta_x", event.dx);
			message->AddInt32("be:delta_y", event.dy);
			message->AddInt32("x", event.dx);
			message->AddInt32("y", event.dy);
			fLastButtons = event.buttons;
			break;

		case kanso::InputEvent::MouseButton:
		{
			bool down = (event.buttons & ~fLastButtons) != 0;
			message = new(std::nothrow) BMessage(
				down ? (uint32)B_MOUSE_DOWN : (uint32)B_MOUSE_UP);
			if (message == NULL)
				return;
			message->AddInt64("when", (int64)event.timeUs);
			message->AddInt32("buttons", (int32)event.buttons);
			message->AddPoint("where", BPoint(event.absX, event.absY));
			if (down)
				message->AddInt32("clicks", 1);
			fLastButtons = event.buttons;
			break;
		}

		case kanso::InputEvent::Wheel:
			message = new(std::nothrow) BMessage(B_MOUSE_WHEEL_CHANGED);
			if (message == NULL)
				return;
			message->AddInt64("when", (int64)event.timeUs);
			message->AddInt32("buttons", (int32)event.buttons);
			message->AddPoint("where", BPoint(event.absX, event.absY));
			message->AddFloat("be:wheel_delta_x", (float)event.wheelX);
			message->AddFloat("be:wheel_delta_y", (float)event.wheelY);
			break;
	}

	if (message == NULL)
		return;
	NoteMouseMoved(message);
	fEvents.AddMessage(message);
}


void
HwInputEventStream::Drain()
{
	if (fManager == NULL || fManager->Fd() < 0)
		return;
	fManager->Dispatch(OnInput, this);
}


void
HwInputEventStream::DiscardQueued()
{
	while (!fEvents.IsEmpty())
		delete fEvents.NextMessage();
	fLatestMouseMoved = NULL;
}


bool
HwInputEventStream::Pop(BMessage** _event)
{
	if (_event == NULL || fEvents.IsEmpty())
		return false;
	*_event = fEvents.NextMessage();
	return true;
}


int
HwInputEventStream::ManagerFd() const
{
	if (fManager == NULL)
		return -1;
	return fManager->Fd();
}


bool
HwInputEventStream::GetNextEvent(BMessage** _event)
{
	if (_event == NULL)
		return false;

	for (;;) {
		if (fQuitting)
			return false;
		if (Pop(_event))
			return true;
		if (fManager == NULL || fManager->Fd() < 0)
			return false;

		pollfd fds[2];
		fds[0].fd = fManager->Fd();
		fds[0].events = POLLIN;
		fds[0].revents = 0;
		fds[1].fd = fQuitFd;
		fds[1].events = POLLIN;
		fds[1].revents = 0;
		int rc = poll(fds, fQuitFd >= 0 ? 2 : 1, -1);
		if (rc < 0) {
			if (errno == EINTR)
				continue;
			return false;
		}
		if (fQuitFd >= 0 && (fds[1].revents & POLLIN) != 0)
			return false;
		if ((fds[0].revents & POLLIN) != 0)
			fManager->Dispatch(OnInput, this);
	}
}


status_t
HwInputEventStream::InsertEvent(BMessage* event)
{
	if (event == NULL)
		return B_BAD_VALUE;
	NoteMouseMoved(event);
	fEvents.AddMessage(event);
	return B_OK;
}


BMessage*
HwInputEventStream::PeekLatestMouseMoved()
{
	return fLatestMouseMoved;
}
