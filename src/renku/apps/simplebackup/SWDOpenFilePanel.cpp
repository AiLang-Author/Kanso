#include "SWDOpenFilePanel.h"

SWDOpenFilePanel::SWDOpenFilePanel(BMessenger* target,
							entry_ref *panel_directory,
							uint32 node_flavors,
							bool allow_multiple_selection,
							BMessage *messge,
							BRefFilter *filter,
							bool modal,
							bool hide_when_done)
	:BFilePanel(B_OPEN_PANEL, target, panel_directory, node_flavors,
				allow_multiple_selection, messge, filter, modal, hide_when_done)
	,BHandler("SelectWorkingDirectoryOpenPanel")
	,button_command(0), hide_on_SWD(true)
{	Window()->Lock();
	Window()->AddHandler(this);
	SetButtonLabel(B_DEFAULT_BUTTON, "Select");
	BView *panelView = Window()->KeyMenuBar();
//	BRect viewRect(panelView->FindView("cancel button")->Frame());
//	viewRect.left = 10;  viewRect.right = viewRect.left + be_plain_font->StringWidth("Select Current Directory") + 20;
	currentDirB = new BButton("select current","Select Current Directory",
							new BMessage(CURRENT_S));
	BLayoutBuilder::Group<>(panelView, B_HORIZONTAL, 0)
		//.AddGlue()
		.Add(currentDirB)
		//.AddGlue()
		;
	BSize viewSize=panelView->MinSize();
	viewSize.height+=75;
	panelView->SetExplicitMinSize(viewSize);

	currentDirB->SetTarget(this);
	Window()->Unlock();
}
void SWDOpenFilePanel::MessageReceived(BMessage *msg)
{	switch (msg->what)
	{	case CURRENT_S: {
			BMessage selmsg(button_command);
			entry_ref dir_ref;
			GetPanelDirectory(&dir_ref);
			selmsg.AddRef("refs", &dir_ref);
			if(hide_on_SWD) Hide();
			Messenger().SendMessage(&selmsg);
			break; }
		default:
			BHandler::MessageReceived(msg);
			break;
	}
}