/* Local IMAP, POP3 and SMTP for the MAIL lane guest.
 * Binds 127.0.0.1 only. Implicit TLS on 993, 995 and 465.
 * One account: kanso / kanso-test. Refuses a recipient outside this host.
 * Not part of the default image.
 */
#include <ctype.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include <openssl/ssl.h>

#define USER "kanso"
#define PASS "kanso-test"
#define HOSTNAME "mail.kanso.test"
#define MAX_MSGS 64
/* glibc's limits.h already defines LINE_MAX. */
#define MAIL_LINE 8192

typedef struct {
	unsigned uid;
	char* bytes;
	size_t len;
	int deleted;
} Msg;

static Msg g_box[MAX_MSGS];
static int g_count;
static unsigned g_next_uid = 1;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static SSL_CTX* g_ctx;
static int g_imap_port = 993;
static int g_pop3_port = 995;
static int g_smtp_port = 465;

/* RCPT TO lines arrive as "<user@mail.kanso.test>\r\n". Strip the wrapper
 * before comparing the domain, or a message to this host is refused. */
static int
local_recipient(const char* addr)
{
	char buf[256];
	size_t n = 0;
	for (const char* p = addr; *p != '\0' && n + 1 < sizeof(buf); p++) {
		if (*p == '<' || *p == '>' || *p == '"' || *p == ' ' || *p == '\t'
			|| *p == '\r' || *p == '\n')
			continue;
		buf[n++] = *p;
	}
	buf[n] = '\0';
	const char* at = strrchr(buf, '@');
	if (at == NULL)
		return n > 0;
	at++;
	/* The account address is kanso@kanso.test; the TLS name is the host. */
	return strcasecmp(at, HOSTNAME) == 0 || strcasecmp(at, "kanso.test") == 0
		|| strcasecmp(at, "localhost") == 0 || strcmp(at, "127.0.0.1") == 0;
}

static int
ssl_write_all(SSL* ssl, const void* data, size_t len)
{
	const char* p = data;
	while (len > 0) {
		int n = SSL_write(ssl, p, (int)len);
		if (n <= 0)
			return -1;
		p += n;
		len -= (size_t)n;
	}
	return 0;
}

static int
ssl_puts(SSL* ssl, const char* s)
{
	return ssl_write_all(ssl, s, strlen(s));
}

static int
ssl_read_line(SSL* ssl, char* buf, size_t cap)
{
	size_t n = 0;
	while (n + 1 < cap) {
		char c;
		int r = SSL_read(ssl, &c, 1);
		if (r <= 0)
			return -1;
		buf[n++] = c;
		if (c == '\n')
			break;
	}
	buf[n] = 0;
	return (int)n;
}

static int
ssl_read_all(SSL* ssl, char* buf, size_t len)
{
	size_t n = 0;
	while (n < len) {
		int r = SSL_read(ssl, buf + n, (int)(len - n));
		if (r <= 0)
			return -1;
		n += (size_t)r;
	}
	return 0;
}

static int
b64_val(char c)
{
	if (c >= 'A' && c <= 'Z')
		return c - 'A';
	if (c >= 'a' && c <= 'z')
		return c - 'a' + 26;
	if (c >= '0' && c <= '9')
		return c - '0' + 52;
	if (c == '+' || c == ',')
		return 62;
	if (c == '/')
		return 63;
	return -1;
}

static int
b64_decode(const char* in, char* out, size_t cap)
{
	int val = 0;
	int valb = -8;
	size_t n = 0;
	for (; *in; in++) {
		if (*in == '=' || isspace((unsigned char)*in))
			continue;
		int d = b64_val(*in);
		if (d < 0)
			continue;
		val = (val << 6) + d;
		valb += 6;
		if (valb >= 0) {
			if (n + 1 >= cap)
				return -1;
			out[n++] = (char)((val >> valb) & 0xff);
			valb -= 8;
		}
	}
	out[n] = 0;
	return (int)n;
}

static void
split_message(const Msg* m, const char** body, size_t* body_len,
	size_t* header_len)
{
	const char* p = m->bytes;
	const char* end = m->bytes + m->len;
	const char* found = NULL;
	size_t hlen = m->len;
	for (const char* s = p; s + 3 < end; s++) {
		if (s[0] == '\r' && s[1] == '\n' && s[2] == '\r' && s[3] == '\n') {
			found = s + 4;
			hlen = (size_t)(found - p);
			break;
		}
	}
	if (found == NULL) {
		*body = "\r\n";
		*body_len = 2;
		*header_len = m->len;
		return;
	}
	*body = found;
	*body_len = (size_t)(end - found);
	*header_len = hlen;
}

static int
store_message(const char* bytes, size_t len)
{
	pthread_mutex_lock(&g_lock);
	if (g_count >= MAX_MSGS) {
		pthread_mutex_unlock(&g_lock);
		return -1;
	}
	char* copy = malloc(len + 1);
	if (copy == NULL) {
		pthread_mutex_unlock(&g_lock);
		return -1;
	}
	memcpy(copy, bytes, len);
	copy[len] = 0;
	unsigned uid = g_next_uid++;
	g_box[g_count].uid = uid;
	g_box[g_count].bytes = copy;
	g_box[g_count].len = len;
	g_box[g_count].deleted = 0;
	g_count++;
	pthread_mutex_unlock(&g_lock);
	fprintf(stderr, "mailtest: stored uid %u (%zu bytes)\n", uid, len);
	fflush(stderr);
	return 0;
}

static int
live_count(void)
{
	int n = 0;
	for (int i = 0; i < g_count; i++) {
		if (!g_box[i].deleted)
			n++;
	}
	return n;
}

static Msg*
live_at(int seq)
{
	int n = 0;
	for (int i = 0; i < g_count; i++) {
		if (g_box[i].deleted)
			continue;
		n++;
		if (n == seq)
			return &g_box[i];
	}
	return NULL;
}

static void
commit_deletes(void)
{
	int w = 0;
	for (int i = 0; i < g_count; i++) {
		if (g_box[i].deleted) {
			free(g_box[i].bytes);
			continue;
		}
		g_box[w++] = g_box[i];
	}
	g_count = w;
}

static char*
unstuff_data(const char* raw, size_t len, size_t* out_len)
{
	char* out = malloc(len + 1);
	if (out == NULL)
		return NULL;
	size_t w = 0;
	int at_line = 1;
	for (size_t i = 0; i < len; i++) {
		if (at_line && raw[i] == '.' && i + 1 < len && raw[i + 1] == '.')
			i++;
		out[w++] = raw[i];
		at_line = raw[i] == '\n';
	}
	out[w] = 0;
	*out_len = w;
	return out;
}

static int
pop3_write_dot(SSL* ssl, const char* bytes, size_t len)
{
	int at_line = 1;
	size_t i = 0;
	while (i < len) {
		size_t start = i;
		while (i < len && bytes[i] != '\n')
			i++;
		if (i < len)
			i++;
		if (at_line && start < len && bytes[start] == '.') {
			if (ssl_puts(ssl, ".") != 0)
				return -1;
		}
		if (ssl_write_all(ssl, bytes + start, i - start) != 0)
			return -1;
		at_line = 1;
	}
	if (len == 0 || bytes[len - 1] != '\n') {
		if (ssl_puts(ssl, "\r\n") != 0)
			return -1;
	}
	return ssl_puts(ssl, ".\r\n");
}

static void
pop3_session(SSL* ssl)
{
	char line[MAIL_LINE];
	int user_ok = 0;
	int authed = 0;
	int session_deleted[MAX_MSGS];
	memset(session_deleted, 0, sizeof(session_deleted));

	if (ssl_puts(ssl, "+OK " HOSTNAME " POP3 ready\r\n") != 0)
		return;
	while (ssl_read_line(ssl, line, sizeof(line)) > 0) {
		if (!strncasecmp(line, "USER ", 5)) {
			authed = 0;
			user_ok = strncmp(line + 5, USER, strlen(USER)) == 0
				&& (line[5 + strlen(USER)] == '\r'
					|| line[5 + strlen(USER)] == '\n');
			ssl_puts(ssl, user_ok ? "+OK\r\n" : "-ERR\r\n");
		} else if (!strncasecmp(line, "PASS ", 5)) {
			int ok = user_ok && strncmp(line + 5, PASS, strlen(PASS)) == 0
				&& (line[5 + strlen(PASS)] == '\r'
					|| line[5 + strlen(PASS)] == '\n');
			user_ok = 0;
			authed = ok;
			ssl_puts(ssl, ok ? "+OK logged in\r\n" : "-ERR\r\n");
		} else if (!authed && strncasecmp(line, "QUIT", 4) != 0) {
			ssl_puts(ssl, "-ERR login first\r\n");
		} else if (!strncasecmp(line, "STAT", 4)) {
			pthread_mutex_lock(&g_lock);
			int n = 0;
			size_t bytes = 0;
			for (int i = 0; i < g_count; i++) {
				if (g_box[i].deleted || session_deleted[i])
					continue;
				n++;
				bytes += g_box[i].len;
			}
			pthread_mutex_unlock(&g_lock);
			char buf[80];
			snprintf(buf, sizeof(buf), "+OK %d %zu\r\n", n, bytes);
			ssl_puts(ssl, buf);
		} else if (!strncasecmp(line, "LIST", 4)) {
			ssl_puts(ssl, "+OK\r\n");
			pthread_mutex_lock(&g_lock);
			int seq = 0;
			for (int i = 0; i < g_count; i++) {
				if (g_box[i].deleted || session_deleted[i])
					continue;
				seq++;
				char buf[80];
				snprintf(buf, sizeof(buf), "%d %zu\r\n", seq, g_box[i].len);
				ssl_puts(ssl, buf);
			}
			pthread_mutex_unlock(&g_lock);
			ssl_puts(ssl, ".\r\n");
		} else if (!strncasecmp(line, "UIDL", 4)) {
			ssl_puts(ssl, "+OK\r\n");
			pthread_mutex_lock(&g_lock);
			int seq = 0;
			for (int i = 0; i < g_count; i++) {
				if (g_box[i].deleted || session_deleted[i])
					continue;
				seq++;
				char buf[80];
				snprintf(buf, sizeof(buf), "%d m%u\r\n", seq, g_box[i].uid);
				ssl_puts(ssl, buf);
			}
			pthread_mutex_unlock(&g_lock);
			ssl_puts(ssl, ".\r\n");
		} else if (!strncasecmp(line, "RETR ", 5) || !strncasecmp(line, "TOP ", 4)) {
			int top = !strncasecmp(line, "TOP ", 4);
			int seq = atoi(line + (top ? 4 : 5));
			pthread_mutex_lock(&g_lock);
			Msg* m = live_at(seq);
			if (m == NULL || session_deleted[m - g_box]) {
				pthread_mutex_unlock(&g_lock);
				ssl_puts(ssl, "-ERR no such message\r\n");
				continue;
			}
			char* copy = malloc(m->len);
			size_t len = m->len;
			if (copy != NULL)
				memcpy(copy, m->bytes, len);
			pthread_mutex_unlock(&g_lock);
			if (copy == NULL) {
				ssl_puts(ssl, "-ERR\r\n");
				continue;
			}
			ssl_puts(ssl, "+OK\r\n");
			if (top) {
				const char* body;
				size_t body_len;
				size_t header_len;
				Msg tmp = {.bytes = copy, .len = len};
				split_message(&tmp, &body, &body_len, &header_len);
				pop3_write_dot(ssl, copy, header_len);
			} else
				pop3_write_dot(ssl, copy, len);
			free(copy);
		} else if (!strncasecmp(line, "DELE ", 5)) {
			int seq = atoi(line + 5);
			pthread_mutex_lock(&g_lock);
			Msg* m = live_at(seq);
			if (m == NULL) {
				pthread_mutex_unlock(&g_lock);
				ssl_puts(ssl, "-ERR\r\n");
			} else {
				session_deleted[m - g_box] = 1;
				pthread_mutex_unlock(&g_lock);
				ssl_puts(ssl, "+OK\r\n");
			}
		} else if (!strncasecmp(line, "RSET", 4)) {
			memset(session_deleted, 0, sizeof(session_deleted));
			ssl_puts(ssl, "+OK\r\n");
		} else if (!strncasecmp(line, "NOOP", 4)) {
			ssl_puts(ssl, "+OK\r\n");
		} else if (!strncasecmp(line, "QUIT", 4)) {
			pthread_mutex_lock(&g_lock);
			for (int i = 0; i < g_count; i++) {
				if (session_deleted[i])
					g_box[i].deleted = 1;
			}
			commit_deletes();
			pthread_mutex_unlock(&g_lock);
			ssl_puts(ssl, "+OK bye\r\n");
			return;
		} else
			ssl_puts(ssl, "-ERR\r\n");
	}
}

static void
imap_fetch(SSL* ssl, const char* tag, const char* cmd)
{
	int uid_cmd = strstr(cmd, "UID FETCH") != NULL || strstr(cmd, "UID\tFETCH") != NULL;
	const char* fetch = strstr(cmd, "FETCH");
	if (fetch == NULL) {
		ssl_puts(ssl, tag);
		ssl_puts(ssl, " BAD\r\n");
		return;
	}
	/* "FETCH 1:* (FLAGS ...)" — skip the space, then honor a:b and a:*. */
	const char* spec = fetch + 5;
	while (*spec == ' ')
		spec++;
	int from = atoi(spec);
	if (from < 1)
		from = 1;
	int to = from;
	const char* end = spec;
	while (*end != '\0' && *end != ' ' && *end != '(')
		end++;
	const char* colon = strchr(spec, ':');
	if (colon != NULL && colon < end) {
		if (colon[1] == '*')
			to = 1000000;
		else
			to = atoi(colon + 1);
	}
	int header = strstr(cmd, "RFC822.HEADER") != NULL;
	int body = strstr(cmd, "BODY.PEEK[TEXT]") != NULL;
	int all = strstr(cmd, "BODY.PEEK[]") != NULL || strstr(cmd, "BODY[]") != NULL;
	int meta = strstr(cmd, "RFC822.SIZE") != NULL && !header && !body && !all;

	pthread_mutex_lock(&g_lock);
	int seq = 0;
	for (int i = 0; i < g_count; i++) {
		if (g_box[i].deleted)
			continue;
		seq++;
		int match = uid_cmd ? ((int)g_box[i].uid >= from && (int)g_box[i].uid <= to)
			: (seq >= from && seq <= to);
		if (!match)
			continue;
		Msg* m = &g_box[i];
		char* copy = malloc(m->len);
		size_t len = m->len;
		unsigned uid = m->uid;
		if (copy != NULL)
			memcpy(copy, m->bytes, len);
		pthread_mutex_unlock(&g_lock);
		if (copy == NULL)
			return;
		const char* bptr;
		size_t blen;
		size_t hlen;
		Msg tmp = {.bytes = copy, .len = len};
		split_message(&tmp, &bptr, &blen, &hlen);
		char line[256];
		if (meta || (!header && !body && !all)) {
			snprintf(line, sizeof(line),
				"* %d FETCH (FLAGS () RFC822.SIZE %zu UID %u)\r\n",
				seq, len, uid);
			ssl_puts(ssl, line);
		} else if (header) {
			snprintf(line, sizeof(line),
				"* %d FETCH (UID %u FLAGS () RFC822.HEADER {%zu}\r\n",
				seq, uid, hlen);
			ssl_puts(ssl, line);
			ssl_write_all(ssl, copy, hlen);
			ssl_puts(ssl, ")\r\n");
		} else if (body) {
			snprintf(line, sizeof(line),
				"* %d FETCH (UID %u BODY.PEEK[TEXT] {%zu}\r\n",
				seq, uid, blen);
			ssl_puts(ssl, line);
			ssl_write_all(ssl, bptr, blen);
			ssl_puts(ssl, ")\r\n");
		} else {
			snprintf(line, sizeof(line),
				"* %d FETCH (UID %u FLAGS () BODY.PEEK[] {%zu}\r\n",
				seq, uid, len);
			ssl_puts(ssl, line);
			ssl_write_all(ssl, copy, len);
			ssl_puts(ssl, ")\r\n");
		}
		free(copy);
		pthread_mutex_lock(&g_lock);
	}
	pthread_mutex_unlock(&g_lock);
	ssl_puts(ssl, tag);
	ssl_puts(ssl, " OK FETCH completed\r\n");
}

static void
imap_session(SSL* ssl)
{
	char line[MAIL_LINE];
	if (ssl_puts(ssl,
		"* OK [CAPABILITY IMAP4rev1 LITERAL+] " HOSTNAME " ready\r\n") != 0)
		return;
	while (ssl_read_line(ssl, line, sizeof(line)) > 0) {
		char tag[64];
		if (sscanf(line, "%63s", tag) != 1)
			continue;
		char* sp = strchr(line, ' ');
		const char* rest = sp != NULL ? sp + 1 : "";
		if (!strncasecmp(rest, "LOGIN", 5)) {
			ssl_puts(ssl, tag);
			if (strstr(line, "\"" USER "\"") != NULL
				&& strstr(line, "\"" PASS "\"") != NULL)
				ssl_puts(ssl, " OK [CAPABILITY IMAP4rev1] LOGIN completed\r\n");
			else
				ssl_puts(ssl, " NO LOGIN failed\r\n");
		} else if (!strncasecmp(rest, "CAPABILITY", 10)) {
			ssl_puts(ssl, "* CAPABILITY IMAP4rev1 LITERAL+\r\n");
			ssl_puts(ssl, tag);
			ssl_puts(ssl, " OK CAPABILITY completed\r\n");
		} else if (!strncasecmp(rest, "LOGOUT", 6)) {
			ssl_puts(ssl, "* BYE\r\n");
			ssl_puts(ssl, tag);
			ssl_puts(ssl, " OK LOGOUT completed\r\n");
			return;
		} else if (!strncasecmp(rest, "LSUB", 4)) {
			/* The Kanso client matches the untagged token, not the tag.
			 * LSUB answered as LIST is ignored and the folder list stays empty. */
			ssl_puts(ssl, "* LSUB () \"/\" \"INBOX\"\r\n");
			ssl_puts(ssl, tag);
			ssl_puts(ssl, " OK LSUB completed\r\n");
		} else if (!strncasecmp(rest, "LIST", 4)) {
			ssl_puts(ssl, "* LIST () \"/\" \"INBOX\"\r\n");
			ssl_puts(ssl, tag);
			ssl_puts(ssl, " OK LIST completed\r\n");
		} else if (!strncasecmp(rest, "SELECT", 6) || !strncasecmp(rest, "EXAMINE", 7)) {
			pthread_mutex_lock(&g_lock);
			int n = live_count();
			unsigned next = g_next_uid;
			pthread_mutex_unlock(&g_lock);
			char buf[160];
			ssl_puts(ssl, "* FLAGS (\\Answered \\Flagged \\Deleted \\Seen \\Draft)\r\n");
			snprintf(buf, sizeof(buf), "* %d EXISTS\r\n", n);
			ssl_puts(ssl, buf);
			ssl_puts(ssl, "* 0 RECENT\r\n");
			ssl_puts(ssl, "* OK [UIDVALIDITY 1] UIDs valid\r\n");
			snprintf(buf, sizeof(buf), "* OK [UIDNEXT %u] next\r\n", next);
			ssl_puts(ssl, buf);
			ssl_puts(ssl, tag);
			ssl_puts(ssl, " OK [READ-WRITE] SELECT completed\r\n");
		} else if (!strncasecmp(rest, "STATUS", 6)) {
			pthread_mutex_lock(&g_lock);
			int n = live_count();
			pthread_mutex_unlock(&g_lock);
			char buf[120];
			snprintf(buf, sizeof(buf),
				"* STATUS \"INBOX\" (MESSAGES %d UIDNEXT %u)\r\n", n, g_next_uid);
			ssl_puts(ssl, buf);
			ssl_puts(ssl, tag);
			ssl_puts(ssl, " OK STATUS completed\r\n");
		} else if (strstr(rest, "FETCH") != NULL) {
			imap_fetch(ssl, tag, rest);
		} else if (!strncasecmp(rest, "UID SEARCH", 10) || !strncasecmp(rest, "SEARCH", 6)) {
			ssl_puts(ssl, "* SEARCH");
			pthread_mutex_lock(&g_lock);
			for (int i = 0; i < g_count; i++) {
				if (g_box[i].deleted)
					continue;
				char buf[32];
				snprintf(buf, sizeof(buf), " %u", g_box[i].uid);
				ssl_puts(ssl, buf);
			}
			pthread_mutex_unlock(&g_lock);
			ssl_puts(ssl, "\r\n");
			ssl_puts(ssl, tag);
			ssl_puts(ssl, " OK SEARCH completed\r\n");
		} else if (!strncasecmp(rest, "NOOP", 4) || !strncasecmp(rest, "CHECK", 5)
			|| !strncasecmp(rest, "CLOSE", 5)) {
			ssl_puts(ssl, tag);
			ssl_puts(ssl, " OK completed\r\n");
		} else if (!strncasecmp(rest, "APPEND", 6)) {
			const char* brace = strchr(rest, '{');
			if (brace == NULL) {
				ssl_puts(ssl, tag);
				ssl_puts(ssl, " BAD\r\n");
				continue;
			}
			size_t need = (size_t)atoi(brace + 1);
			if (strstr(line, "LITERAL+") == NULL && strchr(line, '+') == NULL)
				ssl_puts(ssl, "+ OK\r\n");
			char* data = malloc(need + 1);
			if (data == NULL || ssl_read_all(ssl, data, need) != 0) {
				free(data);
				return;
			}
			data[need] = 0;
			store_message(data, need);
			free(data);
			/* The command ends with CRLF after the literal. */
			ssl_read_line(ssl, line, sizeof(line));
			ssl_puts(ssl, tag);
			ssl_puts(ssl, " OK APPEND completed\r\n");
		} else {
			ssl_puts(ssl, tag);
			ssl_puts(ssl, " OK completed\r\n");
		}
	}
}

static int
smtp_read_data(SSL* ssl, char** out, size_t* out_len)
{
	size_t cap = 4096;
	size_t n = 0;
	char* buf = malloc(cap);
	if (buf == NULL)
		return -1;
	char line[MAIL_LINE];
	while (ssl_read_line(ssl, line, sizeof(line)) > 0) {
		if (strcmp(line, ".\r\n") == 0 || strcmp(line, ".\n") == 0)
			break;
		size_t len = strlen(line);
		if (n + len + 1 > cap) {
			cap = (n + len + 1) * 2;
			char* grown = realloc(buf, cap);
			if (grown == NULL) {
				free(buf);
				return -1;
			}
			buf = grown;
		}
		memcpy(buf + n, line, len);
		n += len;
	}
	size_t plain_len = 0;
	char* plain = unstuff_data(buf, n, &plain_len);
	free(buf);
	if (plain == NULL)
		return -1;
	*out = plain;
	*out_len = plain_len;
	return 0;
}

static void
copy_field(char* dst, size_t cap, const char* src)
{
	size_t n = 0;
	while (src[n] != '\0' && src[n] != '\r' && src[n] != '\n' && n + 1 < cap) {
		dst[n] = src[n];
		n++;
	}
	dst[n] = '\0';
}

static void
smtp_session(SSL* ssl)
{
	char line[MAIL_LINE];
	int authed = 0;
	int in_auth = 0;
	char from[256];
	char rcpt[256];
	from[0] = 0;
	rcpt[0] = 0;
	if (ssl_puts(ssl, "220 " HOSTNAME " ESMTP ready\r\n") != 0)
		return;
	while (ssl_read_line(ssl, line, sizeof(line)) > 0) {
		if (in_auth == 1) {
			char user[128];
			b64_decode(line, user, sizeof(user));
			in_auth = strcmp(user, USER) == 0 ? 2 : -1;
			ssl_puts(ssl, "334 UGFzc3dvcmQ6\r\n");
			continue;
		}
		if (in_auth == 2 || in_auth == -1) {
			char pass[128];
			b64_decode(line, pass, sizeof(pass));
			authed = in_auth == 2 && strcmp(pass, PASS) == 0;
			in_auth = 0;
			ssl_puts(ssl, authed ? "235 OK\r\n" : "535 denied\r\n");
			continue;
		}
		if (!strncasecmp(line, "EHLO", 4) || !strncasecmp(line, "HELO", 4)) {
			ssl_puts(ssl, "250-" HOSTNAME "\r\n");
			ssl_puts(ssl, "250-AUTH LOGIN PLAIN\r\n");
			ssl_puts(ssl, "250 OK\r\n");
		} else if (!strncasecmp(line, "AUTH LOGIN", 10)) {
			in_auth = 1;
			ssl_puts(ssl, "334 VXNlcm5hbWU6\r\n");
		} else if (!strncasecmp(line, "AUTH PLAIN", 10)) {
			const char* payload = line + 10;
			while (*payload == ' ')
				payload++;
			char decoded[256];
			b64_decode(payload, decoded, sizeof(decoded));
			/* \0 user \0 pass */
			const char* user = decoded + 1;
			const char* pass = user + strlen(user) + 1;
			authed = strcmp(user, USER) == 0 && strcmp(pass, PASS) == 0;
			ssl_puts(ssl, authed ? "235 OK\r\n" : "535 denied\r\n");
		} else if (!strncasecmp(line, "MAIL FROM:", 10)) {
			copy_field(from, sizeof(from), line + 10);
			ssl_puts(ssl, "250 OK\r\n");
		} else if (!strncasecmp(line, "RCPT TO:", 8)) {
			copy_field(rcpt, sizeof(rcpt), line + 8);
			if (!local_recipient(rcpt))
				ssl_puts(ssl, "550 relay denied\r\n");
			else
				ssl_puts(ssl, "250 OK\r\n");
		} else if (!strncasecmp(line, "DATA", 4)) {
			if (!local_recipient(rcpt)) {
				ssl_puts(ssl, "550 relay denied\r\n");
				continue;
			}
			ssl_puts(ssl, "354 send the message\r\n");
			char* msg = NULL;
			size_t len = 0;
			if (smtp_read_data(ssl, &msg, &len) != 0)
				return;
			if (store_message(msg, len) != 0)
				ssl_puts(ssl, "452 mailbox full\r\n");
			else
				ssl_puts(ssl, "250 OK queued\r\n");
			free(msg);
		} else if (!strncasecmp(line, "RSET", 4)) {
			from[0] = 0;
			rcpt[0] = 0;
			ssl_puts(ssl, "250 OK\r\n");
		} else if (!strncasecmp(line, "NOOP", 4)) {
			ssl_puts(ssl, "250 OK\r\n");
		} else if (!strncasecmp(line, "QUIT", 4)) {
			ssl_puts(ssl, "221 bye\r\n");
			return;
		} else
			ssl_puts(ssl, "502 command not implemented\r\n");
	}
}

static void*
serve(void* arg)
{
	int fd = (int)(intptr_t)arg;
	SSL* ssl = SSL_new(g_ctx);
	if (ssl == NULL) {
		close(fd);
		return NULL;
	}
	SSL_set_fd(ssl, fd);
	if (SSL_accept(ssl) != 1) {
		SSL_free(ssl);
		close(fd);
		return NULL;
	}
	/* Port is recovered from the local socket. */
	struct sockaddr_in addr;
	socklen_t alen = sizeof(addr);
	int port = 0;
	if (getsockname(fd, (struct sockaddr*)&addr, &alen) == 0)
		port = ntohs(addr.sin_port);
	if (port == g_imap_port)
		imap_session(ssl);
	else if (port == g_pop3_port)
		pop3_session(ssl);
	else if (port == g_smtp_port)
		smtp_session(ssl);
	SSL_shutdown(ssl);
	SSL_free(ssl);
	close(fd);
	return NULL;
}

static int
listen_on(int port)
{
	int fd = socket(AF_INET, SOCK_STREAM, 0);
	if (fd < 0)
		return -1;
	int one = 1;
	setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	addr.sin_addr.s_addr = htonl(0x7f000001);
	if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) != 0) {
		perror("bind");
		close(fd);
		return -1;
	}
	if (listen(fd, 8) != 0) {
		close(fd);
		return -1;
	}
	return fd;
}

int
main(int argc, char** argv)
{
	/* A client that closes mid-reply must not kill the other listeners. */
	signal(SIGPIPE, SIG_IGN);
	int ports[3] = {993, 995, 465};
	if (argc != 3 && argc != 6) {
		fprintf(stderr,
			"usage: %s cert.pem key.pem [imap_port pop3_port smtp_port]\n",
			argv[0]);
		return 2;
	}
	if (argc == 6) {
		ports[0] = atoi(argv[3]);
		ports[1] = atoi(argv[4]);
		ports[2] = atoi(argv[5]);
	}
	g_imap_port = ports[0];
	g_pop3_port = ports[1];
	g_smtp_port = ports[2];
	SSL_library_init();
	SSL_load_error_strings();
	g_ctx = SSL_CTX_new(TLS_server_method());
	if (g_ctx == NULL)
		return 1;
	SSL_CTX_set_min_proto_version(g_ctx, TLS1_2_VERSION);
	if (SSL_CTX_use_certificate_file(g_ctx, argv[1], SSL_FILETYPE_PEM) != 1
		|| SSL_CTX_use_PrivateKey_file(g_ctx, argv[2], SSL_FILETYPE_PEM) != 1) {
		fprintf(stderr, "could not load %s / %s\n", argv[1], argv[2]);
		return 1;
	}
	int fds[3];
	for (int i = 0; i < 3; i++) {
		fds[i] = listen_on(ports[i]);
		if (fds[i] < 0)
			return 1;
		fprintf(stderr, "kanso_mailtest listening on 127.0.0.1:%d\n", ports[i]);
	}
	for (;;) {
		fd_set set;
		FD_ZERO(&set);
		int maxfd = 0;
		for (int i = 0; i < 3; i++) {
			FD_SET(fds[i], &set);
			if (fds[i] > maxfd)
				maxfd = fds[i];
		}
		if (select(maxfd + 1, &set, NULL, NULL, NULL) < 0) {
			if (errno == EINTR)
				continue;
			return 1;
		}
		for (int i = 0; i < 3; i++) {
			if (!FD_ISSET(fds[i], &set))
				continue;
			int fd = accept(fds[i], NULL, NULL);
			if (fd < 0)
				continue;
			pthread_t thread;
			pthread_create(&thread, NULL, serve, (void*)(intptr_t)fd);
			pthread_detach(thread);
		}
	}
}
