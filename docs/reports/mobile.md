# Android port: hand-over

Written so that a new person can take over from this file alone. Line numbers are those of `gridlock.cpp` at commit `c8a28b0` (Baseline, 74,914 lines, CRLF).

## 1. State in one paragraph

*Paused a second time on 2026-12-23: the owner wants one subject at a time, graphics first, sound second, Android third. In the second session `windows\platform.h`, `windows\platform.cpp` and `windows\window.inc` were read again in full and the points in section 5a were decided; still no port code.*

The study is finished and the design is settled. **No port code exists yet.** The worktree `agents\mobile` (branch `mobile`) is clean at `c8a28b0`; nothing was created, changed or committed in it, so there is nothing that could fail to compile. The NDK is installed and complete. Nothing has been compiled for Android, no shader has been validated, no APK exists, no test has been run. Everything in sections 5 and 6 is a plan, not a result.

## 2. Tool chain

| Item | State |
|---|---|
| NDK r28c | Complete. `%LOCALAPPDATA%\Android\Sdk\ndk\28.2.13676358`, 2.2 GB, clang 19.0.1, `package.xml` and `source.properties` present, `clang++ --version` runs. Has `libaaudio`, `libEGL`, `libGLESv3`, `libandroid`, `liblog`, `libc++_static.a` for aarch64, API 21 to 35 |
| Archive | Already gone. No `.temp` or `.downloadIntermediates` left in the SDK |
| NDK `shader-tools\windows-x86_64` | `glslc`, `spirv-*`. There is no `glslangValidator` |
| build-tools 36.1.0 | aapt2.exe, d8.bat, zipalign.exe, apksigner.bat |
| platforms\android-36 | `android.jar`. It has no `data\fonts`, so there is no Roboto on this machine to test with |
| JDK | 17.0.18, `java` and `javac` on PATH, `JAVA_HOME` set |
| Disk | 7.3 GB free on C: after the NDK (9.5 GB before). At least 4 GB must stay free |
| Phone | `adb devices` showed none. The adb server was stopped again |
| Lock | `agents\.lock` does not exist; it is not held |

How the NDK was installed, should it ever be needed again: `sdkmanager.bat` breaks a package name at `;`, so use the slash form `--install "ndk/28.2.13676358"`.

GL on the PC for tests: ANGLE libraries exist in `C:\Program Files\Docker\Docker\frontend` (`libEGL.dll`, `libGLESv2.dll`). NVIDIA's own driver can very likely give an ES 3.2 context through `WGL_EXT_create_context_es2_profile`; that was not tried.
Fonts on the PC for tests of a variable-font reader: `C:\Windows\Fonts\bahnschrift.ttf` and `SegUIVar.ttf`.

`agents\build.sh` queues with `mkdir agents\.lock` and `rmdir`; a lock older than 15 minutes is stolen by others, so a long Android compile must `touch` the lock directory while it runs. Its compiler is llvm-mingw clang with `-std=c++17 -march=x86-64-v3`; `check` means `-fsyntax-only`.

## 3. How the Windows port replaces macOS (the model to copy)

- `windows\platform.h`: look-alikes for Core Graphics, Core Text and Core Foundation, the `gw*` functions, and every GL call sent through `#define glX gw_glX` (`gl_names.h`, `gl_functions.inc`). On Android the same trick lets a layer translate desktop GL to ES **without touching the renderer**, including `glShaderSource`.
- `windows\platform.cpp` (1,101 lines): about 85 to 400 is a platform-neutral software painter that can be copied; about 400 to 640 is lettering from glyph outlines in an em of 1024 with a table that maps the Mac faces to local ones and a width factor; then the window, events and WASAPI sound (512-sample blocks, separate left and right floats, reopened when the device changes).
- `windows\window.inc` (277 lines): `struct Window`, included at the end of `gridlock.cpp`. Order of start: `gwOpen`, labels, `saves.open(Saves::folder())`, `game.init(loading)`, `game.warm`, ready, first picture, `snd.start`, loop. `away()` clears held keys and turns PLAY into PAUSE. `leave()` is `saves.quit`, `gwClose`, `snd.stop`, `W.shut`.
- Interface to provide: `gwOpen gwClose gwPump gwSize gwActive gwSeen gwPointerInside gwGrab gwToggleFull gwFull gwHz gwSwap gwIcon gwKeyLabel gwPack gwFail gwNow gwSleep gwWaits gwSetup gwAudioStart gwAudioStop gwAudioPeak` and `GwEvent {KEY,LEFT,RIGHT,LOOK,POINT,WHEEL,AWAY,PLACE,CLOSE,TICK,METER; code,down,x,y}`. `mmap`, `munmap`, `mkdir`, `fsync` and `rename` are native on Android.

### Places in gridlock.cpp that need an Android branch

| Line | What | Edit |
|---|---|---|
| 37 to 59 | platform include, ends in `#error "This build targets macOS and Windows."` | `#elif defined(__ANDROID__)` and `#include "android/platform.h"` |
| 39029 | `p = gwPack(res, n);` | add `|| defined(__ANDROID__)` |
| 42493 | `GwAudio *unit` | same |
| 43623 | `gwAudioStart(..., (int)SR)`, SR is 44100 | same |
| 70211 | `FULL_KEY` | same |
| 74464 | `#include "windows/window.inc"` | `#elif defined(__ANDROID__)` and `#include "android/window.inc"` |
| 2171 | `static const int SM = 2048` (shadow map size) | a value chosen at start on Android |
| 55843, 46370, 55685 | steering from keys | analogue values, see 4.5 |
| 27799 | `NEAR_R = 150, DROP_R = 230` | tier value on Android |
| 73139 | `front.apply(dt)` sets `traffic.level` each frame | times the tier's share |

`Saves::folder()` (72795) needs no edit: its non-Windows branch reads `HOME`, so set `HOME` to the app's files folder before `saves.open`; `platform.h` must include `<pwd.h>`. `replaceFile` uses POSIX `rename`. Keep CRLF in this file.

There are no SIMD intrinsics and no AVX code in `gridlock.cpp`, so ARM64 needs no source change. Use `-fsigned-char` (x86 behaviour) and no fast-math (`clampf` relies on how NaN compares). macOS gives secondary threads 512 KB of stack and the game was written there, so Android's roughly 1 MB is enough for workers; the game's own thread should get 16 MB as on Windows.

## 4. What was found in gridlock.cpp

### 4.1 Map of the file
81 maths, 397 renderer, 3504 signs and text, 3826 map, 5189 world, 28444 characters, 30899 vehicles, 37996 audio, 44445 driving, 48763 computer drivers, 49572 street life, 54010 police, 54204 skating, 55781 player, 60728 replay and camera, 63130 traffic, 65244 places, 66306 missions, 69301 ink, 70188 HUD, 71686 city plan, 72615 saves, 73005 front end, 73919 game loop and window.

### 4.2 Renderer: resources
- Programs: `makeProg` 1412, `compileStage` just above it passes four strings (`"#version 410 core\n"`, defines, `GLSL_COMMON` or empty, source). Failure prints to stderr and exits.
- Shader text: `GLSL_COMMON` 691, `VS_SCENE` 760, `LEAF_GLSL` 806, `FS_SCENE` 814 (65 KB), `FS_DEPTH` 1230, then full-screen, sky, particles, rain, `FS_LINZ`, `FS_SSR`, `FS_SSRMIX`, `FS_AIR`, `FS_COPY`, `FS_METER`, `FS_AO`, `FS_BLUR`, `FS_DOWN`, `FS_UP`, `FS_POST` up to 1376, `VS_INK`/`FS_INK` 69357, `VS_PLAN`/`FS_PLAN` about 71697.
- Variants to validate: scene x 6 families (`#define COLOUR` plus one of `P_BASE P_GROUND P_WALL P_RICH P_CUT P_PANE`, `LEAF_GLSL` for `P_CUT`); low x 5 (all but `P_PANE`, plus `#define LOW`, `#define MIRROR`); depth (fragment is `void main(){}`, no common); depth cut-out (`#define CUTDEPTH` plus `LEAF_GLSL`, no common); sky; particles and rain (common in both stages, so uniform precision must agree); depth resolve; reflections; reflection mix; air light; copy; exposure meter; ao; blur; down; up; post; ui; ink; plan (no common).
- `Renderer::init` 2240 to 2320. Texture units 0 to 16. `std140` block `Frame` is 1,136 bytes.
- Textures: noise 512² `GL_RGBA16`; wear 2048² RGBA8; wave 256² RGBA16F; leaf 512² x 5 RGBA8; atlas 2048² SRGB8_ALPHA8, about 10 pages, 6 levels (`Atlas::finish` 3636 to 3665, each page is a 16 MB `mmap` kept until then); font 2048² R8; words 2048x1024 R8; shadow maps `DEPTH_COMPONENT32F` SM² x 4 with compare, plus 2 kept layers; roof 512² DEPTH24 given as `GL_FLOAT`; bent vehicles RGBA32F 85x80; lights RGBA32F 3x480; light grid RGBA16UI 384x96.
- `makeTarget` 2640 passes `GL_RGBA`/`GL_FLOAT` for every format, which ES refuses for R11F_G11F_B10F, R32F, RG16F and RG8.
- `resize` 2662 makes the multisampled target first (4x RGBA16F renderbuffer, 4x D32F `glTexImage2DMultisample`), then hdr, air, refl (own depth), z, ssr, ao x 2, bloom x 5.

### 4.3 Renderer: one frame (`render` 3129 to 3498)
Clock, shadows (3211 to 3245), rain roof (3247), mirror (3298 to 3320, scissored clear, clip distance), main view into the multisampled target (3323 to 3375, with `glSampleMaski` for fades and thinning), colour blit to hdr (3376), half-size depth, reflections, air light, meter, ao, blur, bloom down and up, post to the screen, then the HUD.
- Fades use sample masks {0,1,9,11,15} and their complement; things in the camera's way use {11,9,1}. **With a single sample nothing in front of the camera would ever be thinned**, so 2 or 4 samples must be kept on every tier.
- Shadows: cascades of 12, 48, 175 and 760 m. 0 is redrawn each frame, 1 and 2 are a depth blit of the kept still part plus moving things, 3 is redrawn at most every 45 frames. `sunView` snaps to `2r/SM`, so a smaller map means changing `SM` itself.
- Culling and detail: `see`, `pick`, `play` 2875 to 3010, meshes cut in 16 m chunks (128 m for the far city), 4 levels of detail, a CPU occlusion picture (`Veil` 1475). Each tile has its own vertex array, so the still city costs one vertex-array change and several draws per tile and family. Each instanced batch re-specifies five attribute pointers (`GpuMesh::instances`, 1908).
- `pace` 3103 changes `R.scale` between .55 and 1 in steps of .88, then sets `R.lite`; it is fed by `GL_TIME_ELAPSED` one frame in four.

### 4.4 World and threads
- `struct World` 27798: tiles within `NEAR_R` 150 m of the player (or of where he will be in 1.6 s) are built in full, dropped beyond `DROP_R` 230 m; every other tile is drawn by a far mesh that is always loaded (`World::init` 28255 builds them 90 at a time on `hardware_concurrency` threads, `workers` = max(2, min(6, cores - 3)) at 28292). Solids exist only for loaded tiles.
- `stream` 28296 waits in 1 ms sleeps until the ground under the player exists. One finished tile is committed per frame.
- `draw` 28348: props to 210 m, small props to 110 m.
- Sound workers: 43450, max(3, min(8, cores - 2)); mixer threads near 42328. Route finder: `std::async` 72172. Save writer thread near 72938.
- Limits: `VEH_MAX` 72 (31183), `NPC_N` 72 and `NPC_ALL` 98 (34929). Cars wanted: near 63853 and 63930; parked cars near 63987; crowd near 53824. The code around those counts was located but not read closely.
- Not measured: memory of the far city's meshes and the number of draw calls per frame.

### 4.5 Input
- `enum Key` 348, `struct Input` 388 (`down hit rel any mx my`). `axis()` 55843 feeds walking, swimming and car steering (57458); bikes steer at 46370, the board at 55685. Those three lines are enough for an analogue stick. Throttle and brake are on or off.
- On foot: OLLIE jump and climb, MANUAL sprint, X crouch, V look back, ENTER take the vehicle (`player.nearVeh >= 0`), BOARD, ACT talk or buy, KICK punch or fire, HEEL kick, Q hold to aim with lock-on, AIM and FIRE free aim, 1 to 4 weapons, RESET unstuck.
- Board: UP push, DOWN brake, OLLIE hold and release, KICK HEEL SHOVE TRE HARD IMP flips, INDY and METHOD grabs in the air (METHOD on the ground opens the map), MANUAL held and balanced with UP and DOWN, ACT grab a bumper.
- Bikes: MANUAL or X wheelie, OLLIE hop (BMX) or handbrake (motorcycle). Cars: OLLIE handbrake, HORN (siren in a police car), MUSIC radio, RESET upright, ENTER out.
- Missions read act, retry (T) and ok (OK, OLLIE or ENTER) near 66986.
- Menus already work with a pointer: `front.point(0..1, 0..1)`, `front.press`, release is a click, `front.wheel` zooms the map, `front.spots` is the list of hit boxes. Taps, drags and a pinch can be fed straight into these.
- `saves.quit()` writes at once and then sets `off = true`; on pause call it and set `saves.off = false`.

### 4.6 HUD
The canvas is 720 high and `ink.W` wide. Radar bottom left, dial bottom right, key strip at the foot, status top right, score and task top left. A stick and buttons collide with radar and dial, so those must move on Android. Hint texts name keyboard keys (`coach`, `book`, `keySheet` about 70216, `Ink::key`, `Hud::set`), and should name touch buttons or gamepad buttons instead. `front.paint` is where touch buttons should be drawn, before `ink.flush()`. Drawing tools and colours to reuse: `ink.box shade disc ring arc icon text plate poly line`, `Ink::NIGHT 0x0f0d13`, `PAPER 0xf7f0de`, `CAB 0xfbb51c`, `STOP 0xe5361f`, `GO 0x5bd07a`, icons `IC_*`. `Hud::project` must follow the same safe area as the canvas.

## 5. Decisions

**Files.** `android\platform.h`, `gl_names.h`, `gles.cpp` (GL on ES, also buildable on the PC for tests), `painter.cpp`, `platform.cpp` (JNI, EGL, AAudio, storage), `touch.h` (pure logic, testable), `window.inc`, `java\...\GameActivity.java` (small Activity with a SurfaceView, javac and d8), `AndroidManifest.xml`, `res`, `tests`, `build.sh`, `build.bat`, `README.md`. Output under the ignored `build\`, debug key outside git.

**Graphics, item by item**

| Desktop feature | On ES |
|---|---|
| `#version 410 core` | `320 es`, or `310 es` plus extensions; explicit precision for `usampler2D`, `sampler2DArray`, `sampler2DArrayShadow`, `sampler2DMS` |
| Precision | `highp` by default (positions run to thousands of metres). `mediump` samplers for 8-bit and 16F colour textures. `highp` for noise, light data, bent vehicles, view depth and depth |
| 4x multisample and colour blit | `EXT_multisampled_render_to_texture2`: hdr texture and a D24 depth texture attached with implicit resolve, so the blit does nothing. Else real multisample storage of ES 3.1 with a blit |
| `sampler2DMS uDepth` (`FS_LINZ`, `FS_POST`) | `sampler2D` with `textureSize(uDepth,0)` when depth is resolved |
| `gl_ClipDistance` (mirror) | dropped; `discard` in the LOW fragment shader when `vP.y-uPlane-.012<0.`, placed after the derivative line at the start of `main` |
| `GL_DEPTH_CLAMP` | clamp `gl_Position.z` to +-w in the vertex shader when `COLOUR` is not defined |
| Depth blit for shadow maps | full-screen draw that writes `gl_FragDepth` in the same pass, so that no tile load is needed |
| `FS_SSRMIX` reads hdr alpha while drawing into hdr | undefined on ES; take the strength from the reflection texture's own alpha and keep the `GL_DST_ALPHA` blend for exact edges |
| Shadow constant `const float px=1./2048.` | follows the map size |
| Texture formats | correct format and type per internal format; `GL_RGBA16` through `EXT_texture_norm16`, else RGBA16F; D32F becomes D24 (D16 on the lowest tier) |
| `GL_TIME_ELAPSED` | answered with "no result"; GPU time from a native fence polled by a helper thread |
| `glMultiDrawArrays` | `EXT_multi_draw_arrays`, else a loop |
| `GL_MULTISAMPLE`, `GL_DEPTH_CLAMP`, `GL_CLIP_DISTANCE0`, `glDrawBuffer` | ignored or replaced by `glDrawBuffers` |
| Alpha to coverage, `glSampleMaski` | core in ES 3.1; masks remapped when only 2 samples are used |
| Texture buffers, base vertex, indirect draws | not used by the game |
| Reversed-edge `smoothstep` | used widely and undefined by the specification; consider own functions |

Tile memory: invalidate colour before an unblended full-screen pass, clear the mirror without the scissor, throw away the mirror's depth when leaving it, never flush in the middle of a pass.

**Speed, in the order to build it.** 1. Implicit resolve and invalidation. 2. One shared vertex and index buffer for still meshes (indices stored with the base added), draws collected and sent with `glMultiDrawElementsEXT`; one `glBindVertexBuffer` per instanced batch. 3. Atlas compressed to ASTC 4x4 at start by a small own encoder (about 220 MB down to about 56 MB). 4. Program binaries cached in the cache folder. 5. GL calls moved to their own thread, if the first four are not enough.

**Tiers.** From the GPU's name, memory and cores, then corrected by measured time and thermal state, and remembered for the next start: surface size, samples, `SM` 2048/1536/1024, fewer shadow, AO, reflection and depth-of-field samples (text replacements in the shader translator, with a test that fails when one no longer matches), anisotropy, rain count, traffic and crowd share, `NEAR_R`. A governor outside the renderer sets `R.scale` and `R.lite`; `R.pace` stays idle because the timer gives no result.

**Text.** Own TrueType reader (glyf, cmap 4 and 12, kerning, variable fonts through gvar) on the phone's own `/system/fonts`: Roboto at weight 900 and width 75 for the condensed faces, ComingSoon for the marker and chalk faces, DancingScript for brush script, NotoSerif for Rockwell and Copperplate, DroidSansMono for Menlo, with outline thickening where a face is too light, and a fallback chain. Nothing is downloaded, so no font licence is needed.

**Sound.** AAudio at the device's own rate with an own 44100 to device-rate resampler, so that the low-latency path stays available; reopened after a disconnect.

**Life cycle.** The UI thread only queues events and waits briefly when the surface goes, so no "not responding" message; loading runs on the game thread. The EGL context is kept across surface loss; if it is lost, save and restart.

**Other.** minSdk 26, landscape, game category, 16 KB page alignment (default in NDK r28), arm64-v8a only.

## 5a. Added in the second session

**Instructions received from the lead since the first session.**
- 42 GB are free now; leave at least 10 GB.
- Hold `agents\.lock` only while compiling.
- Keep the edits in `gridlock.cpp` small and behind `#ifdef __ANDROID__`: large features will be merged into that file.
- Do not ship a font file copied from Windows. Use the phone's system fonts or an openly licensed font with its licence included.
- The touch layout must be extensible: weapon wheel, throw, crouch, reload, scope.

**Fonts, changed decision.** An openly licensed font may now be bundled, so bundle static TrueType faces with their licence texts and keep `/system/fonts` as the fallback for missing letters. This makes the lettering the same on every phone and removes the dependence on what a maker ships. Candidates to fetch and check (licence page first): Archivo Black x .72 for HelveticaNeue-CondensedBlack; Liberation Sans Bold or Arimo Bold for Helvetica-Bold, and x .82 for CondensedBold (the same factor as on Windows without Arial Narrow); Anton for Impact and x .95 for Futura-CondensedExtraBold; Permanent Marker or Caveat Brush for MarkerFelt; Cinzel Bold for Copperplate; Kaushan Script or Damion for BrushScript; Arvo Bold or Rokkitt Bold for Rockwell; Cabin Sketch Bold for Chalkduster; DejaVu Sans Mono Bold for Menlo (Menlo is derived from it); Barlow Condensed Bold for DINCondensed. Check first which characters beyond ASCII the game draws, and test that every one has a glyph. A variable font needs `gvar` in the reader; the static ones above do not. Kerning in these fonts mostly sits in GPOS, not in `kern`.

**Keys that will come from the other plans** (`combat.md` 3.6, 3.16; `world.md`): weapon slots 1 to 5 with several weapons in a slot, a wheel held open with T (time runs at .15 while it is open, eight sectors), R reloads when a gun is out, H throws on foot, X crouches, right mouse with the scoped rifle zooms and the wheel changes the zoom, SHIFT holds the breath. Counters in shops use W/S, E and Return. The `Key` enum will grow, so the touch table must name keys by enum, never by number.

**Touch table, planned shape.** One row per control: id, picture and label, corner and offset, size, behaviour (hold, tap, toggle, stick, wheel, hold-and-look), the key it drives, the situations it shows in (on foot, armed, aiming, swimming, board, board in the air, BMX, motorcycle, car, police car, passenger, menu, map, replay, talking, down) and a condition function. A new weapon or activity is then one more row.

**Start-up, idea to measure.** Painting the sign atlas is deterministic, so the compressed atlas can be kept in the cache folder with the build number as its key, and painting skipped on the second start.

**What the graphics work changes for the port.** `reports\gfx_light.md` states for every item what it means on a phone. The shader list in 4.2 and the frame order in 4.3 must be read again after that merge.

## 6. Checks planned, none done yet
1. Every shader variant through the real translator, then a GLES validator (glslang release in its own empty folder, or NDK `glslc` with an ES version), and a real ES driver on the PC.
2. A console program holding only the maths, renderer, signs, map and world sections, drawing off screen without window, sound or input: GL errors, framebuffer completeness, memory, draw calls. It must not contain the game loop. If the lead reads rule 2 of the brief more strictly than that, leave it out.
3. Console tests for touch, resampler, font reader, ASTC encoder, tier choice and governor.
4. arm64 compile and link under the lock, `aapt2 dump`, `zipalign -c`, `apksigner verify`, then `bash ../build.sh "$PWD" check` for Windows.

Only a phone can prove: frame rate, heat, driver quirks, touch feel, sound latency, behaviour on pause and notches.

## 7. Files written
Only this report. Nothing in the worktree. `repo.xml`, a temporary SDK index, was deleted.

## Where to continue

First merge or rebase onto the state after the graphics and sound phases, then check the line numbers of section 3 and the shader list of 4.2 again: the graphics phase changes shaders, targets and passes. Section 5a holds the newer decisions and wins where it differs from section 5.

1. In `agents\mobile`, create `android\gl_names.h` and `android\gles.cpp` with the shader translator first. Write a small script that takes the shader texts out of `gridlock.cpp`, runs them through the translator and validates every variant listed in 4.2. Commit.
2. Copy the software painter from `windows\platform.cpp` (about 85 to 400) into `android\painter.cpp`, add the font reader, test it on the PC with `bahnschrift.ttf`. Commit.
3. Write `platform.h`, `platform.cpp`, `window.inc` and the edits of section 3, all behind `#ifdef __ANDROID__`, with CRLF kept. Compile for arm64 under the lock. Commit.
4. Write the Activity, manifest, `build.sh` and `build.bat`; get a signed APK. Commit.
5. Write touch and gamepad controls (`touch.h`, HUD placement, hint texts), after reading 69301 to 71140 again. Commit.
6. Add tiers and the speed work in the order of section 5, after reading 53824, 63853 to 63990 and 42328 to 43690. Commit after each step.
7. Run the checks of section 6, write `android\README.md`, then report: APK path and size, what was verified and how, what only a phone can show, the changed lines of `gridlock.cpp`, known risks.
