# Status, 23 December 2026

Subject now: **graphics**. Nothing of it is merged into `main` yet. `main` is the tested game: Windows port, lighter traffic, recorded voices, new vehicle sound.

## Graphics
| Branch | Built | Next |
|---|---|---|
| `gfx-light` | glow of signs, lamps and neon at night, halos, occlusion, sharpening, smooth bright edges, wet streets, cheaper lamps and shadow filter | finish the tone change of the tip (marked WIP, seen by day only), then light of shop windows on the street, clouds, reflections of the real street |
| `gfx-city` | river, lit windows, window depth, road, pavement, house fronts, leaner wall shader, trees, lawns, shops by day, roofs and tanks, signal heads, relief of fronts | **measure on a graphics card** (nothing since 897df8d has been timed; walls in the night skyline cost 11.95 ms before the leaner shader, 8.19 in the unchanged game). gfx-light is merged up to cf47270; its sharpening doubles the flicker of the road, half strength is proposed. Then baked brick (C10), neon far away (C11), far view (C13), street furniture (C14). See section 11 of the report |
| `gfx-actors` | car paint, clothes with folds and seams, people ready to be built on several processors | clothes in rain and far away, flicker; then faces (designed), vehicles, effects |
| `gfx-speed` | capture tool, walls into the depth buffer first | see the warning below, then processor time of `hang` (1.1 to 1.4 ms), loading spikes, the quality option |

**Warning, shadows.** Commit cb9b5c7 (gfx-light) switched off all sun and moon shadows; 499f336 repairs it. `gfx-speed` holds the first without the second. Merge cf47270 of gfx-light into it (not the unfinished tip), compare the pictures, measure again. All GPU times measured on gfx-speed since that merge are void, including those in the message of 40af838.

Valid so far: on the unchanged game the depth pass for walls saved .4 to 1.8 ms, and 6.0 ms in the night skyline (13.80 to 7.83).

### Steps until graphics is finished
1. Repair `gfx-speed` as above and measure again.
2. Look at and measure every commit; tune or drop it. None has been judged by `gfx-speed` yet.
3. Finish the lists in `reports/gfx_*.md`.
4. Review each other's code.
5. Merge everything on one branch, compare all places by day, dusk, night and rain, check the limits, then `main`.
6. Quality tiers Low, Medium, High; Low tested on built-in graphics.

**Pictures without a graphics card:** `bash tools/cloud/setup.sh`, then `bash tools/cloud/see.sh -k turtle,skynight` draws the real game with the processor (Wine and Mesa). Good for judging looks and flicker, useless for times.

## Waiting for their turn
| Subject | State | Report |
|---|---|---|
| Sound design | vehicles, crashes and doors redone; whistles, bells and birds softened. Judged by measurement only, not yet by ear | tools in `tools/sound` |
| Android | study and design finished, **no code yet** | `reports/mobile.md` |
| Weapons, combat, police | designed, defects listed, build order | `reports/combat.md`, objections in `reports/*_attacks.md` |
| Missions, shops, activities, economy | designed with positions; dialogue partly written | `reports/world.md`, `reports/dialogue.md` |
| Camera, handling, HUD, bugs | bugs and causes of the spikes listed | `reports/feel.md` |

The reports attack each other in `*_attacks.md`. Those objections are not answered yet; answer them before building.

## About the reports
Line numbers refer to the tag `baseline`. Folders such as `agents/` or `shots/` are those of the machine where the work was done: worktrees beside each other, pictures now on the branch `pictures`. `docs/GRAPHICS.md` holds the rules of the graphics phase; `AGENTS.md` wins where they differ.
