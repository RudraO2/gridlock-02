#!/bin/bash
# Starts the finished app in an emulator (a complete Android 14 whose graphics are done by the processor) and says whether it lives: tools/phone/emulator.sh app.apk
# For GitHub's Linux machines or any with KVM and the Android SDK. Pictures and the log go to build/emulator. Lines that begin with ::notice:: show up in the notes of a run.
A="$1"; O=build/emulator; mkdir -p "$O"; SDK="${ANDROID_HOME:?}"; T="$SDK/cmdline-tools/latest/bin"; I="system-images;android-34;default;x86_64"; P=game.gridlock02
export PATH="$SDK/platform-tools:$SDK/emulator:$T:$PATH"; [ -w /dev/kvm ] || sudo chmod 666 /dev/kvm
yes 2>/dev/null | sdkmanager --install emulator platform-tools "$I" > "$O/sdk.txt" 2>&1 || { echo "::error::no emulator: $(tail -1 "$O/sdk.txt")"; exit 1; }
echo no | avdmanager create avd -f -n phone -k "$I" -d pixel_5 > /dev/null 2>&1
for gpu in ${GPUS:-swangle_indirect swiftshader_indirect}; do
  emulator -avd phone -no-window -no-audio -no-boot-anim -no-snapshot -gpu $gpu -feature GLESDynamicVersion -memory 4096 -cores 4 > "$O/emulator_$gpu.txt" 2>&1 & e=$!
  adb wait-for-device; for i in $(seq 1 90); do [ "$(adb shell getprop sys.boot_completed 2>/dev/null | tr -d '\r')" = 1 ] && break; sleep 2; done
  echo "::notice::$gpu: Android $(adb shell getprop ro.build.version.release | tr -d '\r'), OpenGL ES $(adb shell getprop ro.opengles.version | tr -d '\r')"
  adb install -r "$A" 2>&1 | tail -1; adb logcat -c; adb shell am start -W -n $P/android.app.NativeActivity 2>&1 | tail -3
  for i in $(seq 1 200); do adb logcat -d -s gridlock:V 2>/dev/null | grep -qE "loaded in|has no OpenGL|taken away" && break; [ "$i" -gt 8 ] && ! adb shell pidof $P > /dev/null && break; sleep 3; done
  sleep 25; adb exec-out screencap -p > "$O/title_$gpu.png"
  s=($(adb shell wm size | grep -oE "[0-9]+x[0-9]+" | tail -1 | tr x ' ')); w=$((s[0] > s[1] ? s[0] : s[1])); h=$((s[0] > s[1] ? s[1] : s[0]))
  adb shell input tap $((w * 12 / 100)) $((h * 50 / 100)); sleep 40; adb exec-out screencap -p > "$O/street_$gpu.png"
  live=$(adb shell pidof $P | tr -d '\r'); adb logcat -d > "$O/log_$gpu.txt"
  grep -E " gridlock *:" "$O/log_$gpu.txt" | sed 's/^.*gridlock *: //' | awk '!s[$0]++' | head -14 | cut -c1-300 | sed "s/^/::notice::$gpu: /"
  grep -E "F DEBUG|FATAL|E AndroidRuntime|E libEGL|ANR in" "$O/log_$gpu.txt" | head -12 | cut -c1-300 | sed "s/^/::warning::$gpu: /"
  adb emu kill > /dev/null 2>&1; sleep 3; kill $e 2>/dev/null; wait $e 2>/dev/null
  if [ -n "$live" ] && grep -q "loaded in" "$O/log_$gpu.txt"; then echo "::notice::$gpu: the app started and lives"; exit 0; fi
  echo "::warning::$gpu: the app did not get through"
done
exit 1
