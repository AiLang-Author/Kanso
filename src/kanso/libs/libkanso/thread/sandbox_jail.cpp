#include "thread/sandbox_jail.h"

#include <fcntl.h>
#include <linux/capability.h>
#include <sched.h>
#include <sys/mount.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <string>
#include <vector>

#ifndef SYS_pivot_root
#define SYS_pivot_root 155
#endif

namespace kanso {
namespace {

constexpr unsigned long kPrivate = MS_REC | MS_PRIVATE;

bool IdOk(const std::string& id)
{
	if (id.empty() || id.size() >= 64)
		return false;
	for (char c : id) {
		bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
			|| (c >= '0' && c <= '9') || c == '_' || c == '-';
		if (!ok)
			return false;
	}
	return true;
}

bool AbsolutePath(const std::string& path)
{
	if (path.size() < 1 || path[0] != '/')
		return false;
	if (path.find("..") != std::string::npos)
		return false;
	return path.size() < static_cast<size_t>(kJailPath);
}

bool UnderPrefix(const std::string& path, const std::string& prefix)
{
	if (path == prefix)
		return true;
	if (prefix.empty() || prefix == "/")
		return false;
	return path.size() > prefix.size()
		&& path.compare(0, prefix.size(), prefix) == 0
		&& path[prefix.size()] == '/';
}

bool DirKind(JailBindKind kind)
{
	return kind == JailBindKind::kDirRo || kind == JailBindKind::kDirRw
		|| kind == JailBindKind::kDirRoNoExec
		|| kind == JailBindKind::kDirRwNoExec;
}

// A child of the prefix. The prefix directory itself would mount every tree.
bool StrictUnder(const std::string& path, const std::string& prefix)
{
	return UnderPrefix(path, prefix) && path != prefix;
}

// Document trees the capability table exports. Nowhere else.
bool ShareSource(const std::string& path)
{
	return StrictUnder(path, "/data/users") || StrictUnder(path, "/data/shared");
}

// Inside the jail home, and not the home directory itself. /root is the
// private tree. A share replaces one directory under it.
bool ShareTarget(const std::string& path)
{
	if (!AbsolutePath(path) || path == "/root")
		return false;
	return UnderPrefix(path, "/root");
}

bool CopyPath(char* dst, const std::string& src)
{
	if (src.size() + 1 > static_cast<size_t>(kJailPath))
		return false;
	memcpy(dst, src.c_str(), src.size() + 1);
	return true;
}

void AddDir(std::vector<JailBind>* binds, const std::string& source,
	const std::string& target, JailBindKind kind, bool optional)
{
	JailBind bind;
	bind.source = source;
	bind.target = target;
	bind.kind = kind;
	bind.optional = optional;
	binds->push_back(bind);
}

bool DirExists(const std::string& path)
{
	struct stat st;
	if (stat(path.c_str(), &st) != 0)
		return false;
	return S_ISDIR(st.st_mode);
}

bool NodeExists(const std::string& path)
{
	struct stat st;
	return stat(path.c_str(), &st) == 0 && !S_ISDIR(st.st_mode);
}

bool EnsureDir(const std::string& path)
{
	struct stat st;
	if (stat(path.c_str(), &st) == 0) {
		if (S_ISDIR(st.st_mode))
			return true;
		// A catalog root that walks through a file must not look like EIO.
		errno = ENOTDIR;
		return false;
	}
	if (mkdir(path.c_str(), 0755) == 0)
		return true;
	return false;
}

std::string JoinPath(const std::string& root, const char* leaf)
{
	if (!root.empty() && root.back() == '/')
		return root + leaf;
	return root + "/" + leaf;
}

// sandbox_tree is false until home and tmp have been created. Those
// sources live under plan->root. A missing /usr or package dir is a
// broken row. A missing home is created, not reported, on the first pass.
int SourcesReady(JailPlan* plan, bool sandbox_tree)
{
	std::vector<JailBind> kept;
	kept.reserve(plan->binds.size());
	for (const JailBind& bind : plan->binds) {
		if (!DirKind(bind.kind))
			continue;
		bool under_root = UnderPrefix(bind.source, plan->root) || bind.source == plan->root;
		if (!sandbox_tree && under_root) {
			kept.push_back(bind);
			continue;
		}
		if (!DirExists(bind.source)) {
			if (bind.optional)
				continue;
			errno = ENOENT;
			return -1;
		}
		kept.push_back(bind);
	}
	plan->binds.swap(kept);
	return 0;
}

bool EnsureTree(const std::string& path)
{
	if (path.empty() || path[0] != '/')
		return false;
	for (size_t i = 1; i <= path.size(); i++) {
		if (i != path.size() && path[i] != '/')
			continue;
		if (!EnsureDir(path.substr(0, i)))
			return false;
	}
	return true;
}

bool PrepareShareDirs(const JailPlan& plan)
{
	for (const JailBind& bind : plan.binds) {
		if (!ShareSource(bind.source))
			continue;
		if (!EnsureTree(bind.source))
			return false;
	}
	return true;
}

bool PrepareSandboxDirs(const JailPlan& plan)
{
	if (!EnsureTree(plan.root))
		return false;
	const std::string home = JoinPath(plan.root, "home");
	const std::string tmp = JoinPath(plan.root, "tmp");
	const std::string upper = JoinPath(plan.root, "upper");
	const std::string work = JoinPath(plan.root, "work");
	const std::string cfg = JoinPath(home, ".config");
	const std::string sett = JoinPath(cfg, "kanso");
	return EnsureDir(home) && EnsureDir(tmp) && EnsureDir(upper)
		&& EnsureDir(work) && EnsureDir(cfg) && EnsureDir(sett);
}

void PushDevice(std::vector<std::string>* out, const std::string& path)
{
	if (!JailDeviceAllowed(path) || !NodeExists(path))
		return;
	for (const std::string& have : *out) {
		if (have == path)
			return;
	}
	out->push_back(path);
}

void ScanDir(std::vector<std::string>* out, const char* dir)
{
	DIR* dp = opendir(dir);
	if (dp == nullptr)
		return;
	while (dirent* ent = readdir(dp)) {
		if (ent->d_name[0] == '.')
			continue;
		PushDevice(out, std::string(dir) + "/" + ent->d_name);
	}
	closedir(dp);
}

// False when the line has more than cap fields. *nout still receives the
// fields that fit, so a share row with an extra column stays visible.
bool SplitFields(const std::string& line, std::string* fields, int cap, int* nout)
{
	int n = 0;
	bool overflow = false;
	std::string cur;
	for (char c : line) {
		if (c == '\t') {
			if (n >= cap) {
				overflow = true;
				break;
			}
			fields[n++] = cur;
			cur.clear();
			continue;
		}
		if (c != '\r')
			cur.push_back(c);
	}
	if (!overflow) {
		if (n >= cap)
			overflow = true;
		else
			fields[n++] = cur;
	}
	if (nout != nullptr)
		*nout = n;
	return !overflow && n > 0;
}

// --- child side. No malloc, no stdio, no libc path helpers. ---

int Sys(long nr, long a = 0, long b = 0, long c = 0, long d = 0, long e = 0)
{
	return static_cast<int>(syscall(nr, a, b, c, d, e));
}

void UToA(char* dst, unsigned value)
{
	char tmp[16];
	int n = 0;
	if (value == 0) {
		dst[0] = '0';
		dst[1] = '\0';
		return;
	}
	while (value > 0 && n < 16) {
		tmp[n++] = static_cast<char>('0' + (value % 10));
		value /= 10;
	}
	int i = 0;
	while (n > 0)
		dst[i++] = tmp[--n];
	dst[i] = '\0';
}

int JoinAbs(char* out, int cap, const char* root, const char* target)
{
	int i = 0;
	for (; root[0] != '\0' && i < cap - 1; root++, i++)
		out[i] = *root;
	if (*root != '\0')
		return -1;
	if (i > 1 && out[i - 1] == '/')
		i--;
	if (target[0] != '/') {
		if (i >= cap - 1)
			return -1;
		out[i++] = '/';
	}
	for (; *target != '\0' && i < cap - 1; target++, i++)
		out[i] = *target;
	if (*target != '\0')
		return -1;
	out[i] = '\0';
	return 0;
}

int MkdirOne(const char* path)
{
	if (Sys(SYS_mkdir, reinterpret_cast<long>(path), 0755) == 0)
		return 0;
	if (errno == EEXIST)
		return 0;
	return -1;
}

// Create every directory component of an absolute path. When file is
// true, the last component is left for the caller to create as a file.
int MkdirComponents(const char* path, bool file)
{
	char buf[512];
	int n = 0;
	for (; path[n] != '\0' && n < static_cast<int>(sizeof(buf) - 1); n++)
		buf[n] = path[n];
	if (path[n] != '\0') {
		errno = ENAMETOOLONG;
		return -1;
	}
	buf[n] = '\0';
	int last = file ? -1 : n;
	if (file) {
		for (int i = n - 1; i > 0; i--) {
			if (buf[i] == '/') {
				last = i;
				break;
			}
		}
		if (last < 0) {
			errno = EINVAL;
			return -1;
		}
	}
	for (int i = 1; i < last; i++) {
		if (buf[i] != '/')
			continue;
		buf[i] = '\0';
		if (MkdirOne(buf) != 0)
			return -1;
		buf[i] = '/';
	}
	if (!file && MkdirOne(buf) != 0)
		return -1;
	return 0;
}

int BindMount(const char* source, const char* target, bool readonly, bool file,
	bool noexec)
{
	if (MkdirComponents(target, file) != 0)
		return -1;
	if (file) {
		long fd = syscall(SYS_openat, AT_FDCWD, target,
			O_CREAT | O_WRONLY | O_CLOEXEC, 0644);
		if (fd < 0)
			return -1;
		syscall(SYS_close, fd);
	}
	if (Sys(SYS_mount, reinterpret_cast<long>(source),
			reinterpret_cast<long>(target), 0, MS_BIND, 0) != 0)
		return -1;
	if (!readonly && !noexec)
		return 0;
	unsigned long flags = MS_BIND | MS_REMOUNT | MS_NOSUID | MS_NODEV;
	if (readonly)
		flags |= MS_RDONLY;
	if (noexec)
		flags |= MS_NOEXEC;
	if (Sys(SYS_mount, 0, reinterpret_cast<long>(target), 0,
			static_cast<long>(flags), 0) != 0)
		return -1;
	return 0;
}

int MountTmpfs(const char* target, const char* data)
{
	if (MkdirOne(target) != 0)
		return -1;
	return Sys(SYS_mount, reinterpret_cast<long>("tmpfs"),
		reinterpret_cast<long>(target), reinterpret_cast<long>("tmpfs"),
		MS_NOSUID | MS_NODEV, reinterpret_cast<long>(data));
}

int ApplyBind(const char* newroot, const JailPodBind* bind)
{
	char target[512];
	if (JoinAbs(target, static_cast<int>(sizeof(target)), newroot, bind->target) != 0) {
		errno = ENAMETOOLONG;
		return -1;
	}
	auto kind = static_cast<JailBindKind>(bind->kind);
	if (kind == JailBindKind::kDirRo)
		return BindMount(bind->source, target, true, false, false);
	if (kind == JailBindKind::kDirRw)
		return BindMount(bind->source, target, false, false, false);
	if (kind == JailBindKind::kDirRoNoExec)
		return BindMount(bind->source, target, true, false, true);
	if (kind == JailBindKind::kDirRwNoExec)
		return BindMount(bind->source, target, false, false, true);
	if (kind == JailBindKind::kFileRw)
		return BindMount(bind->source, target, false, true, false);
	if (kind == JailBindKind::kTmpfs) {
		const char* data = "mode=755";
		const char* shm = "/dev/shm";
		const char* got = bind->target;
		bool same = true;
		for (int i = 0; shm[i] != '\0' || got[i] != '\0'; i++) {
			if (shm[i] != got[i]) {
				same = false;
				break;
			}
		}
		if (same)
			data = "mode=1777";
		return MountTmpfs(target, data);
	}
	if (kind == JailBindKind::kProc) {
		if (MkdirOne(target) != 0)
			return -1;
		return Sys(SYS_mount, reinterpret_cast<long>("proc"),
			reinterpret_cast<long>(target), reinterpret_cast<long>("proc"),
			MS_NOSUID | MS_NODEV | MS_NOEXEC, 0);
	}
	if (kind == JailBindKind::kSysfs) {
		if (MkdirOne(target) != 0)
			return -1;
		if (Sys(SYS_mount, reinterpret_cast<long>("sysfs"),
				reinterpret_cast<long>(target), reinterpret_cast<long>("sysfs"),
				MS_NOSUID | MS_NODEV | MS_NOEXEC, 0) != 0)
			return -1;
		// Not a bind. MS_BIND on this remount would change the mount type.
		return Sys(SYS_mount, 0, reinterpret_cast<long>(target), 0,
			MS_REMOUNT | MS_RDONLY | MS_NOSUID | MS_NODEV | MS_NOEXEC, 0);
	}
	errno = EINVAL;
	return -1;
}

int MakeNewRoot(char* newroot, int cap)
{
	char pid[16];
	UToA(pid, static_cast<unsigned>(syscall(SYS_getpid)));
	const char* prefix = "/run/kanso/jail/";
	int n = 0;
	for (int i = 0; prefix[i] != '\0'; i++) {
		if (n >= cap - 1) {
			errno = ENAMETOOLONG;
			return -1;
		}
		newroot[n++] = prefix[i];
	}
	for (int i = 0; pid[i] != '\0'; i++) {
		if (n >= cap - 1) {
			errno = ENAMETOOLONG;
			return -1;
		}
		newroot[n++] = pid[i];
	}
	newroot[n] = '\0';
	if (MkdirOne(newroot) != 0)
		return -1;
	return MountTmpfs(newroot, "mode=755");
}

int PivotAway(const char* newroot)
{
	char old[512];
	if (JoinAbs(old, static_cast<int>(sizeof(old)), newroot, "/.old") != 0) {
		errno = ENAMETOOLONG;
		return -1;
	}
	if (MkdirOne(old) != 0)
		return -1;
	if (Sys(SYS_chdir, reinterpret_cast<long>(newroot)) != 0)
		return -1;
	if (Sys(SYS_pivot_root, reinterpret_cast<long>("."),
			reinterpret_cast<long>(".old")) != 0)
		return -1;
	if (Sys(SYS_chdir, reinterpret_cast<long>("/")) != 0)
		return -1;
	if (Sys(SYS_umount2, reinterpret_cast<long>("/.old"), MNT_DETACH) != 0)
		return -1;
	// The old root is gone. A leftover directory does not name it.
	Sys(SYS_rmdir, reinterpret_cast<long>("/.old"));
	return 0;
}

int DropCaps()
{
	if (Sys(SYS_prctl, PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0)
		return -1;
	const int caps[] = {
		CAP_DAC_READ_SEARCH,
		CAP_NET_ADMIN,
		CAP_NET_RAW,
		CAP_SYS_MODULE,
		CAP_SYS_RAWIO,
		CAP_SYS_PTRACE,
		CAP_SYS_ADMIN,
		CAP_SYS_BOOT,
		CAP_SYS_TIME,
		CAP_MKNOD,
	};
	for (int cap : caps) {
		// A failed drop must not exec. An already-clear cap returns 0.
		if (Sys(SYS_prctl, PR_CAPBSET_DROP, cap, 0, 0, 0) != 0)
			return -1;
	}
	return 0;
}

}  // namespace

unsigned long JailRoRemountFlags()
{
	return MS_BIND | MS_REMOUNT | MS_RDONLY | MS_NOSUID | MS_NODEV;
}

bool JailDeviceAllowed(const std::string& path)
{
	static const char* kBase[] = {
		"/dev/null", "/dev/zero", "/dev/random", "/dev/urandom", "/dev/tty",
		nullptr
	};
	for (int i = 0; kBase[i] != nullptr; i++) {
		if (path == kBase[i])
			return true;
	}
	const std::string render = "/dev/dri/renderD";
	if (path.size() > render.size()
		&& path.compare(0, render.size(), render) == 0
		&& path.find('/', render.size()) == std::string::npos)
		return true;
	const std::string snd = "/dev/snd/";
	if (path.size() > snd.size()
		&& path.compare(0, snd.size(), snd) == 0
		&& path.find('/', snd.size()) == std::string::npos)
		return true;
	return false;
}

bool JailBuildPlan(const JailRequest& request, JailPlan* plan, std::string* error)
{
	if (plan == nullptr)
		return false;
	*plan = JailPlan();
	if (!IdOk(request.id) || !AbsolutePath(request.binary)
		|| !AbsolutePath(request.root)) {
		if (error != nullptr)
			*error = "bad sandbox id, binary, or root";
		return false;
	}
	if (!request.package_dir.empty() && !AbsolutePath(request.package_dir)) {
		if (error != nullptr)
			*error = "bad package directory";
		return false;
	}
	plan->id = request.id;
	plan->role = "sandbox_" + request.id;
	plan->binary = request.binary;
	plan->root = request.root;
	plan->use_overlay = false;

	// /usr and /lib stay executable: the engine and the libraries live there.
	// /bin, /sbin, and /usr/bin do not. busybox and the shell are on /bin.
	const char* ro[] = {"/usr", "/lib", "/etc", nullptr};
	for (int i = 0; ro[i] != nullptr; i++)
		AddDir(&plan->binds, ro[i], ro[i], JailBindKind::kDirRo, false);
	AddDir(&plan->binds, "/bin", "/bin", JailBindKind::kDirRoNoExec, false);
	AddDir(&plan->binds, "/sbin", "/sbin", JailBindKind::kDirRoNoExec, false);
	AddDir(&plan->binds, "/usr/bin", "/usr/bin", JailBindKind::kDirRoNoExec, true);
	if (request.have_lib64)
		AddDir(&plan->binds, "/lib64", "/lib64", JailBindKind::kDirRo, true);

	if (!request.package_dir.empty()) {
		bool covered = false;
		for (int i = 0; ro[i] != nullptr; i++) {
			if (UnderPrefix(request.package_dir, ro[i]))
				covered = true;
		}
		if (request.have_lib64 && UnderPrefix(request.package_dir, "/lib64"))
			covered = true;
		if (!covered) {
			AddDir(&plan->binds, request.package_dir, request.package_dir,
				JailBindKind::kDirRo, false);
		}
	}

	// Private home and tmp are data. A file saved there cannot be executed.
	AddDir(&plan->binds, JoinPath(request.root, "home"), "/root",
		JailBindKind::kDirRwNoExec, false);
	AddDir(&plan->binds, JoinPath(request.root, "tmp"), "/tmp",
		JailBindKind::kDirRwNoExec, false);

	// Shares are applied after /root so /root/Downloads covers the home tree.
	for (const JailShare& share : request.shares) {
		if (!AbsolutePath(share.source) || !ShareSource(share.source)
			|| !ShareTarget(share.target)) {
			if (error != nullptr)
				*error = "bad document share";
			return false;
		}
		JailBindKind kind = share.write ? JailBindKind::kDirRwNoExec
			: JailBindKind::kDirRoNoExec;
		AddDir(&plan->binds, share.source, share.target, kind, false);
	}

	for (const std::string& dev : request.devices) {
		if (JailDeviceAllowed(dev))
			plan->devices.push_back(dev);
	}
	return true;
}

bool JailPrepareRuntime()
{
	struct stat st;
	if (stat("/run", &st) != 0 || !S_ISDIR(st.st_mode)) {
		errno = ENOENT;
		return false;
	}
	return EnsureDir("/run/kanso") && EnsureDir("/run/kanso/jail");
}

bool JailCollectDevices(std::vector<std::string>* out)
{
	if (out == nullptr)
		return false;
	out->clear();
	const char* base[] = {
		"/dev/null", "/dev/zero", "/dev/random", "/dev/urandom", "/dev/tty",
		nullptr
	};
	for (int i = 0; base[i] != nullptr; i++) {
		if (!NodeExists(base[i])) {
			errno = ENOENT;
			return false;
		}
		out->push_back(base[i]);
	}
	ScanDir(out, "/dev/dri");
	ScanDir(out, "/dev/snd");
	return true;
}

bool JailFillPod(const JailPlan& plan, JailPod* pod)
{
	if (pod == nullptr)
		return false;
	memset(pod, 0, sizeof(*pod));
	if (plan.id.size() + 1 > sizeof(pod->id))
		return false;
	memcpy(pod->id, plan.id.c_str(), plan.id.size() + 1);
	auto push = [&](const std::string& source, const std::string& target,
		JailBindKind kind) -> bool {
		if (pod->nbinds >= kJailMaxBinds)
			return false;
		JailPodBind* slot = &pod->binds[pod->nbinds];
		memset(slot, 0, sizeof(*slot));
		if (!source.empty() && !CopyPath(slot->source, source))
			return false;
		if (!CopyPath(slot->target, target))
			return false;
		slot->kind = static_cast<int>(kind);
		pod->nbinds++;
		return true;
	};
	for (const JailBind& bind : plan.binds) {
		if (!push(bind.source, bind.target, bind.kind))
			return false;
	}
	if (!push("", "/dev", JailBindKind::kTmpfs))
		return false;
	for (const std::string& dev : plan.devices) {
		if (!JailDeviceAllowed(dev))
			continue;
		if (!push(dev, dev, JailBindKind::kFileRw))
			return false;
	}
	if (!push("", "/dev/shm", JailBindKind::kTmpfs))
		return false;
	if (!push("proc", "/proc", JailBindKind::kProc))
		return false;
	if (!push("sysfs", "/sys", JailBindKind::kSysfs))
		return false;
	pod->active = 1;
	return true;
}

void JailApplyEnv(std::vector<std::string>* env, const JailPlan& plan)
{
	if (env == nullptr)
		return;
	std::vector<std::string> kept;
	kept.reserve(env->size() + 3);
	for (const std::string& entry : *env) {
		if (entry.compare(0, 14, "KANSO_SANDBOX_") == 0)
			continue;
		if (entry.compare(0, 5, "HOME=") == 0)
			continue;
		kept.push_back(entry);
	}
	kept.push_back("HOME=/root");
	kept.push_back("KANSO_SANDBOX_ID=" + plan.id);
	std::string role = plan.role.empty() ? ("sandbox_" + plan.id) : plan.role;
	kept.push_back("KANSO_SANDBOX_ROLE=" + role);
	env->swap(kept);
}

JailMatch JailMatchBinary(const char* binary, const char* catalog_path,
	JailPlan* plan, int* posix_error)
{
	if (posix_error != nullptr)
		*posix_error = 0;
	if (binary == nullptr || binary[0] == '\0' || catalog_path == nullptr
		|| plan == nullptr)
		return JailMatch::kNone;
	FILE* file = fopen(catalog_path, "r");
	if (file == nullptr)
		return JailMatch::kNone;
	struct CatalogShare {
		std::string id;
		JailShare share;
		bool ok = false;
	};
	std::string matched_id;
	std::string matched_root;
	std::string matched_pkg;
	bool found = false;
	std::vector<CatalogShare> shares;
	char line[1024];
	while (fgets(line, sizeof(line), file) != nullptr) {
		std::string text(line);
		while (!text.empty() && (text.back() == '\n' || text.back() == '\r'))
			text.pop_back();
		if (text.empty() || text[0] == '#')
			continue;
		std::string fields[5];
		int n = 0;
		if (!SplitFields(text, fields, 5, &n)) {
			// Too many columns. A share row still fails closed.
			if (n >= 2 && fields[1] == "@") {
				CatalogShare row;
				row.id = fields[0];
				shares.push_back(row);
			}
			continue;
		}
		if (n >= 2 && fields[1] == "@") {
			CatalogShare row;
			row.id = fields[0];
			if (n == 5) {
				row.share.source = fields[2];
				row.share.target = fields[3];
				if (fields[4] == "rw" || fields[4] == "ro") {
					row.share.write = fields[4] == "rw";
					row.ok = true;
				}
			}
			shares.push_back(row);
			continue;
		}
		if (n < 3)
			continue;
		if (!found && fields[1] == binary) {
			matched_id = fields[0];
			matched_root = fields[2];
			matched_pkg = n >= 4 ? fields[3] : std::string();
			found = true;
		}
	}
	fclose(file);
	if (!found)
		return JailMatch::kNone;

	JailRequest request;
	request.id = matched_id;
	request.binary = binary;
	request.root = matched_root;
	request.package_dir = matched_pkg;
	request.have_lib64 = DirExists("/lib64");
	for (const CatalogShare& row : shares) {
		if (row.id != matched_id)
			continue;
		if (!row.ok) {
			if (posix_error != nullptr)
				*posix_error = EINVAL;
			return JailMatch::kBroken;
		}
		request.shares.push_back(row.share);
	}
	std::string error;
	if (!JailBuildPlan(request, plan, &error)) {
		if (posix_error != nullptr)
			*posix_error = EINVAL;
		return JailMatch::kBroken;
	}
	if (!PrepareShareDirs(*plan)) {
		if (posix_error != nullptr)
			*posix_error = errno != 0 ? errno : EIO;
		return JailMatch::kBroken;
	}
	if (SourcesReady(plan, false) != 0) {
		if (posix_error != nullptr)
			*posix_error = errno != 0 ? errno : ENOENT;
		return JailMatch::kBroken;
	}
	if (!PrepareSandboxDirs(*plan)) {
		if (posix_error != nullptr)
			*posix_error = errno != 0 ? errno : EIO;
		return JailMatch::kBroken;
	}
	// Home and tmp were just created. Re-check so a mkdir that "succeeded"
	// on the wrong file type still refuses the launch.
	if (SourcesReady(plan, true) != 0) {
		if (posix_error != nullptr)
			*posix_error = errno != 0 ? errno : ENOENT;
		return JailMatch::kBroken;
	}
	return JailMatch::kReady;
}

int JailEnter(const JailPod* pod)
{
	if (pod == nullptr || pod->active == 0)
		return 0;
	if (Sys(SYS_unshare, CLONE_NEWNS) != 0)
		return -1;
	if (Sys(SYS_mount, 0, reinterpret_cast<long>("/"), 0,
			static_cast<long>(kPrivate), 0) != 0)
		return -1;
	char newroot[kJailPath];
	if (MakeNewRoot(newroot, kJailPath) != 0)
		return -1;
	for (int i = 0; i < pod->nbinds; i++) {
		if (ApplyBind(newroot, &pod->binds[i]) != 0)
			return -1;
	}
	if (PivotAway(newroot) != 0)
		return -1;
	if (DropCaps() != 0)
		return -1;
	return 0;
}

}  // namespace kanso
