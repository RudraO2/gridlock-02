# gfx-speed: the budget, the capture tool, savings, spikes, quality tiers

> **State on 24 December 2026: merged, and gone on from there.** The figures below are from the GTX 1650 on the 23rd; nothing later was timed on a graphics card. Built since, with the numbers of a machine without one:
>
> - S1 (e9a9702): the walls that hide the city are sorted by size, the search ends at the first one that is too small. S2 (4cbd8db): people and everything that moves are built on up to four cores, 4.2 to 3.1 ms a picture in Midtown. S4 (de4a9f8): simpler meshes cast the shadows of cars, 1.49 to 1.08 million triangles in Midtown.
> - Spikes, point 2 of section 5 (ef08630): tiles cross to the card in slices of 1.5 MB, those right in front of the player at once.
> - The three qualities (f501af9): table `QUALITY`, chosen by a measurement at the first start; see `../GRAPHICS.md`. The warning about missing shadows is over: the merged branch holds 499f336.
>
> **Tests:** `lab cost [place]` (processor time, calls, triangles), `lab passes`, `lab sizes` (memory by kind of tile), `lab smooth`, `lab hitch [km/h]`; suite parts `cost` (20 limits; only on a quiet machine) and `smooth`. OPTIONS, *Cost of a picture*, shows the real times to whoever plays.
>
> **Open:** S3 (height of light per cell), S5; spikes 1, 3, 4 and 5 of section 5: tiles kept behind the title, teleports that fade instead of waiting, traffic that settles in slices, meshes built while loading.

Status, 23 December 20:40, saved because of the usage limit. The capture tool is repaired, the baseline of the unchanged game lies in `shots/base`.
One saving is built: the depth pass of the walls (40af838). The committed form has passed the syntax check only. Nothing is half done, there is no WIP
commit. Section 9 says where to continue.

**Warning: this branch draws no sun or moon shadows since 01aeeea.** The cause is in cb9b5c7 of gfx-light, which I merged: a comment swallowed the end
of the line in shadowAt that uses the shadow. They found it and told me; I have read the line in my branch and it is so. The fix is 499f336, contained
in cf47270, not merged here yet. Without shadows the compiler drops their reads and the GPU times come out too low (by day about 1 ms, their figure).
Void therefore: every GPU time and picture taken on this branch since 01aeeea, which means the second table of section 4 and the GPU figures in the
commit message of 40af838. Not touched: the baseline in `shots/base`, the clocks of section 2 and the trial on the unchanged game, all taken on c8a28b0.
I had compared pictures of the merged state only with each other and never with the baseline, so I missed it.

Paths are relative to the folder `agents`. Line numbers are those of the baseline gridlock.cpp (c8a28b0).
How sure: **[measured]** came out of the capture tool or a console program; **[read]** follows from the code; **[estimate]** neither.

Branch gfx-speed, newest first:

| commit | what | for the game? |
|---|---|---|
| 4023f05 | helper tools: ab.sh, same.py, clocks | no, devtools only |
| 40af838 | depth pass of the walls, tiles nearest first | yes, but only after step 1 of section 9 |
| 01aeeea | merge of gfx-light up to cb9b5c7 | no: shadows are missing without 499f336 |
| f12fdca, 536eb69 | capture tool | no, devtools only |

## 1. Budget

Hard limits after everything is merged (GRAPHICS.md): 13 ms GPU, 6 ms CPU per picture, +60 MB, start-up not longer.

The unchanged game already breaks the GPU limit at night and in midtown (section 2): 13.3 ms in midtown, 14.1 skynight, 13.9 raintimes, 13.4 carsnight, 13.9 boom_2.0s.
What the others plan to add, by their own estimates from before the building began, nothing of it measured by me:

| area | GPU ms | CPU ms | memory |
|---|---|---|---|
| gfx-light, 14 items, MEDIUM | +.4 to +.7, less than today in rain | +.05 to +.10 | 20 MB |
| gfx-city, 14 items | +.1 to +.4 | 0 | 27 MB, of that 12 to 15 for C7 |
| gfx-actors, 14 items | +.35, ceiling +.7 | +.15, ceiling +.3 | below 2 MB |
| together | +.85 to +1.8 | +.2 to +.4 | about 49 MB |

So the worst places need about 3 ms of savings on the GPU. CPU is tight in busy streets: 5.6 ms in midtown, 5.0 in row.

## 2. Baseline of the unchanged game [measured, one run, shots/base, 1688 x 950, -O2]

| place | GPU ms, 90 % | CPU ms, 90 % | flicker % | place | GPU ms, 90 % | CPU ms, 90 % | flicker % |
|---|---|---|---|---|---|---|---|
| skate | 7.45 / 9.31 | 4.11 / 4.88 | 4.38 | board | 7.96 / 8.27 | 4.07 / 4.45 | 3.97 |
| turtle | 6.64 / 6.96 | 2.32 / 2.59 | 3.65 | person | 6.45 / 6.89 | 2.95 / 3.44 | 3.46 |
| lofts | 6.63 / 6.94 | 3.48 / 5.89 | 3.14 | personnight | 11.87 / 12.28 | 3.53 / 4.02 | 2.62 |
| parkave | 6.86 / 7.20 | 3.54 / 4.22 | 4.27 | car | 6.27 / 6.80 | 3.53 / 4.27 | 3.17 |
| cpark | 7.05 / 7.32 | 1.87 / 2.24 | 2.86 | carnight | 12.60 / 13.08 | 3.70 / 4.29 | 1.54 |
| jersey | 4.65 / 4.75 | 1.79 / 1.93 | 1.85 | row | 7.23 / 7.43 | 4.98 / 5.99 | 3.50 |
| roof | 6.52 / 7.03 | 2.72 / 3.27 | 1.02 | rownight | 11.36 / 11.72 | 4.56 / 5.25 | 1.63 |
| river | 5.45 / 5.52 | 1.76 / 2.02 | 0.32 | cars | 9.67 / 10.19 | 3.49 / 3.93 | 5.07 |
| midtown | 13.26 / 13.74 | 5.59 / 7.02 | 2.51 | carsnight | 13.42 / 14.12 | 3.63 / 4.13 | 2.90 |
| bridge | 7.41 / 7.53 | 1.11 / 1.35 | 0.32 | wall | 6.17 / 6.47 | 2.23 / 2.65 | 4.08 |
| times | 12.82 / 13.34 | 3.98 / 4.61 | 2.52 | road | 5.39 / 5.77 | 3.30 / 3.63 | 2.08 |
| sidenight | 10.90 / 11.31 | 3.26 / 3.67 | 1.45 | shop | 6.47 / 6.74 | 3.79 / 4.28 | 7.59 |
| skynight | 14.08 / 14.79 | 3.05 / 3.62 | 0.73 | shopnight | 11.85 / 12.23 | 3.17 / 3.62 | 3.76 |
| rainday | 8.44 / 8.65 | 3.47 / 3.87 | 4.43 | effects | 8.26 / 8.53 | 4.22 / 4.82 | 4.56 |
| rainnight | 11.64 / 12.20 | 4.00 / 4.38 | 4.21 | boom_0.1s | 12.44 / 13.66 | 5.11 / 6.70 | 2.89 |
| raintimes | 13.87 / 14.42 | 3.94 / 5.13 | 4.50 | boom_0.2s | 12.34 / 12.53 | 4.70 / 5.54 | 2.91 |
| drive | 7.98 / 8.70 | 4.40 / 5.21 | 3.00 | boom_0.7s | 12.34 / 14.20 | 4.99 / 6.22 | 2.94 |
| drivenight | 11.74 / 12.29 | 3.95 / 4.61 | 1.24 | boom_2.0s | 13.88 / 14.36 | 4.62 / 5.00 | 2.93 |
| walk | 6.33 / 6.64 | 4.34 / 4.98 | 3.24 | fly | 7.67 / 9.52 | 4.01 / 5.42 | 0.00 |

The row `fly` is a flight through the streets: middle value and 95 % value, no flicker measured. The figures are as run, at 1595 to 1740 MHz, not set
to one clock. Two runs of one program differ by .1 to
.35 ms GPU and up to .35 ms CPU. Flicker is the share of points that change when the camera moves by 2 cm.

Where the GPU time goes [measured]: the main picture costs 2.5 to 2.9 ms for every full layer by day and 3 to 5 ms at night, and was painted 1.6 to
3.0 times over. Dearest: skynight P_WALL 8.18 ms, painted 2.62 times; times P_BASE 6.43; midtown P_BASE 4.09 and P_WALL 2.23. The rest: last pass .33
to .46, screen reflections .3 and their mixing .3, light in the air .27, occlusion .17 to .30, copies of the shadow maps .32, shadow map 0 .1 to .25 by
day and .44 to .73 at night, resolve .15, sky .1 to .17, glow .1, clear .09.

Where the CPU time goes [measured, copy of the unchanged game with clocks, ms per picture, one run each]:

| step | skate | midtown | times | skynight | row (*) |
|---|---|---|---|---|---|
| hang: up to 400 walls into the Veil (2962) | 1.19 | 1.21 | 1.40 | 1.41 | 1.06 |
| people near (53773) | .45 | .72 | .92 | .08 | 1.59 |
| people far (53782) | .96 | 1.14 | .78 | .54 | .92 |
| brew of the moving mesh (1797) | .36 | .75 | .51 | .13 | 1.45 |
| its upload | .15 | .25 | .22 | below .05 | .49 |
| see for the main picture | .24 | .27 | .31 | .25 | .19 |
| gridLights | 0 | .15 | .22 | .12 | below .05 |
| sortInsts | .05 | .09 | .09 | .06 | .07 |
| all picks together | .11 | .15 | .15 | .11 | .14 |
| CPU of the picture | 4.07 | 5.27 | 4.75 | 3.11 | 6.63 |

(*) row took 4.98 ms in the baseline and 4.52 in another run, so this column is too high. I have not looked for the reason.
New finding: `hang` alone is 1.1 to 1.4 ms in every place, more than half of R.render. sortInsts and the picks, which I had suspected (A7), are small.

## 3. The capture tool

`gfx-speed/devtools/capture`: capture.sh, capture.cpp (the game's side), screenless.cpp (Windows side), shots.txt (places), compare.py, README.txt
(all words of a line of shots.txt). Never merged into the game. It touches no game file: it includes the gridlock.cpp of the worktree it is given.
Run from the folder `agents`:

    bash gfx-speed/devtools/capture/capture.sh gfx-speed -b                      build only (60 to 90 s)
    bash gfx-speed/devtools/capture/capture.sh gfx-speed -k skate -p             one place, with the table of passes and how often it was painted over
    bash gfx-speed/devtools/capture/capture.sh gfx-city -k skate,turtle,lofts    another worktree, pictures in shots/gfx-city
    bash gfx-speed/devtools/capture/capture.sh gfx-light -g gfx-light/gridlock.cpp -n -k midtown     shader texts from the file, nothing compiled
    bash gfx-speed/devtools/capture/capture.sh gfx-speed -x kept.exe -o DIR -k skate      runs a kept program; environment variables pass through
    python -I gfx-speed/devtools/capture/compare.py shots/base shots/gfx-city    table and sheets with before, after, difference
    bash gfx-speed/devtools/capture/ab.sh kept.exe skate,times GV=0 GV=1         one program, several settings, one after the other, one table at 1700 MHz
    python -I gfx-speed/devtools/capture/same.py DIR1 DIR2                       share of points that differ
    gfx-speed/devtools/clocks (README.txt there)                                 copy of the game with clocks between the steps of a picture

Rules built in: holds agents/.lock while it builds and runs, stops when gridlock.exe or test.exe runs (exit code 3) and at 90 s or 1.5 GB in use
(exit code 4), below-normal priority, window never shown, no sound, no input, never opens the saved game.

Repaired in f12fdca: rows of times.csv are replaced by name, a picture takes about 1.5 s instead of 12, no mission markers in free pictures, the state
of the city is put back before every place (midtown and sidenight taken alone, in another group and after eight other places: 0.0 % changed points).
Not checked: ab.sh from its new folder (only `bash -n`; it ran from its old one). No run of the stop for a running game, of -a, of -z or of the word
hud is on record.

Lock: at 20:00 a release failed silently because someone had the folder open, and everybody waited 3.5 minutes. capture.sh now releases by identity
and tries again. `build.sh` of the lead still has the plain rmdir and can leave the lock behind in the same way.

## 4. Savings

### Built: depth pass of the walls, 40af838

Valid: trial on the unchanged game, shadows present, GPU ms as run, one run per column [measured]:

| place | without | walls | walls and boards | place | without | walls | walls and boards |
|---|---|---|---|---|---|---|---|
| skate | 7.42 | 6.88 | 6.90 | times | 12.82 | 11.42 | 11.06 |
| parkave | 6.75 | 6.14 | 6.20 | sidenight | 11.04 | 10.15 | 9.96 |
| jersey | 4.66 | 4.29 | 4.42 | skynight | 13.80 | 7.83 | 8.16 |
| roof | 6.51 | 5.66 | 5.74 | raintimes | 13.89 | 12.51 | 12.35 |
| midtown | 13.23 | 12.18 | 10.76 | carsnight | 13.75 | 11.94 | 11.59 |

So the walls brought .4 to 1.8 ms, and 6.0 in skynight. The order of the tiles was not tried there.

**VOID, no shadows in any column**, kept only to show what has to be taken again: trial on the merged code, GPU ms set to 1700 MHz, one run per column:

| place | without | walls | walls, near first (**committed**) | also boards | also boards, to 60 m |
|---|---|---|---|---|---|
| skate | 6.90 | 6.27 | 5.98 | 6.34 | 5.88 |
| parkave | 6.25 | 5.76 | 5.79 | 5.82 | 5.78 |
| midtown | 11.84 | 10.99 | 11.08 | 10.88 | 10.86 |
| times | 10.24 | 9.34 | 9.42 | 9.26 | 9.25 |
| sidenight | 9.97 | 9.13 | 9.19 | 9.21 | 9.10 |
| skynight | 11.48 | 7.40 | 7.31 | 7.35 | 7.47 |
| carsnight | 11.50 | 9.92 | 9.98 | 9.96 | 9.82 |
| mean GPU | 9.74 | 8.40 | 8.40 | 8.40 | 8.31 |
| mean CPU | 3.85 | 3.97 | 4.12 | 3.98 | 4.09 |

What to know before signing it off:
1. The gain with shadows on the merged code is unknown. Drawing the tiles nearest first showed no gain of its own in the void table, yet I committed
   it with the walls; that has to be tried again as well.
2. CPU rose in six of seven places with the committed variant, by .26 ms on average. That is inside what single runs wander, and the settings always
   ran in the same order, so it is not settled. If it stays, take the sort out again.
3. Pictures with and without the pass: at most .001 % of the points differ, by one step of 255; in skynight one or two points by up to 8. Taken without
   shadows, so to be repeated.
4. The committed form sorts before the mirror for the puddles is drawn, the trial did it after. It has passed `build.sh check` only. It has NOT been
   built or run, and its flicker has not been compared.

### By gfx-light, their own figures (sum of passes), not checked by me

times 12.44 to 9.68, midtown 12.03 to 10.92, skynight 13.37 to 11.89, sidenight 9.99 to 8.96, skate 7.57 to 7.01. They built A2 (mirror, 1bb2f3a),
A5 (reflections from half size, a847019) and, instead of A1, shadow maps in 16 bits (cb9b5c7, only together with 499f336). By their report these figures were taken
before the fault and are valid; night has to be measured again at cf47270. 16-bit maps still have to be looked at for shimmer.

### To build, in this order

| # | where | what | gain |
|---|---|---|---|
| S1 | hang 2962 | 1.1 to 1.4 ms CPU everywhere. Try fewer walls, keeping the result while the camera hardly moves, and a second thread | up to 1 ms CPU [estimate] |
| S2 | Life::draw 53773 to 53805, brew 1797 | people and vertices on several threads ("Hands": a small parallel loop, about three helpers that spin briefly and then sleep, own Mesh per job, fx.feet afterwards on the main thread). Waits for the commit of gfx-actors "People can be built on several processors" | about 1 ms CPU in busy streets [estimate] |
| S3 | lampsOn, gridLights | greatest height of light per cell in the 7 spare bits of the first index (LMAX 480 needs 9; steps of 2 m; mask the index with 511). Agreed with gfx-light, I commit it | unknown, measure at night |
| S4 | cast 3044, map 0 | leave out interiors and small parts; at night the low moon paints map 0 three to six times over | .1 by day, more at night [estimate] |
| S5 | see | .2 to .3 ms CPU; could run beside S1 | [estimate] |

A7 (sortInsts, picks) is dropped to the end: together about .2 ms.

## 5. Spikes [measured earlier with console programs, feel.md 2.1 to 2.5]

Entering play costs 168 to 197 ms, title cuts 47 to 105, respawn and jobs 69 to 97. Nine tenths is waiting for tiles, the rest the reset of traffic.
1. `World::stream` 28296 takes several points to keep: place of the camera, next leg of the title, place of the player or of the saved game.
   Entering play then waits for nothing. Decided by the lead: holding the player's place on the title would cost about 87 MB, more than the
   60 MB allowed, so load it only in the last seconds before it is needed, or free the title's tiles first.
2. Upload at most 4 MB per picture; a tile goes live with its last part (`commit` 28113, GpuMesh::commit).
3. Teleports stay dark until the tiles within 40 m are live and then fade in over .35 s, instead of sleeping (28344; callers 73114, 73133, 73912,
   74156, 57593, 67032, 67077, 67209, 67890, 68525).
4. `Traffic::reset` 63614: place the cars, then 6 of the 170 rounds per step behind the fade.
5. Meshes made at first sight (guns 58102, heads 28652 to 28949, helicopter 59999, signals 65219, harbour 60460) are made while loading.
   Heads and hands are item P5 of gfx-actors.
Arriving at a place in the capture tool: 58 to 219 ms of loading, 5 to 72 ms for the first step of the city, 12 to 46 ms for the first picture
[measured, unchanged game]. Flight through the streets (`fly`), CPU: half of the pictures below 4.01 ms, 95 % below 5.42, 99 % below 6.38, worst
8.53; GPU: half below 7.67, 99 % below 10.14, worst 10.40 [measured]. Title cuts, entering play and replays are not in the tool yet; a mode that
steps game.frame() would show them. `fx.feet` calls W.ground, which keeps counters, so it must stay on the main thread.

## 6. Quality tiers (design)

`R.tier` 0 LOW, 1 MEDIUM, 2 HIGH, read where a pass begins. The field exists on gfx-light's branch (a45559e). Mine: a row in OPTIONS, a new line in the
save file (72615 onwards; unknown lines are skipped, a missing line means MEDIUM, so old saves load), and the choice at the first start from the
measured GPU time on the title (above 13 ms LOW, below 7 ms HIGH; numbers to be tested). The dynamic resolution (`pace` 3103) stays on every tier.

| | LOW | MEDIUM | HIGH |
|---|---|---|---|
| detail of meshes, mirror | as today's `lite` (3101) | today | today |
| G3 street light map | every 3 s | every second | every second |
| G5 sky map | 512, half the steps | 768 | 1024 |
| G7 occlusion | 8 reads | 12 | 16 |
| G9 samples weighted | no | yes | yes |
| G10 wet streets | 14 steps | 22 | 28 |
| G12 soft sun shadows | no | no | yes |
| G13 light in the air by day | no | yes | yes |
| splashes of rain | none | a third | all |
| smoke | one noise read | one | full |
| cloth relief, far halos | off, to 60 m | on | on |

## 7. Agreements

- Areas: cook, partLevels, see, pick, Cull, Veil, stream, NEAR_R, DROP_R, LOD_SIZE, pace and the quality option are mine; render() is gfx-light's, who
  agreed to the depth pass and to my lines in lampsOn and gridLights, and leaves the lines between glClear of the main view and `opaque(scene` alone.
  Section 5 of the game file and its materials are gfx-city's; drawPerson, drawFar, Life::draw, Garage::draw, Fx::emitQuads are gfx-actors'.
- gfx-light: R.tier agreed, field is in a45559e. Their sky map must cost the same in every picture; I judge by the 99 % value as well.
- gfx-city: may add the comparison of m[1] and m[3] for M_FACADE to `near_` in cook (1759). C7: at most .6 MB per near tile on average, 1 MB on the
  worst, in parts that are dropped first.
- gfx-actors: ceiling +.7 ms GPU, +.3 ms CPU, nothing on LOW, told and accepted. They make `static Skin sk` thread_local, turn Skin::circle into a table
  and add peopleMeshes(), in one commit, and send me its hash; the loops in Life::draw are then mine.
- All three have the command line of the tool and know where the baseline lies.

## 8. Judging the others' commits: none judged yet

Promised to gfx-city, one by one: 33042ec (lit windows), c90bb24 (window depth), a076c8a (river), 531813b (road), 01bb64c (pavement).
gfx-actors: 4a524da (car paint), 9967881 and 090fa61 (WIP clothes).
gfx-light: a45559e, 3b15e4c, 7b885ed, 30c9f86, d854e1a, a847019, 1bb2f3a, ef62837, cb9b5c7 with 499f336, 6b2b794, df54216, cf47270.

## 9. Where to continue

1. Merge cf47270 of gfx-light (holds the fix 499f336 and softer reflections; NOT the tip c43283a, an unfinished tone change). They say the lines around
   my pass, lampsOn, gridLights and lampLights are unchanged. Compile, take the pictures and look at them beside `shots/base`: are the shadows there?
   This is also the first real run of 40af838. Then measure again, without the pass, with it, with and without the sort, in alternating order, GPU, CPU
   and flicker. Drop the sort if it costs anything. Put the new figures into the commit message of 40af838 before anyone merges it.
2. Tell gfx-light the result, then S3 as its own commit.
3. S1, the largest single piece of CPU time, then S2 once the commit of gfx-actors is there.
4. Spikes 1 to 5 of section 5, one commit each.
5. OPTIONS row, save line and first choice for R.tier (section 6).
6. Judge the commits of section 8, a table to each author.

Every commit: `bash ../build.sh "$PWD" check` first, then times before and after from the committed form itself. gridlock.cpp has CRLF line endings;
`devtools/clocks/ed.py` replaces text exactly and keeps them.

Helpers outside the worktree, in `../feelwork` (not needed, can be made again): base.exe (unchanged game), gv2.exe (trial WITHOUT shadows, build it again after the merge; variable GV: 1 walls,
2 boards, 4 near first, 8 vehicles, 16 ground; GD: greatest distance of the boards), prof (copy with clocks).

For the lead: `shots` holds about 446 MB (light 157, base 102, city-try 100, gfx-actors 59, gfx-city 20), above the 300 MB up to which your backup copies
pictures. I have not deleted anything of the others.

Nothing of mine is running and I do not hold the lock.
