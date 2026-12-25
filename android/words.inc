// What the hints and the list of controls say when somebody plays with his fingers: the same advice, with what is on the screen instead of the keys. Anything that
// is not in the table keeps its key caps, and those can be tapped (touch.inc).
static std::string fingerWords(const std::string &s) {
  static const std::pair<const char *, const char *> W[] = {
      {"Show Mina a kickflip: SPACE to jump, then J", "Show Mina a kickflip: flick left over the board button"},
      {"Press G to get on the board", "Tap the small board to get on it"},
      {"Grind the blue rail: roll alongside, hold and release SPACE", "Grind the blue rail: roll alongside, hold the board button and let go"},
      {"[J] punch, or hold [SHIFT] and run for the cab", "Punch with the big button, or push the stick to its rim and run for the cab"},
      {"Get on the BMX: press F", "Get on the BMX: tap the car button beside it"},
      {"Line up with the boards and hold W all the way to the top", "Line up with the boards and hold PEDAL all the way to the top"},
      {"Press W to push", "Tap PUSH to get rolling"},
      {"Hold SPACE to crouch, let go to ollie", "Hold the board button to crouch, let go to ollie"},
      {"Press J in the air for a kickflip", "Flick left over the board button for a kickflip"},
      {"Swim to a bank or a wall, press SPACE to climb out", "Swim to a bank or a wall and tap CLIMB"},
      {"The right mouse button aims, the left one fires. Hold [T] for all you carry", "The big button aims and fires, the cross only aims. Hold the yellow sticker for all you carry"},
      {"The right mouse button aims, the left one fires, [R] loads", "The big button aims and fires, the cross only aims. LOAD loads"},
      {"At the wheel: the right mouse button aims out of the window, the left one fires", "At the wheel: the big button aims out of the window and fires"},
      {"The right mouse button looks through the scope, the wheel zooms, [SHIFT] holds your breath", "The cross looks through the scope, the sticker zooms, the rim of the stick holds your breath"},
      {"Press SPACE at a wall or a fence to climb it", "JUMP at a wall or a fence climbs it"},
      {"Press F next to any car to take it", "Next to a car a button appears that takes it"},
      {"Press B for the next radio station", "The radio at the top changes the station"},
      {"In the air: [S] [W] flip the bike, [J] [K] [L] are tricks", "In the air the stick flips the bike"},
      {"[SPACE] climbs, [SHIFT] sinks. Hands off, and it hangs in the air", "UP climbs, DOWN sinks, the stick leans it. Hands off, and it hangs in the air"},
      {"Hold SHIFT when you land: a manual keeps the combo going", "Hold MANUAL when you land: it keeps the combo going"},
      {"Press M for the city map: jobs, shops, your own pin", "Tap the small map for the big one: jobs, shops, your own pin"},
      {"Hold [J] for a heavy blow, [Q] to guard: fists that go up just in time turn a blow aside", "Hold the big button for a heavy blow, GUARD to cover up: just in time it turns a blow aside"},
      {"Right button looks through the glass. SHIFT holds your breath.", "The cross looks through the glass. The rim of the stick holds your breath."},
      {"[A] [D] Swing, [SPACE] jump, [E] let go", "The stick swings, the board jumps, [E] lets go"}};
  for (auto &q : W)
    if (s == q.first) return q.second;
  return s;
}
static const KeySheet *fingerSheet(int g) {
  static const KeyGroup GAME = {"GAME", {{"MAP", "Tap the small map"}, {"PAUSE", "Top right, or go back"}, {"CAMERA", "Next to it"}, {"HINTS", "White keys can be tapped"}}},
                        SHOOT = {"SHOOT", {{"BIG", "Aim and fire, move it to steer"}, {"STICKER", "Tap: next weapon"}, {"STICKER", "Hold: all you carry"}}};
  static const KeySheet S[GU_N] = {
      {"ON FOOT", IC_WALK, {},
       {{"MOVE", {{"STICK", "Left thumb: walk"}, {"RIM", "Push it all the way: run"}, {"DRAG", "Right thumb: look around"}, {"JUMP", "Jump, climb, vault"}, {"DUCK", "Crouch, sneak"}}},
        {"RIDES", {{"CAR", "Get in, steal it"}, {"BOARD", "Drop the skateboard"}}},
        {"FIGHT", {{"BIG", "Aim and fire"}, {"CROSS", "Keep aiming, on or off"}, {"STICKER", "Tap: next weapon"}, {"STICKER", "Hold: all you carry"}, {"LOAD", "Reload"}}},
        {"FISTS, CLUBS", {{"BIG", "Hit. Hold it: a heavy blow"}, {"GUARD", "Hold it: guard. Just in time: parry"}, {"KICK", "Kick"}}},
        GAME}},
      {"SKATEBOARD", IC_BOARD, {},
       {{"RIDE", {{"STICK", "Steer, spin in the air"}, {"PUSH", "Push"}, {"BRAKE", "Brake"}, {"BOARD", "Hold, let go to ollie"}, {"MANUAL", "Hold it, the stick balances"}, {"GRAB", "Hold it in the air"}}},
        {"FLICK OVER THE BOARD", {{"LEFT", "Kickflip"}, {"RIGHT", "Heelflip"}, {"DOWN", "Shove-it"}, {"UP LEFT", "360 flip"}, {"UP RIGHT", "Hardflip"}, {"DOWN RIGHT", "Impossible"}}},
        GAME}},
      {"BMX", IC_BMX, {},
       {{"RIDE", {{"STICK", "Steer, spin in the air"}, {"PEDAL", "Pedal"}, {"BRAKE", "Brake"}, {"HOP", "Hold, let go: bunny hop"}, {"MANUAL", "Hold it, the stick balances"}}},
        {"IN THE AIR", {{"STICK", "Down: backflip"}, {"STICK", "Up: frontflip"}, {"TRICK", "Flick: a trick for each side"}}},
        GAME}},
      {"MOTORCYCLE", IC_MOTO, {},
       {{"RIDE", {{"STICK", "Lean into the bend"}, {"GAS", "Gas"}, {"BRAKE", "Brake, reverse"}, {"SLIDE", "Rear brake: slide"}, {"WHEELIE", "Hold it, the stick balances"}}},
        {"IN THE AIR", {{"STICK", "Down: backflip"}, {"STICK", "Up: frontflip"}}},
        SHOOT,
        GAME}},
      {"CAR", IC_CAR, {},
       {{"DRIVE", {{"STICK", "Steer"}, {"GAS", "Gas"}, {"BRAKE", "Brake, reverse"}, {"DRIFT", "Handbrake"}, {"DRAG", "Look around"}}},
        {"CAR", {{"OUT", "Get out, bail at speed"}, {"HORN", "Horn, siren in a patrol car"}, {"RADIO", "Next station"}, {"CAMERA", "Chase, far, hood view"}}},
        SHOOT,
        GAME}},
      {"BOAT", IC_BOAT, {},
       {{"AT THE HELM", {{"STICK", "Steer"}, {"GAS", "Ahead"}, {"ASTERN", "Slow down, go back"}, {"DRAG", "Look around"}}},
        {"BOAT", {{"OUT", "Step ashore, or overboard"}, {"HORN", "Horn, siren in a police launch"}, {"RADIO", "Next station"}}},
        SHOOT,
        GAME}},
      {"HELICOPTER", IC_HELI, {},
       {{"FLY", {{"UP", "Climb"}, {"DOWN", "Sink, land"}, {"STICK", "Up, down: ahead, back"}, {"STICK", "Left, right: turn"}, {"DRAG", "Look around"}}},
        {"HELICOPTER", {{"OUT", "Get out. In the air: jump"}, {"RADIO", "Next station"}}},
        SHOOT,
        GAME}},
      {"PARACHUTE", IC_CHUTE, {},
       {{"IN FREE FALL", {{"STICK", "Steer with your body"}, {"OPEN", "Open the parachute"}}},
        {"UNDER IT", {{"STICK", "Left, right: turn"}, {"STICK", "Up: dive"}, {"STICK", "Down: brake, just before the ground"}, {"LET GO", "Let go of it"}}},
        GAME}},
      {"IN THE WATER", IC_SWIM, {}, {{"SWIM", {{"STICK", "Swim"}, {"FAST", "Faster"}, {"CLIMB", "Climb out at the bank"}}}, GAME}},
      {"IN A SEAT", IC_WHEEL, {}, {{"RIDE", {{"DRAG", "Look around"}, {"GET OFF", "Get off"}, {"CAMERA", "Near, far, your own eyes"}}}, GAME}},
      {"REPLAY", IC_TAPE, {}, {{"TAPE", {{"TAP", "Back to the game"}, {"CORNER", "Top right: new camera angles"}}}}}};
  return &S[g];
}
