# Attacks by the feel and performance critic on combat.md and world.md

> **Of 23 December, before anything was built.** Kept because the arguments still help whoever builds the parts of `world.md` that are missing. What has become of combat and driving stands at the top of `combat.md` and `feel.md`.

Status: saved early because the plan changed (graphics first). Both reports were read in full. Line numbers refer to `gridlock.cpp` at tag `baseline`. Entries marked **[checked]** were confirmed in the code; entries marked **[to check]** come from reading the two reports against my notes, and the cited lines must be looked up once more before anybody acts on them. Nothing here asks for a feature to be dropped: every demand is a change that makes the feature work.

## A. Against combat.md

**A1. Scoped rifle to 400 m and the launcher (3.2, 3.16, 3.17). Severity high. [checked]**
Solids exist only in live tiles: full detail within 150 m, dropped beyond 230 m (`commit` 28113, `stream` 28296). Passers-by exist to about 74 m and drawn figures to 150 m. Beyond that a shot goes through buildings and finds nobody, and the scope shows the coarse far look of the city.
Change: while a scope is up, `stream` gets a second point on the look line (the same mechanism as S2 in feel.md), the range is cut to the last loaded ground along the ray, and the near look is used inside the scope cone. Name the extra memory (12 to 40 MB for two or three tiles).

**A2. Automatic rifles and the 56 voices (3.5, 3.14). Severity high. [to check]**
A 0.9 s clip every 0.105 s keeps 8 to 9 voices busy per shooter. The hero and five officers need about 50 of 56 voices, so engines, steps and speech get stolen.
Change: one or two voices per shooter for automatic fire; a new shot cuts the tail of the previous one of the same shooter over 10 ms; the tail is one shared distant layer. Entries for the new shots in `tell` 43782, `reach` 43740, `soothe` 43553 and the echo tables 42549-42569.

**A3. Several weapons per slot (3.6) contradicts "E swaps when the slot is taken" (3.13). Severity medium. [checked in their text]**
Change: with several per slot nothing is swapped; E is needed only for a weapon he already has (takes the ammunition) and walking over it takes new ones.

**A4. Keys. Severity high, shared with world.md. [checked in their text, uses of T, R, E to be listed once more]**
T is retry (69272), the weapon wheel here and "leave the counter" in world.md. R is reload here and back to the pavement (56418) or righting a car. E is take, talk, get in, start and buy. While the wheel is open the mouse must stop turning the view (`mcam.look`, 74268), and sound does not slow down with the simulation at 0.15 speed.
Change: one table of keys by situation, owned by one of us, before anybody builds; the sound thread gets the time factor.

**A5. `makeGuns()` 58102. Severity medium. [checked]**
`if (!gun[w].n) makeGuns();` rebuilds and uploads every gun at each draw while one weapon has no mesh, and is a first-use hitch. Ten more meshes make it worse.
Change: build during loading, one "made" flag.

**A6. Grenades drawn through held `Debris` slots (3.9). Severity medium. [to check]**
40 slots, the farthest or oldest is reused, so a grenade can vanish in flight during a crash.
Change: own array of 12 with its own drawing call and recorder field.

**A7. `item & 31`. Severity medium. [to check]**
The report lists four readers. The replay, the police and the drawing of other people must be searched for further readers of these bits.

**A8. Costs. Severity medium.**
All costs in section 4 are believed. Fire and smoke are overdraw on a graphics card already at 8 to 11 ms. Change: cap by covered screen area, measure with the capture tool.

**A9. View sway, recoil, hit marks, arcs, red edge, reload bar, magazine text. Severity medium.**
Six things write to the camera or the middle of the screen. Change: one function that owns view offsets (added after `ModeCam::update`, limit 3 degrees in total) and one HUD list by priority, at most two messages at a time.

**A10. Two recoil tables.** Theirs is by weapon and better argued; mine (S6) is withdrawn in favour of theirs, except the limit of 3 degrees in total and the return of 60 % within 0.18 s for the pistol.

## B. Against world.md

**B1. Walk-in shops 3.15 m deep (B4). Severity high. [checked in their text; camera numbers checked in 62255-62276]**
Between the door pane and the counter are about 1.2 m, while the camera on foot wants 3.5 m, 5.4 m or 2.3 m. It ends inside the hero, who is hidden below 0.42 m. Officers have no path-finding, so a player inside a shop cannot be reached.
Change: a fixed camera high in a corner of the shop (the tape look exists), aiming by lock-on inside, and officers who take positions at the door and wait, with a shout and a time limit.

**B2. "Shut for 8 minutes" (C5). Severity medium. [checked]**
Tiles are built once with their shapes; closing a shop by rebuilding its tile costs up to 76 ms and 12.6 MB. Change: a roller shutter as a moving mesh with one switchable solid; the state is kept outside the register that the tile threads read.

**B3. Hiring people (B5). Severity high. [measured in part]**
The report counts on about 12 free places. My runs show all 72 places of passers-by in use at Times Square and 42nd Street after 8 s. Change: `hire` must take the farthest unseen passer-by when none is free; to be confirmed at 52178-52199.

**B4. Street events 40 to 90 m ahead (C12). Severity medium. [checked]**
`seen` 50854 counts everything within 130 m of the view as visible, so people would appear in plain sight. Change: spawn round a corner or behind a vehicle, or start from people who are already there.

**B5. Waves from the police pool of 26 (C13, D). Severity high. [to check]**
A turf fight with police response needs both from one pool; when `thug()` finds no place the wave never ends. Change: reserve places per wave, end the wave by count of living enemies, and a time-out.

**B6. Money. Severity high. [arithmetic from their own numbers]**
The hot list alone pays about $74,000 an hour, businesses up to $39,000 an hour, against about $366,000 of things to buy: everything is bought in three to four hours, which is their own finding A2.1 again. Change: hot list at a third, businesses paid per finished errand instead of per minute, and running costs (ammunition, repairs, hospital) that grow with the level of the player.

**B7. Teleports "11 to 68 ms" (F3). Severity medium. [measured]**
The same jumps cost 69 to 197 ms, nearly all of it waiting for tiles (feel.md 2.1). A dip to black alone still freezes the picture. Change: build on S2 (tiles kept or built ahead, no blocking stream).

**B8. Bars. Severity medium. [to check: `Dash` 35872-35931]**
TILL, PULSE, NOISE, SEEN and the reload bar want the one bar of `gDash`. Standing still for 8 to 14 s at a till is dull. Change: 5 to 7 s, faster while aiming at the clerk or after a warning shot, slower when looking away.

**B9. Saves. Severity low. [to check: 72639-72735]** `jobs2` is not needed if the sets are stored as 64 bits in one line; the hospital locker must be saved, or quitting deletes the player's weapons.

**B10. Register of shops "almost nothing" (B3). Severity low.** Not measured by anybody; measure `plan` and `modules` over all 351 blocks in the harness before relying on it.

## C. Theirs is better and should win
- combat.md: weapon table with one row per weapon and its helpers (replaces the weapon part of my S4), cross that shows the real spread (B10), thin solids in `W.clear` (B8), muzzle through walls (B9), one function for all explosions, their measured miss table for the aim (B1), recoil by weapon.
- world.md: repairs before new systems (S0): side jobs wiping the wanted level, spray shop with officers watching, money while asleep, job numbers from 100; the register of places as the base for everything else; completion page.

## Where to continue (phase 4)
Look up every entry marked [to check], then answer combat_attacks.md and world_attacks.md.
