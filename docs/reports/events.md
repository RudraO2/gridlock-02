# Events all over the map

> **What is built (26 December 2026):** the CLIFFTOP FAIR on the edge of the Palisades (x -1575 to -1386, z 406 to 752, 40 m above the river): a big wheel, flying chairs and a carousel that one can ride, stalls that sell and play, strings of lamps, up to two hundred visitors with balloons, bears and candy floss, an organ, a place on the map, a parking field. Beside it THE MUD BOWL with CRUNCH NIGHT: from six in the evening until one, ten drivers, heats of eight cars, a gate, a board, a crew that drags out the wrecks, and a car for hire in which he drives himself. The stands are still empty. Everything below "Crunch Night" is design.

The owner's wish: things going on everywhere, **of different kinds**, with vehicles made for them. The desert race was only an example of one or two of them, not the subject. Main missions come later.

## What there will be
One table in the game holds every event: place, name, hours, what the weather does to it. The builder of the tiles, the crowd, the map, the sound and the lights read the same table, so that nothing can be open in one of them and shut in another.

| | Event | Where | Hours | State |
|---|---|---|---|---|
| A | The fair: rides, food, games | Clifftop, Palisade Heights | 12 noon to 1:30 at night | built; the games can be watched, not yet played by himself |
| B | CRUNCH NIGHT: a demolition derby, to watch or to drive in | The Mud Bowl | 18 to 1 | built; people in the stands come next |
| C | Drag race between lights, a meeting of show cars | River Road under the cliff; a parking deck | 22 to 4; 20 to 2 | design |
| D | Motocross with riders and people at the fence | the quarry | 10 to 18, not in rain | track and jumps exist |
| E | Fireworks from a barge; hot-air balloons to ride in | the Hudson; the hills | 21; 5:30 to 9 | design |
| F | Gravel rally, a leaping contest, a concert, a skate jam | Knuckle Mountain, the park, the skate block | by day and by night | design |
| G | A small desert with a raid race: buggies and a raid truck with long springs, a clear pond | south of Palisade Heights | by day | design below |

## The fair
**Plan and builders are apart.** Section 30, `namespace fair`, holds nothing but where things are: the arena, the seats of the stands, the stalls, the poles and the lamps between them, the paths, the ground. `Kit::Showground` builds from it what never moves, section 31 (`Fairground`) moves the rides, and visitors, map and tests ask the same plan.

**The rides.** Where a seat is follows from two or three numbers in the snapshot (`FairS`: angle of the wheel, turns, angle and speed of the other two), so replays, pictures and the player agree without storing a single seat.
- The wheel never stops (0.07 rad/s, 34 m high): one steps in as the tub passes the stage. Its two hoops stand 4.2 m apart so that nothing runs through the view.
- The chairs swing out as far as their speed says (`lean()`: the angle at which the chains are in balance), the carousel turns its floor with whoever stands on it. Both run a minute, stop, and let people on and off one after the other.
- `PM_SEAT` is a way of moving of its own: he is carried, looks where the mouse looks, three cameras, the third through his own eyes. Whatever carries people later (balloons, benches in the stands) can use it.
- Guests in the seats are not people of the street: `Extras` makes a handful of bodies in fixed poses, one per picture, and draws them as often as needed. How many come follows the hour and the rain (`crowd()`).
- Who climbs over the fence is hit by the chairs.

**The bowl.** Mud is a number per vertex of the land (`vC.b`). Pairs of wheel tracks run along slow curves, water stands in the hollows, and there the pass for mirrors on the ground runs as well: the stand and the lamps are upside down in the puddles.

**The visitors** are the people of the streets (`Life`), not a crowd of their own: the fair adds lanes (`WalkNet::FAIR`) that lead over the street into the town, places to stop (a counter at each stall, the fences of the rides) and clothes. What comes of it:
- Their number follows `crowd(hour, rain)`: a few at noon, two hundred in the evening, half in the rain. At closing time whoever sits or plays gets up and takes the shortest way out (`WalkNet::home`); sellers go as soon as nobody looks.
- They carry what they bought: candy floss, a cup, something to eat, a balloon, a bear. After a shot the balloons rise and drift off with the wind.
- Sellers cook, call and hand things over, between their counter and their goods (`fair::keeper`; the man at the duck pond once stood in the water); at every ride somebody takes the money. Food costs him $3 and does him good.
- Seen from the big wheel they are all still there: people are kept up to 95 m below him, which also filled the streets below a helicopter.

**The map** knows it by the table `HAPPENING[]`: name, place, hours, mark. When it is shut the mark is grey. The next events are rows of this table.

**Sound.** The carousel has an organ that plays a waltz of its own, the grills hiss, the crowd murmurs, whoever sits in the chairs cheers.

**From afar** the bulbs of the wheel grow with the distance, so that it shines across the river as such wheels do: seen from the piers of Manhattan.

**Money.** $5, $4 and $3 a ride. Nobody is let on with the police behind him.

**Mistakes found on the way,** each with a limit in the suite now: tables of the sound and the traffic had 12 rows for 14 districts, so the hills and the lake read past their end; far figures had a way to run from danger that nobody ever set, so after a shot in a full street only the nearest thirty metres fled; a grenade among far figures hurt nobody; at corners far figures jumped by up to two metres and turned at once; the number of people did not follow the hour while he stood still.

## The derby car
**The Duchess** (`VK_BANGER`, `CarBuild::banger`): two tons of a full-size hardtop of 1974 after a night with saw and torch. No glass, no lamps, no chrome; a cage of tubes, one seat, a petrol can where the back bench was; eight short pipes through a hole in the hood, which thunder (`MOTOR`); springs that gave up long ago. `lab car banger [hour] [rain] [mud] [dress]` shows it from nine sides.

**Ten drivers, ten cars** (`derby::ENTRANT`): name, number, colour, what stands on the roof and what is painted across the hood: eyes, teeth with one of gold, flames, hearts, a moustache, plasters, a bill, bolts, drops. The last one is for hire and says so. House paint and a wide brush: it runs from the lower edge of what stands there (`Paint::runs`), and it does not shine. Every car comes with old dents (`batter`).

**A print belongs to the part it is painted on** (`Host`, `HOST_PART`): the number on a door swings with the door, the face on the hood flies off with the hood, for all vehicles. The stripes of the muscle car used to vanish altogether as soon as its hood was loose.

**Mud sticks to whatever has wheels.** `Vehicle::mud`, 0 to 1, grows on open ground, faster where it is wet and where wheels spin, reaches at most .55 so that numbers can be read, and goes in the rain, in the river and in the paint shop. The shader (`mire`) lays it on thick along the sills, in splashes above, pale where it is thin and dry; it hides paint, metal and prints alike and has a relief of its own. It costs a car that is clean nothing.

**What blows do to it:** they stop the engine and no more (`Vehicle::KNOCKOUT`): its tank is out, so it never burns from a crash, and the driver hangs in a harness.

**Kinds have names in a save** (`VEH_TAG`), because their numbers move with every new one; files from before are read as they were meant. Every table with a row for each kind refuses to be compiled when one is missing. Both have a test in `suite save`.

## Crunch Night
Section 32, `struct CrunchNight`. **Nobody is moved by magic while somebody looks.** Every car of the evening is a vehicle like all others; drivers and crew work its pedals and its wheel (`VehCtl`), and what they do to each other is what the physics of a crash does. Only what nobody sees is put in its place at once (`unseen`).

**An evening** goes round in phases: `COME` (each is called by name, drives once round the bowl for the people and takes his place, two rows tail to tail), `SET` (three bells, the gate falls), `HEAT`, `WON` (the winner spins and hoots), `CLEAR` (whoever still runs limps home, the crew fetches the others), `REST`. One round takes four to six minutes. Whoever comes by finds a heat that has been going on without him (`arrive`), farther away than 240 m there is nothing to compute.

**The drivers** have two numbers each, fury and wits (`derby::ENTRANT`). The clever ones hit with the trunk and aim for the radiator, the furious ones come faster and wait less. They choose their prey anew every two seconds: near, ahead or behind, side on, standing still, or because it hit them last. They back off for a run-up, rock themselves loose, brake before the wall. An engine (`left`) dies of blows: most at the radiator, least at the trunk, less for the one who rammed. Out is also who stands still for ten seconds or hits nobody for thirty; the longer somebody has not hit anybody, the nearer prey he takes. A heat lasts one to two minutes.

**The gate** is a real wall: 9 m of steel on two cables that falls when the third bell has rung, never on somebody, and goes up on a winch. **The crew**: two cars with an amber lamp back in through it, one at a time, put a hook on the wreck, pull it up with a winch (24 m of cable that pulls and does not push), swap the cable for a bar, and drag it through its bay in the pits, so that it stands where it belongs. In the pits somebody hammers for half a minute, dents become smaller, sparks fly.

**He drives himself** (job `DERBY`): at the sign PITS, $50. While it is dark for a moment everybody gets to his place, he sits in THE RENTAL, white, 00. The board says how many are left, a bar how his engine does. $50 for each hard hit, $1,500 for the last car running and $500 more with every heat he has won, $600 and $300 for the next two. With every win the others get faster, cleverer, and more after him. After the third the rental stands outside his place. In the bowl the camera stands higher and farther back, for the blows come from the side. If somebody walks into a running heat there is a red flag and everybody stops.

**The mud under the lamps** glittered white from afar, because its relief was finer than a pixel: where wet things shine the relief has to be coarser than that. Puddles are flat, dark water that mirrors the lamps.

**Mistakes found on the way,** each with a limit in `suite derby` (30 of them): half of the cars had the colour of somebody else (`Cars::spawn` rolls the dice for it); head-on crashes counted for neither driver, so half a heat was sent off for being shy; wrecks were pulled through their bays into the lane, where everything got stuck for three minutes; a crew that was put back kept its cable on the last wreck; whoever was overtaken on the way in could not get to his place any more.

`lab heats [n] [hour]` plays heats and says how they went (`LAB_WHO=1`: everybody every ten seconds, `LAB_PICS`: a plan of all ways), `lab derby [hour]` is the evening in pictures, `lab entry [n] [hour]` a robot at the wheel of the rental.

## The figures on rides and in stands
`struct Extras` (section 31), as in a film: people one cannot talk to, because they sit up on a wheel or a hundred seats away. Six bodies, each in three degrees of detail, made by the same code that draws everybody else (`drawPerson`, `drawFar`), so a repair there reaches them too. Whatever is grey on their tops takes the colour that each of them brings along (`shade`).

**They move on the graphics card.** What a body can do has been worked out beforehand for 42 moments: sitting, leaning and standing with the head turned five ways, a sip from the cup, clapping, getting up, arms in the air, eight moments of a step and eight of a run, the poses of the rides. A texture (`uFolk`, sixteen bits a number) holds the place and the normal of every vertex in every moment; an instance names two moments and how much of the second (`Extras::Pose`), and the vertex shader blends them (`act` in `VS_SCENE`). So a thousand people who each do something else cost a few dozen calls and the processor two numbers for each. `gaze` turns a head, `round` goes through a movement that repeats, `blend` leads from one thing to another.

That only works if a body consists of the same points in every moment. `suite fair` holds it to that. All of it, vertices and moments, takes 3.6 MB (2 MB at LOW). It is made in the background in about a second when somebody comes near, and handed to the card in slices.

**Mistakes found on the way:** whoever leaned forward on a bench had a pointed tail to his sweater, because everything below the hips followed the spine; a pelvis goes along only half of the way (`low` in `drawPerson`). And from 12 m away trousers poked through the top of everybody who sat, because the rule that keeps cloth off the thighs held for near people only.

`lab extras [hour]` shows every moment of every body.

## G. The small desert (design, not built)
**Where.** South of Palisade Heights, on the far side of the noise wall: x -2700 to -1260, z 1200 to 2480 (9 by 8 tiles of 160 m). The skyline of Manhattan stands across the river in the east, Knuckle Mountain in the north-west. The way there: Palisade Avenue (x -1560) goes on south from Edgewater Street, 13 m east of the quarry, through the woods and a gap in the wall.

**What it is.** HOURGLASS SANDS: a glassworks dug here for a hundred years, took the pines and lowered the water, and the wind did the rest. (Such places exist in wet countries: the Desert of Maine, the Bledow Desert.) Dunes, a dry pan for speed, the pit with its layers of coloured sand, a clear turquoise pond, the ruin of the works.

**The land** as a net of heights like `Hills`, a point every 2 m, near tiles with all points, far ones every fourth metre. The square is cut along the diagonal whose ends differ less in height, or the crests get teeth.
- Dunes in trains across the wind (from the east-south-east): with u the way downwind, f the fraction of u / 190 m after a warp of half a dune's length, height = smooth minimum of `A * rise(f)` and `0.62 * 190 * (1 - f)`. The crest is where the gentle side meets the slope on which sand slides (32 degrees), so both sides are right for every height A. Where A is small the dune lies farther downwind: that bends them into sickles.
- One great star dune, about 60 m: the largest of several arms, each a crest that bends and falls with slopes of 30 degrees.
- The hills in the west (`BACKS`) must go back a little from z 1750 on, else their foot covers half of it.
- The edge towards z 1200 and the plateau at 40 m: both lands mixed over 150 m.

**What else has to change for it:** `World::GZ` (cells for solids), `RoadMap::BZ`, the cells for people, the clamps of the player (`MAP_Z1`), the edge for boats and helicopters (`outside`), the ridge tiles of the south, `Kit::horizon()` (the next towns and the refinery move south), the noise wall, the city plan. The land that can be entered is no rectangle any more: ask one function.

**The sand** as a material of its own: ripples across the wind whose slope is known and which fade before they are as fine as the pixels, damp and dark in the hollows, tracks of wheels and feet, sand that snakes over the ground in the wind, dust in the light of a low sun. No glitter: it would be specks.
