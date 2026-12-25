# Events all over the map

> **What is built (25 December 2026):** the CLIFFTOP FAIR on the edge of the Palisades (x -1575 to -1386, z 406 to 752, 40 m above the river): a big wheel, flying chairs and a carousel that one can ride, stalls, strings of lamps, a parking field, and THE MUD BOWL, an arena with two stands, ruts and puddles. Still to come there: the derby in the bowl. Everything below "The fair" is design.

The owner's wish: things going on everywhere, **of different kinds**, with vehicles made for them. The desert race was only an example of one or two of them, not the subject. Main missions come later.

## What there will be
One table in the game holds every event: place, name, hours, what the weather does to it. The builder of the tiles, the crowd, the map, the sound and the lights read the same table, so that nothing can be open in one of them and shut in another.

| | Event | Where | Hours | State |
|---|---|---|---|---|
| A | The fair: rides, food, games | Clifftop, Palisade Heights | 12 noon to 1:30 at night | rides, lamps, seats built; games to come |
| B | CRUNCH NIGHT: a demolition derby with bangers, to watch or to drive in | The Mud Bowl | 18 to 1 | the arena stands |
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

**Money.** $5, $4 and $3 a ride. Nobody is let on with the police behind him.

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
