#!/bin/bash
set -eu
out=$1
mkdir -p "$out"
if [[ $out == arm ]];then CC="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang"; else CC=gcc;fi
flags="-std=gnu11 -DMETROID_CYCLE -DNESRECOMP_NATIVE_INTERVALS=1 -I. -I../recomp -Iinc -Isdk/runner/cyc -Isdk/runner/include -Isdk/common -fPIC -ffunction-sections -fdata-sections -fvisibility=hidden"
export CC flags out
printf '%s\n' sdk/runner/cyc/*.c sdk/runner/cyc/vendor/emu2413/emu2413.c sdk/runner/src/mod_*.c metroid_ws*.c mods/widescreen_plugin.c cycle_bridge.c generated/game_cyc*.c | xargs -P 5 -n 1 bash -c '
 f=$1; o=$out/$(basename "$f" .c).o
 if [[ ! -e $o || $f -nt $o ]];then
 opt=-O2; [[ $f == generated/* ]] && opt=-O1
 "$CC" $flags $opt -c "$f" -o "$o"
 fi' _
# Compile the repository's existing public-domain decoder as C, without the frontend PCH.
vorbis=../MesenCE-master/Utilities/Audio
sed '/^#include "pch.h"/d' "$vorbis/stb_vorbis.cpp" | "$CC" $flags -O2 -I"$vorbis" -x c -c - -o "$out/hds_vorbis.o"
