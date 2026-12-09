#!/bin/sh
# Coldplug loads every module whose modules.alias pattern matches a device,
# once, including two drivers for one GCN id. A modprobe failure is reported
# and does not fail the program. The kernel fragment and the Mesa defconfig
# stay on the hardware-only set.
set -eu

BIN=${1:?coldplug binary}
ROOT=$(CDPATH= cd "$(dirname "$0")/../../.." && pwd)
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

fail() { echo "FAIL: $*" >&2; exit 1; }

FRAG=$ROOT/config/buildroot/board/renku/qemu-x86_64/linux.fragment
DEF=$ROOT/config/buildroot/configs/renku_qemu_x86_64_defconfig
for line in \
	CONFIG_DRM_AMDGPU=m \
	CONFIG_DRM_AMDGPU_SI=y \
	CONFIG_DRM_AMDGPU_CIK=y \
	CONFIG_DRM_RADEON=m \
	CONFIG_DRM_I915=m \
	CONFIG_DRM_NOUVEAU=m \
	CONFIG_DRM_VIRTIO_GPU=m \
	CONFIG_DRM_BOCHS=m \
	CONFIG_DRM_SIMPLEDRM=y
do
	grep -q "^$line\$" "$FRAG" || fail "fragment missing $line"
done
if grep -q '^CONFIG_DRM_XE=' "$FRAG"; then
	fail "6.6.18 has no Xe driver; do not set CONFIG_DRM_XE"
fi
for line in \
	BR2_PACKAGE_MESA3D_GALLIUM_DRIVER_RADEONSI=y \
	BR2_PACKAGE_MESA3D_GALLIUM_DRIVER_R600=y \
	BR2_PACKAGE_MESA3D_GALLIUM_DRIVER_IRIS=y \
	BR2_PACKAGE_MESA3D_GALLIUM_DRIVER_CROCUS=y \
	BR2_PACKAGE_MESA3D_GALLIUM_DRIVER_NOUVEAU=y \
	BR2_PACKAGE_MESA3D_GALLIUM_DRIVER_VIRGL=y \
	BR2_PACKAGE_LINUX_FIRMWARE_AMDGPU=y \
	BR2_PACKAGE_LINUX_FIRMWARE_RADEON=y \
	BR2_PACKAGE_LINUX_FIRMWARE_I915=y
do
	grep -q "^$line\$" "$DEF" || fail "defconfig missing $line"
done
if grep -q '^BR2_PACKAGE_MESA3D_GALLIUM_DRIVER_SWRAST=y$' "$DEF"; then
	fail "software GL is still in the defconfig"
fi
grep -q 'LINUX_FIRMWARE_DIRS += nvidia' "$ROOT/config/buildroot/external.mk" \
	|| fail "nouveau firmware directory is not added"

SYS=$TMP/sys
mkdir -p "$SYS/bus/pci/devices/0000:01:00.0"
mkdir -p "$SYS/bus/pci/devices/0000:00:02.0"
mkdir -p "$SYS/bus/pci/devices/0000:00:03.0"
mkdir -p "$SYS/bus/pci/devices/0000:03:00.0"
mkdir -p "$SYS/bus/usb/devices/1-1"
mkdir -p "$SYS/bus/acpi"
mkdir -p "$SYS/bus/platform/devices/x"
printf '%s\n' 'pci:v00001002d000067B0sv00001458sd0000228Bbc03sc00i00' \
	> "$SYS/bus/pci/devices/0000:01:00.0/modalias"
printf '%s\n' 'pci:v00008086d0000591Dsv00000000sd00000000bc03sc00i00' \
	> "$SYS/bus/pci/devices/0000:00:02.0/modalias"
printf '%s\n' 'pci:v00008086d0000591Dsv00000000sd00000000bc03sc00i00' \
	> "$SYS/bus/pci/devices/0000:00:03.0/modalias"
printf '%s\n' 'pci:v00001AF4d00001000sv00000000sd00000000bc02sc00i00' \
	> "$SYS/bus/pci/devices/0000:03:00.0/modalias"
printf '%s\n' 'usb:v046DpC52Bd0001dc00dsc00dp00ic03isc01ip02in00' \
	> "$SYS/bus/usb/devices/1-1/modalias"
printf '%s\n' 'char:broken' > "$SYS/bus/platform/devices/x/modalias"
printf '%s\n' '' > "$SYS/bus/pci/devices/0000:01:00.0/empty"
mkdir -p "$SYS/bus/pci/devices/0000:04:00.0"
: > "$SYS/bus/pci/devices/0000:04:00.0/modalias"

cat > "$TMP/modules.alias" <<'EOF'
# comment
alias pci:v00001002d000067B0sv*sd*bc*sc*i* amdgpu
alias pci:v00001002d000067B0sv*sd*bc*sc*i* radeon
alias pci:v00008086d0000591Dsv*sd*bc*sc*i* i915
alias pci:v00001AF4d00001050sv*sd*bc*sc*i* virtio-gpu
alias usb:v046DpC52B* usbhid
alias char:broken brokenmod
alias not-three-fields
EOF

cat > "$TMP/modprobe" <<'EOF'
#!/bin/sh
printf '%s\n' "$1" >> "$RENKU_MODPROBE_LOG"
if [ "$1" = "brokenmod" ]; then
	exit 1
fi
exit 0
EOF
chmod +x "$TMP/modprobe"

LOG=$TMP/log
: > "$LOG"
set +e
RENKU_SYSFS=$SYS \
RENKU_MODULES_ALIAS=$TMP/modules.alias \
RENKU_MODPROBE=$TMP/modprobe \
RENKU_MODPROBE_LOG=$LOG \
	"$BIN" > "$TMP/out" 2> "$TMP/err"
code=$?
set -e
[ "$code" -eq 0 ] || fail "coldplug exited $code"
grep -q 'modprobe brokenmod failed' "$TMP/err" || fail "failure was not reported"
grep -q '5 modules' "$TMP/out" || fail "expected 5 modules, got: $(cat "$TMP/out")"

got=$(sort "$LOG")
want=$(printf '%s\n' amdgpu brokenmod i915 radeon usbhid | sort)
[ "$got" = "$want" ] || fail "modules were [$got] expected [$want]"
echo "PASS: coldplug"
