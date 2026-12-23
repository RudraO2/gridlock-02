# Gridlock '02 on Android

The whole game, not a smaller one: the same `gridlock.cpp`, with this folder in place of the Mac's window, sound, fonts and OpenGL. No Java, no Gradle, no engine.

| File | What |
|---|---|
| `app.cpp` | the phone: NativeActivity, screen through EGL, fingers, keys, gamepads, sound through AAudio, pausing and coming back |
| `window.inc` | the game's side of it: start, loading, one picture after the other |
| `governor.inc` | how finely and how often a phone draws, from the time between pictures alone |
| `touch.inc`, `words.inc` | the controls on the screen, and hints that name them |
| `es.cpp` | OpenGL ES 3.1/3.2 behind the desktop OpenGL the game speaks |
| `platform.cpp`, `truetype.inc` | files, time, the phone's own fonts |
| `AndroidManifest.xml`, `res/` | the package; the icon is drawn by the game (`bash tools/lab/lab.sh icon`) |

**Build:** `bash android/build.sh` with the Android NDK and SDK gives `build/gridlock02.apk`. Every push also builds it on GitHub (`.github/workflows/android.yml`): open the run, take the artifact `gridlock02`, unpack it, copy the APK to the phone and open it (the phone asks once whether it may install apps from there).

**Needs:** Android 8 or later, a 64-bit processor, OpenGL ES 3.1.

**Without a phone:** `bash tools/phone/phone.sh` runs this code on Linux against a small stand-in of Android, `LAB_ES=1 bash tools/lab/lab.sh <test>` draws any scene through OpenGL ES.

**What the phone says:** `adb logcat -s gridlock` shows the graphics chip, how long loading took, and every five seconds the pictures a second and how finely they are drawn.
