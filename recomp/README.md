# HDS Recomp 2.0 alpha 1

Android ARM64 port using the cycle recompiler, upstream widescreen renderer and expanded actors. The Android host presents the top screen through ANativeWindow and feeds CPU and cartridge RAM to the existing Thor progress display. System switches between the 426×240 renderer and an experimental 852×480 texture pass. Quick saves use a separate slot and app ID from 0.11.

The texture compiler takes artwork from the local 2.0 ZIP. It matches a subset of tile, palette and animation rules. It skips the cartridge patch and replacement soundtrack. Expect some original sprites, incorrect colours and missing effects. Opening Brinstar has desktop smoke coverage. Door scrolling, bosses, other regions, device audio and the secondary display need physical testing.

## Personal build on Linux x86-64

Use full Git clones of [MetroidNESRecomp](https://github.com/mstan/MetroidNESRecomp) and [nesrecomp](https://github.com/RetroPortingToolKit/nesrecomp). prepare.sh extracts selected files at pinned revisions. Use an original USA iNES cartridge file and the local HD 2.0 archive. Install gcc, git, patch, Python 3 with Pillow, zip, Java 17 and the Android tools. Set ANDROID_NDK_HOME to NDK r27c, BUILD_TOOLS to Android build-tools 35, ANDROID_JAR to the API 35 android.jar, ECJ_JAR to the Eclipse compiler JAR and KEYSTORE to a single-key signing keystore. Export KEY_PASSWORD for the store and key.

Run from the project root with a fresh tmp20 directory name available.

```sh
bash recomp/prepare.sh /path/MetroidNESRecomp /path/nesrecomp /path/user.nes /path/UnZipMeFirstMetroidHD_V2_0.zip
cd tmp20
bash ../recomp/compile.sh host && bash ../recomp/link.sh host && ./testgame
bash ../recomp/compile.sh arm && bash ../recomp/link.sh arm && bash ../recomp/apk.sh
```

The desktop smoke test runs two scripted boots, switches graphics, checks audio and exercises a save and load. The signed HDS-Recomp-2.0-alpha1.apk installs as uk.thor.hdsrecomp. Select the same USA cartridge or its ZIP on first launch. Use System to save manually before quitting.

Keep tmp20 private, including the APK, extracted artwork, snapshots and generated code. See NOTICE.txt and the upstream licences included by apk.sh. Rebuild from a fresh work directory after changing headers or build flags.
