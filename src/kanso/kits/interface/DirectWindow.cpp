#include <DirectWindow.h>

#include <stdio.h>

// Indirect BDirectWindow. Kanso has no client framebuffer mapping, so the
// direct-mode calls return an error and do not scan out. Drawing goes
// through BGLView's bitmap.


BDirectWindow::BDirectWindow(BRect frame, const char* title, window_type type,
	uint32 flags, uint32 workspace)
	:
	BWindow(frame, title, type, flags, workspace)
{
}


BDirectWindow::BDirectWindow(BRect frame, const char* title, window_look look,
	window_feel feel, uint32 flags, uint32 workspace)
	:
	BWindow(frame, title, look, feel, flags, workspace)
{
}


BDirectWindow::~BDirectWindow()
{
}


void
BDirectWindow::Quit()
{
	BWindow::Quit();
}


void
BDirectWindow::DispatchMessage(BMessage* message, BHandler* handler)
{
	BWindow::DispatchMessage(message, handler);
}


void
BDirectWindow::MessageReceived(BMessage* message)
{
	BWindow::MessageReceived(message);
}


void
BDirectWindow::FrameMoved(BPoint newPosition)
{
	BWindow::FrameMoved(newPosition);
}


void
BDirectWindow::FrameResized(float newWidth, float newHeight)
{
	BWindow::FrameResized(newWidth, newHeight);
}


void
BDirectWindow::WorkspacesChanged(uint32 oldWorkspaces, uint32 newWorkspaces)
{
	BWindow::WorkspacesChanged(oldWorkspaces, newWorkspaces);
}


void
BDirectWindow::WorkspaceActivated(int32 workspaceIndex, bool state)
{
	BWindow::WorkspaceActivated(workspaceIndex, state);
}


void
BDirectWindow::Minimize(bool minimize)
{
	BWindow::Minimize(minimize);
}


void
BDirectWindow::Zoom(BPoint recPosition, float recWidth, float recHeight)
{
	BWindow::Zoom(recPosition, recWidth, recHeight);
}


void
BDirectWindow::ScreenChanged(BRect screenFrame, color_space depth)
{
	BWindow::ScreenChanged(screenFrame, depth);
}


void
BDirectWindow::MenusBeginning()
{
	BWindow::MenusBeginning();
}


void
BDirectWindow::MenusEnded()
{
	BWindow::MenusEnded();
}


void
BDirectWindow::WindowActivated(bool state)
{
	BWindow::WindowActivated(state);
}


void
BDirectWindow::Show()
{
	BWindow::Show();
}


void
BDirectWindow::Hide()
{
	BWindow::Hide();
}


BHandler*
BDirectWindow::ResolveSpecifier(BMessage* message, int32 index,
	BMessage* specifier, int32 what, const char* property)
{
	return BWindow::ResolveSpecifier(message, index, specifier, what, property);
}


status_t
BDirectWindow::GetSupportedSuites(BMessage* data)
{
	return BWindow::GetSupportedSuites(data);
}


status_t
BDirectWindow::Perform(perform_code code, void* arg)
{
	return BWindow::Perform(code, arg);
}


status_t
BDirectWindow::Archive(BMessage* data, bool deep) const
{
	return BWindow::Archive(data, deep);
}


void
BDirectWindow::DirectConnected(direct_buffer_info* info)
{
	(void)info;
	fprintf(stderr, "BDirectWindow::DirectConnected: no framebuffer access "
		"(B_NOT_SUPPORTED)\n");
}


status_t
BDirectWindow::GetClippingRegion(BRegion* region, BPoint* origin) const
{
	(void)region;
	(void)origin;
	return B_NOT_SUPPORTED;
}


status_t
BDirectWindow::SetFullScreen(bool enable)
{
	(void)enable;
	return B_UNSUPPORTED;
}


bool
BDirectWindow::IsFullScreen() const
{
	return false;
}


bool
BDirectWindow::SupportsWindowMode(screen_id id)
{
	(void)id;
	return false;
}


void
BDirectWindow::_ReservedDirectWindow1()
{
}


void
BDirectWindow::_ReservedDirectWindow2()
{
}


void
BDirectWindow::_ReservedDirectWindow3()
{
}


void
BDirectWindow::_ReservedDirectWindow4()
{
}


void
BDirectWindow::task_looper()
{
	BWindow::task_looper();
}


BMessage*
BDirectWindow::ConvertToMessage(void* raw, int32 code)
{
	return BWindow::ConvertToMessage(raw, code);
}
