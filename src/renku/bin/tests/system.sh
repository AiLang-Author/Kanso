#!/bin/bash
# sysinfo reads the same get_system_info data. shutdown -q must not power off.
set -euo pipefail
BIN=${1:?bin dir}
"$BIN/sysinfo" -mem | grep -q 'bytes free'
err=$(mktemp)
trap 'rm -f "$err"' EXIT
set +e
"$BIN/shutdown" -q >"$err" 2>&1
status=$?
set -e
test "$status" -eq 2
grep -q -i 'not supported' "$err"
