#!/bin/sh
# PR55s: Linux socket/connect in a new TU (sys_compat_sock.cpp).
# License: Public Domain / CC0 1.0 Universal
set -x
HOST="http://10.0.2.2:8083"
SRC=/boot/home/src
mkdir -p "$SRC"
cd "$SRC"
curl -s --max-time 30 -o sys_compat_dev.cpp "$HOST/src/sys_compat_dev.cpp"
curl -s --max-time 30 -o sys_compat_sock.cpp "$HOST/src/sys_compat_sock_pr55s.cpp"
curl -s --max-time 30 -o sys_compat_sock.h "$HOST/src/sys_compat_sock.h"
curl -s --max-time 30 -o syscall_hook.S "$HOST/src/syscall_hook_pr55s.S"
curl -s --max-time 20 -o sys_compat_run.c "$HOST/src/sys_compat_run.c"
curl -s --max-time 15 -o Makefile.driver "$HOST/src/Makefile.driver"
curl -s --max-time 15 -o sys_compat_abi.h "$HOST/src/sys_compat_abi.h"
grep -n 'sys_compat_sock' Makefile.driver || echo 'NO_SOCK_MAKE'
grep -n 'Lsocket' syscall_hook.S || echo 'NO_LSOCKET'
grep -n 'common_socket' sys_compat_sock.cpp || echo 'NO_COMMON'
rm -rf objects.* *.o objects 2>/dev/null || true
make -f Makefile.driver clean || true
make -f Makefile.driver || { echo MAKE_FAILED; exit 1; }
make -f Makefile.driver driverinstall || { echo INSTALL_FAILED; exit 1; }
USERBIN=/boot/home/config/non-packaged/add-ons/kernel/drivers/bin/sys_compat
USERDEV=/boot/home/config/non-packaged/add-ons/kernel/drivers/dev/misc/sys_compat
BUILT=$(ls -t objects.*/sys_compat 2>/dev/null | head -1)
mkdir -p "$(dirname "$USERBIN")" "$(dirname "$USERDEV")"
if [ -n "$BUILT" ] && [ -f "$BUILT" ]; then
	cp -f "$BUILT" "$USERBIN"
fi
ln -sfn "$USERBIN" "$USERDEV"
gcc -O2 sys_compat_run.c -o /boot/home/sys_compat_run
chmod 755 /boot/home/sys_compat_run
curl -s --max-time 20 -o /boot/home/hello_sock "$HOST/payload/tests/hello_sock"
chmod 755 /boot/home/hello_sock
echo GO_PR55S_BUILT | tee /tmp/go_pr55s_built.txt
curl -s --max-time 8 -X POST --data-binary @/tmp/go_pr55s_built.txt "$HOST/results/go_pr55s_built.txt" || true
echo GO_PR55S_BUILT
echo "reboot to load the driver, then: /boot/home/sys_compat_run /boot/home/hello_sock"
