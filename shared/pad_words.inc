// What the hints and the list of controls say to somebody with a gamepad in his hands. The names of the keys are the ones of the keyboard sheet: padKey says which button
// does the same just now, padSheet is the whole list.
static const char *padKey(const std::string &k) {
  typedef std::pair<const char *, const char *> P;
  static const P ALL[] = {{"ESC", "START"}, {"P", "START"}, {"ENTER", "A"}, {"M", "BACK"}, {"C", "UP"}, {"V", "R3"}, {"Z", "A"}, {"TAB", "START"}, {"F", "Y"}, {"E", "RIGHT"}, {"T", "LB"}},
                 FOOT[] = {{"SPACE", "X"}, {"SHIFT", "A"}, {"G", "LEFT"}, {"J", "RT"}, {"CLICK", "RT"}, {"K", "B"}, {"R", "B"}, {"Q", "RB"}, {"X", "L3"}, {"W", "STICK"}},
                 BOARD[] = {{"SPACE", "A"}, {"SHIFT", "LB"}, {"G", "LEFT"}, {"J", "X"}, {"K", "B"}, {"L", "Y"}, {"N", "RB"}, {"W", "RT"}, {"S", "LT"}, {"R", "B"}},
                 WHEELS[] = {{"SPACE", "RB"}, {"SHIFT", "LB"}, {"H", "L3"}, {"B", "LEFT"}, {"J", "X"}, {"CLICK", "X"}, {"K", "B"}, {"L", "Y"}, {"W", "RT"}, {"S", "LT"}, {"R", "B"}};
  static const P MENU[] = {{"W", "UP"}, {"S", "DOWN"}, {"A", "LB"}, {"D", "RB"}, {"ENTER", "A"}, {"ESC", "B"}, {"Q", "LT"}, {"E", "RT"}, {"R", "X"}, {"M", "B"}, {"MOUSE", "STICK"}};
  if (k == "E" && places.shop >= 0) return "A";
  if (k == "F" && places.shop >= 0) return "B";
  auto in = [&](const P *p, size_t n) -> const char * {
    for (size_t i = 0; i < n; i++)
      if (k == p[i].first) return p[i].second;
    return nullptr;
  };
  if (gMenu)
    if (const char *q = in(MENU, std::size(MENU))) return q;
  if (const char *q = hero.mode == PM_BOARD ? in(BOARD, std::size(BOARD)) : hero.riding() ? in(WHEELS, std::size(WHEELS)) : in(FOOT, std::size(FOOT))) return q;
  return in(ALL, std::size(ALL));
}
static std::string padWords(const std::string &s) {
  static const std::pair<const char *, const char *> W[] = {
      {"The right mouse button aims, the left one fires. Hold [T] for all you carry", "[LT] aims, [RT] fires. Hold [LB] for all you carry"},
      {"The right mouse button aims, the left one fires, [R] loads", "[LT] aims, [RT] fires, [B] loads"},
      {"At the wheel: the right mouse button aims out of the window, the left one fires", "At the wheel: [LB] aims out of the window, [X] fires"},
      {"The right mouse button looks through the scope, the wheel zooms, [SHIFT] holds your breath", "[LT] looks through the scope, [DOWN] zooms, [A] holds your breath"},
      {"Right button looks through the glass. SHIFT holds your breath.", "LT looks through the glass. A holds your breath."},
      {"In the air: [S] [W] flip the bike, [J] [K] [L] are tricks", "In the air the stick flips the bike, [X] [B] are tricks"},
      {"[SPACE] climbs, [SHIFT] sinks. Hands off, and it hangs in the air", "[RT] climbs, [LT] sinks. Hands off, and it hangs in the air"},
      {"[A] [D] Swing, [SPACE] jump, [E] let go", "The stick swings, [A] jumps, [RIGHT] lets go"},
      {"Hold [J] for a heavy blow, [Q] to guard: fists that go up just in time turn a blow aside", "Hold [RT] for a heavy blow, [LT] to guard: fists that go up just in time turn a blow aside"},
      {"[J] punch, or hold [SHIFT] and run for the cab", "[RT] punches, or hold [A] and run for the cab"}};
  for (auto &q : W)
    if (s == q.first) return q.second;
  return s;
}
static const KeySheet *padSheet(int g) {
  static const KeyGroup GAME = {"GAME", {{"BACK", "City map"}, {"START", "Pause, options"}, {"UP", "Camera"}, {"R3", "Look back"}}};
  static const KeySheet S[GU_N] = {
      {"ON FOOT", IC_WALK, {{"STICK", "Move"}, {"A", "Sprint"}, {"X", "Jump"}, {"Y", "Take a ride"}, {"LEFT", "Skateboard"}, {"RT", "Punch"}, {"BACK", "Map"}},
       {{"MOVE", {{"STICK", "Walk"}, {"A", "Sprint"}, {"X", "Jump, climb, vault"}, {"L3", "Crouch, sneak"}, {"R3", "Look back"}}},
        {"RIDES, SHOPS", {{"Y", "Get in, steal it"}, {"LEFT", "Drop the skateboard"}, {"RIGHT", "Buy, answer, go in"}}},
        {"FIGHT", {{"LT", "Aim"}, {"RT", "Fire"}, {"LB", "Hold: all weapons, right stick"}, {"DOWN", "Next weapon"}, {"B", "Reload"}, {"RB", "Lock on, next one"}, {"A", "Aiming: roll aside"}}},
        {"FISTS, CLUBS", {{"RT", "Hit. Hold it: a heavy blow"}, {"LT", "Hold it: guard. Just in time: parry"}, {"B", "Kick"}}},
        GAME}},
      {"SKATEBOARD", IC_BOARD, {{"RT", "Push"}, {"STICK", "Steer"}, {"A", "Ollie"}, {"X B Y", "Flips"}, {"RB", "Grab"}, {"LB", "Manual"}, {"LEFT", "Step off"}},
       {{"RIDE", {{"RT", "Push"}, {"LT", "Brake"}, {"STICK", "Steer, spin, balance"}, {"A", "Hold, let go to ollie"}, {"LB", "Hold: manual"}, {"RIGHT", "Grab a car's bumper"}}},
        {"IN THE AIR", {{"X", "Kickflip"}, {"B", "Heelflip"}, {"Y", "Shove-it"}, {"X", "Stick left: 360 flip"}, {"X", "Stick up: hardflip"}, {"X", "Stick down: impossible"}, {"RB", "Hold: indy grab"}}},
        {"BOARD", {{"LEFT", "Step off"}, {"Y", "Take a ride"}}},
        GAME}},
      {"BMX", IC_BMX, {{"RT", "Pedal"}, {"STICK", "Steer"}, {"A", "Hop"}, {"X B Y", "Tricks"}, {"LB", "Manual"}, {"Y", "Get off"}, {"BACK", "Map"}},
       {{"RIDE", {{"RT", "Pedal"}, {"LT", "Brake"}, {"STICK", "Steer, spin in the air"}, {"A", "Hold, let go: bunny hop"}, {"LB", "Manual, the stick balances"}, {"A", "Hold at a wall: wall ride"}}},
        {"IN THE AIR", {{"STICK", "Down: backflip"}, {"STICK", "Up: frontflip"}, {"X", "Barspin"}, {"B", "Tailwhip"}, {"Y", "Hold: tabletop"}}},
        {"BIKE", {{"Y", "Get off"}, {"L3", "Bell"}}},
        GAME}},
      {"MOTORCYCLE", IC_MOTO, {{"RT", "Gas"}, {"LT", "Brake"}, {"STICK", "Lean"}, {"RB", "Slide"}, {"LB", "Wheelie"}, {"Y", "Get off"}, {"LEFT", "Radio"}, {"BACK", "Map"}},
       {{"RIDE", {{"RT", "Gas"}, {"LT", "Brake, reverse"}, {"STICK", "Lean into the bend"}, {"RB", "Rear brake: slide"}, {"LB", "Wheelie, the stick balances"}}},
        {"IN THE AIR", {{"STICK", "Down: backflip"}, {"STICK", "Up: frontflip"}, {"X", "Hold: heel clicker"}, {"B", "Hold: nac-nac"}}},
        {"BIKE", {{"Y", "Get off"}, {"L3", "Horn"}, {"X", "Shoot"}, {"LEFT", "Next radio station"}}},
        GAME}},
      {"CAR", IC_CAR, {{"RT", "Gas"}, {"LT", "Brake"}, {"STICK", "Steer"}, {"RB", "Handbrake"}, {"Y", "Get out"}, {"LEFT", "Radio"}, {"BACK", "Map"}, {"L3", "Horn"}},
       {{"DRIVE", {{"RT", "Gas"}, {"LT", "Brake, reverse"}, {"STICK", "Steer"}, {"RB", "Handbrake"}}},
        {"CAR", {{"Y", "Get out, bail at speed"}, {"L3", "Horn, siren in a patrol car"}, {"B", "Back on the wheels"}, {"LEFT", "Next radio station"}}},
        {"SHOOT", {{"LB", "Aim"}, {"X", "Fire"}, {"DOWN", "Next weapon"}, {"B", "Reload"}}},
        GAME}},
      {"BOAT", IC_BOAT, {{"RT", "Ahead"}, {"LT", "Astern"}, {"STICK", "Steer"}, {"Y", "Get out"}, {"LEFT", "Radio"}, {"BACK", "Map"}, {"L3", "Horn"}},
       {{"AT THE HELM", {{"RT", "Ahead"}, {"LT", "Astern"}, {"STICK", "Steer"}}},
        {"BOAT", {{"Y", "Step ashore, or overboard"}, {"L3", "Horn, siren in a police launch"}, {"B", "Turn it upright"}, {"LEFT", "Next radio station"}}},
        {"SHOOT", {{"LB", "Aim"}, {"X", "Fire"}, {"DOWN", "Next weapon"}, {"B", "Reload"}}},
        GAME}},
      {"HELICOPTER", IC_HELI, {{"RT", "Climb"}, {"LT", "Sink"}, {"STICK", "Lean, turn"}, {"Y", "Get out"}, {"LEFT", "Radio"}, {"BACK", "Map"}},
       {{"FLY", {{"RT", "Climb"}, {"LT", "Sink, land"}, {"STICK", "Up, down: ahead, back"}, {"STICK", "Left, right: turn"}}},
        {"HELICOPTER", {{"Y", "Get out. In the air: jump"}, {"LEFT", "Next radio station"}}},
        {"SHOOT", {{"LB", "Aim"}, {"X", "Fire"}, {"DOWN", "Next weapon"}, {"B", "Reload"}}},
        GAME}},
      {"PARACHUTE", IC_CHUTE, {{"A", "Open it"}, {"STICK", "Steer, dive, brake"}, {"Y", "Let go"}, {"BACK", "Map"}},
       {{"IN FREE FALL", {{"STICK", "Steer with your body"}, {"STICK", "Up: head down, faster"}, {"A", "Open the parachute"}}},
        {"UNDER IT", {{"STICK", "Left, right: turn"}, {"STICK", "Up: dive"}, {"STICK", "Down: brake, just before the ground"}, {"Y", "Let go of it"}}},
        GAME}},
      {"IN THE WATER", IC_SWIM, {{"STICK", "Swim"}, {"A", "Faster"}, {"X", "Climb out"}, {"BACK", "Map"}}, {{"SWIM", {{"STICK", "Swim"}, {"A", "Faster"}, {"X", "Climb out at the bank"}}}, GAME}},
      {"IN A SEAT", IC_WHEEL, {{"STICK", "Right one: look around"}, {"UP", "Camera"}, {"RIGHT", "Get off"}, {"BACK", "Map"}},
       {{"RIDE", {{"STICK", "Right one: look around"}, {"R3", "Look back"}, {"UP", "Near, far, your own eyes"}, {"RIGHT", "Get off"}}}, GAME}},
      {"REPLAY", IC_TAPE, {{"A", "New angles"}, {"B", "Back"}}, {{"TAPE", {{"A", "New camera angles"}, {"B", "Back to the game"}}}}}};
  return &S[g];
}
