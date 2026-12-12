#!/bin/sh
# Record a Kanso QEMU boot from power-on through the splash, the login,
# and into the desktop. Host-only. QEMU -snapshot leaves the image alone,
# and the recording uses a private screen so nothing covers the desk.
#
# GTK has to draw without GL or the private screen stays black. The grab
# is the guest area under the Machine/View bar, written uncompressed at
# 30 fps, then encoded. The encoder never sees the live grab, so it
# cannot drop a frame.
#
# usage: kanso-boot-video.sh [output.mp4]
#   KANSO_VIDEO_DISK    root image (default /tmp/kanso-boot-gui.ext2)
#   KANSO_VIDEO_KERNEL  bzImage (default ~/kanso-br/images/bzImage)

set -u

OUT=${1:-/home/bob/kanso-boot.mp4}
DISK=${KANSO_VIDEO_DISK:-/tmp/kanso-boot-gui.ext2}
KERNEL=${KANSO_VIDEO_KERNEL:-/home/bob/kanso-br/images/bzImage}
DISP=${KANSO_VIDEO_DISPLAY:-97}
W=1280
H=800
MENU=27
FPS=30
SCREEN_H=$((H + MENU + 8))
RAW=/dev/shm/kanso-boot-video.raw
SERIAL=/tmp/kanso-boot-video-serial.log
MON=/tmp/kanso-boot-video-monitor.sock
FFLOG=/tmp/kanso-boot-video-ffmpeg.log
QLOG=/tmp/kanso-boot-video-qemu.log

die() { echo "kanso-boot-video: $*" >&2; exit 1; }

command -v Xvfb >/dev/null || die "Xvfb is not installed"
command -v ffmpeg >/dev/null || die "ffmpeg is not installed"
command -v qemu-system-x86_64 >/dev/null || die "qemu-system-x86_64 is not installed"
command -v xdotool >/dev/null || die "xdotool is not installed"
[ -f "$DISK" ] || die "missing disk $DISK"
[ -f "$KERNEL" ] || die "missing kernel $KERNEL"
if fuser "$DISK" >/dev/null 2>&1; then
	die "$DISK is in use"
fi

XVFB_PID=""
QEMU_PID=""
FF_PID=""
FOLLOW_PID=""

stop_pid() {
	pid=$1
	[ -n "$pid" ] || return 0
	kill -0 "$pid" 2>/dev/null || return 0
	kill "$pid" 2>/dev/null || true
	i=0
	while [ "$i" -lt 20 ] && kill -0 "$pid" 2>/dev/null; do
		sleep 0.1
		i=$((i + 1))
	done
	kill -9 "$pid" 2>/dev/null || true
}

cleanup() {
	stop_pid "$FOLLOW_PID"
	stop_pid "$FF_PID"
	stop_pid "$QEMU_PID"
	stop_pid "$XVFB_PID"
	rm -f "$MON" "$RAW"
}
trap cleanup EXIT

rm -f "$MON" "$SERIAL" "$RAW" "$FFLOG" "$QLOG"

Xvfb ":$DISP" -screen 0 ${W}x${SCREEN_H}x24 -nolisten tcp >/tmp/kanso-boot-video-xvfb.log 2>&1 &
XVFB_PID=$!
i=0
while [ "$i" -lt 50 ]; do
	if DISPLAY=:$DISP xdotool getdisplaygeometry >/dev/null 2>&1; then
		break
	fi
	sleep 0.1
	i=$((i + 1))
done
DISPLAY=:$DISP xdotool getdisplaygeometry >/dev/null 2>&1 || die "private screen did not come up"

# Guest pixels only. The 27px strip above the grab is the QEMU menu.
ffmpeg -y -hide_banner -loglevel info \
	-f x11grab -framerate "$FPS" -draw_mouse 0 \
	-video_size ${W}x${H} -i ":${DISP}.0+0,${MENU}" \
	-pix_fmt bgra -f rawvideo "$RAW" >"$FFLOG" 2>&1 &
FF_PID=$!
sleep 0.2

DISPLAY=:$DISP XAUTHORITY=${XAUTHORITY:-/home/bob/.Xauthority} GDK_BACKEND=x11 \
qemu-system-x86_64 -enable-kvm -cpu host -m 2G -smp 4 \
	-kernel "$KERNEL" \
	-drive file="$DISK",format=raw,if=virtio,snapshot=on \
	-append "root=/dev/vda rw console=ttyS0,115200 quiet loglevel=0 vt.global_cursor_default=0 vga=0x318" \
	-device VGA,vgamem_mb=32 \
	-display gtk,gl=off,zoom-to-fit=off \
	-device virtio-keyboard-pci \
	-device qemu-xhci,id=xhci -device usb-tablet \
	-nic user,model=virtio-net-pci,hostfwd=tcp:127.0.0.1:2226-:22 \
	-serial file:"$SERIAL" \
	-monitor unix:"$MON",server,nowait \
	>"$QLOG" 2>&1 &
QEMU_PID=$!

(
	export DISPLAY=:$DISP
	while kill -0 "$QEMU_PID" 2>/dev/null; do
		for id in $(xdotool search --pid "$QEMU_PID" 2>/dev/null); do
			geo=$(xdotool getwindowgeometry --shell "$id" 2>/dev/null || true)
			w=$(printf '%s\n' "$geo" | awk -F= '/^WIDTH=/{print $2}')
			[ -n "$w" ] || continue
			[ "$w" -gt 400 ] || continue
			xdotool windowmove "$id" 0 0 >/dev/null 2>&1 || true
		done
		sleep 0.1
	done
) &
FOLLOW_PID=$!

mon() {
	python3 - "$MON" "$1" << 'PY'
import socket, sys
path, cmd = sys.argv[1], sys.argv[2]
s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
s.settimeout(3)
s.connect(path)
buf = b""
while b"(qemu)" not in buf:
    buf += s.recv(4096)
s.sendall((cmd + "\n").encode())
buf = b""
while b"(qemu)" not in buf:
    buf += s.recv(4096)
s.close()
PY
}

wait_serial() {
	needle=$1
	limit=$2
	n=0
	while [ "$n" -lt "$limit" ]; do
		kill -0 "$QEMU_PID" 2>/dev/null || return 1
		if grep -a -q "$needle" "$SERIAL" 2>/dev/null; then
			return 0
		fi
		sleep 0.2
		n=$((n + 1))
	done
	return 1
}

echo "kanso-boot-video: recording"
if wait_serial '\[INIT\] login screen' 400; then
	sleep 4
	mon "sendkey ret" || true
	sleep 0.4
	if ! grep -a -q '\[INIT\] login done' "$SERIAL" 2>/dev/null; then
		mon "sendkey ret" || true
	fi
else
	echo "kanso-boot-video: login did not appear" >&2
fi

if wait_serial '\[INIT\] login done' 100; then
	wait_serial 'kanso-svc PID' 150 || echo "kanso-boot-video: desktop service did not announce" >&2
	sleep 6
else
	echo "kanso-boot-video: login did not finish" >&2
	sleep 2
fi

kill -INT "$FF_PID" 2>/dev/null || true
i=0
while [ "$i" -lt 50 ] && kill -0 "$FF_PID" 2>/dev/null; do
	sleep 0.1
	i=$((i + 1))
done
FF_PID=""
stop_pid "$QEMU_PID"
QEMU_PID=""
stop_pid "$FOLLOW_PID"
FOLLOW_PID=""

frame_bytes=$((W * H * 4))
bytes=$(stat -c %s "$RAW" 2>/dev/null || echo 0)
frames=$((bytes / frame_bytes))
extra=$((bytes % frame_bytes))
if [ "$frames" -lt "$FPS" ]; then
	die "capture is too short ($frames frames)"
fi
if [ "$extra" -ne 0 ]; then
	echo "kanso-boot-video: trimming $extra trailing bytes" >&2
	truncate -s $((frames * frame_bytes)) "$RAW"
fi

ffmpeg -y -hide_banner -loglevel error \
	-f rawvideo -pix_fmt bgra -s ${W}x${H} -r "$FPS" -i "$RAW" \
	-c:v libx264 -preset medium -crf 18 -pix_fmt yuv420p \
	-movflags +faststart \
	"$OUT"

rm -f "$RAW"
RAW=""
dur=$(awk -v f="$frames" -v r="$FPS" 'BEGIN{printf "%.2f", f/r}')
echo "kanso-boot-video: $OUT"
echo "kanso-boot-video: ${frames} frames, ${dur}s, ${FPS} fps, ${W}x${H}"
