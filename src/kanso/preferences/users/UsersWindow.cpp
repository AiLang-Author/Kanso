#include "UsersWindow.h"

#include "Accounts.h"

#include <Alert.h>
#include <Application.h>
#include <Button.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <ScrollView.h>
#include <StringItem.h>
#include <StringView.h>
#include <TextControl.h>

#include <cstring>


class AccountItem : public BStringItem {
public:
								AccountItem(const char* name, bool admin);
			const char*			AccountName() const;
			bool				IsAdmin() const;

private:
			BString				fName;
			bool				fAdmin;
};


AccountItem::AccountItem(const char* name, bool admin)
	:
	BStringItem(""),
	fName(name != nullptr ? name : ""),
	fAdmin(admin)
{
	BString label(fName);
	if (fAdmin)
		label << " (admin)";
	SetText(label.String());
}


const char*
AccountItem::AccountName() const
{
	return fName.String();
}


bool
AccountItem::IsAdmin() const
{
	return fAdmin;
}


namespace {

bool
Blank(const char* text)
{
	return text == nullptr || text[0] == '\0';
}


bool
Same(const char* a, const char* b)
{
	if (a == nullptr || b == nullptr)
		return false;
	return strcmp(a, b) == 0;
}


bool
IdentOk(const char* text)
{
	if (Blank(text))
		return false;
	size_t n = strlen(text);
	if (n > 48)
		return false;
	char first = text[0];
	bool lead = (first >= 'A' && first <= 'Z')
		|| (first >= 'a' && first <= 'z') || first == '_';
	if (!lead)
		return false;
	for (size_t i = 1; i < n; i++) {
		char c = text[i];
		bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')
			|| c == '_' || (c >= '0' && c <= '9');
		if (!ok)
			return false;
	}
	return true;
}


bool
PasswordOk(const char* pass, const char* again, BStringView* status)
{
	if (!Same(pass, again)) {
		if (status != nullptr)
			status->SetText("Those passwords do not match.");
		return false;
	}
	if (Blank(pass) || strlen(pass) > 64) {
		if (status != nullptr)
			status->SetText("That did not save.");
		return false;
	}
	return true;
}

}  // namespace


UsersWindow::UsersWindow(account_mode mode, const char* session)
	:
	BWindow(BRect(80, 60, 520, 640), "Users", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
	fMode(mode),
	fSession(session != nullptr ? session : ""),
	fList(nullptr),
	fAdminName(nullptr),
	fAdminPass(nullptr),
	fAdminAgain(nullptr),
	fAddName(nullptr),
	fAddPass(nullptr),
	fAddAgain(nullptr),
	fLowerPass(nullptr),
	fLowerAgain(nullptr),
	fOwnCurrent(nullptr),
	fOwnPass(nullptr),
	fOwnAgain(nullptr),
	fRemove(nullptr),
	fSetPassword(nullptr),
	fStatus(nullptr)
{
	if (mode == kAccountSetup)
		SetTitle("Set up this computer");
	else if (mode == kAccountSelf)
		SetTitle("Change password");

	fStatus = new BStringView("status", "");

	if (mode == kAccountSetup)
		_BuildSetup();
	else if (mode == kAccountAdmin)
		_BuildAdmin();
	else if (mode == kAccountSelf)
		_BuildSelf();
	else
		_BuildOffline();

	if (fList != nullptr) {
		fList->SetTarget(this);
		fList->SetSelectionMessage(new BMessage(kMsgSelect));
		_Reload();
	}
	ResizeToPreferred();
	CenterOnScreen();
}


UsersWindow::~UsersWindow()
{
}


bool
UsersWindow::QuitRequested()
{
	be_app->PostMessage(B_QUIT_REQUESTED);
	return true;
}


void
UsersWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgAdd:
			_OnAdd();
			break;
		case kMsgRemove:
			_OnRemove();
			break;
		case kMsgLower:
			_OnLower();
			break;
		case kMsgOwn:
			_OnOwn();
			break;
		case kMsgFinish:
			_OnFinish();
			break;
		case kMsgSelect:
			_SyncSelection();
			break;
		default:
			BWindow::MessageReceived(message);
			break;
	}
}


void
UsersWindow::_Hide(BTextControl* field)
{
	if (field != nullptr && field->TextView() != nullptr)
		field->TextView()->HideTyping(true);
}


void
UsersWindow::_BuildSetup()
{
	fAdminName = new BTextControl("admin-name", "Name:", "", nullptr);
	fAdminPass = new BTextControl("admin-pass", "Password:", "", nullptr);
	fAdminAgain = new BTextControl("admin-again", "Again:", "", nullptr);
	_Hide(fAdminPass);
	_Hide(fAdminAgain);

	fList = new BListView("accounts", B_SINGLE_SELECTION_LIST);
	fList->SetExplicitMinSize(BSize(280, 120));
	BScrollView* scroll = new BScrollView("accounts-scroll", fList,
		0, false, true);

	fAddName = new BTextControl("add-name", "Username:", "", nullptr);
	fAddPass = new BTextControl("add-pass", "Password:", "", nullptr);
	fAddAgain = new BTextControl("add-again", "Again:", "", nullptr);
	_Hide(fAddPass);
	_Hide(fAddAgain);

	BButton* add = new BButton("add", "Add", new BMessage(kMsgAdd));
	fRemove = new BButton("remove", "Remove", new BMessage(kMsgRemove));
	fRemove->SetEnabled(false);
	BButton* finish = new BButton("finish", "Finish", new BMessage(kMsgFinish));
	finish->MakeDefault(true);

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_SMALL_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(new BStringView("admin-label", "Administrator"))
		.Add(fAdminName)
		.Add(fAdminPass)
		.Add(fAdminAgain)
		.Add(new BStringView("people-label", "Other accounts"))
		.Add(scroll)
		.Add(fAddName)
		.Add(fAddPass)
		.Add(fAddAgain)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(add)
			.Add(fRemove)
		.End()
		.Add(fStatus)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(finish)
		.End();
}


void
UsersWindow::_BuildAdmin()
{
	fList = new BListView("accounts", B_SINGLE_SELECTION_LIST);
	fList->SetExplicitMinSize(BSize(280, 140));
	BScrollView* scroll = new BScrollView("accounts-scroll", fList,
		0, false, true);

	fAddName = new BTextControl("add-name", "Username:", "", nullptr);
	fAddPass = new BTextControl("add-pass", "Password:", "", nullptr);
	fAddAgain = new BTextControl("add-again", "Again:", "", nullptr);
	_Hide(fAddPass);
	_Hide(fAddAgain);
	BButton* add = new BButton("add", "Add", new BMessage(kMsgAdd));

	fLowerPass = new BTextControl("lower-pass", "New password:", "", nullptr);
	fLowerAgain = new BTextControl("lower-again", "Again:", "", nullptr);
	_Hide(fLowerPass);
	_Hide(fLowerAgain);
	fSetPassword = new BButton("set", "Set password", new BMessage(kMsgLower));
	fSetPassword->SetEnabled(false);
	fRemove = new BButton("remove", "Remove", new BMessage(kMsgRemove));
	fRemove->SetEnabled(false);

	fOwnCurrent = new BTextControl("own-current", "Current password:", "",
		nullptr);
	fOwnPass = new BTextControl("own-pass", "New password:", "", nullptr);
	fOwnAgain = new BTextControl("own-again", "Again:", "", nullptr);
	_Hide(fOwnCurrent);
	_Hide(fOwnPass);
	_Hide(fOwnAgain);
	BButton* change = new BButton("change", "Change", new BMessage(kMsgOwn));
	change->MakeDefault(true);

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_SMALL_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(scroll)
		.Add(new BStringView("add-label", "Add an account"))
		.Add(fAddName)
		.Add(fAddPass)
		.Add(fAddAgain)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(add)
		.End()
		.Add(new BStringView("lower-label", "Selected account"))
		.Add(fLowerPass)
		.Add(fLowerAgain)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(fSetPassword)
			.Add(fRemove)
		.End()
		.Add(new BStringView("own-label", "Your password"))
		.Add(fOwnCurrent)
		.Add(fOwnPass)
		.Add(fOwnAgain)
		.Add(fStatus)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(change)
		.End();
}


void
UsersWindow::_BuildSelf()
{
	fOwnCurrent = new BTextControl("own-current", "Current password:", "",
		nullptr);
	fOwnPass = new BTextControl("own-pass", "New password:", "", nullptr);
	fOwnAgain = new BTextControl("own-again", "Again:", "", nullptr);
	_Hide(fOwnCurrent);
	_Hide(fOwnPass);
	_Hide(fOwnAgain);
	BButton* change = new BButton("change", "Change", new BMessage(kMsgOwn));
	change->MakeDefault(true);

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_SMALL_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(fOwnCurrent)
		.Add(fOwnPass)
		.Add(fOwnAgain)
		.Add(fStatus)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(change)
		.End();
}


void
UsersWindow::_BuildOffline()
{
	fStatus->SetText("The account service did not answer.");
	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_SMALL_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(fStatus);
}


bool
UsersWindow::_Reload()
{
	if (fList == nullptr)
		return false;
	std::vector<AccountRow> rows;
	if (!Accounts::List(&rows)) {
		_Say("The account service did not answer.");
		return false;
	}
	fList->DeselectAll();
	fList->MakeEmpty();
	for (size_t i = 0; i < rows.size(); i++)
		fList->AddItem(new AccountItem(rows[i].name.c_str(), rows[i].admin));
	_SyncSelection();
	return true;
}


void
UsersWindow::_SyncSelection()
{
	AccountItem* item = _Selected();
	bool lower = false;
	if (item != nullptr) {
		bool chair = item->IsAdmin() || fSession == item->AccountName();
		lower = !chair;
	}
	if (fRemove != nullptr)
		fRemove->SetEnabled(lower);
	if (fSetPassword != nullptr)
		fSetPassword->SetEnabled(lower);
}


void
UsersWindow::_Say(const char* text)
{
	if (fStatus != nullptr)
		fStatus->SetText(text != nullptr ? text : "");
}


AccountItem*
UsersWindow::_Selected()
{
	if (fList == nullptr)
		return nullptr;
	int32 index = fList->CurrentSelection();
	if (index < 0)
		return nullptr;
	return static_cast<AccountItem*>(fList->ItemAt(index));
}


void
UsersWindow::_OnAdd()
{
	if (fAddName == nullptr)
		return;
	const char* name = fAddName->Text();
	const char* pass = fAddPass->Text();
	const char* again = fAddAgain->Text();
	if (!IdentOk(name)) {
		_Say("Enter a name.");
		return;
	}
	if (!PasswordOk(pass, again, fStatus))
		return;
	if (!Accounts::Add(name, pass)) {
		_Say("That did not save.");
		return;
	}
	fAddName->SetText("");
	fAddPass->SetText("");
	fAddAgain->SetText("");
	if (!_Reload())
		return;
	_Say("Added.");
}


void
UsersWindow::_OnRemove()
{
	AccountItem* item = _Selected();
	if (item == nullptr)
		return;
	bool chair = item->IsAdmin() || fSession == item->AccountName();
	if (chair) {
		_Say("The administrator stays.");
		return;
	}
	BString text("Remove ");
	text << item->AccountName();
	text << "?";
	BAlert* alert = new BAlert("remove", text.String(), "Remove", "Cancel",
		nullptr, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
	alert->SetShortcut(1, B_ESCAPE);
	if (alert->ButtonAt(1) != nullptr)
		alert->SetDefaultButton(alert->ButtonAt(1));
	int32 which = alert->Go();
	if (which != 0)
		return;
	if (!Accounts::Remove(item->AccountName())) {
		_Say("That did not save.");
		return;
	}
	if (!_Reload())
		return;
	_Say("Removed.");
}


void
UsersWindow::_OnLower()
{
	AccountItem* item = _Selected();
	if (item == nullptr || fLowerPass == nullptr)
		return;
	bool chair = item->IsAdmin() || fSession == item->AccountName();
	if (chair) {
		_Say("The administrator stays.");
		return;
	}
	const char* pass = fLowerPass->Text();
	const char* again = fLowerAgain->Text();
	if (!PasswordOk(pass, again, fStatus))
		return;
	if (!Accounts::SetLower(item->AccountName(), pass)) {
		_Say("That did not save.");
		return;
	}
	fLowerPass->SetText("");
	fLowerAgain->SetText("");
	_Say("Password changed.");
}


void
UsersWindow::_OnOwn()
{
	if (fOwnCurrent == nullptr)
		return;
	const char* current = fOwnCurrent->Text();
	const char* pass = fOwnPass->Text();
	const char* again = fOwnAgain->Text();
	if (Blank(current)) {
		_Say("That did not save.");
		return;
	}
	if (!PasswordOk(pass, again, fStatus))
		return;
	if (!Accounts::SetOwn(current, pass)) {
		_Say("That did not save.");
		return;
	}
	fOwnCurrent->SetText("");
	fOwnPass->SetText("");
	fOwnAgain->SetText("");
	_Say("Password changed.");
}


void
UsersWindow::_OnFinish()
{
	if (fAdminName == nullptr)
		return;
	const char* name = fAdminName->Text();
	const char* pass = fAdminPass->Text();
	const char* again = fAdminAgain->Text();
	if (!IdentOk(name)) {
		_Say("Enter a name.");
		return;
	}
	if (!PasswordOk(pass, again, fStatus))
		return;
	if (!Accounts::Finish(name, pass)) {
		_Say("That did not save.");
		return;
	}
	fAdminPass->SetText("");
	fAdminAgain->SetText("");
	BString text("The next sign-in uses ");
	text << name;
	text << " and the password you just set.";
	BAlert* alert = new BAlert("done", text.String(), "OK");
	alert->SetFlags(alert->Flags() | B_CLOSE_ON_ESCAPE);
	alert->Go();
	be_app->PostMessage(B_QUIT_REQUESTED);
}
