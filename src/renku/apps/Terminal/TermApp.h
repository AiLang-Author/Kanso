#ifndef TERM_APP_H
#define TERM_APP_H

#include <Application.h>

class TermApp : public BApplication {
public:
								TermApp();

	virtual	void				ReadyToRun();
	virtual	void				MessageReceived(BMessage* message);

			void				NewWindow();
};

#endif
