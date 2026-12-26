# Animals, fire and the land outside the city

State: 24 December 2026. What lives in the game besides people (1), how fire spreads (2), and what lies beyond the town (3). Everything is made at start by the program itself; nothing was downloaded.

## 1. Animals

Two sections of `gridlock.cpp`: **25 ANIMALS: THEIR BODIES** and **26 ANIMALS: HOW THEY LIVE**.

### Bodies
- `zoo::Build` is the table of measures of a kind: joints, lengths of the leg bones, slices of trunk and head, girths of the limbs, ears, eyes, tail. Cat, dog, squirrel, rat, raccoon, fox, rabbit, deer, horse, bear. A new kind is a new row.
- `zoo::Tailor` cuts a skin from the table once at the start, in three finenesses (about 3,000, 1,100 and 350 triangles), and hangs every point on one or two bones.
- `zoo::posed` gives the pose: standing, walk, trot and gallop out of one formula (stride by speed measured in leg lengths, so a rat and a horse both move right), sitting, lying, on its side, washing, stretching, stalking, arched back, eating, upright, leaping, rubbing along a leg. Two poses melt into each other. `zoo::setBones` finds knees and elbows and keeps tails and elbows above the ground; near the eye every paw stands on what lies under it.
- `zoo::Coat` colours the skin by zones; the material `M_FUR` draws hair, stripes, patches, rings, a mane, white with a ragged edge, eyes with a slit that opens at night. Nine coats of cats, seven of dogs, five of horses, one to three of the others.
- `zoo::drawFowl` builds ducks, geese, swans, crows, hawks, turkeys, a heron and an owl: afloat, on foot, dabbling, preening, asleep, flying.
- `Coach` is the open carriage with a coachman and two fares.
- The dogs on leashes are drawn with the same body.

### Life
- `Fauna` holds up to 28 animals (`BEAST_N`). They stand in the `Snap`, so replays show them.
- `wants()` says how many of a kind belong around the player by place, hour and rain: more cats in quiet side streets, few where the crowd is, rats by rubbish bags at night, a raccoon by night in the park and in Palisade Heights, squirrels and crows in the park by day, now and then a stray dog. They come and go only where he cannot see it. `residents()` puts those there who belong to a place: horses at the carriage stand and one carriage on its way round the park, ducks, geese and swans on the pond.
- Cats stroll along walls, jump onto steps, walls, bins and the bonnets of parked cars, sleep in the sun, wash, stretch, creep up on pigeons (and never get one). They arch their backs and hiss at dogs. If the player stands still or crouches, a tame one comes, rubs along his legs, purrs and sits down before him.
- Fear is one rule for all (`feel`, `hear`, `frighten`): people who come too near, running people, dogs, cars that are about to pass too close, shots, blasts, crashes, horns. Cats and rats go under parked cars, squirrels up the far side of a trunk, birds take off. If the car above them drives away they run on.
- Nobody can hurt them. They get out of the way in time; this is a limit in the suite.
- Voices: `Foley::call` is a throat with a pitch that goes through given points. Meow, purr, hiss, chitter, quack, honk, snort, hoof, crow, hawk. Seldom, and only within 60 m.

### The hills
Each comes at its hour, and only where he cannot see it appear: deer at dusk and dawn, fox and raccoon at night; rabbits, squirrels, crows, turkeys and a circling hawk by day; a heron and five ducks on the lake; an owl after dark that sits on a sign, a post or a stump and turns its head after him.
- **The bear** minds its own business near four dens. Whoever comes close is warned: it looks up, rises to its full height and blows, makes a rush that stops short, and stands there for a moment each time so that he can think again. Its anger (`Beast::air`, `warns`) grows with nearness and sinks as soon as he walks away. Only who stays is knocked down (a third of his health), and then it goes its way.
- **Deer** lift their heads when somebody moves, throw up the white tail and take one way as a herd. They clear guard rails, logs and stones in their stride (`Nature::over`, `hurdle`), as foxes do, and cross a road before a car, but only if the last one is over when it comes.
- Whoever flees looks where the way is free (`clearWay`), and neither crosses the road a car is coming on nor runs along its edge (`cuts`: its turning circle needs two metres). Who has no way out crouches and waits for a gap.

### Limits (`lab suite zoo`, 100)
Triangles per kind, how many are about in four places, time spent on the roadway (at most 5 %, 14 s at a stretch), nobody in a wall or off the floor, all flee from a shot, room left before cars at 30 to 130 km/h, a tame cat is at the player's feet within 14 s, the bear's warnings in their order, a herd that runs within a second after a shot, room between deer and cars at 40 to 160 km/h (93 cm at the least, of eighty deer), processor time.

### Where they stand (26 December)
- Birds on foot took the length of their stride from the table of four-legged animals and read past its end: they skated, and once the game crashed on it. `zoo::strideOf(kind, speed)` knows both; the suite measures how far soles slide (at most a twentieth of the way).
- An animal's height follows the floor in every state, also when it rests (`footing`), the faster the faster it runs. A leap over an edge first looks where it comes down (`landing`), so nobody ends in a wall.
- The limits "off the floor" and "inside a wall" are played with four different rolls of the dice. **GitHub's processors round the last digit differently, so there chance goes another way than here**: a limit that breaks only there is looked for with `lab zooseeds [x] [z] [hour] [from] [to]`, which plays the same street with as many rolls as one likes.

### Seen and measured
- Seen (drawn by the processor): every kind and pose close by at 15:00, cats in the street by day and at 22:00, eyes in the headlamps, rats by rubbish bags, squirrels on a trunk, ducks, geese and swans on the pond, the carriage stand by day and at 21:30, the carriage in the park, dogs on leashes; bear, deer, turkeys, heron, hawk and owl in the street and in the hills at 8:00, 14:00, 17:30 and 22:30.
- Processor, on the cloud machine at -O1: all animals of a place 0.004 ms a tick at most, a picture with 28 of them close by 0.3 ms.
- Not measured: time on a graphics card. Not heard: the voices were judged by pitch and spectrum only.
- **Open:** bear and owl have no voice of their own (`Fauna::voice`: the bear snorts like a deep horse, the owl is silent). Where the bear's foreleg enters the trunk one sees an edge from close by.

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

## 3. The land outside the city

West of Palisade Heights the map goes on for a mile and a half: hills with ravines and ridges, **Knuckle Mountain** (379 m, bare rock on top) and **Lake Wannago** below a cirque. Sections 4 (heights, roads: `Hills`), 28 THE WOODS, 5 (tiles, places) and 29 (the dock) of the code.

### Ground and roads
- One net of heights every two metres serves the picture and the feet: at three million points what is drawn lies at most 5 mm off what carries (`lab land`).
- Roads are cut into it (`HR_*`): Knuckle Mountain Rd to a lot below the top (4.2 km, at most 13 % steep), Lake Rd to a boat landing and back into town, gravel Fire Road 9 round the mountain, six trails. They are in the net of lanes, so the route finder and the police know them; ordinary traffic is thin there.
- The material `M_LAND` draws rock, leaves, moss, grass, gravel and shore.
- From the city the hills are eight meshes. Within 650 m the workers build their tiles as seen from afar, within 150 m in full (`World::Massif` lets them change places). Neither the start nor the city pays for more.
- Beyond the edge of play ridge follows ridge into the haze.

### Woods
- Some fifty thousand trees: oak, maple, birch, pine, spruce, dead snags, each in the colour its slope and its kind have in October; ferns, grass, reed, bushes, boulders, logs, stumps. One table of measures for the trees (`Flora`), one place that says what grows where (`Nature`).
- Near the eye a tree is a model, farther off a simpler one with the same limbs, beyond that its portrait, a card with the light of its place. The portraits are taken of the models at the start, also from straight above; the roof of the wood is a photograph of eighty metres of the same models (`CANOPY_GLSL`). So nothing changes its colour or shape on the way, from the ground or from a helicopter.
- `lab portraits`, `lab plants` show them.

### Places, and a reason to go there
Lake Wannago Leap (a jump from the hairpin, 206 m far in a sports car), the lookout with its mast on the top, a cabin with a shotgun, a camp with a rifle, picnic lots, boards, viewers for a dollar (`PR_VIEWER`), a landing place for the helicopter beside the summit (-2992, -303), a floating dock with two Marlins and two Skeeters on the lake. The map draws hills, lake, trails and marks.

### Seen and measured
- Seen (drawn by the processor, Medium): roads, rim, lake, lot, top, woods from 60, 150 and 300 m above and from the forest floor, all places; by day, at 18:00, at night, in rain. From the air at Low and High as well.
- Without a driver: 380,000 triangles and 370 calls in the wood, 1.1 million and 595 on the rim with all of the city in view. Midtown as before.
- Not measured: time on a graphics card.

### Open
- The Falls Trail beside the lake has no falls yet: a gorge, falling water, mist, its sound.
- The sound of the woods: wind in the crowns, water at the shore, birds by the hour, owls, insects.
- A part "land" for the suite. A close look at LOW and HIGH in the wood.
