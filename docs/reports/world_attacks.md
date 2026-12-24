# World and missions critic: attacks on combat.md and feel.md

> **Of 23 December, before anything was built.** Kept because the arguments still help whoever builds the parts of `world.md` that are missing. What has become of combat and driving stands at the top of `combat.md` and `feel.md`.

Status: saved in the middle of the work, because graphics now comes first. Both reports were read in full. Entries marked **[proved]** were checked in the source at the lines given. Entries marked **[to check]** follow from their text and from what I knew of the code, but the cited lines were not opened again.
Severity: A stops a builder or breaks the game, B wrong or badly balanced, C worth fixing.

## 1. Against combat.md

1. **3.4 and 3.6, reload on R. Severity A. [proved]**
   The report says R reloads when the magazine is not full, "otherwise R keeps its present meaning". That meaning (56418-56425) is a teleport to the nearest sidewalk, and it works exactly when the hero stands still on the ground (`len(hv) < .6f`). Players press reload out of habit with a full magazine. Every such press would throw the hero out of his cover.
   Demand: with a gun in the hand R never teleports. The way out of a corner stays on R only with empty hands, or needs R held for 1 s.
2. **3.15, "ESC leaves" the shop panel. Severity B. [proved]**
   ESC is `K_PAUSE` (comment at 369, front end 73256): it opens the pause menu.
   Demand: use the one shared `Counter` of world.md B1 for Sal, clothes, workshop and homes. Return or T leaves. Two different shop panels must not be built.
3. **3.6, T held for the weapon wheel. Severity B. [proved]**
   `gKeys.retry` is set on the press (66987) and read in the same tick (69272), so after a failed job the first touch of T restarts the job before the .2 s are over.
   Demand: retry fires when T is let go before .2 s, and the change is listed with these two lines.
4. **3.14, new five-star forces. Severity B. [proved]**
   Losing the police is far too easy for them to matter. `evade` (58967) reaches 1 after (6 + 1.5 x stars) / .8 seconds unseen, and then `clear()` removes all stars at once (58968-58971). Five stars vanish after 16.9 s, after 7.9 s outside the circle, and in another car after 9.4 or 4.4 s.
   Demand: stars fall one at a time. Each time `evade` is full, heat drops by one and `evade` starts again. Five stars then take about 66 s inside the circle. Without this the shield man and the marksman are wasted work.
5. **B12, promoting far figures for the scoped rifle. Severity B. [proved in part]**
   `promote` (53413) needs a free person from `slot()` and gives up without one (53423-53424). Passers-by take up to 60 of 72 (50912), and hired people of jobs and events use the rest. In a crowded street the rifle would again shoot through visible people.
   Demand: when no slot is free, take the farthest unhurt passer-by who is out of sight, and say so in the report.
6. **3.13, dropped guns against 3.2, prices. Severity B. [read in their text]**
   Every officer leaves a pistol, three stars bring shotguns, four stars a rifle. One chase gives $4,400 of guns, so nobody buys the ladder of 3.2, and money is again worth nothing (world.md finding 1).
   Demand: a found gun holds only what is in it. Ammunition is sold only for types that the shop has unlocked. Arrest takes found guns for good, bought guns go to the locker of world.md C4.
7. **3.13, crew against police (`Actor::foe`). This should win over mine, but it is at step 9 of 13. Severity B.**
   Turf (C13), the gang quarrel (C12.6) and the cash van guards (C6) all need it.
   Demand: move `foe` next to enemy magazines (step 7).
8. **Jobs with `police.cap` 0. Severity B. [proved]**
   While cap is 0, `police.clear()` runs every tick (69277, 69290). With grenades, molotovs and the launcher the player can flatten a block during such a job without any answer.
   Demand: the cap limits stars for driving offences only; shots, blasts and deaths go to at least 3 stars in every job.
9. **3.2, numbers without a simulation. Severity B.** The report says so itself. With B16 enemies stay on their feet, so all times to kill change at once.
   Demand: simulate before anything of step 2 is built.
10. **3.15, branches "one in New Jersey, one uptown". Severity C.** Real shops exist for this: ELDRIDGE PAWN at (981.0,-933.4) facing west on Madison Avenue is an open furnished shop of the generator [computed]. New Jersey has no furnished shops, so a stall like Sal's is needed there.
11. **B1 against feel.md 1.1. Severity C.** Combat says that free aim misses people nearer than 49.5 m (pistol) or 38 m (SMG) in an open view, feel says 32 m. One of the two offsets of the muzzle (.40 to .47 m against .37 m) is wrong. [to check]

## 2. Against feel.md

1. **S6 against combat 3.4. Severity A for a builder. [read in both texts]** Pistol recoil .35 degrees here, .012 rad (.69 degrees) there; SMG .20 against .37 degrees; 60 % back in .18 s against 70 % at 6 per second; hit mark .18 s against .12 s. Two people cannot build this.
   Demand: one owner. I would take the numbers of combat.md, because they belong to a table by weapon, and the limit of 3 degrees from feel.md.
2. **S7, key binding, "cost: none". Severity B. [to check]** Hints, lessons and the key sheet name the keys in fixed text (`keySheet` 70215, lessons 71356, 69271 "T: try again", all prompts "E: ..."). Free binding means that every one of these texts must ask for the name of the key.
   Demand: a helper `keyName(K_ACT)` and a count of the texts to change before this is promised.
3. **S8, look left and right, shoulder swap: no keys named. Severity B.** Combat already takes T, H, R and 5, and needs the mouse in vehicles.
   Demand: one key table for all three reports, see section 3.
4. **S10, longer slides. Severity B.** More sliding is more tyre noise, and the owner has complained about exactly this sound.
   Demand: only together with a check of the squeal level, and last in the order, as the report itself says.
5. **S12, shorter sound buffer. Severity C.** The gain is about 20 ms that nobody asked for; the risk is crackling on a laptop under load.
   Demand: drop it, or put it behind an option.
6. **S11 is last here and fourth in combat.md. Severity C.** Shooting from vehicles is one of the things players love most. I side with combat.md.
7. **S3, settling traffic in slices. Severity C. [to check]** Six rounds a tick run the virtual drivers six times faster for .24 s. The text does not say that drivers must not be turned into real cars near the player in that time.

## 3. Keys: proposal for one table

Known from the source: on foot W A S D, SPACE, SHIFT, X, V, Q, E, F, R, T, 1 to 4, J or left button, K, right button, C, Z, B, TAB, P or ESC. Free on foot: L, U, I, O, N, H, 5, Y. Windows does not deliver 6 to 0 (their finding).
- E act and buy, T short: retry, T held: weapon wheel, Return: leave a counter, W and S or the wheel: choose a row.
- R reload with a gun, held 1 s with empty hands: out of a corner.
- 1 to 5 slots, wheel: next weapon, H throw.
- Free for later: L, U, I, O, N, Y.

## 4. What is better in theirs and should win
- feel.md 5: `done` and `told` are 32 bits wide and 24 jobs fit, so my change to 64 bits (world.md B0.2) is unnecessary. Withdrawn.
- feel.md 2.5: black pictures until the near tiles are there, and traffic in slices. Every home, hospital and arrest of mine must use this instead of its own dip.
- combat.md B16 (push per weapon), 3.13 (`Actor::foe`, dropped weapons) and 3.4 (magazines): without them hold-ups that go wrong, armed vigilante suspects and turf are not fun.
- combat.md 3.15: after death only a quarter of the ammunition is lost. Better than my half. Taken over.
- feel.md 1.7 and 1.8: the trap lists for new kinds and icons are more complete than mine.
- feel.md S9: a route to the own pin beside the job. My hot list and courier work need it.

## 5. Where to continue
1. Open the lines behind every **[to check]** entry, and the defect list B3 to B19 of combat.md (56701, 58867-58876, 52010, 65965-65973, 56930, 27947, 58401, 56914, 57625, 51805, 58893). None of these was checked by me.
2. Compute the muzzle offset for B1 against 1.1.
3. Answer combat_attacks.md and feel_attacks.md when they exist.
