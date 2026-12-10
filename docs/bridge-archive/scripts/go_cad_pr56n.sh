#!/bin/sh
# pr56n: compact RibChip chrome. Unique name — Kanso curl cache.
HOST="http://10.0.2.2:8083"
cd /boot/home
echo GO_PR56N_GO

curl -fsS --max-time 30 -o /boot/home/cad_shell_kanso_pr56n.cxx \
  "$HOST/src/cad_shell_kanso_pr56n.cxx"
echo CURL_RC=$?
wc -l /boot/home/cad_shell_kanso_pr56n.cxx
grep -n 'class RibChip' /boot/home/cad_shell_kanso_pr56n.cxx | head

ps | grep cad_shell_kanso | grep -v grep | awk '{print $1}' | while read pid; do
  echo KILL_HOST=$pid
  kill -TERM "$pid" 2>/dev/null || true
done
sleep 1

g++ -O2 -o /boot/home/cad_shell_kanso /boot/home/cad_shell_kanso_pr56n.cxx -lbe
echo HOSTCC_RC=$?
ls -l /boot/home/cad_shell_kanso
if [ ! -x /boot/home/cad_shell_kanso ]; then
  echo HOST_BUILD_FAIL
  exit 1
fi

# leftover quit would kill the kernel on start
mkdir -p /tmp/cad_app
printf '\n' > /tmp/cad_app/cmd.txt
rm -f /tmp/cad_app/gen.txt

/tmp/go_cadk.sh > /tmp/cadk_pr56n.log 2>&1 &
echo CADK_BG=$!
i=0
while [ "$i" -lt 50 ]; do
  if [ -s /tmp/cad_app/gen.txt ]; then
    echo GEN_READY
    cat /tmp/cad_app/gen.txt
    echo
    break
  fi
  i=`expr "$i" + 1`
  sleep 1
done
tail -8 /tmp/cadk_pr56n.log 2>/dev/null || true
ps | grep -E 'cad_app|sys_compat_run' | grep -v grep || true

open /boot/home/cad_shell_kanso
echo OPEN_RC=$?
sleep 2
ps | grep cad_shell_kanso | grep -v grep || true
echo GO_PR56N_DONE
