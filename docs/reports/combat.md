# GRIDLOCK '02: combat, armed enemies and police response

> **State on 24 December 2026: built.** Sections 1 to 10 are the study and the design from before; they give the reasons and the numbers one started from. What the game does today:
>
> - **One table, `ARMS`**, says everything about the fourteen weapons: damage by zone and distance, rate, magazine, loading, kick, spread, falloff, sound, flash. `Armory` builds the models (1,500 to 9,000 triangles, a simpler one from 7 m on), for hands, shop and pavement alike. The hands are brought to the gun (`suite models`: no more than 4 cm off).
> - Slots, mouse wheel, circle (hold T, time nearly stands still), R loads, roll aside while aiming, scope, grenades that show their way, bottles, launcher, shooting from cars, motorcycles, BMX and board. Loss: the hospital gives weapons back, the police do not. Sal sells everything over a counter.
> - `blastAt` is one blast for everybody; what burns belongs to `Fires` (`wild.md` 2). Bullets leave holes (`Fx::Hole`, `holesIn`), miss with a crack on their side, and sound and look different on sheet metal, soil, wood and water.
> - The police comes with the weapon the situation asks for: pistols, a shotgun from three stars, SMG and rifle in armoured cars and vans, tear gas at whoever digs himself in at four stars. They load, take cover, run from grenades. On the water: `craft.md`.
> - **Stars fall one at a time** (25 December; `Police::watch`, `forget`). Out of sight one star goes after another, five of them in 67 seconds, in 32 outside the search circle. Whoever is seen again keeps those that are left. With every star some of them go home: `force()` says how many cars, vans and boats a level is worth, `recall()` lets the nearest stay. In the corner of the screen the stars turn pale and gold by turns while they search, and the next one to fall shrinks.
> - Fists and clubs: section 11. What they can do stands in the list of keys, and on a phone GUARD is a button of its own.
>
> **Tests:** `lab arms far guns armory holes blasts boom gas siege lock law chase fists fistshow`; `rules`, `stars` (pictures of the corner); suite parts `arms` (68 limits), `law` (10), `rules` (25), `holes`, `models`.
>
> **Open:** a second gun shop; pictures of the weapons from the models; crews that fight the police (3.13). Not judged: how any of it feels in the hand or sounds.

All line numbers refer to `gridlock.cpp` at tag `baseline` (74,914 lines, md5 c2e377988b9430b5f1e8f18037e52a6c). Everything here comes from reading the code. Nothing was compiled, the game was never started, nothing in `base` was changed.

STATUS: paused, because graphics comes first (GRAPHICS.md); weapons get their turn later. Sections 1 and 2 are finished. Sections 3 to 8 hold every design decision taken so far, but the numbers in section 3 are proposals that have not been simulated. The attacks on the other two reports are in combat_attacks.md; what they do better is taken over here and marked "round 2". Section 9 separates verified, computed and believed. Section 10 says where to continue.

Marks used below: [read] seen in the source, [computed] arithmetic on source numbers outside the game, [design] a proposal, [unverified] believed only.

## 1. How combat works today [read]

### 1.1 Definition
- `enum Weapon { WP_FISTS, WP_BAT, WP_PISTOL, WP_SMG, WP_N }` (35115). The hero owns `weapon`, `ammo[WP_N]` (35124) and `has[WP_N]` (35125). There is no table: every number of a weapon is a literal at the place where it is used.
- "Is this a gun" is a comparison with `WP_PISTOL` in twelve places. With `>=`: 52058, 52616 (civilians), 54034, 58904 (police), 56667, 56709 (player), 58110 (`drawItem`), 59372 (car passenger), 70360, 70615 (HUD). With `<`: 52159, 52224 (civilians). One more trap: 58447 takes every weapon that is not `WP_FISTS` for a bat. "Is this the two-handed one" is a comparison with `WP_SMG` in about fifteen more: 56703, 56726, 56857, 57858, 57885 to 57894, 57951, 58118, 58421, 58486, 58543, 58871, 59377 to 59384.
- `Hero::hurt` (35131): a vest takes 70 % of a hit until it is used up, the rest comes from `hp` (0..1). Zero is `EV_WASTED`.

### 1.2 From key to bullet
- `Player::arms()` (56705) runs on foot only. Keys 1 to 4 choose, Q locks on (42 m), the right mouse button aims freely, J or the left button or CTRL fires, K kicks. The SMG is automatic, the pistol fires once per press.
- `Player::shoot()` (56856): pistol .20 s between shots, spread .007 rad, damage .35; SMG .085 s, .022 rad, .22. Both reach 90 m. Moving multiplies the spread by 1.8.
- `Player::bullet(o, d, range, dmg, by, self)` (56896) is the one bullet of the game: hero, police, gangsters and the helicopter use it. It takes the nearest of ground, walls, thin solids, cars and people. A person is an upright cylinder of radius .27 m and height 1.8 m (.45 m when lying). It passes people on the shooter's own side (56913).
- A hit person receives `life.hit(npc, at, d * (2.5 + dmg * 8) + {0, .6, 0}, dmg)` (56933). A hit car loses `dmg * .09` of its health, plus `softSpot()` (56875) for the hero's own bullets: tyres and the fuel tank (-.28 per hit, four hits set it on fire).
- Ammunition is one number per gun. There is no magazine and no reload. `SX_RELOAD` is only the sound of drawing a gun (56709) or taking ammunition or a vest.

### 1.3 Held, aimed, seen, heard
- Models: `makeGuns()` (58048 to 58097) builds three meshes from boxes and lofts, barrel along +x, origin at the grip. `drawItem()` (58098 to 58121) puts them in the right hand and adds a muzzle light.
- Poses: `aimPose()` (30862) has a one-hand and a two-hand form, `standing()` (57786) carries the long gun across the body (57883 to 57891). Weapons that are not in the hand are not shown on the body.
- Sounds are synthesised at start-up: `SX_SHOT` (39291, three variants), `SX_SMG` (39306, four), `SX_BOOM` (39271), `SX_RICO` (39434), `SX_RELOAD` (39457), `SX_CLICK` (39478), `SX_SWING` (39329). How far each carries is in `reach()` (43740).
- Crosshair: `Player::sight()` (58131), four bars whose gap is `6 + 9 * kick` canvas units (58140), or brackets round a locked target. On foot only.
- HUD: one sticker with an icon and the total number of rounds (70600 to 70618). The key list names the fight keys (70239 to 70244).

### 1.4 Bought, found, saved, lost
- `PICKS[]` (65391 to 65424): two bats, two pistols, two SMGs and four vests lie at fixed places and come back after 120 s. One stall, SAL'S SURPLUS (65436), sells the bat ($40), pistol ($220), SMG ($1500) and vest ($250).
- `Places::take()` (65943) gives 34 or 90 rounds and stops at 400.
- Saved: `guns`, `ammo`, `weapon`, `armor` (72648 to 72651), one text line each, tolerant reader.
- `Player::ending()` (57563): both death and arrest take every weapon, all ammunition, the vest and `min(half, clamp(cash / 10, 100, 500))` dollars.

### 1.5 Enemies and police
- `Police` keeps 26 actors for officers, SWAT and thugs (54014 to 54165). Officers carry the pistol, crews of the SUV and the van the SMG (58999). Health: officer .6, SWAT 1.1 (58222), thug .6 unless told otherwise (54103), civilian 1.0.
- `Police::shoot()` (58419) rolls for a hit: 42 % at 4 m falling to 10 % at 30 m, then factors for the hero's speed (.75, .5), the SMG (.62), the first shot (.25) and from behind the camera (.5). Damage .22 or .13, and only 30 % of that reaches the hero (56925), so .066 or .039 of the health bar.
- `shootout()` (58483) lets 1, 1, 2, 3, 3, 4 people shoot at once for 0 to 5 stars. They hide behind cars, sidestep and duck. A pistol officer fires every .95 to 1.7 s, an SMG officer bursts of four at .11 s.
- Wanted level: `crime()` (58797) and `hear()` (58839). A shot seen by somebody is .3 star and at least 2 (58866). Dispatch (59576) sends patrol cars {0,1,2,3,4,7}, SUVs {0,0,0,0,1,2}, vans {0,0,0,0,0,2}. The helicopter comes at 4 stars and shoots only at 5 (59677). Roadblocks from 3 stars.
- Thugs with guns exist only as code: `Police::gang()` (59003) has no caller, `goon()` (67093) always passes `WP_FISTS`, and the armed crews of getaway cars (`crooks()`, 59524) flee and turn on the hero only when he hits one (58294).
- No enemy reloads, throws, changes weapon or drops anything.

### 1.6 Explosions and fire
- Only vehicles and the crashing helicopter explode. `Garage::explode()` (46062) sends `EV_EXPLODE`; the hero (57625), civilians (`Life::hear`, 51805) and police (58893) each compute their own damage with their own radius (9, 9 and 8 m). None of them looks for a wall in between.
- A car at zero health burns for 7.2 s and then blows up (`upkeep()`, 45961). The flames throw light, but they hurt nobody and set nothing on fire. Street furniture is never touched by a blast, a bullet or a bat: `topple()` (45494) is called only at 45518, 45548 and 46502 (cars, bikes, cones).

### 1.7 From a vehicle
- `driving()` (57429) and `aboard()` (57641) contain no weapon code at all. The hero cannot shoot from a car, a motorcycle, a BMX or the skateboard. Police passengers can shoot at him (59371 to 59389).

## 2. Criticism

### 2.1 Defects

| No. | Where | What happens | Fix |
|---|---|---|---|
| B1 | 56734 to 56739 | **Free aim misses people who stand in the crosshair.** The aim point is taken from walls and cars, not from people. The muzzle is .40 to .47 m left of the camera ray, so the bullet flies to a point far behind the person and passes beside them. With the crosshair exactly on the body axis everybody nearer than this is missed [computed]: wall behind at 15 m: 6.0 m pistol, 4.5 m SMG; 20 m: 8.0 and 6.0; 30 m: 12.5 and 9.5; 45 m: 19 and 14; 60 m: 25 and 19; 90 m: 38 and 29; open view: 49.5 and 38. Q lock-on is not affected, it aims at the chest. | Test people on the camera ray too and use the entry point on the body as `aimAt`. Everything else in this report (headshots, scope, drive-by) needs this first. |
| B2 | 56706, Key enum 347 to 387 | `in.hit[K_1 + k]` for `k < WP_N`. After K_5 the enum goes on with K_OK, K_FIRE, K_AIM. With more than five weapons, RETURN and both mouse buttons would select weapons. | Slots, see 3.6. Must be in the same change that enlarges the enum. |
| B3 | 37987 | `PK_AIM` always passes `false` to `aimPose`, so officers and SWAT hold an SMG like a pistol at arm's length. | Pass `longGun(n.item & 31)`. |
| B4 | 58867 to 58876 | The helicopter is hit whenever `player.aimDir` passes within 2.6 m of it, at any distance and through any building. The real bullet never tests it. | A sphere of about 1.9 m inside `bullet()`, damage from the weapon table, delete the block in `hear()`. |
| B5 | 52010 | `Life::hit` sets `n.by = 0` for every blow. A passer-by shot by the police gets up and attacks or flees from the hero (52525 to 52532). | Give `hit` the parameter `by` and pass it from `bullet()`. |
| B6 | 65973, 65965 | `full()` is never true for weapons. At 400 rounds a purchase still takes the money. Ammunition costs the full price of the gun. | `full()` checks the cap; separate price for ammunition, see 3.15. |
| B7 | 56930 | The tracer is added with `fx.add`, not through the `ask` log, so replays show no tracers. | New `fx.tracer(o, d, t)` through `ask`. |
| B8 | 27947, 58401, 56669 | `W.clear` skips thin solids, `bullet()` does not. Lock-on and officers' lines of fire go through fences that stop the shots. | A `W.open(a, b)` that uses `ray(..., true)` for `pick` and `lineFree`. |
| B9 | 56701 | The muzzle is .72 to .76 m in front of the body axis. Pressed against a thin wall or fence it is on the far side and he shoots through. | Trace chest to muzzle first; if blocked, the shot lands there and the crosshair shows a cross. |
| B10 | 58140 | The crosshair does not show the real cone. SMG: real edge 16.8 units standing and 30.3 moving, drawn 8.7 to 15. Pistol: 5.4 and 9.6, drawn 6.5 to 15 [computed, 720-unit canvas, fov .88]. | Gap = real cone x k + 3, k = 360 / tan(fov / 2). |
| B11 | 56450, 57793, 58397, 56921 | Crouching (X) only changes the pose and the speed. The hit cylinder stays 1.8 m high and officers keep aiming at +1.15 m. The drawn body is only about .24 m lower (head centre 1.59 to 1.35 m) [computed by hand]. | See 3.11. |
| B12 | 53352, 50910 | The far crowd (320 figures from 34..74 m to 90..150 m) is not in `npc[]`. Bullets pass through visible people. | `promote(i)` (53413) the figure that the ray meets, then `life.hit`. Needed for the sniper rifle. |
| B13 | 56914 | Everybody who is not lying is 1.8 m high: a sitting, cowering or ducking person can be hit well above the head. | `tall(i)`: sitting 1.35, cowering 1.8 to 1.0 with `n.a`, diving .8, police 1.8 - .4 * crouch. |
| B14 | 57625, 51805, 58893 | Three different blast formulas, all through walls. In a car (PM_CAR) the hero feels a neighbouring blast not at all. | One helper `blastAt(event, point)`, see 3.8. |
| B15 | 45961 | Flames next to a burning car hurt nobody. | Fires, see 3.10. |
| B16 | 52023, 58303 | Impulse of a bullet is 4.26 (SMG) or 5.3 m/s (pistol); civilians fall from 2.2, officers from 3.4. Every single bullet floors everybody except SWAT, so nobody ever fights back once the hero has shot first. | Own `push` value per weapon, see 3.3. |
| B17 | 59003 | `gang()` has no caller, so apart from the police nobody in the game carries a gun and the line "Smoke him!" (58725) is practically never heard. The hero's guns have no legitimate target. | See 3.13. Place them together with world.md. |
| B18 | 70612, 66263 | The icon array has four entries and is indexed by the weapon (out of bounds with a fifth); `Places::draw` computes the weapon as `kind - PU_BAT + WP_BAT`. | `gunIcon(w)` and a weapon field in `Pick`. |
| B19 | 58397, 58536 | Officers check the line from 1.36 m to 1.15 m at the hero. Behind a solid whose top is between about 1.17 and 1.45 m a standing hero is never fired at, but his own muzzle (about 1.54 m pistol, 1.45 m SMG) is above it and he can shoot over it [computed by hand, not tried]. | They also test the head (+1.6 m) and aim at what is visible. |

### 2.2 Thin
- Two guns with one behaviour. No magazine, no recoil of the view (`kick` is only visual, 56861), no growing spread, no hit zones, no mark that says "hit" or "down".
- Melee is one key with a fixed chain: jab, cross, hook (.15, impulses 1.6, 1.6, 4.2), kick .3 (4.4), bat .5 (5.5), reach 1.05 / 1.25 / 1.55 m, nearest person only (`blow()` 56815). No block, dodge, counter, takedown or finishing blow. Officers' blows have wind-up times of .09 to .26 s (58452) that would allow a parry, but there is none. The guard pose exists (57896) and does nothing.
- Nothing lies on the ground after a fight: bodies vanish after 45 s, or after 6 s unseen, and leave neither gun nor money.
- Bullets leave no holes, break no lamps, bins or shop windows.
- The world has nothing to throw and nothing that burns or explodes except vehicles.

### 2.3 Unfair
- **To the police:** they never fire beyond 22.4 m (pistol) or 28 m (SMG) (58486, 58521); the hero locks on at 42 m and reaches 90 m. Beyond that distance they run at him upright at 5.0 to 5.6 m/s.
- **To the player:** median time until the hero is down, nobody ducking, no regeneration [computed, 2000 runs each, without vest / with vest]: 3 stars, 3 pistols, 10 m, standing 20.9 / 40.0 s, running 41.2 / 79.2 s; 20 m standing 31.7 / 61.8 s; 5 stars, 4 SMGs, 10 m, standing 12.8 / 25.3 s, running 25.2 / 50.3 s. That is mild; what hurts is the end: one death takes a $1500 gun and all ammunition.
- No sign tells from where he is being shot. The only signs are a flash of the heart bar for .3 s (70649) and a camera shake.
- Health comes back only to one half, after 9 s, at 3.5 % per second (59862).

### 2.4 Good, and to be kept
- One bullet function for everybody; soft spots on cars; officers who take cover behind cars, wait their turn and get into their cars again; witnesses who run to a phone; everything goes through the event bus and the logs, so replays show it. All proposals below keep this architecture.

## 3. The complete upgrade [design]

### 3.1 Foundation: one table
At 35115, append only (saves store the index):
`WP_FISTS, WP_BAT, WP_PISTOL, WP_SMG, WP_KNIFE, WP_TIRE, WP_DECK, WP_REVOLVER, WP_SHOTGUN, WP_RIFLE, WP_SNIPER, WP_GRENADE, WP_MOLOTOV, WP_ROCKET, WP_N`

`struct WeaponSpec { const char *name; int kind, slot; bool two, automatic; float dmg, every, spread, bloom, bloomMax, climb, range, full, far, farK, push, head; int pellets, mag; float reload; int cap, box; long price, boxPrice; float tip, noise; }; static const WeaponSpec ARMS[WP_N]` with kinds WK_MELEE, WK_GUN, WK_THROW, WK_TUBE. Helpers `isGun(w)`, `longGun(w)` replace the 12 and about 15 comparisons of 1.1. `enum Sfx` (38005) and the icon enum (69317) come later in the file, so `gunSfx(w)` and `gunIcon(w)` are small functions beside those enums.

`Snap::item` (35010, int) and `NpcS::item` (34961, int16) hold the weapon in the low 4 bits and 16 for the muzzle flash. Widen to `& 31`, 32 = left hand, 64 = flash (read at 58100, 58117; written at 58171, 59889). They are never saved to disk.

### 3.2 Numbers
Damage 1.0 is a civilian. Spread is the factor on `r.dir()` in radians, standing; moving x1.8, crouching x.7, first shot after .5 s of rest x.6.

| Weapon (name) | Slot | Damage | Interval s | Spread, bloom per shot, max | Climb rad | Mag | Reload s | Carry | Range m | Falloff | Push m/s | Head | Price, ammunition |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Fists | 1 | .15 | as today | | | | | | 1.05 | | 1.6 / 4.2 | | |
| Bat | 2 | .50 | as today, all in the arc | | | | | | 1.55 | | 5.5 | | $40 |
| Deli knife | 2 | .40, 2.0 from behind | .45 | | | | | | 1.10 | | 1.2 | | $30 |
| Tire iron | 2 | .38 | .50 | | | | | | 1.30 | | 4.0 | | $25 |
| The deck (his board) | 2 | .45 | .60 | | | | | | 1.35 | | 5.0 | | free, needs `player.board` |
| Pistol | 3 | .35 | .20 single | .007, .004, .02 | .012 | 15 | 1.3 | 300 | 90 | full to 35 m, x.6 at 90 | 2.0 | x3 | $220, 34 for $30 |
| Revolver "Collector .44" | 3 | .80 | .42 single | .004, .02, .03 | .045 | 6 | 2.4 | 96 | 110 | full to 45, x.7 at 110 | 4.6 | x3 | $650, 18 for $45 |
| SMG | 4 | .22 | .085 auto | .022, .0035, .03 | .0065 | 30 | 1.9 | 400 | 90 | full to 25, x.5 at 60 | 1.5 | x2.2 | $1500 (perhaps $900), 90 for $120 |
| Pump shotgun "Doorman" | 4 | 9 x .13 | .85 | .055 cone | .055 | 6 | .48 per shell, can be broken off | 64 | 35 | full to 8, x.25 at 30 | sum, at most 8 | x1.5 | $900, 16 for $40 |
| Rifle "Overtime" | 4 | .30 | .105 auto | .010, .003, .022 | .008 | 30 | 2.2 | 300 | 140 | full to 70, x.75 at 140 | 2.6 | x2.5 | $3500, 60 for $150 |
| Scoped rifle "Penthouse" | 4 | 1.6 | 1.35 bolt | .0008 scoped, .05 from the hip | .07 | 5 | 2.9 | 40 | 400 | none | 7 | kills | $6000, 10 for $120 |
| Grenade "Loud Neighbor" | 5 | 1.6 at the centre, 7 m | | | | | | 10 | throw 17 m/s, fuse 3 s from release | | blast | | $120 each |
| Molotov "Egg Cream" | 5 | fire .28 per s, pool 2.6 to 3.5 m, 9 s | | | | | | 10 | throw 15 m/s | | | | $60 each |
| Launcher "Eviction Notice" | 5 | 3.0 direct, blast 9 to 10 m | | .004 | .05 | 1 | 3.2 | 10 | 45 m/s, no drop for 60 m | | blast | | $12000, $600 each |

The names are inventions; no real maker or product. "Street Sweeper" must not be used, it is a real product.

Hits to kill, torso / head [arithmetic on this table with the zones of 3.3; officer .6, SWAT 1.1]: pistol: civilian 3 / 1, officer 2 / 1, SWAT 5 / 2. SMG: 5 / 3, 3 / 2, 8 / 3. Revolver: 2 / 1, 1 / 1, 3 / 1. Shotgun, all pellets: 1, 1, 2. Rifle: 4 / 2, 2 / 1, 5 / 2. Scoped: 1, 1, 1.

If `r.dir()` is uniform on the sphere (326, body not read), the share of shots that hits a .27 m cylinder is min(1, .27 / (spread x distance)): SMG at 20 m 61 %, rifle at 40 m 67 %, pistol at 40 m 96 %, shotgun pellets at 5 m 98 %, 10 m 49 %, 20 m 25 %. One shotgun blast then puts an officer down up to about 9 m.

### 3.3 Hit zones, falloff, push
- In `bullet()`: `y / tall(i)` above .86 and the ray within .16 m of the axis = head; below .47 = legs, x.6, and the person limps; the rest torso. No shot that hits today may become a miss: beside the head counts as torso.
- SWAT: torso x.65 (rifle x.85, scoped 1), the helmet halves the first head hit (`Actor::helmet`).
- `bullet()` gets a `const WeaponSpec *` or the four numbers instead of deriving the impulse from the damage (56933). Push 2.0 makes an officer stagger (`stun`, 58322) instead of falling; a killing hit always ragdolls.
- Shotgun: nine rays in one tick, damage and push summed per victim, one `life.hit` and one `EV_PED_HIT` per victim.
- Damage to the hero stays x.3 for all enemy guns.

### 3.4 Gun feel
- **Magazine:** `clip[WP_N]` in `Hero` beside `ammo[]`; `ammo` stays the total, so the old save line keeps its meaning. Reload with R when a gun is out and the magazine is not full; otherwise R keeps its present meaning (56418, back to the sidewalk). Automatic reload on an empty magazine. Sprinting, a hit that floors him or a change of weapon breaks it off.
- **Reload animation:** in `standing()` after `aimPose`: left hand with `reachTo(o, 0, ...)` from the grip to the magazine (0 to .25), down to the belt (.25 to .5), back (.5 to .75), slide (.75 to 1). Revolver: gun tilted, six short pushes. Shotgun: one shell per .48 s from the belt to the tube.
- **Recoil:** `climb` added per shot to a value in `Player`, plus +-40 % sideways; `ModeCam::update` takes it off `mcam.pitch` / `yaw`. Round 2: start with the values of feel.md for pistol (.35 degrees up, .12 sideways) and SMG (.20, .10), at most 3 degrees, 60 % back in .18 s, but only what the mouse has not already compensated. The `climb` column of 3.2 is about twice as strong and untested.
- **Spread:** bloom per shot, decay 6 per s; the crosshair shows the real cone (B10).
- **Feedback:** hit mark (four short diagonals, white, .18 s), red and larger for a kill (.35 s), tick `SX_TICK`; arcs of 40 degrees at 90 canvas units from the centre that point to the shooter for .9 s (`Hero::hurt(float a, vec3 from)`, default none); red edge of the picture below 25 % health; "12 / 88" in the sticker (70615) with the magazine large; small bar while reloading.
- Where it goes: `arms()` 56705, `shoot()` 56856, `sight()` 58131, `corner()` 70587, `Hero::hurt` 35131 and its callers 56925, 57610 to 57634, 58457.

### 3.5 The new guns: look and sound
All meshes in `makeGuns()` in the frame of the present ones (barrel +x, grip at the origin, metres). Take the finish `S(...)` for steel and wood from the pistol and the bat there.
- **Revolver:** frame roundBox {.03,.055,0} half {.055,.026,.015}; barrel cyl from x .08 to .25 at y .072, r .013, with a rib; drum cyl x .015 to .06, y .06, r .026, 12 sides; curved wooden grip (loft); hammer box. Tip .25.
- **Shotgun:** receiver roundBox {.02,.055,0} half {.11,.034,.02}; barrel x .08 to .70 at y .075, r .013; tube below at y .045, r .014, to x .62; wooden pump as its own mesh, slides back .10 m between .30 and .55 s after the shot; wooden stock (loft) back to x -.40. Tip .70. The left hand follows the pump.
- **Rifle:** receiver, ribbed hand guard, slanted magazine, stock, raised sight. Tip .62. A plain invented shape.
- **Scoped rifle:** barrel r .011 to x .82; scope cyl x -.02 to .22 at y .115, r .018, ends r .024, glass with a faint glow; bolt; folded legs. Tip .82.
- **Launcher:** tube r .055, x -.45 to .62, at y .09, flared at the back, two grips, sight, a small painted sign. The rocket nose is its own mesh and is visible only when loaded. Rests on the shoulder.
- **Grenade:** ball {.03,.038,.03}, lever and ring. **Molotov:** bottle (loft), rag, small flame with a light when lit.
- **Knife** .14 m blade; **tire iron** L-shaped tube r .010, .42 m; **deck**: the board mesh of the skater [where it is drawn: not looked up].
- Sound recipes in `Foley::make`, new ids before `SX_VOX` (38005), entries in `reach()` (43740), the tables at 42551 to 42569, `soothe()` 43553 and `tell()` 43782 / 43796. Drafts, arguments in the order of the present calls (39291 to 39316):
  - `SX_MAGNUM` (3): len 1.3; burst(0, 2600, .35, 70, 2.8), burst(.0008, 800, .5, 30, 2), sweep(0, .13, 190, 60, .5, 1.1), roar(.002, 4600, 260, 10, 5, 1.2), drive 2.6, room .10. Reach 45.
  - `SX_SHOTGUN` (3): len 1.4; burst(0, 2200, .35, 48, 3), burst(.001, 620, .5, 24, 2.2), sweep(0, .16, 150, 48, .5, 1.3), roar(.002, 4200, 220, 8, 4.5, 1.4), drive 2.8, room .12. Reach 42. `SX_PUMP`: two clacks .13 s apart (burst 1500 and 2600 with modes 420 and 900).
  - `SX_RIFLE` (4): len .9; burst(0, 4300, .4, 110, 2.6), burst(.0006, 1700, .55, 52, 1.8), sweep(0, .07, 260, 90, .5, .9), roar(.002, 6000, 480, 14, 8, 1), drive 2.4. Reach 42.
  - `SX_SNIPE` (2): len 2.4; burst(0, 6200, .5, 200, 2.2), burst(.002, 1500, .45, 30, 2.4), roar(.004, 5200, 180, 6, 2.2, 1.3), an echo at .34 s, room .25. Reach 60. `SX_BOLT`.
  - `SX_MAGOUT`, `SX_MAGIN`, `SX_RACK`: the three parts of `SX_RELOAD` (at 0, .24 and .53 s) as separate clips so that they follow the hands; `SX_SHELL`.
  - `SX_PIN`, `SX_BOUNCE`, `SX_WHUMP` (a molotov catching, played with `SX_GLASS`), `SX_LAUNCH`, `SX_TICK`, `SX_SLASH`, `SX_PARRY`.
- Recordings: a search found "The Free Firearm Sound Library" on opengameart.org (said to be CC0, one archive of 194 MB), "gunshots" and "gunshot sounds", "Gun reload sounds" by SpringySpringo and "150 Combat Sound Effects" by untamedpixels (a compilation). **Unverified:** the site refused to serve the pages to the fetcher (HTTP 403), so the licence was seen only in the search engine's text. Whoever downloads must open the licence page first. Not CC0 and therefore out: q009's weapon sounds (CC-BY-SA 3.0), "Shotgun Shoot + Reload" (CC-BY 3.0), "Chaingun, pistol, rifle, shotgun shots" (CC-BY 3.0). No CC0 pack for grenades, fire or breaking glass was found. Synthesis is the default; recordings can be laid over it with `blend()` (43506) as the vehicle sounds are.

### 3.6 Slots, wheel, keys
- 1 fists; 2 bat, knife, tire iron, deck; 3 pistol, revolver; 4 SMG, shotgun, rifle, scoped rifle; 5 grenade, molotov, launcher. Pressing the key again takes the next one owned in the slot. K_5 is free on foot. Slot choice replaces the loop at 56706 (B2).
- The mouse wheel steps through what he owns. Windows delivers it (`GwEvent::WHEEL`, platform.cpp 840) but window.inc (about 107 to 131) uses it only on the title and pause screens.
- T held for .2 s opens the wheel: time runs at .15 (`acc += dt` at 74270), the mouse direction picks one of eight sectors, letting go takes it. A short T stays "retry" after a failed job (`gKeys.retry`, 69272). Drawn with `ink` (`disc`, `arc`, `icon`, `text`), name, ammunition and count per sector.
- H on foot throws the chosen throwable without putting the gun away.
- Free keys on foot: L, U, I, O, N, H, 5. Free in every vehicle: J, K, Q, L, U, I, O, N, 1 to 5 (read: `driving()` 57429 to 57491, `bikeCtl` 46361 to 46376; X and SHIFT lean on two wheels). Not delivered on Windows: 6 to 0 and the middle button (platform.cpp 764 to 779). On the board every letter is a trick, only the mouse, H and 1 to 5 are free.
- The wheel needs a field of its own: `int wheel` in `Input` (388), added up in window.inc `event`, read once in `arms()`, cleared beside `in.mx` (74307). `Held` (74361) knows only things that are held, and `in.hit` lives for one tick (74276).
- **Common key table, settled on paper (round 2), to be used by all:**

| Key | On foot | In a vehicle | On the board |
|---|---|---|---|
| left mouse, CTRL | fire, punch; hold: heavy blow | fire | fire |
| right mouse | aim; guard without a gun | aim | aim |
| J | as left mouse | look left | trick |
| K | kick, stomp | look right | trick |
| wheel, 1 to 5 | weapon | weapon | weapon |
| T short, long | try again; weapon wheel | the same | the same |
| R | reload if a gun is out and not full, else back to the sidewalk | set upright | as today |
| Q | lock on | free | trick or as today |
| X | crouch | lean on two wheels | as today |
| H | throw | horn, siren | throw |
| N | other shoulder | free | trick |
| E, RETURN | act, buy | act | act |
| ESC, F | leave a counter; else pause, get in | pause, get out | as today |
- Key list: `keySheet` 70215, rows 70239 to 70244 and 70316; lesson L_GUN 71356 / 71379.

### 3.7 Melee
- Right mouse with fists or a melee weapon = guard: blows from the front x.25, no knock-down. Guard raised within .18 s before the blow lands = parry: `SX_PARRY`, the attacker is stunned .9 s, the next blow x2. The attackers' wind-ups are .09 to .26 s (58452), civilians' .10 to .24 (52954).
- SPACE with a direction while guarding or locked = roll (`CL_ROLL` exists), .25 s without damage, costs .15 stamina.
- J held for .35 s = heavy blow: x1.7, floors, slower.
- X (crouched) + J behind somebody who has not noticed = silent takedown: no `EV_SHOT`, witness radius 8 m; knife 2.0, fists 1.2.
- K on somebody lying = stomp .35.
- Bat, tire iron and deck hit everybody in a 110 degree arc. They break small props through `topple()` (45494) with `by = 0`, and lamps and panes of cars through `tearOff` (45327).
- Functions: `arms()` tail 56762 to 56779, `swing()` 56782, `blow()` 56815, `brawl()` 58445, M_FIGHT 52953, EV_PUNCH in `events()` 57617.

### 3.8 One blast for everything
- `struct Event` (28411) gets a last field `float r = 9` (the struct is an aggregate, other pushes need no change).
- `blastAt(const Event &e, vec3 p)`: k = 1 - l / e.r, x.25 when a thick solid stands between. Used by the hero (57625), civilians (51805) and police (58893).
- `cars.shock(at, R, power, by, skip)`: the neighbour part of `Garage::explode` (46062 to 46128) as its own function; it also topples props within .6 R (at most 12 per blast) and keeps the rule `debris.wheels() < 2` (the owner has complained about too many flying tyres).
- `blast(at, power, r, by)` = `fx.explode` + `SX_BOOM` + `shock` + `EV_EXPLODE` with who = -1. who = -1 is safe for the hero's handler because `in_` also asks for `hero.veh >= 0` (57628).
- In a car the hero takes x.35 of a neighbouring blast.
- Crime: an explosion by the hero is .8 star and at least 3. Today a bare EV_EXPLODE is no crime.

### 3.9 Grenades
- J or the left button held shows the arc (24 dots projected with `Hud::project`, 70351), letting go throws. Own pool of 12 `struct Lob { vec3 p, v; int kind; float t; int by; }` in `Player`, stepped at 120 Hz with `W.sight` and `carsRay`; bounce .38 off walls, .30 off the ground, rolls out. Drawn and recorded through a held slot of `Debris` (`s.deb`, 35089 to 35093, 45313) with an item id of its own (1000 + weapon), which needs a branch in the drawing (48736), in `wheels()` (45184) and in the choice of the bounce sound (45264).
- Throw clip `CL_THROW`, four keys at 0, .30 (arm back), .42 (release), .70 (follow through), first draft to be judged by eye.
- People within 9 m who see it run away (`alarm`, 51706); officers step off to 8 m and call "Grenade!".
- SWAT throws tear gas at 4 stars, see 3.14.

### 3.10 Fire and molotovs
- `struct Blaze { vec3 p; float r, t, life; int by; }`, at most 24, own small system beside `Fx`. The picture is `fx.blaze(p, r, life)` built like `geyser()` / `spout` (35242, 35379, emitted at 35532 to 35545): it needs no snapshot field and works in replays.
- Every .25 s, staggered: .07 to people and the hero inside; cars above lose .03 of health; a car that burns lights the ground below it and the car beside it within 1.5 m (closes B15).
- A molotov breaks on the first thing it meets: 5 patches in 2.6 m, then growing to 3.5 m. On grass or wood (surface from `W.ground`) a patch may light another one 1.1 m away with 12 % per second, at most two generations. Rain halves the life, water ends it.
- Burning people: mode flee with a flame on the chest for 4 s, .10 per s. Officers beat the flames out after 2.5 s.
- Crackle: 42890 is fed today by the nearest burning car (44275 to 44281); take the nearest of car and patch. Lights: only the 6 nearest patches.

### 3.11 Crouch and cover
- X: `m.crouch` 1.6 instead of .8 (57793) gives a head centre of about 1.08 m and a crown of about 1.19 m [computed by hand from 30110 and 28532; the look must be judged]. Cylinder for the hero 1.2 m, `mark()` (58397) +.75 m. Speed 1.6 m/s as now, spread x.7.
- Soft cover without a cover button: crouched within .9 m behind a solid or a car he is out of the line anyway; aiming raises him to standing height in .18 s, letting go lowers him. The bullet's origin is checked from the chest (B9), so he cannot shoot into his own cover.
- Officers: aim at the visible part (B19), move round to the side after 4 s without a line, throw gas from 4 stars.

### 3.12 Shooting from vehicles and the board
- Pistol, revolver and SMG only. Right mouse aims, left mouse fires, wheel or 1 to 5 changes. Spread x2, x3 above 20 m/s; own car skipped with the `skip` argument of `carsRay` (37714).
- One hook covers all: `Player::write()` (58156 to 58181) runs after `sk8.write()` (74125 to 74126), so it can re-pose arms with `ik2` on the finished skeleton for car (58175), motorcycle and BMX (58178) and board (58162, returns early today) and set `s.item` and `s.aim`.
- Car: he sits on the left. Aim to the left: left arm out of the window; to the right: right arm across. The pane on that side breaks at the first shot (`VP_GLASS_L/R`, 31116 to 31119). Forward beyond 35 degrees off the bonnet: not possible.
- Motorcycle and BMX: left hand free, all round except 40 degrees behind. Board: right hand, all round, not during tricks.
- `drawItem` needs the left hand (bit 32); it reads only right-hand joints today.
- Occupants become hittable: a bullet that enters above the belt line within the cabin hits the driver with 60 %; the hero in a car then takes x.15 instead of being immune (56921). How civil drivers and passengers are represented was not read beyond `eject` (52084) and `stepOut` (52123).

### 3.13 Armed enemies
- `Police::person()` / `thug()` get a weapon from a small table per role; the shooting functions read `ARMS`.
- Magazines for enemies: after `mag` shots they duck and reload for the time in the table, visible with the left-hand animation and audible. This is the player's moment to move.
- Shotgun: they come to 9 m, one blast per 1.3 s, pellets .10. Rifle: bursts of 3 at up to 45 m, .16. Range of fire: 1.4 x R with R = pistol 20, SMG 22, shotgun 10, rifle 34 (58486); this ends B-type distance abuse.
- **Dropped weapons:** at `n.out` (58298) a `Drop { vec3 p; int w, n; float t; }`, at most 24, 60 s, with a third of a magazine to one magazine; officers' pistols too; walking over it takes ammunition, a new weapon is taken with E if the slot holds another. Lives in `Places` beside `PICKS`, drawn like them. Money from people belongs to world.md.
- **Crew against police:** getaway crews and officers should shoot at each other. The bullet already separates the sides (56913); missing is a target per actor (`Actor::foe`, -1 = the hero) read by `act()`, `shootout()`, `shoot()` and `lineFree()` instead of `mark()`. High value for a living city, middle risk because `act()` is full of the hero.
- **Gangs:** `thugLook(r, gang)` already has four colours (54168 to 54181). `gang()` and `thug(..., weapon)` can be used at once by jobs and by street corners; where and why is world.md's subject. Group of 3 to 5, hostile when he aims at them or stays longer than 6 s, no police stars for shooting them unless somebody sees it.

### 3.14 Wanted level

| Stars | Today | Proposed |
|---|---|---|
| 1 | 1 car, nightstick, arrest | as today |
| 2 | 2 cars, guns only if he has just fired | as today, one of four officers carries a stun gun (range 6 m, 2 s stun, no damage) |
| 3 | 3 cars, guns, roadblock | every second car has a shotgun in it |
| 4 | 4 cars, 1 SUV, helicopter without fire | SUV crew: two SMGs, one rifle, one who throws tear gas (cloud 3.5 m for 8 s: view sways, .02 per s, aiming spread x2) |
| 5 | 7 cars, 2 SUVs, 2 vans, helicopter fires | vans: shield man in front (torso covered from the front, must be flanked, legs or grenade), rifles; a marksman in the helicopter or on a roof: a visible red dot rests on the hero 1.2 s before each shot, .36 of the health |

- Limits of the engine: 26 actors, 14 units. More simultaneous shooters: {1,1,2,3,4,5}.
- Armoured vest on SWAT visible; helmet falls off after its hit (debris slot).
- `police.cap` limits the stars per job (67491, 69277) and stays.

### 3.15 Shop, armour, loss
- Round 2: guns are sold through the common counter of world.md (B1) at Sal's stall (65436) and at the ten ELDRIDGE PAWN shops of its register (B3), not through a panel and branches of my own. Goods appear with finished jobs: revolver and shotgun after job 3, rifle after 6, scoped rifle after 9, launcher after the last. A trunk sale at half price (world.md C12.7).
- Economy as found: jobs pay 100 to 25000 (66668 to 66758), vehicles 3000 to 40000 (66767).
- Armour: light vest .5 for $250, full 1.0 for $600; shown on the body.
- Loss, round 2, after world.md C4: hospital keeps the weapons, halves the ammunition and sends a bill; arrest puts the weapons into a locker that must be saved, and asks for bail. `ending()` 57588 to 57592.
- A purchase is saved only by the once-a-minute write or on quitting; save after a purchase.

### 3.16 Scope
- Right mouse with the scoped rifle: eye at the head, fov .22, wheel to .11; needs `player.camDir = norm(v.at - v.eye)` beside `camEye` (62434) because the view centre is about .025 rad above `hero.look` (62406). Sway .003 rad, SHIFT holds the breath for 4 s (stamina). Mask with `ink.ring` and black boxes, hairlines, distance in feet. Hero hidden as when the eye is nearer than .42 m (58122).
- Far crowd: see B12. Levels of detail follow the zoom for people (53757) and cars (48505), not for riders (48378).

### 3.17 Launcher
- Straight flight 45 m/s with smoke, light and `SX_LAUNCH`; `blast(at, 3.0, 9.5, by)`; back blast floors people within 2 m behind him; one rocket at a time; walking speed 2.3 m/s with it.

### 3.18 Saves
- Appending weapons is compatible: `set("guns")` and `row("ammo")` read what is there. New optional line `v.row("clip", clip, WP_N, 0, 999)`; when it is missing, `mend()` (72686) fills `min(mag, ammo)`. `Saves::take` 73760 to 73771 and `apply` 73812 to 73870 copy it. Never reorder the enum.

## 4. Cost [believed, to be measured]
- Shotgun: nine times `W.sight` + `W.ray` + `carsRay` + 98 people in one tick; ranges are short (35 m). The time of one ray was not measured. If it is too much: collect the solids once with `W.near`.
- Fire: 24 patches at about 12 flames per second give about 200 flames and 190 smoke puffs alive out of 5200 particles; at most 6 lights out of 480.
- Drops, grenades, hit marks: a few dozen instances and vector shapes. No new field in the replay ring (30 MB, 3600 ticks) except wider use of `deb` and `item`.
- Memory of the new sounds: about 20 clips, under 25 s in all.

## 5. Ranking by fun per risk (provisional)
1. Gun feel with the aim fix (B1, B10, 3.3, 3.4)
2. Shotgun, revolver, rifle and dropped weapons (3.5, 3.13)
3. One blast and grenades (3.8, 3.9)
4. Shooting from vehicles and the board (3.12)
5. Fire and molotovs (3.10)
6. Enemy reloads, new enemy weapons, wanted level, crews against police (3.13, 3.14)
7. Slots and wheel (3.6), needed early for technical reasons
8. Crouch and cover (3.11)
9. Melee depth (3.7)
10. Shop, armour, loss rules (3.15)
11. Scoped rifle (3.16)
12. Launcher (3.17)

## 6. Build order: every step leaves a working game
0. Table, helpers, slots instead of the K_1 loop, fixes B1 to B9, B13, B18. The game plays as before, only correct.
1. Magazines, recoil, bloom, zones, push, hit marks, damage direction, save line `clip`.
2. Revolver, shotgun, rifle, their sounds, dropped weapons.
3. Mouse wheel and weapon wheel.
4. Melee.
5. `blastAt`, `cars.shock`, `blast`, grenades.
6. Fires and molotovs.
7. Crouch, cover, B19, enemy magazines.
8. Shooting from vehicles and the board.
9. Wanted level, SWAT roles, crews against police.
10. Shop, armour, loss rules.
11. Scoped rifle with far crowd.
12. Launcher.

Test without starting the game: extract `person()`, the aim ray and the cone into a console program and repeat the table of B1; simulate the time to kill for 3.2; save round trip with an old file (`SaveOut` / `SaveIn`). In the game, by the lead: a person 5 m away with a wall 30 m behind, crosshair on the body, right mouse: today the dust must appear on the wall.

## 7. Risks
- **Conflicts in one file:** steps 0, 1, 7 and 8 touch `arms()`, `standing()`, `sight()`, `ModeCam` and `corner()`, which feel.md will also want. New systems should be contiguous new blocks (`ARMS`, `Lob`, `Blaze`, `Drop`).
- **Balance:** all numbers in `ARMS`; B16 changes the difficulty more than any new gun, because enemies stay on their feet. Do it together with better hit feedback.
- **Saves:** append only.
- **Performance:** see section 4; measure the shotgun and 24 fires.
- **User's earlier complaints that must not come back:** flying tyres by the dozen, yelling skid sounds, glowing artefacts at windows, heavy traffic.
- **Taste:** hands-up, robbery and gangs change the tone; decide with world.md.

## 8. Borders with the other two reports
- feel.md: recoil in the camera, crosshair, meaning of R, T, wheel, H; HUD sticker and damage arcs.
- world.md: gang corners and their reason, armed jobs (no job needs or gives a gun today), shop branches and unlocks, money from people, robbery of people who hold their hands up (M_HANDS 52865, within 11 m).
- Both were read in full after this report was written; see combat_attacks.md.
- `base/README.md` contains one line that conflicts with rule 6 of the brief (it says where the game comes from). Not changed; for the lead.

## 9. How sure is all this
- **Verified by reading:** sections 1 and 2 with their line numbers, except where marked.
- **Computed outside the game:** the tables of B1 and B10, the survival times, today's hits to kill (script `today.py` in the scratch folder `tools/combat`, may be cleaned up; its inputs are the numbers of section 1). By hand only: crouch heights, muzzle heights, B19, hits to kill of the new table, hit shares.
- **Believed, not checked:** everything in section 4; that `r.dir()` is uniform; the look of all poses and meshes; the sound recipes (never heard); the licences of the recordings; that reading a shorter `ammo` line from an old save leaves the rest at zero (the reader was described as tolerant after an earlier reading; test it).
- **Least sure:** the balance after B16, how good shooting out of a car will look with `ik2` alone, and the price of nine rays per tick.

## 10. Where to continue

**Read end to end:** weapon enum and `Hero` (35108 to 35144); player combat 56661 to 56950; driving, death, events 57429 to 57640; poses 57786 to 57950 and 30792 to 30872; `makeGuns`, `drawItem`, `draw`, `sight`, `write` 58048 to 58181; police 58184 to 60086; pickups and stall 65380 to 66100; blast, debris, props 45144 to 46128; world rays 27820 to 27965; particles 35154 to 35600; gun sounds 39225 to 39484; HUD corner 70560 to 70682; saves 72620 to 72735; tick order 74080 to 74132; far crowd 53352 to 53480; camera 62129 to 62441.

**Read since:** `Rng::dir` (326 to 329) is uniform on the sphere, so the hit shares in 3.2 hold as arithmetic; `driving()` and `bikeCtl` for free keys; window.inc and platform.cpp for the wheel; the board on his back is `life.boardMesh`, placed by `Snap::boardP` and `boardQ` (74329, 58173); world.md and feel.md.

**Not read, needed later:** occupants of civil cars; cost of `W.ray`; `mixSnap` for any new snapshot field.

**Facts that save time**
- `sk8.write` runs before `player.write` (74125): one place to re-pose arms.
- `Debris`: 40 slots, evicts the oldest or farthest, collides with walls and ground but not with cars or people (45144 to 45323). Ids below `PR_COUNT` are props, from 100 car parts (at most about 370).
- `Solid::hit` (5285): a ray that starts inside a solid returns 0.
- Events: pushed into `now`, read from `last` in the next tick, 256 per tick. `by`: -1 nobody, 0 player, 1 civil, 2 cop, 3 racer, 4 gang (31134).
- Canvas: `ui` and `ink` are 720 units high; vertical k = 360 / tan(fov / 2), 764.6 at the aiming fov .88.
- Real people exist to 34..74 m, figures to 90..150 m.
- Voices: 127 clips; `enum Vox` 39011. Vehicle clips: 26.
- Files use CRLF; compile only through `build.sh`.

**Next steps**
1. Not started: simulate table 3.2 (zones, bloom, falloff, moving) and the hero under the fire of 3.13 and 3.14 in a console program; correct the numbers.
2. Not started: prove B1 with a program that takes `solveBody`, `moveBody`, `aimPose`, `muzzle`, the aim block 56734 to 56739, the camera 62273 to 62406 and the person test 56906 to 56911 unchanged out of the source. combat.md says 49.5 m and 38 m, feel.md says 32 m.
2b. Close the "not read" list, above all car occupants.
3. Write the exact key values of `CL_THROW`, the reload phases per gun and the parry window as code-ready tables.
4. Check the licence pages of the recordings by hand.
5. Answer world_attacks.md and feel_attacks.md (not written when this was saved), and close the open points of combat_attacks.md.

## 11. Fists and clubs (24 December, built)
- **Heavy blow.** The first blow comes at once, as ever (0.09 s). Whoever keeps the button down draws back for a heavy one (`Player::windUp`, clips `CK_HEAVY`, `CK_SMASH` from over the head) and strikes when he lets go; up to 0.6 s of waiting makes it stronger. Fists .26 to .58 of a life and the other one on the floor, clubs 1.3 to 2.2 times their blow, on one opponent, cars get more dents. He turns with his opponent meanwhile.
- **Guard and parry.** Aim (Q, right button) with fists or a club: a proper stance (`CK_GUARD`), blows from the front take a quarter. Fists that go up within `PARRY` = .26 s before the blow arrives turn it aside: no harm, the attacker stands there for 1.3 s, and the next blow within 1.4 s counts 1.9 times and goes through a guard. The world holds its breath for a third of a second. Waving the fists about does not parry (they must have been down for .3 s).
- **The others.** They see a blow begin and raise their fists now and then (`Actor::ward`): light blows take a fifth, a heavy one breaks through and leaves them reeling. One series in four opens with a heavy blow of theirs, whose arm stays back for .38 s, time enough to see it.
- Nobody in front: he turns to whoever is at him from behind.
- Tests: `lab fists` for the numbers, `lab fistshow [hour]` for the pictures, ten limits in `suite arms`. Not judged: how it feels in the hand, how it sounds.
