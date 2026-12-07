#include "AutoconfigClient.h"


AutoconfigClient::AutoconfigClient(const char* device)
	:
	fDevice(device != NULL ? device : "")
{
}


AutoconfigClient::~AutoconfigClient()
{
}
