# Tools

`setup.sh`, `check.sh`, `lab/`, `dev/`, `phone/` and `shaders/` are kept in order. The rest (`city/ speed/ world/ combat/ sound/ cloud/`) are working scripts of single areas, saved as they were on 23 December: read one before using it. Many expect a folder `work/` with the worktrees in `work/agents/`, some expect the clips of the branch `pictures`.

## The lab in five lines
```sh
LAB_B=1 bash tools/lab/lab.sh                  # build only, a minute and a half on four cores; ends with an error if there is one
bash tools/lab/lab.sh                          # without a word: all tests with what they take
bash tools/lab/lab.sh suite [parts]            # everything against its limits, a minute and a half; each part in a game of its own, side by side
LAB_PICS=work/now bash tools/lab/lab.sh tour 22 1   # pictures from the player's camera, at 22:00 in rain
GRIDLOCK_ROOT="$PWD" work/lab-1/lab drive      # the built program itself; copy it first if you go on building
```
It needs Linux, clang and, for pictures, Mesa; no window and no X server (`bash tools/dev/ready.sh` installs what is missing). Variables: `LAB_PICS` folder, `LAB_SIZE=1280x720`, `LAB_TIER=0|1|2` quality, `LAB_ES=1` as a phone draws it, `LAB_GLSL=gridlock.cpp` shader texts from that file without a build, `LAB_SCENES=file` places for `see`, `LAB_SAY=1` more words, `LAB_SLOW=2` at least twice the time for whatever is timed (else the lab measures itself how slow the machine is just now).

A test plays the real game: `run(seconds)` ticks it, `play(seconds)` also makes the snapshots pictures are drawn from, `key(K_UP, true)` holds a key, `shot("name")` takes a picture. Tests stand in `lab/*.inc`, their names in `TESTS[]` of `lab/lab.cpp`, the limits in `lab/suite.inc` (`court.most`, `least`, `want`, `must`).

## Folders
| Folder | What |
|---|---|
| `shaders/` | `glsl_check.py`: takes the shader texts out of gridlock.cpp and compiles them offline (needs `glslc`). `es_check.sh`: the same for the texts OpenGL ES gets on a phone |
| `cloud/` | `setup.sh`, `see.sh`: real pictures of the game on Linux without a graphics card, drawn by the processor (Wine and Mesa). For looking, not for timing |
| `lab/` | `lab.sh`: plays the real game by script on Linux in seconds: how a car drives, what a crash does to it. With pictures of any scene a script can bring about (menus, crashes, chases), several times faster than `cloud/`. The numbers of `feel` and `combat` come from here |
| `lab/see.inc` | looking: `lab see [places]` pictures of any place (`LAB_SCENES`), `lab cars [hour] [rain]` every car close by, `lab car <kind> [hour] [rain] [mud] [dress]` one vehicle from nine sides, from inside and from afar; without a word it lists the kinds |
| `lab/zoo.inc` | animals: `lab zoo [hour]` every kind and pose close by; `lab zoowatch x z hour minutes pictures` candid pictures of what they do somewhere; `lab zooday x z hour minutes` the same in numbers; `zooround` the carriage in the park and squirrels; `zooseeds [x] [z] [hour] [from] [to]` the same place with other rolls of the dice, for what breaks only sometimes; `zooleash` dogs; `zooeyes` eyes in the headlamps; `hear-zoo` their voices as WAV; `bear [hour]` what a bear does to one who stays and one who goes; `deer` a herd beside the road and a car |
| `lab/land.inc` | the land outside the city: `lab land` drives up, down and round and measures the picture against what carries; `lab portraits`, `lab plants [hour]` show everything that grows |
| `lab/ground.inc` | the ground from right above: `lab ground [hour]` says for lawns, gravel, a quarry and a building site what colour they have and how strongly their pattern repeats. The limits are in `suite ground`, which draws and so needs `LAB_SEE=1`, like `suite eyes` |
| `lab/ear.inc` | sound: `lab hear-guns hear-car hear-street hear-venues hear-trouble hear-hits` record the game's own mixer as WAV, `lab/hear.py` draws and measures it |
| `lab/fire.inc` | fire: `lab burn [hour] [scene] [rain]` how a fire develops, six pictures each: 0 a bottle on the lawn, 1 among rubbish bags, 2 a leaking car and the trail behind it, 3 a row of parked cars, 4 at the foot of a tree, 5 at a newsstand, 6 under an awning; `lab singe [hour]` somebody whose clothes burn. The limits are in `suite fire` |
| `lab/rules.inc` | what a deed and a job do with the stars: `lab rules` prints how fast stars fall, which jobs can be begun, what is allowed in them, the spray shop, who of the police goes home; `lab stars` takes pictures of the corner of the screen, `lab keys` of the lists of keys for keyboard, gamepad and phone. The limits are in `suite rules` |
| `lab/crowd.inc` | how many people are about: `lab crowds` counts them at eleven places and five hours; `follow()` walks beside everybody for some seconds and finds jumps |
| `lab/fair.inc` | the fair: `lab fair [hour]` rides all three rides and takes pictures from the gate and with every camera, `lab fairfolk [hour]` looks at the visitors one by one, `lab fairclose` watches the place empty when it shuts; the part `fair` of the suite holds fares, heights, speeds, seats, visitors by the hour, closing time, food and balloons |
| `lab/derby.inc` | Crunch Night: `lab heats [n] [hour]` plays heats and says how they went, who was out when and why (`LAB_WHO=1`: everybody every ten seconds; `LAB_PICS`: a plan of who drove where), `lab derby [hour]` is one evening in pictures, `lab entry [n] [hour]` signs in at the pits and drives the rental with the keys; the part `derby` of the suite holds how long everything takes, that the gate falls on nobody, colours, fee, prizes, the third win and the hours |
| `lab/extras.inc` | the figures on rides and in stands: `lab extras [hour]` measures them (points, triangles, memory; `LAB_SAY=1`: each moment) and shows every moment of every body, from the side, from behind, and in each degree of detail |
| `lab/craft.inc` | boats, helicopter, parachute: `lab boats`, `lab flight`, `lab voyage`, `lab work`, `lab chases`, `lab bounds` measure; `lab crafts [hour] [name]`, `lab wakes [hour]`, `lab riverlaw [hour]`, `lab workshow [hour]`, `lab jump [hour]`, `lab crafthands` take pictures; `lab shoals x0 x1 z0 z1 step` draws where the water is open. The limits are in `suite craft` |
| `dev/` | everyday helpers. `ready.sh`: makes a fresh machine ready. `commit.sh "message" files`: checks exactly what is staged, commits with the owner's identity, pushes to the branch one is on (never main). `ed.py patch.py`: exact replacements in `gridlock.cpp`, all or nothing. `hunks.py regex`: stages only matching hunks. `runs.sh [sha]`: what GitHub's machines say. `sheet.py`, `crop.py`: contact sheets and enlarged details of the lab's pictures (Pillow) |
| `phone/` | `phone.sh`: runs the Android app itself on Linux against a small stand-in of Android and treats it like the real one does (upright start, turning, pause, screen taken away, headphones, gamepad, closing); `phone.sh govern`: how the resolution settles on made-up phones. `emulator.sh`: starts the finished package in a real Android on GitHub's machines |
| `city/` | exact text replacement that keeps CRLF (`rep.py`), variants of a shader side by side, cost tables, pending patches |
| `speed/` | processor time by function, A/B comparison |
| `world/` | runs the game's own map generator to compute positions of shops, banks and garages |
| `combat/` | hits to kill, survival times |
| `sound/` | builds `voices.pak` and `sounds.pak`, renders and measures vehicle sounds |

The capture tool, which takes pictures of fixed places and measures them, is on the branch `gfx-speed` in `devtools/capture`. It needs Windows and a graphics card and must not be merged into the game.
