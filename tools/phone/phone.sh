#!/bin/bash
# The Android app on Linux: builds android/app.cpp and the game as for a phone, then tools/phone/phone.cpp treats it like Android does (start upright, turn, tap, pause,
# take the screen away, headphones out, gamepad, close) and says what went wrong. Pictures go to work/lab-pics. Needs clang, Mesa's EGL and an X server without a screen:
#   sudo apt install clang libegl1 libgl1-mesa-dri libx11-dev xvfb fonts-liberation fonts-dejavu && Xvfb :9 -screen 0 1700x1000x24 &
#   DISPLAY=:9 bash tools/phone/phone.sh           PHONE_SIZE=1280x576 the screen   PHONE_O=1 optimisation   PHONE_F="-fsanitize=thread"   PHONE_B=1 build only
#   bash tools/phone/phone.sh govern               how the resolution settles on eight made-up phones
set -e; cd "$(dirname "$0")/../.."; O="${PHONE_O:-1}"; D="$PWD/work/phone"; B="$D/o$O${PHONE_F:+-x}"; mkdir -p "$B" "$D/assets" work/lab-pics; export DISPLAY="${DISPLAY:-:9}"
# Android's own headers, as Ubuntu packs them (they are not part of this repository)
if [ ! -f "$D/deb/usr/include/android/android/native_activity.h" ]; then
  mkdir -p "$D/deb" "$D/dl"; (cd "$D/dl" && apt-get download android-platform-frameworks-native-headers android-libnativehelper-dev android-liblog-dev libegl-dev libgles-dev)
  for f in "$D"/dl/*.deb; do dpkg-deb -x "$f" "$D/deb"; done
fi
mkdir -p "$D/inc"; for q in android/android android/jni.h EGL; do [ ! -e "$D/deb/usr/include/$q" ] || ln -sfn "$D/deb/usr/include/$q" "$D/inc/$(basename $q)"; done
ln -sfn "$D/deb/usr/include/android/log.h" "$D/deb/usr/include/android/android/log.h"; ln -sfn "$D/deb/usr/include/android/log" "$D/deb/usr/include/android/android/log"
F="-std=c++17 -O$O -g1 -march=x86-64-v3 -fsigned-char -D__ANDROID__ -D__ANDROID_API_T__=33 -D__RENAME_IF_FILE_OFFSET64(x)= -D__INTRODUCED_IN(x)= -D__DEPRECATED_IN(x)= -Iwindows -Itools/phone/include -isystem $D/inc $PHONE_F"
old() { local t="$1" f; shift; [ -f "$t" ] || return 0; for f in "$@"; do [ "$f" -nt "$t" ] && return 0; done; return 1; }
S="shared/platform_api.h android/platform.h windows/gl_names.h"
if old "$B/platform.o" android/platform.cpp android/truetype.inc shared/*.inc $S; then clang++ $F -c android/platform.cpp -o "$B/platform.o" & fi
if old "$B/es.o" android/es.cpp $S; then clang++ $F -c android/es.cpp -o "$B/es.o" & fi
if old "$B/app.o" android/app.cpp tools/phone/include/*/*.h $S; then clang++ $F -Wall -Wextra -c android/app.cpp -o "$B/app.o" & fi
if old "$B/phone.o" gridlock.cpp android/*.inc tools/phone/*.cpp tools/phone/*.inc tools/lab/png.inc $S; then echo "building ..." >&2; rm -f "$B/phone.o"; clang++ $F -w -ferror-limit=8 -c tools/phone/phone.cpp -o "$B/phone.o"; fi
wait
if old "$B/phone" "$B"/*.o; then rm -f "$B/phone"; clang++ $F "$B/phone.o" "$B/platform.o" "$B/es.o" "$B/app.o" -o "$B/phone" -l:libEGL.so.1 -lX11 -lpthread -ldl; fi
[ -z "$PHONE_B" ] || exit 0
ln -sf "$PWD/voices/voices.pak" "$PWD/sounds/sounds.pak" "$D/assets/"
rm -rf "$D/data"; exec "$B/phone" "$@"
