#!/bin/sh
# Print the first wired interface name, one line, and exit 0.
# "First" is byte order of the names, not the order readdir returns.
# Skip names with no device symlink (lo, and bridges) and wireless names.
#
#   kanso-first-nic.sh [--sysfs DIR]
# KANSO_SYSFS is the same override. A missing class directory prints nothing.
set -u

sysfs=${KANSO_SYSFS:-/sys}
while [ $# -gt 0 ]; do
	case $1 in
		--sysfs)
			[ $# -ge 2 ] || { echo "kanso-first-nic: --sysfs needs a directory" >&2; exit 2; }
			sysfs=$2
			shift 2
			;;
		*)
			echo "usage: kanso-first-nic.sh [--sysfs DIR]" >&2
			exit 2
			;;
	esac
done

net=$sysfs/class/net
[ -d "$net" ] || exit 0

# ls -1 | sort is deterministic. BusyBox glob order is not.
names=$(ls -1 "$net" 2>/dev/null | sort)
for name in $names; do
	[ -L "$net/$name/device" ] || [ -e "$net/$name/device" ] || continue
	[ -d "$net/$name/wireless" ] && continue
	[ -e "$net/$name/phy80211" ] && continue
	printf '%s\n' "$name"
	exit 0
done
exit 0
