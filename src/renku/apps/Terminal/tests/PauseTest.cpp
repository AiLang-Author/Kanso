#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "ReaderPause.h"

#include <gtest/gtest.h>

#include <atomic>
#include <thread>
#include <unistd.h>


TEST(TERM_Pause, StopsAndResumes)
{
	ReaderPause pause;
	std::atomic<int> counter(0);
	std::thread worker([&]() {
		while (pause.WaitWhilePaused())
			counter.fetch_add(1, std::memory_order_relaxed);
	});

	usleep(40000);
	ASSERT_GT(counter.load(), 0);

	pause.Pause();
	usleep(40000);
	int stopped = counter.load();
	usleep(40000);
	EXPECT_EQ(counter.load(), stopped);

	pause.Resume();
	bool moved = false;
	for (int i = 0; i < 25 && !moved; i++) {
		usleep(20000);
		moved = counter.load() > stopped;
	}
	EXPECT_TRUE(moved);

	pause.RequestQuit();
	worker.join();
	EXPECT_TRUE(pause.Quitting());
	EXPECT_FALSE(pause.WaitWhilePaused());
}
