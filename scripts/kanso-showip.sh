#!/bin/sh
# After DHCP, print the address on the console and in /etc/issue.
# Gives up after 60 seconds. Does not hardcode eth0.
set -u

here=$(dirname "$0")
picker=$here/kanso-first-nic.sh
[ -x "$picker" ] || picker=/usr/lib/kanso/kanso-first-nic.sh

say() {
	printf '%s\n' "$1" >/dev/console 2>/dev/null || true
	printf '%s\n' "$1" >/dev/tty1 2>/dev/null || true
}

i=0
while [ "$i" -lt 60 ]; do
	nic=$("$picker" 2>/dev/null || true)
	ip=""
	if [ -n "$nic" ]; then
		ip=$(ip -4 -o addr show dev "$nic" 2>/dev/null | awk '{print $4; exit}')
	fi
	if [ -n "$ip" ]; then
		msg="Kanso OS  $nic  $ip"
		printf '%s\n' "$msg" >/etc/issue
		say "$msg"
		exit 0
	fi
	i=$((i + 1))
	sleep 1
done

msg="Kanso OS  no DHCP address"
printf '%s\n' "$msg" >/etc/issue
say "$msg"
exit 0
