/*
 * Copyright 2015, Haiku, Inc. All Rights Reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef _NETWORK_ROUTE_H
#define _NETWORK_ROUTE_H

#include <sys/socket.h>

#include <ObjectList.h>
#include <SupportDefs.h>

/* In-memory route record for BNetworkRoute. Not an ioctl argument.
   RENKU-TODO(NET): Haiku SIOCGRTTABLE returns this inside struct ifreq.
   That ioctl is not issued. Linux routes are rtnetlink / struct rtentry.
   The RTF_* values below are Haiku's. They are stored on the record and
   are not passed to a Linux SIOCADDRT. */
struct route_entry {
	struct sockaddr*	destination;
	struct sockaddr*	mask;
	struct sockaddr*	gateway;
	struct sockaddr*	source;
	uint32				flags;
	uint32				mtu;
};

#ifndef RTF_UP
#define RTF_UP			0x00000001
#endif
#ifndef RTF_GATEWAY
#define RTF_GATEWAY		0x00000002
#endif
#ifndef RTF_HOST
#define RTF_HOST		0x00000004
#endif
#ifndef RTF_REJECT
#define RTF_REJECT		0x00000008
#endif
#ifndef RTF_DYNAMIC
#define RTF_DYNAMIC		0x00000010
#endif
#ifndef RTF_MODIFIED
#define RTF_MODIFIED	0x00000020
#endif
#ifndef RTF_DEFAULT
#define RTF_DEFAULT		0x00000080
#endif
#ifndef RTF_STATIC
#define RTF_STATIC		0x00000800
#endif
#ifndef RTF_BLACKHOLE
#define RTF_BLACKHOLE	0x00001000
#endif
#ifndef RTF_LOCAL
#define RTF_LOCAL		0x00200000
#endif


class BNetworkRoute {
public:
								BNetworkRoute();
								~BNetworkRoute();

		status_t				SetTo(const BNetworkRoute& other);
		status_t				SetTo(const route_entry& routeEntry);

		void					Adopt(BNetworkRoute& other);

		const route_entry&		RouteEntry() const;

		const sockaddr*			Destination() const;
		status_t				SetDestination(const sockaddr& destination);
		void					UnsetDestination();

		const sockaddr*			Mask() const;
		status_t				SetMask(const sockaddr& mask);
		void					UnsetMask();

		const sockaddr*			Gateway() const;
		status_t				SetGateway(const sockaddr& gateway);
		void					UnsetGateway();

		const sockaddr*			Source() const;
		status_t				SetSource(const sockaddr& source);
		void					UnsetSource();

		uint32					Flags() const;
		void					SetFlags(uint32 flags);

		uint32					MTU() const;
		void					SetMTU(uint32 mtu);

		int						AddressFamily() const;

static	status_t				GetDefaultRoute(int family,
									const char* interfaceName,
									BNetworkRoute& route);
static	status_t				GetDefaultGateway(int family,
									const char* interfaceName,
									sockaddr& gateway);

static	status_t				GetRoutes(int family,
									BObjectList<BNetworkRoute, true>& routes);
static	status_t				GetRoutes(int family, const char* interfaceName,
									BObjectList<BNetworkRoute, true>& routes);
static	status_t				GetRoutes(int family, const char* interfaceName,
									uint32 filterFlags,
									BObjectList<BNetworkRoute, true>& routes);

private:
								BNetworkRoute(const BNetworkRoute& other);
									// unimplemented to disallow copying

		status_t				_AllocateAndSetAddress(const sockaddr& from,
									sockaddr*& to);
		void					_FreeAndUnsetAddress(sockaddr*& address);

		route_entry				fRouteEntry;
};

#endif	// _NETWORK_ROUTE_H
