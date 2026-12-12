#include "thread/sandbox_jail.h"

#include <sys/mount.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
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
	request.binary = "/usr/lib/iceweasel/iceweasel";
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

	const char* ro[] = {"/usr", "/lib", "/lib64", "/etc"};
	for (const char* path : ro) {
		kanso::JailBind bind = FindTarget(plan, path);
		EXPECT_EQ(bind.source, path) << path;
		EXPECT_EQ(bind.kind, kanso::JailBindKind::kDirRo) << path;
	}
	EXPECT_TRUE(FindTarget(plan, "/lib64").optional);

	const char* noexec[] = {"/bin", "/sbin"};
	for (const char* path : noexec) {
		kanso::JailBind bind = FindTarget(plan, path);
		EXPECT_EQ(bind.source, path) << path;
		EXPECT_EQ(bind.kind, kanso::JailBindKind::kDirRoNoExec) << path;
		EXPECT_FALSE(bind.optional) << path;
	}
	kanso::JailBind usr_bin = FindTarget(plan, "/usr/bin");
	EXPECT_EQ(usr_bin.source, "/usr/bin");
	EXPECT_EQ(usr_bin.kind, kanso::JailBindKind::kDirRoNoExec);
	EXPECT_TRUE(usr_bin.optional);

	// The engine is under /usr, which is already bound. A second bind of
	// the same tree is not the plan.
	EXPECT_FALSE(HasTarget(plan, "/usr/lib/iceweasel"));

	kanso::JailBind home = FindTarget(plan, "/root");
	EXPECT_EQ(home.source, "/data/sandboxes/iceweasel/home");
	EXPECT_EQ(home.kind, kanso::JailBindKind::kDirRwNoExec);
	kanso::JailBind tmp = FindTarget(plan, "/tmp");
	EXPECT_EQ(tmp.source, "/data/sandboxes/iceweasel/tmp");
	EXPECT_EQ(tmp.kind, kanso::JailBindKind::kDirRwNoExec);

	unsigned long roFlags = kanso::JailRoRemountFlags();
	EXPECT_EQ(roFlags & MS_RDONLY, static_cast<unsigned long>(MS_RDONLY));
	EXPECT_EQ(roFlags & MS_BIND, static_cast<unsigned long>(MS_BIND));
	EXPECT_EQ(roFlags & MS_NOSUID, static_cast<unsigned long>(MS_NOSUID));
	EXPECT_EQ(roFlags & MS_NODEV, static_cast<unsigned long>(MS_NODEV));
	EXPECT_EQ(roFlags & MS_REMOUNT, static_cast<unsigned long>(MS_REMOUNT));
	EXPECT_EQ(roFlags & MS_NOEXEC, 0ul);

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

TEST(SandboxJail, IceweaselCatalogJailsTheEngine)
{
	std::string dir = TmpDir();
	ASSERT_FALSE(dir.empty());
	std::string root = dir + "/iceweasel";
	std::string catalog = dir + "/sandboxes.tab";
	{
		std::ofstream out(catalog);
		out << "iceweasel\t/usr/lib/iceweasel/iceweasel\t" << root << "\n";
	}
	kanso::JailPlan plan;
	int err = 0;
	EXPECT_EQ(kanso::JailMatchBinary("/usr/lib/iceweasel/iceweasel",
		catalog.c_str(), &plan, &err), kanso::JailMatch::kReady);
	EXPECT_EQ(err, 0);
	EXPECT_EQ(plan.id, "iceweasel");
	EXPECT_EQ(plan.role, "sandbox_iceweasel");
	EXPECT_FALSE(plan.use_overlay);
	EXPECT_EQ(plan.binary, "/usr/lib/iceweasel/iceweasel");

	err = 0;
	EXPECT_EQ(kanso::JailMatchBinary("/usr/bin/Iceweasel", catalog.c_str(),
		&plan, &err), kanso::JailMatch::kNone);

	unlink(catalog.c_str());
	rmdir((root + "/home/.config/kanso").c_str());
	rmdir((root + "/home/.config").c_str());
	rmdir((root + "/home").c_str());
	rmdir((root + "/tmp").c_str());
	rmdir((root + "/upper").c_str());
	rmdir((root + "/work").c_str());
	rmdir(root.c_str());
	rmdir(dir.c_str());
}

void RemoveSandboxTree(const std::string& root)
{
	rmdir((root + "/home/.config/kanso").c_str());
	rmdir((root + "/home/.config").c_str());
	rmdir((root + "/home").c_str());
	rmdir((root + "/tmp").c_str());
	rmdir((root + "/upper").c_str());
	rmdir((root + "/work").c_str());
	rmdir(root.c_str());
}

kanso::JailRequest IceweaselRequest()
{
	kanso::JailRequest request;
	request.id = "iceweasel";
	request.binary = "/usr/lib/iceweasel/iceweasel";
	request.root = "/data/sandboxes/iceweasel";
	request.package_dir = "/usr/lib/iceweasel";
	return request;
}

TEST(SandboxJail, DownloadShareIsNoexec)
{
	kanso::JailRequest request = IceweaselRequest();
	kanso::JailShare downloads;
	downloads.source = "/data/users/user/Downloads";
	downloads.target = "/root/Downloads";
	downloads.write = true;
	kanso::JailShare shared;
	shared.source = "/data/shared/Downloads";
	shared.target = "/root/Shared";
	shared.write = false;
	request.shares.push_back(downloads);
	request.shares.push_back(shared);

	kanso::JailPlan plan;
	std::string error;
	ASSERT_TRUE(kanso::JailBuildPlan(request, &plan, &error)) << error;

	kanso::JailBind home = FindTarget(plan, "/root");
	kanso::JailBind dl = FindTarget(plan, "/root/Downloads");
	EXPECT_EQ(dl.source, "/data/users/user/Downloads");
	EXPECT_EQ(dl.kind, kanso::JailBindKind::kDirRwNoExec);
	EXPECT_FALSE(dl.optional);
	kanso::JailBind ro = FindTarget(plan, "/root/Shared");
	EXPECT_EQ(ro.source, "/data/shared/Downloads");
	EXPECT_EQ(ro.kind, kanso::JailBindKind::kDirRoNoExec);
	EXPECT_FALSE(ro.optional);

	int home_at = -1;
	int share_at = -1;
	for (int i = 0; i < static_cast<int>(plan.binds.size()); i++) {
		if (plan.binds[static_cast<size_t>(i)].target == "/root")
			home_at = i;
		if (plan.binds[static_cast<size_t>(i)].target == "/root/Downloads")
			share_at = i;
	}
	EXPECT_GT(share_at, home_at);
	EXPECT_EQ(home.kind, kanso::JailBindKind::kDirRwNoExec);
}

TEST(SandboxJail, BadDocumentShareIsRejected)
{
	const char* sources[] = {
		"/tmp/Downloads",
		"/data/users",
		"/data/shared",
		"/data/sandboxes/iceweasel/home",
		"/data/users/../etc",
	};
	for (const char* source : sources) {
		kanso::JailRequest request = IceweaselRequest();
		kanso::JailShare share;
		share.source = source;
		share.target = "/root/Downloads";
		share.write = true;
		request.shares.push_back(share);
		kanso::JailPlan plan;
		std::string error;
		EXPECT_FALSE(kanso::JailBuildPlan(request, &plan, &error)) << source;
		EXPECT_EQ(error, "bad document share") << source;
	}

	const char* targets[] = {
		"/root",
		"/tmp/Downloads",
		"/root/../etc",
		"root/Downloads",
	};
	for (const char* target : targets) {
		kanso::JailRequest request = IceweaselRequest();
		kanso::JailShare share;
		share.source = "/data/users/user/Downloads";
		share.target = target;
		share.write = true;
		request.shares.push_back(share);
		kanso::JailPlan plan;
		std::string error;
		EXPECT_FALSE(kanso::JailBuildPlan(request, &plan, &error)) << target;
		EXPECT_EQ(error, "bad document share") << target;
	}
}

TEST(SandboxJail, CatalogShareBadFlagsAreBroken)
{
	std::string dir = TmpDir();
	ASSERT_FALSE(dir.empty());
	std::string catalog = dir + "/sandboxes.tab";
	{
		std::ofstream out(catalog);
		out << "iceweasel\t/usr/lib/iceweasel/iceweasel\t" << dir << "/iceweasel\n";
		out << "iceweasel\t@\t/data/users/user/Downloads\t/root/Downloads\texec\n";
	}
	kanso::JailPlan plan;
	int err = 0;
	EXPECT_EQ(kanso::JailMatchBinary("/usr/lib/iceweasel/iceweasel",
		catalog.c_str(), &plan, &err), kanso::JailMatch::kBroken);
	EXPECT_EQ(err, EINVAL);

	{
		std::ofstream out(catalog);
		out << "iceweasel\t/usr/lib/iceweasel/iceweasel\t" << dir << "/iceweasel\n";
		out << "iceweasel\t@\t/tmp/downloads\t/root/Downloads\trw\n";
	}
	err = 0;
	EXPECT_EQ(kanso::JailMatchBinary("/usr/lib/iceweasel/iceweasel",
		catalog.c_str(), &plan, &err), kanso::JailMatch::kBroken);
	EXPECT_EQ(err, EINVAL);

	{
		std::ofstream out(catalog);
		out << "iceweasel\t/usr/lib/iceweasel/iceweasel\t" << dir << "/iceweasel\n";
		out << "iceweasel\t@\t/data/users/user/Downloads\t/root/Downloads\trw\textra\n";
	}
	err = 0;
	EXPECT_EQ(kanso::JailMatchBinary("/usr/lib/iceweasel/iceweasel",
		catalog.c_str(), &plan, &err), kanso::JailMatch::kBroken);
	EXPECT_EQ(err, EINVAL);

	unlink(catalog.c_str());
	rmdir(dir.c_str());
}

TEST(SandboxJail, CatalogShareForAnotherIdIsIgnored)
{
	std::string dir = TmpDir();
	ASSERT_FALSE(dir.empty());
	std::string root = dir + "/iceweasel";
	std::string catalog = dir + "/sandboxes.tab";
	{
		std::ofstream out(catalog);
		out << "iceweasel\t/usr/lib/iceweasel/iceweasel\t" << root << "\n";
		out << "grok\t@\t/tmp/nope\t/tmp/nope\tbogus\n";
	}
	kanso::JailPlan plan;
	int err = 0;
	EXPECT_EQ(kanso::JailMatchBinary("/usr/lib/iceweasel/iceweasel",
		catalog.c_str(), &plan, &err), kanso::JailMatch::kReady);
	EXPECT_EQ(err, 0);
	EXPECT_FALSE(HasTarget(plan, "/tmp/nope"));
	EXPECT_FALSE(HasTarget(plan, "/root/Downloads"));
	unlink(catalog.c_str());
	RemoveSandboxTree(root);
	rmdir(dir.c_str());
}

TEST(SandboxJail, CatalogDownloadShareIsParsed)
{
	std::string dir = TmpDir();
	ASSERT_FALSE(dir.empty());
	std::string root = dir + "/iceweasel";
	std::string catalog = dir + "/sandboxes.tab";
	{
		std::ofstream out(catalog);
		out << "iceweasel\t@\t/data/users/user/Downloads\t/root/Downloads\trw\n";
		out << "iceweasel\t/usr/lib/iceweasel/iceweasel\t" << root << "\n";
	}
	struct stat before;
	bool data_existed = stat("/data", &before) == 0;
	kanso::JailPlan plan;
	int err = 0;
	kanso::JailMatch match = kanso::JailMatchBinary("/usr/lib/iceweasel/iceweasel",
		catalog.c_str(), &plan, &err);
	kanso::JailBind share = FindTarget(plan, "/root/Downloads");
	EXPECT_EQ(share.source, "/data/users/user/Downloads");
	EXPECT_EQ(share.target, "/root/Downloads");
	EXPECT_EQ(share.kind, kanso::JailBindKind::kDirRwNoExec);
	EXPECT_FALSE(share.optional);
	if (geteuid() == 0) {
		EXPECT_EQ(match, kanso::JailMatch::kReady);
		rmdir("/data/users/user/Downloads");
		rmdir("/data/users/user");
		rmdir("/data/users");
		if (!data_existed)
			rmdir("/data");
		RemoveSandboxTree(root);
	} else {
		// The row was accepted. Creating /data is not allowed for this user,
		// so the launch fails closed before the sandbox tree is made.
		EXPECT_EQ(match, kanso::JailMatch::kBroken);
		EXPECT_EQ(err, EACCES);
		if (!data_existed) {
			struct stat st;
			EXPECT_NE(stat("/data", &st), 0);
		}
	}
	unlink(catalog.c_str());
	rmdir(dir.c_str());
}
