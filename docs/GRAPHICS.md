# Phase 1: graphics, and nothing else

The owner decided: everybody works on ONE subject at a time. Order: 1 graphics, 2 sound design, 3 Android, 4 weapons, missions and the rest. "Good graphics but still well optimised." BRIEF.md stays in force.

Goal: the city should look clearly better at first sight, by day, dusk, night and rain, in the game's own 2002 New York style, without costing smoothness.

Target machine: GTX 1650 Max-Q, 60 Hz, drawn at 950 lines, now 8 to 11 ms GPU and about 5 ms CPU per frame. Hard limits after everything is merged: at most 13 ms GPU and 6 ms CPU, at most 60 MB more memory, no longer start-up. Anything costly is paid for by a saving or sits behind a quality option (LOW, MEDIUM, HIGH) in OPTIONS with old saves still loading.

Areas (branch and folder, all beside this file)
- gfx-light: light, sky, clouds, shadows, ambient occlusion, reflections, wet streets, fog, night lamps and neon glow, exposure and tone mapping, colour, anti-aliasing, resolve and upscale.
- gfx-city: buildings, facades, windows, roads, pavements, markings, water, trees, props, shop fronts, signs; textures, normals, roughness, detail near and far, repetition, pop-in.
- gfx-actors: people, faces, clothes, animation quality as seen, vehicles, paint, glass, lamps, damage, plus effects: smoke, dust, sparks, fire, rain, skid marks, debris.
- gfx-speed: the budget. Spikes, culling, levels of detail, draw calls, overdraw, shader cost, quality tiers, and the capture tool below. Also the judge of what the other three cost.

Never bring back: glowing or dotted outlines round windows, specks on roads, shimmer, heavy traffic, showers of loose tyres.

How it goes
1. Study and design: read your area, look at shots/ (real pictures from the game), write reports/gfx_<area>.md: what looks weak and why (line numbers), what to do, cost of each item. Send it to the other three with one line each; answer their objections; agree on who edits which functions. Ranking: visible gain per millisecond.
2. Build in your own worktree in small commits, one improvement each, so that any one can be dropped. Edit only functions of your area. Shaders shared by several areas belong to gfx-light; ask for a hook instead of editing.
3. Review each other's commits; the author fixes. gfx-speed must sign off the cost.
4. The lead merges, runs, measures and takes pictures.

Seeing the result: only the lead runs the game. gfx-speed first writes devtools/capture (kept on its branch, never merged into the game): a scratch build switch that loads the city, sets fixed places, hours and weather, saves PNG pictures and GPU and CPU times, then exits; hidden window, no sound, no input, own save folder. Tell the lead when it is ready. Ask the lead for pictures of a commit by ending your turn with that request.
Shaders must be validated by compiling them offline where possible. Say plainly what has not been seen.

Off-screen test programs (not the game): allowed only while no gridlock.exe is running (checked by the program at start and before each picture, exit at once otherwise), with agents/.lock held, at most 30 s, below-normal priority, no window, sound, input or access to the owner's save folder, output under shots/<area>. One shared tool, not four.

Update: the owner is away and has given the lead full control of the game; it is closed. Off-screen tools and the capture build may now be run by the agents themselves under the conditions above (check for gridlock.exe, hold the lock, one at a time, time limit, no input, never the owner's save folder). A capture run may take up to 90 s. The owner's folder gridlock-02 stays off limits; only the lead installs and starts the real game.

Update: the owner is building the game, not just playing it. Their save game does not matter, so the save format may change freely where that makes a better game. Quality of the build comes first.

WARNING, shadows: gfx-light commit cb9b5c7 switched off all sun and moon shadows by mistake; 499f336 repairs it. Never take the first without the second. GPU times measured on gfx-speed after it merged cb9b5c7 are void, including those in the message of 40af838. Rule from now on: after every merge, compare the merged pictures with shots/base by eye before believing any time.
