/*
 * One DHCP client for one interface. Link up starts it. Link down
 * stops it. There is no IFM_ACTIVE: the caller uses HasLink().
 * Original Kanso authors: Axel Dörfler, Alexander von Gluck. MIT license.
 */
#ifndef KANSO_AUTOCONFIG_LOOPER_H
#define KANSO_AUTOCONFIG_LOOPER_H

#include <String.h>

class DHCPClient;
class NetServer;


class AutoconfigLooper {
public:
								AutoconfigLooper(NetServer* server,
									const char* device);
								~AutoconfigLooper();

			void				LinkUp();
			void				LinkDown();

private:
			NetServer*			fServer;
			BString				fDevice;
			DHCPClient*			fClient;
};

#endif
