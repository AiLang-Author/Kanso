/*
 * Copyright 2015, Haiku, Inc. All Rights Reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef _NETWORK_ROUTE_H
#define _NETWORK_ROUTE_H

#include <net/route.h>
#include <sys/socket.h>

#include <ObjectList.h>
#include <SupportDefs.h>

/* In-memory route record. Not an ioctl argument and not passed to the
   kernel. flags is Linux rtm_flags from <net/route.h> (RTF_GATEWAY and
   the rest of that header). A default route is destination prefix
   length 0, not a flag bit. Adding a route sends rtm_flags 0; the
   gateway, prefix, and output interface are attributes. */
struct route_entry {
	struct sockaddr*	destination;
	struct sockaddr*	mask;
	struct sockaddr*	gateway;
	struct sockaddr*	source;
	uint32				flags;
	uint32				mtu;
};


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
