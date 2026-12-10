#!/usr/bin/env bash
# Shim audit: finds code that makes Linux look like Kanso/BSD to unchanged
# Kanso code, instead of porting the code (see CLAUDE.md "No shoehorning").
#
# usage: scripts/shim_audit.sh [--all]
#   Prints each finding as  CATEGORY  file[:line]  detail  [REGISTERED|UNREGISTERED]
#   A finding is REGISTERED if its file path appears in docs/plan/SHIM_REGISTER.md.
#   --all  also list registered findings (default: summary + unregistered only)
# Exit status: 1 if any finding is unregistered, else 0.
set -uo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
REG="$ROOT/docs/plan/SHIM_REGISTER.md"
SRC="$ROOT/src/kanso"
SHOW_ALL=0
[ "${1:-}" = "--all" ] && SHOW_ALL=1

findings=$(mktemp)
trap 'rm -f "$findings"' EXIT

emit() { printf '%s\t%s\t%s\n' "$1" "$2" "$3" >>"$findings"; }

sysinc_dirs=(/usr/include /usr/include/x86_64-linux-gnu)
is_system_header() {
	local rel=$1 d
	for d in "${sysinc_dirs[@]}"; do
		[ -e "$d/$rel" ] && return 0
	done
	return 1
}

# 1. SHADOW: a Kanso include path provides a header with the same relative path
#    as a glibc/kernel header, so -I order decides which struct layout wins.
while IFS= read -r f; do
	rel=${f#"$SRC/libs/include/flat/"}
	if is_system_header "$rel"; then
		target=$(readlink -f "$f")
		emit SHADOW "${target#"$ROOT/"}" "shadows <$rel>"
	fi
done < <(find "$SRC/libs/include/flat" \( -type f -o -type l \) -name '*.h' 2>/dev/null)

# 2. REDEFINE: #define of names glibc or the kernel headers own. errno names
#    come from the kernel's errno headers so macros like ERROR don't match.
errno_names=$(grep -ohE '^#define\s+E[A-Z0-9]+' /usr/include/asm-generic/errno-base.h \
	/usr/include/asm-generic/errno.h 2>/dev/null | awk '{print $2}' | sort -u | paste -sd'|')
[ -n "$errno_names" ] || errno_names='ENOENT|EINVAL|ENOMEM|EAGAIN|EINTR'
grep -rn -E '^\s*#\s*define\s+('"$errno_names"'|O_[A-Z]+|S_I[A-Z]+|st_[a-z]+|AF_[A-Z0-9]+|PF_[A-Z0-9]+|SIOC[A-Z]+|IFF_[A-Z]+|IFT_[A-Z0-9]+|IFM_[A-Z0-9_]+|PAGESIZE|PATH_MAX|NAME_MAX|MAXPATHLEN|SYMLOOP_MAX)\b' \
	"$SRC/libs/include/kanso" "$SRC/kits" "$SRC/libs/libkanso" 2>/dev/null \
	| grep -v '/support/Errors.h:' \
	| while IFS=: read -r file line text; do
		name=$(echo "$text" | sed -E 's/^\s*#\s*define\s+([A-Za-z0-9_]+).*/\1/')
		emit REDEFINE "${file#"$ROOT/"}:$line" "#define $name"
	done

# 3. TYPEDEF: typedefs of system types.
grep -rn -E '^\s*typedef\s+[^;]*\b(dev_t|ino_t|off_t|mode_t|pid_t|uid_t|gid_t|time_t|ssize_t|socklen_t|sa_family_t|nlink_t)\s*;' \
	"$SRC/libs/include/kanso" "$SRC/kits" "$SRC/libs/libkanso" 2>/dev/null \
	| while IFS=: read -r file line text; do
		emit TYPEDEF "${file#"$ROOT/"}:$line" "$(echo "$text" | sed -E 's/^\s+//')"
	done

# 4. BSDHDR: BSD-only headers that have no Linux equivalent under that name.
grep -rn -E '#\s*include\s*[<"](net/if_dl|net/if_media|net/if_types|net/if_var|sys/sockio|net80211/[A-Za-z_]+)\.h[>"]' \
	"$SRC" 2>/dev/null \
	| while IFS=: read -r file line text; do
		emit BSDHDR "${file#"$ROOT/"}:$line" "$(echo "$text" | sed -E 's/^\s+//')"
	done

# 5. GUARD: code kept but disabled behind platform guards (per-file counts).
grep -rc -E '#\s*if(def|ndef)?\s.*(__KANSO__|KANSO_TARGET_PLATFORM_KANSO)|KANSO-TODO' \
	"$SRC/kits" "$SRC/libs" --include=*.cpp --include=*.h 2>/dev/null \
	| awk -F: '$2 > 0' \
	| while IFS=: read -r file count; do
		emit GUARD "${file#"$ROOT/"}" "$count guard/TODO markers"
	done

# 6. KERNIF: Kanso kernel-only interfaces declared for the kits (_kern_*).
grep -rn -E '^\s*extern\s+[^;(]*\b_kern_[a-z_]+\s*\(' "$SRC/libs/include" 2>/dev/null \
	| awk -F: '{print $1}' | sort | uniq -c \
	| while read -r count file; do
		emit KERNIF "${file#"$ROOT/"}" "$count _kern_* declarations"
	done

total=0; unreg=0
declare -A cat_total cat_unreg
while IFS=$'\t' read -r cat loc detail; do
	file=${loc%%:*}
	if [ -f "$REG" ] && grep -qF "$file" "$REG"; then
		status=REGISTERED
	else
		status=UNREGISTERED
		unreg=$((unreg + 1))
		cat_unreg[$cat]=$(( ${cat_unreg[$cat]:-0} + 1 ))
	fi
	total=$((total + 1))
	cat_total[$cat]=$(( ${cat_total[$cat]:-0} + 1 ))
	if [ "$SHOW_ALL" -eq 1 ] || [ "$status" = UNREGISTERED ]; then
		printf '%-10s %-70s %-40s %s\n' "$cat" "$loc" "$detail" "$status"
	fi
done < <(sort -u "$findings")

echo
echo "shim audit: $total findings, $unreg unregistered"
for c in SHADOW REDEFINE TYPEDEF BSDHDR GUARD KERNIF; do
	printf '  %-9s %3d  (%d unregistered)\n' "$c" "${cat_total[$c]:-0}" "${cat_unreg[$c]:-0}"
done
[ "$unreg" -eq 0 ]
