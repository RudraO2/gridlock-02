#!/bin/bash
# Builds the Android app without Gradle and without a line of Java: build/gridlock02.apk. Install it with: adb install -r build/gridlock02.apk
#   Needs an NDK (r26 or later) and of the SDK the build-tools (34 or later) and one platform. Where they are: ANDROID_HOME, ANDROID_NDK_HOME.
#   ABIS="arm64-v8a x86_64"  processors to build for (phones are arm64-v8a, emulators x86_64)        KEY=file.jks KEYPASS=...  signs with your own key instead of the debug one
set -e; cd "$(dirname "$0")/.."; SDK="${ANDROID_HOME:-$HOME/Android/Sdk}"
last() { ls -d "$@" 2>/dev/null | sort -V | tail -1; }
NDK="${ANDROID_NDK_HOME:-${ANDROID_NDK_LATEST_HOME:-$(last "$SDK"/ndk/*)}}"; BT="$(last "$SDK"/build-tools/*)"; JAR="$(last "$SDK"/platforms/android-*/android.jar)"
C="$(last "$NDK"/toolchains/llvm/prebuilt/*/bin/clang++)"; [ -x "$C" ] || { echo "no Android NDK found: set ANDROID_NDK_HOME"; exit 1; }
[ -x "$BT/aapt2" ] && [ -f "$JAR" ] || { echo "no Android build-tools or platform found: set ANDROID_HOME"; exit 1; }
O=build/android; rm -rf "$O"; mkdir -p "$O/assets"; echo "NDK $NDK, tools $BT, platform $JAR"
for abi in ${ABIS:-arm64-v8a}; do
  case $abi in
    arm64-v8a) F="--target=aarch64-linux-android26 -mtune=cortex-a76" ;;
    x86_64) F="--target=x86_64-linux-android26 -march=x86-64-v2" ;;
    *) echo "unknown processor $abi"; exit 1 ;;
  esac
  # char is signed on the desktop, and the game's data relies on it
  F="$F -std=c++17 -O2 -g1 -fPIC -fsigned-char -fvisibility=hidden -ffunction-sections -fdata-sections -Iwindows -w"; L="$O/lib/$abi"; mkdir -p "$L" "$O/$abi"; pids=()
  for f in android/app.cpp android/es.cpp android/platform.cpp gridlock.cpp; do "$C" $F -c "$f" -o "$O/$abi/$(basename "$f" .cpp).o" & pids+=($!); done
  for p in "${pids[@]}"; do wait "$p"; done
  "$C" $F -shared "$O/$abi"/*.o -o "$O/$abi/libgridlock.so" -static-libstdc++ -Wl,--no-undefined -Wl,--gc-sections -Wl,--build-id=sha1 -Wl,-soname,libgridlock.so -Wl,-z,max-page-size=16384 \
    -landroid -llog -lEGL -lGLESv3 -laaudio -lm -ldl
  "$(dirname "$C")/llvm-strip" --strip-unneeded "$O/$abi/libgridlock.so" -o "$L/libgridlock.so"; echo "$abi: $(stat -c %s "$L/libgridlock.so") bytes"
done
# the recordings stay uncompressed in the package, so that the game can read them where they lie
cp voices/voices.pak sounds/sounds.pak "$O/assets/"
"$BT/aapt2" compile --dir android/res -o "$O/res.zip"
"$BT/aapt2" link -o "$O/raw.apk" -I "$JAR" --manifest android/AndroidManifest.xml -A "$O/assets" -0 pak "$O/res.zip"
(cd "$O" && zip -q -0 raw.apk lib/*/libgridlock.so)
"$BT/zipalign" -f -P 16 4 "$O/raw.apk" "$O/aligned.apk" 2>/dev/null || "$BT/zipalign" -f -p 4 "$O/raw.apk" "$O/aligned.apk"
if [ -z "$KEY" ]; then
  KEY="$HOME/.android/debug.keystore"; KEYPASS=android; mkdir -p "$HOME/.android"
  [ -f "$KEY" ] || keytool -genkeypair -keystore "$KEY" -storepass android -keypass android -alias androiddebugkey -dname "CN=Android Debug,O=Android,C=US" -keyalg RSA -keysize 2048 -validity 10000
fi
"$BT/apksigner" sign --ks "$KEY" --ks-pass "pass:$KEYPASS" --out build/gridlock02.apk "$O/aligned.apk"; rm -f build/gridlock02.apk.idsig
"$BT/apksigner" verify build/gridlock02.apk; echo "built build/gridlock02.apk, $(stat -c %s build/gridlock02.apk) bytes"
