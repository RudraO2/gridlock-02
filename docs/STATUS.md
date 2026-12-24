# Status, 24 December 2026

Everything is on **one branch, `ccr-6219c4dc-81r04n`**: the four graphics branches are merged there, and all that came after. `main` is still the last state that was tested in the running game. **Nothing on the branch has run on a graphics card yet**: it was built, played by script and looked at on machines without one.

## What only the owner can do
1. Start the newest build. GitHub, *Actions*: the run "windows" holds `gridlock.exe` (one file, nothing to install), the run "android" holds `gridlock02.apk`.
2. OPTIONS, *Cost of a picture* (SHOWN / OFF) puts the times on the screen. On the GTX 1650 at HIGH the limits are 13 ms graphics and 6 ms processor. Good places to look: Times Square at night, 12th Avenue by the river, 5th Avenue at noon, a chase with three stars.
3. Listen: guns, engines, crashes, animals. They were judged by spectrum and loudness only, never by ear.
4. Try the phone, keyboard and gamepad by hand. Say what feels wrong; a test cannot feel.

## What is built
| Subject | State | Read |
|---|---|---|
| Graphics | light, streets, fronts, trees, water with waves, evenings, car paint, people, fire and smoke, animals. Quality LOW, MEDIUM, HIGH, chosen by a measurement at the first start | `reports/gfx_*.md` |
| Cars | every kind drives in its own way (table `FEEL`), damage shows but hardly slows, thrown out only when more than 100 km/h are gone at once; parked cars everywhere are real ones, also on roofs and in yards | `reports/feel.md` |
| Boats, helicopter | a runabout, a jet ski, the launch of the harbour police and a light helicopter to take and drive, with a parachute to jump out of it; wakes to jump over; launches that chase him on the river; two races on the water, scenic flights for guests; the world has an edge | `reports/craft.md` |
| Weapons | 14, each with its own mechanics, from one table (`ARMS`); models built like the real thing (`Armory`); shooting from vehicles | `reports/combat.md` |
| Police | five stars, search circle, pursuit, roadblocks, helicopter, arrests; held to numbers | `reports/combat.md` |
| Story | 17 jobs (five of them Sal's, one for each kind of gun), side jobs, a shooting range. A new game begins on foot | `reports/world.md` |
| Sound | guns, blasts, hits, engines, boats, helicopter, animals, the places of the city (bars, clubs, stadium, bells), recorded doors and tyres | `tools/lab/ear.inc`, `tools/sound` |
| Android | the whole game: touch, gamepad, pause, sound; starts in a real Android 14 | `reports/mobile.md` |
| Animals | 14 kinds, by place and hour | `reports/wild.md` |
| Speed | far people and cars on several cores, tiles sent in slices, cheaper shadows; processor limits in the suite | `reports/gfx_speed.md` |

## How it is kept whole
- `bash tools/lab/lab.sh suite` plays every system of the game by script and holds what comes out against limits, about 700 of them. GitHub does the same on every push, builds the Windows game and the app, and starts the app in Android.
- `bash tools/lab/lab.sh` without a word lists all tests. `see` takes pictures of places, `film <job>` of every stage of a job.
- A limit says what the game is meant to be. If a change breaks one, either the change is wrong or the aim has moved, and then the limit is changed on purpose, with a reason.

## Next
1. The land outside the city is in: a mountain with a road, a lake, woods. In work: places there, animals, tree crowns seen from above (`reports/wild.md`), then the sound of the woods.
2. The city beyond the map: from the helicopter the south of Manhattan and Queens are a plain with a few boxes. In work: real blocks, streets and a skyline there, and traffic seen from above.
3. A critical look at every district by day and night (`lab tour`), and at what is ugliest there.
4. Graphics: light of an explosion on fronts at night.
5. Weapons: a heavy blow and a parry, a second gun shop, icons from the models.
6. Speed: the traffic after a jump across the map in slices, meshes built when first needed.
7. After a test on the graphics card: tune, then `main`.

## Old warnings that still hold
- **Shadows.** Commit cb9b5c7 switched off all shadows and made everything look faster; 499f336 repaired it. Compare pictures by eye before believing a time.
- Line numbers in the older reports refer to the tag `baseline`.
