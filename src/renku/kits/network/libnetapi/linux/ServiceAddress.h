/*
 * net_server discovery. IPC_TRANSPORT section 4: abstract
 * \0renku/<uid>/service/net_server. The kernel drops the name when
 * the process exits.
 */
#ifndef RENKU_SERVICE_ADDRESS_H
#define RENKU_SERVICE_ADDRESS_H

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

inline socklen_t
renku_net_server_address(struct sockaddr_un* address, uid_t uid)
{
	memset(address, 0, sizeof(*address));
	address->sun_family = AF_UNIX;
	char suffix[80];
	int length = snprintf(suffix, sizeof(suffix),
		"renku/%u/service/net_server", (unsigned)uid);
	if (length <= 0 || length >= (int)sizeof(suffix))
		return 0;
	if (1 + length > (int)sizeof(address->sun_path))
		return 0;
	address->sun_path[0] = '\0';
	memcpy(address->sun_path + 1, suffix, (size_t)length);
	return (socklen_t)(offsetof(struct sockaddr_un, sun_path) + 1 + length);
}

#endif
