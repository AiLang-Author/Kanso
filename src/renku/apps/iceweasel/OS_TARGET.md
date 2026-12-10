# OS_TARGET and the Haiku widget

Upstream Firefox ESR 153.5.1 is built with `OS_TARGET=Linux`
(`x86_64-unknown-linux-gnu`). `XP_HAIKU` is not defined. Renku does
not define `__HAIKU__`. The widget toolkit is `haiku`
(`--enable-default-toolkit=cairo-haiku`), which defines
`MOZ_WIDGET_HAIKU`.

The HaikuPorts patchset adds a Haiku operating system. That side is
not applied. Native Linux code stays for processes, IPC, the sandbox,
networking, locales, gamepad, serial ports, WebRTC, and audio (cubeb
ALSA). The UI shim is `widget/haiku` (BWindow / BView) plus the gfx
files that paint it with Skia and fontconfig.

Audio is cubeb's ALSA backend, linked against the image's libasound.
The fork's `cubeb_haiku.cpp` (BSoundPlayer) is in `patches/dropped`
and is not built. G26 is the Media Kit design; this browser does not
call it.

Single-instance remoting in the fork uses Haiku ports. It is not
applied. The Linux remoting code is the GTK one, and this build is
not GTK, so a second launch is a second process.

External protocol and MIME lookup uses the Haiku handler in
`uriloader/exthandler/haiku` (`nsOSHelperAppService`,
`nsMIMEInfoHaiku`). `OS_TARGET` is Linux and the widget is haiku, so
the Unix helper would ask GNOME GIO for a default application. Kanso
has no GIO service (`@mozilla.org/gio-service;1` is not registered).
The handler reads the preferred application with `BMimeType` and
launches it with `BRoster::Launch` of
`application/x-vnd.Be.URL.<scheme>`, passing the URL as the argument.
`unix/nsGNOMERegistry.cpp` and `unix/nsMIMEInfoUnix.cpp` are not built
for this widget. `toolkit/system/gnome` stays in the tree and is not
registered.

A scheme that has a preferred application does not show the Launch
Application chooser. `SetProtocolHandlerDefaults` leaves always-ask
off when the OS has a handler, and `ContentDispatchChooser` does not
force it back on when the action is the system default and a handler
exists. A choice already stored for that scheme is left as it was. A
scheme with no preferred application still asks.

The Deskbar launcher is `application/x-vnd.Renku-Iceweasel`. It
accepts a `be:url` argument, a bare URL, and file refs, and gives them
to the engine as `-new-tab`. The engine's application signature is
`application/x-vnd.iceweasel`. When that application is already
running, the launcher sends `B_ARGV_RECEIVED` to it. The MIME database
defaults http, https, text/html, text/xml, and application/xhtml+xml
to the launcher. A preferred application written later in FileTypes is
kept across boot.

WebGL uses the Linux EGL provider. `BGLView` is not in Renku. The
fork's BGL provider is in `patches/needs-api` and is not built.

## Every file in the HaikuPorts patchset

- `browser/app/profile/firefox.js` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `browser/branding/branding-common.mozbuild` — ui. Haiku widget or the gfx glue that paints it
- `browser/components/build/components.conf` — ui. Haiku widget or the gfx glue that paints it
- `browser/components/shell/ShellService.sys.mjs` — ui. Haiku widget or the gfx glue that paints it
- `browser/components/shell/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `browser/components/shell/nsHaikuShellService.cpp` — ui. Haiku widget or the gfx glue that paints it
- `browser/components/shell/nsHaikuShellService.h` — ui. Haiku widget or the gfx glue that paints it
- `browser/fonts/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `browser/themes/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `build/RunCbindgen.py` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `build/gecko_templates.mozbuild` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `build/gn_processor.py` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `build/gyp_includes/common.gypi` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `build/moz.configure/bindgen.configure` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `build/moz.configure/flags.configure` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `build/moz.configure/init.configure` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/base/Navigator.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/canvas/WebGLContext.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/events/ShortcutKeyDefinitions.cpp` — ui. Haiku widget or the gfx glue that paints it
- `dom/gamepad/haiku/HaikuGamepad.cpp` — needs-api. not the UI shim; missing Renku class or left on the Linux backend
- `dom/gamepad/moz.build` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/ipc/PContent.ipdl` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/media/CallbackThreadRegistry.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/media/platforms/ffmpeg/FFmpegVulkanVideoDecoder.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/media/webrtc/transport/common.build` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/media/webrtc/transport/third_party/nICEr/nicer.gyp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/media/webrtc/transport/third_party/nICEr/src/stun/addrs-bsd.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/media/webrtc/transport/third_party/nICEr/src/stun/stun.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/media/webrtc/transport/third_party/nrappkit/nrappkit.gyp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/media/webrtc/transport/third_party/nrappkit/src/port/haiku/include/csi_platform.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/system/moz.build` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/webserial/PosixSerialPlatformService.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/webserial/SerialPlatformService.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `dom/webserial/moz.build` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `gfx/2d/2D.h` — ui. Haiku widget or the gfx glue that paints it
- `gfx/2d/DrawTargetSkia.cpp` — ui. Haiku widget or the gfx glue that paints it
- `gfx/2d/Factory.cpp` — ui. Haiku widget or the gfx glue that paints it
- `gfx/2d/NativeFontResourceFreeType.cpp` — ui. Haiku widget or the gfx glue that paints it
- `gfx/2d/NativeFontResourceFreeType.h` — ui. Haiku widget or the gfx glue that paints it
- `gfx/2d/UnscaledFontFreeType.h` — ui. Haiku widget or the gfx glue that paints it
- `gfx/2d/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `gfx/gl/GLContextBGL.h` — needs-api. not the UI shim; missing Renku class or left on the Linux backend
- `gfx/gl/GLContextProvider.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `gfx/gl/GLContextProviderBGL.cpp` — needs-api. not the UI shim; missing Renku class or left on the Linux backend
- `gfx/gl/GLContextProviderNull.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `gfx/gl/GLContextTypes.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `gfx/gl/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `gfx/layers/wr/IpcResourceUpdateQueue.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `gfx/skia/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `gfx/skia/skia/include/private/base/SkTArray.h` — ui. Haiku widget or the gfx glue that paints it
- `gfx/thebes/SharedFontList.h` — ui. Haiku widget or the gfx glue that paints it
- `gfx/thebes/gfxFcPlatformFontList.cpp` — ui. Haiku widget or the gfx glue that paints it
- `gfx/thebes/gfxFcPlatformFontList.h` — ui. Haiku widget or the gfx glue that paints it
- `gfx/thebes/gfxHaikuPlatformFontList.cpp` — ui. Haiku widget or the gfx glue that paints it
- `gfx/thebes/gfxHaikuPlatformFontList.h` — ui. Haiku widget or the gfx glue that paints it
- `gfx/thebes/gfxPlatform.cpp` — ui. Haiku widget or the gfx glue that paints it
- `gfx/thebes/gfxPlatformHaiku.cpp` — ui. Haiku widget or the gfx glue that paints it
- `gfx/thebes/gfxPlatformHaiku.h` — ui. Haiku widget or the gfx glue that paints it
- `gfx/thebes/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `gfx/webrender_bindings/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `image/SurfaceCache.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `image/decoders/icon/haiku/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `image/decoders/icon/haiku/nsIconChannel.cpp` — ui. Haiku widget or the gfx glue that paints it
- `image/decoders/icon/haiku/nsIconChannel.h` — ui. Haiku widget or the gfx glue that paints it
- `image/decoders/icon/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `image/decoders/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `intl/locale/moz.build` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `ipc/chromium/moz.build` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `ipc/chromium/src/base/message_loop.cc` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `ipc/chromium/src/base/platform_thread.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `ipc/chromium/src/base/platform_thread_posix.cc` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `ipc/chromium/src/base/process_util_posix.cc` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `ipc/chromium/src/chrome/common/ipc_channel_posix.cc` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `ipc/chromium/src/chrome/common/process_watcher_posix_sigchld.cc` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `ipc/glue/GeckoChildProcessHost.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `js/src/threading/moz.build` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `js/src/util/NativeStack.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `js/src/vm/DateTime.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `js/src/wasm/WasmSignalHandlers.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `layout/base/nsLayoutUtils.cpp` — ui. Haiku widget or the gfx glue that paints it
- `layout/style/nsMediaFeatures.cpp` — ui. Haiku widget or the gfx glue that paints it
- `media/ffvpx/config_unix64.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `media/libcubeb/src/cubeb.c` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `media/libcubeb/src/cubeb_haiku.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `media/libcubeb/src/moz.build` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `mfbt/Assertions.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `modules/libpref/init/StaticPrefList.yaml` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `modules/libpref/init/all.js` — ui. Haiku widget or the gfx glue that paints it
- `moz.configure` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `mozglue/baseprofiler/core/ProfilerUtils.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `mozglue/baseprofiler/public/BaseProfilerUtils.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `mozglue/misc/Now.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `mozglue/misc/TimeStamp_posix.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `netwerk/base/nsStandardURL.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `netwerk/dns/moz.build` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `netwerk/protocol/http/nsHttpHandler.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `netwerk/sctp/src/netinet/sctp.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `netwerk/sctp/src/netinet/sctp_input.c` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `netwerk/sctp/src/netinet/sctp_os_userspace.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `netwerk/sctp/src/netinet/sctp_userspace.c` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `netwerk/sctp/src/user_environment.c` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `netwerk/sctp/src/user_socket.c` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `python/mach/mach/site.py` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `python/mozboot/mozboot/base.py` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `python/mozboot/mozboot/bootstrap.py` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `python/mozboot/mozboot/haiku.py` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `python/mozbuild/mozbuild/configure/constants.py` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `python/mozbuild/mozbuild/vendor/vendor_rust.py` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `security/certverifier/ExtendedValidation.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `supply-chain/audits.toml` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `supply-chain/config.toml` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `testing/mozbase/mozinfo/mozinfo/mozinfo.py` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/abseil-cpp/absl/base/internal/sysinfo.cc` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/chromium/build/config/BUILDCONFIG.gn` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/chromium/build/config/gcc/BUILD.gn` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/chromium/build/config/ozone.gni` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/chromium/build/toolchain/siso.gni` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/chromium/build/toolchain/toolchain.gni` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/dav1d/src/thread.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/libepoxy/libepoxy/src/dispatch_common.c` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/libwebrtc/.gn` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/libwebrtc/BUILD.gn` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/libwebrtc/modules/desktop_capture/BUILD.gn` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/libwebrtc/modules/desktop_capture/haiku/screen_capturer_haiku_impl.cc` — needs-api. not the UI shim; missing Renku class or left on the Linux backend
- `third_party/libwebrtc/modules/desktop_capture/haiku/screen_capturer_haiku_impl.h` — needs-api. not the UI shim; missing Renku class or left on the Linux backend
- `third_party/libwebrtc/modules/desktop_capture/mouse_cursor_monitor_haiku.cc` — needs-api. not the UI shim; missing Renku class or left on the Linux backend
- `third_party/libwebrtc/modules/desktop_capture/screen_capturer_haiku.cc` — needs-api. not the UI shim; missing Renku class or left on the Linux backend
- `third_party/libwebrtc/modules/desktop_capture/window_capturer_haiku.cc` — needs-api. not the UI shim; missing Renku class or left on the Linux backend
- `third_party/libwebrtc/modules/video_capture/BUILD.gn` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/libwebrtc/modules/video_capture/haiku/device_info_haiku.cc` — needs-api. not the UI shim; missing Renku class or left on the Linux backend
- `third_party/libwebrtc/modules/video_capture/haiku/device_info_haiku.h` — needs-api. not the UI shim; missing Renku class or left on the Linux backend
- `third_party/libwebrtc/modules/video_capture/haiku/video_capture_haiku.cc` — needs-api. not the UI shim; missing Renku class or left on the Linux backend
- `third_party/libwebrtc/modules/video_capture/haiku/video_capture_haiku.h` — needs-api. not the UI shim; missing Renku class or left on the Linux backend
- `third_party/libwebrtc/modules/video_capture/video_capture_factory.cc` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/libwebrtc/rtc_base/BUILD.gn` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/libwebrtc/rtc_base/logging.cc` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/libwebrtc/rtc_base/physical_socket_server.cc` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/libwebrtc/rtc_base/platform_thread_types.cc` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/libwebrtc/webrtc.gni` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/llama.cpp/src/llama-mmap.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/pipewire/pipewire/utils.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/rust/glslopt/Cargo.toml` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/rust/glslopt/glsl-optimizer/src/compiler/glsl/builtin_functions.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/rust/glslopt/glsl-optimizer/src/util/u_endian.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/rust/glslopt/glsl-optimizer/src/util/u_math.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/rust/iana-time-zone-haiku/src/implementation.cc` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/rust/lmdb-rkv-sys/.rustfmt.toml` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/rust/mtu/src/lib.rs` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `third_party/rust/quinn-udp/src/unix.rs` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/components/downloads/DownloadPlatform.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/components/processtools/ProcInfo_haiku.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/components/processtools/moz.build` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/components/remote/RemoteUtils.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/components/remote/moz.build` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/components/remote/nsHaikuRemoteClient.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/components/remote/nsHaikuRemoteClient.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/components/remote/nsHaikuRemoteServer.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/components/remote/nsHaikuRemoteServer.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/components/remote/nsRemoteService.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/library/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `toolkit/library/rust/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `toolkit/modules/AppConstants.sys.mjs` — ui. Haiku widget or the gfx glue that paints it
- `toolkit/modules/ShortcutUtils.sys.mjs` — ui. Haiku widget or the gfx glue that paints it
- `toolkit/modules/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `toolkit/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `toolkit/moz.configure` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/system/gnome/moz.build` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/system/gnome/nsGIOService.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out. This build does not compile it. The external handler also does not compile `unix/nsGNOMERegistry.cpp` for the haiku widget
- `toolkit/system/haiku/moz.build` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/system/haiku/nsAlertsIconListener.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/system/haiku/nsAlertsIconListener.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/themes/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `toolkit/themes/shared/popup.css` — ui. Haiku widget or the gfx glue that paints it
- `toolkit/toolkit.mozbuild` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/xre/nsAppRunner.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/xre/nsEmbedFunctions.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/xre/nsSigHandlers.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `toolkit/xre/nsXREDirProvider.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `tools/profiler/core/ProfilerUtils.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `uriloader/exthandler/moz.build` — ui. The haiku widget uses `uriloader/exthandler/haiku` (`BMimeType` / `BRoster`) instead of the Unix GIO helper
- `widget/GfxInfoOperatingSystemDefs.inc` — ui. Haiku widget or the gfx glue that paints it
- `widget/ScrollbarDrawing.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/ScrollbarDrawingHaiku.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/ScrollbarDrawingHaiku.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/Theme.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/gtk/moz.build` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `widget/gtk/nsWaylandDisplay.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `widget/haiku/GfxInfo.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/GfxInfo.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuAlerts.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuAlerts.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuApplication.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuApplication.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuCursor.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuCursor.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuIMEHandler.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuIMEHandler.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuKeyboard.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuKeyboard.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuUtils.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuUtils.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuView.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuView.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuWindowBuffer.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuWindowBuffer.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/NativeKeyBindings.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/NativeKeyBindings.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/ScreenHelperHaiku.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/ScreenHelperHaiku.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/components.conf` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsAppShell.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsAppShell.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsBidiKeyboard.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsBidiKeyboard.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsClipboardHaiku.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsClipboardHaiku.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsDeviceContextSpecHaiku.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsDeviceContextSpecHaiku.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsDragService.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsDragService.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsFilePicker.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsFilePicker.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsLookAndFeel.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsLookAndFeel.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsPrintSettingsServiceHaiku.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsPrintSettingsServiceHaiku.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsPrinterListHaiku.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsPrinterListHaiku.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsUserIdleServiceHaiku.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsUserIdleServiceHaiku.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsWidgetFactory.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsWidgetFactory.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsWindow.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsWindow.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/moz.build` — ui. Haiku widget or the gfx glue that paints it
- `xpcom/base/nsSystemInfo.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `xpcom/build/BinaryPath.h` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `xpcom/io/nsLocalFileUnix.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `xpcom/reflect/xptcall/md/unix/moz.build` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `xpcom/threads/nsProcessCommon.cpp` — dropped. Linux code stays; Haiku POSIX / libroot / BSD workaround comes out
- `widget/haiku/HaikuAlerts.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/HaikuIMEHandler.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsAppShell.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsDeviceContextSpecHaiku.cpp` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsDeviceContextSpecHaiku.h` — ui. Haiku widget or the gfx glue that paints it
- `widget/haiku/nsLookAndFeel.cpp` — ui. Haiku widget or the gfx glue that paints it

## Configure, which the fork keyed on the Haiku OS

These are not applied from the fork. `0002-linux-toolkit.patch`
is the replacement.

- `build/moz.configure/init.configure` sets `XP_HAIKU` when the
  target kernel is Haiku. Dropped. The target kernel is Linux.
- `python/mozbuild/mozbuild/configure/constants.py` maps that kernel
  to `__HAIKU__`. Dropped.
- `toolkit/moz.configure` offers `cairo-haiku` only when
  `target.os == Haiku`, and defaults audio to the haiku backend.
  Replaced: `cairo-haiku` is a Linux toolkit choice. Audio stays
  ALSA, selected in `mozconfig`.
- `build/moz.configure/flags.configure` stops passing `-pie` and
  uses `-fPIC` instead. Dropped. The Linux program stays PIE.
- `moz.configure` strip flags for the Haiku kernel. Dropped.
- `intl/locale/moz.build` in the fork points the haiku toolkit at
  the GTK locale backend. Replaced with `intl/locale/linux`, which
  reads `setlocale` and does not link glib.
