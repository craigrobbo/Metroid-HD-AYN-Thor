#!/bin/bash
set -eu
out=$1
if [[ $out == arm ]]; then
 CC="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang"
 opts="-shared -Wl,-z,max-page-size=16384 -Wl,--no-undefined -Wl,-soname,libhds.so -landroid -llog -s -o libhds.so"
else CC=gcc; opts="-o testgame";fi
"$CC" -O2 -std=gnu11 -DMETROID_CYCLE -DNESRECOMP_NATIVE_INTERVALS=1 -I. -I../recomp -Iinc -Isdk/runner/cyc -Isdk/runner/include -Isdk/common -fPIC -ffunction-sections -fdata-sections -fvisibility=hidden ../recomp/engine.c ../recomp/hd.c "$out"/*.o -Wl,--gc-sections -lm $opts
