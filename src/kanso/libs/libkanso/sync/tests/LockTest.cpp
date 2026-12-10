#include "core/tests/TestTime.h"
#include <OS.h>
#include <locks.h>

#include <unistd.h>

#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

namespace {

struct Alarm {
	explicit Alarm(unsigned seconds) { alarm(ScaledSeconds(seconds)); }
	~Alarm() { alarm(0); }
};

}  // namespace

TEST(L3_Lock, MutexExclusion)
{
	Alarm alarm(10);
	mutex lock;
	__mutex_init(&lock, "excl");
	constexpr int kThreads = 8;
	constexpr int kIters = 10000;
	int counter = 0;
	std::vector<std::thread> threads;
	for (int t = 0; t < kThreads; t++) {
		threads.emplace_back([&] {
			for (int i = 0; i < kIters; i++) {
				ASSERT_EQ(__mutex_lock(&lock), B_OK);
				counter++;
				__mutex_unlock(&lock);
			}
		});
	}
	for (auto& thread : threads)
		thread.join();
	EXPECT_EQ(counter, kThreads * kIters);
	__mutex_destroy(&lock);
}

TEST(L3_Lock, RecursiveDepth)
{
	Alarm alarm(5);
	recursive_lock lock;
	__recursive_lock_init(&lock, "rec");
	ASSERT_EQ(__recursive_lock_lock(&lock), B_OK);
	ASSERT_EQ(__recursive_lock_lock(&lock), B_OK);
	ASSERT_EQ(__recursive_lock_lock(&lock), B_OK);
	EXPECT_EQ(__recursive_lock_get_recursion(&lock), 3);

	std::atomic<int> entered{0};
	std::thread other([&] {
		ASSERT_EQ(__recursive_lock_lock(&lock), B_OK);
		entered.store(1);
		__recursive_lock_unlock(&lock);
	});
	std::this_thread::sleep_for(std::chrono::milliseconds(50));
	EXPECT_EQ(entered.load(), 0);
	__recursive_lock_unlock(&lock);
	__recursive_lock_unlock(&lock);
	__recursive_lock_unlock(&lock);
	EXPECT_EQ(__recursive_lock_get_recursion(&lock), -1);
	other.join();
	EXPECT_EQ(entered.load(), 1);
	__recursive_lock_destroy(&lock);
}

TEST(L3_Lock, RwReadersAndWriter)
{
	Alarm alarm(10);
	rw_lock lock;
	__rw_lock_init(&lock, "rw");

	constexpr int kReaders = 4;
	std::atomic<int> ready{0};
	std::vector<std::thread> readers;
	for (int i = 0; i < kReaders; i++) {
		readers.emplace_back([&] {
			ASSERT_EQ(__rw_lock_read_lock(&lock), B_OK);
			ready.fetch_add(1);
			while (ready.load() < kReaders)
				std::this_thread::yield();
			ASSERT_EQ(__rw_lock_read_unlock(&lock), B_OK);
		});
	}
	for (auto& reader : readers)
		reader.join();

	ASSERT_EQ(__rw_lock_write_lock(&lock), B_OK);
	ASSERT_EQ(__rw_lock_write_lock(&lock), B_OK);
	ASSERT_EQ(__rw_lock_read_lock(&lock), B_OK);
	ASSERT_EQ(__rw_lock_read_unlock(&lock), B_OK);

	std::atomic<int> started{0};
	std::atomic<int> entered{0};
	std::thread writer([&] {
		started.store(1);
		ASSERT_EQ(__rw_lock_write_lock(&lock), B_OK);
		entered.store(1);
		ASSERT_EQ(__rw_lock_write_unlock(&lock), B_OK);
	});
	while (started.load() == 0)
		std::this_thread::yield();
	std::this_thread::sleep_for(std::chrono::milliseconds(50));
	EXPECT_EQ(entered.load(), 0);
	ASSERT_EQ(__rw_lock_write_unlock(&lock), B_OK);
	EXPECT_EQ(entered.load(), 0);
	ASSERT_EQ(__rw_lock_write_unlock(&lock), B_OK);
	writer.join();
	EXPECT_EQ(entered.load(), 1);

	ASSERT_EQ(__rw_lock_write_lock(&lock), B_OK);
	std::atomic<int> readerIn{0};
	std::thread reader([&] {
		started.store(2);
		ASSERT_EQ(__rw_lock_read_lock(&lock), B_OK);
		readerIn.store(1);
		ASSERT_EQ(__rw_lock_read_unlock(&lock), B_OK);
	});
	while (started.load() != 2)
		std::this_thread::yield();
	std::this_thread::sleep_for(std::chrono::milliseconds(50));
	EXPECT_EQ(readerIn.load(), 0);
	ASSERT_EQ(__rw_lock_write_unlock(&lock), B_OK);
	reader.join();
	EXPECT_EQ(readerIn.load(), 1);

	__rw_lock_destroy(&lock);
}
