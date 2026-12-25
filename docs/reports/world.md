# World, missions and economy: critique and complete upgrade design

> **State on 24 December 2026.** Parts A to H are the study and the design from before the work; most of the design is **not built yet** and is the largest reserve of ideas for the game. Built since:
>
> - **The beginning.** A new game begins on foot with a call from Murray and a stolen cab; the skateboard is an optional job (`lab first`).
> - **Five weapon jobs from Sal** (TARGET AUDIENCE, RETURN POLICY, DRIVE-THROUGH, LONG DISTANCE, EVERYTHING MUST GO), one for each kind of gun; her shop front with a counter; SAL'S RANGE afterwards. 17 jobs in all (`DEF[]`, `Missions::script`). `Gallery` is what one shoots at, `MARCH` sends somebody to a place.
> - **Side jobs:** six races (`RACES`), two of them on the water, all of them giving back a vehicle to whoever loses his (`regate`); scenic flights with the helicopter (`Missions::flights`); the range.
> - Everything beyond the town: `wild.md`, `craft.md`.
>
> - **What a job means to the law (25 December).** Every job says it in its own row: `Rules` (most stars, grip, ease, what is allowed) in `DEF[]`, for side jobs in `rules()`. Nobody can start a job while he is wanted, and no side job wipes a star any more. A fare says what he thinks of a chase and pays 20 % less for each star, guests of a scenic flight lose their calm, nobody gets into a cab with a siren behind it. With the badge on he may ram the suspect and nobody else; at the range and with the shots of a job he may shoot.
> - **Spray shop:** not while anybody of the police sees him, $150 and $100 for each star, and only as many stars go as he can pay for. A car of his own keeps its new colour.
>
> **Tests:** `lab story [job]` plays every job to its end, `lab film <job>` takes two pictures of every stage, `lab work`, `lab workshow`; `lab rules` prints what a job and the spray shop do with the stars; suite parts `story`, `rules`.
>
> **Findings of part A that still hold:** 1 money buys little; 2 no stolen car can be kept. Of B0 the points 1, 2, 3 and 9 are done, 10 is open. Go on with B1 (Sal's counter exists and can become the counter of everybody), then C1 and C2.

Field: missions, side activities, economy, properties, shops, vehicles as possessions, gangs, the wanted system as a loop, collectables, reasons to explore.
Source studied: `gridlock.cpp` at tag `baseline`, commit `c8a28b0`, 74,914 lines. Every line number below refers to that file.

How to read this file

- Part A is what is true today and what is wrong with it. Each claim has a line number.
- Part B is the shared foundation every new feature stands on. Build it first.
- Part C is the features, one specification each.
- Part D is the second story arc with its full text.
- Part E is economy, save format, map and HUD tables.
- Part F is the ranking, the build order, the risks and the conflicts with the other two fields.
- Part G says what is verified, what is only believed, and what is missing. Part H is a reference for placing things, then comes an appendix of computed positions.
- The last section, "Where to continue", is for whoever takes over.

Status of this file: saved when the work was paused. Part A is finished. Parts B to F are complete as a design, but points marked [U] are unverified and the full dialogue is not written.

---

# Part A. What the game has, and what is wrong

## A1. What is already there (so that nobody proposes it again)

| System | Where | What it does today |
|---|---|---|
| 12 story jobs in a dependency tree | `DEF[]` 66668, `script()` 67486 | phone calls, talking scenes, checkpoints, restart with T, one ending |
| Talking scenes | `talk(slot, beats, then)` 66967 | camera scene with subtitles, skipped on a rerun |
| Taxi | `taxi()` 68655 | fares from the kerb, streak bonus up to 10, timer, damage deductions |
| Vigilante | `vigil()` 68787 | one fleeing car after another, growing reward |
| 4 street races | `RACES` 68565, `street()` 68895 | three rivals, first place only |
| Motocross lap | `cross()` 68947 | gold under 62 s, silver under 75, bronze under 95 |
| 8 trick spots | `SPOTS` 68596, `tricks()` 68982 | score in 60 s |
| Lorraine's adoption list | `LIST` 68604, `yard()` 69017 | 8 vehicle kinds, bonus for the full list, then a new list |
| Murray's Motors | `STOCK` 66772, 69169–69185 | 4 vehicles, one at a time |
| One parked "ride" outside home | 69227–69259 | swaps between owned rides with E |
| 60 tapes, 20 stunt jumps, 8 plywood ramps | 65440, 65519, 65506 | cash per find and per ten |
| 3 spray booths | `SPRAY` 65432, `sprayStep` 65861 | repair, new colour, stars gone |
| 1 weapon stall | `PICKS` 65420–65423 | bat, pistol, SMG, vest |
| 6 free pick-up kinds at 27 places | `PICKS` 65391–65418 | food, armour, bribe, bat, pistol, SMG |
| Home | `SAFE` 65437 | sleep 6 hours, save |
| Rent after the ending | 69261 | $500 each game morning |
| Ambient getaway chase | `Police::crooks` 59524 | one crook car with a cruiser every 260 to 480 s |
| Smashing things for coins | `breakage` 66099 | meters, phones, carts |
| 36 parked stealable cars | `Lots` 60619 | come back after a while |
| Statistics page | `figures()` 73527 | 12 numbers and distance by way of travel |

The writing is the best part of the game. The deadpan tone ("Forty dollars an hour, and the hour is forty minutes", 67553) is a real asset and every new line has to live up to it.

## A2. The findings, worst first

**1. Money stops mattering after the third job, and there is nothing to buy.**
One-off income is about $208,000: story jobs $61,700 (`DEF[].pay` 66668–66757), tapes $53,150 and jumps $46,000 with their completion bonuses, races $7,400, trick spots $10,200, one full adoption list about $28,400, the lap $1,200. The only things to spend it on are four vehicles for $64,000 (`STOCK` 66772) and one table with four items (65420–65423). After the ending rent adds $500 per game day for ever (69263). There is no property, no upgrade, no clothing, no ammunition trade worth the name. In an open-world crime game money is the reason to go out again; here it is a score.

**2. Nothing you steal can be kept.** The central verb of the genre is "I found a fast car and it is mine now". Owned rides are only what Murray sells plus the limousine (`park()` 67126 is called from exactly two places, 67122 and 69179). There is one kerb stall (74.5, -3.4) at 69228. A stolen car vanishes with distance like any other. A resprayed owned car comes back in its factory colour, because `garageCol` is copied from `owns` (67133) and `sprayStep` never writes there.

**3. Any side job erases any wanted level, free, at once.** `idle()` starts a taxi shift, a police shift, a race, the lap or a trick spot without looking at `hero.heat` (69157–69205); only the story offers check it (69124). One tick later `police.cap = cur < 0 ? 5.f : 0.f` (69277) and `if (police.cap <= 0 && hero.heat > 0) police.clear()` (69290) wipe all stars. Five stars, press E in any cab: clean. This makes the whole police system optional. A taxi driver may also run people down for the whole shift, because the cap stays 0.

**4. The spray shop does the same with officers looking on.** `sprayStep` sets `hero.heat = 0` (65929) without asking `police.hunted()` (54124), which exists for exactly this. The price is `std::min(150L, hero.cash)` (65893), so it is free for a player who is broke.

**5. Dying and being arrested are the same event with a different picture.** One block of code serves both (57571–57596): lose at most $500, all weapons and the armour. No time passes, no vehicle is taken, no bill, no choice. Losing $500 of $60,000 is nothing; losing all weapons when bat, pistol and SMG together cost $1,760 to replace is a walk to a table. Neither is a consequence and neither is a story.

**6. The sleeping-money exploit.** Sleep adds six hours at no cost (66070) and the rent is paid when the clock passes eight (69261–69265). Four sleeps give $500. Any new passive income built on the clock would inherit this. Income must run on seconds played.

**7. The city is full of shops and you cannot use one.** `Kit::shops()` (8124) lists 23 kinds of shop with names, awnings, neon and furnished rooms behind the glass (`shopRoom` 8850): a pawn shop, a check casher, a liquor store, a barber, sneakers, records. I ran the game's own lot generator (`plan()` 11162, `modules()` 11335) in a console program: Manhattan has **366 such furnished shops, 325 of them open and 41 with the shutter down**, plus 5,078 painted shop windows, 148 bank fronts, 214 hotel doors and 139 parking garages with a real drive-in bay. Not one of the shops can be entered, robbed, bought from or owned, and no list of their positions is kept. It is the biggest gap between what the world promises and what it does, and section B4 shows that the list can be computed at start-up for almost nothing.

**8. Holding somebody up is built and leads nowhere.** Aim a gun at a passer-by within 11 m and he raises his hands (`M_HANDS`, 52616–52629, 52865–52873). Then he runs away. He never drops a wallet, a clerk never opens a till. The hardest part of a robbery (the readable reaction of the victim) already exists and pays nothing.

**9. Finished jobs can never be played again.** `offers()` skips everything that is done (69081). `pass()` contains a complete "(again)" branch with a quarter of the pay (67145–67148) that can never run. Twelve jobs is a short story; the best of them should at least be repeatable.

**10. Nobody but the player has enemies.** Thugs, officers and angry pedestrians all target only the player (`Actor` has no target field, 54016–54035; `M_FIGHT` 52953). The function that sends a car full of armed gangsters, `Police::gang()` (59003), is never called anywhere. Every enemy in every job is bare-knuckled (`goon()` 67095, `enlist()` 59024). For a crime game the streets contain no crime: the only criminal events are a scripted getaway car (59524) and whatever the player does.

**11. Side work forgets everything.** Fares driven, arrests made, the best streak and all race times are thrown away: `SaveData` (72624–72684) has no field for them. There are no milestones, so there is no reason to drive an eleventh fare. Taxi and police work pay for ever and lead to nothing.

**12. A completed city looks exactly like an untouched one.** There is no completion percentage. What is left to find is shown once, in credits that roll past for 90 seconds (73597–73633), and never again. Tapes appear on the map only within 45 m (66015); stunt jumps never appear at all, not even after they are done. The icons `BI_STUNT` and `BI_MONEY` have names in the map legend (72440) and are used by nothing.

**13. Travel has no purpose of its own.** The 27 free pick-ups have fixed places and fixed contents; nothing happens on the way except a chase every five to eight minutes. There is no reason to be in Turtle Bay, the Garment District or the Upper Side after the one job that passes through.

**14. Vigilante work is one encounter repeated.** The suspect never leaves the car, never shoots, never has company; you rub against the car until its health is under half (68850–68865). The reward grows to $1,900 per suspect while the difficulty rises only by 6.4 m/s of speed (68879).

**15. Races have no stakes.** No entry fee, no best times, no police, second place pays nothing at all and there are four of them (68565).

## A3. What this field must not break

- The deterministic start, the talking scenes and the checkpoints are good. New jobs use them unchanged.
- The vehicle pool (72, line 31183) and the crowd pool (72 people plus 26 law slots, line 34929) are tuned to the frame budget. Nothing here may raise them.
- Old saves must load. The save format allows it: unknown lines are skipped, missing lines keep defaults (72818–72839).
- The owner complained once about heavy traffic, howling tyres and flying wheels. None of the features below adds traffic; two of them (races with police, convoys) take slots from it.

---

State of Parts B to G: the design is decided and specified, but the work was stopped before every coordinate was checked and before the full dialogue was written. Marks used from here on:

- **[V]** read in the code at the line given, or computed by running the game's own generator in a console program.
- **[U]** unverified: my own rule of thumb, an estimate, or something nobody has tested.

Everything about the running game (frame rate, how it feels, whether a place is pretty) is [U]. Nothing was compiled into the game and the game was never started.

---

# Part B. The shared foundation

## B0. Repairs that come first (step S0)

1. **Side jobs must not wipe the police.** New table `struct SideRule { float cap, grip, ease; }`, one row per side job, used at 69277–69290 instead of `police.cap = cur < 0 ? 5.f : 0.f`. Taxi, paramedic, courier, vigilante and tricks: cap 5. Street races: cap 2. Motocross lap: cap 0. In `idle()` (69157–69205) the local lambda `spot(...)` gets `ok = hero.heat <= 0`, with the text "Lose the police first". The line `if (police.cap <= 0 && hero.heat > 0) police.clear()` (69290) stays for story jobs only.
2. **Job numbers.** `enum { TAXI = 20, VIGIL, ... }` (66787) collides as soon as there are more than 20 story jobs. Start it at 100. `CAP[]`, `GRIP[]`, `EASE[]` (67489) have 12 entries, so new jobs would silently get zero: move the three numbers into `Def` (66657). `done` and `told` are 32 bits wide (73833–73837), and 24 jobs fit: they stay as they are. `if (m == 11 && !again) finale()` (67151), rent `done >> 11` (69261) and the credits (73597–73640) are hard-wired to the first arc.
3. **Spray shop.** `sprayStep` (65861): refuse while `police.hunted()` (54124) with "NOT WITH THEM WATCHING". Price 150 + 100 per star. A player with less money loses only as many stars as he can pay for. Write the new hue back to `owns` for an owned car (`garageCol` is overwritten from there at 67133).
4. **Money on played time.** Rent (69261) and all new income count seconds of play, never the clock, or sleeping (66070) prints money.
5. **Replay old jobs** from HOME: a page "OLD STORIES" calls `begin(m, true, false)` (67043); the payout branch for repeats exists (67145–67148).
6. **Map.** Show the adoption board `WANTED`, money places with `BI_MONEY`, and jumps with `BI_STUNT` when done or within 150 m. When icons are added: `iconOf` (72211) has a table of 15 and a test `b < 15`; the legend `what[15]` (72439) and `b.icon >= 15` (72442) must grow with it.
7. **Car holders.** `Game::nobodys()` (74049–74079) decides which cars belong to nobody. Every new system that keeps a car must be added there or its car disappears.
8. `marks()` (73746) returns `std::array<long,10>` and must grow with the statistics.
9. **Stars fall one at a time.** Today `evade` (58967) needs (6 + 1.5 × stars) / .8 seconds out of sight and then `clear()` takes all stars at once (58968–58971): five stars are gone after 16.9 s, after 7.9 s outside the search circle, nearly twice as fast in another car [V]. New: when `evade` is full, heat drops by one and `evade` starts again; five stars then take about 66 s.
10. **`police.cap` limits driving offences only.** Shots, blasts and deaths reach at least 3 stars in every job.

## B1. One counter menu for everything

`struct Counter`: a title, up to 8 rows (label, price, note, enabled), a callback, and a camera that circles the thing being sold. Keys W/S to choose, E to buy, Return or T to leave; no new letter key is needed (only Y and 6 to 0 are free). It sets `missions.own` so that `keys()` (66984) reports the hands as tied. It closes when the player is hit or becomes wanted. Used by workshop, clothes, businesses, homes, garages, heist board and OLD STORIES. The drawing belongs in `Hud` next to `sheet` (70506–70581) and must be agreed with the feel critic.

## B2. Cars that can be changed

New small fields in `Vehicle` (31135): `uint8_t eng, brk, tyre, plate` (levels 0 to 3) and `horn`. Hooks [V]: engine push 45639, top speed `gearTop` 45581, grip 45690, brakes 45692, damage 45752, 45918, 46049, 46124, bikes 46461, 46563, 46579 and 46694–46707, punctures `police.puncture(car, wheel)`. If the drawing depends on a level (plates, ambulance livery), `VehS` (31186–31199) needs the byte too. No new `VehKind`: values are saved, range tests such as `>= VK_SPORTBIKE` exist, all tables are `[VK_N]`, and the feel report says a kind without a horn row makes the mixer output NaN (40404). Ambulance and cash van are liveries on `VK_VAN`, done the way `LawS::armour` (60006–60075) bolts police parts on.

## B3. The register of real shops (computed, not hand-written)

`struct Store { int kind; vec3 door; vec2 n; float w; bool gated; float shut; }` and `struct Stores { std::vector<Store> all; void build(); int near(vec3 p, float r, int kind); }`, built once at start-up by walking `gMap.block`, `Kit::plan(b)` (11162) and `Kit::modules(lot, edge, b.id)` (11335). Both are pure functions with their own random generators [V], so the list is identical in every game and needs no save field. For a furnished front the seed is `l.seed * 97 + (int)(i * 13 + k) + b.id * 5` (12447); the first `chance(.12f)` is the shutter (12148) and the next `chance(.5f)` the door side (8998; the barber's door is always on the right, 8999).

Result of running exactly this [V]: 351 blocks; 366 furnished shops, 325 open, 41 shuttered; 5,078 painted fronts; 148 bank fronts; 214 hotel doors; 139 garages with a drive-in bay; 982 stoops; 51 fire-house fronts; 30 theatres; 67 parking lots. The appendix lists the positions. Not in the list: the fronts of the skate block (9209) and of landmark buildings (14335), and everything in New Jersey.

Open shops by kind [V]: deli 25, records 18, pizza 20, internet 2, video 4, skate 8, beepers 9, laundromat 18, take-out 27, photo 6, hardware 22, 99c 18, barber 16, checks cashed 6, liquor 23, donuts 24, sneakers 6, pawn 10, nails 16, comics 4, tattoo 32, bakery 6, fabrics 5.

## B4. Shops one can walk into

What is there [V]: `shopRoom` (8850) draws a real room, 3.15 m deep (z −.35 to −3.5 behind the front), 2.95 m high. Six kinds have a counter from the left wall to .9 m before the right wall, z −2.45 to −1.85 and 1.02 m high (pizza, beepers, take-out, checks cashed, donuts, bakery: 92 open shops, 8899–8905). The others have racks, chairs, washers or desks. The door is 1.15 m wide, recessed .7 m, with a glass pane at z −.68 (9045). What blocks the player is only the building solid, one per tier (12494).

Precedent: `carveBay` (12408–12421) already replaces that one solid by five so that a car can drive into a parking garage. `carveRoom` does the same per open shop: slab behind the room, slabs left and right, slab above, two low front solids beside the door, a box for the counter. `storefront` gets a flag that leaves out the door pane and frame (9045–9052) and draws an open leaf instead.

Cost [U]: about 7 more solids per open shop, 2,300 in the whole city, only the loaded tiles matter. Not measured. Risks: the chase camera is pulled in to the wall (62422), so inside the room it sits 1.5 to 2 m behind the hero [U]; two rooms on one street corner may overlap and one must then stay closed; tiles are built on worker threads, so the register must be finished before streaming starts.

If walk-in rooms are refused, the same register still works from outside: the player stands at the door and the clerk comes to it.

## B5. People and cars budget

`NPC_N` is 72 and passers-by take up to 60 (50912), so about 12 people can be hired at once with `life.hire` (52178) and `release` (52199). `VEH_MAX` is 72 with a reserve of 14 (`KEEP`, 53821). Every new feature is allowed at most 4 people and 2 cars at a time, turf fights 6 people from the law pool (`LAW_N` 26, 54014).

---

# Part C. The features

## C1. Workshop

Places: the three NO QUESTIONS booths, `SPRAY` (65432): (-298.6,-52), (312,649.5), New Jersey (-1724.4,177). Mechanic TIG stands at the first one; the tape at (-291,1,-42) and the vest at (-291,1,-62) show that this ground is free [V]; Tig at (-291,1,-46) [U].
Flow: drive in; the counter opens instead of the instant respray; levels 2 and 3 need job 15.
Prices: respray 150; 24 paints 300; engine 1/2/3 +8/16/25 % push and +4/8/12 % top speed, 2,000/5,000/12,000; brakes 1,000/2,500/5,000 (+10/20/30 %); tyres 800/2,000 (grip +5/10 %, level 2 cannot be punctured, 3,500); plates 1/2/3 take 15/30/45 % off damage, 2,500/6,000/14,000; horns 200. Motorcycles: engine and tyres only.
Text: "I don't ask. It's on the sign. I had it painted twice." / "Bulletproof? No. Bullet-discouraging." / "It'll go faster. I can't promise it'll stop. That's a different price."
Save: see E2. Icon: `BI_SPRAY` with a wrench (`IC_WRENCH` exists).

## C2. Keeping cars, and garages

139 parking garages in Manhattan have a real bay one can drive into [V] (`garageDoor` 11944, `carveBay` 12408). The bay is a ramp that climbs 2 m in 9 m to a red door (11959–11961), so a car cannot be left standing there level, but driving up it is the perfect trigger.
Flow: drive any car up any garage ramp and stop. Picture dips (`places.dip`). "KEEP IT HERE?" A stolen car becomes yours for 8 % of its value (paper work); the attendant stores up to 4 cars at the start, 6, 8 and 12 with homes and the parking business. Walk up any garage ramp and the list of stored cars opens; the chosen one stands at the kerb outside. Fee $20 per handover, free at the home garage: 47th St at (162.9,11.5), facing north, 108 m from the front door [V].
Text: "Forty dollars an hour, and the hour is forty minutes. For you: twenty, and the hour is an hour."
An owned car that is destroyed comes back after paying 15 % of its value. Owned cars are never real while stored, so the pool does not grow; at most 1 stands at the kerb as today (69227–69259).
Replaces: single ride at (74.5,-3.4). Functions: `owns`, `garageCol`, `park` 67126, `fetch` 67130, `nobodys` 74049.

## C3. Homes

| Home | Place | Price | What it gives |
|---|---|---|---|
| HOME | (54.6,1,-11.2) | free | as today, garage at (162.9,11.5) |
| Walk-up, Turtle Bay | one of the real brownstone stoops near the garages on 47th St (1721.3,-11.5) or 45th St (1591.9,163.5); stoop not yet chosen | 15,000 | +1 garage place, bat and pistol on the table each time |
| Loft, Garment District | door not yet chosen, garage 37th St (-202.8,771.5) | 18,000 | +1 place, wardrobe |
| THE BELCOURT, Upper Side | the only Belcourt door in that district, in `plan.csv` | 30,000 | +2 places, heist board |
| Houseboat, New Jersey marina | jetties at z -449, -399, -349 between x -1270 and -1186 (26951–26969); exact boat not chosen [U] | 12,000 | saves in New Jersey, boat ramp nearby |
| Bungalow, Palisade Heights | (-1549,41,-60) [U] | 12,000 | +1 place |

Each: sleep, save, change clothes, OLD STORIES. A loaded game starts at the last home used; today it always starts at `SAFE`.

## C4. Hospital and arrest become different

`Player::ending` (57563) and the block at 57571–57596 split in two.
Hospital: bill 10 % of cash, 100 to 2,500; weapons are kept, a quarter of the ammunition is lost (taken over from combat.md); 4 hours pass; health 70 %. Text: "You have insurance? No? Then you have a bill."
Arrest: bail 200 × stars²; weapons go into a locker at that precinct and come back for 30 % of their price within the same session, or free if you rob the evidence van (street event 10); an owned car goes to the pound at Lott's lot on 45th St (-184,121), $200; 8 hours pass. Text: "Sign here for your belongings. Here for your dignity. We don't have that one in stock."
Hospitals and precincts are in `refuge` (57541–57570) [V].

## C5. Hold-ups

Flow in a shop: walk in; the clerk (hired when you are within 30 m) greets you. Aim a gun or raise the bat within 6 m: `M_HANDS` (52616, 52865). Bar TILL fills in 8 to 14 s while you keep aiming; money lands on the counter as `places.coins`. Silent alarm after 5 s: `police.crime(1, 1, p)`. A shot in the shop makes it 2 stars and fills the bar faster. The shop then stays shut for 8 played minutes. Spree: +25 % per further shop within 4 minutes, up to double.
Base takings: checks cashed 900, pawn 600, sneakers 420, liquor 350, skate 260, tattoo 240, beepers 220, hardware 200, records 180, nails 170, barber 160, fabrics 160, pizza 150, video 140, take-out 140, donuts 130, bakery 130, deli 120, photo 120, comics 110, laundromat 100 in quarters, 99c DREAMS exactly 99, internet 90.
Pawn and liquor clerks fight back in 35 % of cases, others 10 % (needs the combat critic's armed enemies).
Street version: vendors at hot-dog carts and passers-by with raised hands drop $20 to $60. Today they only run away (52873).
Text: "Take it. It's mostly lottery tickets." / "I get paid at five. Could you come back at five?" / "Is this a robbery or a survey?" / "Again? I have a card for this. Tenth one's free." / "The camera's fake. So is the hair." / "There's ninety-nine cents in the till. It's a theme."
Unlocked by job 14, vendors from the start. Icon `BI_MONEY` within 60 m, only for open shops that can be robbed.

## C6. Bigger robberies

**Jeweller's window.** 79 painted jeweller fronts exist [V] (DIAMOND ROW EXCHANGE, WEISS WATCH REPAIR), about 30 % with the shutter down (11562). Break the glass with bat, bullet or bumper: broken-pane decal, `SX_GLASS`, 2 stars at once. Hold E for 3 s per tray, $600 each, at most 3 trays per window and 6 carried. Loot is sold at any of the 10 ELDRIDGE PAWN shops, or lost on arrest.
**Cash van.** `VK_VAN` with livery HONEST EDDIE ARMORED on a loop of three banks. Below 40 % health the doors open: 5 sacks of $500 as coins, two armed guards, 3 stars. Once per 20 played minutes.
**Bank job (repeatable).** After job 18. Bank fronts are real but only a facade: the door leaf is painted on and nothing is behind it (12068–12100) [V]. Banks with room for a lobby 9.5 m deep and 11 m wide [V, 138 of the 148 bank fronts pass this test, all seven named here do]: 10th Av (-101,-53.8), 5th Av (805,-100), Madison (955,127.8), 2nd Av (1659,-282.5), 7th Av (453,-433.9), 9th Av (101,575.5), Madison (981,585.6). Flow: heist board at home; choose Sol (quiet, slow drill, NOISE bar), Vic (distraction, one star less) or Murray (driver waiting); crowd control 60 s; three bags; escape. $12,000 to $20,000, crew takes 40 %. 30 minutes until the same bank can be done again.

## C7. Shift work

All of it: numbers are saved, milestones at 10, 25, 50 and 100, no wanted reset (B0.1).
**Taxi** (exists, 68655). New: total fares and best streak saved; fare types: sick passenger (no hard turns), "follow that cab", two stops, silent type who tips by comfort. Milestones: +10 % tips; whistle for a cab; faster cab at Murray's; Murray's garage 25 % cheaper.
**Vigilante** (exists, 68787). New: from level 3 the suspect gets out and runs, from level 5 he is armed, from level 8 there are two cars; use `police.enlist` (59014) and `police.gang` (59003), which has no caller today. Arrests saved. Milestones: body armour at home, cruiser at the home garage, −1 star on the first offence, badge outfit.
**Paramedic** (new). Ambulance = van with livery parked at the four hospitals, spawned the way `Lots` does it (60619–60726): kerbs (-81.1,-880), (1841.1,955), (974.9,338), New Jersey (-1554.6,41,-170) [U]. One to three patients within 600 m, bar PULSE falls with time and with every knock (`rammed`, 66914); deliver to the hospital. $120 + 40 per level each. Milestones: health +10, +20, +30, never tired. Text: "He's stable. The driving isn't."
**Courier** (new). From Mo at (253.5,200). BMX, scooter or van; six addresses in one trip; passing within 4 m throws the parcel (E), a perfect throw +50 %. $25 to $70 each. Milestones: stamina, Mo's contacts (hot list), a cargo van, Coffee Works 10 % off. Text: "It ticks. It's a clock. Probably it's a clock."

## C8. Races

`RaceDef` (68556) gets fee, police cap and best time. Entry 10 % of the purse; second place gets 40 %, third 15 %; repeats pay a third as today, but beating your own best time pays 200. Times saved. Eight new ones (gates are corners `avX(i), stZ(n)`; the routes must still be driven in a test, all [U]): CROSSTOWN TRAFFIC compact, 42nd St and 57th St loop, 1,200; PARK AND RIDE sedan, Park Avenue 34th to 59th and back, 1,500; GARBAGE DAY truck, Garment blocks, 1,800; LIMOUSINE LIBERTY limousine, 5th and Madison, 2,000; SCOOTER PIE scooter, Hell's Kitchen laps, 700; RIVER RAT SUV, River Road and Pershing Road, 2,200; NIGHT SHIFT chopper, East River Drive, 2,500; MURRAY'S INVITATIONAL cab, Times Square to the bridge, 3,000.

## C9. Hot list

The adoption list (`LIST` 68604, `yard` 69017) stays. New: Lorraine phones one order at a time: kind, colour, district and 8 minutes; it pays three times the list price and another 10 % above 80 % health. Colour is checked against `paintFor`, so a respray helps. Tig's press takes any car for $80 + 1 % of its value and makes a hot car vanish. Text: "A gentleman wants a red one. He doesn't care what of." Today a Vesper GT delivers $4,140 [V], so an order can reach about $12,400: limit to one per 10 played minutes.

## C10. Businesses

Price P pays P/240 per played minute, collected in person, till full at P/10. All eight cost $155,000. If all are owned and always collected that is about $650 a minute, ten times a taxi shift: halve it if tests show that nobody works any more [U].

| Business | Real place [V unless marked] | Price | Extra |
|---|---|---|---|
| SUNSHINE LAUNDROMAT (Pearl) | 47th St (162.2,-11.5), faces south, opposite the home garage | 6,000 | robbed cash is clean, no star for tills under $200 |
| FADE KINGS | 45th St (-74.1,163.5), faces north | 9,000 | free haircut, −1 star once a day |
| TWIN DONUT | 2nd Av (1685,-49.0), faces west | 12,000 | police search radius 20 % smaller nearby |
| LOTT PARKING | the lot on 45th St (-184,121) | 14,000 | all garage fees gone, +4 places |
| KICKS & CAPS | 5th Av (805,-512.4), faces west | 18,000 | clothes half price |
| NEEDLE DROP RECORDS (Nickel) | 7th Av (427,544.4), faces east | 24,000 | tapes on the map, warning before roadblocks |
| MURRAY'S CAB COMPANY | garage 10th Av (-101,26.3), right across from Murray's corner | 32,000 | a cab picks you up anywhere |
| COFFEE WORKS | New Jersey, River Road front (-1291.8,3,-140) [U]; building x -1290..-1273, z -232..-98 (26980) | 40,000 | courier work pays double |

Stand point in front of a shop: door plus 2.75 m along its normal, which is the free middle of the sidewalk by the furniture rule in Part H.

## C11. Clothes

KICKS & CAPS (6 shops), DELANCEY FABRICS (5, suits), FADE KINGS (16, hair and beard), INK & STEEL (32, sleeves). Ten outfits from $80 to $4,000. Two places must use the same look: `Look look = skaterLook()` (55806) and the driver figure `crewLook`/`DR_PLAYER` (34818–34825). Changing while `police.hunted()` is false takes off one star, once per chase.

## C12. Street events

`struct Street` ticks every 90 to 180 s, one event at a time, 40 to 90 m ahead on the player's road, blip for 30 s, ends by itself: 1 mugging (stop him, $50 to $200 back or keep the purse); 2 getaway passenger; 3 race challenge at a red light; 4 cash van passes; 5 thief takes a parked car; 6 two gangs argue; 7 street sale from a trunk (weapon half price, 1 in 5 is a brick); 8 lost tourist, short fare; 9 fender bender, both want a witness; 10 evidence van. Text samples: "Do you know the way to the Statue?" "Which one?" "...There's more than ONE?" / "He took my bag! It's a KNOCKOFF, but it's MY knockoff!"

## C13. Turf

Eight districts, four crews in the colours that `thugLook` (54168) already has. Red THE UNDERSTUDIES: Theater, Garment. Green THE LONGSHORE NINE: Piers, Hell's Kitchen. Blue THE TURTLE BAY ROWING CLUB: Turtle Bay, Midtown East. Purple THE VELVET ROPES: Midtown, Upper Side. Corners [U]: (-98.5,-190), (-424.5,418), (274.5,-38), (274.5,722), (781.5,-342), (1330.5,-494), (1661.5,266), (978.5,-874).
Flow after job 17: hold E at the corner; three waves of 4, 5 and 6, the last one with a car from `police.gang` (59003); a won district pays $40 a played minute, has two friendly lookouts and no muggings. Counter-attack every 12 to 18 played minutes with 4 minutes to get there. Enemies fight only the player because `Actor` has no target field (54016–54035). Tints on the big map right after `render(eye, 0)` (72432). This is the riskiest item and depends on the combat critic's enemies.

## C14. Things to find

Tapes and jumps exist (60 and 20). Better: every ten tapes give something permanent (stamina, tapes within 150 m on the map, +10 health, a weapon at home, cheaper paint, the complete video as a new radio programme) besides the cash; jumps appear on the map once done, with best distance.
New: 40 NOTICES OF DENIAL, pasted by Mr. Crimp after job 12. The generator knows 4,757 plain wall pieces (`MD_WALL`) [V], so real wall positions can be chosen, five per district. Tear down with E or a bat: $100, every ten $2,000; all 40: one guard group less in the finale. The 40 walls are not chosen yet.
Ten more jumps: not designed. Take-offs need solid ground that was only checked for the points in Part H.

## C15. Statistics and completion

Weights (sum 100): first arc 18, second arc 18, races 6, tapes 6, jumps 5, notices 4, trick spots 3, adoption and hot list 4, taxi 3, vigilante 3, paramedic 3, courier 3, businesses 6, homes 2, turf 6, big robberies 3, 20 different shops robbed 3, one fully tuned car 1, wardrobe 1, gold lap 1, Motors 1. Shown as a new front-end page next to STATS (`figures` 73527, `stats` 73563 has six fixed rows, 73574) and on the save line (`Saves::line` 72985). 100 %: Murray hands over ticket number 413, framed, and the taxi gets a gold medallion.

---

# Part D. Second story arc: THE PERMIT

Hook from the first arc [V]: the deed says "the bearer" (68543), and "Officially, he drowned" (68515). So the man who owns the block is officially dead. MR. CRIMP of the Department of Permits (he is already in job 0 as the man who stamps a hand, 67511 and 67540) says: the drowned cannot hold property. Proof of not being drowned needs nine copies and the Master Stamp.

New cast (extend `CastId` 66311 and `CAST_NAME` 66312 before `C_ROLES`): CRIMP, grey suit, clipboard; ODETTE, paramedic, unimpressed; PEARL, laundromat, launders money "with softener"; TIG, mechanic; SOL, safecracker turned piano tuner, hearing aid; NICKEL, pirate radio.

| No. | Job | Giver and place | Core | Pay |
|---|---|---|---|---|
| 12 | CULTURAL COMPONENT | Mina, skate block (-38,8.4) | tail Crimp's sedan to the Convention Center, bar SEEN | 3,000 |
| 13 | HOUSE CALL | Odette, 10th Av hospital (-77.5,1,-876) [U] | ambulance, three patients; opens paramedic | 3,500 |
| 14 | SOFT TOUCH | Pearl, laundromat (162.2,1,-8.75) | ram three permit vans, return the coin boxes; opens tills and businesses | 4,500 |
| 15 | LOUD PIPES | Tig (-291,1,-46) [U] | race in a tuned car; opens workshop 2 and 3 | 6,000 |
| 16 | DEAD AIR | Nickel, records (429.75,1,544.4) | aerials on three roofs: deck (184,14,466), unfinished building (1153.4,10,369), ship terminal (-690,13,-273) | 7,000 |
| 17 | THE ROWING CLUB | Mo (429.5,126) | first fight for a corner; opens turf | 8,000 |
| 18 | PERFECT PITCH | Sol, 7th Av by the concert hall (450.5,1,-722) [U] | drive him quietly to Lott's old office (1131,-90), bar NOISE; opens bank jobs | 7,500 |
| 19 | WET INK | Lorraine, phone | take the ink truck out of a convoy from the yard (-1212,2,612) | 9,000 |
| 20 | TEMP AGENCY | Vic | suit, walk only, swap one form at Permits | 8,000 |
| 21 | QUIET ZONE | Mina | hold the skate block, three waves | 10,000 |
| 22 | NINE COPIES | Murray (-77.2,20) | choose LOUD or QUIET and prepare it | 12,000 |
| 23 | THE MASTER STAMP | everybody | finale | 60,000 |

Need chain: 12 needs 11; 13 and 14 need 12; 15 and 16 need 13; 17 needs 14; 18 needs 16; 19 needs 15; 20 needs 18; 21 needs 17 and 19; 22 needs 20 and 21; 23 needs 22.

Places at the Convention Center [V]: the hall is x -418..-278, z 696..941 (17307). Doors on 11th Avenue in the middle of each block; ledges and flags stand at x -277.7..-276.8 (17454–17460), so people stand at **(-274.5,1,803.5)**. (My earlier point (-280.5,1,800) was inside the building.) Roller gates on the 12th Avenue side at x -418 (17370), stand at (-424.5,1,798). At its south end a dirt ramp climbs from (-287,961) to 6.2 m at (-350,961) (17463): the existing jump 34TH ST GAP is the way out of the finale. The hall cannot be entered; the finale plays at the gates, the front and the ramp.

Finale. LOUD: a truck through a roller gate (needs a breakable gate), 60 s against guards while Sol opens the cage, then out over the dirt ramp with 4 stars, over the bridge to Lorraine. QUIET: enter in the suit during the 6 pm shift change, swap the stamp in 90 s with SEEN below full, leave by cab with Murray, 2 stars when Crimp finds a potato stamp in the case. Both end at the block; Crimp has to stamp the paper himself because the form is, for once, filled in correctly.

Draft text (openings; everything between still has to be written):

- 12. CRIMP: "Mr. Dex. You are deceased. Section nine: the deceased may not skate." DEX: "I'm standing right here." CRIMP: "Standing needs a permit." MINA: "Follow him. Whatever he stamps with, I want to see where he keeps it."
- 13. ODETTE: "You're the drowned one. You look good. Get in, I'm short a driver and I've got three people who are only officially alive." End: "Pulse: one. I'll sign that."
- 14. PEARL: "They took my coin boxes. For noise. It's a LAUNDROMAT. I wash money by accident, everybody leaves some in the pockets." End: "I wash everything, hon. With softener."
- 15. TIG: "I don't ask questions. So don't answer any. Drive this. If something falls off, it was extra."
- 16. NICKEL: "This is Nickel, ninety-nine point nothing. The city says I need a license to talk. So I'm singing." 
- 17. MO: "The Rowing Club has no boats. Think about that. Then duck."
- 18. SOL: "I tune pianos. Before that I tuned safes. Mind the potholes. I hear in B flat now, and it is a very loud flat."
- 19. LORRAINE: "Four thousand gallons of official blue. Nobody forges it, hon, because nobody can get the blue."
- 20. VIC: "You play a man with a form. No backstory. The form IS the backstory. And WALK. Nobody runs toward a counter."
- 21. CRIMP by megaphone: "This is a Quiet Zone! QUIET!" MINA: "He's louder than the half pipe."
- 22. MURRAY: "Two ways, kid. One is loud. The other is me not worrying. I've never seen the other one."
- 23. CRIMP: "This is... correct. All nine. Nobody has ever... I need to sit down." DEX: "Is there a permit for that?" MINA: "Stamp it." Closing: "Officially, he lives."

---

# Part E. Economy, save fields, icons

## E1. Money
In, once: today about 208,000; second arc 138,500; milestones about 20,000; notices 12,000. In, repeating: tills 100 to 900, bank job up to 20,000 before shares, hot list up to 12,400, businesses. Out: businesses 155,000; homes 87,000; Motors 64,000; one fully tuned car about 45,000; clothes about 15,000; bills, bail, fees. The first purchase (laundromat, 6,000) comes into reach about job 14.

## E2. Save
`SaveData` (72624) and `each()` (72639) take new lines; old saves load because unknown lines are skipped and missing ones keep their defaults (72818–72839) [V]. New: `homes`, `home`, `biz` bits, `bizT[8]` seconds, `turf` bits, `notices` (40 bits), `shift[4]`, `best[4]`, `raceT[12]`, `robbed` (23 bits), `outfit`, `wardrobe` bits, `loot`, `hot` (kind, hue, seconds), and for owned cars a second row `tune` beside `v.cars(...)` (at most 32 cars). Touches: `SaveData`, `each`, `take` 73760, `apply` 73812, `marks` 73746. Loading always starts at `SAFE` today and has to use `home`.

## E3. Icons
Existing and unused: `BI_MONEY`, `BI_STUNT`. New, appended after `BI_SKATE` (35855–35871): HOME, WRENCH, SHIRT, PARCEL, TURF. HUD: bars TILL, PULSE, NOISE, SEEN use the existing `gDash.meter/meterName`.

---

# Part F. Ranking, build order, risks

## F1. Fun per unit of risk
1. S0 repairs (police wipe, spray, map icons, replays): tiny risk, repairs the whole loop.
2. Hold-ups in real shops: the world finally answers; medium risk (walk-in rooms), falls back to the door.
3. Keep, store and tune cars: the missing core of the genre; medium risk in `driveCar` and saves.
4. Paramedic and courier, plus memory and milestones for taxi and vigilante: reuses working code, low risk.
5. Second arc: biggest content, medium risk, mostly text and existing script calls.
6. Completion page and statistics: low risk.
7. Street events: medium; they make every trip different.
8. Businesses and homes: low risk, need the counter.
9. Jeweller's windows, cash van, bank jobs.
10. Races, hot list, notices.
11. Clothes.
12. Turf: highest risk, waits for the combat work.

## F2. Build order, each step leaves a working game
S0 repairs. S1 counter and workshop. S2 garages, homes, hospital and arrest. S3 shift work. S4 register, walk-in shops, tills, windows, cash van. S5 businesses, clothes. S6 races, hot list, notices, completion page. S7 street events. S8 turf. S9 jobs 12 to 17. S10 jobs 18 to 23, bank jobs, credits.

## F3. Risks
- Performance: pools are full by design (B5). Walk-in rooms add solids, not measured. Every teleport over 60 m costs 11 to 68 ms because traffic is re-simulated (feel report 1.8), so garages and homes should dip the picture first.
- Saves: append only; never renumber `VehKind`, jobs, tapes or jumps.
- Balance: passive income (C10) and the hot list (C9) are the two numbers most likely to be wrong.
- Conflicts: combat critic owns `Weapon`, ammunition rows, `Police`, `Actor`; feel critic owns `Hud`, `Chart`, camera, `driveCar`. Everybody touches `SaveData::each`, `Missions::step`, `nobodys()`. Suggested rule: S0 first and alone, then new systems as new structs with one-line calls from the loop.

---

# Part G. What is known and what is not

Verified: every line number in Part A was read; the generator numbers and shop positions in B3, C10 and the appendix come from the game's own code run in a console program. Believed: costs, balance, feel, the walk-in camera, all points marked [U]. Missing: routes driven, jumps flown, full dialogue, chosen stoop, loft and marina boat, the 40 notice walls, bank depth.

# Part H. Reference for placing things

- `avX(i) = -440 + 176 i`: 12Av -440, 11Av -264, 10Av -88, 9Av 88, 8Av 264, 7Av 440, 6Av 616, 5Av 792, Madison 968, Park 1144, Lex 1320, 3Av 1496, 2Av 1672, 1Av 1848. `stZ(n) = (47-n) * 76`.
- Half widths: avenue 8 (12Av 13, Park 11), street 6 (34, 42, 57, 59: 9). Sidewalks 5 and 5.5 m. Middle of a sidewalk: `avX ± (half + 2.5)`, `stZ ± (half + 2.75)`, y 1. Furniture from `furnish` (12924–13134) stands .4 to 1.35 m from the kerb, so 1.7 to 4 m is free, except at newsstands, subway stairs and canopies.
- Ground that is known to be free because the game uses it: the tapes (65440), pick-ups (65391), jumps (65519), and `AT_*` (66761).
- `placescheck` is only named in a comment (65390); no such check exists in the source.

# Appendix. Positions computed by the game's own generator

x,z of the door or bay on the building line, then the side it faces (N = -z, S = +z, E = +x, W = -x, B = slanted Broadway front). Ground there is y .14, people stand at y 1.

**Open furnished shops** (shutter up), by kind:

- LUCKY 7 DELI (25): (-184.7,520.5)S (-101.9,923.5)N (-75.0,-439.6)W (-44.9,87.5)N (-29.5,900.5)S (75.0,328.9)E (101.0,557.7)W (246.4,973.5)S (251.0,320.6)E (770.6,619.5)N (1128.0,264.5)E (1460.3,-292.5)N (1468.3,543.5)N (1476.1,-292.5)N (1659.0,-714.4)E (1659.0,-321.9)E (1659.0,-102.6)E (1685.0,-566.1)W (1685.0,-291.6)W (1685.0,-122.8)W (1685.0,26.2)W (1685.0,939.8)W (1827.5,350.1)E (1835.0,637.2)E (1835.0,652.3)E
- NEEDLE DROP RECORDS (18): (-416.3,1002.5)N (-250.1,900.5)S (-101.9,1002.5)N (421.1,695.5)N (427.0,544.4)E (427.0,786.9)E (550.3,696.4)B (805.0,-933.3)W (1128.0,638.7)E (1307.0,-946.5)E (1333.0,-800.9)W (1333.0,-282.8)W (1333.0,550.1)W (1333.0,564.7)W (1483.0,-291.6)E (1483.0,-174.9)E (1483.0,427.9)E (1509.0,416.0)W
- GOLDEN STAR PIZZA (20): (-153.6,-774.5)S (-135.2,-745.5)N (-101.9,-87.5)S (-101.0,-291.6)E (14.0,-467.5)S (75.0,-246.0)E (101.0,-32.5)W (101.0,277.1)W (250.1,-216.5)N (251.0,-505.1)E (277.0,423.3)W (277.0,579.2)W (1623.4,-672.5)N (1658.1,64.5)S (1659.0,-338.1)E (1659.0,33.3)E (1659.0,931.1)E (1685.0,967.5)W (1835.0,-595.6)E (1835.0,-32.5)E
- CYBER LOUNGE (2): (251.0,-330.9)E (277.0,-275.6)W
- REWIND VIDEO (4): (250.1,216.5)S (251.0,-480.1)E (365.7,-426.4)B (603.0,-63.6)E
- DOWNTOWN BOARDS (8): (277.0,-430.3)W (453.0,-491.0)W (453.0,-349.5)W (805.0,284.7)W (809.5,-824.5)N (1160.0,741.4)W (1509.0,-117.2)W (1509.0,121.6)W
- BEEPER KING (9): (-160.4,824.5)S (-75.0,502.8)W (101.0,650.3)W (144.9,543.5)N (422.5,847.5)N (453.0,741.2)W (516.8,543.5)N (629.0,954.3)W (1333.0,168.7)W
- SUNSHINE LAUNDROMAT (18): (-241.7,-774.5)S (-101.0,-818.3)E (-101.0,-267.2)E (20.8,-596.5)N (70.0,315.5)N (75.0,-879.9)E (101.0,-590.6)W (162.2,-11.5)S (176.1,-543.5)S (243.3,-976.5)N (285.3,-467.5)S (1477.5,923.5)N (1653.5,771.5)N (1685.0,-251.8)W (1685.0,-61.9)W (1685.0,589.3)W (1827.5,-190.9)E (1835.0,-291.6)E
- JADE GARDEN (27): (-153.8,-745.5)N (-101.0,-247.9)E (-101.0,189.9)E (-75.0,-258.1)W (-75.0,249.3)W (-5.0,-239.5)S (74.1,-926.5)S (136.9,315.5)N (335.3,-590.1)B (779.0,-823.6)E (779.0,869.1)E (805.0,-422.9)W (950.3,771.5)N (954.1,-391.5)S (955.0,-620.4)E (955.0,179.3)E (981.0,-867.5)W (981.0,792.3)W (1128.0,483.6)E (1160.0,743.2)W (1475.5,790.7)E (1516.5,-355.6)W (1654.4,824.5)S (1659.0,-544.4)E (1659.0,-206.2)E (1685.0,-137.9)W (1835.0,575.7)E
- 1 HOUR PHOTO (6): (-421.1,596.5)S (-101.0,568.0)E (453.0,701.4)W (458.1,847.5)N (1483.0,955.7)E (1509.0,1030.8)W
- FULTON HARDWARE (22): (-75.0,-394.1)W (-75.0,430.9)W (26.2,-619.5)S (75.0,-515.3)E (75.0,106.3)E (101.0,-101.4)W (277.0,-737.4)W (338.6,-572.2)B (805.0,519.6)W (805.0,802.2)W (955.0,-744.6)E (955.0,-551.4)E (986.1,315.5)N (986.5,-11.5)S (1056.5,847.5)N (1128.0,-63.6)E (1307.0,-551.9)E (1685.0,260.6)W (1690.3,467.5)N (1826.6,703.0)N (1835.0,-342.9)E (1835.0,-41.7)E
- 99c DREAMS (18): (-422.0,-739.9)W (-277.0,-519.6)E (-101.0,739.9)E (-75.0,888.3)W (37.2,-672.5)N (69.3,771.5)N (69.5,-368.5)N (70.0,-315.5)S (75.0,-513.4)E (75.0,815.7)E (1659.0,-499.1)E (1659.0,-426.3)E (1685.0,799.3)W (1685.0,892.0)W (1685.9,-467.5)S (1771.0,467.5)N (1830.3,-368.5)N (1835.0,-354.3)E
- FADE KINGS (16): (-101.0,-435.6)E (-74.1,163.5)N (-50.2,-596.5)N (75.0,416.1)E (101.0,-787.3)W (101.0,-622.1)W (955.0,-954.7)E (1160.0,429.8)W (1160.0,878.6)W (1333.0,-854.8)W (1333.0,-738.5)W (1483.0,-122.5)E (1685.0,399.6)W (1685.0,747.6)W (1835.0,-39.8)E (1835.0,36.2)E
- CHECKS CASHED (6): (-283.1,543.5)N (-251.0,947.5)W (421.4,748.5)S (556.1,596.5)S (629.0,620.4)W (1128.0,324.1)E
- ORCHARD LIQUORS (23): (-422.0,127.8)W (-340.9,-391.5)S (-251.0,-441.9)W (-251.0,487.2)W (-193.1,-64.5)N (-75.0,-164.4)W (-75.0,620.4)W (-69.3,-444.5)N (70.5,1052.5)S (101.0,739.3)W (298.5,-292.5)N (499.5,422.5)B (629.9,11.5)N (1483.0,879.7)E (1509.0,40.9)W (1659.0,-896.6)E (1659.0,-884.3)E (1659.0,-90.1)E (1659.0,944.4)E (1685.0,-731.4)W (1685.0,-586.6)W (1685.0,318.1)W (1835.0,-336.3)E
- TWIN DONUT (24): (-173.8,672.5)S (-101.0,853.9)E (56.2,824.5)S (251.0,-813.7)E (358.9,444.5)S (396.9,-257.9)B (603.0,582.4)E (682.7,365.5)S (685.2,824.5)S (810.2,-926.5)S (1128.0,252.4)E (1128.0,870.1)E (1338.6,467.5)N (1338.8,-368.5)N (1483.0,-204.8)E (1483.0,-184.5)E (1516.5,798.9)W (1658.1,216.5)S (1658.1,543.5)N (1659.0,111.1)E (1685.0,-179.2)W (1685.0,-49.0)W (1827.5,-407.1)E (1835.0,195.7)E
- KICKS & CAPS (6): (779.0,-657.3)E (805.0,-792.2)W (805.0,-512.4)W (954.1,900.5)S (981.0,-927.4)W (1160.0,899.6)W
- ELDRIDGE PAWN (10): (779.0,164.4)E (805.0,-39.4)W (810.0,900.5)S (955.0,1010.8)E (981.0,-933.4)W (981.0,570.1)W (985.6,-897.5)N (1128.0,-715.2)E (1307.0,-944.7)E (1483.0,550.3)E
- LUCKY NAILS (16): (-75.0,-179.1)W (-69.2,-140.5)N (75.0,-652.7)E (101.0,-821.9)W (1307.0,-896.6)E (1307.0,436.4)E (1307.0,707.0)E (1333.0,-417.2)W (1333.0,119.3)W (1483.0,671.6)E (1658.1,-87.5)S (1685.0,-258.5)W (1685.0,-240.4)W (1685.9,-368.5)N (1685.9,292.5)S (1835.0,208.9)E
- BOROUGH COMICS (4): (629.0,46.9)W (629.0,706.4)W (779.0,269.5)E (981.0,641.5)W
- INK & STEEL (32): (-106.5,216.5)S (-101.0,-555.9)E (-101.0,-14.1)E (-75.0,-633.6)W (-74.1,-695.5)S (-43.9,-774.5)S (-42.6,-847.5)S (42.8,-672.5)N (277.0,-19.7)W (779.0,285.6)E (805.0,-951.9)W (805.0,725.0)W (805.0,823.6)W (805.9,-64.5)N (950.2,-315.5)S (955.0,-316.4)E (981.0,-486.3)W (981.0,263.8)W (986.2,394.5)N (1333.0,-721.7)W (1333.0,581.8)W (1509.0,28.6)W (1509.0,443.6)W (1659.0,-946.0)E (1659.0,51.2)E (1659.0,817.8)E (1685.0,-739.9)W (1685.0,113.2)W (1685.0,791.5)W (1826.6,-782.0)S (1835.0,-426.5)E (1835.0,34.3)E
- LA FLOR BAKERY (6): (-108.5,351.9)E (-105.9,-239.5)S (-75.0,418.1)W (-74.1,140.5)S (75.0,403.0)E (101.0,-548.9)W
- DELANCEY FABRICS (5): (-369.9,1002.5)N (-315.2,619.5)N (-101.0,890.5)E (-101.0,943.2)E (277.0,899.6)W

**Parking garages with a drive-in bay** (139): (-228.6,1052.5)S (-26.5,1002.5)N (489.4,1052.5)S (1596.4,1052.5)S (1783.7,1002.5)N (198.2,973.5)S (394.5,973.5)S (1239.9,923.5)N (1583.3,923.5)N (-251.0,888.1)W (11.8,900.5)S (156.5,900.5)S (523.7,900.5)S (733.8,847.5)N (1026.5,847.5)N (1218.7,847.5)N (1556.2,847.5)N (1713.9,900.5)S (-202.8,771.5)N (180.5,771.5)N (328.7,824.5)S (672.8,824.5)S (903.4,824.5)S (1059.7,824.5)S (1199.8,771.5)N (1434.2,824.5)S (-101.0,699.5)E (1.6,748.5)S (141.9,695.5)N (348.1,695.5)N (1386.7,748.5)S (1567.7,695.5)N (1726.0,695.5)N (-340.0,619.5)N (-251.0,634.4)W (-33.2,619.5)N (357.1,619.5)N (885.3,619.5)N (1371.2,619.5)N (1744.4,619.5)N (-235.2,543.5)N (220.0,596.5)S (319.7,596.5)S (1243.4,543.5)N (1587.9,543.5)N (1729.3,596.5)S (-401.5,467.5)N (-101.0,471.5)E (1739.0,520.5)S (-355.2,394.5)N (1712.8,394.5)N (-314.0,365.5)S (-236.8,315.5)N (11.5,315.5)N (1071.5,315.5)N (1758.4,365.5)S (-354.9,239.5)N (-101.0,243.5)E (204.9,239.5)N (701.6,292.5)S (1428.2,239.5)N (-395.0,216.5)S (144.1,163.5)N (893.5,216.5)S (1086.7,163.5)N (1404.2,216.5)S (1591.9,163.5)N (-363.7,87.5)N (-101.0,91.5)E (33.4,140.5)S (129.5,87.5)N (1564.0,140.5)S (-277.0,15.5)E (-101.0,26.3)E (162.9,11.5)N (1060.9,11.5)N (-355.1,-64.5)N (251.0,-46.9)E (525.4,-64.5)N (847.1,-64.5)N (1721.3,-11.5)S (-401.6,-140.5)N (-139.4,-87.5)S (-55.8,-87.5)S (202.3,-140.5)N (-335.5,-216.5)N (-117.5,-163.5)S (-35.6,-163.5)S (251.0,-212.5)E (1072.1,-163.5)S (1429.8,-216.5)N (1780.6,-163.5)S (-327.8,-292.5)N (-186.1,-292.5)N (-75.0,-281.4)W (1253.2,-239.5)S (1434.0,-239.5)S (1725.6,-292.5)N (-121.0,-315.5)S (156.8,-368.5)N (319.9,-368.5)N (838.6,-315.5)S (1443.8,-368.5)N (1584.6,-315.5)S (-422.0,-414.7)W (-154.4,-444.5)N (158.6,-444.5)N (911.8,-391.5)S (1431.4,-391.5)S (1552.3,-444.5)N (1714.9,-391.5)S (-379.0,-520.5)N (-160.3,-520.5)N (300.7,-520.5)N (-394.1,-543.5)S (-101.0,-592.5)E (190.2,-543.5)S (-128.2,-672.5)N (387.3,-619.5)S (-364.7,-695.5)S (-101.0,-728.6)E (-58.5,-745.5)N (146.3,-695.5)S (1768.5,-695.5)S (-408.1,-824.5)N (-221.8,-774.5)S (40.4,-774.5)S (560.8,-824.5)N (866.7,-824.5)N (1267.4,-824.5)N (1387.7,-774.5)S (-403.1,-897.5)N (-251.0,-869.6)W (25.9,-847.5)S (184.7,-897.5)N (1404.4,-847.5)S (1559.5,-897.5)N (-422.0,-938.0)W (-60.5,-976.5)N

**Bank fronts at least 14 m wide** (141 of 148): (586.6,1052.5)S (937.1,1052.5)S (955.0,1041.2)E (998.4,1052.5)S (981.0,1042.0)W (1333.0,1034.8)W (114.0,923.5)N (101.0,932.0)W (643.2,973.5)S (820.0,923.5)N (805.0,933.9)W (-62.5,847.5)N (-75.0,855.0)W (238.8,900.5)S (251.0,893.5)E (629.0,880.1)W (955.0,875.7)E (1659.0,879.3)E (290.0,771.5)N (277.0,780.2)W (468.3,771.5)N (453.0,778.7)W (251.0,703.7)E (237.9,695.5)N (644.6,748.5)S (1698.4,695.5)N (1685.0,703.1)W (113.5,619.5)N (101.0,627.0)W (1659.0,628.2)E (1647.4,619.5)N (-101.0,552.6)E (-114.0,543.5)N (75.0,552.3)E (61.7,543.5)N (101.0,575.5)W (289.5,543.5)N (277.0,553.5)W (998.4,596.5)S (981.0,585.6)W (1307.0,553.6)E (1288.6,543.5)N (1696.6,520.5)S (1685.0,512.7)W (-101.0,427.6)E (63.2,444.5)S (75.0,433.9)E (427.0,402.0)E (408.5,394.5)N (453.0,429.0)W (1659.0,401.9)E (1646.4,394.5)N (-62.1,315.5)N (-75.0,325.3)W (1659.0,325.7)E (1645.7,315.5)N (818.7,239.5)N (805.0,247.7)W (805.0,194.6)W (1353.6,216.5)S (1333.0,206.7)W (779.0,97.8)E (763.0,87.5)N (937.3,140.5)S (955.0,127.8)E (765.0,64.5)S (819.8,11.5)N (805.0,21.4)W (-101.0,-53.8)E (-112.6,-64.5)N (113.5,-140.5)N (101.0,-132.2)W (820.2,-87.5)S (805.0,-100.0)W (-101.0,-192.9)E (427.0,-201.6)E (415.8,-216.5)N (407.3,-201.6)B (1351.7,-216.5)N (1333.0,-208.0)W (368.7,-283.6)B (352.5,-292.5)N (1659.0,-282.5)E (1646.9,-292.5)N (-101.0,-345.5)E (101.0,-351.0)W (386.1,-368.5)N (378.0,-359.6)B (473.1,-368.5)N (453.0,-359.4)W (779.0,-361.0)E (764.3,-368.5)N (1289.0,-315.5)S (1333.0,-335.6)W (1697.8,-315.5)S (1685.0,-325.5)W (345.1,-411.3)B (472.7,-444.5)N (453.0,-433.9)W (819.3,-444.5)N (805.0,-434.1)W (1698.0,-444.5)N (1685.0,-434.6)W (114.4,-467.5)S (326.3,-512.4)B (313.6,-520.5)N (955.0,-487.1)E (-75.0,-561.9)W (298.8,-543.5)S (318.1,-557.0)B (277.0,-557.0)W (472.7,-596.5)N (453.0,-589.2)W (819.8,-596.5)N (805.0,-588.6)W (-101.0,-664.1)E (-113.1,-672.5)N (299.3,-658.3)B (286.8,-672.5)N (277.0,-658.3)W (453.0,-639.9)W (764.7,-619.5)S (779.0,-627.0)E (113.7,-695.5)S (818.7,-695.5)S (805.0,-704.5)W (1685.0,-716.2)W (311.8,-824.5)N (293.3,-817.1)B (934.0,-774.5)S (955.0,-785.4)E (1659.0,-815.2)E (1646.4,-824.5)N (-101.0,-888.3)E (-113.4,-897.5)N (75.0,-969.0)E (62.4,-976.5)N (113.3,-976.5)N (101.0,-968.2)W (1000.5,-976.5)N (981.0,-968.0)W

**Hotel doors in the Upper Side and Hell's Kitchen:** HOTEL EDGEMONT (251.0,251.4)E Hell'S Kitchen; THE COLLINS ARMS (251.0,60.9)E Hell'S Kitchen; MIDTOWN PLAZA INN (251.0,-94.7)E Hell'S Kitchen; HOTEL ST. CLAIR (251.0,-658.7)E Hell'S Kitchen; HOTEL ST. CLAIR (1160.0,-962.7)W Upper Side; THE BELCOURT (1333.0,-937.8)W Upper Side

---

# Where to continue

**Read and understood:** sections 4, 5 (lots, shops, garages, furniture, convention center, marina, coffee works), 11, 12 (interfaces), 16 (pool), 17, 18 (all of it; job 7 up to line 68110 and job 11 completely), 20, 21, 22, 23, the main loop. **Not read:** `shopLite` after 11620, the landmark builders in general, `LawS::armour` in detail, the tile worker threads (27740 on), the camera rules beyond the wall test at 62422, `base/devtools/`, the finished reports of the other two critics (only their first drafts).

**Tools of this report**, in `tools/world`:
- `extract.py <gridlock.cpp> <out.cpp> <main.inc>` cuts these lines out of the source and wraps them into a console program: 81–397, 403–435, 3834–4895, 5374–5408, then inside `struct Kit`: 10039–10136, 10487–10496, 10523–10567, 10808, 10811–10827, 10829–11512, 12395–12406, 12691–12708, 12915–13135, 13509–13545.
- `main.inc` gives `plan_tool.exe` and `plan.csv`. This ran, and its results are used above.
- `more.inc` gives `more.exe`: without arguments it writes doors, walls, open jewellers and bank depth; with a text file of `name x z` lines it checks points (road or sidewalk, distance to kerb, building, nearest furniture, street, district).
- `cc.sh <agents folder> <file> -o <exe>` compiles under the same lock folder `agents/.lock` as `build.sh`. If a compile was cut off, an empty `.lock` folder can be left behind and would block everybody: remove it when nothing is compiling.
- State of `more.exe`: it works. The first try left no output because `more.inc` named a prop `PR_TREE` that does not exist, so it never compiled, and a pipe into `head` hid the error. Now compiled and run: 148 banks, 138 deep enough; 79 jewellers, 61 with the shutter up; 6,935 doors; 3,982 plain wall pieces wider than 2.2 m, all in `more.csv`. The check of a list of points (`more.exe points.txt`) has not been used yet.

**Next steps, in this order** (paused: graphics comes first, then sound, then Android, then this)
1. Choose from `more.csv`: the Turtle Bay stoop (brownstones on 47th St near the garage: (1723.7,11.5), (1731.0,11.5), (1756.6,11.5), all facing north [V]; the front steps themselves were not looked at), the Garment loft door (LOFT doors on 34th to 36th St, for example (-190.7,847.5) facing north) and the 40 notice walls, five per district.
2. Put every point marked [U] into a text file and run `more.exe points.txt`. For New Jersey and landmark blocks use a console program with the real collision world, like `feelwork/w/h1.cpp` of the feel critic (lines 1 to 65243 of the game with OpenGL replaced by empty calls): build the tiles round a point, then test ground, headroom and walls there.
3. Write the full dialogue into `dialogue.md` (outline and openings are there).
4. Finish `world_attacks.md` (entries marked [to check]) and answer the attacks of the others.
5. Design ten more jumps, or drop them with a reason. Measure `Stores::build()` and count solids per tile for `carveRoom`.

**Least sure about:** the camera inside walk-in shops, the balance of passive income, and turf fights with enemies that can only target the player.
