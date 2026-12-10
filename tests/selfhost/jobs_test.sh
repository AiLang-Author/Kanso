#!/bin/sh
# kanso-jobs: one compile job per 1.5 GiB, at least 1, never more than nproc.
set -e
root=$(CDPATH= cd "$(dirname "$0")/../.." && pwd)
j=$("$root/scripts/kanso-jobs")
n=$(nproc)
mem=$(awk '/MemTotal/ {print $2; exit}' /proc/meminfo)
expect=$((mem / 1572864))
[ "$expect" -lt 1 ] && expect=1
[ "$expect" -gt "$n" ] && expect=$n
[ "$j" -ge 1 ]
[ "$j" -le "$n" ]
[ "$j" = "$expect" ]
echo "kanso-jobs=$j mem_kib=$mem nproc=$n"
