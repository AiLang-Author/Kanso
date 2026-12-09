#!/usr/bin/env python3
"""Split the HaikuPorts Iceweasel ESR patchset.

The applied series keeps the Haiku widget (the UI shim) and the gfx glue
that paints it. Everything that exists so the tree can run on Haiku's
libroot instead of Linux goes to patches/dropped and is not applied.
WebGL via BGLView is not applied: that class is not in Renku, and WebGL
uses the Linux EGL provider.
"""

import os
import sys

ROOT = os.path.dirname(os.path.abspath(__file__))
PATCHSET = os.environ.get(
    "HAIKU_PATCHSET",
    os.path.expanduser(
        "~/renku-wt/BROWSER-obj/dl/iceweasel_esr-153.5.1.patchset"
    ),
)

# Widget UI and the code that selects it. Linux OS code is not in this list.
ALLOW_PREFIX = (
    "widget/haiku/",
    "image/decoders/icon/haiku/",
    "gfx/thebes/gfxHaiku",
    "gfx/thebes/gfxPlatformHaiku",
    "browser/components/shell/nsHaiku",
)
ALLOW_EXACT = {
    "widget/ScrollbarDrawingHaiku.cpp",
    "widget/ScrollbarDrawingHaiku.h",
    "widget/moz.build",
    "widget/Theme.cpp",
    "widget/ScrollbarDrawing.h",
    "widget/GfxInfoOperatingSystemDefs.inc",
    "gfx/thebes/moz.build",
    "gfx/thebes/gfxPlatform.cpp",
    "gfx/thebes/gfxFcPlatformFontList.cpp",
    "gfx/thebes/gfxFcPlatformFontList.h",
    "gfx/thebes/SharedFontList.h",
    "gfx/2d/moz.build",
    "gfx/2d/Factory.cpp",
    "gfx/2d/2D.h",
    "gfx/2d/DrawTargetSkia.cpp",
    "gfx/2d/UnscaledFontFreeType.h",
    "gfx/2d/NativeFontResourceFreeType.h",
    "gfx/2d/NativeFontResourceFreeType.cpp",
    "gfx/skia/moz.build",
    "gfx/skia/skia/include/private/base/SkTArray.h",
    "gfx/webrender_bindings/moz.build",
    "gfx/gl/moz.build",
    "image/decoders/icon/moz.build",
    "image/decoders/moz.build",
    "browser/components/shell/moz.build",
    "browser/components/shell/ShellService.sys.mjs",
    "browser/components/build/components.conf",
    "browser/branding/branding-common.mozbuild",
    "browser/fonts/moz.build",
    "browser/themes/moz.build",
    "toolkit/moz.build",
    "toolkit/library/moz.build",
    "toolkit/library/rust/moz.build",
    "toolkit/modules/AppConstants.sys.mjs",
    "toolkit/modules/moz.build",
    "toolkit/modules/ShortcutUtils.sys.mjs",
    "toolkit/themes/moz.build",
    "toolkit/themes/shared/popup.css",
    "layout/base/nsLayoutUtils.cpp",
    "layout/style/nsMediaFeatures.cpp",
    "uriloader/exthandler/moz.build",
    "modules/libpref/init/all.js",
    "dom/events/ShortcutKeyDefinitions.cpp",
}

# Present in the fork, not part of the UI shim. Kept so the decision is
# reviewable. Not applied.
NEEDS_API_PREFIX = (
    "gfx/gl/GLContextBGL.h",
    "gfx/gl/GLContextProviderBGL.cpp",
    "dom/gamepad/haiku/",
    "third_party/libwebrtc/modules/desktop_capture/haiku/",
    "third_party/libwebrtc/modules/video_capture/haiku/",
    "third_party/libwebrtc/modules/desktop_capture/mouse_cursor_monitor_haiku.cc",
    "third_party/libwebrtc/modules/desktop_capture/screen_capturer_haiku.cc",
    "third_party/libwebrtc/modules/desktop_capture/window_capturer_haiku.cc",
)


def kind(path):
    if path in NEEDS_API_PREFIX or any(path.startswith(p) for p in NEEDS_API_PREFIX):
        return "needs-api"
    if path in ALLOW_EXACT or any(path.startswith(p) for p in ALLOW_PREFIX):
        return "ui"
    return "dropped"


def split_files(lines):
    """Return [(path, text)] in order, one entry per diff --git."""
    out = []
    cur = None
    buf = []

    def flush():
        if cur is not None:
            out.append((cur, "\n".join(buf) + "\n"))

    for line in lines:
        if line.startswith("diff --git "):
            flush()
            cur = line.split(" b/")[-1]
            buf = [line]
        elif cur is not None:
            buf.append(line)
    flush()
    return out


def filter_ui(path, text):
    if path == "widget/haiku/moz.build":
        text = text.replace('+    "-lroot",\n', "")
    if path == "gfx/gl/moz.build":
        text = text.replace('gl_provider = "BGL"', 'gl_provider = "EGL"')
        text = drop_hunks(text, "GLContextProviderBGL")
    if path == "dom/events/ShortcutKeyDefinitions.cpp":
        text = text.replace("XP_HAIKU", "MOZ_WIDGET_HAIKU")
    return text


def drop_hunks(text, needle):
    lines = text.splitlines(keepends=True)
    head = []
    i = 0
    # file header until first hunk
    while i < len(lines) and not lines[i].startswith("@@"):
        head.append(lines[i])
        i += 1
    hunks = []
    while i < len(lines):
        h = [lines[i]]
        i += 1
        while i < len(lines) and not lines[i].startswith("@@") and not lines[i].startswith("diff --git "):
            # a new file diff shouldn't appear; stop at next diff anyway
            if lines[i].startswith("diff --git "):
                break
            h.append(lines[i])
            i += 1
        hunks.append("".join(h))
    kept = [h for h in hunks if needle not in h]
    if not kept:
        return ""
    return "".join(head) + "".join(kept)


def main():
    lines = open(PATCHSET, encoding="utf-8", errors="replace").read().splitlines()
    parts = split_files(lines)
    buckets = {"ui": [], "dropped": [], "needs-api": []}
    decisions = []
    for path, text in parts:
        k = kind(path)
        if k == "ui":
            text = filter_ui(path, text)
            if not text.strip():
                k = "dropped"
                decisions.append((path, "dropped", "empty after UI filter"))
            else:
                decisions.append((path, "ui", "Haiku widget or the gfx glue that paints it"))
                buckets["ui"].append(text)
                continue
        if k == "needs-api":
            decisions.append((path, "needs-api", "not the UI shim; missing Renku class or left on the Linux backend"))
        else:
            if not any(d[0] == path for d in decisions):
                decisions.append((path, "dropped", "Linux code stays; Haiku POSIX / libroot / BSD workaround comes out"))
        buckets[k].append(text)

    ui_dir = os.path.join(ROOT, "patches")
    drop_dir = os.path.join(ui_dir, "dropped")
    need_dir = os.path.join(ui_dir, "needs-api")
    os.makedirs(drop_dir, exist_ok=True)
    os.makedirs(need_dir, exist_ok=True)

    ui_name = "0001-haiku-widget.patch"
    drop_name = "haiku-posix-workarounds.patch"
    need_name = "not-the-ui-shim.patch"
    open(os.path.join(ui_dir, ui_name), "w").write("".join(buckets["ui"]))
    open(os.path.join(drop_dir, drop_name), "w").write("".join(buckets["dropped"]))
    open(os.path.join(need_dir, need_name), "w").write("".join(buckets["needs-api"]))
    open(os.path.join(drop_dir, "series"), "w").write(drop_name + "\n")
    open(os.path.join(need_dir, "series"), "w").write(
        "# Not applied. WebGL uses EGL. Gamepad, camera, and screen capture\n"
        "# stay on the Linux backends.\n" + need_name + "\n"
    )

    # series is completed by the hand-written 0002, which this script does not own.
    series_path = os.path.join(ui_dir, "series")
    extra = []
    if os.path.exists(series_path):
        for line in open(series_path):
            name = line.strip()
            if name and not name.startswith("#") and name != ui_name:
                extra.append(name)
    open(series_path, "w").write(ui_name + "\n" + "".join(n + "\n" for n in extra))

    doc = os.path.join(ROOT, "OS_TARGET.md")
    with open(doc, "w") as f:
        f.write(
            "# OS_TARGET and the Haiku widget\n\n"
            "Upstream Firefox ESR 153.5.1 is built with `OS_TARGET=Linux`\n"
            "(`x86_64-unknown-linux-gnu`). `XP_HAIKU` is not defined. Renku does\n"
            "not define `__HAIKU__`. The widget toolkit is `haiku`\n"
            "(`--enable-default-toolkit=cairo-haiku`), which defines\n"
            "`MOZ_WIDGET_HAIKU`.\n\n"
            "The HaikuPorts patchset adds a Haiku operating system. That side is\n"
            "not applied. Native Linux code stays for processes, IPC, the sandbox,\n"
            "networking, locales, gamepad, serial ports, WebRTC, and audio (cubeb\n"
            "ALSA). The UI shim is `widget/haiku` (BWindow / BView) plus the gfx\n"
            "files that paint it with Skia and fontconfig.\n\n"
            "Audio is cubeb's ALSA backend, linked against the image's libasound.\n"
            "The fork's `cubeb_haiku.cpp` (BSoundPlayer) is in `patches/dropped`\n"
            "and is not built. G26 is the Media Kit design; this browser does not\n"
            "call it.\n\n"
            "Single-instance remoting in the fork uses Haiku ports. It is not\n"
            "applied. The Linux remoting code is the GTK one, and this build is\n"
            "not GTK, so a second launch is a second process.\n\n"
            "WebGL uses the Linux EGL provider. `BGLView` is not in Renku. The\n"
            "fork's BGL provider is in `patches/needs-api` and is not built.\n\n"
            "## Every file in the HaikuPorts patchset\n\n"
        )
        for path, k, why in decisions:
            f.write(f"- `{path}` — {k}. {why}\n")
        f.write(
            "\n## Configure, which the fork keyed on the Haiku OS\n\n"
            "These are not applied from the fork. `0002-linux-toolkit.patch`\n"
            "is the replacement.\n\n"
            "- `build/moz.configure/init.configure` sets `XP_HAIKU` when the\n"
            "  target kernel is Haiku. Dropped. The target kernel is Linux.\n"
            "- `python/mozbuild/mozbuild/configure/constants.py` maps that kernel\n"
            "  to `__HAIKU__`. Dropped.\n"
            "- `toolkit/moz.configure` offers `cairo-haiku` only when\n"
            "  `target.os == Haiku`, and defaults audio to the haiku backend.\n"
            "  Replaced: `cairo-haiku` is a Linux toolkit choice. Audio stays\n"
            "  ALSA, selected in `mozconfig`.\n"
            "- `build/moz.configure/flags.configure` stops passing `-pie` and\n"
            "  uses `-fPIC` instead. Dropped. The Linux program stays PIE.\n"
            "- `moz.configure` strip flags for the Haiku kernel. Dropped.\n"
            "- `intl/locale/moz.build` in the fork points the haiku toolkit at\n"
            "  the GTK locale backend. Replaced with `intl/locale/linux`, which\n"
            "  reads `setlocale` and does not link glib.\n"
        )
    print("ui", len(buckets["ui"]), "dropped", len(buckets["dropped"]), "needs-api", len(buckets["needs-api"]))


if __name__ == "__main__":
    sys.exit(main())
