/*
 * First-run setup and the later account desk. The same window.
 * A non-admin sees only the three fields for their own password.
 */
#ifndef KANSO_USERS_WINDOW_H
#define KANSO_USERS_WINDOW_H


#include <String.h>
#include <Window.h>


class AccountItem;
class BButton;
class BListView;
class BStringView;
class BTextControl;

enum account_mode {
	kAccountSetup,
	kAccountAdmin,
	kAccountSelf,
	kAccountOffline
};

static const uint32 kMsgAdd = 'uadd';
static const uint32 kMsgRemove = 'urem';
static const uint32 kMsgLower = 'ulow';
static const uint32 kMsgOwn = 'uown';
static const uint32 kMsgFinish = 'ufin';
static const uint32 kMsgSelect = 'usel';


class UsersWindow : public BWindow {
public:
								UsersWindow(account_mode mode,
									const char* session);
	virtual						~UsersWindow();

	virtual	bool				QuitRequested();
	virtual	void				MessageReceived(BMessage* message);

private:
			void				_BuildSetup();
			void				_BuildAdmin();
			void				_BuildSelf();
			void				_BuildOffline();
			void				_Hide(BTextControl* field);
			bool				_Reload();
			void				_SyncSelection();
			void				_Say(const char* text);
			AccountItem*		_Selected();
			void				_OnAdd();
			void				_OnRemove();
			void				_OnLower();
			void				_OnOwn();
			void				_OnFinish();

			account_mode		fMode;
			BString				fSession;
			BListView*			fList;
			BTextControl*		fAdminName;
			BTextControl*		fAdminPass;
			BTextControl*		fAdminAgain;
			BTextControl*		fAddName;
			BTextControl*		fAddPass;
			BTextControl*		fAddAgain;
			BTextControl*		fLowerPass;
			BTextControl*		fLowerAgain;
			BTextControl*		fOwnCurrent;
			BTextControl*		fOwnPass;
			BTextControl*		fOwnAgain;
			BButton*			fRemove;
			BButton*			fSetPassword;
			BStringView*		fStatus;
};


#endif
