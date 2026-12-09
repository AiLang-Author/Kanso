#!/bin/sh
# Boot renku-usb.img the way the PC will, in this lane's QEMU only.
# No -kernel, no virtio, no host block device. Scratch copies are files
# under /tmp and are removed before the script exits.
#
# Not a ctest: a full matrix is too long for the unit-test run.
set -u

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
IMAGES=${RENKU_BR_OUT:-$HOME/renku-br}/images
RUN=$ROOT/config/buildroot/board/renku/qemu-x86_64/run-qemu.sh
IMG=$IMAGES/renku-usb.img
PUB=${RENKU_SSH_PUBKEY:-$HOME/.ssh/id_ed25519.pub}
KEY=${PUB%.pub}
FAIL=0

[ -f "$IMG" ] || { echo "missing $IMG" >&2; exit 1; }
[ -b "$IMG" ] && { echo "refusing block device $IMG" >&2; exit 1; }
[ -f "$PUB" ] || { echo "missing SSH public key file" >&2; exit 1; }
[ -f "$KEY" ] || { echo "missing SSH private key for $PUB" >&2; exit 1; }

say() { printf '%s\n' "$*"; }

port_free() {
	! ss -ltn | grep -q ":$1 "
}

pick_port() {
	p=$1
	while ! port_free "$p"; do
		p=$((p + 1))
	done
	printf '%s\n' "$p"
}

QEMU_PID=""
cleanup_qemu() {
	if [ -n "$QEMU_PID" ] && kill -0 "$QEMU_PID" 2>/dev/null; then
		kill "$QEMU_PID" 2>/dev/null || true
		wait "$QEMU_PID" 2>/dev/null || true
	fi
	QEMU_PID=""
}
trap cleanup_qemu EXIT

ssh_cmd() {
	port=$1
	shift
	ssh -i "$KEY" -p "$port" \
		-o BatchMode=yes \
		-o PreferredAuthentications=publickey \
		-o StrictHostKeyChecking=accept-new \
		-o UserKnownHostsFile="/tmp/renku-hw-known-$port" \
		-o ConnectTimeout=5 \
		-o LogLevel=ERROR \
		root@127.0.0.1 "$@"
}

wait_ssh() {
	port=$1
	# A rebuilt image generates a new dropbear host key. accept-new
	# refuses a key that is already on file, so each boot starts clean.
	rm -f "/tmp/renku-hw-known-$port"
	i=0
	while [ "$i" -lt 150 ]; do
		if ssh_cmd "$port" 'echo HW_UP' >/dev/null 2>&1; then
			return 0
		fi
		i=$((i + 1))
		sleep 2
	done
	return 1
}

poll_ssh() {
	port=$1
	remote=$2
	tries=$3
	i=0
	while [ "$i" -lt "$tries" ]; do
		if ssh_cmd "$port" "$remote" >/dev/null 2>&1; then
			return 0
		fi
		i=$((i + 1))
		sleep 2
	done
	return 1
}

screendump() {
	mon=$1
	ppm=$2
	python3 - "$mon" "$ppm" <<'PY'
import socket, sys, time
mon, ppm = sys.argv[1], sys.argv[2]
s = socket.socket(socket.AF_UNIX)
s.connect(mon)
time.sleep(0.3)
s.recv(4096)
s.sendall(("screendump %s\n" % ppm).encode())
time.sleep(3)
s.close()
PY
}

# boot_case NAME firmware bus nic
boot_case() {
	name=$1
	fw=$2
	bus=$3
	nic=$4
	port=$(pick_port 2272)
	mon=/tmp/renku-hw-$port.sock
	log=/tmp/renku-hw-$port.log
	ppm=/tmp/renku-hw-$port.ppm
	: >"$log"
	say "BOOT $name firmware=$fw bus=$bus nic=$nic port=$port"
	cpu_arg=""
	if [ "$fw" = "bios" ] && [ "$bus" = "ahci" ]; then
		# The Phenom II has no SSSE3 or SSE4.2. This one boot uses that CPU.
		cpu_arg="--cpu phenom"
	fi
	# shellcheck disable=SC2086
	"$RUN" --pc --firmware "$fw" --bus "$bus" --nic "$nic" \
		--port "$port" --monitor "$mon" --serial-log "$log" \
		$cpu_arg \
		"$IMAGES" &
	QEMU_PID=$!
	if ! wait_ssh "$port"; then
		say "FAIL $name: no SSH"
		tail -n 40 "$log" || true
		FAIL=1
		cleanup_qemu
		return
	fi
	if ! ssh_cmd "$port" 'echo HW_KEY_OK' | grep -q HW_KEY_OK; then
		say "FAIL $name: key login"
		FAIL=1
	fi
	# Password auth must not be offered. Do not send a password.
	if ssh -v -i "$KEY" -p "$port" \
		-o BatchMode=yes \
		-o PreferredAuthentications=password \
		-o PubkeyAuthentication=no \
		-o NumberOfPasswordPrompts=0 \
		-o StrictHostKeyChecking=accept-new \
		-o UserKnownHostsFile="/tmp/renku-hw-known-$port" \
		-o ConnectTimeout=5 \
		root@127.0.0.1 'echo NO' 2>"/tmp/renku-hw-pw-$port" ; then
		say "FAIL $name: password login succeeded"
		FAIL=1
	elif ! grep -q publickey "/tmp/renku-hw-pw-$port"; then
		say "FAIL $name: server did not limit auth to publickey"
		FAIL=1
	fi
	if ! poll_ssh "$port" 'ip -4 -o addr show | grep -v " lo " | grep -q "inet "' 30; then
		say "FAIL $name: no DHCP address"
		FAIL=1
	fi
	if ! poll_ssh "$port" 'grep -q "[0-9]" /etc/issue' 40; then
		say "FAIL $name: /etc/issue has no address"
		FAIL=1
	fi
	if ! poll_ssh "$port" 'pidof app_server' 30; then
		say "FAIL $name: app_server not running"
		FAIL=1
	fi
	sleep 3
	if screendump "$mon" "$ppm" && [ -s "$ppm" ] && head -c 2 "$ppm" | grep -q P6; then
		say "OK   $name desktop screendump"
	else
		say "FAIL $name: screendump"
		FAIL=1
	fi
	# Sample the hardware report. This guest is QEMU, not the PC.
	ssh_cmd "$port" 'echo QEMU > /tmp/hw-mark; head -n 5 /var/log/renku-hw.txt' \
		>"/tmp/renku-hw-report-$name.txt" || true
	ssh_cmd "$port" 'sync' || true
	cleanup_qemu
	rm -f "$ppm" "/tmp/renku-hw-vars-$port.fd" "$mon"
	say "DONE $name"
}

boot_case uefi-usb uefi usb e1000e
boot_case bios-usb bios usb e1000e
boot_case uefi-ahci uefi ahci igb
boot_case bios-ahci bios ahci e1000e
boot_case uefi-nvme uefi nvme e1000e
boot_case bios-nvme bios nvme igb

# First-boot grow on a larger file, then a second boot that does not grow.
GROW=/tmp/renku-hw-grow.img
size1=""
rm -f "$GROW"
cp -L "$IMG" "$GROW"
truncate -s 4G "$GROW"
port=$(pick_port 2272)
mon=/tmp/renku-hw-$port.sock
log=/tmp/renku-hw-$port.log
say "BOOT grow-1 port=$port"
# The image under test is the copy, not the published image. Boot it
# by pointing images at a directory that contains renku-usb.img as a link.
GDIR=/tmp/renku-hw-gdir
rm -rf "$GDIR"
mkdir -p "$GDIR"
ln -s "$GROW" "$GDIR/renku-usb.img"
"$RUN" --pc --firmware uefi --bus ahci --nic e1000e \
	--port "$port" --monitor "$mon" --serial-log "$log" \
	"$GDIR" &
QEMU_PID=$!
if wait_ssh "$port"; then
	stamp=$(ssh_cmd "$port" 'cat /var/lib/renku/grow-root.done' || true)
	size1=$(ssh_cmd "$port" 'p=$(findmnt -n -o SOURCE /); p=${p##*/}; cat /sys/class/block/$p/size' || true)
	say "grow-1 stamp=$stamp size=$size1"
	case $stamp in
		grew|nothing) ;;
		*) say "FAIL grow-1 stamp"; FAIL=1 ;;
	esac
	ssh_cmd "$port" sync || true
else
	say "FAIL grow-1 ssh"
	FAIL=1
fi
cleanup_qemu

: >"$log"
"$RUN" --pc --firmware uefi --bus ahci --nic e1000e \
	--port "$port" --monitor "$mon" --serial-log "$log" \
	"$GDIR" &
QEMU_PID=$!
if wait_ssh "$port"; then
	if ! ssh_cmd "$port" 'grep -q "already done" /var/log/renku-grow.txt'; then
		say "FAIL grow-2 did not record already done"
		FAIL=1
	fi
	size2=$(ssh_cmd "$port" 'p=$(findmnt -n -o SOURCE /); p=${p##*/}; cat /sys/class/block/$p/size' || true)
	if [ -n "$size1" ] && [ "$size1" != "$size2" ]; then
		say "FAIL grow-2 size changed $size1 -> $size2"
		FAIL=1
	else
		say "OK   grow-2 size=$size2"
	fi
	ssh_cmd "$port" sync || true
else
	say "FAIL grow-2 ssh"
	FAIL=1
fi
cleanup_qemu
rm -rf "$GDIR" "$GROW" "/tmp/renku-hw-vars-$port.fd"

# Install onto a second scratch disk, then boot that disk alone.
DEST=/tmp/renku-hw-dest.img
rm -f "$DEST"
truncate -s 4G "$DEST"
port=$(pick_port 2272)
mon=/tmp/renku-hw-$port.sock
log=/tmp/renku-hw-$port.log
say "BOOT install-from-usb port=$port"
VARS=/tmp/renku-hw-install-vars.fd
rm -f "$VARS"
"$RUN" --pc --firmware uefi --bus ahci --nic e1000e \
	--port "$port" --monitor "$mon" --serial-log "$log" \
	--vars "$VARS" \
	--extra-disk "$DEST" "$IMAGES" &
QEMU_PID=$!
if wait_ssh "$port"; then
	if ! ssh_cmd "$port" 'RENKU_INSTALL_CONFIRM=/dev/sdb renku-install --apply /dev/sdb'; then
		say "FAIL renku-install"
		FAIL=1
	else
		say "OK   renku-install"
	fi
	ssh_cmd "$port" sync || true
else
	say "FAIL install ssh"
	FAIL=1
fi
cleanup_qemu

DDIR=/tmp/renku-hw-ddir
rm -rf "$DDIR"
mkdir -p "$DDIR"
ln -s "$DEST" "$DDIR/renku-usb.img"
port=$(pick_port 2272)
mon=/tmp/renku-hw-$port.sock
log=/tmp/renku-hw-$port.log
say "BOOT installed-disk port=$port"
"$RUN" --pc --firmware uefi --bus ahci --nic e1000e \
	--port "$port" --monitor "$mon" --serial-log "$log" \
	--vars "$VARS" --vars-keep \
	"$DDIR" &
QEMU_PID=$!
if wait_ssh "$port"; then
	kind=$(ssh_cmd "$port" 'cat /etc/renku/image-kind' || true)
	if [ "$kind" != "installed" ]; then
		say "FAIL installed image-kind=$kind"
		FAIL=1
	else
		say "OK   installed disk"
	fi
	ssh_cmd "$port" sync || true
else
	say "FAIL installed disk ssh"
	tail -n 30 "$log" || true
	FAIL=1
fi
cleanup_qemu
rm -rf "$DDIR" "$DEST" "$VARS" "/tmp/renku-hw-vars-$port.fd"

if [ "$FAIL" -ne 0 ]; then
	say "renku-hw-qemu: FAILED"
	exit 1
fi
say "renku-hw-qemu: passed"
exit 0
