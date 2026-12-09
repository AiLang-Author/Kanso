#!/bin/sh
# Haiku's first_login: run every script in the first_login directory once per
# user, after Deskbar is up. Haiku's launch_daemon does this at the first login;
# Renku's Init starts it as the 'first_login' service (restart_policy 'never').
# Guest path: /usr/lib/renku/renku-first-login; scripts in
# /usr/lib/renku/first_login/.
DIR=/usr/lib/renku/first_login
SETTINGS=$(finddir B_USER_SETTINGS_DIRECTORY 2>/dev/null) || SETTINGS=
[ -n "$SETTINGS" ] || SETTINGS=$HOME/config/settings
MARKER=$SETTINGS/first_login_done
[ -e "$MARKER" ] && exit 0

# Replicants need Deskbar's shelf. desklink --list answers once Deskbar runs.
i=0
while [ $i -lt 60 ]; do
	desklink --list >/dev/null 2>&1 && break
	sleep 1
	i=$((i + 1))
done
# No Deskbar (no display came up): leave the marker unset so the next boot
# tries again.
desklink --list >/dev/null 2>&1 || exit 1

for s in "$DIR"/*.sh; do
	[ -f "$s" ] && sh "$s"
done
mkdir -p "$SETTINGS"
: > "$MARKER"
