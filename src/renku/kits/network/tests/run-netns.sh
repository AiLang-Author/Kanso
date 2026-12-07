#!/bin/sh
# Run a network test in a private user+net namespace. Never touches the
# host's interfaces. If unshare is not permitted, skip with exit 0.
if [ "$#" -lt 1 ]; then
	echo "renku_network_netns: missing test binary" >&2
	exit 1
fi
if ! unshare --user --map-root-user --net true >/dev/null 2>&1; then
	echo "renku_network_netns: unshare not permitted; skipping"
	exit 0
fi
exec unshare --user --map-root-user --net "$@"
