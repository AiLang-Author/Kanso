#include "FramebufferPick.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>

#include <gtest/gtest.h>

#ifndef RENKU_FIRST_NIC
#error RENKU_FIRST_NIC
#endif
#ifndef RENKU_INSTALL
#error RENKU_INSTALL
#endif

namespace {

std::string TmpDir() {
	char tmpl[] = "/tmp/renku-hw-test-XXXXXX";
	char* dir = mkdtemp(tmpl);
	if (dir == nullptr)
		return "";
	return dir;
}

void WriteFile(const std::string& path, const std::string& body) {
	std::ofstream out(path.c_str());
	out << body;
}

void MakeNic(const std::string& root, const char* name, bool device, bool wireless) {
	std::string dir = root + "/class/net/" + name;
	mkdir(dir.c_str(), 0755);
	if (device) {
		std::string target = root + "/devnode";
		WriteFile(target, "x");
		symlink(target.c_str(), (dir + "/device").c_str());
	}
	if (wireless)
		mkdir((dir + "/wireless").c_str(), 0755);
}

struct RunResult {
	int status;
	std::string out;
};

RunResult RunInstall(const std::string& table, const std::string& confirm,
	const std::string& args, const std::string& extraEnv) {
	std::string cmd = extraEnv;
	if (!cmd.empty())
		cmd += " ";
	if (!table.empty())
		cmd += "RENKU_INSTALL_TABLE='" + table + "' ";
	if (!confirm.empty())
		cmd += "RENKU_INSTALL_CONFIRM='" + confirm + "' ";
	cmd += std::string(RENKU_INSTALL) + " " + args + " </dev/null 2>&1";
	RunResult result;
	result.status = 1;
	FILE* pipe = popen(cmd.c_str(), "r");
	if (pipe == nullptr)
		return result;
	char buf[256];
	while (fgets(buf, sizeof(buf), pipe) != nullptr)
		result.out += buf;
	int rc = pclose(pipe);
	if (WIFEXITED(rc))
		result.status = WEXITSTATUS(rc);
	else
		result.status = rc;
	return result;
}

}  // namespace

TEST(HW_FirstNic, PicksLowestWiredName) {
	std::string root = TmpDir();
	ASSERT_FALSE(root.empty());
	mkdir((root + "/class").c_str(), 0755);
	mkdir((root + "/class/net").c_str(), 0755);
	MakeNic(root, "wlan0", true, true);
	MakeNic(root, "lo", false, false);
	MakeNic(root, "eth10", true, false);
	MakeNic(root, "eth2", true, false);

	std::string cmd = std::string(RENKU_FIRST_NIC) + " --sysfs '" + root + "'";
	FILE* pipe = popen(cmd.c_str(), "r");
	ASSERT_NE(pipe, nullptr);
	char buf[64];
	ASSERT_NE(fgets(buf, sizeof(buf), pipe), nullptr);
	int rc = pclose(pipe);
	EXPECT_EQ(WEXITSTATUS(rc), 0);
	EXPECT_STREQ(buf, "eth10\n");
	std::string cleanup = "rm -rf '" + root + "'";
	int rm = system(cleanup.c_str());
	EXPECT_EQ(rm, 0);
}

TEST(HW_FirstNic, EmptyWhenOnlyWireless) {
	std::string root = TmpDir();
	ASSERT_FALSE(root.empty());
	mkdir((root + "/class").c_str(), 0755);
	mkdir((root + "/class/net").c_str(), 0755);
	MakeNic(root, "wlan0", true, true);
	std::string cmd = std::string(RENKU_FIRST_NIC) + " --sysfs '" + root + "'";
	FILE* pipe = popen(cmd.c_str(), "r");
	ASSERT_NE(pipe, nullptr);
	char buf[64];
	char* got = fgets(buf, sizeof(buf), pipe);
	int rc = pclose(pipe);
	EXPECT_EQ(got, nullptr);
	EXPECT_EQ(WEXITSTATUS(rc), 0);
	std::string cleanup = "rm -rf '" + root + "'";
	EXPECT_EQ(system(cleanup.c_str()), 0);
}

TEST(HW_Framebuffer, PrefersLaterRealNode) {
	std::string root = TmpDir();
	ASSERT_FALSE(root.empty());
	mkdir((root + "/fb0").c_str(), 0755);
	mkdir((root + "/fb1").c_str(), 0755);
	WriteFile(root + "/fb0/name", "simpledrmdrmfb\n");
	WriteFile(root + "/fb1/name", "bochsdrmfb\n");
	renku::FramebufferChoice choice;
	ASSERT_EQ(renku::PickFramebuffer(root.c_str(), &choice), 0);
	EXPECT_STREQ(choice.path, "/dev/fb1");
	EXPECT_STREQ(choice.name, "bochsdrmfb");
	EXPECT_EQ(choice.score, 100);
	EXPECT_EQ(system(("rm -rf '" + root + "'").c_str()), 0);
}

TEST(HW_Framebuffer, TieKeepsLowestIndex) {
	std::string root = TmpDir();
	ASSERT_FALSE(root.empty());
	mkdir((root + "/fb0").c_str(), 0755);
	mkdir((root + "/fb1").c_str(), 0755);
	WriteFile(root + "/fb0/name", "EFI VGA\n");
	WriteFile(root + "/fb1/name", "simple-framebuffer\n");
	renku::FramebufferChoice choice;
	ASSERT_EQ(renku::PickFramebuffer(root.c_str(), &choice), 0);
	EXPECT_EQ(choice.index, 0);
	EXPECT_EQ(choice.score, 10);
	EXPECT_EQ(renku::FramebufferScore(""), 40);
	EXPECT_EQ(renku::FramebufferScore("amdgpudrmfb"), 100);
	EXPECT_EQ(system(("rm -rf '" + root + "'").c_str()), 0);
}

TEST(HW_Framebuffer, SwitchesWhenNameReusedOrNodeGone) {
	renku::FramebufferChoice next;
	std::memset(&next, 0, sizeof(next));
	std::snprintf(next.path, sizeof(next.path), "/dev/fb0");
	std::snprintf(next.name, sizeof(next.name), "amdgpudrmfb");
	next.score = 100;
	next.index = 0;
	EXPECT_TRUE(renku::FramebufferShouldSwitch("/dev/fb0", "simpledrmdrmfb", 10,
		&next, true));
	next.score = 10;
	std::snprintf(next.name, sizeof(next.name), "EFI VGA");
	EXPECT_FALSE(renku::FramebufferShouldSwitch("/dev/fb1", "simpledrmdrmfb", 10,
		&next, true));
	EXPECT_TRUE(renku::FramebufferShouldSwitch("/dev/fb1", "simpledrmdrmfb", 100,
		&next, false));
	EXPECT_FALSE(renku::FramebufferShouldSwitch("/dev/fb0", "amdgpudrmfb", 100,
		&next, true));
	next.score = 100;
	std::snprintf(next.name, sizeof(next.name), "amdgpudrmfb");
	EXPECT_FALSE(renku::FramebufferShouldSwitch("/dev/fb0", "amdgpudrmfb", 100,
		&next, true));
	EXPECT_FALSE(renku::FramebufferShouldSwitch("/dev/fb0", "simpledrmdrmfb", 10,
		nullptr, false));
}

TEST(HW_Install, RefusesNoDevice) {
	RunResult r = RunInstall("", "", "--check", "");
	EXPECT_EQ(r.status, 2);
}

TEST(HW_Install, RefusesBootDisk) {
	std::string root = TmpDir();
	ASSERT_FALSE(root.empty());
	std::string table = root + "/table";
	WriteFile(table, "/dev/sda|QEMU HARDDISK|8G|3|1\n/dev/sdb|QEMU HARDDISK|4G|0|0\n");
	RunResult r = RunInstall(table, "/dev/sda", "--check /dev/sda", "");
	EXPECT_EQ(r.status, 3) << r.out;
	EXPECT_EQ(system(("rm -rf '" + root + "'").c_str()), 0);
}

TEST(HW_Install, RefusesUnknownAndUnconfirmed) {
	std::string root = TmpDir();
	ASSERT_FALSE(root.empty());
	std::string table = root + "/table";
	WriteFile(table, "/dev/sdb|QEMU HARDDISK|4G|0|0\n");
	std::string marker = root + "/WROTE";
	std::string bin = root + "/bin";
	mkdir(bin.c_str(), 0755);
	WriteFile(bin + "/sfdisk", "#!/bin/sh\ntouch '" + marker + "'\n");
	chmod((bin + "/sfdisk").c_str(), 0755);
	const char* hostPath = getenv("PATH");
	if (hostPath == nullptr)
		hostPath = "/usr/bin:/bin";
	std::string pathEnv = "PATH=" + bin + ":" + hostPath;

	RunResult unknown = RunInstall(table, "", "--check /dev/sdc", pathEnv);
	EXPECT_EQ(unknown.status, 4) << unknown.out;

	RunResult unconfirmed = RunInstall(table, "", "--check /dev/sdb", pathEnv);
	EXPECT_EQ(unconfirmed.status, 5) << unconfirmed.out;
	EXPECT_NE(unconfirmed.out.find("model QEMU HARDDISK"), std::string::npos);

	RunResult ok = RunInstall(table, "/dev/sdb", "--check /dev/sdb", pathEnv);
	EXPECT_EQ(ok.status, 0) << ok.out;

	RunResult apply = RunInstall(table, "/dev/sdb", "--apply /dev/sdb", pathEnv);
	EXPECT_EQ(apply.status, 6) << apply.out;

	struct stat st;
	EXPECT_NE(stat(marker.c_str(), &st), 0);
	EXPECT_EQ(system(("rm -rf '" + root + "'").c_str()), 0);
}
