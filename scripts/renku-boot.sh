#!/bin/sh
# Bring-up for a Renku image. Init runs this when it is installed, and
# keeps the older eth0/dropbear/getty body when it is not (host tests).
# Nothing here waits on a virtio device. Getty on ttyS0 starts only when
# that node exists. No `set -e`: a missing helper is reported and skipped.
set -u

PATH=/usr/sbin:/usr/bin:/sbin:/bin
export PATH

here=$(dirname "$0")

have() { command -v "$1" >/dev/null 2>&1; }

ip_bin=""
if have ip; then
	ip_bin=$(command -v ip)
fi
if [ -n "$ip_bin" ]; then
	"$ip_bin" link set lo up || true
fi

picker=$here/renku-first-nic.sh
[ -x "$picker" ] || picker=/usr/lib/renku/renku-first-nic.sh

kind=""
if [ -f /etc/renku/image-kind ]; then
	kind=$(cat /etc/renku/image-kind 2>/dev/null || true)
fi
if [ "$kind" = "usb" ] || [ "$kind" = "installed" ]; then
	grow=$here/renku-growroot.sh
	[ -x "$grow" ] || grow=/usr/lib/renku/renku-growroot.sh
	if [ -x "$grow" ]; then
		"$grow" || echo "renku-boot: grow-root failed" >/dev/console
	fi
fi

# USB ethernet can show up after the root is mounted.
nic=""
i=0
while [ "$i" -lt 15 ]; do
	nic=$("$picker" 2>/dev/null || true)
	[ -n "$nic" ] && break
	i=$((i + 1))
	sleep 1
done
if [ -n "$nic" ] && [ -n "$ip_bin" ]; then
	"$ip_bin" link set "$nic" up || true
fi

if [ ! -x /usr/bin/net_server ]; then
	if [ -n "$nic" ] && have udhcpc; then
		udhcpc -i "$nic" -b || echo "renku-boot: udhcpc failed" >/dev/console
	fi
else
	echo "renku-boot: net_server present; skipping udhcpc" >/dev/console
fi

mkdir -p /etc/dropbear /var/run || true
mode=""
if [ -f /etc/renku/ssh-mode ]; then
	mode=$(cat /etc/renku/ssh-mode 2>/dev/null || true)
fi
case $mode in
	off)
		echo "no SSH key was installed at build time; SSH is off" >/dev/console
		;;
	key-only)
		if [ -s /root/.ssh/authorized_keys ] && have dropbear; then
			dropbear -R -s || echo "renku-boot: dropbear failed" >/dev/console
		else
			echo "no SSH key was installed at build time; SSH is off" >/dev/console
		fi
		;;
	*)
		# QEMU dev image: empty root password, dropbear refuses empty
		# passwords, key login works. Do not pass -s.
		if have dropbear; then
			dropbear -R || echo "renku-boot: dropbear failed" >/dev/console
		fi
		;;
esac

if have getty; then
	getty 38400 tty1 &
	if [ -c /dev/ttyS0 ]; then
		getty -L ttyS0 115200 vt100 &
	fi
else
	echo "renku-boot: missing getty" >/dev/console
fi

hw=$here/renku-hwreport.sh
[ -x "$hw" ] || hw=/usr/lib/renku/renku-hwreport.sh
ipshow=$here/renku-showip.sh
[ -x "$ipshow" ] || ipshow=/usr/lib/renku/renku-showip.sh
[ -x "$hw" ] && "$hw" >/dev/null 2>&1 &
[ -x "$ipshow" ] && "$ipshow" >/dev/null 2>&1 &

wait
