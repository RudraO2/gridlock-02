# Tools

`setup.sh` and `check.sh` are kept in order. The rest are working scripts of single areas, saved as they were: read one before using it. Many expect a folder `work/` with the worktrees in `work/agents/`, some expect the clips of the branch `pictures`.

| Folder | What |
|---|---|
| `shaders/` | `glsl_check.py`: takes the shader texts out of gridlock.cpp and compiles them offline (needs `glslc`) |
| `cloud/` | `setup.sh`, `see.sh`: real pictures of the game on Linux without a graphics card, drawn by the processor (Wine and Mesa). For looking, not for timing |
| `lab/` | `lab.sh`: plays the real game by script on Linux in seconds: how a car drives, what a crash does to it. With pictures of any scene a script can bring about (menus, crashes, chases), several times faster than `cloud/`. The numbers of `feel` and `combat` come from here |
| `city/` | exact text replacement that keeps CRLF (`rep.py`), variants of a shader side by side, cost tables, pending patches |
| `speed/` | processor time by function, A/B comparison |
| `world/` | runs the game's own map generator to compute positions of shops, banks and garages |
| `combat/` | hits to kill, survival times |
| `sound/` | builds `voices.pak` and `sounds.pak`, renders and measures vehicle sounds |

The capture tool, which takes pictures of fixed places and measures them, is on the branch `gfx-speed` in `devtools/capture`. It needs Windows and a graphics card and must not be merged into the game.
