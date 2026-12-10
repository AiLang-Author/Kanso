#include "TermApp.h"

#include "TermMessages.h"
#include "TermWindow.h"


TermApp::TermApp()
	:
	BApplication("application/x-vnd.Haiku-Terminal")
{
}


void
TermApp::ReadyToRun()
{
	if (CountWindows() == 0)
		NewWindow();
}


void
TermApp::MessageReceived(BMessage* message)
{
	if (message->what == kMsgNewWindow)
		NewWindow();
	else
		BApplication::MessageReceived(message);
}


void
TermApp::NewWindow()
{
	TermWindow* window = new TermWindow();
	window->Show();
}
