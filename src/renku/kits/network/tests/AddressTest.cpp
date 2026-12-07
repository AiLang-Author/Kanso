#include <errno.h>

#include <arpa/inet.h>
#include <net/if_arp.h>
#include <netpacket/packet.h>
#include <string.h>

#include <NetworkAddress.h>

#include <gtest/gtest.h>


TEST(NET_Address, LinkLevelRoundTrip)
{
	uint8 bytes[] = { 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff };
	BNetworkAddress address;
	address.SetToLinkLevel(bytes, sizeof(bytes));
	EXPECT_EQ(address.InitCheck(), B_OK);
	EXPECT_EQ(address.Family(), AF_PACKET);
	EXPECT_EQ(address.Length(), sizeof(sockaddr_ll));
	ASSERT_EQ(address.LinkLevelAddressLength(), sizeof(bytes));
	EXPECT_EQ(memcmp(address.LinkLevelAddress(), bytes, sizeof(bytes)), 0);

	address.SetLinkLevelIndex(3);
	address.SetLinkLevelType(ARPHRD_ETHER);
	address.SetLinkLevelFrameType(0x0800);
	EXPECT_EQ(address.LinkLevelIndex(), 3u);
	EXPECT_EQ(address.LinkLevelType(), (uint16)ARPHRD_ETHER);
	EXPECT_EQ(address.LinkLevelFrameType(), 0x0800);

	char buffer[128];
	ASSERT_EQ(address.Flatten(buffer, sizeof(buffer)), B_OK);
	BNetworkAddress restored;
	ASSERT_EQ(restored.Unflatten(address.TypeCode(), buffer,
		address.FlattenedSize()), B_OK);
	EXPECT_EQ(restored.Family(), AF_PACKET);
	EXPECT_TRUE(restored.Equals(address, false));
	EXPECT_EQ(restored.LinkLevelType(), (uint16)ARPHRD_ETHER);
	EXPECT_EQ(restored.LinkLevelFrameType(), 0x0800);
}


TEST(NET_Address, ParseColonHexKeepsOriginalName)
{
	BNetworkAddress address;
	status_t status = address.SetTo(AF_PACKET, "aa:bb:cc:dd:ee:ff", (uint16)0);
	EXPECT_EQ(status, B_OK);
	EXPECT_EQ(address.LinkLevelAddressLength(), 6u);
	EXPECT_EQ(address.LinkLevelAddress()[0], 0xaa);
	EXPECT_EQ(address.LinkLevelAddress()[5], 0xff);
	EXPECT_STREQ(address.HostName().String(), "aa:bb:cc:dd:ee:ff");
}


TEST(NET_Address, LongerLinkAddressIsNotLess)
{
	uint8 shorter[] = { 0x01 };
	uint8 longer[] = { 0x01, 0x02 };
	BNetworkAddress small;
	BNetworkAddress big;
	small.SetToLinkLevel(shorter, sizeof(shorter));
	big.SetToLinkLevel(longer, sizeof(longer));
	EXPECT_TRUE(small < big);
	EXPECT_FALSE(big < small);
}


TEST(NET_Address, ResolveForDestinationDoesNotNeedAnIoctl)
{
	BNetworkAddress local;
	ASSERT_EQ(local.SetToWildcard(AF_INET), B_OK);
	BNetworkAddress destination;
	destination.SetTo(inet_addr("192.0.2.1"));
	status_t status = local.ResolveForDestination(destination);
	EXPECT_TRUE(status == B_OK || status == B_FROM_POSIX_ERROR(ENETUNREACH)
		|| status == B_FROM_POSIX_ERROR(EHOSTUNREACH)
		|| status == B_FROM_POSIX_ERROR(ENETDOWN));
	if (status == B_OK)
		EXPECT_FALSE(local.IsWildcard());
}
