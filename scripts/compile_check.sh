#!/usr/bin/env bash
# Configure and build the kit static libraries.
# Prints "<kit>: N objects OK" or the compiler's failing files.
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"

cmake -S . -B build

kits=(support app storage interface media locale textencoding translation shared network)
targets=()
for kit in "${kits[@]}"; do
	targets+=(kanso_"${kit}")
done

log=$(mktemp)
status=0
cmake --build build --target "${targets[@]}" -j"$(nproc)" >"$log" 2>&1 || status=$?

if [[ "$status" -ne 0 ]]; then
	echo "kit build failed" >&2
	if grep -E 'error:|fatal error:' "$log" >&2; then
		:
	else
		cat "$log" >&2
	fi
	rm -f "$log"
	exit "$status"
fi
rm -f "$log"

for kit in "${kits[@]}"; do
	lib=$(find build -name "libkanso_${kit}.a" -print -quit)
	if [[ -z "$lib" ]]; then
		echo "${kit}: FAILED (no archive)" >&2
		exit 1
	fi
	count=$(ar t "$lib" | wc -l | tr -d ' ')
	echo "${kit}: ${count} objects OK"
done
