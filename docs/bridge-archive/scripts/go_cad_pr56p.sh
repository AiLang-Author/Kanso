#!/bin/sh
# pr56p: hist scrubber on the timeline. Unique name — Kanso curl cache.
HOST="http://10.0.2.2:8083"
cd /boot/home
echo GO_PR56P_GO
curl -fsS --max-time 30 -o /boot/home/cad_shell_kanso_pr56p.cxx \
  "$HOST/src/cad_shell_kanso_pr56p.cxx"
echo CURL_RC=$?
grep -n 'class HistSlide' /boot/home/cad_shell_kanso_pr56p.cxx | head
# Kanso ps: name first, team id field 2
ps | grep cad_shell_kanso | grep -v grep | awk '{print $2}' | while read tid; do
  echo KILL9=$tid
  kill -9 "$tid" 2>/dev/null || true
done
sleep 1
g++ -O2 -o /boot/home/cad_shell_kanso /boot/home/cad_shell_kanso_pr56p.cxx -lbe
echo HOSTCC_RC=$?
ls -l /boot/home/cad_shell_kanso
open /boot/home/cad_shell_kanso
echo OPEN_RC=$?
sleep 2
ps | grep cad_shell_kanso | grep -v grep || true
ps | grep sys_compat_run | grep -v grep || true
echo GO_PR56P_DONE
