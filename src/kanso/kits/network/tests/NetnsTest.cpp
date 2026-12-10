#include <arpa/inet.h>
#include <net/if.h>
#include <netinet/in.h>
#include <string.h>
#include <unistd.h>

#include <chrono>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <functional>

#include <Message.h>
#include <Messenger.h>
#include <NetworkAddress.h>
#include <NetworkInterface.h>
#include <NetworkNotifications.h>
#include <NetworkRoster.h>
#include <NetworkRoute.h>

#include "linux/Netlink.h"
#include "linux/NetworkSink.h"

#include <gtest/gtest.h>


static status_t
CreateDummy(const char* name)
{
	kanso::NetlinkSocket socket;
	if (!socket.IsOpen())
		return socket.OpenStatus();
	kanso::NetlinkMessage message(RTM_NEWLINK, sizeof(ifinfomsg));
	ifinfomsg* info = reinterpret_cast<ifinfomsg*>(message.Header());
	memset(info, 0, sizeof(*info));
	info->ifi_family = AF_UNSPEC;
	message.AddAttribute(IFLA_IFNAME, name, strlen(name) + 1);
	size_t nested = message.BeginNested(IFLA_LINKINFO);
	message.AddAttribute(IFLA_INFO_KIND, "dummy", 6);
	message.EndNested(nested);
	return socket.Talk(message, NLM_F_CREATE | NLM_F_EXCL,
		std::function<status_t(const nlmsghdr*)>());
}


class RecordingSink : public kanso::NetworkEventSink {
public:
	void Deliver(const BMessage& event) override
	{
		std::lock_guard<std::mutex> guard(fLock);
		fEvents.push_back(event);
	}

	bool HasEvent(const char* name)
	{
		std::lock_guard<std::mutex> guard(fLock);
		for (size_t i = 0; i < fEvents.size(); i++) {
			const char* event = fEvents[i].FindString("event");
			if (event != NULL && strcmp(event, name) == 0)
				return true;
		}
		return false;
	}

	bool HasOpcode(int32 opcode)
	{
		std::lock_guard<std::mutex> guard(fLock);
		for (size_t i = 0; i < fEvents.size(); i++) {
			int32 value = 0;
			if (fEvents[i].FindInt32("opcode", &value) == B_OK
				&& value == opcode) {
				return true;
			}
		}
		return false;
	}

private:
	std::mutex				fLock;
	std::vector<BMessage>	fEvents;
};


static bool
WaitForEvent(RecordingSink& sink, const char* name)
{
	for (int i = 0; i < 20; i++) {
		if (sink.HasEvent(name))
			return true;
		std::this_thread::sleep_for(std::chrono::milliseconds(50));
	}
	return false;
}


TEST(NET_Netns, DummyAddressRouteAndNotifications)
{
	status_t created = CreateDummy("rnd0");
	if (created == B_NOT_SUPPORTED || created == B_FROM_POSIX_ERROR(ENODEV)
		|| created == B_FROM_POSIX_ERROR(ENOENT)) {
		GTEST_SKIP() << "dummy network device is not available";
	}
	ASSERT_EQ(created, B_OK);

	BNetworkInterface interface("rnd0");
	ASSERT_TRUE(interface.Exists());
	EXPECT_EQ(interface.SetMTU(1400), B_OK);
	EXPECT_EQ(interface.MTU(), 1400u);
	EXPECT_EQ(interface.HasLink(), (interface.Flags() & kanso::kIffLowerUp) != 0);

	RecordingSink sink;
	kanso::SetNetworkEventSink(&sink);
	BMessenger target;
	ASSERT_EQ(start_watching_network(B_WATCH_NETWORK_INTERFACE_CHANGES
		| B_WATCH_NETWORK_LINK_CHANGES, target), B_OK);

	EXPECT_EQ(BNetworkRoster::Default().AddInterface("rnd0"), B_OK);
	EXPECT_NE(interface.Flags() & IFF_UP, 0u);

	BNetworkAddress address;
	address.SetTo(inet_addr("192.0.2.10"));
	BNetworkInterfaceAddress alias;
	alias.SetAddress(address);
	BNetworkAddress mask;
	ASSERT_EQ(mask.SetToMask(AF_INET, 24), B_OK);
	alias.SetMask(mask);
	BNetworkAddress broadcast;
	broadcast.SetTo(inet_addr("192.0.2.255"));
	alias.SetBroadcast(broadcast);
	EXPECT_EQ(interface.AddAddress(alias), B_OK);
	EXPECT_GE(interface.FindAddress(address), 0);

	in6_addr ipv6;
	ASSERT_EQ(inet_pton(AF_INET6, "2001:db8::10", &ipv6), 1);
	BNetworkAddress address6(ipv6);
	EXPECT_EQ(interface.AddAddress(address6), B_OK);
	EXPECT_GE(interface.FindFirstAddress(AF_INET6), 0);

	BNetworkRoute route;
	BNetworkAddress destination;
	destination.SetTo(inet_addr("198.51.100.0"));
	ASSERT_EQ(route.SetDestination(destination.SockAddr()), B_OK);
	BNetworkAddress routeMask;
	ASSERT_EQ(routeMask.SetToMask(AF_INET, 24), B_OK);
	ASSERT_EQ(route.SetMask(routeMask.SockAddr()), B_OK);
	BNetworkAddress gateway;
	gateway.SetTo(inet_addr("192.0.2.1"));
	ASSERT_EQ(route.SetGateway(gateway.SockAddr()), B_OK);
	EXPECT_EQ(interface.AddRoute(route), B_OK);

	BObjectList<BNetworkRoute, true> routes;
	ASSERT_EQ(interface.GetRoutes(AF_INET, routes), B_OK);
	bool foundRoute = false;
	for (int32 i = 0; i < routes.CountItems(); i++) {
		const sockaddr* item = routes.ItemAt(i)->Destination();
		if (item == NULL || item->sa_family != AF_INET)
			continue;
		if (((const sockaddr_in*)item)->sin_addr.s_addr
			== inet_addr("198.51.100.0")) {
			foundRoute = true;
		}
	}
	EXPECT_TRUE(foundRoute);
	EXPECT_EQ(interface.RemoveRoute(route), B_OK);

	EXPECT_EQ(interface.AddDefaultRoute(gateway), B_OK);
	BNetworkRoute defaultRoute;
	EXPECT_EQ(interface.GetDefaultRoute(AF_INET, defaultRoute), B_OK);
	EXPECT_EQ(interface.RemoveDefaultRoute(AF_INET), B_OK);

	EXPECT_EQ(interface.RemoveAddress(address), B_OK);
	EXPECT_LT(interface.FindAddress(address), 0);

	EXPECT_TRUE(WaitForEvent(sink, "address-added"));
	EXPECT_TRUE(WaitForEvent(sink, "route-added"));

	status_t media = interface.SetLinkSettings(100, true, true);
	EXPECT_TRUE(media == B_OK || media == B_NOT_SUPPORTED);

	EXPECT_EQ(BNetworkRoster::Default().RemoveInterface("rnd0"), B_OK);
	EXPECT_EQ(interface.Flags() & IFF_UP, 0u);

	stop_watching_network(target);
	kanso::SetNetworkEventSink(NULL);
}
