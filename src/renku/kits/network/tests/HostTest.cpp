#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <string.h>

#include <filesystem>
#include <set>
#include <string>

#include <NetworkAddress.h>
#include <NetworkDevice.h>
#include <NetworkInterface.h>
#include <NetworkRoster.h>
#include <NetworkRoute.h>

#include "linux/Netlink.h"

#include <gtest/gtest.h>


TEST(NET_Host, LinksMatchSysfs)
{
	/* flat/dirent.h is the Haiku layout, so readdir's d_name would be wrong.
	   directory_iterator uses the libc that matches this kernel. */
	std::set<std::string> sysfs;
	for (const std::filesystem::directory_entry& entry
			: std::filesystem::directory_iterator("/sys/class/net"))
		sysfs.insert(entry.path().filename().string());
	ASSERT_FALSE(sysfs.empty());

	BNetworkRoster& roster = BNetworkRoster::Default();
	EXPECT_EQ(roster.CountInterfaces(), sysfs.size());

	uint32 cookie = 0;
	BNetworkInterface interface;
	std::set<std::string> seen;
	while (roster.GetNextInterface(&cookie, interface) == B_OK)
		seen.insert(interface.Name());
	EXPECT_EQ(seen, sysfs);

	BNetworkInterface extra;
	EXPECT_EQ(roster.GetNextInterface(&cookie, extra), B_BAD_VALUE);
	EXPECT_EQ(roster.GetNextInterface(NULL, extra), B_BAD_VALUE);
}


TEST(NET_Host, AddressesMatchGetifaddrs)
{
	ifaddrs* list = NULL;
	ASSERT_EQ(getifaddrs(&list), 0);
	for (ifaddrs* item = list; item != NULL; item = item->ifa_next) {
		if (item->ifa_addr == NULL || item->ifa_name == NULL)
			continue;
		int family = item->ifa_addr->sa_family;
		if (family != AF_INET && family != AF_INET6)
			continue;
		BNetworkInterface interface(item->ifa_name);
		ASSERT_TRUE(interface.Exists()) << item->ifa_name;
		BNetworkAddress address;
		address.SetTo(*item->ifa_addr);
		EXPECT_GE(interface.FindAddress(address), 0) << item->ifa_name;
	}
	freeifaddrs(list);
}


TEST(NET_Host, LoopbackAndRoutesAreReadable)
{
	BNetworkInterface loopback("lo");
	ASSERT_TRUE(loopback.Exists());
	EXPECT_EQ(loopback.HasLink(),
		(loopback.Flags() & renku::kIffLowerUp) != 0);
	int32 speed = loopback.LinkSpeed();
	EXPECT_TRUE(speed == -1 || speed > 0);
	EXPECT_EQ(loopback.Metric(), 0u);
	EXPECT_EQ(loopback.SetMetric(1), B_NOT_SUPPORTED);

	ifreq_stats stats;
	EXPECT_EQ(loopback.GetStats(stats), B_OK);
	EXPECT_EQ(stats.send.multicast_packets, kIfreqStatsUnavailable);

	BNetworkAddress hardware;
	EXPECT_EQ(loopback.GetHardwareAddress(hardware), B_OK);
	EXPECT_EQ(hardware.Family(), AF_PACKET);

	BObjectList<BNetworkRoute, true> routes;
	EXPECT_EQ(BNetworkRoute::GetRoutes(AF_INET, routes), B_OK);
	BNetworkRoute route;
	status_t status = BNetworkRoute::GetDefaultRoute(AF_INET, NULL, route);
	EXPECT_TRUE(status == B_OK || status == B_ENTRY_NOT_FOUND);

	EXPECT_EQ(BNetworkRoster::Default().AddInterface("renku-missing-iface"),
		B_NAME_NOT_FOUND);

	BNetworkDevice device("lo");
	EXPECT_EQ(device.Control(0, NULL), B_NOT_SUPPORTED);
	EXPECT_EQ(device.Scan(), B_NOT_SUPPORTED);
}
