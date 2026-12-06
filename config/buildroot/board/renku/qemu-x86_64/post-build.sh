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

if [ -n "$keys" ]; then
	install -d -m 0700 "$TARGET_DIR/root/.ssh"
	# shellcheck disable=SC2086
	cat $keys >"$TARGET_DIR/root/.ssh/authorized_keys"
	chmod 0600 "$TARGET_DIR/root/.ssh/authorized_keys"
else
	echo "post-build: no ~/.ssh/*.pub found; SSH into the guest won't work" >&2
fi
