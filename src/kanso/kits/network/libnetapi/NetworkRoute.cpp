/*
 * Copyright 2013-2015 Haiku, Inc. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

#include <NetworkRoute.h>

#include <NetworkAddress.h>

#include <errno.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netpacket/packet.h>
#include <stdlib.h>
#include <string.h>

#include <new>
#include <vector>

#include "linux/Netlink.h"


static socklen_t
kanso_sockaddr_length(const sockaddr& address)
{
	switch (address.sa_family) {
		case AF_INET:
			return sizeof(sockaddr_in);
		case AF_INET6:
			return sizeof(sockaddr_in6);
		case AF_PACKET:
			return sizeof(sockaddr_ll);
		default:
			return 0;
	}
}


BNetworkRoute::BNetworkRoute()
{
	memset(&fRouteEntry, 0, sizeof(route_entry));
}


BNetworkRoute::~BNetworkRoute()
{
	UnsetDestination();
	UnsetMask();
	UnsetGateway();
	UnsetSource();
}


status_t
BNetworkRoute::SetTo(const BNetworkRoute& other)
{
	return SetTo(other.RouteEntry());
}


status_t
BNetworkRoute::SetTo(const route_entry& routeEntry)
{
	#define SET_ADDRESS(address, setFunction) \
		if (routeEntry.address != NULL) { \
			result = setFunction(*routeEntry.address); \
			if (result != B_OK) \
				return result; \
		}

	status_t result;
	SET_ADDRESS(destination, SetDestination)
	SET_ADDRESS(mask, SetMask)
	SET_ADDRESS(gateway, SetGateway)
	SET_ADDRESS(source, SetSource)

	SetFlags(routeEntry.flags);
	SetMTU(routeEntry.mtu);
	return B_OK;
}


void
BNetworkRoute::Adopt(BNetworkRoute& other)
{
	memcpy(&fRouteEntry, &other.fRouteEntry, sizeof(route_entry));
	memset(&other.fRouteEntry, 0, sizeof(route_entry));
}


const route_entry&
BNetworkRoute::RouteEntry() const
{
	return fRouteEntry;
}


const sockaddr*
BNetworkRoute::Destination() const
{
	return fRouteEntry.destination;
}


status_t
BNetworkRoute::SetDestination(const sockaddr& destination)
{
	return _AllocateAndSetAddress(destination, fRouteEntry.destination);
}


void
BNetworkRoute::UnsetDestination()
{
	_FreeAndUnsetAddress(fRouteEntry.destination);
}


const sockaddr*
BNetworkRoute::Mask() const
{
	return fRouteEntry.mask;
}


status_t
BNetworkRoute::SetMask(const sockaddr& mask)
{
	return _AllocateAndSetAddress(mask, fRouteEntry.mask);
}


void
BNetworkRoute::UnsetMask()
{
	_FreeAndUnsetAddress(fRouteEntry.mask);
}


const sockaddr*
BNetworkRoute::Gateway() const
{
	return fRouteEntry.gateway;
}


status_t
BNetworkRoute::SetGateway(const sockaddr& gateway)
{
	return _AllocateAndSetAddress(gateway, fRouteEntry.gateway);
}


void
BNetworkRoute::UnsetGateway()
{
	_FreeAndUnsetAddress(fRouteEntry.gateway);
}


const sockaddr*
BNetworkRoute::Source() const
{
	return fRouteEntry.source;
}


status_t
BNetworkRoute::SetSource(const sockaddr& source)
{
	return _AllocateAndSetAddress(source, fRouteEntry.source);
}


void
BNetworkRoute::UnsetSource()
{
	_FreeAndUnsetAddress(fRouteEntry.source);
}


uint32
BNetworkRoute::Flags() const
{
	return fRouteEntry.flags;
}


void
BNetworkRoute::SetFlags(uint32 flags)
{
	fRouteEntry.flags = flags;
}


uint32
BNetworkRoute::MTU() const
{
	return fRouteEntry.mtu;
}


void
BNetworkRoute::SetMTU(uint32 mtu)
{
	fRouteEntry.mtu = mtu;
}


int
BNetworkRoute::AddressFamily() const
{
	#define RETURN_FAMILY_IF_SET(address) \
		if (fRouteEntry.address != NULL \
			&& fRouteEntry.address->sa_family != AF_UNSPEC) { \
			return fRouteEntry.address->sa_family; \
		}

	RETURN_FAMILY_IF_SET(destination)
	RETURN_FAMILY_IF_SET(mask)
	RETURN_FAMILY_IF_SET(gateway)
	RETURN_FAMILY_IF_SET(source)

	return AF_UNSPEC;
}


static bool
IsDefault(const BNetworkRoute& route)
{
	const sockaddr* mask = route.Mask();
	if (mask == NULL || mask->sa_family == AF_UNSPEC)
		return true;
	BNetworkAddress parsed;
	parsed.SetTo(*mask);
	return parsed.PrefixLength() == 0;
}


status_t
BNetworkRoute::GetDefaultRoute(int family, const char* interfaceName,
	BNetworkRoute& route)
{
	BObjectList<BNetworkRoute, true> routes(1);
	status_t result = GetRoutes(family, interfaceName, 0, routes);
	if (result != B_OK)
		return result;

	for (int32 i = 0; i < routes.CountItems(); i++) {
		BNetworkRoute* item = routes.ItemAt(i);
		if (item != NULL && IsDefault(*item)) {
			route.Adopt(*item);
			return B_OK;
		}
	}
	return B_ENTRY_NOT_FOUND;
}


status_t
BNetworkRoute::GetDefaultGateway(int family, const char* interfaceName,
	sockaddr& gateway)
{
	BNetworkRoute route;
	status_t result = GetDefaultRoute(family, interfaceName, route);
	if (result != B_OK)
		return result;

	const sockaddr* defaultGateway = route.Gateway();
	if (defaultGateway == NULL)
		return B_ENTRY_NOT_FOUND;

	socklen_t length = kanso_sockaddr_length(*defaultGateway);
	if (length == 0)
		return B_UNSUPPORTED;
	memcpy(&gateway, defaultGateway, length);
	return B_OK;
}


status_t
BNetworkRoute::GetRoutes(int family, BObjectList<BNetworkRoute, true>& routes)
{
	return GetRoutes(family, NULL, 0, routes);
}


status_t
BNetworkRoute::GetRoutes(int family, const char* interfaceName,
	BObjectList<BNetworkRoute, true>& routes)
{
	return GetRoutes(family, interfaceName, 0, routes);
}


static status_t
FillAddress(BNetworkAddress& target, int family, const uint8* bytes, int length,
	bool wildcardWhenEmpty)
{
	if (length <= 0) {
		if (!wildcardWhenEmpty)
			return B_OK;
		return target.SetToWildcard(family);
	}
	if (family == AF_INET && length >= 4) {
		in_addr addr;
		memcpy(&addr, bytes, 4);
		target.SetTo(addr.s_addr);
		return target.InitCheck();
	}
	if (family == AF_INET6 && length >= 16) {
		in6_addr addr;
		memcpy(&addr, bytes, 16);
		target.SetTo(addr);
		return target.InitCheck();
	}
	return B_UNSUPPORTED;
}


status_t
BNetworkRoute::GetRoutes(int family, const char* interfaceName,
	uint32 filterFlags, BObjectList<BNetworkRoute, true>& routes)
{
	if (family != AF_INET && family != AF_INET6)
		return B_BAD_VALUE;

	unsigned wantIndex = 0;
	if (interfaceName != NULL && interfaceName[0] != '\0') {
		wantIndex = if_nametoindex(interfaceName);
		if (wantIndex == 0)
			return B_NAME_NOT_FOUND;
	}

	std::vector<kanso::RouteSnapshot> snapshots;
	status_t status = kanso::ListRoutes(family, snapshots);
	if (status != B_OK)
		return status;

	for (size_t i = 0; i < snapshots.size(); i++) {
		const kanso::RouteSnapshot& snapshot = snapshots[i];
		if (snapshot.family != family)
			continue;
		if (wantIndex != 0 && (unsigned)snapshot.oif != wantIndex)
			continue;
		if (filterFlags != 0 && (snapshot.flags & filterFlags) == 0)
			continue;

		BNetworkRoute* route = new(std::nothrow) BNetworkRoute;
		if (route == NULL)
			return B_NO_MEMORY;

		BNetworkAddress destination;
		status = FillAddress(destination, family, snapshot.dst, snapshot.dstLen,
			true);
		if (status == B_OK)
			status = route->SetDestination(destination.SockAddr());
		if (status == B_OK) {
			BNetworkAddress mask;
			status = mask.SetToMask(family, snapshot.dstPrefix);
			if (status == B_OK)
				status = route->SetMask(mask.SockAddr());
		}
		if (status == B_OK && snapshot.gatewayLen > 0) {
			BNetworkAddress gateway;
			status = FillAddress(gateway, family, snapshot.gateway,
				snapshot.gatewayLen, false);
			if (status == B_OK)
				status = route->SetGateway(gateway.SockAddr());
		}
		if (status == B_OK && snapshot.prefsrcLen > 0) {
			BNetworkAddress source;
			status = FillAddress(source, family, snapshot.prefsrc,
				snapshot.prefsrcLen, false);
			if (status == B_OK)
				status = route->SetSource(source.SockAddr());
		}
		if (status != B_OK) {
			delete route;
			return status;
		}
		route->SetFlags(snapshot.flags);
		route->SetMTU(snapshot.mtu);
		if (!routes.AddItem(route)) {
			delete route;
			return B_NO_MEMORY;
		}
	}
	return B_OK;
}


status_t
BNetworkRoute::_AllocateAndSetAddress(const sockaddr& from, sockaddr*& to)
{
	socklen_t length = kanso_sockaddr_length(from);
	if (length == 0 || length > sizeof(sockaddr_storage))
		return B_UNSUPPORTED;

	if (to == NULL) {
		to = (sockaddr*)malloc(sizeof(sockaddr_storage));
		if (to == NULL)
			return B_NO_MEMORY;
	}

	memset(to, 0, sizeof(sockaddr_storage));
	memcpy(to, &from, length);
	return B_OK;
}


void
BNetworkRoute::_FreeAndUnsetAddress(sockaddr*& address)
{
	free(address);
	address = NULL;
}
