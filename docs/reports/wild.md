# Animals, fire and the land outside the city

What lives in the game besides people, how fire spreads, and what lies beyond the town. Everything is made at start by the program itself; nothing was downloaded.

## 1. Animals

Two sections of `gridlock.cpp`: **25 ANIMALS: THEIR BODIES** and **26 ANIMALS: HOW THEY LIVE**.

### Bodies
- `zoo::Build` is the table of measures of a kind: joints, lengths of the leg bones, slices of trunk and head, girths of the limbs, ears, eyes, tail. Cat, dog, squirrel, rat, raccoon, fox, rabbit, deer, horse. A new kind is a new row.
- `zoo::Tailor` cuts a skin from the table once at the start, in three finenesses (about 3,000, 1,100 and 350 triangles), and hangs every point on one or two bones.
- `zoo::posed` gives the pose: standing, walk, trot and gallop out of one formula (stride by speed measured in leg lengths, so a rat and a horse both move right), sitting, lying, on its side, washing, stretching, stalking, arched back, eating, upright, leaping, rubbing along a leg. Two poses melt into each other. `zoo::setBones` finds knees and elbows and keeps tails and elbows above the ground; near the eye every paw stands on what lies under it.
- `zoo::Coat` colours the skin by zones; the material `M_FUR` draws hair, stripes, patches, rings, a mane, white with a ragged edge, eyes with a slit that opens at night. Nine coats of cats, seven of dogs, five of horses, one to three of the others.
- `zoo::drawFowl` builds ducks, geese, swans, crows and hawks: afloat, on foot, dabbling, preening, asleep, flying.
- `Coach` is the open carriage with a coachman and two fares.
- The dogs on leashes are drawn with the same body.

### Life
- `Fauna` holds up to 28 animals (`BEAST_N`). They stand in the `Snap`, so replays show them.
- `wants()` says how many of a kind belong around the player by place, hour and rain: more cats in quiet side streets, few where the crowd is, rats by rubbish bags at night, a raccoon by night in the park and in Palisade Heights, squirrels and crows in the park by day, now and then a stray dog. They come and go only where he cannot see it. `residents()` puts those there who belong to a place: horses at the carriage stand and one carriage on its way round the park, ducks, geese and swans on the pond.
- Cats stroll along walls, jump onto steps, walls, bins and the bonnets of parked cars, sleep in the sun, wash, stretch, creep up on pigeons (and never get one). They arch their backs and hiss at dogs. If the player stands still or crouches, a tame one comes, rubs along his legs, purrs and sits down before him.
- Fear is one rule for all (`feel`, `hear`, `frighten`): people who come too near, running people, dogs, cars that are about to pass too close, shots, blasts, crashes, horns. Cats and rats go under parked cars, squirrels up the far side of a trunk, birds take off. If the car above them drives away they run on.
- Nobody can hurt them. They get out of the way in time; this is a limit in the suite.
- Voices: `Foley::call` is a throat with a pitch that goes through given points. Meow, purr, hiss, chitter, quack, honk, snort, hoof, crow, hawk. Seldom, and only within 60 m.

### Limits (`lab suite zoo`)
Triangles per kind, how many are about in four places, time spent on the roadway (at most 5 %, 14 s at a stretch), nobody in a wall or off the floor, all flee from a shot, room left before cars at 30 to 130 km/h, a tame cat is at the player's feet within 14 s, processor time.

### Seen and measured
- Seen (drawn by the processor): every kind and pose close by at 15:00, cats in the street by day and at 22:00, eyes in the headlamps, rats by rubbish bags, squirrels on a trunk, ducks, geese and swans on the pond, the carriage stand by day and at 21:30, the carriage in the park, dogs on leashes.
- Processor, on the cloud machine at -O1: all animals of a place 0.004 ms a tick at most, a picture with 28 of them close by 0.3 ms.
- Not measured: time on a graphics card. Not heard: the voices were judged by pitch and spectrum only.

## 2. Fire

One system, `struct Fires` (section 27), for bottles, grenades, rockets, exploding and leaking cars, bullets in petrol and gas bottles of food carts. Whoever makes fire only calls `light`, `pour`, `pool`, `burst`, `soak` or `leaks`; the rest follows from what is there to burn.

### How it burns
- The ground is squares of one metre that exist only where it is hot (at most 1,024, found by a hash). Each has fuel by its surface: dry and green patches of grass, fallen leaves on bare earth, wooden decks, petrol; asphalt and stone have none. It has to get hot, burns its fuel down, warms its eight neighbours, more with the wind than against it, and stays black for seven minutes, in which it cannot burn again. The wind is `Env::wind` and brings the rain; rain and wet ground swallow the heat, petrol hardly minds.
- Things (`Thing`, at most 48): rubbish bags, bins, newspaper boxes, benches, trees in streets and parks, dumpsters, newsstands, food carts, boards, planters, cones, scaffolds, awnings. They catch from burning ground or from each other. Bags and boards are gone afterwards, food carts end with their gas bottle, everything else stays charred: props through the tint of their instance, crowns through a list of burnt balls (`BURN_GLSL`: leaves glow, blacken and vanish one by one, also in the shadow; bark and cloth of awnings inside turn black).
- Cars get hotter for some seconds before they burn themselves (first smoke under the bonnet), then go up as before. A tank that has been shot leaves a trail; flames run along it at about 4 m/s and take the car.
- People in it burn, scream, run, throw themselves down and roll; nobody cowers in flames. Dex burns on for a moment unless he rolls or gets into water. Whoever lit it answers for it (`by`), as before. Passers-by keep away and animals flee.
- Water of broken and open hydrants, rain and ponds put it out.
- It cannot run away: at most 170 squares and 12 things burn at once, and every source tires; the more it has set alight the hotter the next square must become.

### How it looks
- `Fx::blaze` draws flames as upright sheets that stand on what burns, always at the same places, rooted along the foot and torn into tongues by the shader (particle kind 12); on the sides and lids of boxes, in crowns, on burning cars and people (`torch`). Tongues that tear off, sparks, smoke by the wind and a column over big fires are particles.
- `Fx::seats` gathers what burns within six metres into at most eight lights that waver but never go out.
- Burnt ground is a decal of its own (kind 13) that follows slopes: singed rim, char, ash, embers that glow for half a minute.
- Everything is a function of the time of the picture, so replays show it.

### Limits (`lab suite fire`, 27)
Squares burnt, seconds until it is out and reach of a bottle on dry grass, on wet grass in the rain and on asphalt; twenty bottles at once: at most 170 squares burn, out within 110 s, 0.1 ms a tick, 1.6 ms a picture, 2,600 particles; seconds until a car burns that is hit, stands one metre away (5 to 14 s) or three (never); speed of flames along a trail; ten people in the middle and ten at the edge: how many die, burn, roll, and how far they run.

### Seen and measured
- Seen (drawn by the processor, `lab burn`, `lab singe`): lawn, rubbish bags, leaking car with trail and explosion, row of parked cars, tree, newsstand and awning by day; lawn, bags, row, trail, newsstand and awning at 22:00; lawn in the rain; lawn, tree and row through OpenGL ES at Low; people running and rolling by day.
- Processor, cloud machine at -O1, twenty bottles: 0.001 ms a tick, 0.17 ms a picture, 1,535 particles.
- Not measured: time on a graphics card. The sheets are three noise look-ups a pixel; at most 110, 230 or 380 of them by tier.
- Not there: house fronts do not burn, and the wide awnings of the department stores hang too high to catch.
