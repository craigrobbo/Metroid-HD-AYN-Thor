set -e
export PATH="$PWD/android-15:$PATH"
mkdir -p classes build/lib/arm64-v8a
aapt package -f -M app/AndroidManifest.xml -S app/res -A app/assets -I android-35/android.jar -F base.apk
java -jar ecj.jar -nowarn -proc:none -1.8 -bootclasspath android-35/android.jar:android-15/core-lambda-stubs.jar -d classes app/Main.java app/Nav.java app/Bindings.java
d8 --min-api 26 --lib android-35/android.jar --output build $(find classes -name '*.class')
