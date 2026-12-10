#include "TeamWatch.h"

#include <signal.h>
#include <unistd.h>

#include <chrono>
#include <condition_variable>
#include <mutex>

#include <sys/wait.h>

#include <gtest/gtest.h>

namespace {

struct Hits {
	std::mutex mutex;
	std::condition_variable cv;
	int count = 0;
	team_id last = -1;
};

void
on_exit(team_id team, void* user)
{
	Hits* hits = static_cast<Hits*>(user);
	std::lock_guard<std::mutex> lock(hits->mutex);
	hits->count++;
	hits->last = team;
	hits->cv.notify_one();
}

pid_t
child_blocked_on(int readFd)
{
	pid_t pid = fork();
	if (pid == 0) {
		char byte = 0;
		ssize_t n = read(readFd, &byte, 1);
		(void)n;
		_exit(0);
	}
	return pid;
}

bool
wait_count(Hits* hits, int want)
{
	std::unique_lock<std::mutex> lock(hits->mutex);
	return hits->cv.wait_for(lock, std::chrono::seconds(2),
		[&]() { return hits->count >= want; });
}

}  // namespace


TEST(SRV_Team, PidfdWatchesChildExit)
{
	int pipeA[2];
	int pipeB[2];
	ASSERT_EQ(pipe(pipeA), 0);
	ASSERT_EQ(pipe(pipeB), 0);

	pid_t childA = child_blocked_on(pipeA[0]);
	pid_t childB = child_blocked_on(pipeB[0]);
	ASSERT_GT(childA, 0);
	ASSERT_GT(childB, 0);
	close(pipeA[0]);
	close(pipeB[0]);

	Hits hits;
	TeamWatch watch;
	EXPECT_EQ(watch.Watch(childA), B_NO_INIT);
	ASSERT_EQ(watch.Start(&on_exit, &hits), B_OK);
	ASSERT_EQ(watch.Watch(childA), B_OK);
	ASSERT_EQ(watch.Watch(childB), B_OK);
	EXPECT_EQ(watch.Unwatch(childB), B_OK);
	EXPECT_EQ(watch.Unwatch(childB), B_OK);

	{
		std::lock_guard<std::mutex> lock(hits.mutex);
		EXPECT_EQ(hits.count, 0);
	}

	char go = 1;
	ASSERT_EQ(write(pipeA[1], &go, 1), 1);
	ASSERT_TRUE(wait_count(&hits, 1));
	{
		std::lock_guard<std::mutex> lock(hits.mutex);
		EXPECT_EQ(hits.count, 1);
		EXPECT_EQ(hits.last, childA);
	}

	int status = 0;
	ASSERT_EQ(waitpid(childA, &status, 0), childA);

	// The loop is still watching. A second child, watched after the first
	// exit, is reported when it exits. The unwatched child is not.
	int pipeC[2];
	ASSERT_EQ(pipe(pipeC), 0);
	pid_t childC = child_blocked_on(pipeC[0]);
	ASSERT_GT(childC, 0);
	close(pipeC[0]);
	ASSERT_EQ(watch.Watch(childC), B_OK);

	ASSERT_EQ(write(pipeB[1], &go, 1), 1);
	ASSERT_EQ(waitpid(childB, &status, 0), childB);
	{
		std::lock_guard<std::mutex> lock(hits.mutex);
		EXPECT_EQ(hits.count, 1);
	}

	ASSERT_EQ(write(pipeC[1], &go, 1), 1);
	ASSERT_TRUE(wait_count(&hits, 2));
	{
		std::lock_guard<std::mutex> lock(hits.mutex);
		EXPECT_EQ(hits.last, childC);
	}
	ASSERT_EQ(waitpid(childC, &status, 0), childC);

	watch.Stop();
	close(pipeA[1]);
	close(pipeB[1]);
	close(pipeC[1]);
}
