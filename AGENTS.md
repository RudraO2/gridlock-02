# Working on this game

An open-world crime, driving and skating game set in New York in 2002, in one C++17 file: `gridlock.cpp`, about 91,000 lines. Its city, models, textures, music and most sounds are generated at start. `windows/` and `android/` are the ports, `shared/` is what both use, `voices/` and `sounds/` hold CC0 recordings. The section index is the banners: `grep -nE '^//  [0-9]+\.' gridlock.cpp`.

## The first minutes
**All work is on the branch `ccr-6219c4dc-81r04n`.** `main` is an older state with older instructions.
```sh
B=ccr-6219c4dc-81r04n; git fetch origin $B && (git switch $B 2>/dev/null || git switch -c $B FETCH_HEAD)
bash tools/dev/ready.sh                               # a new machine: compiler, Mesa, shader compiler; two minutes
LAB_B=1 bash tools/lab/lab.sh > work/build.log 2>&1 & # the lab, a minute and a half on four cores; meanwhile read
```
Read in this order: this file, `docs/STATUS.md` (what is done and what comes next), the report of your area in `docs/reports/` (the box at its top says what is built; what follows is often the older study), `tools/README.md` for the lab.

## Goal
A full GTA-style game with original content that looks great and still runs well. Skating stays, but it is not the focus. High for gaming PCs, Medium for average ones, Low for built-in graphics and phones; Low is still the whole game.

## What the owner wants (25 December 2026)
- Graphics that are realistic and quick at once, on the PC and on the phone: twelve effects are named in `docs/STATUS.md`, "Next", and they belong everywhere, not in one place.
- Things going on all over the map: events of different kinds, with cars worth looking at that are made for them. A desert is one or two of them, not the subject. Main missions come later.
- Everything gets better on a loop, one thing at a time, across all subjects: how it plays, every gun and how it handles, every car and how it drives, sound, water, buildings, people, animals, land, police, Android, speed. No jitter. Always choose next what a player would notice most.
- Driving is fun: damage shows, but the car still drives; nobody flies out of it in a small crash.
- **No patching.** Find the cause and repair that. Think in the long run, write what an experienced programmer would still like to read in a year, and leave a test behind that would have caught the mistake.
- The work does not stop, and it does not wait for permission. Whatever only the owner can do goes into `docs/STATUS.md`.
- Now and then one or two short plain sentences about what is being done. The owner is not a programmer.

## Rules
1. Never cut a feature because of time. Order the work, do not drop it. If something is impossible, say which and why.
2. Original names, characters, art and text only. Nothing from GTA or any other game, no real brands. Downloaded assets must be CC0, licence page checked, listed in a CREDITS.md.
3. Commits carry the owner's configured git identity only (`tools/dev/commit.sh` sees to it). No co-author or "generated with" lines, and no mention of an assistant or tool as contributor in commits, pull requests or files. Set no other identity.
4. No private data (names, e-mail addresses, local paths, keys) in files or requests.
5. `gridlock.cpp` keeps CRLF line ends. Match its compact style; comments say why.
6. Old save files need not keep loading if a better design needs a new format.
7. Never bring back: outlines or dots round windows, specks on roads, shimmer, heavy traffic, tyres flying off by the dozen, tyre squeal that sounds like yelling, robotic speech.
8. Limits on a GTX 1650 Max-Q at 950 lines: 13 ms GPU, 6 ms CPU, 60 MB more memory than the tag `baseline`, no longer start. Anything costly is paid for by a saving or sits behind a quality tier (`R.tier`).
9. Report honestly what was seen and measured and what was not. After every merge compare pictures by eye before believing a time: a comment once switched off all shadows and made everything look faster.
10. Never push to `main` and never force-push. `main` moves only after a test in the running game, and the owner says when.

## The loop
1. Choose the next thing (`docs/STATUS.md`, "Next", or what looked worst in the last pictures). Read how it works now before writing.
2. Write it. `bash tools/check.sh` finds typing mistakes in half a minute.
3. Build the lab and let it play what you made: `LAB_B=1 bash tools/lab/lab.sh`, then `bash tools/lab/lab.sh <test>`. If there is no test for it, write one (a line in `TESTS[]` of `tools/lab/lab.cpp`), and put what matters as a limit into `tools/lab/suite.inc`.
4. Look at it: `LAB_PICS=dir bash tools/lab/lab.sh <picture test>`, by day, by night, in rain, at Low. Look critically. What is ugly has a cause.
5. `bash tools/lab/lab.sh suite`.
6. Write the report of the area and `docs/STATUS.md`, then `bash tools/dev/commit.sh "message" files...`: it checks what is staged, commits and pushes. Small commits, one improvement each. Every visual commit says what was seen and that its time was not measured.
7. Some minutes later: `bash tools/dev/runs.sh` says whether GitHub's machines agree (the suite, both builds, the app in a real Android).

## Building
- Linux: `bash tools/setup.sh` once, then `bash tools/check.sh` (types only) or `bash tools/check.sh O2` (writes `build/test.exe`).
- Windows: `winget install MartinStorsjo.LLVM-MinGW.UCRT`, then the same script in Git Bash, or `windows\build.bat`.
- Android: `android/README.md`.
- Shaders: `python3 tools/shaders/glsl_check.py gridlock.cpp` (needs `glslc`). `LAB_GLSL=gridlock.cpp` lets the lab take the shader texts from the file, so that a change of a shader needs no build.

## Traps, each of them met
- The lab builds once at a time; a second call waits for the first and takes its result. It deals the one big file out to all cores (`tools/lab/lab.sh`, `dealt`); without the packages `llvm` and `lld` it falls back to one core and takes four minutes. What is changed while it builds is built the next time.
- `run()` in a test only ticks, `play()` also makes the pictures' snapshots. After `run()` things are drawn at old places.
- A test that sets `alone` or `dummy` puts them back, or the next one breaks.
- Processor limits (`suite cost`) break when something else is running on the machine, so the suite plays `sound` and `cost` alone at the end and all other parts side by side. Repeat them when it is quiet. Short pieces of work are timed with `busy()`, which others cannot disturb.
- What somebody does at one single moment is chance: a limit on people takes the mean of many moments (`doing()` in `tools/lab/fair.inc`).
- GitHub's processors round differently, so there chance goes another way. What breaks only there is looked for with other rolls of the dice (`lab zooseeds`), not by building as they build.
- In a scene for `lab see` a height with `~` is above the ground, without it above the sea. Yaw 0 looks along +x, 90 along +z (south).
- `//` in the middle of a long line of shader text swallows the rest of the line; `glsl_check.py` finds it.
- "Not a car" does not mean motorcycle: `VehSpec::two()`, `boat()`, `heli()`, `craft()` say what one is.
- Whatever moves in the world must be in `Snap`, or replays do not show it.

## Several at once
Each works in a git worktree of their own, on a subject of their own, and one leads.
- `bash tools/dev/side.sh <topic>` in the worktree puts it on the branch `side/<topic>`, from the newest state of the common branch. `commit.sh` does not push such a branch. Nobody but the lead pushes, and nobody but the lead writes `docs/STATUS.md`; the others send the lines for it with their report.
- The lead joins on the common branch: `side.sh join <topic>`, a build, the whole suite, a look at the pictures, then a push. Afterwards the other one starts again from there with `side.sh <topic>`.
- Small commits, joined often: what is on a side branch exists on this machine only.
- The cores belong to all: check the types first, put several changes into one build, play single tests and parts of the suite (`suite road kerb`), small pictures, the whole suite once before the report. Limits of `cost` and `sound` count only when the machine is quiet.

## Branches
| Branch | Holds |
|---|---|
| `ccr-6219c4dc-81r04n` | everything: the four graphics branches and all that came after. Work here |
| `main` | the last state that was tested in the running game |
| `gfx-light`, `gfx-city`, `gfx-actors`, `gfx-speed` | older graphics work, all of it merged into the branch above |
| `pictures` | pictures, measurements, source recordings; no code |

Tag `baseline` is the state all line numbers in the older reports refer to. If a machine insists on a branch of its own, make it from `ccr-6219c4dc-81r04n` and merge back into that.
