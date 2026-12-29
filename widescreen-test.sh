#!/bin/bash
# Run after bash check.sh. Pass the inner MetroidHD.zip and keep game files private.
set -eu
src=${1:?Supply inner MetroidHD.zip from the V2.0 pack}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
WIDE_TEST=1 ./testcase "$PWD/probe" 684
python3 fixture9.py "$src" 0 "$tmp/zero.raw"
python3 fixture9.py "$src" 43 "$tmp/shift.raw"
python3 compare9.py "$tmp/zero.raw" "$tmp/shift.raw"
SCROLL_TEST=1 python3 fixture9.py "$src" 2 "$tmp/moving.raw"
