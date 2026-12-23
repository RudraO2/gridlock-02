# Working on this game

An open-world crime, driving and skating game set in New York in 2002, in one C++17 file: `gridlock.cpp`, about 75,000 lines. Its city, models, textures, music and most sounds are generated at start. `windows/` is the Windows port, `voices/` and `sounds/` hold CC0 recordings. The section index is the banners: `grep -nE '^//  [0-9]+\.' gridlock.cpp`.

Read in this order: this file, `docs/STATUS.md` (what is done and what comes next), then the report of your area in `docs/reports/`.

## Goal
A full GTA-style game with original content that looks great and still runs well. Skating stays, but it is not the focus. High for gaming PCs, Medium for average ones, Low for built-in graphics and phones; Low is still the whole game.

## Order of work: one subject at a time
1. Graphics (now) 2. Sound design 3. Android 4. Weapons, missions and everything else. Several people may split one subject into areas; do not start another subject beside it.

## Rules
1. Never cut a feature because of time. Order the work, do not drop it. If something is impossible, say which and why.
2. Original names, characters, art and text only. Nothing from GTA or any other game, no real brands. Downloaded assets must be CC0, licence page checked, listed in a CREDITS.md.
3. Commits carry the owner's configured git identity only. No co-author or "generated with" lines, and no mention of an assistant or tool as contributor in commits, pull requests or files. Set no other identity.
4. No private data (names, e-mail addresses, local paths, keys) in files or requests.
5. `gridlock.cpp` keeps CRLF line ends. Match its compact style; comments say why.
6. Old save files need not keep loading if a better design needs a new format.
7. Never bring back: outlines or dots round windows, specks on roads, shimmer, heavy traffic, tyres flying off by the dozen, tyre squeal that sounds like yelling, robotic speech.
8. Limits after everything is merged, on a GTX 1650 Max-Q at 950 lines: 13 ms GPU, 6 ms CPU, 60 MB more memory than the tag `baseline`, no longer start. Anything costly is paid for by a saving or sits behind a quality tier (`R.tier`).
9. Report honestly what was seen and measured and what was not. After every merge compare pictures by eye before believing a time: a comment once switched off all shadows and made everything look faster.

## Building
- Linux: `bash tools/setup.sh` once, then `bash tools/check.sh` (types only) or `bash tools/check.sh O2` (writes `build/test.exe`).
- Windows: `winget install MartinStorsjo.LLVM-MinGW.UCRT`, then the same script in Git Bash, or `windows\build.bat`.
- `bash tools/check.sh` must pass before every commit. Shaders: `python tools/shaders/glsl_check.py gridlock.cpp` (needs `glslc`).

## Without a graphics card (cloud machines)
Nothing can be timed there, but pictures can be taken: `bash tools/cloud/setup.sh` once, then `bash tools/cloud/see.sh -k <places>` draws the game with the processor, some 5 to 15 seconds a picture. Say in every visual commit what was seen that way and that its time was not measured; mark what was not looked at "not seen". Pictures of the unchanged game and of earlier states are on the branch `pictures`.

## Branches
| Branch | Holds |
|---|---|
| `main` | the last state that was tested in the running game, plus documents and tools |
| `gfx-light`, `gfx-city`, `gfx-actors`, `gfx-speed` | graphics work by area, not merged yet |
| `pictures` | pictures, measurements, source recordings; no code |

Tag `baseline` is the state all line numbers in the reports refer to. Work on the branch of your area, or on a new one made from it. Small commits, one improvement each. Do not merge into `main`: that happens after a test in the running game. Never force-push. Update your report and `docs/STATUS.md` before you stop.
