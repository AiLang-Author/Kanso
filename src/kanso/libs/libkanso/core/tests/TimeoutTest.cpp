#include "core/Timeout.h"

#include <gtest/gtest.h>

using kanso::Deadline;
using kanso::MakeDeadline;

TEST(Timeout, NoFlagIsInfinite)
{
	EXPECT_TRUE(MakeDeadline(0, 1000).IsInfinite());
	EXPECT_EQ(MakeDeadline(0, 1000).RemainingMillis(), -1);
}

TEST(Timeout, InfiniteTimeoutValueIsInfiniteWithAnyFlag)
{
	EXPECT_TRUE(MakeDeadline(B_RELATIVE_TIMEOUT, B_INFINITE_TIMEOUT).IsInfinite());
	EXPECT_TRUE(MakeDeadline(B_ABSOLUTE_TIMEOUT, B_INFINITE_TIMEOUT).IsInfinite());
}

TEST(Timeout, RelativeZeroOrNegativeIsPoll)
{
	EXPECT_TRUE(MakeDeadline(B_RELATIVE_TIMEOUT, 0).IsPoll());
	EXPECT_TRUE(MakeDeadline(B_RELATIVE_TIMEOUT, -5).IsPoll());
	EXPECT_EQ(MakeDeadline(B_RELATIVE_TIMEOUT, 0).RemainingMillis(), 0);
}

TEST(Timeout, RelativeIsMonotonicNowPlusTimeout)
{
	int64_t before = kanso::MonotonicMicros();
	Deadline d = MakeDeadline(B_RELATIVE_TIMEOUT, 50000);
	int64_t after = kanso::MonotonicMicros();
	ASSERT_EQ(d.kind, Deadline::kAt);
	EXPECT_EQ(d.clock, CLOCK_MONOTONIC);
	EXPECT_GE(d.atMicros, before + 50000);
	EXPECT_LE(d.atMicros, after + 50000);
	EXPECT_FALSE(d.Expired());
	EXPECT_GT(d.RemainingMillis(), 0);
	EXPECT_LE(d.RemainingMillis(), 50);
}

TEST(Timeout, HugeRelativeIsInfiniteNotOverflow)
{
	EXPECT_TRUE(MakeDeadline(B_RELATIVE_TIMEOUT, INT64_MAX - 1).IsInfinite());
}

TEST(Timeout, AbsoluteUsesSystemTimeBase)
{
	int64_t when = kanso::MonotonicMicros() + 1000000;
	Deadline d = MakeDeadline(B_ABSOLUTE_TIMEOUT, when);
	EXPECT_EQ(d.clock, CLOCK_MONOTONIC);
	EXPECT_EQ(d.atMicros, when);
	struct timespec ts = d.AbsTimespec();
	EXPECT_EQ(int64_t(ts.tv_sec) * 1000000 + ts.tv_nsec / 1000, when);
}

TEST(Timeout, AbsoluteRealTimeUsesRealtimeClock)
{
	Deadline d = MakeDeadline(B_ABSOLUTE_REAL_TIME_TIMEOUT,
		kanso::RealtimeMicros() + 1000000);
	EXPECT_EQ(d.clock, CLOCK_REALTIME);
	EXPECT_FALSE(d.Expired());
}

TEST(Timeout, PastAbsoluteDeadlineIsExpired)
{
	Deadline d = MakeDeadline(B_ABSOLUTE_TIMEOUT, kanso::MonotonicMicros() - 10);
	EXPECT_TRUE(d.Expired());
	EXPECT_EQ(d.RemainingMillis(), 0);
}

TEST(Timeout, RemainingMillisRoundsUp)
{
	Deadline d;
	d.kind = Deadline::kAt;
	d.clock = CLOCK_MONOTONIC;
	d.atMicros = kanso::MonotonicMicros() + 1500;
	int ms = d.RemainingMillis();
	EXPECT_GE(ms, 1);
	EXPECT_LE(ms, 2);
}
