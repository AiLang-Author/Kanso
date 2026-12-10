#!/usr/bin/env python3
"""Sort every HaikuPorts recipe into three buckets.

kanso-native
    The recipe builds software that uses the Kanso kits, the Kanso
    makefile engine, a Kanso GUI backend, or is flagged native-desktop
    by Kanso Depot. This is the set that needs a Kanso port.
buildroot
    Linux software Buildroot already packages. Kanso's recipe exists to
    build that software against libroot. Kanso uses the Buildroot copy.
posix-port
    Everything else. The patches paper over libroot and a missing Linux
    kernel. Buildroot does not have it. Add a Buildroot package if Kanso
    wants the software. Do not fork the Kanso recipe.

The Kanso `haiku` package provides libbe, so most native apps never name
lib:libbe. Token boundaries matter: lib:libbeecrypt is not libbe, and
lib:libmediahelpers is not the media kit.
"""

import argparse
import csv
import json
import re
from pathlib import Path


KIT_RE = re.compile(
    r"(?:lib|devel):("
    r"libbe|libtracker|libgame|libmedia|libtranslation|libmail|"
    r"libdevice|liblocale|libpackage|libbnetapi|libnetapi|"
    r"libnetservices2?|libscreensaver|libdebug"
    r")(?![A-Za-z0-9_])"
)

# Signals that the recipe itself is Kanso software, not a POSIX port.
RECIPE_NATIVE_RE = re.compile(
    r"makefile_engine|kanso-g\+\+|libqkanso|qkansostyle|cairo-kanso|"
    r"kanso-launcher|widget/kanso"
)

GUI_RE = re.compile(
    r"\bB(?:Application|DirectWindow|Window|View|FilePanel|Roster|Alert|"
    r"Button|TextView|ListView|MenuBar|MenuItem|Menu|Bitmap|ScrollView|"
    r"Box|StringView|Dragger|Shelf)\b"
    r"|widget/kanso|qkanso|cairo-kanso|kanso-launcher|kanso-g\+\+"
    r"|<app/Application\.h>|<interface/|makefile_engine"
)

POSIX_RE = re.compile(
    r"__KANSO__|__BEOS__|B_USE_POSITIVE_POSIX_ERRORS|libroot"
    r"|/boot/(?:system|home)|find_directory\("
    r"|strlcpy|strlcat|<SupportDefs\.h>|<Errors\.h>"
    r"|#\s*(?:if|ifdef|ifndef).{0,40}__KANSO__"
)

ASSIGN_RE = re.compile(
    r'(?m)^([A-Z][A-Z0-9_]*)\s*(\+?=)\s*"([^"]*)"'
)

NATIVE_CATEGORIES = {
    "kanso-apps",
    "kanso-games",
    "kanso-libs",
    "kanso-misc",
    "kanso-data",
}

# Buildroot package directory names that do not match the HaikuPorts name.
ALIASES = {
    "jpeg": "jpeg-turbo",
    "libjpeg": "jpeg-turbo",
    "libjpeg-turbo": "jpeg-turbo",
    "libpng16": "libpng",
    "png": "libpng",
    "freetype2": "freetype",
    "libfreetype": "freetype",
    "openssl": "openssl",
    "libopenssl": "openssl",
    "libssl": "openssl",
    "icu": "icu",
    "libicu": "icu",
    "qt6-base": "qt6",
    "qt5-base": "qt5",
    "qt6-declarative": "qt6",
    "qt6-tools": "qt6",
    "ffmpeg": "ffmpeg",
    "python": "python3",
    "python3": "python3",
    "curl": "libcurl",
    "libcurl": "libcurl",
    "sqlite": "sqlite",
    "libsqlite": "sqlite",
    "zlib": "zlib",
    "libz": "zlib",
    "bzip2": "bzip2",
    "libbz2": "bzip2",
    "xz": "xz",
    "liblzma": "xz",
    "zstd": "zstd",
    "expat": "expat",
    "libexpat": "expat",
    "pcre": "pcre2",
    "glib": "libglib2",
    "libglib": "libglib2",
    "gtk": "libgtk3",
    "libgtk": "libgtk3",
    "mesa": "mesa3d",
    "libgl": "mesa3d",
    "nss": "libnss",
    "nspr": "nspr",
    "webp": "webp",
    "libwebp": "webp",
    "vpx": "libvpx",
    "libvpx": "libvpx",
    "ogg": "libogg",
    "vorbis": "libvorbis",
    "sndfile": "libsndfile",
    "alsa": "alsa-lib",
    "alsa-lib": "alsa-lib",
    "pkgconfig": "pkgconf",
    "pkg-config": "pkgconf",
    "boost": "boost",
    "llvm": "llvm",
    "clang": "llvm",
    "cairo": "cairo",
    "pango": "pango",
    "harfbuzz": "harfbuzz",
    "flac": "flac",
    "opus": "opus",
    "wget": "wget",
    "git": "git",
    "cmake": "cmake",
    "ninja": "ninja",
    "meson": "meson",
    "pulseaudio": "pulseaudio",
    "pipewire": "pipewire",
    "firefox": "firefox",
    "iceweasel": "firefox",
}

HELPERS = (
    "runConfigure",
    "cmake",
    "meson",
    "fixDevelopLibDirReferences",
    "prepareInstalledDevelLibs",
    "fixPkgconfig",
    "fixCMake",
    "fixLibtoolArchives",
    "addResourcesToBinaries",
    "addAppDeskbarSymlink",
    "packageEntries",
    "makefile_engine",
)


def norm(name: str) -> str:
    return name.strip().lower().replace("_", "-")


def buildroot_names(root: Path) -> set:
    names = set()
    package = root / "package"
    for mk in package.rglob("*.mk"):
        names.add(norm(mk.parent.name))
        names.add(norm(mk.stem))
    return names


def parse_assignments(text: str) -> dict:
    found = {}
    for key, op, value in ASSIGN_RE.findall(text):
        if op == "+=":
            found[key] = found.get(key, "") + "\n" + value
        else:
            found[key] = value
    return found


def tokens(value: str) -> list:
    value = value.replace("${secondaryArchSuffix}", "")
    value = value.replace("$secondaryArchSuffix", "")
    value = re.sub(r"\$\{[^}]+\}", "", value)
    return re.split(r"\s+", value)


def source_names(uri: str) -> set:
    names = set()
    for line in uri.splitlines():
        line = line.strip().strip('"')
        if not line or line.startswith("#"):
            continue
        # github.com/org/repo/... or a tarball leaf
        m = re.search(r"github\.com/[^/\s]+/([^/\s]+)", line)
        if m:
            names.add(re.sub(r"\.git$", "", m.group(1)))
            continue
        leaf = line.split("/")[-1]
        leaf = re.sub(r"\.(tar\.(gz|bz2|xz|lz)|tgz|zip|crate)$", "", leaf)
        leaf = re.sub(r"[-_](\d[\w.+~-]*)$", "", leaf)
        if leaf and not leaf.startswith("$"):
            names.add(leaf)
    return names


def br_match(port: str, sources: set, br: set) -> str:
    cands = {norm(port)}
    alias = ALIASES.get(norm(port))
    if alias:
        cands.add(norm(alias))
    for src in sources:
        cands.add(norm(src))
        alias = ALIASES.get(norm(src))
        if alias:
            cands.add(norm(alias))
    hit = sorted(cands & br)
    return hit[0] if hit else ""


def hunk_counts(text: str) -> tuple:
    """Count @@ hunks whose added lines look like GUI, POSIX, both, or neither."""
    gui = posix = both = neither = 0
    parts = re.split(r"(?m)^@@", text)
    if len(parts) <= 1:
        return (0, 0, 0, 0)
    for part in parts[1:]:
        added = []
        for line in part.splitlines():
            if line.startswith("+") and not line.startswith("+++"):
                added.append(line[1:])
        body = "\n".join(added)
        # File path is on the hunk's preceding diff header, already in `part`
        # only after @@. Also test the hunk body.
        g = bool(GUI_RE.search(body))
        p = bool(POSIX_RE.search(body))
        if g and p:
            both += 1
        elif g:
            gui += 1
        elif p:
            posix += 1
        else:
            neither += 1
    return (gui, posix, both, neither)


def scan_patches(port_dir: Path) -> dict:
    gui = posix = both = neither = 0
    files = 0
    gui_file = False
    for path in sorted(port_dir.rglob("*")):
        if not path.is_file():
            continue
        if path.suffix not in {".patch", ".patchset", ".diff"}:
            continue
        files += 1
        text = path.read_text(errors="replace")
        if GUI_RE.search(text):
            gui_file = True
        g, p, b, n = hunk_counts(text)
        gui += g
        posix += p
        both += b
        neither += n
    return {
        "patch_files": files,
        "hunks_gui": gui,
        "hunks_posix": posix,
        "hunks_both": both,
        "hunks_neither": neither,
        "patch_gui": gui_file,
    }


def load_depot(path: Path) -> dict:
    import gzip

    with gzip.open(path, "rt") as handle:
        items = json.load(handle)["items"]
    out = {}
    for item in items:
        out[norm(item["name"])] = item
    return out


def provides_app(provides: str) -> bool:
    for tok in tokens(provides):
        if tok.startswith("app:"):
            return True
    return False


def depot_keys(port: str, provides: str) -> list:
    keys = [norm(port)]
    for line in provides.splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        head = line.split()[0]
        if head.startswith("app:"):
            keys.append(norm(head.split(":", 1)[1]))
        elif ":" not in head:
            keys.append(norm(head))
    # Keep order, drop empties.
    seen = set()
    out = []
    for key in keys:
        if key and key not in seen:
            seen.add(key)
            out.append(key)
    return out


def classify_recipe(path: Path, text: str, fields: dict, patches: dict,
                    br: set, depot: dict) -> dict:
    category = path.parts[-3]
    port = path.parts[-2]
    requires = fields.get("REQUIRES", "") + "\n" + fields.get("BUILD_REQUIRES", "")
    requires += "\n" + fields.get("BUILD_PREREQUIRES", "")
    kit_hits = sorted(set(KIT_RE.findall(requires)))
    recipe_native = bool(RECIPE_NATIVE_RE.search(text))
    category_native = category in NATIVE_CATEGORIES
    patch_gui = patches["patch_gui"]
    depot_item = None
    for key in depot_keys(port, fields.get("PROVIDES", "")):
        depot_item = depot.get(key)
        if depot_item:
            break
    depot_native = bool(depot_item and depot_item.get("isNativeDesktop"))
    depot_desktop = bool(depot_item and depot_item.get("isDesktop"))
    prominence = depot_item.get("prominenceOrdering") if depot_item else None

    signals = []
    if kit_hits:
        signals.append("kit:" + ",".join(kit_hits))
    if recipe_native:
        signals.append("recipe-marker")
    if category_native:
        signals.append("category:" + category)
    if patch_gui:
        signals.append("patch-gui")
    if depot_native:
        signals.append("depot-native")

    native = bool(signals)
    sources = source_names(fields.get("SOURCE_URI", ""))
    br_hit = br_match(port, sources, br)
    if native:
        klass = "kanso-native"
    elif br_hit:
        klass = "buildroot"
    else:
        klass = "posix-port"

    hybrid = ""
    if native and br_hit:
        hybrid = "buildroot:" + br_hit
    elif native and category not in NATIVE_CATEGORIES and patch_gui:
        hybrid = "backend"

    summary = " ".join(fields.get("SUMMARY", "").split())
    return {
        "port": port,
        "recipe": path.name,
        "category": category,
        "class": klass,
        "signals": ";".join(signals),
        "hybrid": hybrid,
        "kit": ",".join(kit_hits),
        "depot_native": int(depot_native),
        "depot_desktop": int(depot_desktop),
        "prominence": "" if prominence is None else str(prominence),
        "app": int(provides_app(fields.get("PROVIDES", ""))),
        "summary": summary,
        "br": br_hit,
        "patch_files": patches["patch_files"],
        "hunks_gui": patches["hunks_gui"],
        "hunks_posix": patches["hunks_posix"],
        "hunks_both": patches["hunks_both"],
        "hunks_neither": patches["hunks_neither"],
    }


def helper_counts(text: str) -> dict:
    return {name: text.count(name) for name in HELPERS}


def version_key(recipe: str):
    m = re.search(r"-(\d[\w.+~-]*)\.recipe$", recipe)
    if not m:
        return (0,)
    nums = re.findall(r"\d+", m.group(1))
    return tuple(int(n) for n in nums) or (0,)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--haikuports", type=Path, required=True)
    parser.add_argument("--buildroot", type=Path, required=True)
    parser.add_argument("--depot", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()

    br = buildroot_names(args.buildroot)
    depot = load_depot(args.depot)
    recipes = sorted(args.haikuports.rglob("*.recipe"))
    # Patch scan once per port directory.
    patch_cache = {}
    rows = []
    helpers = {name: 0 for name in HELPERS}
    native_helpers = {name: 0 for name in HELPERS}
    for recipe in recipes:
        text = recipe.read_text(errors="replace")
        fields = parse_assignments(text)
        port_dir = recipe.parent
        if port_dir not in patch_cache:
            patch_cache[port_dir] = scan_patches(port_dir)
        row = classify_recipe(recipe, text, fields, patch_cache[port_dir], br, depot)
        rows.append(row)
        counts = helper_counts(text)
        for name, count in counts.items():
            if count:
                helpers[name] += 1
                if row["class"] == "kanso-native":
                    native_helpers[name] += 1

    args.out.mkdir(parents=True, exist_ok=True)
    fieldnames = [
        "port", "recipe", "category", "class", "signals", "hybrid", "kit",
        "depot_native", "depot_desktop", "prominence", "app", "summary",
        "br", "patch_files", "hunks_gui", "hunks_posix", "hunks_both",
        "hunks_neither",
    ]
    with (args.out / "recipes.tsv").open("w", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=fieldnames, delimiter="\t")
        writer.writeheader()
        writer.writerows(rows)

    # One row per port: the newest recipe, class native if any recipe is.
    by_port = {}
    for row in rows:
        key = (row["category"], row["port"])
        current = by_port.get(key)
        if current is None or version_key(row["recipe"]) >= version_key(current["recipe"]):
            by_port[key] = dict(row)
        if row["class"] == "kanso-native":
            by_port[key]["class"] = "kanso-native"
            if row["signals"] and row["signals"] not in by_port[key]["signals"]:
                pass
        if row["hybrid"] and not by_port[key]["hybrid"]:
            by_port[key]["hybrid"] = row["hybrid"]

    ports = list(by_port.values())

    def count(items, klass):
        return sum(1 for item in items if item["class"] == klass)

    native_ports = [p for p in ports if p["class"] == "kanso-native"]

    def prominence_key(port):
        try:
            prom = int(port["prominence"])
        except ValueError:
            prom = 5000
        return (
            prom,
            0 if port["depot_native"] == 1 else 1,
            0 if port["depot_desktop"] == 1 else 1,
            0 if port["app"] == 1 else 1,
            port["port"],
        )

    top = sorted(native_ports, key=prominence_key)[:50]

    def klass_counts(items):
        return {
            "kanso-native": count(items, "kanso-native"),
            "buildroot": count(items, "buildroot"),
            "posix-port": count(items, "posix-port"),
        }

    only_depot = [
        p["port"] for p in native_ports
        if p["signals"] == "depot-native"
    ]
    hybrid_ports = [p for p in native_ports if p["hybrid"]]
    summary = {
        "recipes": len(rows),
        "ports": len(ports),
        "buildroot_packages": len(br),
        "depot_items": len(depot),
        "by_recipe": klass_counts(rows),
        "by_port": klass_counts(ports),
        "native_by_category": {},
        "native_hybrid": len(hybrid_ports),
        "native_only_depot_signal": only_depot,
        "helpers_any_recipe": helpers,
        "helpers_native_recipe": native_helpers,
        "hunks": {
            "gui": sum(p["hunks_gui"] for p in ports),
            "posix": sum(p["hunks_posix"] for p in ports),
            "both": sum(p["hunks_both"] for p in ports),
            "neither": sum(p["hunks_neither"] for p in ports),
        },
        "top50": [
            {
                "port": p["port"],
                "category": p["category"],
                "prominence": p["prominence"],
                "depot_native": p["depot_native"],
                "hybrid": p["hybrid"],
                "signals": p["signals"],
                "summary": p["summary"],
            }
            for p in top
        ],
    }
    cats = {}
    for port in native_ports:
        cats[port["category"]] = cats.get(port["category"], 0) + 1
    summary["native_by_category"] = dict(sorted(cats.items(), key=lambda kv: -kv[1]))
    (args.out / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print(json.dumps({k: summary[k] for k in (
        "recipes", "ports", "by_recipe", "by_port", "native_hybrid",
        "native_only_depot_signal", "hunks",
    )}, indent=2))
    print("top50:")
    for index, port in enumerate(top, 1):
        print(f"{index:2} {port['prominence'] or '-':5} {port['port']:24} {port['summary'][:60]}")


if __name__ == "__main__":
    main()
