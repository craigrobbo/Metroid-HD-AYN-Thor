#!/bin/bash
set -eu
out=$1
engine=engine.c
if [[ $out == restart ]];then engine=restart_test.c; out=host;fi
if [[ $out == assist ]];then engine=assist_test.c; out=host;fi
if [[ $out == heat ]];then engine=heat_test.c; out=host;fi
if [[ $out == lift ]];then engine=lift_test.c; out=host;fi
if [[ $out == shot ]];then engine=shot_test.c; out=host;fi
if [[ $out == shaft ]];then engine=shaft_test.c; out=host;fi
if [[ $out == media ]];then engine=media_test.c; out=host;fi
if [[ $out == fx ]];then engine=fx_smoke.c; out=host;fi
if [[ $out == arm ]]; then
 CC="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang"
 opts="-shared -Wl,-z,max-page-size=16384 -Wl,--no-undefined -Wl,-soname,libhds.so -landroid -llog -s -o libhds.so"
elif [[ $engine == fx_smoke.c ]];then CC=gcc; opts="-o fxtest";else CC=gcc; opts="-o testgame";fi
"$CC" -O2 -std=gnu11 -DMETROID_CYCLE -DNESRECOMP_NATIVE_INTERVALS=1 -I. -I../recomp -Iinc -Isdk/runner/cyc -Isdk/runner/include -Isdk/common -fPIC -ffunction-sections -fdata-sections -fvisibility=hidden ../recomp/"$engine" ../recomp/hd.c ../recomp/fx.c "$out"/*.o -Wl,--gc-sections -lm $opts
