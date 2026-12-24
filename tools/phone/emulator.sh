#!/bin/bash
# Starts the finished app in an emulator (a complete Android 14 whose graphics are done by the processor) and says whether it lives: tools/phone/emulator.sh app.apk
# SYMBOLS=libgridlock.so with its symbols (build/android/x86_64) turns a crash into lines of the game. For GitHub's Linux machines or any with KVM and the Android SDK. Pictures and the log go to build/emulator. Every step has a time limit, and whatever happens the
# summary is printed as one note of the run.
A="$1"; O=build/emulator; mkdir -p "$O"; SDK="${ANDROID_HOME:?}"; I="system-images;android-34;${IMAGE:-default};x86_64"; P=game.gridlock02; T0=$(date +%s); G=0
export PATH="$SDK/platform-tools:$SDK/emulator:$SDK/cmdline-tools/latest/bin:$PATH"; : > "$O/summary.txt"
say() { echo "$(($(date +%s) - T0)) s: $*" | cut -c1-400 | tee -a "$O/summary.txt"; }
sh_() { timeout 20 adb shell "$@" 2>/dev/null | tr -d '\r'; }
# GitHub keeps ten notes of a step and 4096 letters of each. So a picture is made small enough for four of them (put together again: base64 -d), and the summary has two.
picture() { [ -s "$1" ] || return; local q; for q in 60 45 34 25 16 8; do convert "$1" -resize 512x -quality $q "$O/small.jpg" 2>/dev/null; [ "$(stat -c %s "$O/small.jpg")" -le 12000 ] && break; done; base64 -w0 "$O/small.jpg" | fold -w 4000 | awk -v t="$(basename "$1" .png)" '{print "::notice title=picture " t " " NR "::" $0}'; }
finish() { for q in "$O"/*.png; do picture "$q"; done; local k=error; [ "$G" = 1 ] && k=notice; sed 's/%/%25/g' "$O/summary.txt" | awk -v k=$k 'function out(){if(b!=""&&++n<3)print "::" k " title=emulator " n "::" b; b=""} {l=$0 "%0A"; if(length(b)+length(l)>3900)out(); b=b l} END{out()}'; [ "$G" = 1 ]; exit $?; }
trap finish EXIT
export ANDROID_AVD_HOME="$HOME/.android/avd"; mkdir -p "$ANDROID_AVD_HOME"  # both tools have their own idea of where devices live
[ -w /dev/kvm ] || sudo chmod 666 /dev/kvm; [ -w /dev/kvm ] || { say "no KVM on this machine"; exit; }
yes 2>/dev/null | timeout 420 sdkmanager --install emulator platform-tools "$I" > "$O/sdk.txt" 2>&1 || { say "no emulator: $(tail -2 "$O/sdk.txt" | tr '\n' ' ')"; exit; }
echo no | timeout 60 avdmanager create avd -f -n phone -k "$I" -d pixel_5 > "$O/avd.txt" 2>&1 || { say "no device: $(tail -2 "$O/avd.txt" | tr '\n' ' ')"; exit; }
say "$(emulator -version 2>/dev/null | head -1)"
for gpu in ${GPUS:-swangle_indirect}; do  # the other one, swiftshader_indirect, only has OpenGL ES 3.0
  emulator -avd phone -no-window -no-audio -no-boot-anim -no-snapshot -no-metrics -gpu $gpu -memory 4096 -cores 4 -skin 960x432 > "$O/emulator_$gpu.txt" 2>&1 & e=$!
  timeout 90 adb wait-for-device; for i in $(seq 1 120); do [ "$(sh_ getprop sys.boot_completed)" = 1 ] && break; kill -0 $e 2>/dev/null || break; sleep 2; done
  if [ "$(sh_ getprop sys.boot_completed)" != 1 ]; then say "$gpu: Android did not come up. $(grep -iE 'error|fatal|fail' "$O/emulator_$gpu.txt" | tail -3 | tr '\n' ' ')"; kill -9 $e 2>/dev/null; continue; fi
  say "$gpu: Android $(sh_ getprop ro.build.version.release) is up, OpenGL ES $(sh_ getprop ro.opengles.version), $(sh_ dumpsys SurfaceFlinger | grep -m1 GLES)"
  # No hint of the system in the pictures. And no judgement about speed: here the processor draws every picture, some seconds each, and with all its cores busy even the system's own threads are late
  sh_ settings put secure immersive_mode_confirmations confirmed; sh_ am set-debug-app --persistent $P
  say "$gpu: $(timeout 180 adb install -r "$A" 2>&1 | tail -1)"; timeout 10 adb logcat -c
  timeout 900 adb logcat -v time > "$O/log_$gpu.txt" 2>/dev/null & l=$!
  timeout 60 adb shell am start -W -n $P/android.app.NativeActivity > "$O/start.txt" 2>&1; say "$gpu: $(grep -E 'Status|Error|TotalTime' "$O/start.txt" | tr '\n' ' ')"
  for i in $(seq 1 150); do grep -qE "loaded in|has no OpenGL|taken away|Fatal signal" "$O/log_$gpu.txt" && break; [ "$i" -gt 5 ] && [ -z "$(sh_ pidof $P)" ] && break; sleep 3; done
  say "$gpu: $(grep -E 'loaded in' "$O/log_$gpu.txt" | tail -1 | sed 's/^.*: //')"; sleep 20; timeout 90 adb exec-out screencap -p > "$O/title_$gpu.png"
  s=($(sh_ wm size | grep -oE "[0-9]+x[0-9]+" | tail -1 | tr x ' ')); w=$((s[0] > s[1] ? s[0] : s[1])); h=$((s[0] > s[1] ? s[1] : s[0]))
  sh_ input tap $((w * 9 / 100)) $((h * 50 / 100)); sleep 60; timeout 90 adb exec-out screencap -p > "$O/street_$gpu.png"
  sh_ dumpsys window windows | awk '/Window #/{on=/NativeActivity/} on' | grep -E "Window #|Frames|mAttrs|fl=|utout" | cut -c1-200 | head -8 > "$O/window_$gpu.txt"; sh_ dumpsys window displays | grep -E "init=|cutout" | cut -c1-240 | head -3 >> "$O/window_$gpu.txt"
  live="$(sh_ pidof $P)"; [ -n "$live" ] && say "$gpu: alive, $(sh_ dumpsys meminfo $P | grep -m1 -E 'TOTAL PSS|TOTAL')" || say "$gpu: it is gone"
  kill $l 2>/dev/null; { echo "--- the window"; cat "$O/window_$gpu.txt"; echo "--- what the app said ($gpu)"; grep -E "gridlock *\(" "$O/log_$gpu.txt" | cut -c7-19,20- | sed 's/I\/gridlock *( *[0-9]*)//' | head -45; echo "--- what the system said"; n=$(grep -oE "gridlock *\( *[0-9]+" "$O/log_$gpu.txt" | tail -1 | grep -oE "[0-9]+$"); grep -E "F/DEBUG|F/libc|AndroidRuntime|/libEGL|/ANGLE|ANR in|ActivityManager.*(Reason|PID|Load|debugged)|Process $P .*died|lowmemorykiller|Zygote.* ${n:-none} |crash_dump|oom" "$O/log_$gpu.txt" | grep -vE " (x|r)[0-9a-z]+ +0[0-9a-f]{7}" | cut -c20- | head -50
    echo "--- its last words, whatever the tag"; grep -E "\( *${n:-none}\)" "$O/log_$gpu.txt" | tail -25 | cut -c7-; echo "--- the emulator itself"; grep -viE "^INFO.*(boot|snapshot)" "$O/emulator_$gpu.txt" | tail -25; sh_ dmesg 2>/dev/null | grep -iE "killed process|out of memory|segfault|traps:" | tail -5; } | cut -c1-260 >> "$O/summary.txt"
  # where in the game: the crash speaks of places in the library, the symbols that were left out of the package turn them into lines
  if [ -f "$SYMBOLS" ]; then grep -oE "#[0-9]+ pc [0-9a-f]+ .*libgridlock.so" "$O/log_$gpu.txt" | awk '{print $3}' | head -24 | while read -r a; do echo "0x$a $("$(ls -d "$SDK"/ndk/*/toolchains/llvm/prebuilt/*/bin/llvm-symbolizer | sort -V | tail -1)" -e "$SYMBOLS" "0x$a" | paste -sd' ' | cut -c1-240)"; done >> "$O/summary.txt"; fi
  timeout 20 adb emu kill > /dev/null 2>&1; sleep 3; kill -9 $e 2>/dev/null; wait $e 2>/dev/null
  if [ -n "$live" ] && grep -q "loaded in" "$O/log_$gpu.txt"; then G=1; say "$gpu: the app started and lives"; exit; fi
done
