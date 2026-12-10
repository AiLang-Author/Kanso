#include "SettingsWindow.h"

#include "ProcSwaps.h"

#include <Alert.h>
#include <Application.h>
#include <Button.h>
#include <Catalog.h>
#include <ColumnListView.h>
#include <ColumnTypes.h>
#include <File.h>
#include <FindDirectory.h>
#include <LayoutBuilder.h>
#include <Path.h>
#include <String.h>
#include <StringForSize.h>
#include <StringView.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "VirtualMemory"


SettingsWindow::SettingsWindow()
	:
	BWindow(BRect(80, 80, 720, 460),
		B_TRANSLATE_SYSTEM_NAME("VirtualMemory"), B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
	fList(nullptr),
	fStatus(nullptr)
{
	fList = new BColumnListView(BRect(0, 0, 1, 1), "swaps", B_FOLLOW_ALL, 0,
		B_NO_BORDER, true);
	fList->AddColumn(new BStringColumn(B_TRANSLATE("File"), 260, 80, 2000,
		B_TRUNCATE_MIDDLE), 0);
	fList->AddColumn(new BStringColumn(B_TRANSLATE("Type"), 90, 40, 200,
		B_TRUNCATE_END), 1);
	fList->AddColumn(new BStringColumn(B_TRANSLATE("Size"), 90, 40, 200,
		B_TRUNCATE_END), 2);
	fList->AddColumn(new BStringColumn(B_TRANSLATE("Used"), 90, 40, 200,
		B_TRUNCATE_END), 3);
	fList->AddColumn(new BStringColumn(B_TRANSLATE("Priority"), 70, 40, 160,
		B_TRUNCATE_END), 4);

	BStringView* notice = new BStringView("notice",
		B_TRANSLATE("Read-only. Creating or removing swap needs swapon, swapoff, and mkswap through a privileged helper, and that helper is not installed."));
	fStatus = new BStringView("status", "");
	BButton* change = new BButton("change", B_TRANSLATE("Change swap"),
		new BMessage(kMsgChangeSwap));
	change->SetEnabled(false);

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_SMALL_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(notice)
		.Add(fList)
		.AddGroup(B_HORIZONTAL)
			.Add(fStatus)
			.AddGlue()
			.Add(change)
		.End();

	_LoadSwaps();

	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) == B_OK) {
		path.Append("VirtualMemory_settings");
		BFile file(path.Path(), B_READ_ONLY);
		BMessage settings;
		BRect frame;
		if (file.InitCheck() == B_OK && settings.Unflatten(&file) == B_OK
			&& settings.FindRect("window_frame", &frame) == B_OK) {
			MoveTo(frame.LeftTop());
			ResizeTo(frame.Width(), frame.Height());
		}
	}
}


SettingsWindow::~SettingsWindow()
{
}


bool
SettingsWindow::QuitRequested()
{
	_SaveFrame();
	be_app->PostMessage(B_QUIT_REQUESTED);
	return true;
}


void
SettingsWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgChangeSwap:
		{
			status_t status = _ChangeSwap();
			if (status != B_OK) {
				BAlert* alert = new BAlert("swap",
					B_TRANSLATE("Swap was not changed. swapon, swapoff, and mkswap need a privileged helper, and that helper is not installed."),
					B_TRANSLATE("OK"));
				alert->SetFlags(alert->Flags() | B_CLOSE_ON_ESCAPE);
				alert->Go(nullptr);
			}
			break;
		}
		default:
			BWindow::MessageReceived(message);
			break;
	}
}


void
SettingsWindow::_LoadSwaps()
{
	FILE* file = fopen("/proc/swaps", "r");
	if (file == nullptr) {
		fStatus->SetText(strerror(errno));
		return;
	}
	std::string text;
	char buf[512];
	while (fgets(buf, sizeof(buf), file) != nullptr)
		text.append(buf);
	fclose(file);

	std::vector<ProcSwap> rows = parse_proc_swaps(text);
	if (rows.empty()) {
		fStatus->SetText(B_TRANSLATE("No swap space is listed in /proc/swaps."));
		return;
	}
	for (const ProcSwap& row : rows) {
		BRow* line = new BRow();
		char size[32];
		char used[32];
		char priority[32];
		string_for_size(static_cast<double>(row.sizeKiB) * 1024.0, size,
			sizeof(size));
		string_for_size(static_cast<double>(row.usedKiB) * 1024.0, used,
			sizeof(used));
		snprintf(priority, sizeof(priority), "%d", row.priority);
		line->SetField(new BStringField(row.filename.c_str()), 0);
		line->SetField(new BStringField(row.type.c_str()), 1);
		line->SetField(new BStringField(size), 2);
		line->SetField(new BStringField(used), 3);
		line->SetField(new BStringField(priority), 4);
		fList->AddRow(line);
	}
	BString count(B_TRANSLATE("Swap entries: "));
	count << static_cast<int>(rows.size());
	fStatus->SetText(count);
}


status_t
SettingsWindow::_SaveFrame()
{
	BPath path;
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &path);
	if (status != B_OK)
		return status;
	path.Append("VirtualMemory_settings");
	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status = file.InitCheck();
	if (status != B_OK)
		return status;
	BMessage settings('vmin');
	status = settings.AddRect("window_frame", Frame());
	if (status == B_OK)
		status = settings.Flatten(&file);
	return status;
}


status_t
SettingsWindow::_ChangeSwap()
{
	// A Time-style privileged helper is not installed. Do not write a
	// Kanso kernel settings file and do not report success.
	return B_NOT_ALLOWED;
}
