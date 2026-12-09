#!/bin/sh
# Buildroot post-build hook. $1 = target dir.
# Installs the host user's SSH public keys so `ssh -p 2223 root@127.0.0.1`
# works with key auth (root has no password; dropbear refuses empty passwords).
set -e
TARGET_DIR="$1"

keys=""
for k in "$HOME/.ssh/id_ed25519.pub" "$HOME/.ssh/id_ecdsa.pub" "$HOME/.ssh/id_rsa.pub"; do
	[ -f "$k" ] && keys="$keys $k"
done

# Buildroot makes /etc/dropbear a symlink to /var/run/dropbear. AOS Init mounts
# a fresh tmpfs on /run, so the target is gone and dropbear can't write host
# keys: every connection is dropped. A real directory on the (rw) rootfs fixes
# that and keeps host keys across boots.
if [ -L "$TARGET_DIR/etc/dropbear" ]; then
	rm "$TARGET_DIR/etc/dropbear"
fi
install -d -m 0700 "$TARGET_DIR/etc/dropbear"

if [ -n "$keys" ]; then
	install -d -m 0700 "$TARGET_DIR/root/.ssh"
	# shellcheck disable=SC2086
	cat $keys >"$TARGET_DIR/root/.ssh/authorized_keys"
	chmod 0600 "$TARGET_DIR/root/.ssh/authorized_keys"
else
	echo "post-build: no ~/.ssh/*.pub found; SSH into the guest won't work" >&2
fi

# The USB post-image reads this one file. It is not the QEMU authorized_keys
# (those stay every key above) and it is never committed.
usb_key=${RENKU_SSH_PUBKEY:-$HOME/.ssh/id_ed25519.pub}
if [ -n "${BINARIES_DIR:-}" ] && [ -f "$usb_key" ]; then
	cp "$usb_key" "$BINARIES_DIR/renku-usb.pub"
	chmod 0644 "$BINARIES_DIR/renku-usb.pub"
fi
