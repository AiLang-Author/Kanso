// Boot volume is dev_for_path("/"), and a B_WATCH_MOUNT looper receives
// the flattened mount message the node monitor writes to its port.
#include "fs/node_monitor.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sched.h>

#include <mutex>
#include <vector>

#include <Looper.h>
#include <Message.h>
#include <MessagePrivate.h>
#include <NodeMonitor.h>
#include <Volume.h>
#include <VolumeRoster.h>
#include <fs_info.h>

#include <gtest/gtest.h>

namespace {

constexpr int kUnshareDenied = 2;
constexpr int kMountFailed = 3;
constexpr int kBootMismatch = 6;
constexpr int kBootAlarm = 7;

dev_t
DeviceFromWire(int32 wire)
{
	if (wire == -1)
		return static_cast<dev_t>(-1);
	return static_cast<dev_t>(static_cast<uint32>(wire));
}

void
AlarmExit(int)
{
	_exit(kBootAlarm);
}

// Runs from a static constructor, before any test starts a thread.
// Covers /boot with a private tmpfs when the namespace is available, so
// GetBootVolume cannot be the device of /boot.
int
CheckBootAwayFromBootDir()
{
	pid_t pid = fork();
	if (pid < 0)
		return kUnshareDenied;
	if (pid == 0) {
		signal(SIGALRM, AlarmExit);
		alarm(2);
		// A user namespace is enough to mount; CLONE_NEWNS alone is denied.
		if (unshare(CLONE_NEWUSER | CLONE_NEWNS) != 0)
			_exit(kUnshareDenied);
		char text[64];
		FILE* file = fopen("/proc/self/setgroups", "w");
		if (file == nullptr)
			_exit(kUnshareDenied);
		fputs("deny", file);
		fclose(file);
		snprintf(text, sizeof(text), "0 %d 1", getuid());
		file = fopen("/proc/self/uid_map", "w");
		if (file == nullptr || fputs(text, file) < 0)
			_exit(kUnshareDenied);
		fclose(file);
		snprintf(text, sizeof(text), "0 %d 1", getgid());
		file = fopen("/proc/self/gid_map", "w");
		if (file == nullptr || fputs(text, file) < 0)
			_exit(kUnshareDenied);
		fclose(file);
		if (mount(nullptr, "/", nullptr, MS_REC | MS_PRIVATE, nullptr) != 0)
			_exit(kMountFailed);
		if (mount("tmpfs", "/boot", "tmpfs", 0, nullptr) != 0 && errno != ENOENT)
			_exit(kMountFailed);
		dev_t slash = dev_for_path("/");
		BVolume volume;
		if (BVolumeRoster().GetBootVolume(&volume) != B_OK)
			_exit(kBootMismatch);
		if (volume.Device() != slash)
			_exit(kBootMismatch);
		struct stat boot;
		if (stat("/boot", &boot) == 0 && boot.st_dev != slash
			&& volume.Device() == boot.st_dev) {
			_exit(kBootMismatch);
		}
		_exit(0);
	}
	int status = 0;
	if (waitpid(pid, &status, 0) != pid)
		return kMountFailed;
	if (!WIFEXITED(status))
		return kBootAlarm;
	return WEXITSTATUS(status);
}

struct EarlyBootCheck {
	int code;
	EarlyBootCheck()
		:
		code(CheckBootAwayFromBootDir())
	{
	}
};

EarlyBootCheck gEarlyBoot;

class MountLooper : public BLooper {
public:
	MountLooper()
		:
		BLooper("vol-disk")
	{
	}

	void MessageReceived(BMessage* message) override
	{
		if (message->what == B_NODE_MONITOR) {
			std::lock_guard<std::mutex> lock(mu);
			messages.emplace_back(*message);
			return;
		}
		BLooper::MessageReceived(message);
	}

	bool Has(int32 opcode, const char* field, dev_t device)
	{
		std::lock_guard<std::mutex> lock(mu);
		for (BMessage& message : messages) {
			int32 code = 0;
			int32 wire = 0;
			if (message.FindInt32("opcode", &code) != B_OK || code != opcode)
				continue;
			if (message.FindInt32(field, &wire) != B_OK)
				continue;
			if (DeviceFromWire(wire) == device)
				return true;
		}
		return false;
	}

	std::mutex mu;
	std::vector<BMessage> messages;
};

class VolDisk : public ::testing::Test {
protected:
	void TearDown() override
	{
		kanso::fs::testing_reset_mounts();
	}
};

}  // namespace

TEST_F(VolDisk, GetBootVolumeIsSlash)
{
	BMessage::Private::StaticInit();
	if (gEarlyBoot.code == kUnshareDenied) {
		// This host refused a private mount namespace. The call itself
		// is still dev_for_path("/"), including when /boot is absent.
	} else {
		EXPECT_EQ(gEarlyBoot.code, 0) << "child status " << gEarlyBoot.code;
	}

	BVolume volume;
	ASSERT_EQ(BVolumeRoster().GetBootVolume(&volume), B_OK);
	EXPECT_EQ(volume.Device(), dev_for_path("/"));
	EXPECT_NE(volume.Device(), static_cast<dev_t>(-1));
}

TEST_F(VolDisk, LooperReceivesMount)
{
	BMessage::Private::StaticInit();

	const dev_t added = static_cast<dev_t>(0x7fff0001);
	MountLooper* looper = new MountLooper();
	ASSERT_GE(looper->Run(), 0);
	ASSERT_EQ(watch_node(nullptr, B_WATCH_MOUNT, looper), B_OK);

	std::vector<kanso::fs::NodeMonitorTestMount> live;
	int32 cookie = 0;
	for (;;) {
		errno = 0;
		dev_t device = next_dev(&cookie);
		if (device == static_cast<dev_t>(-1))
			break;
		kanso::fs::NodeMonitorTestMount item;
		item.device = device;
		item.mount_point = "/";
		live.push_back(item);
	}
	kanso::fs::testing_set_mounts(live);
	live.push_back({added, "/tmp/kanso-vol-synthetic"});
	kanso::fs::testing_set_mounts(live);

	bool mounted = false;
	for (int spin = 0; spin < 50 && !mounted; spin++) {
		mounted = looper->Has(B_DEVICE_MOUNTED, "new device", added);
		if (!mounted)
			snooze(20000);
	}
	EXPECT_TRUE(mounted);

	size_t count = 0;
	{
		std::lock_guard<std::mutex> lock(looper->mu);
		count = looper->messages.size();
	}
	kanso::fs::testing_set_mounts(live);
	snooze(100000);
	{
		std::lock_guard<std::mutex> lock(looper->mu);
		EXPECT_EQ(looper->messages.size(), count);
	}

	live.pop_back();
	kanso::fs::testing_set_mounts(live);
	bool unmounted = false;
	for (int spin = 0; spin < 50 && !unmounted; spin++) {
		unmounted = looper->Has(B_DEVICE_UNMOUNTED, "device", added);
		if (!unmounted)
			snooze(20000);
	}
	EXPECT_TRUE(unmounted);

	stop_watching(looper);
	kanso::fs::testing_reset_mounts();
	ASSERT_TRUE(looper->Lock());
	looper->Quit();
}
