#include "Users.h"

#include "Accounts.h"
#include "UsersWindow.h"

#include <cstdlib>
#include <cstring>
#include <unistd.h>


Users::Users()
	:
	BApplication("application/x-vnd.Kanso-Users")
{
}


Users::~Users()
{
}


void
Users::ReadyToRun()
{
	const char* automatic = getenv("KANSO_ACCOUNTS_AUTO");
	bool launched = automatic != nullptr && automatic[0] != '\0'
		&& strcmp(automatic, "0") != 0;

	AccountStatus status = Accounts::Status();
	if (launched && (!status.ok || status.setup || !status.admin)) {
		usleep(600000);
		PostMessage(B_QUIT_REQUESTED);
		return;
	}

	account_mode mode = kAccountOffline;
	if (status.ok && status.admin && !status.setup)
		mode = kAccountSetup;
	else if (status.ok && status.admin)
		mode = kAccountAdmin;
	else if (status.ok)
		mode = kAccountSelf;

	UsersWindow* window = new UsersWindow(mode, status.name.c_str());
	window->Show();
}


int
main(int argc, char** argv)
{
	(void)argc;
	(void)argv;
	Users app;
	app.Run();
	return 0;
}
