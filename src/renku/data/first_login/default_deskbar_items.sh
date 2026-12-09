#!/bin/sh
# Haiku's data/system/boot/first_login/default_deskbar_items.sh with Renku
# paths. Runs once per user (renku-first-login).

# ProcessController, NetworkStatus, PowerStatus and the volume control in Deskbar
/usr/bin/ProcessController -deskbar
/usr/bin/NetworkStatus --deskbar
/usr/bin/PowerStatus --deskbar
# The volume control needs the media server; without it desklink shows an error.
if [ -x /usr/bin/media_server ]; then
	/usr/bin/desklink --add-volume
fi

# KeymapSwitcher for certain locales, once it and locale(1) are ported.
if [ -x /usr/bin/KeymapSwitcher ] && command -v locale >/dev/null 2>&1; then
	case "$(locale -l)" in
		ru|uk|be) /usr/bin/KeymapSwitcher --deskbar ;;
	esac
fi
