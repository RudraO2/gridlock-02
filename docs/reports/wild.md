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
