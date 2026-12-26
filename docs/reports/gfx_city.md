# gfx-city: buildings, streets, water, trees, shops, signs

> **State on 24 December 2026: merged, and gone on from there.** Newest first: section 12 (the city beyond the map), section 11 (evening of the 23rd), section 10; sections 1 to 9 are the study and the first steps. Since section 11, seen without a graphics card and **not timed**:
>
> - **Water** (e7e296e): a picture of tens of thousands of waves, made once by a Fourier transform and laid over itself in three sizes; crests hide troughs from close by; the screen's reflections only add what stands before the sky. The pond mirrors its trees. Ships leave wakes that carry (`craft.md`).
> - Wood says how it was cut: planks, staves, one piece, deck, pole, bark (8157a25). Ships have plated hulls with seams, rust and weed (56472db). The windows of New Jersey have curtains instead of steps (`paneUV`).
> - Nets and chain link fade to a veil at four pixels, before they beat with the screen (5cfbb0e).
> - The land beyond the river: `wild.md` 3.
>
> **Open:** baked brick (C10), neon that keeps its width far away (C11), street furniture (C14), cars in the streets of Queens.

State of 23 December, 18:25: C1, C2 and C3 are built and committed, C4 is designed but not written, the rest is designed. No picture of any
of it has been seen yet. Sections 6 to 9 hold what is built, what is agreed, the worked-out designs and where to continue.

Source: gridlock.cpp at tag `baseline` (c8a28b0), pictures in agents/shots. Line numbers in sections 1 to 4 are those of the baseline.
Costs marked (e) are estimates from operation, texture and triangle counts at 950 lines on the GTX 1650 Max-Q; nothing here has been
measured yet. gfx-speed's capture tool decides.

## 1. What looks weak, and why

| # | seen in | what | cause |
|---|---|---|---|
| W1 | s1 (title) | the river is brown and blue dash noise, no calm water, hardly any shore | it reflects `envAt` (720), a brick street canyon 30 degrees high (1127); all three wave layers have the same strength everywhere (754) |
| W2 | midtown, s2 | lit windows are equal pale yellow stickers | far value `b*uGain*.36` is one brightness for every lit room (896, 903, 1043) |
| W3 | all | walls above the shops are flat | the whole wall above the ground floor is one quad (11531, 12468, 12484); jambs and glass get no occlusion and no shade under the lintel (1024-1038); mouldings exist only for tenements (12292) and as one plain strip (12302) |
| W4 | midtown | every bay and every floor of a building is the same | period 3.2 x 3.4 m without any variation but blinds (1013); the shader does not know where a wall begins, ends or stops |
| W5 | hells-kitchen | the road is smooth grey-brown clay | relief fades out at 6 mm per pixel (1086), so beyond 5 m only soft blots are left; grain is read 1.2 mip levels too soft (1068); wheel tracks +9 % and drip line are too weak to read (1077); no gutter, no seams |
| W6 | hells-kitchen | the pavement is one pale sheet, the kerb cannot be seen | joints 1 cm wide of -60 % fade to nothing by 8 m (1088); kerb 0xa09a92 and top 0xb4aca0 have the same tone (13148); no trowelled border round the flags |
| W7 | hells-kitchen | trees are sparse balls on thin poles | 430 cards on 9 branches spread evenly (6498, 13754), no dark inside, one smooth trunk of 5 parts; three prototypes of one shape |
| W8 | hells-kitchen | shops look like toy boxes by day | rooms are lit by `tone*uGain*(.34+.50..)` at noon as at night (963); primary ink colours (878); the glass mirrors only .10 (1104) |
| W9 | midtown, s2 | street lamps, neon and signal heads | neon tubes thinner than a pixel; sign lamps are plain blobs (11637); the housings of traffic lights turn lime because their own lamp lights them (10716) |
| W10 | s1 | roofs | the same red-brown tank on 4 of 5 taller houses (12341), flat tar (1177), hardly any machinery on big roofs |
| W11 | s1 | far trees | crowns of four cards in pure yellow and orange (621, 13793), "popcorn" |
| W12 | hells-kitchen | plain walls | brick pattern is gone at 10 m, what is left are blurred blots (1054) |

## 2. What to do. Order = visible gain per millisecond

Gain 1 to 5 as seen by somebody who plays; GPU per frame at the place where it costs most.

| rank | item | gain | GPU | memory, start-up |
|---|---|---|---|---|
| 1 | C1 river: open sky instead of the canyon (hook envOpen), calm slicks and gust fields that move, bigger waves only where the wind bites, shallow and foam zone at the quays, piles and ships keep their foam | 5 on the title and the shores | 0 or a saving: envOpen has no window grid (e) | 0 |
| 2 | C2 lit windows: brightness per room over a range of 1 to 6 with few strong ones, light falls off from the lamp under the ceiling, back rooms dim, coloured curtains, television blue, a silhouette now and then, stairs and corridors lit floor by floor in offices; the far average keeps the same mean so that nothing pops | 5 at dusk and night | +.02 ms (e) | 0 |
| 3 | C3 depth of the windows: occlusion in the reveal, a shaded band under the lintel, darker glass edge, frames with their own shade, panes that lean a little differently and so break up the reflection | 4 | +.03 (e) | 0 |
| 4 | C4 road: lanes with polished, slightly shiny wheel tracks, dark oil middle, seams every lane, tar snakes, crisp cuts, gutter with dust and leaves, more difference between old and fresh blocks; relief that lives to 25 m instead of 5 | 5 by day | 0 (e): the reads it needs replace others | 0 |
| 5 | C5 pavement: granite kerb in its own tone with joints, steel edge at corners, gutter strip, trowelled borders, replaced flags, dirt along the walls, cellar doors, tree pits | 4 | +.01 (e) | <1 MB |
| 6 | C6 composition of facades: the generator tells the shader how many bays and floors a wall has (free byte in the vertex: bay count next to the style, floors in the roughness byte that this material does not use). With that: base, shaft and crown, corner piers and quoins, a top floor of its own, belt courses in the right places, narrow stair and bathroom windows, arched heads, blind bays; four variants per style from the building's hash | 5 | +.05 (e) | 0 |
| 7 | C7 real relief on upper floors: string courses, cornices of three kinds, brick piers of the lofts, ribs, sills and lintels up to the sixth floor, window hoods, balconies on some post-war blocks. Long pieces cost 6 to 10 triangles each and cast real shadows | 5 | +.10 to .20 with shadows (e) | at most .6 MB per near tile on average, 1 MB on the worst (limit of gfx-speed) |
| 8 | C8 trees: branches that fork, leaves in clumps with dark insides and light rims, five species of a New York street with their autumn colours, thicker trunks with bark patches, iron grates and pits, litter under them; far crowns in the average colour of the near ones | 5 | 0 to -.1: fewer, better used cards (e) | <1 MB |
| 9 | C9 shops: by day the room is dimmer and the street is mirrored in the glass (.10 to .22), goods in packs with printed fronts, calmer walls, lamps that show; at night as now | 4 | 0 | 0 |
| 10 | C10 plain walls: brick and block that keep their courses to 40 m through a baked, properly filtered picture; painted old advertisements, bricked-up windows, patches of new brick, drain stains from the parapet, soot under ledges | 4 | -.05 to 0: one read instead of two hashes, four noise reads (e) | 6 MB, made on the worker threads while the sign painter runs |
| 11 | C11 signal heads, sign lamps, neon that keeps its width at distance (with gfx-light) | 3 | 0 | 0 |
| 12 | C12 roofs: gravel, seams, patches, ponds; tanks on half as many houses, in four woods and two sizes, some with a painted name; chimneys, ducts, skylights, sheds on big roofs | 3 | +.02 (e) | 2 MB |
| 13 | C13 far view: same mouldings, tones and tree colours as near, so that the change at 150 to 230 m is not seen | 3 | +.02 (e) | 3 MB |
| 14 | C14 street furniture: grates, covers, hydrants, bags, crates, newspaper boxes: wear and second colours; parking marks, worn lettering | 2 | +.02 (e) | <1 MB |

Sum (e): +.1 to .4 ms GPU, about 27 MB, CPU per frame +0 (nothing here runs per frame), building a tile +10 to 15 % on the workers.
Everything is one commit, so any of them can be dropped. C7 and C12 get their amount from the quality option if gfx-speed adds one.

### Details that others need to know
- Shader: only my branches in FS_SCENE and my helpers. New material ids of mine start at 32 (31 is M_LENS of gfx-actors).
- `ao` hook of gfx-light: set in the reveals (C3), under cornices, in tree pits and along the foot of walls.
- C6 writes `param = style*32 + bays` and `rough = floors` for M_FACADE. `cook` (1759, `near_`) merges points of neighbouring facades
  when colour and uv agree; it then also has to compare m[1] and m[3]. gfx-speed agreed: I add it myself, for M_FACADE only.
- Emission table of gfx-light: C2 keeps the mean of all lit windows, changes their spread only. C9 lowers M_SHOPWIN by day (factor .5 at noon,
  1 at night). C11 leaves the average colour of M_GLOW alone.
- C8 replaces `tree()` and the three prototypes, props keep mass, radius and height.

## 3. Never again
No outline round windows: relief is still applied once after the branches (1185), nothing new takes derivatives inside a branch.
No light specks on roads: grain only darkens, and all patterns are filtered by the pixel footprint. No shimmer: every new line uses
`pline`, `bar`, `inside` or a mip-mapped picture; the capture tool's second picture 2 cm further on is compared.

## 4. Agreed borders (messages of 23 December)
gfx-actors: people, vehicles, bikes, effects, material ids 11, 17, 18, 23, 24, 31, clear panes (P_PANE). gfx-light: everything from
"// ---- lighting" down, GLSL_COMMON, both hooks, night strength of signs. gfx-speed: cook, partLevels, culling, stream, pace, quality option.
Mine: section 5, its materials and the noise, wear, wave and leaf pictures; I say so if a channel changes its meaning.

## 5. Places for before and after pictures
skate block 47th Street by day; Midtown avenue at dusk; Times Square at night; waterfront from the title; Turtle Bay brownstones (1723,1.7,16)
looking east; Garment lofts (-190,1.7,840); Park Avenue slabs; Central Park; New Jersey; roof at 60 m; Midtown at night in rain.

## 6. What is built (old list up to C3; the full one is in 10.1)

| commit | item | what it does | checked |
|---|---|---|---|
| 33042ec | C2 | `watt()` (903) gives every room .5 to 3 times the mean strength, one on average; a pool of light round the lamp in flats, a gradient under the ceiling in offices; 26 % of the dark rooms get a weak light through their door; curtains in 8 colours, drawn apart, to one side or shut; dark green shades; a person in 7 % of the lit flats close by; the same strengths in curtain walls | shaders compile, syntax ok |
| 54a47f8 | merge | hook commit a45559e of gfx-light: `envOpen`, `float ao=1.;` (1022), `float sunv=-1.;` (1023) | shaders compile |
| c90bb24 | C3 | `ledge()` (920) and the facade branch (1027 on): reveals get darker with depth, more so under the lintel; sills throw a shade on the wall by sun and by daylight; the sun reaches into the reveal as far as its angle allows; a reflection that would leave through the reveal shows the wall instead of the street; upper and lower sash lean apart and the upper throws a shade; `windowCol` has a new last argument `occ`; facades use one shadow lookup instead of two (`sunv=sh`) | shaders compile, syntax ok |
| a076c8a | C1 | `river()` (762): gust fields and long slicks scale the short waves, the widths feed the glitter; the reflection uses `envOpen` (1152) | shaders compile, syntax ok |

Not seen and not measured: all of it. Size of the wall shader rose from 117,872 to about 137,300 bytes of SPIR-V, of the ground shader from
98,552 to 102,240; the saved shadow lookup should pay for most of C3 (belief). Points to look at first in the pictures:
- C2: does the strongest room (3 times the mean, times `glint()` far off) burn out at night; do the coloured curtains look cheerful instead of
  worn; is the person's outline too crisp; does the far mean (`far`) still match the near one at 150 to 230 m.
- C3: strength of the sill shade (.42) and of the reveal (.40 at the bottom); fire-escape fronts set `sunv=sh` as well.
- C1: width of the slicks (threshold .54 to .64) and whether `envOpen` is too even at dusk; the foam at the quays was left as it was.

## 7. Agreements reached
- gfx-light (branch gfx-light, a45559e is merged): owns GLSL_COMMON, everything from "// ---- lighting" down, night strength of signs. `ao` dims ambient
  light and reflections, not sun and lamps. `sunv` is used when it is 0 or more. ENV is added for roughness below .86: if the wheel tracks of C4 look
  wet by day, tell gfx-light, do not change it. It wants three numbers after C2 and C9: mean emitted colour (linear, before uGain) of a lit
  office wall, a lit apartment wall and a shop window at night. Not sent yet. Keep emission and albedo below 1.
- gfx-actors: border as in section 4, no objection. Falling leaves and paper are theirs, leaves lying on the ground are mine. New trees keep mass, radius, height.
- gfx-speed: I may add the m[1]/m[3] comparison to `near_` in cook (now line 1801), for M_FACADE only. Limit for C7: .6 MB per near tile on average,
  1 MB on the worst one, all of it in the level that is dropped first (P_WALL parts beyond 60 m), never in the far tile unless it changes
  the outline. A near tile uploads about 7 MB today and that upload is the hitch at a teleport. gfx-speed measures the branch.
- Capture tool: `bash "<agents>/gfx-speed/devtools/capture/capture.sh" "<agents>/gfx-city" -k skate,turtle,...` (README.txt and shots.txt beside it,
  compare.py puts two folders side by side). At 18:25 it was still being built; gfx-speed writes when it works and puts pictures of the unchanged
  game into shots/base. It builds with -O2 and takes the shared lock by itself.

## 8. Worked-out designs that are not written yet
Line numbers here are those of a076c8a.

**C4 road (1092 to 1111).** Read the whole texel once: `n0=texture(uNoise,p*.045)`, `n1=texture(uNoise,mat2(.8,.6,-.6,.8)*p*.23+.4)`; `.r` is what `l` and `q` are now,
`.b` is grain with texels of 43 mm and 8.5 mm, for no extra read. The present grain has texels of 1.15 mm and is gone after 3 m, that is why the road looks like clay.
- `show=1-smoothstep(.006,.030,fg)`; `grit=(1-.34*smoothstep(-.02,.40,.5-n1.b)*show+.09*show)*(1+.26*(n0.b-.5))`, multiplied into both branches. Drop the two bright
  aggregate terms (`a+=.05*...` 1095 and `a+=.028*...` 1101). The skate block becomes neutral: (.092,.0925,.093).
- Base of the city: fresh (.044,.045,.048) to old (.096,.095,.092) by `age*.7+.3*big`.
- Wheel tracks: `trk=smoothstep(.48,.10,abs(ln-.78))*(.55+.9*ns(vec2(s*.013,floor(t/3.5+.5)*.21+.6)))`, albedo +13 %, roughness -.20. Drip line -26 %, stronger where
  cars wait: `go=av?abs(sz)-6:abs(ax)-8`, `wait=smoothstep(26,6,go)*smoothstep(2.5,4.5,go)`.
- Cuts: crisp edge (wobble `(q-.5)*.022`, softness .008+fg), cover .92, dark (.038,.039,.042) or, for one in four, pale (.116,.114,.109), tar line 4 cm wide along the edge;
  a second kind across half the road from the main to a house: cell 23 m along s, chance .38, half width .30 to .65.
- Seams: avenue `jd=abs(fract(t/3.5-.09)-.5)*3.5`, street `jd=abs(t-.25)`, hairline -40 %, sealed with tar over some stretches. Tar roughness about .62.
- Gutter: dust (.110,.098,.080) in the last half metre before the kerb, leaves in clusters there and nowhere else on the road.
- Relief: add `(n1.b-.5)*.6*(1-smoothstep(.003,.0085,fg))-ck*.7+seal*.35` to `bh`, keep bk=.0042. Paint: times grit, thinner in the wheel tracks.
- Leaves: helper `vec4 litter(vec2 p,float many,float fg)` beside `puddle` (873): cells of 17 cm, one turned leaf of 8 by 4 cm per cell, `abs(d.y)-.12*(1-d.x*d.x*14.8)`, colours ochre,
  yellow, brown, red-brown, faded out at 2 to 7 cm per pixel to its mean cover. Use it in the gutter, on pavements and in the grass (1158).

**C5 pavement (shader 1112 to 1117, `pavement` 13242).** Top 0xa5a19b instead of 0xb4aca0, ramps 0x98948e, kerb a blue-grey granite 0x8a8b8d; its joints every 2.4 m come from the
stone branch already. Read `.b` of `p*.31` for a pitted surface, trowelled border 5 cm wide at `max(cf.x,cf.y)>.467`, 9 % new flags without gum, cracks and stains. Dirt along the
wall cannot be done from the map position, because avenues have three widths (8, 11, 13 m): do it at the foot of the wall instead. uv of the pavement is free (the shader uses vP.xz).

**C6 composition.** In the shader `pb=int(par*255.+.5)+1, st=pb>>5, nb=(pb&31)-1`: all old values k/8.f decode right, nb 0 or less means unknown. New param byte style*32+bays (1 to 20,
more = unknown). Roughness byte = number of the top floor, 128 and more = unknown (old .9 and .85 give 230 and 217). Bay number is `mod(id2.x,20.)`, because u is seed*64 + x. Written in
`windows()` (11625; k = scale of a bay, v = 2F-G). Then corner piers, base, shaft and crown, belts, attic floor, arched heads, narrow stair and bathroom windows, lintel
kinds, four variants per style from the hash `bh`. All uses of M_FACADE and M_CURTAIN outside `windows()` pass style/8 and stay valid.

**C7 relief** in `raise` (12516), `roof` (12357), `windows` (11625): modelled pieces must use the same bay scale as the uv. Piers, belts and cornices 6 to 10 triangles each, sills and lintels
to the sixth floor about 20 per window; stay under the limit in section 7.

**C9 shops** (`interior` 936, glass 1127): room light times mix(1.,.5,day), mirror share .10 to .22 by day, calmer `pack` colours (887) and walls.
**C10 plain walls** (1075 to 1080): baked brick and block picture made on workers while `World::init` paints signs. **C11** `housing`, mast arms, `cornerLamp` (10860), sign lamps. **C8**, **C12** to **C14** as in section 2.
Autumn: the three tree props are 0xb7a52a, 0xd99a1e, 0xc8761c.

## 9. Where to continue (old; go by 10.5)
1. Worktree agents/gfx-city, branch gfx-city, at a076c8a. Read BRIEF.md and GRAPHICS.md first. Merge a newer commit of gfx-light only by hash with `git merge --no-edit`.
2. Look whether the capture tool works (README.txt beside it, a message of gfx-speed, pictures in shots/base). Take pictures of this branch at river, midtown, times, turtle, lofts, parkave, roof and
   sidenight, compare with shots/base, correct C1 to C3 with small follow-up commits. Conditions for a run are at the end of GRAPHICS.md.
3. Build C4, then C5, C6 with the `near_` line, C7, C8, C9 and so on, one commit each, pictures before every commit.
4. After C2 and C9 are confirmed send gfx-light the three numbers. Ask gfx-speed to sign off the cost.
5. Review the commits of the others (gfx-actors cc5d62d is there), answer objections.

Tools: `python tools/city/rep.py gridlock.cpp < patch` replaces exact text and keeps CRLF (blocks `<<<<` old `====` new `>>>>`, each old text must occur once).
Shader check, one second, no lock: `python -I "<agents>/gfx-light/tools/shaders/glsl_check.py" gridlock.cpp [P_WALL|P_GROUND|...]` from the worktree. Then `bash ../build.sh "$PWD" check`.
Comments in shader lines: a `//` comment swallows the rest of its line, so put it at the end or on a line of its own.

## 10. State of 23 Dec, 20:40. Newer than sections 6 to 9 wherever they differ

### 10.1 What is on branch gfx-city (worktree agents/gfx-city, nothing uncommitted)
| Commit | Item | Seen in pictures | Verdict |
|---|---|---|---|
| 33042ec | C2 lit windows | day, dusk (midtown), night (skynight) | better: every room its own strength, no pale stickers of one brightness |
| 54a47f8 | merge of gfx-light a45559e | same | costs +.95 ms of P_WALL at skynight by itself (8.19 to 9.14), +.27 at midtown |
| c90bb24 | C3 depth of windows | day, night | clearly better |
| a076c8a | C1 river | river at 18.75 h only | clearly better; not seen at night or in rain |
| 531813b | C4 road | skate, turtle, parkave, lofts, midtown | clearly better than the smooth beige sheet |
| 01bb64c | C5 pavement and kerb | same | better |
| c0c5461 | road greyer, fine stones, fewer reads; glass skips the wall | turtle, parkave, midtown | better: neutral grey, no maze |
| 897df8d | C6 composition of fronts, bays that fit small houses | turtle, parkave, lofts, river, midtown, skynight | clearly better (belts, arched crowns, corner stones, stone bases, pairs). Its last two repairs (row of bright dots between reveal and glass, reveals in the colour of the bricks) have NOT been seen |
| 0fe4322 | WIP leaner facade shader | not seen, not measured | shaders compile (glsl_check all good); nothing more is known. Drop it if it looks worse or saves nothing |
C++ of 897df8d was built and run at 20:21; after that only shader texts changed. `build.sh check` has not been run on the last two commits.
NOT done for any commit: rain, night in a street (times, sidenight, shopnight), flicker test (-f), far view from roof and jersey, park paths, ramps, piers and New Jersey courts with the new road tint.

### 10.2 Cost of the fronts (P_WALL, GPU ms at 950 lines, base / 897df8d)
turtle 1.58 / 2.14, parkave 1.86 / 2.78, river .79 / 1.09, midtown 2.24 / 3.19, skynight 8.19 / 11.95. P_GROUND now +.06 to +.22 (midtown), about nothing at night.
Too dear at night: the agreement with gfx-speed is that my commits cost nothing at skynight and midtown until its depth pass is there. Where it goes, found by leaving parts out (P_WALL at skynight / midtown; the first group from 11.75 / 3.16 before the last two repairs, light and curtain walls from 11.95 / 3.19):
- curtains and rooms (`windowCol`) 1.6 / .3; reflections in panes (`ENV`, `envFar`) .8 / .15; all glass of fronts 3.1; the wall round the glass 2.1; `compose` bytes and belts .6; curtain walls (id 28) 1.1 / .5
- light at the end of the shader (gfx-light's part) 3.3 / .9, of that `lamps()` 1.05 / .4. Worth proposing to gfx-light: rough walls without sun need no sun highlight (D, G, F), and walls far above the street no lamps.
- without glass and wall of the fronts 6.8 / 2.1 are left: reading the bytes, curtain walls, plain walls and the light at the end.
0fe4322 attacks the first four: covering before the room, room skipped when nobody can see it or when it is dark at night, bricks only to 60 m, grain by an own level of the noise, real reflections only below fw .10, corner stones and ledges only where they are.

### 10.3 Things the others must know (messages NOT sent yet)
- gfx-light: VS_SCENE has a new line for m==29 (`vId|=int(aC.w*255.+.5)<<24`), P_WALL returns early for pure glass right before "// ---- lighting" (lamps' highlight times .5 is kept), emission of ids 28 and 29 is forced to 0 because the byte carries compose(); its merge costs .95 ms at skynight; the two proposals above.
- gfx-speed: `near_` in cook has two new comparisons, one for M_SIDEWALK (01bb64c), one for M_FACADE (897df8d: bytes m and c[3] must not be merged); ask for sign-off after the lean shader is measured.

### 10.4 Bytes of an M_FACADE vertex (897df8d)
param = style*32+min(bays,30); c[3] = bay width, 1+b*.016 m (255 unknown: 3.2 m); m[1] = number of the top floor (128 and more: unknown); m[2] = compose(): bits 0-1 floors of the stone base, 2 corner stones, 3-4 crown (0 none, 1 belt under the top floor, 2 with arched windows, 3 two such floors or a plant room), 5 narrow stair windows, 6-7 kind; uv.x = seed*128 + true metres. `baysOf`, `compose` stand after `wallOf`; the shader block begins at `if(fac){` in FS_SCENE.

### 10.5 Where to continue
1. `cd` to the worktree, `bash ../build.sh "$PWD" check`, then build with the capture tool and take pictures of 0fe4322: `bash tools/city/cap.sh -f -p -k turtle,parkave,midtown,skynight,river`. Compare with `python -I tools/city/cost.py base gfx-city` and look at window edges with `pair.py` (dots along the top edge of the glass must be gone, reveals no longer orange-red). Measure single shader ideas without compiling: `var.sh <name> <places>` takes `citywork/v_<name>.cpp`, `mkvar.py` makes such a copy, `batch.sh <places> <names>` runs several.
2. If P_WALL at skynight stays above about 9 ms: drop ENV for panes beyond 30 m, merge the two noise reads of brick and stone, short path for fw > .3.
3. The three messages of 10.3, then flicker (`-f`, stay below wall 4.1 %, road 2.1, shop 7.6, skate 4.4, turtle 3.7, roof 1.0, skynight .7), then rain and night streets after merging gfx-light by hash (d854e1a or newer).
4. C7 real relief, C8 trees (leaves far too large, crowns like balls of paper), C9 shops by day, C10 plain walls, C11 signal heads (plain yellow boxes from behind), sign lamps, C12 roofs, C13 far view, C14 street furniture. Designs in section 8.
Tools and saved states: `tools/city` (v_c6b.cpp = 897df8d, v_c6d.cpp = 0fe4322, p_*.txt the patches). Pictures: shots/gfx-city (897df8d without the last shader patches), shots/city-try/c6a (with them, but for the last two repairs).

## 11. State of 23 Dec, evening, from a machine without a graphics card. Newer than section 10 wherever they differ

Everything below was looked at in pictures drawn by the processor (`tools/cloud/see.sh`: the capture tool of gfx-speed under Wine and Mesa's llvmpipe). They agree with the older pictures from the
graphics card in every place compared. **No GPU time was measured.** All branches of the report's cost table still wait for the capture tool on the real card.

| Commit | Item | Seen | Notes |
|---|---|---|---|
| 0fe4322 | leaner wall shader | turtle, parkave, skynight | same picture as 897df8d in all three; the dots along the glass and the orange reveals are gone. Keep it if it saves time |
| ed1a164 | C8 trees | street, park, roof | `MB::bough` (card folded along its stem, 4 triangles), `MB::foliage` (clumps at the ends of limbs), new twig pictures in `makeLeaves`, layer 5 = fir (one layer more: 1.4 MB). Cards seen from their edge fade out. +5 % triangles at turtle, +21 % at cpark, while leaves cover a quarter less there |
| b197338 | lawns | park by day and night, New Jersey | uses `litter()` |
| 3e49afe | C9 shops by day | skate, shop, lofts, parkave, rain, night | the shop rooms of the skate block carry param 1 on M_PLAIN = indoors |
| b5f515c | kerb | shopnight | a stone joint lay exactly at the foot of the kerb and showed as a dashed line |
| bb7f187 | line across glass towers | roof | `roomAt` had a negative distance above the ceiling. In the unchanged game too |
| a85fda0 | C12 roofs and tanks, C11 signal heads | roof, a view over the lofts, parkave | M_ROOF param 1 = flat roof, M_WOOD param .2 = staves |
| bba066e | bars of far windows, panes that mirror sky | turtle, parkave, skynight | bars now to fw .38; flicker unchanged (4.2, 3.8, .8 %) |
| 4239acd | C7 relief | parkave, lofts, Fifth Avenue | `relief()` after `windows()` repeats the shader's sizes: change both together. About 6 MB in all, +2 % triangles in view; the limit per near tile (.6 MB on average) was not measured tile by tile |

Flicker of the lean state (llvmpipe): skate 4.8, turtle 4.2, lofts 3.1, wall 4.5, shopnight 3.9 %. The limits in 10.5 were taken on the card, so compare only within one renderer.

### Next
1. On a graphics card: capture with -f -p for turtle, parkave, midtown, skynight, river, cpark against `base`. If P_WALL is too dear at night, narrow the range of the far bars first (`nr`).
2. The messages of 10.3 are still not sent.
3. C10 plain walls, the rest of C11 (sign lamps are white lumps by night, neon), C13 far view, C14 street furniture.
4. For gfx-light: **its sharpening (d854e1a, `uCrisp` .13) roughly doubles the flicker of fine ground.** Crosswalk at Fifth Avenue (`furn 790 ~1.6 452 -60 -6 60 15 0 static=1`), share of points that change
   over 2 cm: 4.3 % before the merge, 9.7 % after it, 4.5 % with the sharpening off, 6.1 % at half strength. Calmer road grain on this side brings 9.7 to 7.3 %; together with half strength 4.9 %. Proposal: `uCrisp` .065.
   Not changed here, because the last pass is theirs.

### Added after the table above
| Commit | Item | Seen |
|---|---|---|
| 38de756, 0affc35 | trees of New Jersey and yards with limbs, bushes, hoods for the lamps of big boards | New Jersey by day, Times Square at night |
| ad3c66e | dense picture for flower beds and bushes (layer 6 of `makeLeaves`), lamps pale by day | parkave, New Jersey |
| aa4d455 | merge of gfx-light cf47270, not its unfinished tip | times, turtle, sidenight, rainnight, cpark: shadows present by sun and moon, no weave on dry asphalt |
| 94ac895 | C10 plain brick: soot, patches, walled-up openings. A small gain; the baked brick picture of the design is not built | wall, sidenight, a roof view |
| the one after | paint wears off the stones instead of in blots; river grey-green and lit from inside; calmer road grain | Fifth Avenue, jersey, river, bridge, river at night |

Still open: baked brick (C10), neon that keeps its width far away (C11), C13 far view, C14 street furniture (grates, hydrants, bags, newspaper boxes).

## 12. The city beyond the map (24 December)
Before the helicopter nobody saw it from above, and it was a plain of asphalt with 240 boxes strewn over it. Now:
- **`Kit::Outer`** builds blocks on the same grid of avenues and streets south to the tip of the island, north past the park, and across the East River. A block has a character (`kind`): rows of old houses with yards and trees, lofts, apartment houses, towers on a lawn, works, squares, and downtown (`tower`), which is the skyline at the end of every avenue. South of the map the island narrows to a tip (`half`), with a strip of green along the water; two suspension bridges (`span`) cross the East River; beyond Queens the houses thin out into the country (`thin`).
- It is there in one version only, without solids, because nobody gets there (`outside` in section 29 of the code). Tiles of kind `TK_OUTER`, 55 of them, 225,000 triangles, 16 MB. `lab sizes` lists what every kind of tile takes.
- **The avenues are open at both ends of the map**: barriers with ROAD CLOSED, lamps, and behind them the avenue goes on for two kilometres. The invisible wall stands where the barrier stands. By the river a wire fence closes the strip of park.
- **Traffic seen from the air** is drawn by the road itself (M_ASPHALT in the shader): beyond 230 to 300 m from the eye, and only for whoever looks down on it, the roads carry rows of parked cars and others that keep to their lanes and go the right way; at night their lamps and the street lamps over the kerb. No triangles, nothing in the memory. Queens has no markings and no cars, its streets are plain.
- The dam that ran across the bay and the Hudson at the end of the land was a mistake in `rimWater` (the row of points exactly on the line counted as land).

Cost by numbers: +4 to 6 % triangles in the streets, because the far blocks show through the gaps; from the helicopter 680,000 triangles in 630 calls southwards, 1.3 million in 1,260 northwards. Not measured on a graphics card, above all the shader of the traffic.

Looked at (software renderer): from 110 to 340 m in every direction at 15:00 and 22:00, southwards also at dawn, at dusk and in rain; both ends of five avenues, the banks of both rivers. Not seen: LOW and HIGH.

## 13. The ground (26 December)
The old lawns were one flat green with blots from a noise that repeats every 53 cm, so from thirty metres on they looked woven, and at night they were turquoise. Gravel, sand and heaps of earth borrowed the material of flat roofs. Now:
- **Grass, earth and gravel come from two pictures** that the game draws at the start (`makeLeaves`, layers 10 and 11, 512 points, together 2.7 MB with their smaller versions): tufts of grass seen from above, and ground as *relief*, that is the slope of every point, how much light reaches it and which stone it belongs to. The shader lays both twice, turned and at another scale, and lets a slow noise choose between them (`turf`, `earth`).
- **`M_EARTH`** is the material of everything that is dug up, heaped up or strewn: `soil(colour, stones, driven)`. `stones` says how much of it is gravel, `driven` how many wheels go over it (tracks from `ruts()`). It lies right on slopes and heaps, because it is laid by the side that faces it, not from above. Tree pits, planters, garden paths, the quarry, yards, barges, the lot on 34th Street use it.
- A stone is a stone because the light falls on its slope (`lean` in the shader). A first version with a dark ring round each stone looked like stickers: a colour cannot stand in for a slope.
- `nets()` is noise for blots of a metre or two: two nets at an angle, because one alone (it repeats every 1.41 m) is seen from any window.
- **The moon** had twice as much blue as red. That made grey gravel violet and green lawns turquoise. It is now a pale blue; streets and Midtown look as before, because lamps light them.

Held by `lab ground [hour]` and the part `ground` of the suite: six kinds of ground from five metres up. How much a picture is like itself a little farther on (`echoOf`): lawns .55 and .60 before, .17 and .25 now, the lot on 34th Street .98 before, .25 now; at most .34. And no ground is turquoise or blue at night.

Looked at: by day, in the evening, at night and in rain, at LOW, and as a phone draws it. **Its time was not measured**: a lawn takes two pictures more per point than before, a path or yard four.

Open: single blades close to the eye (tufts placed by the vertex shader round the camera), and grass that lets the low sun through.
