/* Load the module for every device the kernel has enumerated.
 *
 * Renku has no udev. GPU drivers are modules because their firmware lives
 * on the root filesystem, and the same step covers every other module-only
 * device. modules.alias does the matching. A device whose alias matches
 * more than one module (GCN 1.0/1.1 is both amdgpu and radeon) loads each
 * of them; the module options decide which one binds.
 *
 * A missing module or a module that fails to init does not fail the boot.
 */

#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <dirent.h>
#include <fnmatch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>

struct alias {
	char* pattern;
	char* module;
};

static struct alias* aliases;
static size_t naliases;
static char** loaded;
static size_t nloaded;

static void
die_alloc(void)
{
	fprintf(stderr, "renku-coldplug: out of memory\n");
	exit(1);
}

static int
name_ok(const char* s)
{
	int alnum = 0;
	const char* p;

	if (s == NULL || s[0] == '\0')
		return 0;
	for (p = s; *p != '\0'; p++) {
		unsigned char c = (unsigned char)*p;
		if (isalnum(c))
			alnum = 1;
		else if (c != '_' && c != '-' && c != '.')
			return 0;
	}
	return alnum;
}

static int
already(const char* name)
{
	size_t i;

	for (i = 0; i < nloaded; i++) {
		if (strcmp(loaded[i], name) == 0)
			return 1;
	}
	return 0;
}

static void
remember(const char* name)
{
	char** next = realloc(loaded, (nloaded + 1) * sizeof(*loaded));
	if (next == NULL)
		die_alloc();
	loaded = next;
	loaded[nloaded] = strdup(name);
	if (loaded[nloaded] == NULL)
		die_alloc();
	nloaded++;
}

static void
add_alias(const char* pattern, const char* module)
{
	struct alias* next;

	if (!name_ok(module))
		return;
	next = realloc(aliases, (naliases + 1) * sizeof(*aliases));
	if (next == NULL)
		die_alloc();
	aliases = next;
	aliases[naliases].pattern = strdup(pattern);
	aliases[naliases].module = strdup(module);
	if (aliases[naliases].pattern == NULL || aliases[naliases].module == NULL)
		die_alloc();
	naliases++;
}

static void
load_alias_file(const char* path)
{
	FILE* f = fopen(path, "r");
	char line[8192];

	if (f == NULL) {
		fprintf(stderr, "renku-coldplug: no %s\n", path);
		return;
	}
	while (fgets(line, sizeof(line), f) != NULL) {
		char* kind;
		char* pattern;
		char* module;
		char* save = NULL;
		size_t len = strlen(line);

		if (len + 1 >= sizeof(line) && line[len - 1] != '\n') {
			int c;
			while ((c = fgetc(f)) != EOF && c != '\n')
				;
			continue;
		}
		kind = strtok_r(line, " \t\r\n", &save);
		pattern = strtok_r(NULL, " \t\r\n", &save);
		module = strtok_r(NULL, " \t\r\n", &save);
		if (kind == NULL || strcmp(kind, "alias") != 0)
			continue;
		if (pattern == NULL || module == NULL)
			continue;
		if (strtok_r(NULL, " \t\r\n", &save) != NULL)
			continue;
		add_alias(pattern, module);
	}
	fclose(f);
}

static int
run_modprobe(const char* modprobe, const char* module)
{
	pid_t pid = fork();
	int status;

	if (pid < 0) {
		fprintf(stderr, "renku-coldplug: fork failed\n");
		return -1;
	}
	if (pid == 0) {
		execl(modprobe, modprobe, module, (char*)NULL);
		_exit(127);
	}
	if (waitpid(pid, &status, 0) < 0)
		return -1;
	if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
		fprintf(stderr, "renku-coldplug: modprobe %s failed\n", module);
		return -1;
	}
	printf("renku-coldplug: %s\n", module);
	return 0;
}

static void
match_one(const char* modprobe, const char* modalias)
{
	size_t i;

	for (i = 0; i < naliases; i++) {
		if (fnmatch(aliases[i].pattern, modalias, 0) != 0)
			continue;
		if (already(aliases[i].module))
			continue;
		remember(aliases[i].module);
		run_modprobe(modprobe, aliases[i].module);
	}
}

static void
read_modalias(const char* modprobe, const char* path)
{
	FILE* f = fopen(path, "r");
	char buf[1024];
	size_t n;

	if (f == NULL)
		return;
	if (fgets(buf, sizeof(buf), f) == NULL) {
		fclose(f);
		return;
	}
	fclose(f);
	n = strlen(buf);
	while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r' || buf[n - 1] == ' ')) {
		buf[n - 1] = '\0';
		n--;
	}
	if (n == 0 || n + 1 >= sizeof(buf))
		return;
	match_one(modprobe, buf);
}

static void
walk_bus(const char* modprobe, const char* devices)
{
	DIR* dir = opendir(devices);
	struct dirent* ent;

	if (dir == NULL)
		return;
	while ((ent = readdir(dir)) != NULL) {
		char path[4096];
		int n;

		if (ent->d_name[0] == '.')
			continue;
		n = snprintf(path, sizeof(path), "%s/%s/modalias", devices, ent->d_name);
		if (n < 0 || (size_t)n >= sizeof(path))
			continue;
		read_modalias(modprobe, path);
	}
	closedir(dir);
}

static void
walk_sys(const char* modprobe, const char* sysfs)
{
	char bus[4096];
	DIR* dir;
	struct dirent* ent;
	int n;

	n = snprintf(bus, sizeof(bus), "%s/bus", sysfs);
	if (n < 0 || (size_t)n >= sizeof(bus))
		return;
	dir = opendir(bus);
	if (dir == NULL) {
		fprintf(stderr, "renku-coldplug: no %s\n", bus);
		return;
	}
	while ((ent = readdir(dir)) != NULL) {
		char devices[4096];

		if (ent->d_name[0] == '.')
			continue;
		n = snprintf(devices, sizeof(devices), "%s/%s/devices", bus, ent->d_name);
		if (n < 0 || (size_t)n >= sizeof(devices))
			continue;
		walk_bus(modprobe, devices);
	}
	closedir(dir);
}

static const char*
modprobe_path(void)
{
	const char* env = getenv("RENKU_MODPROBE");
	static const char* fallback[] = {
		"/sbin/modprobe",
		"/usr/sbin/modprobe",
		"/bin/modprobe",
		NULL
	};
	size_t i;

	if (env != NULL && env[0] != '\0')
		return env;
	for (i = 0; fallback[i] != NULL; i++) {
		if (access(fallback[i], X_OK) == 0)
			return fallback[i];
	}
	return "/sbin/modprobe";
}

static void
alias_path(char* out, size_t outlen)
{
	const char* env = getenv("RENKU_MODULES_ALIAS");
	struct utsname u;

	if (env != NULL && env[0] != '\0') {
		snprintf(out, outlen, "%s", env);
		return;
	}
	if (uname(&u) != 0) {
		snprintf(out, outlen, "/lib/modules/modules.alias");
		return;
	}
	snprintf(out, outlen, "/lib/modules/%s/modules.alias", u.release);
}

int
main(void)
{
	const char* sysfs = getenv("RENKU_SYSFS");
	char aliasfile[4096];
	const char* modprobe;

	if (sysfs == NULL || sysfs[0] == '\0')
		sysfs = "/sys";
	alias_path(aliasfile, sizeof(aliasfile));
	modprobe = modprobe_path();
	load_alias_file(aliasfile);
	walk_sys(modprobe, sysfs);
	printf("renku-coldplug: %zu modules\n", nloaded);
	return 0;
}
