#!/bin/sh
# Boot the Renku dev image in QEMU.
#
# usage: run-qemu.sh [--headless] [--tablet] [images_dir]
#   images_dir   default: $RENKU_BR_OUT/images or ~/renku-br/images
#   --headless   no window; use serial + SSH (tests only)
#   --tablet     absolute pointer (usb-tablet) instead of a relative virtio mouse
#
# Serial console: this terminal (Ctrl-A X quits QEMU).
# Graphics: the guest always has a bochs VGA, so /dev/fb0 exists.
#   With a window, tty1 is that VGA. Headless keeps the device and a
#   monitor socket at /tmp/renku-qemu-monitor.sock (screendump).
# SSH: ssh -p 2223 root@127.0.0.1   (2222 belonged to the old Haiku guest)
#
# PID 1 is /sbin/init (the AOS Init fork). There is no init= on the append
# line below, so the kernel uses that default. To skip it and get a shell
# instead, add init=/bin/sh to -append. /bin/sh is BusyBox. Do not set
# CONFIG_CMDLINE_OVERRIDE; that would make the escape hatch impossible.
set -e

HEADLESS=0
TABLET=0
IMAGES=""
for a in "$@"; do
	case "$a" in
		--headless) HEADLESS=1 ;;
		--tablet) TABLET=1 ;;
		*) IMAGES=$a ;;
	esac
done
[ -n "$IMAGES" ] || IMAGES="${RENKU_BR_OUT:-$HOME/renku-br}/images"

KERNEL="$IMAGES/bzImage"
ROOTFS="$IMAGES/rootfs.ext4"
for f in "$KERNEL" "$ROOTFS"; do
	[ -f "$f" ] || { echo "missing $f; build first: scripts/renku-buildroot.sh" >&2; exit 1; }
done

ACCEL=""
[ -w /dev/kvm ] && ACCEL="-enable-kvm -cpu host"

if [ "$HEADLESS" -eq 1 ]; then
	# No host window. The VGA stays so app_server can take /dev/fb0,
	# and the monitor socket is how a test takes a screendump.
	DISPLAY_OPTS="-display none -device VGA,vgamem_mb=32 -monitor unix:/tmp/renku-qemu-monitor.sock,server,nowait"
else
	DISPLAY_OPTS="-device VGA,vgamem_mb=32 -display gtk"
fi

if [ "$TABLET" -eq 1 ]; then
	POINTER="-device qemu-xhci -device usb-tablet"
else
	POINTER="-device virtio-mouse-pci"
fi

# shellcheck disable=SC2086
exec qemu-system-x86_64 $ACCEL \
	-m 2G -smp 4 \
	-kernel "$KERNEL" \
	-drive file="$ROOTFS",format=raw,if=virtio \
	-append "root=/dev/vda rw console=tty0 console=ttyS0" \
	$DISPLAY_OPTS \
	-device virtio-keyboard-pci $POINTER \
	-nic user,model=virtio-net-pci,hostfwd=tcp:127.0.0.1:2223-:22 \
	-serial mon:stdio
