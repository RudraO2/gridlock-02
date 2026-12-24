# Tools

`setup.sh` and `check.sh` are kept in order. The rest are working scripts of single areas, saved as they were: read one before using it. Many expect a folder `work/` with the worktrees in `work/agents/`, some expect the clips of the branch `pictures`.

| Folder | What |
|---|---|
| `shaders/` | `glsl_check.py`: takes the shader texts out of gridlock.cpp and compiles them offline (needs `glslc`). `es_check.sh`: the same for the texts OpenGL ES gets on a phone |
| `cloud/` | `setup.sh`, `see.sh`: real pictures of the game on Linux without a graphics card, drawn by the processor (Wine and Mesa). For looking, not for timing |
| `lab/` | `lab.sh`: plays the real game by script on Linux in seconds: how a car drives, what a crash does to it. With pictures of any scene a script can bring about (menus, crashes, chases), several times faster than `cloud/`. The numbers of `feel` and `combat` come from here |
| `lab/zoo.inc` | animals: `lab zoo [hour]` every kind and pose close by; `lab zoowatch x z hour minutes pictures` candid pictures of what they do somewhere; `lab zooday x z hour minutes` the same in numbers; `zooround` the carriage in the park and squirrels; `zooleash` dogs; `zooeyes` eyes in the headlamps; `hear-zoo` their voices as WAV |
| `lab/fire.inc` | fire: `lab burn [hour] [scene] [rain]` how a fire develops, six pictures each: 0 a bottle on the lawn, 1 among rubbish bags, 2 a leaking car and the trail behind it, 3 a row of parked cars, 4 at the foot of a tree, 5 at a newsstand, 6 under an awning; `lab singe [hour]` somebody whose clothes burn. The limits are in `suite fire` |
| `lab/craft.inc` | boats, helicopter, parachute: `lab boats`, `lab flight`, `lab voyage`, `lab work`, `lab chases`, `lab bounds` measure; `lab crafts [hour] [name]`, `lab wakes [hour]`, `lab riverlaw [hour]`, `lab workshow [hour]`, `lab jump [hour]`, `lab crafthands` take pictures; `lab shoals x0 x1 z0 z1 step` draws where the water is open. The limits are in `suite craft` |
| `dev/` | everyday helpers. `commit.sh "message" files`: checks exactly what is staged, commits with the owner's identity, pushes to the branch one is on (never main). `ed.py patch.py`: exact replacements in `gridlock.cpp`, all or nothing. `hunks.py regex`: stages only matching hunks. `runs.sh [sha]`: what GitHub's machines say. `sheet.py`, `crop.py`: contact sheets and enlarged details of the lab's pictures (Pillow) |
| `phone/` | `phone.sh`: runs the Android app itself on Linux against a small stand-in of Android and treats it like the real one does (upright start, turning, pause, screen taken away, headphones, gamepad, closing); `phone.sh govern`: how the resolution settles on made-up phones. `emulator.sh`: starts the finished package in a real Android on GitHub's machines |
| `city/` | exact text replacement that keeps CRLF (`rep.py`), variants of a shader side by side, cost tables, pending patches |
| `speed/` | processor time by function, A/B comparison |
| `world/` | runs the game's own map generator to compute positions of shops, banks and garages |
| `combat/` | hits to kill, survival times |
| `sound/` | builds `voices.pak` and `sounds.pak`, renders and measures vehicle sounds |

The capture tool, which takes pictures of fixed places and measures them, is on the branch `gfx-speed` in `devtools/capture`. It needs Windows and a graphics card and must not be merged into the game.
