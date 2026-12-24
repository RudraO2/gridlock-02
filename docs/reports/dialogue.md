# Dialogue of the second arc, jobs 12 to 23

> **Still true on 24 December 2026:** outline and openings only. The numbers of the jobs have moved: 12 to 16 are now Sal's five weapon jobs, so the second arc begins at 17.

Status: outline and openings only. **The full dialogue is not written yet.** Paused because graphics comes first.

Rules for the text
- Letters: ASCII 32 to 126 only (the HUD font has no others). A line has to stay well below 511 characters, and it reads best below 110.
- `gDash.say` queues 6 lines, `gDash.talk` 24. A talking scene is a list of `{C_X, "..."}` in `talk(slot, beats, then)` (66967).
- Tone of the first arc: deadpan, short, everybody is sure of something absurd. Samples: "Her name is Doris. She pulls left. So do I." / "Lose the police first. I'm a respectable criminal." / "Forty dollars an hour, and the hour is forty minutes."
- New voices: CRIMP speaks in paragraphs and sections. ODETTE counts pulses. PEARL says "hon" less than Lorraine, but washes everything. TIG refuses to know things. SOL hears musical notes in machines. NICKEL is always on the air.

Story: the deed says "the bearer", and officially the bearer drowned. The drowned cannot hold property. Nine copies and the Master Stamp are needed to be alive again.

| Job | Steps | Opening line that exists | Still to write |
|---|---|---|---|
| 12 CULTURAL COMPONENT | talk at the skate block; follow Crimp's sedan with the bar SEEN; look through the gate of the Convention Center; phone | CRIMP: "Mr. Dex. You are deceased. Section nine: the deceased may not skate." DEX: "I'm standing right here." CRIMP: "Standing needs a permit." MINA: "Follow him. Whatever he stamps with, I want to see where he keeps it." | lines while following, seen too often, arrival, end |
| 13 HOUSE CALL | take the ambulance; three patients; one is Crimp's clerk | ODETTE: "You're the drowned one. You look good. Get in, I'm short a driver and I've got three people who are only officially alive." End: "Pulse: one. I'll sign that." | three patients, failure lines, clerk's hint about nine copies |
| 14 SOFT TOUCH | ram three permit vans; bring back the coin boxes | PEARL: "They took my coin boxes. For noise. It's a LAUNDROMAT. I wash money by accident, everybody leaves some in the pockets." End: "I wash everything, hon. With softener." | van crews, handing over, explanation of tills and businesses |
| 15 LOUD PIPES | fetch the tuned car; race; bring it back whole | TIG: "I don't ask questions. So don't answer any. Drive this. If something falls off, it was extra." | rivals, result, workshop explained |
| 16 DEAD AIR | aerials at (184,14,466), (1153.4,10,369), (-690,13,-273) | NICKEL: "This is Nickel, ninety-nine point nothing. The city says I need a license to talk. So I'm singing." | a line per roof, end on the air |
| 17 THE ROWING CLUB | fight for one corner, three waves | MO: "The Rowing Club has no boats. Think about that. Then duck." | gang lines, turf explained |
| 18 PERFECT PITCH | drive Sol quietly, bar NOISE | SOL: "I tune pianos. Before that I tuned safes. Mind the potholes. I hear in B flat now, and it is a very loud flat." | comments on horn, bumps, siren; the safe; bank jobs explained |
| 19 WET INK | take the ink truck out of a convoy | LORRAINE: "Four thousand gallons of official blue. Nobody forges it, hon, because nobody can get the blue." | escort lines, spill, delivery |
| 20 TEMP AGENCY | suit; walk only; swap one form | VIC: "You play a man with a form. No backstory. The form IS the backstory. And WALK. Nobody runs toward a counter." | queue at the counter, caught, swap |
| 21 QUIET ZONE | hold the skate block, three waves | CRIMP: "This is a Quiet Zone! QUIET!" MINA: "He's louder than the half pipe." | waves, friends arriving |
| 22 NINE COPIES | choose LOUD or QUIET and prepare it | MURRAY: "Two ways, kid. One is loud. The other is me not worrying. I've never seen the other one." | both plans, each preparation |
| 23 THE MASTER STAMP | finale, LOUD or QUIET, then the block | CRIMP: "This is... correct. All nine. Nobody has ever... I need to sit down." DEX: "Is there a permit for that?" MINA: "Stamp it." Closing: "Officially, he lives." | everything before the last scene |

Next: write each job as step table plus beats in the form of the script in section 18 of the source (`case n: if (st == 0) ...`), 12 to 25 lines a job, then have it read against the tone samples.
