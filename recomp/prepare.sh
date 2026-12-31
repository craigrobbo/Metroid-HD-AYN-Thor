#!/bin/bash
set -euo pipefail
game=$(realpath "$1")
sdk=$(realpath "$2")
rom=$(realpath "$3")
pack=$(realpath "$4")
cd "$(dirname "$0")/.."
mkdir tmp20
cp -r recomp/inc app/Main.java tmp20/
cd tmp20
cp "$rom" user.nes
echo 'ecf39ec5a33e6a6f832f03e8ffc61c5d53f4f90b  user.nes' | sha1sum -c -
while read -r file; do
 mkdir -p "$(dirname "$file")"
 case "$file" in
 sdk/*) git -C "$sdk" show "992c30c236c00269000fcf604d7fc20fdee644ea:${file#sdk/}" > "$file";;
 *) git -C "$game" show "0a1d2fa53830a85d1dc9110fb3aced3f75b2ca42:$file" > "$file";;
 esac
done < ../recomp/files.txt
patch Main.java < ../recomp/android.patch
sed -i '/^static SDL_JoystickID/d;/^static int s_event_player/d;/^void cyc_presentation_event/,/^void nes_video_set_aspect_mode/{ /^void nes_video_set_aspect_mode/!d; }' sdk/runner/cyc/cyc_presentation.c
python3 ../recomp/connect.py
python3 ../recomp/mix.py
gcc -O2 -Isdk/common sdk/recompiler/src/*.c -o codegen
./codegen user.nes --game game-cycle-usa.toml --cycle-accurate --output-prefix game --cycle-seed-file cyc_seeds_usa.txt
python3 ../recomp/shot.py
python3 ../recomp/movement.py
python3 ../recomp/handoff.py
python3 ../recomp/art.py "$pack"
python3 ../recomp/textures.py "$pack"
python3 ../recomp/atlas.py
python3 ../recomp/media.py "$pack"
