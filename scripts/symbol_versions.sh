#!/bin/sh
# Print a GNU ld version script that declares the Haiku symbol-version
# nodes used by B_DEFINE_SYMBOL_VERSION. The nodes are empty on purpose:
# they exist so .symver references resolve, and unversioned symbols stay
# exported. link_probe.sh and the shared kits both use this output.
# usage: scripts/symbol_versions.sh [src_dir]
set -e
root=${1:-.}
nodes=$(grep -rhoE '"[A-Za-z_0-9]+@@?[A-Z_0-9]+"' "$root" \
	| sed -E 's/.*@@?([A-Z_0-9]+)"/\1/' | sort -u \
	| awk '{print $1 " { };"}' || true)
if [ -n "$nodes" ]; then
	printf '%s\n' "$nodes"
else
	printf '%s\n' '{ global: *; };'
fi
