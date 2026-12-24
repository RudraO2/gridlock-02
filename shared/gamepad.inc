// A gamepad, the same on Windows and on a phone. What its buttons do depends on what the player is doing, the way games of this kind usually have it. The left stick
// steers and walks as far as it is pushed, the triggers give gas and brake as far as they are pulled, the right stick looks around.
struct Gamepad {
  enum { A, B, X, Y, LB, RB, L3, R3, START, BACK, UP, DOWN, LEFT, RIGHT };
  bool was[K_COUNT] = {};
  bool duck = false, l3 = false, next = false;
  float big = 0, small = 0;

  void frame(Input &in, float dt, int mode) {  // mode is the game's: 0 title, 1 play, 2 replay, 3 pause
    GwPad &g = gwPad;
    const unsigned now = g.buttons | g.hits;  // hits: also what was pressed and let go since the last picture
    g.hits = 0;
    if (!g.on && !gPad) return;
    auto b = [&](int i) { return (now >> i & 1) != 0; };
    if (now || g.lt > .15f || g.rt > .15f || fabsf(g.lx) + fabsf(g.ly) + fabsf(g.rx) + fabsf(g.ry) > .3f) gPad = true, gTouch = false;
    if (!gPad) return;  // it lies on the table
    bool want[K_COUNT] = {};
    float gas = 0;
    in.sx = in.sy = 0;
    const bool talks = mode == 1 && (missions.talking() || places.busy() || hero.dead || hero.busted);
    if (mode != 1 || talks) {
      want[K_UP] = b(UP) || g.ly > .5f, want[K_DOWN] = b(DOWN) || g.ly < -.5f, want[K_LEFT] = b(LEFT) || g.lx < -.5f, want[K_RIGHT] = b(RIGHT) || g.lx > .5f;
      if (talks)
        want[K_OLLIE] = b(A) && places.shop < 0, want[K_ACT] = b(A) && places.shop >= 0, want[K_ENTER] = b(B), want[K_PAUSE] = b(START);
      else if (mode == 2)
        want[K_OLLIE] = b(B) || b(START), want[K_REPLAY] = b(A) || b(X) || b(Y);
      else {
        want[K_OK] = b(A) || (mode == 0 && b(START)), want[K_PAUSE] = b(B) || (mode == 3 && b(START)), want[K_METHOD] = b(BACK) && front.page == Front::CHART;
        want[K_LEFT] |= b(LB), want[K_RIGHT] |= b(RB);
        if (front.page == Front::CHART) want[K_ACT] = g.rt > .3f, want[K_Q] = g.lt > .3f, want[K_RESET] = b(X);
      }
      duck = false;
    } else {
      const Vehicle *c = hero.riding() && hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
      const bool board = hero.mode == PM_BOARD, bike = c && c->s().two(), bmx = c && c->s().cls == VC_BICYCLE, heli = c && c->s().heli();
      const bool air = board ? sk8.st == SK_AIR : c && !(c->contact[0] || c->contact[1] || c->contact[2] || c->contact[3]);
      want[K_PAUSE] = b(START), want[K_METHOD] = b(BACK), want[K_CAM] = b(UP), want[K_V] = b(R3);
      in.sx = g.lx;
      if (board) {
        want[K_UP] = g.rt > .3f || g.ly > .6f, want[K_DOWN] = g.lt > .3f || g.ly < -.6f;
        want[K_OLLIE] = b(A), want[K_MANUAL] = b(LB), want[K_INDY] = b(RB);
        if (b(X)) want[g.ly > .5f ? K_HARD : g.ly < -.5f ? K_IMP : g.lx < -.5f ? K_TRE : K_KICK] = true;
        if (b(B)) want[K_HEEL] = true;
        if (b(Y)) want[air ? K_SHOVE : K_ENTER] = true;
        want[K_BOARD] = b(LEFT), want[K_ACT] = b(RIGHT);
      } else if (c) {
        gas = g.rt - g.lt;         // in a helicopter: up and down
        if (heli) in.sy = g.ly;  // and the stick leans it
        want[K_OLLIE] = b(RB) || b(A), want[K_ENTER] = b(Y) && !(bmx && air), want[K_HORN] = b(L3), want[K_MUSIC] = b(LEFT) || (b(RIGHT) && !bmx);
        if (bike) want[K_MANUAL] = b(LB);
        if (bike && (air || b(LB))) {  // the stick turns the bike over, or balances it
          want[K_UP] = g.ly > .4f, want[K_DOWN] = g.ly < -.4f;
          if (air) gas = 0;
        }
        if (bmx)
          want[K_KICK] = b(X), want[K_HEEL] = b(B), want[K_SHOVE] = b(Y) && air;
        else {
          want[K_FIRE] = b(X), want[K_AIM] = !bike && b(LB), want[K_RESET] = b(B);
          if (bike && air) want[K_KICK] = b(X), want[K_HEEL] = b(B), want[K_FIRE] = want[K_RESET] = false;
        }
      } else {
        in.sy = g.ly;
        const bool aims = g.lt > .35f && hero.mode == PM_FOOT;
        want[K_AIM] = aims, want[K_FIRE] = g.rt > .35f;
        want[K_OLLIE] = b(X) || ((aims || hero.mode == PM_CHUTE) && b(A)), want[K_MANUAL] = b(A) && !aims;
        want[isGun(hero.weapon) ? K_RESET : K_HEEL] = b(B);
        want[K_ENTER] = b(Y), want[K_Q] = b(RB), want[K_T] = b(LB), want[K_BOARD] = b(LEFT), want[K_ACT] = b(RIGHT);
        if (b(L3) && !l3) duck = !duck;
        if (hero.mode != PM_FOOT || want[K_MANUAL] || want[K_OLLIE]) duck = false;
        want[K_X] = duck;
      }
      l3 = b(L3);
      if (b(DOWN) && !next) in.wheel -= 1;
      next = b(DOWN);
      if (player.wheelOn) {
        if (const float l = sqrtf(g.rx * g.rx + g.ry * g.ry); l > .55f) player.wheelAt = (int)floorf((atan2f(g.rx, -g.ry) / TAU + 1) * Player::WHEEL_N + .5f) % Player::WHEEL_N;
      } else if (!want[K_T]) {  // slowly in the middle of the stick's way, fast at its end
        const float l = std::min(1.f, sqrtf(g.rx * g.rx + g.ry * g.ry)), k = l * l * 1050 * dt * (1 + .6f * smooth(.9f, 1, l));
        in.mx += g.rx * k, in.my += g.ry * k * .72f;
      }
    }
    in.gas = gas;
    for (int k = 0; k < K_COUNT; k++) {
      if (want[k] && !was[k]) in.hit[k] = in.any = true;
      if (want[k] != was[k]) in.down[k] = want[k];
      was[k] = want[k];
    }
    // what he feels in his hands: crashes and landings in the heavy motor, shots in the light one
    big = std::max(big - dt * 3.2f, mode == 1 ? sat((hero.mode == PM_BOARD ? sk8.shake : player.shake) * 1.5f - .08f) : 0.f);
    small = std::max(small - dt * 7, mode == 1 ? gBuzz : 0.f);
    gBuzz = 0;
    gwRumble(mode == 1 ? big : 0, mode == 1 ? small : 0);
  }
  void none() {
    for (bool &q : was) q = false;
    big = small = 0;
    gwRumble(0, 0);
  }
};
static Gamepad gamepad;
