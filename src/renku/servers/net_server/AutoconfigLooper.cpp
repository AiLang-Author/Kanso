#include "AutoconfigLooper.h"

#include <Message.h>
#include <NetServer.h>

#include "DHCPClient.h"
#include "RenkuNetServer.h"


AutoconfigLooper::AutoconfigLooper(NetServer* server, const char* device)
	:
	fServer(server),
	fDevice(device != NULL ? device : ""),
	fClient(NULL)
{
}


AutoconfigLooper::~AutoconfigLooper()
{
	LinkDown();
}


void
AutoconfigLooper::LinkUp()
{
	if (fClient != NULL || fServer == NULL)
		return;

	fClient = new DHCPClient(fServer, fDevice.String());
	if (fClient->Start() == B_OK)
		return;

	delete fClient;
	fClient = NULL;

	BMessage failed(kMsgAutoConfigureFailed);
	failed.AddString("device", fDevice.String());
	BMessage reply;
	fServer->Handle(failed, &reply);
}


void
AutoconfigLooper::LinkDown()
{
	delete fClient;
	fClient = NULL;
}
