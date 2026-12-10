# Grok 15: Kanso's fonts in the image (lane FONTS)

Lane: `FONTS`. Directories: new `config/buildroot/package/kanso-fonts/`, one
`select` line in `config/buildroot/package/kanso/Config.in`,
`src/kanso/libs/libkanso/image/paths.cpp` (+ PathTest),
`src/kanso/servers/app_server/font/` (only where needed). Task ID: GFX-014.
Read `COMMON.md` and CLAUDE.md. Runs alongside G14. **G14 owns `kanso.mk` and
the defconfig.** Touch the defconfig only for the rootfs size, and say so in the report.

The image has no fonts today. Without fonts app_server can't draw text, and
probably can't start. Don't pick new fonts: use **the fonts Kanso ships**,
because app_server and the kits already expect them by name
(`ServerConfig.h`: `DEFAULT_PLAIN_FONT_FAMILY "Noto Sans"`, fallback
`"Noto Sans Thai"`; `GlobalFontManager::_LoadRecentFontMappings` maps
`NotoSans-Regular.ttf`, `NotoSans-Bold.ttf`, `NotoSansMono-Regular.ttf`).

## 1. Get the same files Kanso ships

Kanso's default build profile (`src/haiku-upstream/build/jam/DefaultBuildProfiles`)
installs the HaikuPorts packages `noto` and `noto_sans_cjk_jp`. Those recipes
(`haikuports/media-fonts/noto/*.recipe`, `media-fonts/noto_sans_cjk_jp/*.recipe`)
name the upstream archives, versions and checksums.
- Add the buildroot package `kanso-fonts` that downloads **the same archives
  with the same version and sha256** as the current recipes. Record the recipe
  revision in `kanso-fonts.hash` and in a comment in the `.mk`.
- Install **the same file set the recipes install** (their `INSTALL()` blocks pick
  families), with the same filenames, into
  `/usr/share/kanso/fonts/` and the same subdirectories Kanso uses (`ttfonts/`,
  `otfonts/`; check the recipe), so the paths in `GlobalFontManager` resolve
  unchanged.
- Don't unpack `.hpkg` files and don't commit font binaries to git. The
  download goes in buildroot's `dl/` cache like every other package.
- Copy the licences (OFL) to the package's `_LICENSE_FILES`.
- Size: report the installed size. If the 1 GB ext4 rootfs is too small, raise
  `BR2_TARGET_ROOTFS_EXT2_SIZE` in the defconfig (the only defconfig change allowed).
  CJK is big; if it alone would push past 2 GB total, install
  `NotoSansCJKjp-Regular` only and list the rest as a gap.

## 2. The font directories must resolve

- `find_directory(B_BEOS_FONTS_DIRECTORY)` is not handled in libkanso `paths.cpp`,
  so `_LoadRecentFontMappings` silently adds nothing. Map it to the same path as
  `B_SYSTEM_FONTS_DIRECTORY` (`/usr/share/kanso/fonts`), which is what Kanso does
  (`system/data/fonts`). Add PathTest cases for both.
- Check every font directory constant (`B_SYSTEM_*FONTS*`, `B_USER_*FONTS*`)
  returns a path. `B_USER_FONTS_DIRECTORY` under `$HOME/config/...` is
  Kanso's layout; keep whatever L4 chose and don't create directories that aren't needed.
- `_AddSystemPaths` scans `/usr/share/fonts` too. Keep that, so buildroot's own
  font packages also work, but the Noto set must be enough on its own.

## 3. Tests

- Host GTest next to `app_server/font/` (or an existing app_server test target):
  point the font manager at a temp copy of the three default files, and check
  that the families "Noto Sans" (Book, Bold) and "Noto Sans Mono" are found and
  that the default plain/bold/fixed fonts resolve to them, not to a fallback.
- Render "Kanso" with the default plain font through `ServerFont` + the AGG text
  path into an offscreen bitmap; at least one non-background pixel, and the
  bitmap width grows with the string width. No fbdev needed.
- In the QEMU guest (`run-qemu.sh --headless`, SSH on port 2223; never on the host
  desktop): `ls -R /usr/share/kanso/fonts | head`, and, if G14 has landed,
  app_server's log shows the fonts it loaded and no "no fonts" errors.

## Done when
- `scripts/kanso-buildroot.sh` builds the image with the fonts; the guest has
  them at the paths above.
- Tests pass; `link_probe.sh` stays 0; `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus: the HaikuPorts recipe revision used, the
  family list installed, and the installed size.
