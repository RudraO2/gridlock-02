# Boats, a jet ski and the helicopter

State: 24 December 2026. Code: section 29 of `gridlock.cpp` (how they look, float and fly), `Police::sail`, `Police::launches`, `Police::deck` (the river police), `Player::ashore`, `Kit::floatDock`.

## What there is
| Kind | Name | Where | Character |
|---|---|---|---|
| `VK_RUNABOUT` | Marlin 21 | docks, marina in New Jersey | 77 km/h, the one to jump with |
| `VK_JETSKI` | Skeeter | docks, marina | 87 km/h, turns within 9 m, nobody catches it |
| `VK_HARBOR` | Harbor Unit 9 | docks; the river police | 85 km/h, heavy, siren |
| `VK_HELI` | Kestrel | heliport at 30th Street, 12th Avenue | 224 km/h, hangs in the air by itself |

They are vehicles like any other: the same pool, the same snapshots and replays, the same damage, fire, explosions, theft and sound path. `VehSpec::two()`, `boat()`, `heli()`, `craft()` say what one is. **Never write `cls != VC_CAR` for "motorcycle"**: a helicopter got the handlebars of a motorcycle that way and stayed on the ground.

## How a boat moves
- Four points carry it, each in the water of its own place (`swellAt`). Under way the hull climbs over its bow wave, comes up on the step, shortens the part that is in the water, and leans into a bend. Numbers per boat: table `BOAT`.
- A bend costs speed (`scrub`), and that is what makes it tight: about 60 % of the top speed is left at full lock.
- Ships leave real wakes: hills of water that one sees (`Harbor::hills`), that the shader foams (`ships` in the common GLSL) and that throw a boat up (`wakeAt`). **The three share their numbers** (`WAKE_SLOPE`, `WAKE_W`, `WAKE_L`, `wakeHigh`; in GLSL `.37`, `3.2`, `170`): change them together. Across the ring boat's wake at full speed a Marlin flies some 10 m. Jumps count as stunts.
- Without anybody at the wheel a boat rides at its mooring on the swell. Wrecks sink.

## How the helicopter flies
W and S ask for a speed over the ground, A and D turn, SPACE and SHIFT climb and sink; on a gamepad the triggers climb and sink. Hands off, it stops and hangs. The blades feel for walls (`bladeStrike`): touching one costs health and shakes it, it does not end the flight. Below 16 % health the tail rotor gives out, at 0 it comes down and explodes. The air gets too thin at 360 m. It lands on anything flat, roofs as well.

## The river police
From two stars on, launches come when he is where no car can follow (`atSea`): one, two or three of them. A launch is hardly faster than his boat, so she begins where she can cut him off: of sixty places out of his sight the one from which she meets him soonest (`meets`). One that has fallen so far behind that she would need half a minute makes room for the next. At full speed and three stars one is beside him after 6 to 12 seconds (`lab chases`, eight places on both rivers). They steer by looking along a fan of headings (`fairway`), search the place where he was last seen, run up his wake or come alongside; from three stars on the officer on the foredeck fires. Whoever drifts with the engine off, or swims, is pulled out after a few seconds. Patrol cars are cut to two while he is on the water: they stand on the quay.

## Work for them
- **Two races on the water**, on offer like the ones on the road (`RACES`): *Harbor Regatta* in a Marlin, up the Manhattan side, through the gap before the liners' pier, across the wakes of the ferries and back along New Jersey; *Skeeter Swarm* on jet skis, in and out between the piers. Every leg from gate to gate is open water; `lab shoals x0 x1 z0 z1 step` draws where that is, and the suite checks it. The rivals steer with the same `Helm` as the police: straight for the gate if nothing is in between, else along the free heading nearest to that, slower when the gate lies inside the circle they can turn, and round ships and each other.
- Whoever falls out of the race, on the water or on the road, gets another vehicle at the last gate after ten seconds; the others go on meanwhile.
- **Scenic flights** (`Missions::flights`): E in the helicopter at the heliport. Two guests walk to it once it stands, a ring hangs in front of every sight, and what they pay depends on the time left and on their comfort: hits, flying on the side, going round and round, falling towards the street and hard landings cost it. Every flight pays more than the last and shows more; from the third on it goes to the mountain and the lake.
- In a boat or in the air the map shows a straight line to the goal instead of a road.

## Where the world ends
Past the edge of the map (`outside`) the radio tells him to turn back, and wind or current let him go slower and slower until he stands, some 90 metres farther out. The suite holds boats and the helicopter on course for three minutes in every direction.

## How to test it
`lab work` plays both races and one flight by autopilot, `lab workshow [hour]` takes the pictures of them, `lab bounds` flies and sails out of the world.
`lab boats` and `lab flight` measure, `lab voyage` plays from the dock to the arrest by the keys a player has, `lab crafts [hour] [name]`, `lab wakes [hour]` and `lab riverlaw [hour]` take pictures; the suite part is `craft` (77 limits). None of it can judge how it feels in the hand, how it sounds, or what it costs on a graphics card.

## Not there yet
- Other boats on the river that one can take while they sail.
- What the view from the air costs on a graphics card. In numbers it is no more than a street in midtown: 680,000 triangles in 630 calls towards the south, 1.3 million in 1,260 towards the north.

## The parachute
Whoever takes the helicopter has a parachute on his back from then on, until he has used it. Any fall from more than 14 m with it, out of the helicopter, off a roof or off a cliff, becomes free fall (`PM_CHUTE`, `Player::dive`, `Player::gliding`): he lies on the air and steers with his body, W head down. SPACE opens the wing (`Player::Wing`, `drawWing`). It always flies ahead and always sinks; W dives, S brakes, and braking a moment before the ground trades its speed for height, so that he lands on his feet. F lets go of it. He can shoot with one hand under it. The wing needs room of its own and is pushed off walls. A jump is paid by its height, and with 250 dollars more if he opened it below 32 m.
Numbers that the suite holds: some 40 m/s in free fall, carried within 1.5 s, 4.6 m/s down and 9.4 ahead, 71 degrees a second in a turn, touching at 2.9 m/s when braked; dead without opening it.
`lab jump [hour]` shows a jump over midtown, `lab crafthands` plays boat, helicopter and parachute with fingers and with a gamepad.
