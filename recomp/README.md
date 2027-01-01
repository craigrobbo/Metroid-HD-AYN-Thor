# Build Metroid HDS 0.2.1 (private test)

The Android ARM64 build is personal and noncommercial. It generates native game code from your cartridge and converts resources from your local HD archive. Keep the build directory, signing key and resulting APK private. See [credits and licences](NOTICE.txt).

## Inputs

- Full Git clones of [MetroidNESRecomp](https://github.com/mstan/MetroidNESRecomp) and [nesrecomp](https://github.com/RetroPortingToolKit/nesrecomp). The [preparation script](prepare.sh) reads pinned commits with Git.
- An unpatched USA iNES dump from your cartridge. The required SHA-1 is `ecf39ec5a33e6a6f832f03e8ffc61c5d53f4f90b`.
- Your own [Metroid HD 2.0](https://www.youtube.com/watch?v=IPz62W69eGU) ZIP. The build requires this even if you intend to switch HD off in game.
- Linux x86-64, Bash, GCC, Git, patch, zip, Python 3 with Pillow, DejaVu Sans Mono Bold and Java 17.
- Android NDK r27c, Android SDK build-tools 35 and platform 35, Eclipse ECJ compiler JAR and a private single-key Android signing keystore.

## Prepare and compile

Set the paths for your machine. Use the same password for the key and store. Keep your key if you want to install future updates over this build.

```bash
export ANDROID_NDK_HOME=/path/to/android-ndk-r27c
export BUILD_TOOLS=/path/to/android-sdk/build-tools/35.0.0
export ANDROID_JAR=/path/to/android-sdk/platforms/android-35/android.jar
export ECJ_JAR=/path/to/ecj.jar
export KEYSTORE=/path/to/private.jks
read -rsp 'Signing password ' KEY_PASSWORD
export KEY_PASSWORD
bash recomp/prepare.sh /path/to/MetroidNESRecomp /path/to/nesrecomp /path/to/user.nes /path/to/UnZipMeFirstMetroidHD_V2_0.zip
cd tmp20
```

Optional pose overrides for enhanced movement require your own matching PNG sheets. The test build used these. For a compatible NES strip (96×32) and HD sheet (336×336), run `python3 ../recomp/poses.py /path/to/nes.png /path/to/hd.png` before compilation. See [the importer](poses.py) for palette and layout. Without those private sheets the aiming artwork will differ.

```bash
bash ../recomp/compile.sh host && bash ../recomp/link.sh host && ./testgame
bash ../recomp/compile.sh arm && bash ../recomp/link.sh arm && bash ../recomp/apk.sh
unset KEY_PASSWORD
```

Install **Metroid HDS.apk** from tmp20 on your Thor. Use **Select ROM** for the USA cartridge file or its ZIP. Then use **Select HD pack** for the HD 2.0 ZIP. Allow 1 GB of temporary free space for import. Setup is on the lower display. Press Start to play.

Use a fresh build directory after header or compiler flag changes. The host smoke test covers boot, rendering and state reload. Run individual checks from tmp20 with e.g. `bash ../recomp/link.sh heat && ./testgame`. Other targets include shot, shaft, lift, restart and assist. Check touch, hardware buttons and screen timing on the device.
