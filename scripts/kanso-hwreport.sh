#!/bin/sh
# One-shot hardware report. The user sends this file back over SSH.
# usbutils is not installed: it depends on udev. BusyBox lsusb reads sysfs.
set -u

out=/var/log/kanso-hw.txt
mkdir -p /var/log /var/lib/kanso

{
	echo "date $(date 2>/dev/null || true)"
	if [ -d /sys/firmware/efi ]; then
		echo "efi present"
	else
		echo "efi absent"
	fi
	echo
	echo "== lspci -nnk =="
	if lspci -nnk 2>/dev/null; then
		:
	else
		lspci 2>/dev/null || echo "lspci missing"
	fi
	echo
	echo "== lsusb =="
	lsusb 2>/dev/null || echo "lsusb missing"
	echo
	echo "== block =="
	lsblk 2>/dev/null || true
	for b in /sys/class/block/*; do
		[ -e "$b" ] || continue
		name=$(basename "$b")
		size=$(cat "$b/size" 2>/dev/null || echo "?")
		echo "block $name size_sectors=$size"
	done
	echo
	echo "== nic =="
	for n in /sys/class/net/*; do
		[ -d "$n" ] || continue
		name=$(basename "$n")
		drv=""
		if [ -L "$n/device/driver" ]; then
			drv=$(basename "$(readlink "$n/device/driver")")
		fi
		echo "nic $name driver=${drv:-none}"
	done
	echo
	echo "== dmesg firmware/microcode/error =="
	dmesg 2>/dev/null | grep -Ei 'firmware|microcode|error' | head -n 200 || true
} >"$out" 2>/dev/null || true

echo "hwreport: wrote $out"
exit 0
