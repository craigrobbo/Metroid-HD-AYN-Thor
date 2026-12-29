set -e
export PATH="$PWD/android-ndk-r27c/toolchains/llvm/prebuilt/linux-x86_64/bin:$PATH"
cd MesenCE-master
clang++ -std=c++17 -fPIC -DLIBRETRO -I. -ICore -IUtilities -x c++-header Core/pch.h -o ../pre.pch
make -j4 -f Makefile.libretro CXX=clang++ CC=clang STATICLINK=false MESENFLAGS='-O0' CXXFLAGS='-std=c++17 -fPIC -DLIBRETRO -I. -ICore -IUtilities -include-pch ../pre.pch' libretro
