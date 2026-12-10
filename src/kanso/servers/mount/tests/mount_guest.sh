#!/bin/sh
# Guest checks for mount_server. Runs QEMU. Does not mount on the host.
#
# usage: mount_guest.sh
#   SSH port 2253, monitor /tmp/kanso-mount-monitor.sock,
#   QMP /tmp/kanso-mount-qmp.sock. Never 2223 or the shared monitor.
#
# Images are built under /tmp/kanso-mount-guest from regular files
# (parted + mkfs + dd). The rootfs is a private copy.
set -e

ROOT=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)
D=/tmp/kanso-mount-guest
PORT=2253
MON=/tmp/kanso-mount-monitor.sock
QMP=/tmp/kanso-mount-qmp.sock
OUT=$D/out
mkdir -p "$OUT"

if [ "$PORT" = 2223 ] || [ "$MON" = /tmp/kanso-qemu-monitor.sock ]; then
	echo "refusing the shared guest" >&2
	exit 2
fi

SSH="ssh -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null \
	-o LogLevel=ERROR -o ConnectTimeout=5 -p $PORT root@127.0.0.1"

make_disks() {
	mkdir -p "$D"
	dd if=/dev/zero of="$D/data.img" bs=1M count=48 status=none
	parted -s --align=none "$D/data.img" mklabel msdos
	parted -s --align=none "$D/data.img" unit s mkpart primary 2048 43007
	parted -s --align=none "$D/data.img" unit s mkpart primary 43008 83967
	dd if=/dev/zero of="$D/ext.img" bs=1M count=20 status=none
	mkfs.ext4 -q -L EXTDATA -F "$D/ext.img"
	dd if=/dev/zero of="$D/fat.img" bs=1024 count=20480 status=none
	mkfs.vfat -F 16 -n VATDATA "$D/fat.img"
	dd if="$D/ext.img" of="$D/data.img" bs=512 seek=2048 conv=notrunc status=none
	dd if="$D/fat.img" of="$D/data.img" bs=512 seek=43008 conv=notrunc status=none
	dd if=/dev/zero of="$D/usb.img" bs=1M count=16 status=none
	mkfs.vfat -F 16 -n USBDATA "$D/usb.img"
	# A primary volume descriptor, path tables, and a root directory.
	# The host fixture is only large enough for libblkid.
	/usr/bin/python3 "$ROOT/src/kanso/servers/mount/tests/make_iso.py" "$D/cd.iso"
}

seed_rootfs() {
	src=${KANSO_BR_OUT:-$HOME/kanso-br}/images/rootfs.ext2
	[ -f "$src" ] || src=${KANSO_BR_OUT:-$HOME/kanso-br}/images/rootfs.ext4
	cp --reflink=auto "$src" "$D/rootfs.ext2"
	seed=$D/mount_server.settings
	"$ROOT/build/src/kanso/servers/mount/tests/mount_settings_seed" "$seed"
	# debugfs writes into the private copy. It does not mount it.
	debugfs -w "$D/rootfs.ext2" <<EOF
mkdir /root/.config
mkdir /root/.config/kanso
write $seed /root/.config/kanso/mount_server
EOF
}

boot() {
	rm -f "$MON" "$QMP"
	"$ROOT/config/buildroot/board/kanso/qemu-x86_64/run-qemu.sh" \
		--headless --tablet --usb \
		--ssh-port "$PORT" \
		--monitor "$MON" \
		--qmp "$QMP" \
		--rootfs "$D/rootfs.ext2" \
		--extra-drive "$D/data.img" \
		--cdrom "$D/cd.iso" \
		>"$OUT/qemu.log" 2>&1 &
	echo $! >"$D/qemu.pid"
	echo "qemu pid $(cat "$D/qemu.pid")"
}

case "${1:-prepare}" in
	prepare)
		make_disks
		seed_rootfs
		echo "prepared $D"
		;;
	boot)
		boot
		;;
	*)
		echo "usage: $0 prepare|boot" >&2
		exit 2
		;;
esac
