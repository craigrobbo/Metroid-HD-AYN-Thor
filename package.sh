set -eu
export PATH="$PWD/android-15:$PATH"
out=build/lib/arm64-v8a
cp MesenCE-master/Libretro/libs/arm64-v8a/libretro.so "$out/"
readelf -Ws "$out/libretro.so" | grep -q retro_thor_stats
android-ndk-r27c/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang++ -std=c++17 -O3 -shared -fPIC -static-libstdc++ -Wl,-z,max-page-size=16384 -Wl,--no-undefined -s -IMesenCE-master/Libretro app/front.cpp -L"$out" -lretro -landroid -o "$out/libatlas.so"
cp base.apk unsigned.apk
(cd build && zip -q ../unsigned.apk classes.dex lib/arm64-v8a/*.so)
zipalign -f 4 unsigned.apk aligned.apk
if [ ! -f debug.jks ];then keytool -genkeypair -alias atlas -keystore debug.jks -keyalg RSA -keysize 2048 -validity 7500 -storepass android -keypass android -dname "CN=Atlas Dual local test"; fi
apksigner sign --ks debug.jks --ks-pass pass:android --out AtlasDual.apk aligned.apk
apksigner verify --verbose AtlasDual.apk
aapt dump badging AtlasDual.apk | grep -E 'package:|launchable-activity|native-code'
