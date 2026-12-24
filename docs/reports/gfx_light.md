# gfx-light: light, sky, reflections, glow, tone

> **State on 24 December 2026: merged, and gone on from there.** Section 3 lists what was built on the 23rd, with its measurements on the GTX 1650. Since then, seen on machines without a graphics card and **not timed**:
>
> - Evenings (28d6a94): the sun is a disc of one degree, dozens of times brighter than the sky, orange when low; the sky goes from gold to blue. Below 30 degrees the sky round the sun is blue again with a warm rim (35c37f8).
> - Reflections: `envAt` knows where houses stand on the map; elsewhere what shines sees the open sky (91ab6ea). Lacquer mirrors the windows of the fronts where the sheet metal is flat.
> - Sharpening at half strength (`uCrisp` .065), as gfx-city had asked for: it doubled the flicker of fine ground.
> - Rain and flashes: a lamp almost inside the camera no longer turns the picture into milk (f90f007).
> - The three qualities stand in the table `QUALITY` (see `../GRAPHICS.md`).
>
> **Open:** the change of the tones (G2; its unfinished try c43283a on `gfx-light` was not merged); soft sun shadows on HIGH (G12); the light of an explosion on fronts; everything timed on a graphics card.

Source: the baseline gridlock.cpp (c8a28b0), the four pictures in agents/shots. Line numbers are those of the baseline; on branch
`gfx-light` everything after line 720 sits up to about 85 lines lower. Search by function name.
Costs marked (e) are estimates for 1688 x 950 on the GTX 1650 Max-Q. NOTHING in this file has been measured, and NOTHING that is built has
been seen as a picture yet: the capture tool of gfx-speed was having its first build when this was written.
"Where to continue" is section 9.

## 1. What looks weak, and why

| # | seen in | what | cause in the code |
|---|---|---|---|
| L1 | midtown, s2 | signs, neon and street lamps look like paper: no glow, no light round them | a street lamp's box shines at 3.1 times the exposure, neon 2.2, printed boards .61, shop signs .27 (`em` = 8 x byte x uGain, line 1003). Glow starts at 1.5 and is full at 3.6 (1346), and adds only 9.7 % (1361) |
| L2 | midtown, s2 | dark street under bright signs: no coloured light on pavement, walls, people | only lamps, vehicles, signals and a few landmarks make lights (14338, 28376); shop windows, signs and billboards make none |
| L3 | hells-kitchen | flat day: sunny and shaded side hardly differ, things float | the light from the sky is raised by 1.42/1.33/1.20 everywhere (856); sun to shade is about 3:1 in red and 1.1:1 in blue at 17 h. The same ambient light reaches an alley, a doorway and an open square: only height counts (`open_`) |
| L4 | all | contacts without shade | occlusion reaches .80 m in 12 taps and then multiplies the whole picture, sun, reflections and haloes included (1337, 1355) |
| L5 | hells-kitchen, s1 | empty pale sky; clouds are soft smears without body | two reads of flat noise with one light step (1248-1252) |
| L6 | s1 | the river mirrors nothing and flickers in dashes | envAt puts a brick canyon round open water; rays are scattered per pixel and the 4 x 4 average cannot follow the small waves |
| L7 | all | shiny things show no town: windows, cars and wet roads mirror stripes that stand still | envAt (720) hangs on the direction alone and hides everything rougher than .4 behind one brown |
| L8 | midtown | highlights turn yellow or salmon before they get white, saturated signs clip | tone curve per colour channel (1356), then more contrast per channel (1366) |
| L9 | s1, s2 | the picture is a little soft and edges of bright things stay jagged | the four samples are averaged before the tone curve (glBlitFramebuffer, 3388): one bright sample wins. The picture is drawn at most 1700 wide and only stretched to the window |
| L10 | not in a picture | sun shadows are equally sharp at a kerb and under a tower | one fixed radius per cascade (840) |

Numbers worked out for 21.3 h: sun -15.2 degrees, exposure 1.888, uGain .597, so 1 uGain = 1.13 exposures. At 17.1 h: sun height 30 degrees, sun
{2.62,1.80,1.10}; a wall in the shade gets about {.99,.77,.59}, the sunny one {2.8,2.0,1.35}: ratio 2.8 to 2.3.

## 2. What to do. Order = visible gain per millisecond

Gain 1 to 5 as seen by somebody who plays. GPU per frame where it costs most, (e) = estimate.

| rank | item | gain | GPU ms (e) | memory | state |
|---|---|---|---|---|---|
| 1 | G1 night strength and glow of signs, neon, lamps, screens | 5 at dusk and night | +.03 | 0 | BUILT 3b15e4c, seen |
| 2 | G2 contrast and tone: less flat daylight, curve that keeps the hue and runs to white, weaker vignette, night darker between the lamps | 5 always | 0 | 0 | WIP c43283a, seen by day only, see section 4 |
| 3 | G3 street light map: light of shops and signs on pavement and walls, bounced sun, share of sky | 5 at dusk, night and in the shade | +.12, and .1 to .5 when it is redrawn | 5 MB | design |
| 4 | G4 halos at street lamps, lanterns, signals (vehicles: gfx-actors) | 4 at night, rain | +.05 | <1 MB | BUILT 3b15e4c, seen; the saving in FS_AIR is open |
| 5 | G5 sky: volume clouds in a sky map that also serves every reflection | 5 by day and dusk | +.15 spread, -.10 | 14 MB | design |
| 6 | G6 reflections of the real street | 4 | +.05 | <1 MB | first half BUILT and seen (fronts as tall as the place they are seen from, df54216), real distances open |
| 7 | G7 occlusion: 1.2 to 1.4 m, horizon method, not on sun, halos and reflections | 4 | +.08 | 0 | BUILT 30c9f86, not judged close up |
| 8 | G8 sharpening upscale in the last pass | 3 | +.12 | 0 | BUILT d854e1a, effect on flicker not known yet, see section 8 |
| 9 | G9 the four samples weighted by brightness | 3 | +.15 to .25 | 0 | BUILT 7b885ed |
| 10 | G10 wet streets: reflections filtered at half size | 4 in rain | -.2 to -.3 in rain | 0 | BUILT a847019, cf47270, seen |
| 11 | G11 river: sky and low skyline in the mirror (with gfx-city C1) | 5 on the title | 0 | 0 | envOpen BUILT, used by the screen reflections; the material is gfx-city's |
| 12 | G12 sun shadows softer with the distance from what throws them | 3 | +.3, HIGH only | 0 | design |
| 13 | G13 light shafts by day at low sun | 3 | +.10 | 0 | idea |
| 14 | G14 savings: one light loop instead of two on car paint, cascade choice, lens blur, air pass | 0 | -.3 to -.5 near cars | 0 | light loop, shadow filter, reflections of fronts BUILT; lens blur and air pass open |

Sum (e): +.4 to .7 ms on MEDIUM in a dry night street, less than today in rain; about 20 MB; CPU +.05 to .10 ms per frame; start-up +30 to 60 ms.
Every item is a commit of its own and can be dropped.

### Quality (R.tier: 0 low, 1 medium, 2 high; the option itself belongs to gfx-speed, who alone writes R.tier; read it where a pass begins)
| | LOW | MEDIUM | HIGH |
|---|---|---|---|
| G5 sky map | 512, half the steps | 768 | 1024 |
| G7 taps | 8 | 12 | 16 |
| G8 | off (one read) | on | on |
| G9 | plain average | weighted | weighted |
| G10 steps | 14 | 22 | 28 |
| G12 | fixed | fixed | soft |

## 3. What is built (branch gfx-light)

**a45559e "Light hooks ..."**: checked with glslc (all stages) and `build.sh check`. Never run, never seen.
- GLSL_COMMON: `skyEnv(d,rough)` the sky alone; `envOpen(d,rough)` sky over a low skyline in the haze; `envAt(d,rough,p)` house fronts in world
  metres: a ray from p meets a wall 14 m away along x or z, brick to limestone, upper floors lit by a low sun, windows (lit by uHomes), a band of
  lit shops at night, road below; details fade by the width of the reflection at the wall. `ENV(d,r)` = `envAt(d,r,vP)`.
- FS_SCENE main(): `float ao=1.;` (dims ambient light and reflections) and `float sunv=-1.;` (share of the sun if a material knows it; else the
  lighting block looks it up).
- FS_SSR falls back on envOpen below -1.2 m (water) and on envAt elsewhere.
- render(): half-size linear depth zT is filled between sky and glass and stays bound as uZ; `uSoft` for particles is 1 in the main view, 0 in the
  puddle mirror. RAIN_VERTS stands before VS_RAIN. M_LENS = 31 in enum Mat (family P_BASE). `int tier = 1;` in struct Renderer.
- `R.halo(place, colour, metres, dir)`, VS_HALO, FS_HALO, program haloP, haloVao, haloVb: instanced discs added into airT (half size). Eight depth
  reads per vertex tell how much of the lamp is hidden; minimum radius in pixels with fainter light; wider in fog and rain; clamped at the picture's edge.
  Colour is in the unit of R.light. It has all but gone at `metres`, a tenth is left at .4 of it. lampLights() calls it for street lamps
  ({.95,.52,.21}, 1.5 m). Game::warm draws one so that the program is ready. New GL call glDrawArraysInstanced in windows/gl_functions.inc
  and gl_names.h.

**3b15e4c "After dark signs, neon ..."**: G1 and the rest of G4, checked with glslc and `build.sh check`; never run, never seen.
- Lighting block: `emi` of printed signs (id 6) x 2.8 and lamp glass (31) x 3 at night; M_GLOW: `alb*(em*mix(1.,2.6,uNight)+1.5*uGain)`; video screens
  factor .52 to 1.05 at night. Glass of walls is held below .93 exposures at night, so lit windows can never glow.
- FS_DOWN: glow starts at 1.0 and is full at 2.7 exposures at night (1.5 and 3.6 by day). FS_UP has uK = .85: each wider level a little weaker.
  FS_POST adds .080 by day, .115 at night (was .065 and .0975).
- Halos at lanterns (lanternLights, up to 260 m, {1,.78,.48} x .45, 1 m) and traffic signals (Traffic::drawSignals, .6, .7 m, towards the driver).
These numbers are worked out, not tuned. First thing to look at: do big white signs burn out, do shop interiors (many small M_GLOW parts) get too
bright, are halos of far lamps steady.

Tool: `agents/gfx-light/tools/shaders/glsl_check.py`, untracked on purpose, never commit it on this branch (add gridlock.cpp by name only).
`cd <worktree> && python -I <agents>/gfx-light/tools/shaders/glsl_check.py gridlock.cpp [filter]`: compiles every stage of every program with the
NDK's glslc and compares vertex outputs with fragment inputs, 1.5 s, needs no lock. gfx-city uses it too. The table of scene families is by hand.

### Built after the first pictures (all pass glsl_check.py and `build.sh check`)
| commit | what | cost |
|---|---|---|
| 7b885ed | G9: msCol is a multisample texture, FS_RESOLVE weights the four samples by brightness, brings on occlusion, then air and halos; replaces the blit and the additive copy | .18 ms, instead of .15 + .11 |
| 30c9f86 | G7: horizon occlusion, two slices, 1.4 m, steps 2 + R.tier | +.02 to .03 |
| d854e1a | G8: sharpening in FS_POST (uCrisp .13; off for LOW, VHS and lens blur) | +.10 |
| a847019 | G10 and A5: halfT with mip levels, FS_SSR at tier steps 14/22/28, FS_SSRAVG into airT, FS_SSRMIX | -.15 to -.25 |
| 1bb2f3a | A2: mirror of the puddles coarser; uPlane is -99 without a mirror (before, LITE showed noise in puddles) | -.1 at skate |
| ef62837 | lampsOn(): one loop for paint and lacquer, lights behind a surface left out early, uGridP.w = greatest height any light reaches | -2.0 at times, -.5 to -.7 at midtown and sidenight |
| cb9b5c7 | shadow maps in 16 bits (about 48 MB less), depth ranges 180/360/900/4460 m, bias 5 cm/11 cm/32 cm/.9 m instead of 45 cm | copy cost not measured separately |
| 6b2b794 | shadowTap: four-read tent beyond map 0 and by moonlight | -.1 to -.6 |
| df54216 | envAt works out only what the ray meets; fronts up to 78 m taller from high places | -.2 to -.6 |
| 499f336 | FIX of cb9b5c7: a comment had swallowed the end of the line, all sun shadows were gone. Never take cb9b5c7, 6b2b794 or df54216 without it | |
| cf47270 | FS_SSRMIX reads four points (no more small squares); dry asphalt mirrors less (.62 to .36) and more blurred | about 0 |

Valid measurement (d854e1a against the three savings, shader texts only, sum of passes in ms; checked afterwards that those texts had their shadows): times 12.44 to 9.68, midtown 12.03 to 10.92,
skynight 13.37 to 11.89, sidenight 9.99 to 8.96, skate 7.57 to 7.01. The numbers of the run shots/light/02 (df54216) are TOO LOW: with the
shadows gone the compiler left out their reads. Night has to be measured again at cf47270.
By day with shadows (shader texts of cf47270, GPU ms of the picture, shots/base first): skate 7.45 / 7.25, turtle 6.64 / 6.75, lofts 6.63 / 6.54, parkave 6.86 / 6.76,
person 6.45 / 6.31: about even with the baseline, all improvements included.
What the night costs (trials that switch one part off, before the savings): lamps 3.7 ms of P_BASE at times and 2.2 at midtown; at skynight, P_WALL 8.9 ms:
shadows by moonlight 2.3, reflections 1.9, lamps 1.1, and it is painted over 2.6 times.

## 4. Designs that are worked out but not built

**G2 tone.** ambient() (855): lower vec3(1.42,1.33,1.20) to about 1.05 to 1.1 once G3 brings the bounce, aim at sun : shade of 4 to 5 : 1. Tone: a
small crosstalk before the ACES fit (.90 on the diagonal, .05 beside it) and part of its inverse after it, so that neon turns pinkish white instead of
clipping; keep the warm grade; vignette .50 to .36. Tune on pictures with `capture.sh -g` (shader texts only, no compile).

**G2, the change as it stands (tip of the branch, c43283a, marked WIP).** By day it looks better: more contrast between sun and shade, vignette weaker. To do: judge dusk, night and rain,
lower the night ambient (PA_UP and PA_DOWN in rain at night are {.112,.098,.094}, which makes rainnight a brown haze), then commit. Blocks: old text, ====, new text.
```
<<<<
  return a*mix(vec3(1.),vec3(1.42,1.33,1.20),uPal[16].w)*mix(mix(vec3(.80),vec3(1.08,.96,.82),uPal[16].w),vec3(1.),open_); }
====
  return a*mix(vec3(1.),vec3(1.10,1.05,1.0),uPal[16].w)*mix(mix(vec3(.80),vec3(.90,.79,.67),uPal[16].w),vec3(1.),open_); }
>>>>
<<<<
#define uSunCol uSunC.rgb
====
#define uSunCol (uSunC.rgb*1.15)
>>>>
<<<<
  c=aces(c*uExp*texelFetch(uMeter,ivec2(0),0).r*(1.+.16*uVhs)); c=pow(c,vec3(1./2.2));
====
  c*=uExp*texelFetch(uMeter,ivec2(0),0).r*(1.+.16*uVhs); c=aces(mix(c,vec3(dot(c,vec3(.33))),.12)); c=pow(max(mix(vec3(dot(c,vec3(.33))),c,1.10),0.),vec3(1./2.2));      // very bright colours run towards white as on film, instead of stopping at a flat red or yellow
>>>>
<<<<
c*=1.-dot(vq,vq)*(.50+.22*uVhs);
====
c*=1.-dot(vq,vq)*(.36+.36*uVhs);
>>>>
```
**G9 + G7 order in render().** After glass, particles and rain: air and halos into airT, occlusion into aoT and aoB, then a new pass FS_RESOLVE
into hdr instead of glBlitFramebuffer: four texelFetch from msCol (make it a GL_TEXTURE_2D_MULTISAMPLE RGBA16F instead of a renderbuffer, bind it to
TU_C like msDep, sampler name uMs), weight 1/(1+max(rgb)*uExp), plain mean of alpha (alpha is the mirror strength of wet ground), then times
occlusion (mix(1,ao,.90-.55*smoothstep(.35,1.4,lum*uExp))), then plus airT. This replaces the blit and the additive copy pass, takes occlusion out of
FS_POST (its lens blur then needs 36 reads instead of 72) and keeps it off halos and reflections. The sun shafts stay in aoB.g and in FS_POST. LOW keeps the blit.
**G7.** Two directions per pixel (4 x 4 pattern), two sides, three steps, horizon angles against the view vector, cosine-weighted integral
(vis = sum of len(projN)*.25*(cosN+2h sinN-cos(2h-n))), radius 1.2 m falling off from .4 R, limit .16 of the picture height, off beyond 120 m, blur 4 x 4 as now.
**G10.** Half-size copy of hdr with mip levels (FS_SSR then reads level-1 and hdr needs no mips: saves 4 MB and the big mip chain), the 16-tap
average of FS_SSRMIX moves to half size, full size only four depth-aware taps.
**G8.** In FS_POST a five-tap Catmull-Rom read of hdr in the space c/(1+max(c)*uExp), minus about .12 of the four neighbours, clamped to the least
and greatest of the five taps (a little over: .92 and 1.08), so nothing rings. Off on LOW.

**G3, decisions taken since.** Build in three commits: a) light of shops and signs, b) share of sky, c) bounced sun. One 3D texture RGBA16F 256 x 256 x 8: layers
0 to 3 the light at 1, 6, 16 and 36 m, layers 4 to 7 its mean direction (towards the source, weighted by brightness), so that people are lit from the side
of the window and a wall is not lit by its own sign: light on n = E*(.25*(1-|D|)+max(dot(n,D),0)+.12). Light of a source: L*A*cos/(3.14*d*d+A). Sources are collected in
World::prepare from k->mesh (worker thread), handed to R when World::version changes; one layer per frame, then swap. Bounced sun can ask shadow map 3 whether a wall is lit.
**G3 street light map.** All sources stand still, so it is redrawn only when the window moves or tiles change, not every frame.
1. Height picture: depth from above, 512 x 512 points of 1 m, window snapped to 32 m, drawn like the rain roof (render(), roofTex) but without leaves (FM_CUT) and
   with coarse levels; at most every 60 frames and never in the frame in which shadow map 2 or 3 is redrawn. Two copies: build the new one over 8 to 10 frames,
   then swap; values stand still in the world, so the swap cannot be seen.
2. 256 x 256 points of 2 m, two heights (1.5 and 14 m) as a 3D texture RGBA16F, one trilinear read in the scene shader at p.xz + n.xz*2.5.
   alpha: share of sky = mean over 16 directions of 1/(1+max(tan)^2) with tan from marching the height picture 1.5 to 90 m; points inside houses take the value of
   free neighbours within 2 points; floor about .42 because rooms and passages rely on this light; reaches 1 between 14 and 60 m of height; outside the
   window and below -1 m the old formula stays.
   rgb by day: sunlight thrown back (is the wall that the march meets in the sun? a second march towards the sun; wall colour {.30,.24,.19}, road
   {.16,.15,.14}), renewed in bands every few seconds. rgb at night: soft discs drawn additively, one per light source, times uNight in the shader.
3. Sources: when a tile is prepared (World::prepare, worker thread) walk the triangles with M_SIGN, M_SCREEN, M_SHOPWIN and M_GLOW, group them by 4 m cells and
   facing, a few hundred per tile. Light on a surface at distance d: L*A*cos*.5/(3.14*(d*d+4)). Real shop windows light a pavement 5 to 10 times more than the
   shown brightness says: use a factor of about 6. Sign colours: a small average of each atlas layer (struct Atlas, 3599). gfx-city sends the mean
   colours of shop windows and lit walls when C2 and C9 are in.
4. For roofs a second read may be needed (height of the roof itself), else roofs of 8 to 20 m come out about 30 % too dark.
**G6 second half.** From the same height picture, per 4 m point: distance and height of the walls in +x, -x, +z, -z (march to 64 m), two RGBA8 pictures of
128 x 128; replace the constant 14 in envAt and `top`. Then crossings, parks and quays open by themselves and the lit pavement of G3 can be used as the road colour.

**G5 sky.** Clouds marched from a small 3D noise (made on the GPU at the start) into an octahedral RGBA16F map; a fixed slice of 1/16 to 1/32 per picture
into the map that is not shown, two maps fade into each other, full redraw only when the clock jumps (gfx-speed judges by the 99 % time). Sun, moon and
stars stay in FS_SKY at full size. skyEnv and envOpen read smaller mip levels for rougher surfaces.
**G12.** A second sampler object without comparison on the shadow array for the search of what throws the shadow (needs glGenSamplers, glBindSampler,
glSamplerParameteri in the GL lists).
**G4 rest.** FS_AIR loops over up to 15 lights: with halos in place 6 are enough in dry air (keep 15 in rain and fog).

## 5. Never again
No outline round windows: glow has a start above the brightness of windows and windows are held below it, nothing new takes derivatives inside a branch. No
specks, no shimmer: every new pattern in reflections fades by roughness and distance, halos keep a minimum size, maps move in whole points. Take the second picture
2 cm further on (`nudge=.02`) for every item. What cannot show its worth in the capture tool goes out.

## 6. Phones, for the later phase
| item | on a phone |
|---|---|
| G1, G2, G8 | the same, inside passes that exist anyway; values stay under 60, so 16-bit floats are enough |
| G3 | the best deal there: one small texture replaces lamps in the shader; 256 x 256 |
| G4 | cheap if the lamp test reads a small depth picture that was made for other passes |
| G5 | 512 map in R11F_G11F_B10F, 8 steps, slower renewal; the sky pass becomes one read |
| G6 | two small RGBA8 reads. envAt works with distances up to 1.4e5 m: needs highp |
| G7 | quarter size or left out on the lowest tier: `ao` of the materials and the sky part of G3 stay |
| G9 | the four samples never leave the tile: resolve there; weighting only by running the tone curve in the same pass |
| G10 | needs the finished picture and depth: only on the top tier; elsewhere G6 with a rough mirror |
| depth before particles | a switch of the render target in the middle of the frame makes a tile renderer write and reload everything: must be off there (uSoft = 0) |
| G12 | off |

## 7. Agreements with the others (messages of 23 December)
Mine: GLSL_COMMON without `river`; VS_SCENE without folds, crease, bend; shadowTap, shadowAt, bump, ambient, mirror, puddle, waves; everything in FS_SCENE from
"// ---- lighting" down except the skin and paint lines (1202 to 1207); FS_SKY, FS_LINZ, FS_SSR, FS_SSRMIX, FS_AIR, FS_HALO, FS_COPY, FS_METER, FS_AO, FS_BLUR,
FS_DOWN, FS_UP, FS_POST; Env, SKY, environment, gridLights, airLights, lampLights, makeTarget, resize, render; colour and strength of every lamp, of M_GLOW and of signs at night.
- gfx-city: materials of section 5 and their helpers, `river`, noise, wear, wave and leaf pictures; report gfx_city.md, no objection from me.
  They write emi and alb below 1 and keep the mean of lit windows; they merge a45559e; they set ao and sunv. Wheel tracks (C4) get roughness .70, so ENV shows
  there. They owe me: mean emitted colour of a lit office wall, a lit apartment wall, a shop window at night (after C2 and C9). They use glsl_check.py read-only.
- gfx-actors: ids 11, 17, 18, 23, 24, 31, P_PANE, folds, crease, bend, particles, rain; report gfx_actors.md. All four requests are in a45559e;
  told them to drop their own canyon because envAt has it for everybody. They call R.halo for vehicles themselves and write emi of lenses as alb*em.
- gfx-speed: cook, partLevels, pace, see, pick, Cull, Veil, stream, the OPTIONS row; writes R.tier; anything sized by the tier goes through resize().
  render() is mine, they send wishes with measured gain. New shader texts are called FS_xxx, one framebuffer per pass, one program per purpose, then the
  tool lists them by itself. New GL calls that do work must be told to them (glDrawArraysInstanced is).
- Hooks are taken with `git merge --no-edit <hash>`, not by cherry-pick.

## 8. Seen and not seen
Seen in pictures of the capture tool (before in shots/base, after in shots/light): halos, glowing signs and wet streets at times, raintimes, rainnight, midtown (clearly better);
skynight (lit windows are mirrored in glass again); turtle at 499f336 with sun shadows back and smooth; soft reflections at times and raintimes.
Not seen: anything at night, dusk or rain at the final commit cf47270 (shadows were missing in shots/light/02); contacts of shadows and occlusion close up (person, row, car); acne from
the smaller bias on people and cars; the river with gfx-city's material; LOW and HIGH; the real game; anything in motion.
Pictures of times and raintimes in shots/light/t2 and t3 were taken before 499f336, so they lack shadows by moonlight; the day pictures there have them.
Open doubts: flicker (-f) was higher in shots/light/02 than in shots/base (skate 4.4 to 6.3, turtle 3.6 to 4.8 %), but that run had no sun shadows, so it says nothing
about the sharpening. Measure cf47270 again, then uCrisp 0 against .13 with -g. Rainnight is too brown and flat; the sun at bridge is a pale flat disc (G5).

## 9. Where to continue
Branch gfx-light: finished work ends at cf47270, which is the hash to merge; the tip c43283a is the unfinished tone change, marked WIP. Tree clean (devtools/still is never committed). Nothing of mine runs, no lock held.
1. Build and take pictures at cf47270: from the folder agents `bash gfx-speed/devtools/capture/capture.sh gfx-light -f -p -o shots/light/now -k times,sidenight,skynight,midtown,rainnight`,
   then `-n` with raintimes,rainday,person,row,carsnight and river,bridge,roof,walk,drivenight. Compare with `python -I gfx-speed/devtools/capture/compare.py shots/base shots/light/now`. Look at contacts and acne.
   `-g FILE -n` works: shader texts from another copy of gridlock.cpp in seconds. Keep shots/light below 60 MB.
2. Finish G2 on top of c43283a: look at dusk, night and rain, lower the night ambient, move the factor 1.15 of the sun into environment(), commit.
3. G3 in three commits, then G6 second half, G5 with a real sun disc, G12, G13, FS_AIR with fewer lights.
4. gfx-speed adds on top of ef62837: a depth-only pass of the big walls before `opaque(scene, VP, v.eye, fw, fh, inMain);` (leave the lines from the glClear of the main view to it alone) and
   the reach of lights per cell. Merge their commits when they say so.
5. gfx-speed merged cb9b5c7 in 01aeeea, so that branch has no sun shadows and its times since then are too low, until it merges cf47270; told on 23 December.
   gfx-actors (at d854e1a) and gfx-city (at a45559e) hold none of the faulty commits. Not told yet: gfx-actors, that the clear-coat line no longer calls lamps() but uses `lc` from
   lampsOn; both, that the next hash to merge is cf47270 or later.
6. A patch that ends in a `//` comment in the middle of a line kills the rest of that line and still compiles: look at every such line.
