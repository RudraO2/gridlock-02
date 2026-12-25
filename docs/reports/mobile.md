# Android: how the port works, and what is left

State: 24 December 2026. **The whole game is an app**: one APK, no Java, no engine, the same `gridlock.cpp`. Every push builds it on GitHub and starts it in a real Android 14 (emulator), where it loads, plays and survives being sent away and called back. **No phone has run it yet.** What each file does and how to build: `android/README.md`.

(The plan this grew from is in the history of this file up to commit 74ab9e6; it also holds a map of the renderer at `baseline`.)

## How it is put together
- **The game does not know that it is on a phone**, except for a handful of `#ifdef __ANDROID__`. `shared/platform_api.h` is what every system has to offer (window, sound, files, lettering, time); `windows/`, `android/` and the lab offer it.
- **OpenGL ES** (`android/es.cpp`) stands behind the desktop calls the game makes: it rewrites the head of every shader, gives textures the formats ES asks for, and does without what a phone lacks (clip distances, depth clamp, 16-bit textures, timers, anisotropy). Needs ES 3.1. The picture differs from the desktop's in .01 % of the points.
- **Threads.** Android's own thread only takes orders; the game has a thread of its own; a third one takes in touches, keys and gamepads and writes them down for the game. So a touch is answered within 16 ms even while the city is being built, and Android never thinks the app is dead.
- **The app outlives its window.** The system takes an activity down for many reasons (a SIM card, a new language, memory). `app.cpp` asks whether the player is leaving; if not, the city stays and goes on in the new window. The app says it can be resized, otherwise it gets framed with bars, and that it may draw under the camera hole.
- **Governor** (`governor.inc`): how finely and how often a phone draws, from the time between pictures alone, because few phones tell what the graphics chip needed. It remembers what was too much. Even motion: whole beats of the screen (`lab smooth`).
- **Quality** LOW as a rule (`QUALITY`), measured at the first start.
- **Lettering** with the phone's own fonts (`truetype.inc`); nothing is packed into the app.
- **Fingers** (`touch.inc`, `words.inc`): a stick under the left thumb whose rim is a run, looking by dragging on the right, buttons that change with what one does, flicks for tricks, a tap on the weapon or the radar. Boats: LIGHTS, SHOOT, LEAVE; helicopter: UP, DOWN, LEAVE; parachute: SHOOT, OPEN, LET GO. Hints and the strip name the buttons that are there.
- **Gamepads** (`shared/gamepad.inc`, `shared/pad_words.inc`), the same on Windows.

## How it is tried without a phone
- `bash tools/phone/phone.sh` runs `android/app.cpp` on Linux against a small stand-in of Android and treats it like the real one does: upright start, turning, pause, screen taken away, headphones pulled out, gamepad, closing. 28 checks, also under the thread checker. `phone.sh govern` plays the governor on eight made-up phones.
- `tools/phone/emulator.sh` on GitHub: installs the APK, starts it, plays, sends it away and calls it back, and puts pictures and the app's last words into the notes of the run (`bash tools/dev/runs.sh`).
- `LAB_ES=1` draws any test of the lab through OpenGL ES, `LAB_TIER=0` at Low; `lab touch`, `lab pad`, `lab crafthands` play with fingers and gamepad; `tools/shaders/es_check.sh` compiles every shader.

## Only a phone can say
How fast it is and how warm it gets, what a real driver makes of the shaders, how the controls feel, how late the sound comes. `adb logcat -s gridlock` shows the chip, the time of loading and every five seconds pictures a second and how finely they are drawn.

## Next
1. The owner's phone: install the APK, play ten minutes, read the log.
2. Memory: the pages of the sign texture packed as ASTC 4x4 at the start by a small encoder of our own (some 220 MB down to 56).
3. A quicker second start: shader programs kept as binaries, the painted pages kept with the number of the build.
4. If tiles of the chip's memory turn out to be the limit: resolving the four samples in place (`EXT_multisampled_render_to_texture2`), no reading back between passes.

With bare hands or a club the button beside the big one is GUARD (hold it), with a gun it is the cross that keeps aiming. Holding the big button draws back for a heavy blow.
