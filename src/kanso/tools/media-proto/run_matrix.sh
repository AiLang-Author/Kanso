#!/bin/sh
# Host-only matrix for MEDIA-001. Does not boot QEMU.
set -eu
cd "$(dirname "$0")"
make all
OUT=RESULTS.txt
{
	echo "# $(date -Is)"
	uname -a
	echo
} > "$OUT"

run() {
	echo "=== $* ===" >> "$OUT"
	./buffer_bench "$@" >> "$OUT"
	echo >> "$OUT"
	echo "done: $*" >&2
}

for frames in 256 1024; do
	for path in msg eventfd futex poll; do
		run --path "$path" --frames "$frames" --seconds 60
	done
done

for frames in 256 1024; do
	for path in msg eventfd futex poll; do
		run --path "$path" --frames "$frames" --seconds 20 --load
	done
done

for frames in 256 1024; do
	run --path eventfd --frames "$frames" --seconds 10 --copy byte
	run --path poll --frames "$frames" --seconds 10 --copy byte
done

echo "matrix complete" >> "$OUT"
