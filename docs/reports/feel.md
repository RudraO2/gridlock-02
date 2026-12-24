# GRIDLOCK '02: feel, quality and performance

> **State on 24 December 2026.** Sections 1 to 7 are the study from before the work; line numbers are those of `baseline`. What has come of it:
>
> - **Cars** (`FEEL`, `feelOf`): each of the eleven kinds has springs, dampers, roll bars, tyres, torque curve and gearbox of its own; the table says only what is different about a car. Steering answers faster, a second of handbrake is a corner and no pirouette. Damage: dents of half a metre at most, wheels stay, nothing pulls to one side, the engine keeps its power; 0 to 100 takes as long after a wall at 100 km/h as before. Thrown through the windscreen only when more than 100 km/h are gone within a seventh of a second, never with SEAT BELT on (OPTIONS).
> - Cars in lots, on roofs, in yards and driveways are real ones (`ParkSpot`, `World::lot`, `Traffic::stir`); 500 lines of box cars are gone.
> - What stands in the cross hairs is hit (S1). Hits, kicks and the direction of harm are shown (S6). The wheel changes weapons (S7). Shooting from vehicles (S11). Gamepads on Windows and phones (`shared/gamepad.inc`), hints name what the player has in his hands.
> - Even movement: a phone counts in beats of the screen like the PC, `lab smooth` holds it to a tenth of a pixel. Tiles cross to the card in slices of 1.5 MB, `lab hitch` times every picture of a drive.
>
> **Tests:** `lab drive crash kerb wreck why stance ride lots smooth hitch`; suite parts `road` (178 limits: the character of every car), `crash`, `kerb`, `lots`, `smooth`, `cost`.
>
> **Open:** traffic settles all at once after a jump across the map (S3); home is not kept loaded behind the title (S2); volume for music and effects, field of view, key binding (S7); looking left and right at the wheel, shoulder swap (S8); distance and next turn on the way to a goal (S9); replay planning in slices (S13).

Status: paused, because graphics comes first (see agents/GRAPHICS.md). Everything found so far is in this file; section 7 says where to continue. Line numbers refer to `gridlock.cpp` at tag `baseline` unless a file is named.

How sure each claim is:
- **[measured]** a console program made from the game's own code was run on this laptop.
- **[calculated]** worked out by hand from constants in the code, not run.
- **[read]** follows from the code path, not executed.
- **[unverified]** likely, but depends on something not checked.

Nothing here comes from running the game. The run-time figures (60 FPS, 5 ms CPU, 8 to 11 ms GPU, hitches of 60 to 190 ms) are the ones given in the task. The measuring programs open no window and no sound device and read no input. Two of them (`feelwork/w/h1.cpp`, `h2.cpp`) include lines 1-65243 of the game file unchanged with OpenGL replaced by empty calls, which is more than a "small" extract. They ran for a few seconds at lowered priority while the game was open on the laptop, so times may be slightly high.

## 1. Bugs

### 1.1 Free aim ignores people, so shots pass beside a person who stands in front of a distant background [read, miss distance calculated; no program yet]
`Player::arms` 56734-56740 casts the aim ray against the world and cars only. With the cross on a person, `aimAt` lands on whatever is behind them, up to 120 m away. The bullet starts at the gun hand (`muzzle()` 56701, direction at 56863), while the camera stands 0.52 m to the right and 1.9 m behind a pivot 1.52 m above the feet (62273-62276). At target distance l with the background at L the shot passes the aimed point by about (1 - l/L) x 0.37 m sideways and 0.3 m vertically. A person is a cylinder of 0.27 m radius (56906-56911), so the centre of a body is missed whenever l/L is below about 0.27, for example anybody nearer than 32 m in an open street.
Fix: factor the cylinder test out of `shoot()` and use it in `arms()` as well, nearest hit wins. Estimated cost 1 to 2 microseconds per tick while aiming.

### 1.2 Entering play, title cuts, replays and teleports wait on the main thread for a whole neighbourhood [measured, see 2.1]
`World::stream(p, v, true)` 28296-28345 sleeps in 1 ms steps until every tile within 150 m is built, then uploads all of them in one picture. Callers: `Front::fly` 73114, `Front::leave` 73133, `Saves::apply` 73912 (and `leave` streams again right after), `startReplay` 74156, respawn 57593 (under black), missions 67032, 67077, 67209, 67890, 68525.

### 1.3 A jump of more than 60 m re-simulates 17 seconds of traffic in one tick [measured, see 2.2]
`Traffic::step` 63795 calls `reset(c)`; `reset` 63614-63656 runs 170 rounds of `sort`, `obstacles`, `think`, `move` for every driver on the main thread. The title moves the player's position to the camera focus (74105), so every title cut, entering play, continuing, respawning and every mission teleport triggers it.

### 1.4 The follow camera's lag depends on frame time [calculated]
`ModeCam` 62215 uses `damp(target, 34, dt)` (`ChaseCam` 62014: 14 and 9). Lag is v*dt/(e^(34*dt)-1): at 40 m/s 0.87 m at 16.7 ms, 0.63 m at 33 ms, 0.45 m at 50 ms. `Pacer` (74385) rounds steps to whole screen beats, so a steady 60 FPS shows nothing; one dropped picture at 40 m/s moves the car about 16 cm towards the camera and it drifts back over some 5 pictures. Minor, cheap to fix: `x' = T1 - v/k + (x - T0 + v/k) * exp(-k*dt)` with `v = (T1 - T0)/dt`, T0 and T1 the old and new target.

### 1.5 Sound thread
- 40342 reads the game thread's plain `gTime` in `Ride::run_`: a data race, and the wobble jumps when a replay sets `gTime` back. Fix: own phase accumulator. [read]
- 40243 `const RideIn t = in.key == key ? in : RideIn{key, in.kind};` lets the old vehicle fade out (about 65 ms) with the new occupant's kind. Fix: keep `int kind` in `Ride`. [read]
- 40404 divides by `sqrtf((float)c)`: a kind without a `HORN` row (40171) gives 0/0. The NaN stays in the echo ring, the hall lines and the filters, so sound is gone for the session, and `spawn` lets NaN volume through (`vol < .004f` is false). Not reachable with today's 15 kinds; a trap for new vehicles. Fix: guard, reset non-finite state, static_assert on the tables. [read, no program yet]
- Checked and correct by reading: memory order of the sample bank, `TyreTakes.ready`, the `Post` triple buffer, the event ring, the radio ring.

### 1.6 Traps for new weapons [read]
- 70612-70613 `ic[hero.weapon]` has 4 icons: weapon id 4 or more reads past the table.
- 56706 selects with `in.hit[K_1 + k]` for `k < WP_N`, but the key list (348-387) has only K_1..K_5: weapon 6 is chosen by RETURN, 7 by the fire button, 8 by the aim button, 9 reads out of range. `macKey` in platform.cpp 764-779 does not deliver 6 to 0 or punctuation.
- "Is a gun" is written `weapon >= WP_PISTOL` at 56667, 56709, 58110, 58172, 70360: a melee weapon appended to the list counts as a gun.
- 56703, 56856, 57858, 57885, 57894, 58118 test only for the SMG; every other gun is handled as the pistol.
- 58102 `if (!gun[w].n) makeGuns();` rebuilds and uploads all guns on every draw when a weapon has no mesh.
- `Snap::item` keeps the weapon in 4 bits, 16 is the muzzle flash (58100, 58171): ids must stay below 16.
- `tell()` 43782 merges equal sounds within 0.07 s and 2 m unless they are SX_SHOT or SX_SMG; new shots also need entries in `reach()`, the echo and punch tables 42549-42569 and the exemptions in `soothe` 43553.
- Texts: key sheet 70243, lesson 71356, strip 71563-71569.

### 1.7 Traps for new vehicles and missions [read]
- `city[]/hell[]/nj[]` 63470-63472 have 15 entries, the loop at 63475 runs to `VK_N`: out-of-range read.
- `HANDS` 64032 and `P` 64636 become 0 for new kinds: such cars crawl through bends and their horn has pitch 0.
- `CAP/GRIP/EASE[DEF_N]` 67489-67490 have 12 initialisers: mission 13 gets 0. Blip icon tables hold 15 kinds (72212-72214, legend 72439-72442).

### 1.8 Map and HUD
- 72140 `to = goalOn ? goal : pin`: the player's own pin gets no route while a job is on. [read]
- 72169 starts a new route as soon as the last one is finished when the goal moved more than 4 m: in a chase that is a thread start and a full search nearly every picture. Cap at 4 a second. No data race found: `route` (4542) and `nearest` use locals only. [read]
- `wayAt` only moves forward, so after a U-turn the line cuts through blocks until the next route (up to 1.6 s). [read]
- 71423 loops over `NPC_ALL`, the search for the speaker at 71448 stops at `NPC_N`: bubbles of officers and gang members test the line of sight to passer-by 0. [read]

### 1.9 Small ones
- Air pitch for cars is dead code: `k.lean` is always 0 for cars (57464), used at 45779. [read]
- platform.cpp 849-854: the last absolute mouse position is not reset when the mouse is grabbed again, so tablets and remote desktops get a view jump. [read]
- 28342 with 28303: `stream` also waits when the ground 1.6 s ahead is missing, not only the ground under the player. Fix: test `t->dist(p) < 1`. [read]
- 72659-72661 accept up to 1e12 into `long`, which is 32 bits on Windows; only an edited save gets there. [read]
- 74087 stores time in a float: after 4.5 hours its step is 2 ms against a tick of 8.3 ms. The clock behind it is a double, so ticks are not lost or added: harmless. [read]
- `EventBus::push` 28421 drops events silently beyond 256 in a tick. [read]
- `K_FULL` is read and ignored (74216). `Input::rel[]` is never set.

### 1.10 Shaders (lines 691-1376, now read completely) [read]
- **One path without the guard against bad numbers**, 1062: the glass of inhabited windows writes `oC=vec4(fogged(...),0.); return;` directly, while every other path goes through `out_()` (830), which limits to 48 and removes NaN. `FS_DOWN` 1346 turns a NaN into 40, which would be a glowing patch. No source of a NaN was found in that branch, so this is a precaution: `oC=out_(c+dl*.04+sl*.5,0.)`.
- **Texture reads with automatic level of detail inside per-pixel branches**, 1036, 1037, 1050-1057: where one 2 x 2 block lies partly on a wall and partly on a window the level is undefined, so one or two pixels at the edge get a wrong noise level. Same family as the white dotted lines already fixed (comment 1183-1185), but only a small error in brightness. Fix: take the gradients once before the branch and use `textureGrad`. Whether it can be seen has not been checked.
- Reveal of windows, 1014: the parallax uses the footprint of the undisplaced point; may shimmer at grazing angles. Not seen.
- `WR[st]` has 8 entries; `st` would be 8 for a parameter of 1.0 (1010-1013). The builders must never use 1.0.
- `smoothstep` with its limits reversed is used widely. The GLSL text leaves that undefined; desktop drivers handle it, the phone version must not rely on it.
- No other source of artifacts was found.

## 2. The spikes

### 2.1 Building the neighbourhood [measured]
Work to build all tiles within 150 m, one thread:

| Place | tiles | build work | longest tile | hand-over on the main thread, no GPU | vertex data | largest tile |
|---|---|---|---|---|---|---|
| skate block (new game) | 12 | 429 ms | 76 ms | 4.0 ms | 86.5 MB | 12.6 MB |
| safehouse | 12 | 438 ms | 76 ms | 3.9 ms | 90.3 MB | 12.6 MB |
| Times Square | 8 | 114 ms | 21 ms | 1.8 ms | 27.1 MB | 5.1 MB |
| Midtown | 10 | 101 ms | 12 ms | 2.0 ms | 24.8 MB | 2.9 MB |
| Penn / Garden | 12 | 154 ms | 21 ms | 2.9 ms | 36.0 MB | 4.5 MB |
| park | 10 | 206 ms | 28 ms | 2.2 ms | 49.6 MB | 6.8 MB |
| New Jersey | 8 | 166 ms | 28 ms | 2.4 ms | 38.6 MB | 6.5 MB |
| bridge | 4 | 12 ms | 3 ms | 1.0 ms | 3.8 MB | 1.0 MB |

With 6 workers the wait at home cannot be shorter than its longest tile, 76 ms. The upload of 86.5 MB in the same picture is on top and is not measured (guess: 20 to 35 ms). The skate block is dropped when the title flies away and must be built again on entering play.

Real waiting time of the same call with the game's 6 workers, followed by the first tick (two passes, default traffic / level 0.7; upload to the card not included):

| Jump to | blocking stream | uploaded in that picture | first tick, mostly traffic | together |
|---|---|---|---|---|
| **enter play at home** | 143 to 171 ms | 80 to 87 MB | 9 to 12 / 24 to 26 ms | **168 to 197 ms** |
| title, Times Square | 70 to 81 ms | 40 MB | 19 to 24 / 30 ms | 90 to 105 ms |
| title, park | 78 to 85 ms | 44 MB | 10 / 20 ms | 95 to 98 ms |
| title, 42nd Street | 42 to 63 ms | 25 MB | 27 / 53 ms | 90 to 95 ms |
| title, bridge | 17 to 22 ms | 8 MB | 29 / 60 ms | 47 to 82 ms |
| job at Penn | 57 to 64 ms | 36 MB | 24 / 40 ms | 87 to 97 ms |
| New Jersey | 71 to 76 ms | 39 MB | 5 / 8 ms | 76 to 84 ms |
| respawn in Midtown | 39 to 44 ms | 25 MB | 25 / 33 ms | 69 to 72 ms |

This matches the logged "game 182.7" on entering play: about nine tenths of it is waiting for tiles, the rest is traffic.

### 2.2 Traffic reset [measured]
First tick after the jump, 17:06 to 21:18 depending on place:

| Place | default traffic (level 0.4) | level 0.7 | level 1.0 |
|---|---|---|---|
| skate block | 9 to 12 ms | 24 to 29 ms | 33 ms |
| Times Square | 14 to 25 ms | 29 to 43 ms | 68 ms |
| Midtown | 18 to 24 ms | 33 to 39 ms | 58 ms |
| bridge | 18 to 29 ms | 34 to 64 ms | 55 ms |

### 2.3 Not a cause: refilling the crowd [measured]
`Life::fill` 53598 looked expensive (up to 3300 attempts), but the whole first crowd tick took 0.0 to 0.5 ms.

### 2.4 Suspects not measured yet [unverified]
- **Planning a replay** (Z, and C or Z inside a replay): `Replay::add` 61378-61549 tries 24 to 40 camera moves per shot, a second set when the best scores below 0.62, and `judge` 61260-61366 tests each with up to 20 samples of 3 rays, 98 people, 72 vehicles and all emitters, all on the main thread. Together with the blocking stream at 74156 this is my best guess for "switching view". The C key in play (74231) does no loading.
- `Fx::step` 35496-35507: up to 75 sub-steps over a log of 16,384 entries at replay cuts.
- `Renderer::resize` 2662 when the dynamic resolution changes.
- Meshes made at first use: guns 58102, heads 28652, 28702, 28767, 28901, 28949, helicopter 59999, signals 65219, harbour 60460. The recorder allocates 30 MiB in the first tick (60797).
- Every tile that comes or goes bumps `version` (28159, 28202) and redraws the static shadows (3157).
- Autosave is not a cause: it writes in its own thread (72923, 72945). [read]

### 2.5 How to remove them
1. Give `stream` several points to keep. The title passes its focus, the focus of the next leg (12 s of warning) and the player's place, or the saved place once a save is known. Entering play then waits for nothing. Cost: about 87 MB more graphics memory on the title.
2. Upload by bytes: at most 4 MB per picture with `glBufferSubData`; a tile goes live when its last part is in.
3. Teleports: keep showing black pictures until the tiles within 40 m are live, then fade in over 0.35 s, instead of sleeping. `Front::leave` has no fade today; title cuts are already dark (73123).
4. Traffic: `reset` places the cars and sets `settle = 170`; `step` runs 6 rounds a tick until it is 0. That is about 0.8 to 1.8 ms a picture at the default level, 4.8 ms at level 1.0, over 0.24 s behind the fade.
5. Replay planning: one `add` per picture behind the tape noise. Not on a worker: `World::near` writes the shared `mark` and `stamp` (27808-27809) and is not safe from two threads.
6. Make the first-use meshes during loading.

Check: log with `GRIDLOCK_STATS`; no HITCH line above 33 ms for title, enter play, two replays, respawn, one mission teleport.

## 3. Feel, compared with what players love in open-world crime games

**Camera.** Good: obstacle handling is thorough, it recentres by itself (after 1.6 s without mouse, 2.2 + 0.1 x speed, at most 3 rad/s in cars, 1.45 on foot), and the view widens 1.02 to 1.32 rad from 8 to 48 m/s. Weak: no look left or right while driving (V looks back), no shoulder swap, no separate aiming sensitivity (fixed x0.6, 62138-62144), and lock-on pulls the view at rate 7 against the mouse (62278-62283).

**Shooting feedback.** Shake of 0.05 to 0.09 (56870) moves the eye 2 to 4 mm, so guns have no visible kick; only the cross widens (58140). There is no hit marker, no kill marker, no direction of damage, no magazine or reload, no headshot (one cylinder per person), and no shooting from vehicles, because `arms()` is called on foot only.

**On foot.** Jog 4.0, sprint 7.1, sneak 1.6, aiming 2.3 m/s, 22 m/s2, turning up to 11 rad/s; 14 s of sprint; ledges to 2.35 m, fences to 3.9 m. Getting in works from 3.2 to 3.6 m and gives up after 4.5 s. This is responsive; I would not change it.

**Driving** (`driveCar` 45585-45830). [calculated; the driving program is not written]
- Sedan steering lock 0.153 rad at 20 m/s, 0.099 at 30, 0.074 at 45; time constant 154 ms in, 91 ms back.
- Built-in countersteer 0.62 x slip angle (at most 0.42), aligning force 4.2 x beta, turn damping up to 11/s beyond 0.38 rad (45766-45771): slides without handbrake are held to about 22 to 30 degrees and end early. The handbrake adds 4.2 rad/s2 up to 1.7 rad/s (45765).
- Wet grip -26 %. Keyboard steering is on or off; no gamepad code was seen (not searched for thoroughly).
- Righting itself after 0.5 or 1.4 s and the 7.2 s fuse before an explosion are sensible.

**HUD and map.** The radar (84 px, range 135 + 4.2 x speed m) is clear. Missing: distance and turn hints, magazine count, enemy health. The frame-rate meter is on by default and the choice is not saved (window.inc, `bool meter = true`). Options lack volume, field of view, aiming sensitivity and key binding. The mouse wheel does nothing in play.

**Sound.** The Windows buffer is 40 ms (platform.cpp 644), so a shot is heard 40 to 50 ms late.

## 4. Specifications so far

Costs are estimates unless marked.

| # | Change | Where | Numbers | Cost | Check |
|---|---|---|---|---|---|
| S1 | People in the aim ray; cross turns red on a living target | `arms` 56734, `shoot` 56906 | same cylinder, 0.27 m x 1.8 m | 2 us a tick while aiming | program: person at 3 to 40 m, wall at 20, 60, 120 m, hits before and after |
| S2 | Tiles kept for home and next leg, 4 MB a picture, fade instead of sleep | 28296, 73105, 73129, 73912 | see 2.5 | 87 MB on the title | hitch log |
| S3 | Traffic settles in slices | 63614, 63795 | 6 rounds a tick | 1 to 2 ms for 0.24 s | `feelwork/w/h2.cpp` |
| S4 | Guards: static_assert on every table by kind, weapon or mission; `isGun()`; a "made" flag for the guns; own key slots for weapons | lines in 1.6, 1.7 | - | none | syntax check with one dummy kind added |
| S5 | Sound fixes of 1.5 | 40243, 40342, 40404 | - | none | program feeding a kind without horn |
| S6 | Hit marker 0.18 s, kill marker 0.35 s; red 40-degree arc for 0.9 s towards the attacker; recoil pistol 0.35 degrees up and 0.12 sideways, SMG 0.20 and 0.10, 60 % recovered in 0.18 s, at most 3 degrees | `shoot`, `Hero::hurt` 35131 (needs a source place), HUD 58140, `mcam.pitch/yaw` | as given | below 0.05 ms | by eye, by the lead |
| S7 | Wheel changes weapons; aiming sensitivity 0.5 to 2; volume for all, music, effects; field of view; key binding; meter remembered | window.inc `event`, `Front`, save 72615 | new save lines; old files keep loading because unknown lines are skipped | none | load an old save |
| S8 | Camera of 1.4; look left and right; shoulder swap; lock-on yields to the mouse | 62014, 62215, 62278 | lock-on rate 7 falls to 0 within 0.15 s of mouse movement | none | program for the lag |
| S9 | Route to pin beside the job in a second colour, 4 routes a second at most, distance and next turn | 72138-72208 | turn hint from 120 m | thread time only | by eye |
| S10 | Longer power slides, car air pitch | 45765-45779, 57464 | decide only after the driving program; first idea: damping from 0.55 rad instead of 0.38, countersteer 0.5 | none | driving program, then the owner |
| S11 | Shooting from vehicles | `arms`, 57464 region | with the weapons plan | small | with combat.md |
| S12 | Sound buffer 20 to 25 ms | platform.cpp 644 | risk of dropouts under load | none | long session |
| S13 | Replay planning in slices | 61378, 74145 | one shot a picture | - | measure first |

Do not undo: calmer traffic, tyre sound rewrite, fewer flying wheels, window shading.

## 5. Budgets and limits

- **Frame**: 60 Hz leaves 16.7 ms; GPU is at 8 to 11, the dynamic resolution aims at 13.5 ms (window.inc `place`).
- **Vehicles**: VEH_MAX 72 (31183; `spawn` 34872 returns -1 when full), VK_N 15. Tables by kind: 31085, 39949, 40171, 44406, 44462, 44476, 62657, 63470, 64032, 64636. Traffic 560 drivers, keeps 14 slots free (63853, 63930); parked lots fill to VEH_MAX - 12 (60716).
- **People**: 72 passers-by + 26 police and gang = 98; 320 distant figures; 20 birds; 10 + 6 limp bodies; 40 loose parts; 64 police faces, 6 armoured vehicles, 4 spike strips, 1 helicopter.
- **Effects**: 5200 particles (35168), 24 glows, 16,384 logged calls, 5000 ground marks (35372), 12 hydrants, 16 rate counters, 8 ripples, 6000 dent shapes. EventBus 256 a tick.
- **Recorder**: 3600 ticks, 30 MiB. New `Snap` fields go before `npc[]` or after `far[]` and into `mixSnap` 35021.
- **Moments** 10 kept, 4 beats, `hits[8]`. Lessons L_N 10. GU_N 7.
- **Missions**: DEF_N 12 (66759), STOCK_N 66778, RACE_N 68589, SPOT_N 68600, LIST_N 8 (68612), TAPE_N 65502, JUMP_N 65541, `need[]` 45488.
- **Renderer**: 80 bent vehicles, 480 lights, 96 x 96 cells of 7 m with 16 lights, 15 air lights, 16 puddles, 400 veil walls, 4 levels of detail, 4 shadow maps of 2048, rain 14,000. `R.dyn` is one box, drawn in 3 shadow maps, the picture and the mirror. 3299 erases `std::find` without checking for the end.
- **Texture pages** (3599): 2048 x 2048, 16 MB in memory and about 21 MB on the card each, 8 px padding, items up to 2040 px. All `gAtlas.add` calls belong before `finish()` (28254-28269).
- **Text**: HUD font has ASCII 32 to 126; `fmt` cuts at 511 characters.
- **World**: grid 512 x 340 cells of 8 m, capsules up to 1.3 m radius, tiles full within 150 m, dropped beyond 230 m. Largest tile today 12.6 MB and 76 ms: new places should stay below that.
- **Sound**: 32 channels, 56 voices, 256 events a picture, 7 engines, 3 sirens, 2048 notes, 2 chats. SX_VOX = 70 made sounds, then 160 recorded slots, SX_N 231.
- **Save** (72615 onwards): text lines, unknown lines skipped, below 256 KB. Weapons are stored by number (72627, 72640-72648), so append only; ammunition 0 to 999. `done/told/raced/beaten` are 32-bit masks (73833-73837): at most 32 jobs, races, spots. Tapes and jumps at most 64, rides 32, names 200 of 48 letters.
- **Keys**: K_1..K_5 only; Y is free.

## 6. Ranking and build order

By benefit per unit of risk: S1, S2, S4, S3, S5, S6, S7, S9, S8, S13, S10, S12, S11.

Order in which every step leaves a working game:
1. S4 guards and S5 sound (no visible change, protects everybody who adds things).
2. S1 aiming.
3. S2, then S3 (spikes), with a hitch log before and after.
4. S6 feedback.
5. S7 controls and options with new save lines.
6. S9 map, S8 camera.
7. Measure, then S13 replay planning.
8. Driving program, then S10 with the owner's judgement. S11 and S12 last.

Least sure: what the upload to the card adds to the measured 168 to 197 ms; whether "switching view" means replay planning; all handling numbers; the real frequency of missed shots.

## 7. Where to continue

**Read:** 1-4895, 27700-28700, 30800-31262, 34770-35700, 38005-38123, 39008-39122, 40060-40502, 42300-46965, 47600-47995, 48395-48762, 49572-49900, 50639-50980, 51083-51310, 53357-54010, 55781-58200, 58755-58800, 60728-65243, 70188-74914, window.inc (1-330), platform.h, platform.cpp 480-1010, build.bat (-O3, x86-64-v3).

**Not read:** tile builders 4896-27700, police 58200-59935, computer drivers 48763-49571, bike tricks 46965-47600, missions 66306-69300 apart from tables, ink 69301-70187, platform.cpp from 1010, `Life::hear` 51805 for explosions, `Ragdoll::settled`. Function statics not inspected: 45059, 48897, 49126, 49273, 49274, 49445, 51503, 59075, 59240, 59295, 59341, 59727, 59755, 62562, 68617, 68817.

**Tools** in `feelwork/` beside `agents/`: `p.sh FROM TO` prints numbered lines, `g.txt` is the game file without CR, `cc.sh DIR FILE EXE` and `cc2.sh FILE EXE` compile one at a time with the lock of `agents/build.sh`. `tr/traffic_test.cpp` measures traffic alone, `w/h1.cpp` tile building, `w/h2.cpp` a whole jump (output `w/h2.txt`). `w/head.inc` is lines 1-65243, `w/setup.inc` mirrors `Game::init`. Object and exe files there can be deleted.

**Moved to the graphics phase (reports/gfx_speed.md):** S2, S3 and the meshes made at first use, because they are spikes; the shader notes of 1.10.

**Next steps when this subject comes back (phase 4):**
1. Aim program on `head.inc`: person at 3 to 40 m, `arms`, `shoot`, hits before and after. combat.md B1 has its own table of misses; compare.
2. Replay program: record 900 to 3600 ticks of a drive, time `replay.start(moments.ride(), variant)`.
3. Driving program: 0-100, top speed, braking, side grip at 15, 25, 35 m/s, time to 90 % of the turn rate, slide angles.
4. Small programs for camera lag, horn NaN, engine hand-over.
5. The parts not read.
6. `feel_attacks.md`: look up the entries marked [to check]; answer combat_attacks.md and world_attacks.md.
