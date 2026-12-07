#include "RenkuPause.h"
#include "RenkuTrash.h"
#include "RenkuVolumes.h"

#include <atomic>
#include <chrono>
#include <thread>

#include <gtest/gtest.h>


namespace {

void
WaitUntilEntered(const std::atomic<int>& phase)
{
	while (phase.load() == 0)
		std::this_thread::yield();
	std::this_thread::sleep_for(std::chrono::milliseconds(50));
}

} // namespace


TEST(TRK_Pause, CheckpointBlocksUntilResume)
{
	RenkuCooperativePause gate;
	gate.Pause();
	std::atomic<int> phase{0};
	bool result = false;
	std::thread worker([&] {
		phase.store(1);
		result = gate.Checkpoint();
		phase.store(2);
	});
	WaitUntilEntered(phase);
	EXPECT_EQ(phase.load(), 1);
	gate.Resume();
	worker.join();
	EXPECT_TRUE(result);
	EXPECT_EQ(phase.load(), 2);
}


TEST(TRK_Pause, QuitWhilePaused)
{
	RenkuCooperativePause gate;
	gate.Pause();
	std::atomic<int> phase{0};
	bool result = true;
	std::thread worker([&] {
		phase.store(1);
		result = gate.Checkpoint();
		phase.store(2);
	});
	WaitUntilEntered(phase);
	EXPECT_EQ(phase.load(), 1);
	gate.Quit();
	worker.join();
	EXPECT_FALSE(result);
	EXPECT_EQ(phase.load(), 2);
}


TEST(TRK_TaskLoopSleep, WakeUnblocksWait)
{
	RenkuInterruptableSleep sleep;
	std::atomic<int> phase{0};
	bool result = false;
	std::thread worker([&] {
		phase.store(1);
		result = sleep.WaitForUs(5 * 1000000);
		phase.store(2);
	});
	WaitUntilEntered(phase);
	EXPECT_EQ(phase.load(), 1);
	sleep.Wake();
	worker.join();
	EXPECT_TRUE(result);
	EXPECT_EQ(phase.load(), 2);
}


TEST(TRK_TaskLoopSleep, QuitWhileWaiting)
{
	RenkuInterruptableSleep sleep;
	std::atomic<int> phase{0};
	bool result = true;
	std::thread worker([&] {
		phase.store(1);
		result = sleep.WaitForUs(5 * 1000000);
		phase.store(2);
	});
	WaitUntilEntered(phase);
	EXPECT_EQ(phase.load(), 1);
	sleep.Quit();
	worker.join();
	EXPECT_FALSE(result);
	EXPECT_EQ(phase.load(), 2);
}


TEST(TRK_TaskLoopSleep, QuitBeforeWait)
{
	RenkuInterruptableSleep sleep;
	sleep.Quit();
	EXPECT_FALSE(sleep.WaitForUs(1000000));
}


TEST(TRK_Volumes, DesktopFilter)
{
	EXPECT_TRUE(RenkuVolumeVisibleOnDesktop("ext4", "/"));
	EXPECT_TRUE(RenkuVolumeVisibleOnDesktop("ext4", "/home"));
	EXPECT_TRUE(RenkuVolumeVisibleOnDesktop("vfat", "/boot/efi"));
	EXPECT_TRUE(RenkuVolumeVisibleOnDesktop("fuse", "/media/bob/USB"));
	EXPECT_TRUE(RenkuVolumeVisibleOnDesktop("overlay", "/"));
	EXPECT_TRUE(RenkuVolumeVisibleOnDesktop("ext4", "/runtime"));

	EXPECT_FALSE(RenkuVolumeVisibleOnDesktop("proc", "/proc"));
	EXPECT_FALSE(RenkuVolumeVisibleOnDesktop("sysfs", "/sys"));
	EXPECT_FALSE(RenkuVolumeVisibleOnDesktop("cgroup2", "/sys/fs/cgroup"));
	EXPECT_FALSE(RenkuVolumeVisibleOnDesktop("tmpfs", "/run"));
	EXPECT_FALSE(RenkuVolumeVisibleOnDesktop("tmpfs", "/run/user/1000"));
	EXPECT_FALSE(RenkuVolumeVisibleOnDesktop("tmpfs", "/dev/shm"));
	EXPECT_FALSE(RenkuVolumeVisibleOnDesktop("devtmpfs", "/dev"));
	EXPECT_FALSE(RenkuVolumeVisibleOnDesktop("", "/home"));
	EXPECT_FALSE(RenkuVolumeVisibleOnDesktop("ext4", ""));
}


TEST(TRK_Trash, HomeAndMountPaths)
{
	RenkuTrashLayout home = RenkuHomeTrash("/home/bob", NULL);
	EXPECT_EQ(home.root, "/home/bob/.local/share/Trash");
	EXPECT_EQ(home.files, "/home/bob/.local/share/Trash/files");
	EXPECT_EQ(home.info, "/home/bob/.local/share/Trash/info");

	RenkuTrashLayout xdg = RenkuHomeTrash("/home/bob", "/xdg");
	EXPECT_EQ(xdg.root, "/xdg/Trash");
	EXPECT_EQ(xdg.files, "/xdg/Trash/files");
	EXPECT_EQ(xdg.info, "/xdg/Trash/info");

	RenkuTrashLayout same = RenkuSelectTrash("/home/bob", NULL, true,
		"/mnt/usb", 1000, false);
	EXPECT_EQ(same.files, home.files);

	RenkuTrashLayout other = RenkuSelectTrash("/home/bob", NULL, false,
		"/mnt/usb", 1000, false);
	EXPECT_EQ(other.root, "/mnt/usb/.Trash-1000");
	EXPECT_EQ(other.files, "/mnt/usb/.Trash-1000/files");
	EXPECT_EQ(other.info, "/mnt/usb/.Trash-1000/info");

	RenkuTrashLayout sticky = RenkuSelectTrash("/home/bob", NULL, false,
		"/mnt/usb", 1000, true);
	EXPECT_EQ(sticky.root, "/mnt/usb/.Trash/1000");
	EXPECT_EQ(sticky.files, "/mnt/usb/.Trash/1000/files");
}


TEST(TRK_Trash, InfoBodyPercentEncoding)
{
	std::string body = RenkuTrashInfoBody("/home/bob/My File.txt",
		"2026-12-06T01:02:03");
	EXPECT_NE(body.find("[Trash Info]\n"), std::string::npos);
	EXPECT_NE(body.find("Path=/home/bob/My%20File.txt\n"), std::string::npos);
	EXPECT_NE(body.find("DeletionDate=2026-12-06T01:02:03\n"),
		std::string::npos);
	EXPECT_EQ(RenkuTrashEncodePath("/a b/c"), "/a%20b/c");
}
