# Grok 29: mail kit, mail_daemon, Mail and its preference (lane MAIL)

Lane: `MAIL`. Directories: `src/renku/kits/mail/` (empty today), new
`src/renku/servers/mail/`, new `src/renku/add-ons/mail_daemon/`, new
`src/renku/apps/mail/` and `src/renku/preferences/mail/`, the mail service rows in
`src/renku/init/`, the defconfig and `config/buildroot/package/renku/` (only for a
test mail server, see below), `scripts/renku-stage.sh`,
`src/renku/data/deskbar/categories`, their tests and `docs/plan/API_DIFFERENCES.md`.
Task IDs: APP-050 and up.
Work in `~/renku-wt/MAIL` on branch `lane/MAIL`, from current main.
Read `COMMON.md` and CLAUDE.md. G26 and G28 also edit the defconfig. Keep your rows
together. The mail daemon's Deskbar icon is a replicant, so it needs G22 (test it
after G22 lands or report that it is waiting).

## The problem

Haiku's mail system is not ported at all:
- the mail kit (`libmail`, `src/haiku-upstream/src/kits/mail`);
- `mail_daemon` (`src/servers/mail`);
- its protocol add-ons (`src/add-ons/mail_daemon/`: IMAP and POP3 in, SMTP out, plus
  filters);
- the Mail app (`src/apps/mail`);
- the E-mail preference (`src/preferences/mail`).

The network kit already has `BSecureSocket` on OpenSSL
(`kits/network/libnetapi/SecureSocket.cpp`), and OpenSSL is in the image.

Haiku stores each message as a file with typed attributes (`MAIL:subject`,
`MAIL:from`, `MAIL:status` ...) and finds mail with queries over indexes. On Renku,
attributes are xattrs and queries run in `librenku/fs/index_query.cpp`. Mail is a
real test of both.

## What to build

1. **Mail kit** from upstream, the CLAUDE.md way. The `crypt.cpp` password storage
   stays as upstream does it; say what it protects against. Certificates come from
   the system CA bundle (`BR2_PACKAGE_CA_CERTIFICATES` if it isn't selected; check
   what `BSecureSocket` loads).
2. **mail_daemon**, supervised by AOS Init with the desktop session, plus the IMAP,
   POP3 and SMTP add-ons and the inbound filters (`match_header`, `spam_filter` only
   if its dependency `spamdbm` ports cleanly, `notifier`). Add-ons are shared
   modules in `/usr/lib/renku/add-ons/mail_daemon/...`, built like the translators
   (G21: `MODULE`, `-z defs`).
3. **Mail app and E-mail preference.** Compose, send, receive, reply, attachments,
   the account wizard (AutoConfig: it does DNS lookups, so check them on the guest).
   Saved mail lands in `~/mail/` as files with `MAIL:*` attributes. Tracker shows
   those columns, and a query for unread mail finds them.
4. **Indexes.** Mail expects indexes on `MAIL:*` attributes. Check what
   `index_query.cpp` does with them: created at first run like Haiku, or matched by
   scan. Report the query speed on 1,000 messages.
5. **Test mail server, testing only.** Use a local server inside your guest, never
   the internet, never the host's real accounts. Buildroot has `dovecot` (IMAP/POP3)
   and `msmtp`/`exim`. Pick the smallest setup that gives IMAP, POP3 and SMTP on
   localhost with TLS (a self-signed CA the test trusts). Put it in the image only if
   it stays disabled by default. Otherwise use a separate test overlay. Say which.

## Tests

- GTest (host): MIME parse and compose round trips (multipart, base64,
  quoted-printable, UTF-8 headers) against committed `.eml` fixtures; the protocol
  add-ons against a scripted fake server in the test (no network); attribute and
  query round trip on saved mail.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop), against the local server: set up an account with the
  preference, send a message to yourself over SMTP/TLS, receive it over IMAP and over
  POP3, open it in Mail with an attachment, reply. Show each step with a screendump,
  and a Tracker query window listing unread mail.

## Done when
- Mail sends and receives over TLS on the guest; messages are files with attributes
  that queries find; the daemon is supervised.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus the test-server setup, packages added (image
  rebuild), the query timing, and any add-on not ported with its reason.
