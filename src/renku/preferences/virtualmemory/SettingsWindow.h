/*
 * Read-only swap list. Haiku's driver-settings writer is not used: it
 * would report success without changing Linux swap.
 */
#ifndef SETTINGS_WINDOW_H
#define SETTINGS_WINDOW_H


#include <Window.h>

class BColumnListView;
class BStringView;

static const uint32 kMsgChangeSwap = 'swch';


class SettingsWindow : public BWindow {
public:
								SettingsWindow();
	virtual						~SettingsWindow();

	virtual bool				QuitRequested();
	virtual void				MessageReceived(BMessage* message);

private:
			void				_LoadSwaps();
			status_t			_SaveFrame();
			status_t			_ChangeSwap();

			BColumnListView*	fList;
			BStringView*		fStatus;
};


#endif
