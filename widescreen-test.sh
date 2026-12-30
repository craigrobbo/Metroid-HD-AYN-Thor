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
for area in 1 2 3 4; do
 TEST_AREA=$area python3 fixture9.py "$src" 0 "$tmp/area$area.raw"
done
SHAFT=1 python3 fixture9.py "$src" 0 "$tmp/shaft.raw"
PIECES=1 python3 fixture9.py "$src" 0 "$tmp/sprites.raw"
python3 compare10.py "$tmp/zero.raw" "$tmp/sprites.raw"
EARLY=1 python3 fixture9.py "$src" 0 "$tmp/early.raw"
DOOR=1 python3 fixture9.py "$src" 80 "$tmp/door.raw"
python3 fixture9.py "$src" 80 "$tmp/scroll.raw"
FADE=1 python3 fixture9.py "$src" 80 "$tmp/fade.raw"
python3 compare11.py "$tmp/zero.raw" "$tmp/early.raw" "$tmp/door.raw" "$tmp/scroll.raw" "$tmp/fade.raw"
