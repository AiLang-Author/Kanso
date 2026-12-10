/*
 * Linux port of Kanso's AutoconfigClient. Not a BHandler: ports are
 * lane L6, and a BLooper would pull libkanso into the test library.
 * Original Kanso authors: Axel Dörfler. MIT license.
 */
#ifndef KANSO_AUTOCONFIG_CLIENT_H
#define KANSO_AUTOCONFIG_CLIENT_H

#include <String.h>
#include <SupportDefs.h>


class AutoconfigClient {
public:
								AutoconfigClient(const char* device);
	virtual						~AutoconfigClient();

	virtual	status_t			Start() = 0;
	virtual	void				Stop() = 0;

			const char*			Device() const { return fDevice.String(); }

private:
			BString				fDevice;
};

#endif
