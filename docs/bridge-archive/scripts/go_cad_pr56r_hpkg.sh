#!/bin/sh
# Build binary-only Kanso zip + hpkg. No source.
HOST="http://10.0.2.2:8083"
cd /boot/home
echo GO_PR56R_PKG_GO

curl -fsS --max-time 30 -o /boot/home/cad_shell_kanso_pr56r.cxx \
  "$HOST/src/cad_shell_kanso_pr56r.cxx"
curl -fsS --max-time 15 -o /boot/home/cad_shell_kanso.rdef \
  "$HOST/src/cad_shell_kanso.rdef"
curl -fsS --max-time 15 -o /tmp/PackageInfo "$HOST/payload/cad/PackageInfo"
curl -fsS --max-time 15 -o /tmp/README-BIN.txt "$HOST/payload/cad/README-BIN.txt"
curl -fsS --max-time 15 -o /tmp/install_ailang_cad.sh "$HOST/payload/cad/install.sh"
curl -fsS --max-time 15 -o /tmp/SCSL.txt "$HOST/payload/cad/SCSL.txt"
echo CURL_RC=$?

g++ -O2 -o /boot/home/cad_shell_kanso /boot/home/cad_shell_kanso_pr56r.cxx -lbe
echo HOSTCC_RC=$?
test -x /boot/home/cad_shell_kanso || exit 1
rc -o /tmp/cad_shell_kanso.rsrc /boot/home/cad_shell_kanso.rdef
xres -o /boot/home/cad_shell_kanso /tmp/cad_shell_kanso.rsrc
mimeset -f /boot/home/cad_shell_kanso

# refresh the live app copy
cp -f /boot/home/cad_shell_kanso "/boot/home/config/non-packaged/apps/AILang CAD"
mimeset -f "/boot/home/config/non-packaged/apps/AILang CAD"

ST=/tmp/ailang_cad_stage
rm -rf "$ST"
mkdir -p "$ST/apps" "$ST/bin" "$ST/data/ailang_cad" \
  "$ST/add-ons/kernel/drivers/bin" "$ST/add-ons/kernel/drivers/dev/misc" \
  "$ST/data/deskbar/menu/Applications" "$ST/documentation/packages/ailang_cad"

cp -f /boot/home/cad_shell_kanso "$ST/apps/AILang CAD"
chmod 755 "$ST/apps/AILang CAD"
mimeset -f "$ST/apps/AILang CAD"
cp -f /boot/home/sys_compat_run "$ST/bin/sys_compat_run"
chmod 755 "$ST/bin/sys_compat_run"
cp -f /boot/home/cad_app.x "$ST/bin/cad_app.x"
chmod 755 "$ST/bin/cad_app.x"
cp -f /boot/home/cube.dxf "$ST/data/ailang_cad/cube.dxf"
cp -f /boot/home/config/non-packaged/add-ons/kernel/drivers/bin/sys_compat \
  "$ST/add-ons/kernel/drivers/bin/sys_compat"
chmod 755 "$ST/add-ons/kernel/drivers/bin/sys_compat"
ln -sfn ../../bin/sys_compat "$ST/add-ons/kernel/drivers/dev/misc/sys_compat"
ln -sfn ../../../../apps/AILang\ CAD "$ST/data/deskbar/menu/Applications/AILang CAD"
cp -f /tmp/README-BIN.txt "$ST/documentation/packages/ailang_cad/ReadMe"
mkdir -p "$ST/licenses"
cp -f /tmp/SCSL.txt "$ST/licenses/SCSL"
cp -f /tmp/PackageInfo "$ST/.PackageInfo"

# hpkg
rm -f /boot/home/ailang_cad-0.1.0-1-x86_64.hpkg
package create -C "$ST" -i /tmp/PackageInfo /boot/home/ailang_cad-0.1.0-1-x86_64.hpkg
echo HPKG_RC=$?
ls -l /boot/home/ailang_cad-0.1.0-1-x86_64.hpkg
package list /boot/home/ailang_cad-0.1.0-1-x86_64.hpkg | head -40

# zip (unzip + install.sh)
ZIPDIR=/tmp/AILang-CAD-Kanso
rm -rf "$ZIPDIR"
mkdir -p "$ZIPDIR/apps" "$ZIPDIR/bin" "$ZIPDIR/data" \
  "$ZIPDIR/add-ons/kernel/drivers/bin"
cp -f "$ST/apps/AILang CAD" "$ZIPDIR/apps/AILang CAD"
cp -f "$ST/bin/sys_compat_run" "$ZIPDIR/bin/sys_compat_run"
cp -f "$ST/bin/cad_app.x" "$ZIPDIR/bin/cad_app.x"
cp -f "$ST/data/ailang_cad/cube.dxf" "$ZIPDIR/data/cube.dxf"
cp -f "$ST/add-ons/kernel/drivers/bin/sys_compat" \
  "$ZIPDIR/add-ons/kernel/drivers/bin/sys_compat"
cp -f /tmp/README-BIN.txt "$ZIPDIR/README.txt"
cp -f /tmp/install_ailang_cad.sh "$ZIPDIR/install.sh"
chmod 755 "$ZIPDIR/install.sh"
rm -f /boot/home/AILang-CAD-Kanso-bin.zip
cd /tmp
zip -r /boot/home/AILang-CAD-Kanso-bin.zip AILang-CAD-Kanso
echo ZIP_RC=$?
ls -l /boot/home/AILang-CAD-Kanso-bin.zip /boot/home/ailang_cad-0.1.0-1-x86_64.hpkg
echo GO_PR56R_PKG_DONE
