/* Child of a jailed load_image. Prints one result per line.
 * Compile: gcc -static -O2 -o vfs-m-probe sandbox_probe.c
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void
ShowErrno(const char* name, const char* path, int flags)
{
	int fd = open(path, flags, 0644);
	int err = 0;
	if (fd < 0)
		err = errno;
	else
		close(fd);
	printf("%s %d %s\n", name, err, path);
}

static int
CapClear(const char* hex, int bit)
{
	/* CapBnd is a hex mask, least-significant bit is cap 0, printed
	 * big-endian. Walk from the right. */
	int n = (int)strlen(hex);
	int i = n - 1;
	int pos = 0;
	while (i >= 0) {
		char c = hex[i];
		int v = 0;
		if (c >= '0' && c <= '9')
			v = c - '0';
		else if (c >= 'a' && c <= 'f')
			v = c - 'a' + 10;
		else if (c >= 'A' && c <= 'F')
			v = c - 'A' + 10;
		else {
			i--;
			continue;
		}
		if (bit >= pos && bit < pos + 4)
			return ((v >> (bit - pos)) & 1) == 0;
		pos += 4;
		i--;
	}
	return 1;
}

int
main(void)
{
	ShowErrno("blobs", "/data/blobs", O_RDONLY);
	ShowErrno("other", "/data/sandboxes/other", O_RDONLY);
	ShowErrno("pg", "/var/lib/postgresql", O_RDONLY);
	ShowErrno("pgsql", "/var/lib/pgsql", O_RDONLY);
	ShowErrno("resolv", "/etc/resolv.conf", O_RDONLY);
	ShowErrno("passwd", "/etc/passwd", O_RDONLY);
	ShowErrno("usr_write", "/usr/vfs-m-write", O_CREAT | O_WRONLY);
	ShowErrno("socket", "/tmp/.s.PGSQL.5432", O_RDONLY);

	int home = open("/root/marker", O_CREAT | O_WRONLY | O_TRUNC, 0644);
	int home_err = home < 0 ? errno : 0;
	if (home >= 0) {
		if (write(home, "ok\n", 3) != 3)
			home_err = errno;
		close(home);
	}
	printf("home_write %d /root/marker\n", home_err);

	int tmp = open("/tmp/marker", O_CREAT | O_WRONLY | O_TRUNC, 0644);
	int tmp_err = tmp < 0 ? errno : 0;
	if (tmp >= 0)
		close(tmp);
	printf("tmp_write %d /tmp/marker\n", tmp_err);

	const char* role = getenv("KANSO_SANDBOX_ROLE");
	printf("role %s\n", role != NULL ? role : "-");
	const char* home_env = getenv("HOME");
	printf("home_env %s\n", home_env != NULL ? home_env : "-");

	FILE* status = fopen("/proc/self/status", "r");
	char line[256];
	int caps_ok = 0;
	if (status != NULL) {
		while (fgets(line, sizeof(line), status) != NULL) {
			if (strncmp(line, "CapBnd:", 7) != 0)
				continue;
			char* hex = line + 7;
			while (*hex == ' ' || *hex == '\t')
				hex++;
			char* nl = strchr(hex, '\n');
			if (nl != NULL)
				*nl = '\0';
			printf("capbnd %s\n", hex);
			/* CAP_DAC_READ_SEARCH 2, NET_ADMIN 12, NET_RAW 13,
			 * SYS_MODULE 16, SYS_RAWIO 17, SYS_PTRACE 19,
			 * SYS_ADMIN 21, SYS_BOOT 22, SYS_TIME 25, MKNOD 27. */
			const int bits[] = {2, 12, 13, 16, 17, 19, 21, 22, 25, 27};
			caps_ok = 1;
			for (int i = 0; i < 10; i++) {
				if (!CapClear(hex, bits[i]))
					caps_ok = 0;
			}
		}
		fclose(status);
	}
	printf("caps_ok %d\n", caps_ok);
	return 0;
}
