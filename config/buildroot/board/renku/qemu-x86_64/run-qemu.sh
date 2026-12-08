#!/bin/sh
# Boot the Renku dev image in QEMU.
#
# usage: run-qemu.sh [--headless] [--tablet] [--port N] [--monitor PATH]
#                    [--audio WAV] [images_dir]
#   images_dir   default: $RENKU_BR_OUT/images or ~/renku-br/images
#   --headless   no window; use serial + SSH (tests only)
#   --tablet     absolute pointer (usb-tablet) instead of a relative virtio mouse
#   --port       host SSH port (default 2223)
#   --monitor    headless monitor socket (default /tmp/renku-qemu-monitor.sock)
#   --audio      exclusive ALSA capture to this wav. Adds intel-hda and
#                hda-duplex with a wav audiodev. Omitted, the machine has
#                no sound device and the host mixer is left alone.
#
# Serial console: this terminal (Ctrl-A X quits QEMU).
# Graphics: the guest always has a bochs VGA, so /dev/fb0 exists.
#   With a window, tty1 is that VGA. Headless keeps the device and a
#   monitor socket (default /tmp/renku-qemu-monitor.sock) for screendump.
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
PORT=2223
MONITOR=/tmp/renku-qemu-monitor.sock
AUDIO=""
while [ $# -gt 0 ]; do
	case "$1" in
		--headless) HEADLESS=1 ;;
		--tablet) TABLET=1 ;;
		--port) PORT=$2; shift ;;
		--monitor) MONITOR=$2; shift ;;
		--audio) AUDIO=$2; shift ;;
		*) IMAGES=$1 ;;
	esac
	shift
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
	DISPLAY_OPTS="-display none -device VGA,vgamem_mb=32 -monitor unix:${MONITOR},server,nowait"
else
	DISPLAY_OPTS="-device VGA,vgamem_mb=32 -display gtk"
fi

if [ "$TABLET" -eq 1 ]; then
	POINTER="-device qemu-xhci -device usb-tablet"
else
	POINTER="-device virtio-mouse-pci"
fi

AUDIO_OPTS=""
if [ -n "$AUDIO" ]; then
	# 48 kHz stereo s16 matches the period media_tone writes. The wav
	# header is patched when QEMU exits.
	AUDIO_OPTS="-audiodev wav,id=snd0,path=${AUDIO},out.frequency=48000,out.channels=2,out.format=s16 -device intel-hda,id=hda0 -device hda-duplex,bus=hda0.0,audiodev=snd0"
fi

# shellcheck disable=SC2086
exec qemu-system-x86_64 $ACCEL \
	-m 2G -smp 4 \
	-kernel "$KERNEL" \
	-drive file="$ROOTFS",format=raw,if=virtio \
	-append "root=/dev/vda rw console=tty0 console=ttyS0" \
	$DISPLAY_OPTS \
	-device virtio-keyboard-pci $POINTER \
	$AUDIO_OPTS \
	-nic user,model=virtio-net-pci,hostfwd=tcp:127.0.0.1:${PORT}-:22 \
	-serial mon:stdio
