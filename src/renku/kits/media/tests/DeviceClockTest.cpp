#include "DeviceClock.h"
#include "TimeSourceTransmit.h"

#include <sys/mman.h>
#include <unistd.h>

#include <gtest/gtest.h>

namespace {

bigtime_t
performance_us(uint32_t frames, uint32_t rate)
{
	return static_cast<bigtime_t>(frames) * 1000000 / rate;
}

}  // namespace

TEST(MediaClock, PositionBecomesPerformanceTime)
{
	constexpr uint32_t kRate = 48000;
	renku::media::DeviceClock clock;
	ASSERT_EQ(renku::media::clock_create(&clock), B_OK);

	// transmit_read does atomic_or on the index, so this map is writable,
	// the same as BTimeSource's clone of the page.
	void* other = mmap(nullptr, TS_AREA_SIZE, PROT_READ | PROT_WRITE,
		MAP_SHARED, clock.memfd, 0);
	ASSERT_NE(other, MAP_FAILED);

	bigtime_t performance = 1;
	bigtime_t real = 1;
	float drift = 0;
	ASSERT_EQ(renku::media::clock_read(&clock, &performance, &real, &drift),
		B_OK);
	EXPECT_EQ(performance, 0);
	EXPECT_FLOAT_EQ(drift, 1.0f);

	usleep(2000);
	ASSERT_EQ(renku::media::clock_publish(&clock, 0, kRate), B_BAD_VALUE);
	ASSERT_EQ(renku::media::clock_publish(&clock, 256, 0), B_BAD_VALUE);

	ASSERT_EQ(renku::media::clock_publish(&clock, 256, kRate), B_OK);
	ASSERT_EQ(renku::media::clock_read(&clock, &performance, &real, &drift),
		B_OK);
	EXPECT_EQ(performance, performance_us(256, kRate));
	EXPECT_GT(drift, 0.0f);

	// The same publish again did not move the device, so the page stays.
	int32 index = static_cast<BPrivate::media::TimeSourceTransmit*>(clock.map)
		->readindex;
	ASSERT_EQ(renku::media::clock_publish(&clock, 256, kRate), B_BAD_VALUE);
	EXPECT_EQ(static_cast<BPrivate::media::TimeSourceTransmit*>(clock.map)
		->readindex, index);

	usleep(2000);
	ASSERT_EQ(renku::media::clock_publish(&clock, 512, kRate), B_OK);
	ASSERT_EQ(renku::media::clock_read(&clock, &performance, &real, &drift),
		B_OK);
	EXPECT_EQ(performance, performance_us(512, kRate));
	EXPECT_GT(real, 0);

	bigtime_t mappedPerformance = 0;
	bigtime_t mappedReal = 0;
	float mappedDrift = 0;
	BPrivate::media::transmit_read(
		static_cast<BPrivate::media::TimeSourceTransmit*>(other),
		&mappedPerformance, &mappedReal, &mappedDrift);
	EXPECT_EQ(mappedPerformance, performance);
	EXPECT_EQ(mappedReal, real);
	EXPECT_FLOAT_EQ(mappedDrift, drift);

	munmap(other, TS_AREA_SIZE);
	renku::media::clock_close(&clock);
}
