#include "thread/sandbox_jail.h"

#include <sys/mount.h>
#include <unistd.h>

#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

namespace {

std::string TmpDir()
{
	char templ[] = "/tmp/vfs-m-jail-XXXXXX";
	char* made = mkdtemp(templ);
	EXPECT_NE(made, nullptr);
	return made == nullptr ? std::string() : std::string(made);
}

kanso::JailBind FindTarget(const kanso::JailPlan& plan, const std::string& target)
{
	for (const kanso::JailBind& bind : plan.binds) {
		if (bind.target == target)
			return bind;
	}
	return {};
}

bool HasTarget(const kanso::JailPlan& plan, const std::string& target)
{
	return !FindTarget(plan, target).target.empty();
}

}  // namespace

TEST(SandboxJail, PlanBindsAndFlags)
{
	kanso::JailRequest request;
	request.id = "iceweasel";
	request.binary = "/usr/bin/Iceweasel";
	request.root = "/data/sandboxes/iceweasel";
	request.package_dir = "/usr/lib/iceweasel";
	request.have_lib64 = true;
	request.devices = {
		"/dev/null",
		"/dev/dri/renderD128",
		"/dev/dri/card0",
		"/dev/fb0",
		"/dev/input/event0",
		"/dev/snd/pcmC0D0p",
	};

	kanso::JailPlan plan;
	std::string error;
	ASSERT_TRUE(kanso::JailBuildPlan(request, &plan, &error)) << error;
	EXPECT_FALSE(plan.use_overlay);
	EXPECT_EQ(plan.role, "sandbox_iceweasel");

	const char* ro[] = {"/usr", "/lib", "/lib64", "/bin", "/sbin", "/etc"};
	for (const char* path : ro) {
		kanso::JailBind bind = FindTarget(plan, path);
		EXPECT_EQ(bind.source, path) << path;
		EXPECT_EQ(bind.kind, kanso::JailBindKind::kDirRo) << path;
	}
	EXPECT_TRUE(FindTarget(plan, "/lib64").optional);

	// The engine is under /usr, which is already bound. A second bind of
	// the same tree is not the plan.
	EXPECT_FALSE(HasTarget(plan, "/usr/lib/iceweasel"));

	kanso::JailBind home = FindTarget(plan, "/root");
	EXPECT_EQ(home.source, "/data/sandboxes/iceweasel/home");
	EXPECT_EQ(home.kind, kanso::JailBindKind::kDirRw);
	kanso::JailBind tmp = FindTarget(plan, "/tmp");
	EXPECT_EQ(tmp.source, "/data/sandboxes/iceweasel/tmp");
	EXPECT_EQ(tmp.kind, kanso::JailBindKind::kDirRw);

	unsigned long roFlags = kanso::JailRoRemountFlags();
	EXPECT_EQ(roFlags & MS_RDONLY, static_cast<unsigned long>(MS_RDONLY));
	EXPECT_EQ(roFlags & MS_BIND, static_cast<unsigned long>(MS_BIND));
	EXPECT_EQ(roFlags & MS_NOSUID, static_cast<unsigned long>(MS_NOSUID));
	EXPECT_EQ(roFlags & MS_NODEV, static_cast<unsigned long>(MS_NODEV));
	EXPECT_EQ(roFlags & MS_REMOUNT, static_cast<unsigned long>(MS_REMOUNT));

	ASSERT_EQ(plan.devices.size(), 3u);
	EXPECT_EQ(plan.devices[0], "/dev/null");
	EXPECT_EQ(plan.devices[1], "/dev/dri/renderD128");
	EXPECT_EQ(plan.devices[2], "/dev/snd/pcmC0D0p");
}

TEST(SandboxJail, PackageOutsideUsrIsBound)
{
	kanso::JailRequest request;
	request.id = "pkg";
	request.binary = "/opt/demo/bin/app";
	request.root = "/data/sandboxes/pkg";
	request.package_dir = "/opt/demo";
	request.have_lib64 = false;

	kanso::JailPlan plan;
	ASSERT_TRUE(kanso::JailBuildPlan(request, &plan, nullptr));
	EXPECT_FALSE(HasTarget(plan, "/lib64"));
	kanso::JailBind pkg = FindTarget(plan, "/opt/demo");
	EXPECT_EQ(pkg.source, "/opt/demo");
	EXPECT_EQ(pkg.kind, kanso::JailBindKind::kDirRo);
	EXPECT_FALSE(pkg.optional);
}

TEST(SandboxJail, DevicesRejectFramebufferAndInput)
{
	EXPECT_TRUE(kanso::JailDeviceAllowed("/dev/null"));
	EXPECT_TRUE(kanso::JailDeviceAllowed("/dev/dri/renderD128"));
	EXPECT_TRUE(kanso::JailDeviceAllowed("/dev/snd/controlC0"));
	EXPECT_FALSE(kanso::JailDeviceAllowed("/dev/fb0"));
	EXPECT_FALSE(kanso::JailDeviceAllowed("/dev/dri/card0"));
	EXPECT_FALSE(kanso::JailDeviceAllowed("/dev/dri/card1"));
	EXPECT_FALSE(kanso::JailDeviceAllowed("/dev/input/event0"));
	EXPECT_FALSE(kanso::JailDeviceAllowed("/dev/input/mice"));
	EXPECT_FALSE(kanso::JailDeviceAllowed("/dev/snd"));
	EXPECT_FALSE(kanso::JailDeviceAllowed("/dev/mem"));
}

TEST(SandboxJail, PodAddsProcSysAndDev)
{
	kanso::JailRequest request;
	request.id = "test";
	request.binary = "/bin/true";
	request.root = "/data/sandboxes/test";
	request.devices = {"/dev/null", "/dev/fb0"};

	kanso::JailPlan plan;
	ASSERT_TRUE(kanso::JailBuildPlan(request, &plan, nullptr));
	kanso::JailPod pod{};
	ASSERT_TRUE(kanso::JailFillPod(plan, &pod));
	EXPECT_EQ(pod.active, 1);

	bool saw_dev = false;
	bool saw_shm = false;
	bool saw_proc = false;
	bool saw_sys = false;
	bool saw_fb = false;
	bool saw_null = false;
	for (int i = 0; i < pod.nbinds; i++) {
		std::string target = pod.binds[i].target;
		if (target == "/dev" && pod.binds[i].kind == static_cast<int>(kanso::JailBindKind::kTmpfs))
			saw_dev = true;
		if (target == "/dev/shm")
			saw_shm = true;
		if (target == "/proc" && pod.binds[i].kind == static_cast<int>(kanso::JailBindKind::kProc))
			saw_proc = true;
		if (target == "/sys" && pod.binds[i].kind == static_cast<int>(kanso::JailBindKind::kSysfs))
			saw_sys = true;
		if (target == "/dev/fb0")
			saw_fb = true;
		if (target == "/dev/null")
			saw_null = true;
	}
	EXPECT_TRUE(saw_dev);
	EXPECT_TRUE(saw_shm);
	EXPECT_TRUE(saw_proc);
	EXPECT_TRUE(saw_sys);
	EXPECT_TRUE(saw_null);
	EXPECT_FALSE(saw_fb);
}

TEST(SandboxJail, BrokenBindSourceDoesNotMatchReady)
{
	std::string dir = TmpDir();
	ASSERT_FALSE(dir.empty());
	std::string catalog = dir + "/sandboxes.tab";
	{
		std::ofstream out(catalog);
		out << "broken\t/bin/true\t" << dir << "/root\t/no/such/vfs-m-bind\n";
		out << "plain\t/bin/false\t" << dir << "/plain\n";
	}
	kanso::JailPlan plan;
	int err = 0;
	EXPECT_EQ(kanso::JailMatchBinary("/bin/true", catalog.c_str(), &plan, &err),
		kanso::JailMatch::kBroken);
	EXPECT_EQ(err, ENOENT);

	err = 0;
	EXPECT_EQ(kanso::JailMatchBinary("/bin/false", catalog.c_str(), &plan, &err),
		kanso::JailMatch::kReady);
	EXPECT_EQ(plan.id, "plain");
	EXPECT_EQ(plan.role, "sandbox_plain");
	EXPECT_FALSE(plan.use_overlay);

	err = 0;
	EXPECT_EQ(kanso::JailMatchBinary("/bin/echo", catalog.c_str(), &plan, &err),
		kanso::JailMatch::kNone);
	unlink(catalog.c_str());
	rmdir((dir + "/plain/home/.config/kanso").c_str());
	rmdir((dir + "/plain/home/.config").c_str());
	rmdir((dir + "/plain/home").c_str());
	rmdir((dir + "/plain/tmp").c_str());
	rmdir((dir + "/plain/upper").c_str());
	rmdir((dir + "/plain/work").c_str());
	rmdir((dir + "/plain").c_str());
	rmdir(dir.c_str());
}

TEST(SandboxJail, EnvComesFromTheLauncher)
{
	std::vector<std::string> env = {
		"PATH=/bin",
		"HOME=/tmp/evil",
		"KANSO_SANDBOX_ID=other",
		"KANSO_SANDBOX_ROLE=sandbox_evil",
		"LANG=C",
	};
	kanso::JailPlan plan;
	plan.id = "test";
	plan.role = "sandbox_test";
	kanso::JailApplyEnv(&env, plan);
	bool saw_evil = false;
	bool saw_role = false;
	bool saw_home = false;
	bool saw_path = false;
	for (const std::string& entry : env) {
		if (entry.find("evil") != std::string::npos)
			saw_evil = true;
		if (entry == "KANSO_SANDBOX_ROLE=sandbox_test")
			saw_role = true;
		if (entry == "HOME=/root")
			saw_home = true;
		if (entry == "PATH=/bin")
			saw_path = true;
	}
	EXPECT_FALSE(saw_evil);
	EXPECT_TRUE(saw_role);
	EXPECT_TRUE(saw_home);
	EXPECT_TRUE(saw_path);
}

TEST(SandboxJail, HostScanSkipsForbiddenDevices)
{
	std::vector<std::string> devices;
	ASSERT_TRUE(kanso::JailCollectDevices(&devices));
	EXPECT_FALSE(devices.empty());
	for (const std::string& dev : devices) {
		EXPECT_TRUE(kanso::JailDeviceAllowed(dev)) << dev;
		EXPECT_EQ(dev.find("/dev/fb"), std::string::npos) << dev;
		EXPECT_EQ(dev.find("/dev/input"), std::string::npos) << dev;
		EXPECT_EQ(dev.find("/dev/dri/card"), std::string::npos) << dev;
	}
}
