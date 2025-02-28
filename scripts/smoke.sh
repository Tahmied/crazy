#!/bin/sh
# End-to-end smoke test for the ckv command line tool.
set -eu
DIR="${TMPDIR:-/tmp}/ckv-smoke-$$"
CLI="${1:-./build/ckv}"
trap 'rm -rf "$DIR"' EXIT

"$CLI" --data "$DIR" put alpha one
"$CLI" --data "$DIR" put beta two
test "$("$CLI" --data "$DIR" get alpha)" = one
test "$("$CLI" --data "$DIR" get beta)" = two
"$CLI" --data "$DIR" del alpha
"$CLI" --data "$DIR" flush
test "$("$CLI" --data "$DIR" get beta)" = two
"$CLI" --data "$DIR" compact
test "$("$CLI" --data "$DIR" stats | awk '/live keys/ {print $3}')" = 1
test "$("$CLI" --data "$DIR" verify)"
echo "smoke: ok"
