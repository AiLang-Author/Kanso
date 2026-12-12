// Mount-namespace jail for load_image(). The parent builds a plan and a
// POD. The child, after fork, only runs JailEnter(), which is syscalls.
//
// v1 limits, written down because the phase acceptance text and this
// jail do not say the same thing about /etc:
//
// - /etc is a read-only bind so /etc/resolv.conf works. /etc/passwd is
//   readable inside the jail. Confinement is everything that was not
//   bound: /data/blobs, /data/sandboxes/<other>, /var/lib/postgresql,
//   and a write to /usr (EROFS).
// - CONFIG_OVERLAY_FS is on for a later writable system layer. v1 does
//   not mount an overlay. use_overlay stays false. upper and work are
//   still created so that layer has a place to go.
// - The launcher sets KANSO_SANDBOX_ID and KANSO_SANDBOX_ROLE after
//   stripping any caller copies. FileTree does not read those variables.
//   FT_IsSandbox keys off current_user of the PostgreSQL session. libkanso
//   inside the app still opens whatever connection the app asks for.
//   v2 would open that connection in the launcher as sandbox_<id> (not
//   as the superuser, and not via SET ROLE from a superuser session) and
//   pass the fd in. The app would not be able to open its own.
// - The guest postgres socket is /tmp/.s.PGSQL.5432 and trust auth is on.
//   The jail bind-mounts <root>/tmp on /tmp, so the socket is not there.
//   Writes to /tmp land in that sandbox directory. Binding the socket
//   back in would let root inside the jail connect as any role. v1 does
//   not bind it.
// - The jailed process is still uid 0, so file modes inside the jail do
//   not constrain it. A per-sandbox uid needs: a stable uid per sandbox
//   id, the parent creating that user, setuid in the child after the
//   mounts and before PR_SET_NO_NEW_PRIVS, and postgres peer auth mapped
//   to sandbox_<id>. The launcher is root, so this does not need
//   CONFIG_USER_NS. It is not in v1.
// - Do not unshare the network. Abstract sockets @kanso/... live there.
#ifndef KANSO_SANDBOX_JAIL_H
#define KANSO_SANDBOX_JAIL_H

#include <string>
#include <vector>

namespace kanso {

constexpr int kJailMaxBinds = 64;
constexpr int kJailPath = 256;
constexpr const char* kSandboxCatalog = "/run/kanso/sandboxes.tab";

enum class JailBindKind : int {
	kDirRo = 1,
	kDirRw = 2,
	kFileRw = 3,
	kTmpfs = 4,
	kProc = 5,
	kSysfs = 6,
	// Document and shell trees. The bind exists, and execve on it fails.
	kDirRoNoExec = 7,
	kDirRwNoExec = 8,
};

struct JailBind {
	std::string source;
	std::string target;
	JailBindKind kind = JailBindKind::kDirRo;
	bool optional = false;
};

// A document tree the capability table allowed this sandbox to see.
// source is the kernel directory. target is the path inside the jail.
// The jail always mounts these MS_NOEXEC. execute is not a mount flag
// a catalog line can turn on.
struct JailShare {
	std::string source;
	std::string target;
	bool write = false;
};

struct JailRequest {
	std::string id;
	std::string binary;
	std::string root;
	std::string package_dir;
	bool have_lib64 = false;
	std::vector<std::string> devices;
	std::vector<JailShare> shares;
};

struct JailPlan {
	std::string id;
	std::string role;
	std::string binary;
	std::string root;
	bool use_overlay = false;
	std::vector<JailBind> binds;
	std::vector<std::string> devices;
};

struct JailPodBind {
	char source[kJailPath];
	char target[kJailPath];
	int kind;
};

struct JailPod {
	int active;
	char id[64];
	JailPodBind binds[kJailMaxBinds];
	int nbinds;
};

enum class JailMatch {
	kNone,
	kReady,
	kBroken,
};

bool JailDeviceAllowed(const std::string& path);
bool JailBuildPlan(const JailRequest& request, JailPlan* plan, std::string* error);
unsigned long JailRoRemountFlags();

// Catalog program rows are: id \t binary \t root \t package_dir.
// package_dir may be omitted. A mount row is:
// id \t @ \t source \t target \t rw|ro. The jail mounts every mount row
// MS_NOEXEC. A catalog flag cannot turn execute on. A '#' line is a
// comment. The first exact binary match wins. A bad mount row for that
// id, or a required bind source that is missing, is kBroken and
// posix_error is set. The child is not started by this call.
JailMatch JailMatchBinary(const char* binary, const char* catalog_path,
	JailPlan* plan, int* posix_error);

bool JailPrepareRuntime();
bool JailCollectDevices(std::vector<std::string>* out);
bool JailFillPod(const JailPlan& plan, JailPod* pod);
void JailApplyEnv(std::vector<std::string>* env, const JailPlan& plan);

// Child only, after fork. 0 on success. -1 leaves errno set. Never execs.
int JailEnter(const JailPod* pod);

}  // namespace kanso

#endif
