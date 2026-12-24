# Combat attacks world.md and feel.md

> **Of 23 December, before anything was built.** Kept because the arguments still help whoever builds the parts of `world.md` that are missing. What has become of combat and driving stands at the top of `combat.md` and `feel.md`.

Written by the author of combat.md. Line numbers are those of `gridlock.cpp` at tag `baseline`.

STATUS: interrupted on request, because graphics comes first. Both reports were read in full. Every point below says how it was checked:
- **[code]** I read the cited lines in the source.
- **[sum]** arithmetic on numbers that stand in the report itself.
- **[design]** a judgement, no proof possible from the code.
- **[open]** suspected, still to be checked.

Severity: A = will not work or breaks something, B = will work badly, C = small.

---

# 1. Against world.md

### W1. The free keys are named wrongly (B1). Severity A. [code]
"Only Y and 6 to 0 are free." On Windows 6 to 0 never reach the game: `macKey` (windows/platform.cpp 774) maps scan codes 7 to 11 to -1. In the other direction the statement is too narrow: `mapKey` (74349 to 74356) gives L, U, I, O, N and 5 no use on foot, and `driving()` (57429 to 57491) and `bikeCtl` (46361 to 46376) use neither J, K, Q, L, U, I, O, N nor 1 to 5.
Demand: strike the sentence, use the key table in combat.md 3.6 as the common one.

### W2. "Return or T to leave" the counter (B1). Severity B. [code]
T is already "try again" (`gKeys.retry`, 66987, 69272) and becomes the weapon wheel when held. Everybody will press ESC, and ESC opens the pause menu before missions see it: `Game::menu` 74217 and 74225 run before `tick`. RETURN sets `gKeys.ok` (66988), which also confirms.
Demand: E or RETURN buys, ESC and F leave; `Game::menu` must hand K_PAUSE to an open counter first. The mouse wheel moves the choice (it does nothing in play today, window.inc 114 to 124).

### W3. `jobs2` is not needed and creates a second truth (E2). Severity B. [code]
`SaveData::jobs` is already `uint64_t` (72625) and `v.set("jobs", jobs, DEF_N)` writes the numbers of the finished jobs, one by one (72640, 72708 to 72713). With `DEF_N = 24` the old line simply holds more numbers. 24 jobs also fit the 32-bit masks `done` and `told`.
Demand: strike `jobs2`. Widening `done` and `told` is optional and must not come with a new line in the file.

### W4. The best verb is locked behind fourteen jobs (C5). Severity A for fun. [design]
Holding up a shop opens with job 14, that is after the whole first story and two more jobs. It is the thing a player of this genre tries in the first ten minutes, the raised hands already exist from the first minute (52616), and world.md itself calls the missing answer finding number 8.
Demand: tills open from the start in liquor, deli, donut and pawn shops; job 14 raises the takings and adds the bigger targets.

### W5. The armed clerk cannot exist as described (C5). Severity A. [code]
"Pawn and liquor clerks fight back." Clerks hired with `life.hire` are passers-by, and passers-by can only punch: `M_FIGHT` (52953 to 52984) has no weapon. Only `Police::a` holds armed people.
Demand: the clerk who fights is released and replaced by `police.thug(p, yaw, WP_SHOTGUN, look, true)` in the same tick, on the same spot, with the same look. `thug` returns -1 when all 26 places are taken (58209 to 58252); then he raises his hands instead. Combat delivers the shotgun and the pose for `PK_AIM` (37983).

### W6. `enlist` cannot give armed suspects (C7). Severity A. [code]
"Use `police.enlist` (59014) and `police.gang`." `enlist` writes `n.weapon = WP_FISTS` and `n.boots = true` (59020, 59024): it always makes bare-knuckled Boot Boys. `gang()` (59003) takes a weapon but creates a `Squad::CHASE` that hunts the player, not a suspect who flees and shoots back.
Demand: suspects are a `Squad::CROOK` with a weapon (as in `crooks()`, 59524) and with `hostile = true` once he gets close; `getOut` 59142 needs a condition for it.

### W7. Police work with a gun is a crime (B0.1, C7). Severity A. [code]
World.md raises the cap for vigilante work from 0 to 5 stars. Then the first shot at an armed suspect costs at least two stars: `EV_SHOT` by the hero is `crime(.3, 2)` wherever somebody sees it (58864 to 58866), no matter whom it is aimed at. Hitting a thug is no crime (58857), the shot is.
Demand: `Police::licence`, true during vigilante work and for a few seconds after an armed enemy has fired at the hero: shots are no crime then, hits on passers-by and officers still are.

### W8. Turf fights and police share 26 people and 14 cars (C13, B5). Severity A. [code]
Waves of 4, 5 and 6 come from the same pool as officers (`LAW_N` 26, `UNITS` 14, 54014 to 54165). A shoot-out in the street raises the wanted level, five stars alone bring seven cars, two SUVs and two vans. `person()` then returns -1 and the wave never appears; a script that waits for "wave beaten" hangs or passes at once.
Demand: count only people that were really created; `police.cap` 2 while a corner is fought over; gangs also shoot at the police (`Actor::foe`, combat.md 3.13), which must be built before turf and before the "two friendly lookouts".

### W9. Bullet-proof plates that four bullets defeat (C1, B2). Severity B. [code]
The hooks listed for `plate` all lie in `Garage::hurt` and its relatives. The hero's own shots into a tank bypass them: `softSpot` takes .28 directly from `c.health` (56888). Tyres "that cannot be punctured" must be tested inside `Police::puncture` (59776), because it has three callers (56882, 58442, spike strips from 59793).
Demand: `plate` also multiplies in `softSpot`; the tyre test sits in `puncture`.

### W10. Passive income puts back the fault it was meant to cure (C10, E1). Severity B. [sum]
Their own table: one-off money in is 208,000 + 138,500 + 20,000 + 12,000 = 378,500. Money out is 155,000 + 87,000 + 64,000 + 45,000 + 15,000 = 366,000 before a single bullet is bought. The economy closes without any passive income. All businesses together add about $650 a minute, 39,000 an hour, for ever. After two hours money is meaningless again, which is finding number 1.
Demand: P/480 a minute, full at P/20, and the running costs of combat (ammunition, vests, rockets) counted on the spending side.

### W11. Twelve new jobs and not one uses the new weapons (Part D). Severity A. [design]
Combat adds ten weapons. The arc names no weapon that is handed out, needed or carried by an enemy, although jobs 17, 19, 21 and 23 are fights.
Demand, as a start: 14 hands out the tire iron; 16 lets him shoot the aerials' insulators from the next roof with the scoped rifle, borrowed for the job; 17 gives the shotgun, enemies with bats, pistols and one SMG; 19 gives four grenades for the convoy; 21 a rifle and an ammunition box on the block, waves with SMGs and shotguns; 23 LOUD opens the roller gate with one rocket instead of a truck. Each job adds its weapon to the shop.

### W12. The locker forgets everything on quitting (C4). Severity B. [design, save format code]
"Within the same session" means that whoever is arrested and stops for the evening loses his guns without a word. Two lines (`locker` as a set, `lockerammo` as a row) cost nothing in this format (72708 to 72723).
Demand: save it.

### W13. Shop windows as targets (C6). Severity B. [code]
A bullet that hits a building makes dust and a sound and nothing else (56941 to 56948), and `blow()` tests people and cars only. "Break the glass with bat, bullet or bumper" needs one function in the register, `stores.struck(point, normal)`, called from those two places.
Demand: name that function in B3; combat calls it.

### W14. Walk-in shops and officers (B4). Severity open. [open]
Not checked: whether `Police::go` and `course` (58344 to 58364) find a way through a door 1.15 m wide, and what happens when they do not: a player in a deli would be safe for ever. Needs a test in a console program before 325 shops are carved.

## What is better in world.md and should win
- **Hospital and arrest as two different events** (C4) beats combat.md 3.15. Ammunition halved, bill, locker and bail are taken over, with W12.
- **The register of real shops** (B3) beats my "two more branches". Guns are sold at Sal's and at the ten ELDRIDGE PAWN shops, through the common counter (B1), not through a panel of my own.
- **One counter for everything** (B1).
- **Weapons from a trunk at half price, one in five is a brick** (C12.7).
- **Any side job wipes the stars** (A2.3): true [code: 69197 to 69204, 69277, 69290], and it must be fixed before the wanted level is made richer.

---

# 2. Against feel.md

### F1. The size of the aiming fault (1.1). Severity C. [open]
Same fault as B1 in combat.md, found independently. The numbers differ: 32 m in an open street there, 49.5 m (pistol) and 38 m (SMG) here. feel.md treats both guns alike and leaves out the hand's own offset (.05 and .12 m, 30868) and the length of the gun (56703). A program with the original lines must decide; it is the first step when combat gets its turn. The fix is the same in both reports.

### F2. Recoil that pulls the sight off the target (S6). Severity B. [design]
"60 % recovered in 0.18 s." A player who holds the sight down with the mouse has already recovered; the automatic return then drags the view below the target, more with every shot.
Demand: only what the mouse has not yet compensated is given back. The mouse travel of the last .3 s is known in `ModeCam::look` (62138).

### F3. Recoil numbers belong to the weapon table (S6). Severity B. [design]
S6 fixes values for pistol and SMG only. Ten more weapons follow. Pistol .35 degrees and SMG .20 there, .69 and .37 in combat.md.
Demand: `climb` and `sway` in `ARMS`. Start with the values of feel.md for these two; mine were twice as strong and not tested.

### F4. "Is a gun" is written in twelve places, not five (1.6, S4). Severity B. [code]
Complete list: 52058, 52616, 54034, 56667, 56709, 58110, 58904, 59372, 70360, 70615 with `>=`, 52159 and 52224 with `<`. Line 58172, named in 1.6, uses `gunOut()` and needs no change. 58447 (`!= WP_FISTS` means "bat") is one more trap.
Demand: S4 uses this list.

### F5. The mouse wheel has no way into the simulation (S7). Severity B. [code]
`Held` (74361) knows only things that are held. `in.hit` is cleared after the first tick (74276) and `in.mx` after the frame (74307). A wheel step sent as a key would be lost or doubled.
Demand: `int wheel` in `Input` (388), added up in window.inc `event`, read once in `arms()`, cleared at 74307. The wheel zooms the map today (window.inc 115); that stays.

### F6. New controls without keys (S8). Severity B. [code]
"Look left and right; shoulder swap" name no key. Free in vehicles are J, K, Q, L, U, I, O, N, 1 to 5. Free on foot are L, U, I, O, N, H, 5.
Demand: J and K look left and right at the wheel, N swaps the shoulder on foot, all in the common table.

### F7. Nothing on the camera for crouching, cover and the scope. Severity B. [design]
The pivot is fixed at 1.52 m (62182). A crouched player with a cylinder of 1.2 m would look over his own cover.
Demand: pivot follows the crouch, 1.52 to 1.10 m, back up in .18 s while aiming.

## What is better in feel.md and should win
- Times of the marks: hit .18 s, kill .35 s, arc 40 degrees for .9 s. Mine were .12 s.
- Sideways recoil as a number of its own.
- Two traps I had missed: a weapon without a mesh rebuilds all guns on every draw (58102), and `tell()` (43782) merges equal sounds within .07 s and 2 m unless they are exempt.
- Everything measured about spikes; explosions and grenades must not add a second cause.

---

# 3. Where to continue
1. Answer `world_attacks.md` and `feel_attacks.md` once they exist (not there when this was saved).
2. Close W14 and F1 with programs.
3. Not yet attacked for lack of time: world.md C8, C11, C12 (apart from item 7), C14, C15, the need chain of Part D against the script calls, and the cost of `Stores::build`; feel.md 2.5 (memory on the title), S9, S10, S12.
