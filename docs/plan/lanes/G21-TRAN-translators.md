# Grok 21: Translators (lane TRAN)

Lane: `TRAN`. Directories: new `src/renku/add-ons/translators/`, the translation
kit (`src/renku/kits/translation/`) only where a translator needs it, the add-on
part of `scripts/renku-stage.sh`, `config/buildroot/package/renku/` (Config.in and
renku.mk, image libraries only), their tests, and `docs/plan/API_DIFFERENCES.md`.
Task ID: APP-032.
Work in `~/renku-wt/TRAN` on branch `lane/TRAN`, from current main.
Read `COMMON.md`, CLAUDE.md ("No shoehorning", dev loop, the buildroot entry), and
commit `9a4406d` (load_image children are reaped; unrelated, but it is the last
change to the guest you will test on).
G18 (desktop disks, `~/renku-wt/VOL`) and G17 (apps, `~/renku-wt/APPS`) are running.
**Don't touch** any app or preference panel, `kits/tracker`, `kits/storage`,
`librenku/fs`, or the node monitor. G17 adds a block to the top-level
`CMakeLists.txt`. Add your `add_subdirectory` in its own block and expect a
small merge.

## The problem

No translator is built or installed. `BTranslatorRoster::Default()` scans
`<add-ons>/Translators` (`TranslatorRoster.cpp`, `AddDefaultPaths`). On the guest that is
`/usr/lib/renku/add-ons/Translators`, and it is empty. Any
`BTranslatorRoster::Translate` call therefore fails:
- StyledEdit opens a file (the ref resolves, the file opens) and then shows
  "Unsupported format". `BTranslationUtils::GetStyledText` returns `B_BAD_TYPE`
  because nothing turns `text/plain` into `B_STYLED_TEXT_FORMAT`.
- G17's apps that use the translation kit (check each): ShowImage, Screenshot
  (saves PNG), Icon-O-Matic (bitmap export), People (photo), AboutSystem,
  Magnify, OverlayImage, ResEdit, Mandelbrot, PowerStatus. DataTranslations
  lists translators and shows each one's settings view.

How Haiku does it (check each point in the source):
- Each translator is an add-on in `src/haiku-upstream/src/add-ons/translators/<name>/`.
  It exports `translatorName`, `translatorInfo`, `translatorVersion`,
  `inputFormats`, `outputFormats`, `Identify`, `Translate`, and optionally
  `MakeConfig`/`GetConfigMessage`, or the newer `make_nth_translator`. The
  roster reads them with `get_image_symbol` (`TranslatorRoster.cpp`, about line
  538). librenku's `load_add_on` is `dlopen` (`librenku/image/images.cpp`).
- Most translators derive from `BaseTranslator` in `translators/shared/`
  (`libtranslatorsutils.a`: BaseTranslator, TranslatorSettings, TranslatorWindow,
  StreamBuffer).
- Each Jamfile names its libraries. PNG needs libpng and zlib, JPEG needs libjpeg,
  TIFF needs libtiff, WebP needs libwebp. Buildroot has these packages. zlib is
  already selected by the renku package. The others aren't.

## What to build

1. **The add-on build.** A CMake helper (next to `renku_program` /
   `renku_shared_library` in `cmake/`) that builds a translator as a `MODULE`
   linked against `libbe`, `libtranslation`, and anything else its Jamfile
   names, with `-z defs` so a missing symbol fails the build, not the
   `dlopen`. Port `translators/shared/` once as a static library. Keep the
   upstream file layout under `src/renku/add-ons/translators/<name>/`.
2. **Tier 1, no new packages:** `stxt` (StyledEdit's text), `rtf`, `bmp`, `ppm`,
   `tga`, `gif`, `hvif` (uses Renku's `libs/icon`), `ico`, `pcx`, `sgi`, `psd`.
   STXT's encoding detection uses the text encoding kit
   (`kits/textencoding`), which Renku builds.
3. **Tier 2, buildroot libraries:** `png`, `jpeg`, `tiff`, `webp`. Select
   `BR2_PACKAGE_LIBPNG`, `BR2_PACKAGE_JPEG` (libjpeg-turbo), `BR2_PACKAGE_TIFF`,
   `BR2_PACKAGE_WEBP` from the renku package's Config.in and add them to
   `RENKU_DEPENDENCIES`, the way zlib and zstd are. The host build finds the same
   libraries with pkg-config. If a library is missing on the host, skip that
   translator with a CMake message. Never fake it with a stub. This needs an image
   rebuild (`scripts/renku-buildroot.sh`). Say so in the report and list the
   packages.
4. **Deferred:** `avif`, `jpeg2000`, `raw`, `icns`, `wonderbrush`. Leave them
   unported and list them in the report, each with the library it needs.
5. **Install.** `renku-stage.sh` copies the translators to
   `/usr/lib/renku/add-ons/Translators/<Name>` (no `.so` suffix, the names
   upstream's packages use). Check that `find_directory(B_SYSTEM_ADDONS_DIRECTORY)`
   is that directory on the guest. Translators carry resources (icons, version).
   Use `renku_add_resources` like the programs do. renku-dev.sh pushes the new
   path without changes; check it.
6. **Platform guards.** Each translator source is Haiku code. Resolve every
   `#ifdef __HAIKU__` / `B_HAIKU_*` guard to one code path, as CLAUDE.md requires.
   Endianness macros come from `<ByteOrder.h>`. Don't add shims; if one is
   unavoidable, register it.

## Tests

- GTest (host):
  - The roster loads every built translator from a test directory
    (`BTranslatorRoster::AddTranslators(path)`) and `GetAllTranslators` lists each
    with its formats.
  - STXT: `text/plain` → `B_STYLED_TEXT_FORMAT` → text round trip, including UTF-8.
  - Each image translator: a small fixture (commit tiny files, a few KB at most)
    → `B_TRANSLATOR_BITMAP` → back to its own format. Compare pixels. Skip, don't
    fail, a translator the host can't build.
  - `BTranslationUtils::GetBitmap` on a PNG fixture.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop). Show each with a screendump:
  1. StyledEdit opening a text file from Tracker shows the text. The file can be
     opened with Alt+O in a Tracker window. Absolute `mouse_move` in the QEMU
     monitor adds up and never clamps, so after a large move the pointer is lost.
  2. ShowImage showing a PNG and a JPEG, if G17's ShowImage is on your guest.
     Otherwise say so.
  3. DataTranslations listing the translators, if installed.
  4. Screenshot saving a PNG that `file`, or the PNG translator itself, reads back.

## Done when
- Tier 1 and tier 2 translators build, install and load; StyledEdit shows text
  files; the image translators round-trip their fixtures.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus the screendumps, the buildroot packages
  added, the deferred translators and what each needs, and any app from G17's
  list that still fails with the translators installed.
