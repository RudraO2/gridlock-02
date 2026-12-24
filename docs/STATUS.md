# Status, 24 December 2026, evening

Everything is on **one branch, `ccr-6219c4dc-81r04n`**: the four graphics branches are merged there, and all that came after. `main` is still the last state that was tested in the running game. **Nothing on the branch has run on a graphics card yet**: it was built, played by script and looked at on machines without one.

How to work: `AGENTS.md`. How to test: `tools/README.md`.

## What only the owner can do
1. Start the newest build. GitHub, *Actions*: the run "windows" holds `gridlock.exe` (one file, nothing to install), the run "android" holds `gridlock02.apk`.
2. OPTIONS, *Cost of a picture* (SHOWN / OFF) puts the times on the screen. On the GTX 1650 at HIGH the limits are 13 ms graphics and 6 ms processor. Good places to look: Times Square at night, 12th Avenue by the river, 5th Avenue at noon, a chase with three stars, a flight over midtown, the wood on Knuckle Mountain.
3. Listen: guns, engines, crashes, animals, boats. They were judged by spectrum and loudness only, never by ear.
4. Try the phone, keyboard and gamepad by hand. Say what feels wrong; a test cannot feel.

## What is built
| Subject | State | Read |
|---|---|---|
| Graphics | light, streets, fronts, trees, water with waves, evenings, car paint, people, fire and smoke, bullet holes. Quality LOW, MEDIUM, HIGH, chosen by a measurement at the first start | `GRAPHICS.md`, `reports/gfx_*.md` |
| Cars | every kind drives in its own way (table `FEEL`), damage shows but hardly slows, thrown out only when more than 100 km/h are gone at once; parked cars everywhere are real ones, also on roofs and in yards | `reports/feel.md` |
| Boats, helicopter | a runabout, a jet ski, the launch of the harbour police and a light helicopter to take and drive, a parachute; wakes to jump over; launches that chase him on the river; two races on the water, scenic flights for guests; the world has an edge | `reports/craft.md` |
| Weapons | 14, each with its own mechanics, from one table (`ARMS`); models built like the real thing (`Armory`); shooting from vehicles; fists and clubs with a heavy blow, a guard and a parry | `reports/combat.md` |
| Police | five stars, search circle, pursuit, roadblocks, helicopter, launches, arrests; held to numbers | `reports/combat.md` |
| Story | 17 jobs (five of them Sal's, one for each kind of gun), side jobs, races, a shooting range. A new game begins on foot | `reports/world.md` |
| Sound | guns, blasts, hits, engines, boats, helicopter, animals, the places of the city (bars, clubs, stadium, bells), recorded doors and tyres | `tools/lab/ear.inc`, `tools/sound` |
| Android | the whole game: touch, gamepad, pause, sound; starts in a real Android 14 on every push | `reports/mobile.md` |
| Animals, fire | 18 kinds, by place and hour, from cats in the streets to a bear in the hills; fire that spreads by what burns | `reports/wild.md` |
| Land | a mountain with a road, a lake, woods, places to find; from the air a city that goes on beyond the map | `reports/wild.md`, `reports/gfx_city.md` 12 |
| Speed | far people and cars on several cores, tiles sent in slices, cheaper shadows; processor limits in the suite | `reports/gfx_speed.md` |

The Mac: nobody has built the game there since the work on Windows and Android began.

## How it is kept whole
- `bash tools/lab/lab.sh suite` plays every system of the game by script and holds what comes out against limits, about 870 of them. GitHub does the same on every push, builds the Windows game and the app, and starts the app in Android.
- `bash tools/lab/lab.sh` without a word lists all tests. `tour` shows the game as a player sees it, `see` takes pictures of places, `film <job>` of every stage of a job.
- A limit says what the game is meant to be. If a change breaks one, either the change is wrong or the aim has moved, and then the limit is changed on purpose, with a reason.

## Next
In this order, unless a look at the game says otherwise. Small enough for one commit each, unless marked (large).

**Mistakes in the rules of the game that are known and still there**
1. *Every side job wipes the stars.* `Missions::step` sets `police.cap` to 0 for any job, and the last line there then calls `police.clear()`: five stars, press E in a taxi, clean. Each side job needs its own cap (`reports/world.md` B0.1).
2. *All stars vanish at once.* `Police::step` calls `clear()` when `evade` is full. They should fall one at a time (B0.9).
3. *The spray shop does not mind officers who are watching* and costs a broke player nothing (B0.3). `police.hunted()` exists for this.
4. The list of keys on foot does not name the heavy blow (hold J) and the guard (Q or right button with empty hands).

**Open ends of what was built last**
5. Bear and owl have no voice of their own (`Fauna::voice()`: the owl is silent, the bear snorts like a deep horse). The woods are silent as well: wind in the crowns, water at the shore, birds by the hour, owls, insects.
6. A waterfall for the Falls Trail beside the lake; now it leads to a steep stream bed without water.
7. The mountain, the wood and the lake at LOW and HIGH have not been looked at closely; a part "land" for the suite (heights of picture and feet, the drive up, the leap).
8. Queens from the air has plain streets without markings and cars.

**Money must be worth something** (large; the design with places and prices is in `reports/world.md`, parts B, C and E)
9. A garage that keeps cars, a workshop that changes them (engine, brakes, armour, tyres, colour, horn), homes to buy, clothes, shops to hold up, shift work, businesses. Today money buys guns, four vehicles and little else.
10. The second arc of the story (`reports/world.md` D, `reports/dialogue.md`): outline and openings exist, the talk is not written.

**Getting about**
11. The subway: the stations stand in the streets already (`stationAt(av, n)`), nobody can ride. A map of the lines, a short ride, a fare, and a way to shake off the police.

**Looks**
12. Faces: mouth, nose and eyes from close by (`reports/gfx_actors.md` 7), hair that is no cap. The edge where the bear's foreleg enters its trunk.
13. The light of an explosion on house fronts at night.
14. A second gun shop; pictures of the weapons in the shop and the circle taken from the models.
15. `lab tour` through every district by day, at night, in rain, then whatever is ugliest there.

**Speed**
16. A jump across the map costs the traffic 5 to 72 ms at once (`Traffic::reset`, 170 rounds): settle it in slices behind the fade. Meshes that are built when first seen should be built while loading.
17. On phones: the pages of the sign texture packed (ASTC) at the start, shader programs kept between starts (`reports/mobile.md`).

**Then:** after a test on the graphics card tune what is too dear, and move `main`.

## Old warnings that still hold
- **Shadows.** Commit cb9b5c7 switched off all shadows and made everything look faster; 499f336 repaired it. Compare pictures by eye before believing a time.
- Line numbers in the older reports refer to the tag `baseline` (c8a28b0). Search by name.
