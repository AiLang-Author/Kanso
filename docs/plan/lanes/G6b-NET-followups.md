# Grok 6b: libnetapi follow-ups and a native net_server (lane NET)

Lane: `NET`. Directories: `src/renku/kits/network/`, new
`src/renku/servers/net_server/`. Task IDs: NET-003, NET-004, NET-005.
Read `COMMON.md` (including 5b for the new server), CLAUDE.md "No shoehorning",
and `docs/plan/API_DIFFERENCES.md` (your own network section from NET-001).

Three gaps left by NET-001/NET-002.

## NET-003: no fake success in `GetStats`

`BNetworkInterface::GetStats` returns `B_OK` and a zeroed snapshot when the
kernel sends no `IFLA_STATS64`. That reports zero traffic as fact.
- Use `IFLA_STATS64`; if it's absent, fall back to `IFLA_STATS` (32-bit, also
  native); if neither is present, return `B_NOT_SUPPORTED`.
- `send.multicast_packets`: Linux doesn't count transmitted multicast. Don't
  silently leave 0 as if it were a count. Document in `API_DIFFERENCES.md` that
  the field is unavailable on Linux, and give it a defined value there.
- Test with a crafted netlink reply that lacks both attributes.

## NET-004: TLS is required, so remove the OpenSSL guard

TLS is a feature, not an option, and a build without it is not a Renku build.
- Delete every `#ifdef OPENSSL_ENABLED` branch in `Certificate.cpp` and
  `SecureSocket.cpp` (5 today), keeping only the OpenSSL code.
- `kits/network/CMakeLists.txt`: `find_package(OpenSSL 3 REQUIRED)`, drop the
  `OPENSSL_ENABLED` define, keep `OPENSSL_API_COMPAT=30000`/`OPENSSL_NO_DEPRECATED`.
- `scripts/shim_audit.sh` GUARD count drops accordingly.

## NET-005: a native `net_server` (replaces the messages to nothing)

`AutoConfigure` and the persistent-network methods still send messages to
Haiku's `net_server`, which Renku doesn't have, so they fail. Port `net_server`
onto the native libnetapi from NET-001. It's small: upstream
`src/haiku-upstream/src/servers/net/` (3.2k lines).

- **Keep and port**: `NetServer.cpp` (configures interfaces from
  `NetworkSettings` at start and when links appear), `AutoconfigLooper`/
  `AutoconfigClient`, and **`DHCPClient`** (Haiku's own DHCP client over UDP
  sockets). It configures addresses through `BNetworkInterface`, which is now
  rtnetlink, so it ports without a separate DHCP daemon. Raw-socket or
  broadcast details that differ on Linux (`SO_BINDTODEVICE` to send on an
  unconfigured interface, `IP_PKTINFO`) are ported natively.
- **Link events**: from libnetapi's rtnetlink monitor (`NetworkEventSink` until
  L6 delivers BMessenger), not Haiku kernel notifications.
- **Wireless**: saved networks and join go through the wpa_supplicant control
  socket (NET-001). Persisted networks live in `NetworkSettings` files under the
  path from `docs/plan/FILESYSTEM_LAYOUT.md`.
- **IPv6**: the kernel does SLAAC (`accept_ra`); net_server doesn't
  reimplement it. Static IPv6 from settings goes through libnetapi.
- **Drop**: `PPPServer.*` (no PPP stack) and `Services.*` (Haiku's built-in
  inetd for telnet/ftp; not wanted). Delete them, don't stub them.
- Publish the `net_server` service (IPC_TRANSPORT section 4) so libnetapi's
  existing messages reach it, and add a `net_server` row to the AOS Init service
  table if lane INIT (G11) has landed it; otherwise list it in your report for G11.
- Build per COMMON 5b: static `renku_net_server`, executable only with
  `RENKU_LINK_PROGRAMS`.

## Safety
Same as NET-001: never change the host network. DHCP tests run in a private
namespace with a `veth` pair and a small DHCP responder on the far end (busybox
`udhcpd` if available on the host, otherwise a minimal responder in the test).
Skip with a message if `unshare` isn't permitted.

## Acceptance
- `GetStats` without stats attributes returns `B_NOT_SUPPORTED`; no
  `OPENSSL_ENABLED` left; `renku_net_server` builds with PPP and Services
  deleted; probe symbols owned; shim audit clean.
- Tests: stats fallback and error; in the namespace, DHCP lease acquired over
  the veth pair and the address appears via rtnetlink; a link appearing triggers
  configuration from a settings file; saved wireless network round trip against
  the fake wpa_supplicant.
