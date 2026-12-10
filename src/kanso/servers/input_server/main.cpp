#include "InputServer.h"


int
main(int /*argc*/, char** /*argv*/)
{
	InputServer* inputServer = new InputServer;
	inputServer->Run();
	delete inputServer;
	return 0;
}
