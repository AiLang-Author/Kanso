#!/bin/sh
# pr56q: Deskbar Applications menu + kernel autostart.
HOST="http://10.0.2.2:8083"
cd /boot/home
echo GO_PR56Q_GO

curl -fsS --max-time 30 -o /boot/home/cad_shell_haiku_pr56q.cxx \
  "$HOST/src/cad_shell_haiku_pr56q.cxx"
curl -fsS --max-time 15 -o /boot/home/cad_shell_haiku.rdef \
  "$HOST/src/cad_shell_haiku.rdef"
echo CURL_RC=$?
grep -n cad_kernel_start /boot/home/cad_shell_haiku_pr56q.cxx | head

g++ -O2 -o /boot/home/cad_shell_haiku /boot/home/cad_shell_haiku_pr56q.cxx -lbe
echo HOSTCC_RC=$?
if [ ! -x /boot/home/cad_shell_haiku ]; then
  echo HOST_BUILD_FAIL
  exit 1
fi

rc -o /tmp/cad_shell_haiku.rsrc /boot/home/cad_shell_haiku.rdef
echo RC_RC=$?
xres -o /boot/home/cad_shell_haiku /tmp/cad_shell_haiku.rsrc
echo XRES_RC=$?
mimeset -f /boot/home/cad_shell_haiku
echo MIMESET_RC=$?
xres -l /boot/home/cad_shell_haiku

APPDIR="/boot/home/config/non-packaged/apps"
MENU="/boot/home/config/non-packaged/data/deskbar/menu/Applications"
mkdir -p "$APPDIR" "$MENU"
cp -f /boot/home/cad_shell_haiku "$APPDIR/AILang CAD"
chmod 755 "$APPDIR/AILang CAD"
mimeset -f "$APPDIR/AILang CAD"
ln -sfn "$APPDIR/AILang CAD" "$MENU/AILang CAD"
echo ===apps===
ls -l "$APPDIR"
echo ===menu===
ls -l "$MENU"
echo ===union system menu===
ls /boot/system/data/deskbar/menu/Applications | grep -i ailang || true
ls /boot/home/config/non-packaged/data/deskbar/menu/Applications

echo GO_PR56Q_DONE
