#!/bin/bash
set -eu
# Run from the private work directory. Assets contain converted textures, menu art and notices.
root=$(cd .. && pwd)
export PATH="${BUILD_TOOLS:-$root/android-15}:$PATH"
platform=${ANDROID_JAR:-$root/android-35/android.jar}
tools=$(dirname "$(command -v d8)")
mkdir -p classes apk/lib/arm64-v8a assets
sed -e 's/package="uk.thor.atlas"/package="uk.thor.hdsrecomp"/' -e 's/android:name=".Main"/android:name="uk.thor.atlas.Main"/' -e 's/label="Metroid HDS"/label="HDS Recomp"/' -e 's/versionCode="11"/versionCode="2030"/' -e 's/versionName="0.11"/versionName="2.0-alpha30"/' ../app/AndroidManifest.xml > AndroidManifest.xml
cp libhds.so apk/lib/arm64-v8a/
cp LICENSE assets/MetroidNESRecomp-LICENSE.txt
cp sdk/LICENSE assets/nesrecomp-LICENSE.txt
cp ../recomp/NOTICE.txt assets/
aapt package -f -M AndroidManifest.xml -S ../app/res -A assets -I "$platform" -F uns.apk
java -jar "${ECJ_JAR:-$root/ecj.jar}" -nowarn -proc:none -1.8 -bootclasspath "$platform:$tools/core-lambda-stubs.jar" -d classes Main.java ../recomp/PackImport.java ../app/Nav.java ../recomp/Bindings.java
d8 --min-api 26 --lib "$platform" --output apk $(find classes -name '*.class')
(cd apk && zip -q ../uns.apk classes.dex lib/arm64-v8a/libhds.so)
zipalign -f 4 uns.apk aligned.apk
apksigner sign --ks "${KEYSTORE:?Select a local signing key}" --ks-pass env:KEY_PASSWORD --out HDS-Recomp-2.0-alpha30.apk aligned.apk
apksigner verify --verbose HDS-Recomp-2.0-alpha30.apk
aapt dump badging HDS-Recomp-2.0-alpha30.apk | grep -E 'package:|launchable-activity|native-code'
