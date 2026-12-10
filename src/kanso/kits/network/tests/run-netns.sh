#!/bin/sh
# Run a network test in a private user+net namespace. Never touches the
# host's interfaces. If unshare is not permitted, skip with exit 0.
if [ "$#" -lt 1 ]; then
	echo "kanso_network_netns: missing test binary" >&2
	exit 1
fi
if ! unshare --user --map-root-user --net true >/dev/null 2>&1; then
	echo "kanso_network_netns: unshare not permitted; skipping"
	exit 0
fi
# stat(/proc/1/ns/net) is EACCES inside a user namespace, so the tests
# compare their own netns against the host id captured out here.
host_netns=$(readlink /proc/self/ns/net) || {
	echo "kanso_network_netns: cannot read the host netns" >&2
	exit 1
}
exec unshare --user --map-root-user --net env \
	KANSO_HOST_NETNS="$host_netns" \
	KANSO_NET_SERVER_CONFIGURE=1 \
	"$@"
