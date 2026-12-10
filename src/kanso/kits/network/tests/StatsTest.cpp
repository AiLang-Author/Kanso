#include <string.h>
#include <sys/socket.h>

#include <vector>

#include <linux/rtnetlink.h>

#include "linux/Netlink.h"

#include <gtest/gtest.h>


static void
AppendAttribute(std::vector<uint8_t>& buffer, unsigned type, const void* data,
	size_t length)
{
	nlmsghdr* header = reinterpret_cast<nlmsghdr*>(buffer.data());
	size_t aligned = RTA_ALIGN(header->nlmsg_len);
	buffer.resize(aligned + RTA_LENGTH(length), 0);
	header = reinterpret_cast<nlmsghdr*>(buffer.data());
	rtattr* attribute = reinterpret_cast<rtattr*>(buffer.data() + aligned);
	attribute->rta_type = type;
	attribute->rta_len = RTA_LENGTH(length);
	if (length > 0 && data != NULL)
		memcpy(RTA_DATA(attribute), data, length);
	header->nlmsg_len = buffer.size();
}


static std::vector<uint8_t>
LinkMessage()
{
	std::vector<uint8_t> buffer(NLMSG_LENGTH(sizeof(ifinfomsg)), 0);
	nlmsghdr* header = reinterpret_cast<nlmsghdr*>(buffer.data());
	header->nlmsg_len = buffer.size();
	header->nlmsg_type = RTM_NEWLINK;
	ifinfomsg* info = reinterpret_cast<ifinfomsg*>(NLMSG_DATA(header));
	info->ifi_family = AF_UNSPEC;
	info->ifi_index = 1;
	return buffer;
}


TEST(NET_Stats, MissingAttributesAreAnError)
{
	std::vector<uint8_t> buffer = LinkMessage();
	rtnl_link_stats64 stats;
	EXPECT_EQ(kanso::ReadLinkCounters(
		reinterpret_cast<nlmsghdr*>(buffer.data()), stats), B_NOT_SUPPORTED);
}


TEST(NET_Stats, NarrowCountersWiden)
{
	rtnl_link_stats narrow;
	memset(&narrow, 0, sizeof(narrow));
	narrow.rx_packets = 42;
	narrow.tx_bytes = 1000;

	std::vector<uint8_t> buffer = LinkMessage();
	AppendAttribute(buffer, IFLA_STATS, &narrow, sizeof(narrow));

	rtnl_link_stats64 stats;
	ASSERT_EQ(kanso::ReadLinkCounters(
		reinterpret_cast<nlmsghdr*>(buffer.data()), stats), B_OK);
	EXPECT_EQ(stats.rx_packets, 42u);
	EXPECT_EQ(stats.tx_bytes, 1000u);
}


TEST(NET_Stats, WideCountersWin)
{
	rtnl_link_stats narrow;
	memset(&narrow, 0, sizeof(narrow));
	narrow.rx_packets = 1;
	rtnl_link_stats64 wide;
	memset(&wide, 0, sizeof(wide));
	wide.rx_packets = 99;

	std::vector<uint8_t> buffer = LinkMessage();
	AppendAttribute(buffer, IFLA_STATS, &narrow, sizeof(narrow));
	AppendAttribute(buffer, IFLA_STATS64, &wide, sizeof(wide));

	rtnl_link_stats64 stats;
	ASSERT_EQ(kanso::ReadLinkCounters(
		reinterpret_cast<nlmsghdr*>(buffer.data()), stats), B_OK);
	EXPECT_EQ(stats.rx_packets, 99u);
}


TEST(NET_Stats, ShortMessageIsBadValue)
{
	nlmsghdr header;
	memset(&header, 0, sizeof(header));
	header.nlmsg_len = sizeof(header);
	rtnl_link_stats64 stats;
	EXPECT_EQ(kanso::ReadLinkCounters(&header, stats), B_BAD_VALUE);
}
