#!/usr/bin/env bash
# Script to run Kanso OS inside QEMU with sys_compat test module support
# License: Public Domain / CC0 1.0 Universal

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BASE_DIR="$(dirname "$SCRIPT_DIR")"
DOWNLOAD_DIR="${BASE_DIR}/downloads"
ISO_IMAGE="${DOWNLOAD_DIR}/kanso-r1beta5-x86_64-anyboot.iso"
# Default boot disk is the Kanso overlay. kanso_qemu_disk.qcow2 is the
# pre-Kanso snapshot and the backing file of that overlay. Do not delete it.
# DISK_IMAGE still overrides the boot disk.
DISK_IMAGE="${DISK_IMAGE:-${BASE_DIR}/kanso_qemu_disk.kanso.qcow2}"

RAM_SIZE="${RAM_SIZE:-3072M}"
CPU_CORES="${CPU_CORES:-4}"

echo "=================================================================="
echo " Launching QEMU for Kanso OS"
echo " Memory: ${RAM_SIZE} | Cores: ${CPU_CORES}"
echo "=================================================================="

if [ ! -f "${DISK_IMAGE}" ]; then
    echo "Creating QCow2 virtual disk drive (3GB)..."
    qemu-img create -f qcow2 "${DISK_IMAGE}" 3G
fi

ACCEL_FLAGS=""
if [ -e /dev/kvm ] && [ -w /dev/kvm ]; then
    echo "[+] KVM hardware acceleration detected and enabled."
    # x86-64 baseline. sse and sse2 stay on even if a host filter drops them.
    # misalignsse is this AMD CPU's bit for unaligned SSE moves.
    ACCEL_FLAGS="-enable-kvm -cpu host,sse=on,sse2=on,misalignsse=on"
else
    echo "[!] KVM not accessible. Falling back to TCG."
    # pgmem/relmem/packager/js Hash.Set executes crc32 (SSE4.2).
    # qemu64+SSE2 raises #UD there and debug_server Kill Thread's the
    # tool, which the desk reports as "not registered".
    echo "[!] TCG CPU is qemu64 with SSE4.2 (crc32)."
    ACCEL_FLAGS="-cpu qemu64,sse=on,sse2=on,sse4.1=on,sse4.2=on"
fi

PAYLOAD_DIR="${BASE_DIR}/payload"
mkdir -p "${PAYLOAD_DIR}/tests"
mkdir -p "${PAYLOAD_DIR}/sys_compat"

if [ -f "${BASE_DIR}/tests/hello_linux" ]; then
    echo "[+] Copying test binaries to virtual FAT payload directory..."
    cp -f "${BASE_DIR}/tests/"* "${PAYLOAD_DIR}/tests/" 2>/dev/null || true
    cp -f "${BASE_DIR}/src/"* "${PAYLOAD_DIR}/sys_compat/" 2>/dev/null || true
fi

DISPLAY_FLAGS=""
if [ -z "${DISPLAY:-}" ]; then
    echo "[!] No X11 DISPLAY detected. Running QEMU in headless VNC mode (127.0.0.1:5900)..."
    DISPLAY_FLAGS="-display vnc=127.0.0.1:0"
else
    DISPLAY_FLAGS="-vga std"
fi

# Host mixer (Pulse/PipeWire). Guest Kanso talks to its own media_server;
# this AC97 is just the emulated card that reaches the host speakers.
AUDIO_FLAGS=""
if [ "${KANSO_QEMU_AUDIO:-1}" != "0" ]; then
    PA_SOCK="${PULSE_SERVER:-}"
    if [ -z "${PA_SOCK}" ] && [ -S "${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/pulse/native" ]; then
        PA_SOCK="unix:${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/pulse/native"
    fi
    if [ -n "${PA_SOCK}" ]; then
        AUDIO_FLAGS="-audiodev pa,id=snd0,server=${PA_SOCK} -device AC97,audiodev=snd0"
        echo "[+] Host audio: Pulse AC97 -> ${PA_SOCK}"
    else
        AUDIO_FLAGS="-audiodev pa,id=snd0 -device AC97,audiodev=snd0"
        echo "[+] Host audio: Pulse AC97 (default server)"
    fi
fi

QEMU_CMD="qemu-system-x86_64 \
    ${ACCEL_FLAGS} \
    ${DISPLAY_FLAGS} \
    ${AUDIO_FLAGS} \
    -m ${RAM_SIZE} \
    -smp ${CPU_CORES} \
    -monitor unix:${BASE_DIR}/qemu_monitor.sock,server,nowait \
    -qmp unix:${BASE_DIR}/qemu_qmp.sock,server,nowait \
    -usb -device usb-tablet \
    -device e1000,netdev=net0 \
    -netdev user,id=net0,hostfwd=tcp::2222-:22,hostfwd=tcp::8080-:80 \
    -drive file=${DISK_IMAGE},format=qcow2,if=ide \
    -drive file=fat:rw:${PAYLOAD_DIR},format=raw \
    -serial file:${BASE_DIR}/kanso_serial.log \
    -boot order=c,menu=off"

echo "Booting directly from installed Kanso hard drive (${DISK_IMAGE})..."

echo "Executing command:"
echo "${QEMU_CMD}"
echo "------------------------------------------------------------------"

exec ${QEMU_CMD}
