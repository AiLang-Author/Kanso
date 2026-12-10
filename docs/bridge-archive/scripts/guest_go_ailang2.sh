#!/bin/sh
# Full AILang + HalCode deploy on Kanso via sys_compat bridge.
# Builds driver, deploys compiler + full Librarys, compiles HalCode.
# License: Public Domain / CC0 1.0 Universal
set -x
HOST="http://10.0.2.2:8083"
AILANG_HOME=/boot/home/ailang
HALCODE_HOME=/boot/home/halcode

hey -o debug_server quit of Window "Crashed program" 2>/dev/null || true
hey -o debug_server quit of Window 0 2>/dev/null || true
printf LEAVEABI > /dev/misc/sys_compat 2>/dev/null || true

# === 1. Build and install the bridge driver ===
SRC=/boot/home/src
mkdir -p "$SRC"
cd "$SRC"
curl -s -o sys_compat_dev.cpp "$HOST/src/sys_compat_dev.cpp"
curl -s -o syscall_hook.S "$HOST/src/syscall_hook.S"
curl -s -o sys_compat_run.c "$HOST/src/sys_compat_run.c"
for f in sys_compat_abi.h Makefile.driver linux_syscalls.h linux_sys_table.h linux_errno.h sys_compat_ioctl.h; do
    curl -s -o "$f" "$HOST/src/$f"
done
rm -rf objects.* *.o objects 2>/dev/null || true
make -f Makefile.driver clean || true
make -f Makefile.driver || { echo DRIVER_MAKE_FAILED; exit 1; }
make -f Makefile.driver driverinstall || { echo DRIVER_INSTALL_FAILED; exit 1; }
USERBIN=/boot/home/config/non-packaged/add-ons/kernel/drivers/bin/sys_compat
USERDEV=/boot/home/config/non-packaged/add-ons/kernel/drivers/dev/misc/sys_compat
BUILT=$(ls -t objects.*/sys_compat 2>/dev/null | head -1)
mkdir -p "$(dirname "$USERBIN")" "$(dirname "$USERDEV")"
if [ -n "$BUILT" ] && [ -f "$BUILT" ]; then
    cp -f "$BUILT" "$USERBIN"
fi
ln -sfn "$USERBIN" "$USERDEV"
rm -f /boot/system/non-packaged/add-ons/kernel/drivers/bin/sys_compat \
    /boot/system/non-packaged/add-ons/kernel/drivers/dev/misc/sys_compat 2>/dev/null || true
gcc -O2 sys_compat_run.c -o /boot/home/sys_compat_run
chmod 755 /boot/home/sys_compat_run
echo BRIDGE_BUILT

# === 2. Deploy AILang compiler + full Librarys tree ===
mkdir -p "$AILANG_HOME"
cd "$AILANG_HOME"
curl -s -o ailang.x "$HOST/payload/ailang/ailang.x"
chmod 755 ailang.x
curl -s -o Librarys.tgz "$HOST/payload/ailang/Librarys.tgz"
rm -rf Librarys
tar xzf Librarys.tgz
rm -f Librarys.tgz
echo "LIBRARYS_COUNT=$(find Librarys -name '*.ailang' | wc -l)"
curl -s -o test_kanso.ailang "$HOST/payload/ailang/test_kanso.ailang"
echo AILANG_DEPLOYED

# === 3. Test: ailang --help ===
echo "=== TEST: ailang --help ==="
/boot/home/sys_compat_run "$AILANG_HOME/ailang.x" --help
echo AILANG_HELP_RC=$?

# === 4. Test: compile test program ===
echo "=== TEST: compile test_kanso.ailang ==="
cd "$AILANG_HOME"
/boot/home/sys_compat_run "$AILANG_HOME/ailang.x" test_kanso.ailang test_kanso
echo AILANG_CC_RC=$?
ls -l test_kanso.x 2>/dev/null || echo NO_TEST_KANSO_X

if [ -f test_kanso.x ]; then
    echo "=== TEST: run compiled binary ==="
    chmod 755 test_kanso.x
    /boot/home/sys_compat_run test_kanso.x
    echo AILANG_RUN_RC=$?
fi

# === 5. Deploy and compile HalCode-Kanso ===
mkdir -p "$HALCODE_HOME"
cd "$HALCODE_HOME"
curl -s -o halcode.tgz "$HOST/payload/halcode.tgz"
tar xzf halcode.tgz --strip-components=1
rm -f halcode.tgz
echo "HALCODE_SOURCES=$(ls *.ailang 2>/dev/null | wc -l)"

if [ -f HalCode9000.ailang ]; then
    echo "=== TEST: compile HalCode9000 ==="
    /boot/home/sys_compat_run "$AILANG_HOME/ailang.x" HalCode9000.ailang HalCode9000
    echo HALCODE_CC_RC=$?
    ls -l HalCode9000.x 2>/dev/null || echo NO_HALCODE_X
fi

# === 6. Deploy HalBot ===
mkdir -p /boot/home/halbot
cd /boot/home/halbot
curl -s -o halbot.tgz "$HOST/payload/halbot.tgz"
tar xzf halbot.tgz --strip-components=1
rm -f halbot.tgz
echo HALBOT_DEPLOYED

# === Report ===
REPORT="/tmp/go_ailang2_results.txt"
{
    echo "BRIDGE_BUILT=YES"
    echo "AILANG_DEPLOYED=YES"
    [ -f "$AILANG_HOME/test_kanso.x" ] && echo "AILANG_COMPILE=YES" || echo "AILANG_COMPILE=NO"
    [ -f "$HALCODE_HOME/HalCode9000.x" ] && echo "HALCODE_COMPILE=YES" || echo "HALCODE_COMPILE=NO"
} > "$REPORT"
cat "$REPORT"
curl -s --max-time 8 -X POST --data-binary @"$REPORT" "$HOST/results/go_ailang2_results.txt" || true
echo GO_AILANG2_DONE
