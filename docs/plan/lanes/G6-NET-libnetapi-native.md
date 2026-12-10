# Grok 6: port libnetapi to native Linux networking (lane NET)

Lane: `NET`. Directories: `src/kanso/kits/network/libnetapi/`,
`src/kanso/libs/include/kanso/net/` and their `flat/` links.
Read `COMMON.md` first (worktree, landing, report rules all apply; your code
is a kit, not a libkanso directory). Then CLAUDE.md "No shoehorning" and
`docs/plan/SHIM_REGISTER.md` rows **S-09** and **S-10**: those rows are this lane.

## Why

libnetapi landed by compiling Kanso's BSD-flavored networking code behind
~130 `#ifdef __KANSO__`/`KANSO-TODO(NET)` guards, with copied BSD headers
(`net/if_dl.h`, `net/if_media.h`, `net/if_types.h`) and a `sys/sockio.h` of
Kanso `SIOC*` ioctl numbers. Today every interface, device and route method
returns `B_UNSUPPORTED` on Linux (see STUB_AUDIT "Network: BSD → Linux"), so the
API compiles but does nothing, and the Kanso ioctl numbers are a trap for
whoever removes a guard. There's no reason to carry a BSD compatibility layer
on Linux. Port the code to native Linux structures and interfaces, and delete
the compat layer.

## End state

- Deleted: `kanso/net/sockio.h`, `kanso/net/if_dl.h`, `kanso/net/if_media.h`,
  `kanso/net/if_types.h` (and any other copied BSD header), their `flat/`
  links, every `#ifdef __KANSO__` and `KANSO-TODO(NET)` in libnetapi and the
  `kanso/net/` headers. No `AF_LINK`, `sockaddr_dl`, `IFT_*`, `IFM_*` anywhere.
- `scripts/shim_audit.sh`: no findings left in your directories; register rows
  S-09 and S-10 deleted in your final commit.
- Nothing in libnetapi changes the host's network. See Safety.

## Linux interfaces to use

- **rtnetlink** (`NETLINK_ROUTE`, raw sockets, `<linux/rtnetlink.h>`) for
  links, addresses (IPv4 **and** IPv6), routes, statistics (`IFLA_STATS64`) and
  change notifications. Write one small internal helper
  (`libnetapi/linux/Netlink.{h,cpp}`: request/response with sequence numbers,
  multipart dumps, `NLMSG_ERROR` → `B_FROM_POSIX_ERROR(-err)`, attribute
  iteration). No libnl dependency.
- **ioctl** only where it's the native simple call, with the kernel's numbers
  from `<linux/sockios.h>`/`<net/if.h>` (e.g. `SIOCGIFFLAGS`). Never
  `SIOCGIFCONF` for enumeration (IPv4 only); use `RTM_GETLINK`/`RTM_GETADDR`.
- **ethtool** (`SIOCETHTOOL`, `<linux/ethtool.h>`, `ETHTOOL_GLINKSETTINGS`)
  for link speed, duplex and autonegotiation.
- **Link-level addresses**: `struct sockaddr_ll` (`AF_PACKET`), hardware type
  `ARPHRD_*` from `<linux/if_arp.h>`.
- **Wireless**: the `wpa_supplicant` control socket (Unix datagram socket in
  `/var/run/wpa_supplicant/<ifname>`, text protocol: `SCAN`, `SCAN_RESULTS`,
  `LIST_NETWORKS`, `ADD_NETWORK`, `SET_NETWORK`, `SELECT_NETWORK`, `DISCONNECT`,
  `STATUS`). Same approach as AILang OS: talk to the smallest userspace program
  that speaks the kernel API. No D-Bus, no NetworkManager. Wireless detection:
  `/sys/class/net/<if>/wireless` or `/phy80211`. nl80211 is a later option, not
  this lane.
- **TLS** already builds against OpenSSL 3 (`OPENSSL_ENABLED` is set in
  `kits/network/CMakeLists.txt`). Keep it; add `BR2_PACKAGE_OPENSSL` to the
  `BR2_PACKAGE_KANSO_KITS` selects in `config/buildroot/package/kanso/Config.in`
  so the guest image has it, and cover it with a test (below).

- **OpenSSL API level**: `kits/network/CMakeLists.txt` sets
  `OPENSSL_API_COMPAT=10101`, so `BSecureSocket`/`BCertificate` use the
  deprecated OpenSSL 1.1 API. Port them to the OpenSSL 3 API and set
  `OPENSSL_API_COMPAT=30000` with `OPENSSL_NO_DEPRECATED` (same rule: no
  compatibility layers).

## Class by class

- **BNetworkAddress**: link-level methods (`SetToLinkLevel`,
  `LinkLevelIndex`, `LinkLevelInterface`, `LinkLevelType`,
  `LinkLevelFrameType`, `LinkLevelAddress(Length)`) keep their names and are
  implemented on `sockaddr_ll` in the address's `sockaddr_storage`.
  `LinkLevelType()` returns an `ARPHRD_*` value. `Family()` of a link-level
  address is `AF_PACKET`. Flattening (BFlattenable) uses a format you define and
  document in the header; nothing needs BSD-compatible bytes.
- **BNetworkInterface**: flags, MTU, metric, addresses (rtnetlink, both
  families), `GetStats` (`IFLA_STATS64`), `GetHardwareAddress`, type (ARPHRD).
  **Media**: replace `Media()`/`SetMedia(int32)` and the `IFM_*` bit encoding
  with native accessors: `LinkSpeed()` (Mbit/s, -1 unknown), `IsFullDuplex()`,
  `AutoNegotiation()`, `HasLink()` (`IFF_LOWER_UP`), plus a setter for speed,
  duplex and autoneg through ethtool. Mutating calls (`AddAddress`,
  `RemoveAddress`, `SetFlags`, `SetMTU`, routes) via rtnetlink.
- **BNetworkDevice**: link state and media as above; wireless operations
  (`GetNetworks`, `GetNetwork`, `JoinNetwork`, `LeaveNetwork`,
  `GetNextAssociatedNetwork`, scan) through the wpa_supplicant control socket,
  filling `wireless_network` from `SCAN_RESULTS`/`STATUS`. Not wireless →
  `B_NOT_SUPPORTED`; wpa_supplicant not running for that interface → a
  documented error (not B_OK).
- **BNetworkRoster**: enumerate with `RTM_GETLINK`. Check upstream semantics
  of `AddInterface`/`RemoveInterface`; map to the nearest native operation
  (bring a link up/down, add/remove addresses) or `B_NOT_SUPPORTED`, documented.
- **BNetworkRoute**: `RTM_GETROUTE`/`RTM_NEWROUTE`/`RTM_DELROUTE`, both families.
- **notifications.cpp** (`start_watching_network`/`stop_watching_network`):
  one rtnetlink socket subscribed to `RTMGRP_LINK`, `RTMGRP_IPV4_IFADDR`,
  `RTMGRP_IPV6_IFADDR`, `RTMGRP_IPV4_ROUTE`, `RTMGRP_IPV6_ROUTE`, one watcher
  thread, translated to Kanso's `B_NETWORK_MONITOR` messages and opcodes.
  Delivery goes to a `BMessenger`, which needs lane L6 phase A: use the same
  sink pattern as lane L5 (deliver through an internal interface, test with a
  fake sink, wire BMessenger after L6 phase A lands, and list it).
- **NetworkSettings**: keep the settings file format (it's driver_settings
  syntax, already ported); the directory comes from `find_directory` per
  `docs/plan/FILESYSTEM_LAYOUT.md` (lane L4). No guards.
- Socket, NetEndpoint, DatagramSocket, NetAddress, NetBuffer,
  NetworkAddressResolver: plain BSD-socket API that Linux has natively. Remove
  any guards; check for Kanso-only socket options or flags and port them.

## API differences

Write `docs/plan/API_DIFFERENCES.md` (create it; other lanes will append): a
section listing every public Kanso API that Kanso's libnetapi changes
(link-level family and type values, media accessors replacing `IFM_*`, wireless
behavior without wpa_supplicant), with the reason. Apps ported from Kanso read
this file.

## Safety: this machine is the user's live desktop

- **Never change the host's network**: no address, route, link-state or
  wireless changes on real interfaces, ever.
- Tests that change state run in a private network namespace:
  `unshare --user --map-root-user --net <test-binary>` gives you root over a
  namespace containing only `lo`; create `dummy`/`veth` interfaces there with
  rtnetlink. If `unshare` isn't permitted, skip those tests with a clear message.
- Read-only tests (enumerate links and addresses, loopback, route dump, ethtool
  on `lo`) may run on the host.
- Wireless tests use a fake wpa_supplicant: a test that binds a Unix datagram
  socket in a temp dir and answers the control protocol from canned responses.

## Acceptance

- `scripts/shim_audit.sh`: 0 findings in `kits/network/` and `libs/include/kanso/net/`;
  S-09/S-10 rows deleted.
- `grep -rnE '__KANSO__|KANSO-TODO|AF_LINK|sockaddr_dl|IFM_|IFT_' src/kanso/kits/network src/kanso/libs/include/kanso/net`
  returns nothing.
- Probe total doesn't rise; if libnetapi now needs libkanso symbols, add a `NET`
  row to `scripts/link_lanes.tsv` for them and list them.
- Tests (Google Test, `kits/network/tests/`, wired into ctest): rtnetlink link
  and address dump matches `/sys/class/net` and `getifaddrs`; in the private
  namespace: create a dummy interface, add/remove IPv4 and IPv6 addresses, set
  MTU and flags, add/remove a route, receive the matching notifications through
  the fake sink; link-level `BNetworkAddress` round trip and flattening; wireless
  scan/join against the fake wpa_supplicant; a TLS connection to a local OpenSSL
  test server (`openssl s_server` in the test, skipped if the binary is missing).
- Task IDs for commit messages: `NET-001` (port), `NET-002` (TLS test + buildroot).
