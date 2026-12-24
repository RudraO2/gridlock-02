# gfx-actors: people, vehicles, effects

> **State on 24 December 2026: merged, and gone on from there.** Sections 1 to 9 are of the 23rd. Since then, seen without a graphics card and **not timed**:
>
> - Lamps of real glass (V2 of section 5): coloured plastic, smooth outside, prisms moulded into the back, dark while nothing shines behind it (2ccb265). Paint is darker under a stronger coat of lacquer.
> - People in the colours of people (debb56e): the orange skin came from a palette made more colourful twice. Clothes duller, as dyes are in daylight.
> - Fire with tongues, explosions that roll, blacken and rise (E3; 65a88f0), and fire that spreads (`wild.md` 2). Foam made of bubbles, muzzle flashes that lie along the barrel (f90f007).
> - People are built on several cores (4cbd8db; section 9 asked whether that works: it does, the thread checker found nothing).
> - Hands lie on what they hold, for the player, the police and the gangs (166a463).
>
> **Open, by how much it catches the eye:** faces, skin and hair (P3, designed in section 7: no mouth line, eyes too wide, hair like a cap); car glass that is too clear (V3); rain that lands (E2); leaves and paper in the wind (E5).

Status on 23 December, 20:45: car paint and clothes are built, seen and measured. Next is faces and skin (P3); its design is finished, no code yet.
To take over, read section 8 first.

"Now" lines are those of the branch gfx-actors at 83c8da2; "base" lines are those of gridlock.cpp at tag `baseline` (c8a28b0).

## 1. State of the branch gfx-actors (worktree agents/gfx-actors, clean, nothing of mine running, lock not held by me)

| Commit | What | Checked |
|---|---|---|
| 4a524da | V1 car paint | seen by day, night and in rain; no fault found, the difference is subtle |
| 9967881, 090fa61 | WIP steps of the clothes | replaced by the next two |
| 42d6311 | Merge of gfx-light d854e1a; folds are painted once at the start | seen by day |
| ac8a4c0 | Clothes complete: fabrics, folds, seams, pockets, ribs, skirts in pipes, seat of the trousers, safety vest | seen by day (row, rowday, rowback, hero, legs, coats, person) and night (rownight, personnight taken, only rownight looked at) |
| 2647f0e | People can be built on several processors: `Skin` in drawPerson is thread_local, `peopleMeshes()` makes all heads, hair, hats, hands, shoes and circles on the thread that paints the folds, before the first picture | syntax ok, built and run by the capture tool; never yet drawn from several threads |
| 83c8da2 | Paint under clear coat runs the lamp loop once | shaders compile, carsnight looked at, no fault found |

Not seen since the last change: clothes in rain (rowrain; the wet line now uses the smooth normal for clothes, which should remove the blocks of different
brightness), clothes far away (rowfar), carsrain. Flicker of clothes has a number only (row 4.48 %, rownight 2.10 %, person 4.08 %), not yet compared with
the unchanged game, because shots/base was taken without -f.

`wip2` is an old branch name, fully contained in gfx-actors; it can be deleted.

## 2. Measured (GTX 1650 Max-Q, 950 lines, tool f12fdca, medians in ms; base = shots/base)

| Place | GPU base | GPU now | CPU base | CPU now | Taken at |
|---|---|---|---|---|---|
| row | 7.23 | 7.98 | 4.98 | 4.53 | ac8a4c0 |
| rownight | 11.36 | 11.80 | 4.56 | 5.32 | 83c8da2 |
| person | 6.45 | 6.78 | 2.95 | 2.89 | ac8a4c0 |
| personnight | 11.87 | 12.36 | 3.53 | 3.62 | ac8a4c0 |
| walk | 6.33 | 7.03 | 4.34 | 4.36 | ac8a4c0 |
| cars | 9.67 | 9.15 | 3.49 | 3.75 | 83c8da2 |
| carsnight | 13.42 | 12.89 | 3.63 | 3.66 | 83c8da2 |
| carnight | 12.60 | 12.39 | 3.70 | 4.15 | 83c8da2 |

These numbers contain the work of gfx-light d854e1a, which is merged. My shaders alone, against the shader text of d854e1a in the same city: row +.26 ms,
rownight +.35 ms GPU, of which P_BASE +.22 and +.34. That was before the lamp loop was halved. CPU differs by up to .8 ms from run to run, so none of the
CPU differences above is proven. Painting the folds takes 19 ms of a second thread at the start; the time of peopleMeshes is not measured. Memory: 2.7 MB.

## 3. What is built, in detail

Paint (now 1212 to 1220, 1249). The turn of the reflected ray from one pixel to the next is measured at the top of main(); the clear coat reflects with a
blur of 1.3 times that turn, between .05 and .40. Lamps are summed once with the gloss of the lacquer (`clear>0.?.12:rough`, 1238); the wide shine of
flakes is taken from the diffuse lamp light.

Clothes, shader (now 1184 to 1211). A cloth vertex that carries a fabric and a girth takes the new branch; all other cloth keeps the old look.

| Byte or value | Meaning |
|---|---|
| parameter | part << 5 + fabric. `enum Fabric` (28877) and `enum Garb` name both |
| glow byte | length round the part in centimetres, read flat, one value for a whole tube |
| roughness byte | how far the cloth is pushed together at this vertex, 0 to 1, interpolated |
| uv.x | turns round the part: outer seam 0, front .25, inner seam .5, back .75 |
| uv.y | metres along the part |

Folds are not noise any more. Noise ridges looked like cracks and scales. `Renderer::clothFolds` (2721) paints them stroke by stroke into `uCloth`, a texture
array of 8 layers, 256 x 256: torso, sleeve, leg and skirt, two layers each. Layer 2k: RG slope of folds that always hang, BA slope of folds of cloth that is
pushed together (128 is flat). Layer 2k+1: R and G hollows of both sets, B height of the first. The table `FB[12]` in the shader holds strength of the folds,
softness, fibres on the edge and darkness of the hollows for every fabric. The slope is laid on the normal with the derivatives Ux, Uy, Px, Py, which are
taken at the top of main(), never inside a branch.

Clothes, C++: `garment()`, `trouserCloth()`, `topCloth()` choose the fabric by the look; `Sec` carries metres and strength; `Skin::cloth()` sets fabric, part
and girth; `limb` (29525) adds folds on the inside of a bend; `turned()` keeps sleeves from spinning round a swinging arm.

## 4. What the pictures still show (weak points, in the order of how much they catch the eye)

1. Faces: no mouth line, wide white eyes with a dot, a dark blob for mouth or beard, no nose from the front. Skin is one orange tone (person, faces).
2. Arms: a bare arm ends in a disc thicker than the wrist of the hand (person).
3. Car windows are far too clear, light seats fully visible (cars, carsnight).
4. Tail lamps are flat rectangles; the amber stripe breaks into pixels.
5. Hair is a smooth cap.
6. Hem of hoodies has notches where rows are pushed off the thighs; a thin dark line near the hem of tees seen from the side.
7. Red paint looks salmon in low sun.
8. Effects: not looked at yet; see the table.

## 5. List and cost (GPU and CPU are estimates unless section 2 has a number)

| # | Item | GPU ms | CPU ms | State |
|---|---|---|---|---|
| V1 | Paint | measured | 0 | done |
| P1, P2 | Clothes, hollow sleeve ends (gfx-light's wider occlusion does the rest of P2) | measured | not proven | done, rain and far to be looked at |
| P3 | Faces, skin, wrists, hair | .03 | saving | design finished, section 7 |
| V3 | Car glass: P_PANE parameter .14 to about .36 for cars, two-surface reflection 2F/(1+F), darker interior, sun band, drops and wiped fan in rain | .03 | 0 | next after P3 |
| V2 | Lamps: M_LENS with prism cells, bowl, dark frame, hot spot; halos through R.halo | .05 | .02 | designed |
| E1 | Smoke, dust, steam with a bright and a dark side, soft contact by uZ | .10, .25 inside a big cloud | .01 | designed |
| E4 | Tyre marks with tread, soft start and end, earth marks on dirt | .01 | 0 | idea |
| E2 | Rain that lands: splashes, spray behind wheels | .08 in rain | .02 in rain | designed |
| E3 | Fire and explosion; no loose tyres | .20 for two seconds | .05 | idea |
| P4 | Details of clothes: belt, pockets, zips, buttons, more prints | .01 | .03 | idea |
| V4 | Bent bumper without black splinters, broken lamps, burnt cars | 0 | 0 | idea |
| E5 | Leaves and paper blowing in every street | .02 | .02 | idea |
| P5 | Detail levels of people by size on the screen; CPU savings in Life::draw and R.dyn.upload (about 2.1 ms for people today) | 0 | saving | meshes at the start done |

Ceiling accepted by gfx-speed: +.7 ms GPU, +.3 ms CPU, nothing on LOW. MEDIUM gets a third of the splashes; LOW no splashes, one noise read for smoke, no
relief on cloth, halos to 60 m. Nothing of mine reads `Renderer::tier` yet, so the relief on cloth is still on everywhere.

## 6. Agreements with the others

- gfx-light owns GLSL_COMMON, shadowAt, ambient, lamps, envAt, the lighting block, sky, post, environment() and render(). Mine in the shaders: FS_SCENE
  ids 11, 17, 18, 23, 24 and 31, the lines after the sum of light that belong to them, P_PANE, folds, crease and bend, VS_PART, FS_PART, VS_RAIN, FS_RAIN,
  RAIN_VERTS.
- NOT YET TOLD to gfx-light: I changed things in its area. `TU_CLOTH` and `uCloth` (1483, 1523, 3481), the thread `fold` at the start of `Renderer::init`,
  `clothFolds`, `makeCloth` and the declaration of `peopleMeshes` before the Renderer; in the lighting block the wet line uses `id==11?N.y:Ng.y`, the lamps
  call takes `clear>0.?.12:rough`, and the sum of light has a case for clear coat.
- NOT YET TOLD to gfx-speed: 2647f0e is the promised commit. `Life::draw` may now build people on several processors; `fx.feet` writes to a list and must stay
  on one thread, in order. Still promised: write GVtx directly from Skin::put and tube, after telling it, before GpuMesh is touched.
- gfx-speed changes the loops of Life::draw on its own branch. My pictures in shots/gfx-actors stay below 60 MB (59 now).
- Hooks: `R.halo(place, colour, metres, dir)`, 1.2 m for a head lamp with dir, .7 m for a tail lamp, none farther than 260 m; `uZ` half-size depth in metres,
  `texelFetch(uZ, ivec2(gl_FragCoord.xy)/2, 0).r`; `uSoft`; `M_LENS` = 31. gfx-light multiplies the glow of ids 16 and 31 at night: I write `emi = alb*em`.
- gfx-city owns section 5 and the noise, wear, wave and leaf pictures. Kit::car, CarSpec, parked, tinCar, tyre marks, debris and falling leaves are mine.
  M_METAL, M_PLAIN, M_PANE and M_GLOW are shared: ask before changing them.
- Never bring back: glowing or dotted outlines round windows, specks, shimmer, heavy traffic, showers of loose tyres.

## 7. Design of P3, faces and skin (nothing written yet)

Faces are painted at the start like the folds, into further layers of `uCloth`, two per face: young man, rough or old man, woman, and one layer for beards.
- Place on the head: the head vertices of a new slot C_FACE carry uv = (z, y) in metres of the head (front half only, plain skin slot elsewhere), so the
  picture lies right on every level of detail, also on the 10 x 7 head of far people. Layer coordinates: `(z/.2+.5, (y+.13)/.27)`.
- Layer A: RG slope (lids, lips, folds beside the nose, forehead lines), B darkness (lash line, lid crease, sockets, nostrils, mouth line), A redness (cheeks,
  nose, chin). Layer B: R brows, G lips, B opening of the eye. Beard layer: R stubble, G goatee and moustache, B full beard, A fuzz at the hairline.
- Bytes: parameter bit 7 = face, bits 0-1 face, 2-3 beard, 4-5 colour of the eyes, 6 mouth moves; glow byte = hair colour, 3-3-2 bits of the square root;
  roughness byte = a number per look for the time of blinking.
- The shader draws iris, pupil and a glint inside the opening, lets the eyes wander a little and blink (from uTime, so replays show the same).
- The balls for eyes, irises and lids and the lofted brows in headMesh (28972) go; that saves about 700 of 1500 vertices per near head. The mesh gets more rows
  between chin and brow and more columns in front: 34 x 24 for level 1. headP (28946): eyeball bulge in the socket, nose width without the jump at y = -.012.
- Skin: mottled redness, nose and forehead shinier, fine pores near, spec about .035.
- Wrists: the last sections of a bare arm become an ellipse of .0245 x .018 m in the frame of the hand (pass its thumb axis as `s1` to `limb`, only when the
  arm is bare); more shape in the forearm.
- Hair as fabric 9: strands along v of the hair sheets, sheen across them.

Lines for this: stamp 28895, headP 28946, headMesh 28972, hairMesh 29022, peopleMeshes 29495, arms 29958, neck and head 30070, shader id 18 at 1221.
Lines for V2 and V3: P_PANE 1171, headlamp 32434, taillamp 32489, glass of cars at base 31974, 32270, 32356 to 32383. FS_PART 1318, VS_RAIN 1339.

## 8. Where to continue

1. Tell gfx-light and gfx-speed the two points marked NOT YET TOLD in section 6.
2. Look at rowrain, rowfar, facesnight and carsrain (my list: `-s "$PWD/shots/gfx-actors/actors.txt"`), and compare flicker with the unchanged game.
3. Build P3 by section 7, look at person, personnight, faces, walk and rowfar, one commit. Then V3, V2 and the rest of the table, one commit each with before
   and after pictures; small sheets of the clothes are in shots/gfx-actors/keep.
4. Pictures, from the folder agents: `bash gfx-speed/devtools/capture/capture.sh gfx-actors -k row,person,cars -p` (at most 5 places; build about 61 s, then
   about 2 s each; it waits for agents/.lock). `-f` flicker, `-g FILE` other shader texts without compiling, `-n` no build, `-o DIR` other folder.
   Compare: `python -I gfx-speed/devtools/capture/compare.py shots/base shots/gfx-actors`.
5. Before every commit: `python -I ../gfx-light/tools/shaders/glsl_check.py gridlock.cpp P_` and `bash ../build.sh "$PWD" check`, both from the worktree.
   gridlock.cpp keeps CRLF line ends; commit with `git -c core.autocrlf=false`.
6. Not read yet: bikes (base 36028 to 37641), gun meshes (58061 to 58120), armoured trucks and helicopter (59936 to 60075).

## 9. Not known

- Cost and look of everything in section 5 that is not marked done.
- Whether drawing people from several threads works; it is only made possible.
- Whether the black splinters come from the dark flange of `bumper` (base 32108): read, not proven.
