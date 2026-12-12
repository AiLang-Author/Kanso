#ifndef KANSO_USERS_H
#define KANSO_USERS_H


#include <Application.h>


class Users : public BApplication {
public:
								Users();
	virtual						~Users();

	virtual	void				ReadyToRun();
};


#endif
