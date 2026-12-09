#!/bin/sh
# Boot the Renku dev image in QEMU.
#
# usage: run-qemu.sh [--headless] [--tablet] [--usb]
#                    [--ssh-port N] [--monitor SOCK] [--qmp SOCK]
#                    [--rootfs FILE] [--extra-drive FILE] [--cdrom FILE]
#                    [--cpu NAME] [--tcg] [--memory SIZE] [--smp N]
#                    [images_dir]
#   images_dir     default: $RENKU_BR_OUT/images or ~/renku-br/images
#   --headless     no window; use serial + SSH (tests only)
#   --tablet       absolute pointer (usb-tablet) instead of a relative virtio mouse
#   --usb          qemu-xhci,id=xhci so a test can device_add usb-storage
#   --ssh-port N   hostfwd SSH port (default 2223)
#   --monitor SOCK headless monitor socket
#                  (default /tmp/renku-qemu-monitor.sock)
#   --qmp SOCK     extra QMP socket. Omitted unless this flag is set.
#   --rootfs FILE  root disk instead of images/rootfs.ext4
#   --extra-drive  another virtio raw disk. Repeatable. Not added by default.
#   --cdrom FILE   ide-cd. Not added by default.
#
# With none of the test-disk flags, the command line is the shared guest:
# root on vda, SSH on 2223, and the headless monitor at the path above.
#                    [--audio WAV]  (--port N is an alias of --ssh-port)
#   --audio WAV    exclusive ALSA capture to this wav. Adds intel-hda and
#                  hda-duplex with a wav audiodev. Omitted, the machine has
#                  no sound device and the host mixer is left alone.
#   --cpu NAME     QEMU -cpu model. With KVM this is passed through.
#   --tcg          software emulation, no KVM. Required for a CPU the
#                  host cannot virtualize (the Phenom model needs SSE4a,
#                  which this host's KVM CPU does not have).
#   --memory SIZE  -m argument (default 2G)
#   --smp N        -smp argument (default 4)
# With none of --cpu, --tcg, --memory, or --smp, the command line matches
# the shared guest: KVM and -cpu host when /dev/kvm is writable, 2G, 4 cpus.
#
# Serial console: this terminal (Ctrl-A X quits QEMU).
# Graphics: the guest always has a bochs VGA, so /dev/fb0 exists.
#   With a window, tty1 is that VGA. Headless keeps the device and a
#   monitor socket (screendump).
# SSH: ssh -p 2223 root@127.0.0.1   (2222 belonged to the old Haiku guest)
#
# PID 1 is /sbin/init (the AOS Init fork). There is no init= on the append
# line below, so the kernel uses that default. To skip it and get a shell
# instead, add init=/bin/sh to -append. /bin/sh is BusyBox. Do not set
# CONFIG_CMDLINE_OVERRIDE; that would make the escape hatch impossible.
set -e

HEADLESS=0
TABLET=0
USB=0
SSH_PORT=2223
MONITOR=/tmp/renku-qemu-monitor.sock
QMP=""
ROOTFS=""
EXTRA_DRIVES=""
CDROM=""
IMAGES=""
AUDIO=""
TCG=0
CPU=""
MEM=2G
SMP=4
while [ $# -gt 0 ]; do
	case "$1" in
		--headless) HEADLESS=1 ;;
		--tablet) TABLET=1 ;;
		--usb) USB=1 ;;
		--ssh-port) SSH_PORT=$2; shift ;;
		--monitor) MONITOR=$2; shift ;;
		--qmp) QMP=$2; shift ;;
		--rootfs) ROOTFS=$2; shift ;;
		--extra-drive) EXTRA_DRIVES="$EXTRA_DRIVES -drive file=$2,format=raw,if=virtio"; shift ;;
		--cdrom) CDROM=$2; shift ;;
		--port) SSH_PORT=$2; shift ;;
		--audio) AUDIO=$2; shift ;;
		--cpu) CPU=$2; shift ;;
		--tcg) TCG=1 ;;
		--memory) MEM=$2; shift ;;
		--smp) SMP=$2; shift ;;
		*) IMAGES=$1 ;;
	esac
	shift
done
[ -n "$IMAGES" ] || IMAGES="${RENKU_BR_OUT:-$HOME/renku-br}/images"

KERNEL="$IMAGES/bzImage"
[ -n "$ROOTFS" ] || ROOTFS="$IMAGES/rootfs.ext4"
for f in "$KERNEL" "$ROOTFS"; do
	[ -f "$f" ] || { echo "missing $f; build first: scripts/renku-buildroot.sh" >&2; exit 1; }
done

# Default (no --cpu, no --tcg) stays exactly the shared-guest line.
if [ "$TCG" -eq 1 ]; then
	ACCEL="-cpu ${CPU:-qemu64}"
elif [ -n "$CPU" ] && [ -w /dev/kvm ]; then
	ACCEL="-enable-kvm -cpu $CPU"
elif [ -w /dev/kvm ]; then
	ACCEL="-enable-kvm -cpu host"
elif [ -n "$CPU" ]; then
	ACCEL="-cpu $CPU"
else
	ACCEL=""
fi

if [ "$HEADLESS" -eq 1 ]; then
	# No host window. The VGA stays so app_server can take /dev/fb0,
	# and the monitor socket is how a test takes a screendump.
	DISPLAY_OPTS="-display none -device VGA,vgamem_mb=32 -monitor unix:${MONITOR},server,nowait"
else
	DISPLAY_OPTS="-device VGA,vgamem_mb=32 -display gtk"
fi

# --tablet alone stays the shared-guest pointer. --usb adds a named
# controller. Both together share that one controller.
if [ "$TABLET" -eq 1 ] && [ "$USB" -eq 1 ]; then
	POINTER="-device qemu-xhci,id=xhci -device usb-tablet"
elif [ "$TABLET" -eq 1 ]; then
	POINTER="-device qemu-xhci -device usb-tablet"
elif [ "$USB" -eq 1 ]; then
	POINTER="-device qemu-xhci,id=xhci -device virtio-mouse-pci"
else
	POINTER="-device virtio-mouse-pci"
fi

CD_OPTS=""
if [ -n "$CDROM" ]; then
	CD_OPTS="-drive file=$CDROM,media=cdrom,if=none,id=cd0 -device ide-cd,drive=cd0,id=cd0"
fi
QMP_OPTS=""
if [ -n "$QMP" ]; then
	QMP_OPTS="-qmp unix:${QMP},server,nowait"
fi
AUDIO_OPTS=""
if [ -n "$AUDIO" ]; then
	# 48 kHz stereo s16 matches the period media_tone writes. The wav
	# header is patched when QEMU exits.
	AUDIO_OPTS="-audiodev wav,id=snd0,path=${AUDIO},out.frequency=48000,out.channels=2,out.format=s16 -device intel-hda,id=hda0 -device hda-duplex,bus=hda0.0,audiodev=snd0"
fi

# shellcheck disable=SC2086
exec qemu-system-x86_64 $ACCEL \
	-m "$MEM" -smp "$SMP" \
	-kernel "$KERNEL" \
	-drive file="$ROOTFS",format=raw,if=virtio \
	$EXTRA_DRIVES \
	-append "root=/dev/vda rw console=tty0 console=ttyS0" \
	$DISPLAY_OPTS \
	-device virtio-keyboard-pci $POINTER \
	$CD_OPTS \
	$AUDIO_OPTS \
	-nic user,model=virtio-net-pci,hostfwd=tcp:127.0.0.1:${SSH_PORT}-:22 \
	-serial mon:stdio \
	$QMP_OPTS
