set -eu
cd app
python3 probe.py
cd ..
mkdir -p probe/HdPacks/Game standard
cp app/assets/Probe.nes probe/Game.nes
cp app/assets/Probe.nes standard/Game.nes
cp app/assets/hires.txt probe/HdPacks/Game/
g++ -std=c++17 -IMesenCE-master/Libretro app/front.cpp -LMesenCE-master -l:mesen2_libretro.so -Wl,-rpath,"$PWD/MesenCE-master" -o testcase
./testcase "$PWD/probe" 512
./testcase "$PWD/standard" 256
python3 app/packtest.py
EXPECT_HD=1 ./testcase "$PWD/mixedcase" 512
