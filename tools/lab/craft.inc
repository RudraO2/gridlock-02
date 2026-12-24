// Boats and the helicopter: how they look, how they float and fly.
namespace lab {
static const vec3 OPEN_WATER{-860, WATER_Y, 330};
// Puts him at the controls of something that is afloat or in the air.
static int aboard(int kind, vec3 p, float yaw, float speed = 0) {
  player.toFoot({-470, W.ground(-470, 80, 5).y, 80}, yaw);
  for (int q = 0; q < 3; q++) tick();
  const int i = cars.spawn(kind, p, yaw, VM_PARKED);
  own(i);
  player.enter(i);
  player.wire = 0;
  Vehicle &c = cars.v[i];
  c.v = yawDir(yaw) * speed;
  c.mode = VM_SIM;
  if (VEH[kind].heli()) craftOf(c).turn = 1;
  return i;
}
// lab crafts [hour] [name]: every one of them from both ends, from above and with somebody at the controls.
static void crafts(float hour, const char *only) {
  static const char *n[] = {"runabout", "jetski", "launch", "kestrel"};
  for (int kind = VK_RUNABOUT; kind < VK_N; kind++) {
    if (only && strcmp(only, n[kind - VK_RUNABOUT])) continue;
    quiet();
    alone = true;
    gEnv.hour = hour;
    const vec3 at = VEH[kind].heli() ? vec3{-502, CURB + .02f, 948} : OPEN_WATER;
    W.stream(at, {0, 0, 0}, true);
    const int i = aboard(kind, at, .5f);
    play(1.5f);
    gEnv.hour = hour;
    const Vehicle &c = cars.v[i];
    const float L = VEH[kind].half.x * (VEH[kind].heli() ? 3.0f : 1.9f) + 1.2f;
    const vec3 mid = c.p + vec3{0, VEH[kind].cy + .2f, 0};
    int k = 0;
    for (vec3 d : {vec3{.8f, .32f, .75f}, vec3{-.9f, .38f, .55f}, vec3{.05f, .16f, 1}, vec3{-.35f, 1, .2f}}) {
      seen = from(mid + c.dir(norm(d)) * L, mid, .75f);
      shot(fmt("craft_%s_%d", n[kind - VK_RUNABOUT], k++));
    }
  }
}
// lab wakes [hour]: what the ships do to the river, and a boat that jumps over it.
static void wakes(float hour) {
  quiet();
  alone = true;
  gEnv.hour = hour;
  const Ship &q = SHIPS[0];
  const float s = sgn(q.v);
  auto at = [&](float side, float back, float y) { return vec3{q.x + side, WATER_Y + y, q.z(gTime) - s * back}; };
  W.stream(at(-40, 40, 0), {0, 0, 0}, true);
  const int i = aboard(VK_RUNABOUT, at(-110, 42, 0), 0, 21);
  Vehicle &c = cars.v[i];
  play(.5f);
  gEnv.hour = hour;
  seen = from(at(-16, 95, 7), at(2, 0, 1), 1);
  shot("wake_stern", 5);
  seen = from(at(-58, 30, 4), at(0, 18, 1), 1);
  shot("wake_side", 5);
  seen = from(at(-20, 60, 48), at(0, 25, 0), 1);
  shot("wake_above", 5);
  hands(0, 1);
  c.v = c.fwd() * 21;
  float top = 0;
  int n = 0;
  for (int f = 0; f < 540 && !n; f++) {
    game.in.sx = clampf(-wrapPi(c.yaw()) * 1.5f, -.3f, .3f) + 1e-4f;
    play(1 / 60.f);
    const float up = c.p.y - WATER_Y;
    if (!c.contact[0] && up > top) top = up;
    if (!c.contact[0] && up < top - .02f && n == 0) {  // at the top of its flight
      n++;
      seen = from(c.p + vec3{2, 1.6f, -s * 9.f}, c.p + vec3{0, .4f, 0}, .9f);
      shot("wake_jump", 4);
      seen = from(c.p + vec3{-10, 3.2f, 1}, c.p + vec3{4, .5f, 0}, 1);
      shot("wake_jump2", 4);
    }
  }
  hands(0, 0), game.in.sx = 0;
  printf("jumped: %s, %.2f m above the river\n", n ? "yes" : "NO", top);
}
// lab signs [page]: a page of the texture that holds everything written and painted, or all of them.
static void signs(int only) {
  const int N = Atlas::N;
  GLuint f = 0;
  glGenFramebuffers(1, &f);
  std::vector<uint8_t> a((size_t)N * N * 4), b((size_t)N * N * 3);
  for (int k = std::max(0, only); k < 64 && (only < 0 || k == only); k++) {
    glBindFramebuffer(GL_FRAMEBUFFER, f);
    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, R.atlas, 0, k);
    scr.read(0, 0, N, N, GL_RGBA, GL_UNSIGNED_BYTE, a.data());
    if (scr.error()) break;  // there is no such page
    for (size_t i = 0; i < b.size() / 3; i++)
      for (int c = 0; c < 3; c++) b[i * 3 + c] = (uint8_t)lerp(96.f, (float)a[i * 4 + c], a[i * 4 + 3] / 255.f);  // grey where nothing is
    const char *d = getenv("LAB_PICS") ? getenv("LAB_PICS") : "work/lab-pics";
    png((std::string(d) + fmt("/signs_%d.png", k)).c_str(), b, N, N);
    printf("page %d\n", k);
  }
}
struct Sailed {
  float top = 0, plane = 0, turn = 0, bend = 0, lean = 0, coast = 0, air = 0, bumps = 0;  // m/s; seconds to four fifths of that; radius of a full turn, metres, the speed left in it, and how far it leans, degrees; metres it runs on without the engine; longest time clear of the water, seconds; times it hit something
};
// Water that no ship and no wake comes near for the next minute: the East River, where only one ferry goes up and down.
static vec3 emptyWater() {
  const Ship &q = SHIPS[std::size(SHIPS) - 1];
  for (float z = -900; z < 500; z += 50) {
    bool free_ = true;
    for (float t = 0; t < 60 && free_; t += 2) free_ = fabsf(q.z(gTime + t) - z - 200) > 420;
    if (free_) return {q.x + 85, WATER_Y, z};
  }
  return {q.x + 85, WATER_Y, -900};
}
static Sailed sail(int kind, float rain = 0) {
  Sailed o;
  quiet();
  alone = true;
  gEnv.rain = gEnv.wet = rain;
  const vec3 at = emptyWater();
  W.stream(at, {0, 0, 0}, true);
  const int i = aboard(kind, at, PI / 2);
  const Vehicle &c = cars.v[i];
  run(2);
  float air = 0;
  auto watch = [&] {
    air = c.contact[0] ? 0 : air + DT;
    o.air = std::max(o.air, air), o.bumps += c.hitT < DT * .5f;
    return false;
  };
  hands(0, 1);
  std::vector<float> v;
  run(14, [&] { return v.push_back(len(flat(c.v))), watch(); });
  o.top = v.back();
  for (size_t k = 0; k < v.size(); k++)
    if (v[k] > .8f * o.top) {
      o.plane = k * DT;
      break;
    }
  hands(1, 1);
  run(3, watch);
  float yaw0 = c.yaw(), sum = 0, dist = 0, lean = 0;
  int n = 0;
  run(5, [&] {
    sum += fabsf(wrapPi(c.yaw() - yaw0)), yaw0 = c.yaw(), dist += len(flat(c.v)) * DT;
    lean += asinf(clampf(-c.right().y, -1, 1)) / RAD, n++;
    return watch();
  });
  o.turn = dist / std::max(.01f, sum), o.bend = dist / 5, o.lean = lean / n;
  hands(0, 1);
  run(4, watch);
  hands(0, 0);
  run(14, [&] { return o.coast += len(flat(c.v)) * DT, watch() || len(flat(c.v)) < 1.5f; });
  return o;
}
struct Leap {
  float up = 0, t = 0, far = 0, askew = 0, hurt = 0;  // metres its keel clears the water, seconds and metres in the air, degrees it lies over when it is back
};
// Straight across the wake of the ring boat, at full speed.
static Leap leap(int kind) {
  Leap o;
  quiet();
  alone = true;
  const Ship &q = SHIPS[0];
  const float side = -1, back = 34;  // from the middle of the river towards Manhattan
  const vec3 at{q.x + side * 110, WATER_Y, q.z(gTime) - sgn(q.v) * (q.L * .3f + back - 22)};  // she sails on while he gets there
  W.stream(at, {0, 0, 0}, true);
  const int i = aboard(kind, at, side < 0 ? 0 : PI, VEH[kind].vmax * .9f);
  Vehicle &c = cars.v[i];
  float air = 0, hp = c.health;
  vec3 from = c.p;
  // steers for a place behind her stern, square across the arm of the wake
  run(9, [&] {
    const float zAim = q.z(gTime) - sgn(q.v) * (q.L * .3f + back), want = atan2f(zAim - c.p.z, q.x - side * 60 - c.p.x);
    hands(0, 1), game.in.sx = clampf(wrapPi(want - c.yaw()) * 1.5f, -.4f, .4f) + 1e-4f;
    if (c.health < hp - .005f && getenv("LAB_SAY")) printf("  loses %.2f at %.1f %.1f %.1f, hit %.1f, %.2f s ago, %.1f m/s\n", hp - c.health, c.p.x, c.p.y, c.p.z, c.hitV, c.hitT, len(c.v));
    hp = c.health;
    static int nth = 0;
    if (getenv("LAB_TRACE") && ++nth % 5 == 0 && fabsf(c.p.x - q.x) < 40)
      printf("  x %6.1f back %5.1f level %5.2f y %5.2f vy %5.2f pitch %5.1f roll %5.1f wet %.2f speed %.1f\n", c.p.x - q.x, (q.z(gTime) - c.p.z) * sgn(q.v) + q.L * .3f, swellAt(c.p.x, c.p.z), c.p.y - WATER_Y, c.v.y,
             asinf(clampf(c.fwd().y, -1, 1)) / RAD, asinf(clampf(-c.right().y, -1, 1)) / RAD, craftOf(c).wet, len(c.v));
    float gap = 9;
    for (float x : {c.s().axF, c.s().axR}) {
      const vec3 p = c.p + c.fwd() * x;
      gap = std::min(gap, p.y - WATER_Y - swellAt(p.x, p.z));
    }
    if (c.contact[0]) {
      if (air > .25f) o.askew = std::max(o.askew, acosf(clampf(c.up().y, -1, 1)) / RAD);
      air = 0, from = c.p;
    } else
      air += DT, o.up = std::max(o.up, gap);
    if (air > o.t) o.t = air, o.far = len(flat(c.p - from));
    return c.p.x > q.x - 9;  // inside the wake
  });
  hands(0, 0), game.in.sx = 0;
  o.hurt = 1 - c.health;
  if (getenv("LAB_SAY")) printf("ends at %.0f %.0f, %.1f m/s, health %.2f\n", c.p.x, c.p.z, len(c.v), c.health);
  return o;
}
static void boats() {
  for (int k : {VK_RUNABOUT, VK_JETSKI, VK_HARBOR}) {
    const Sailed o = sail(k), r = sail(k, 1);
    const Leap l = leap(k);
    printf("%-14s %4.0f km/h, four fifths of it in %.1f s; full turn: radius %.0f m at %.0f km/h, leans %.0f degrees; runs on for %.0f m; clear of the water %.2f s, in rain %.2f s; hits %.0f\n", VEH[k].name, o.top * KMH, o.plane, o.turn, o.bend * KMH,
           o.lean, o.coast, o.air, r.air, o.bumps + r.bumps);
    printf("               over a ship's wake: %.2f s and %.0f m in the air, %.1f m up, %.0f degrees askew when it lands\n", l.t, l.far, l.up, l.askew);
  }
}
struct Flown {
  float start = 0, climb = 0, top = 0, stop = 0, drift = 0, turn = 0, sway = 0, land = 0, bump = 0, whole = 0;  // land: seconds from 25 metres to the ground; bump: how fast it comes down there; whole: its health after that
  bool out = false;
};
static Flown fly() {
  Flown o;
  quiet();
  alone = true;
  const vec3 at{-502, CURB + .02f, 948};
  W.stream(at, {0, 0, 0}, true);
  const int i = aboard(VK_HELI, at, PI);
  Vehicle &c = cars.v[i];
  craftOf(c).turn = 0;
  hands(0, 0);
  key(K_OLLIE, true);
  o.start = run(12, [&] { return c.p.y > 1.5f; });
  run(3);
  float y0 = c.p.y;
  run(4);
  o.climb = (c.p.y - y0) / 4;
  key(K_OLLIE, false);
  run(3);
  const vec3 p0 = c.p;
  run(10, [&] { return o.sway = std::max(o.sway, acosf(clampf(c.up().y, -1, 1)) / RAD), false; });
  o.drift = len(c.p - p0);
  key(K_UP, true);
  run(14, [&] { return o.top = std::max(o.top, len(flat(c.v))), false; });
  key(K_UP, false);
  const vec3 p1 = c.p;
  run(20, [&] { return len(flat(c.v)) < 1; });
  o.stop = len(flat(c.p - p1));
  key(K_RIGHT, true);
  float yaw = c.yaw(), sum = 0;
  run(1);
  run(3, [&] { return sum += wrapPi(c.yaw() - yaw), yaw = c.yaw(), false; });
  key(K_RIGHT, false);
  o.turn = sum / 3 / RAD;
  // down on the deck of the pier again
  c.p = {at.x, 26, at.z}, c.q = qaxis({0, 1, 0}, 0), c.v = c.w = {0, 0, 0};
  W.stream(at, {0, 0, 0}, true);
  key(K_MANUAL, true);
  float vy = 0;
  o.land = run(14, [&] { return craftOf(c).down > 2 || (vy = c.v.y, false); });
  o.bump = -vy;
  run(1.5f);
  key(K_MANUAL, false);
  o.whole = c.health;
  key(K_ENTER, true), run(.1f), key(K_ENTER, false);
  run(2);
  o.out = hero.mode == PM_FOOT && hero.hp > .99f;
  return o;
}
// Out of it at sixty metres.
static bool leapOut() {
  quiet();
  alone = true;
  const vec3 at{-502, 60, 948};
  W.stream(at, {0, 0, 0}, true);
  const int i = aboard(VK_HELI, at, PI);
  run(1);
  key(K_ENTER, true), run(.1f), key(K_ENTER, false);
  run(.5f);
  return hero.veh != i && hero.p.y > 40 && !hero.riding();
}
// Out of the helicopter 330 metres above the park, down with the parachute, and once without.
struct Fallen {
  bool flies = false, opens = false, stands = false, dead = false;
  float fall = 0, jerk = 0, sink = 0, speed = 0, dive = 0, brake = 0, turn = 0, land = 0;  // m/s after five seconds; seconds until it carries him; m/s down and ahead, hands off; down with W, ahead with S; degrees a second; m/s down when he touches
};
static bool outOf(vec3 at) {
  quiet();
  alone = true;
  W.stream(at, {0, 0, 0}, true);
  aboard(VK_HELI, at, PI / 2);
  run(.5f);
  key(K_ENTER, true), run(.1f), key(K_ENTER, false);
  run(.2f);
  return hero.mode == PM_CHUTE;
}
static Fallen parachute() {
  Fallen o;
  const vec3 at{500, 330, -1000};
  if (!(o.flies = outOf(at))) return o;
  run(5);
  o.fall = -hero.v.y;
  key(K_OLLIE, true), run(.1f), key(K_OLLIE, false);
  o.jerk = run(4, [] { return -hero.v.y < 7; });
  o.opens = player.wing.open > .9f;
  auto over = [](float sec, float *down, float *ahead) {
    float d = 0, a = 0;
    int n = 0;
    run(2);
    run(sec, [&] { return d -= hero.v.y, a += len(flat(hero.v)), n++, false; });
    if (down) *down = d / n;
    if (ahead) *ahead = a / n;
  };
  over(2, &o.sink, &o.speed);
  key(K_UP, true), over(2, &o.dive, nullptr), key(K_UP, false);
  key(K_DOWN, true), over(1, nullptr, &o.brake), key(K_DOWN, false);
  key(K_RIGHT, true);
  run(1);
  float yaw = hero.yaw, sum = 0;
  run(2, [&] { return sum += wrapPi(hero.yaw - yaw), yaw = hero.yaw, false; });
  key(K_RIGHT, false);
  o.turn = sum / 2 / RAD;
  float vy = 0;
  run(90, [&] {
    key(K_DOWN, Player::above(hero.p) < 5);  // brakes just before the ground
    if (hero.mode == PM_CHUTE) vy = -hero.v.y;
    return hero.mode != PM_CHUTE;
  });
  key(K_DOWN, false);
  o.land = vy;
  run(3);
  o.stands = hero.mode == PM_FOOT && hero.hp > .99f && player.wing.open == 0;
  if (getenv("LAB_SAY")) printf("mode %d, health %.2f at %.1f %.1f %.1f, wing %.2f fold %.2f\n", (int)hero.mode, hero.hp, hero.p.x, hero.p.y, hero.p.z, player.wing.open, player.wing.fold);
  outOf({500, 120, -1000});
  run(14, [] { return hero.dead; });
  o.dead = hero.dead;
  return o;
}
// lab crafthands: the boat, the helicopter and the parachute played with fingers and with a gamepad.
static void craftHands() {
  const float W = ink.W, H = 720;
  auto tap = [&](float x, float y) { touch.down(9, x, y, 1), play(.1f), touch.up(9, 1); };
  quiet();
  alone = true;
  gTouch = touch.on = true;
  ::W.stream(OPEN_WATER, {0, 0, 0}, true);
  int i = aboard(VK_RUNABOUT, OPEN_WATER, PI / 2);
  play(.5f);
  touch.used = 0;
  touch.down(1, W - 108, H - 132, 1), touch.down(2, 220, 540, 1), touch.move(2, 262, 540, 1);
  play(4);
  shot("touch_boat", 2);
  printf("fingers: the boat makes %.0f km/h and turns %.0f degrees a second\n", len(cars.v[i].v) * KMH, -cars.v[i].w.y / RAD);
  touch.up(1, 1), touch.up(2, 1);
  const vec3 up{505, 90, -1000};
  ::W.stream(up, {0, 0, 0}, true);
  i = aboard(VK_HELI, up, 0);
  play(.5f);
  float y0 = cars.v[i].p.y;
  touch.used = 0;
  touch.down(1, W - 108, H - 176, 1), touch.down(2, 220, 540, 1), touch.move(2, 220, 460, 1);
  play(4);
  shot("touch_heli", 2);
  printf("the helicopter climbs %.0f m in 4 s and flies %.0f km/h\n", cars.v[i].p.y - y0, len(flat(cars.v[i].v)) * KMH);
  touch.up(1, 1), touch.up(2, 1);
  play(1);
  tap(W - 372, H - 84);
  play(.9f);
  shot("touch_fall", 2);
  printf("OUT: mode %d (%d is falling)\n", (int)hero.mode, (int)PM_CHUTE);
  tap(W - 118, H - 140);
  play(2);
  touch.down(2, 220, 540, 1), touch.move(2, 300, 540, 1);
  float yaw = hero.yaw;
  play(1);
  shot("touch_glide", 2);
  printf("OPEN: the wing is at %.2f, the stick turns it by %.0f degrees in a second\n", player.wing.open, wrapPi(hero.yaw - yaw) / RAD);
  touch.up(2, 1);
  touch.none(), touch.on = gTouch = false;
  // the same with a gamepad
  gwPad = GwPad(), gwPad.on = true, gPad = true;
  auto wait = [&](float t) {
    for (int k = (int)lroundf(t * 60); k-- > 0;) gamepad.frame(game.in, 1 / 60.f, game.mode), play(1 / 60.f);
  };
  auto press = [&](int b) { gwPad.buttons |= 1u << b, gwPad.hits |= 1u << b, wait(.1f), gwPad.buttons &= ~(1u << b); };
  i = aboard(VK_HELI, up, 0);
  wait(.5f);
  y0 = cars.v[i].p.y;
  gwPad.rt = 1, gwPad.ly = .9f;
  wait(4);
  shot("pad_heli", 2);
  printf("gamepad: climbs %.0f m in 4 s and flies %.0f km/h", cars.v[i].p.y - y0, len(flat(cars.v[i].v)) * KMH);
  gwPad.rt = 0, gwPad.ly = 0, gwPad.lt = 1;
  y0 = cars.v[i].p.y;
  wait(2);
  printf(", sinks %.0f m in 2 s with the other trigger", y0 - cars.v[i].p.y);
  gwPad.lt = 0;
  press(Gamepad::Y);
  wait(1.2f);
  const bool falls = hero.mode == PM_CHUTE;
  press(Gamepad::A);
  wait(2);
  shot("pad_glide", 2);
  printf("; Y: %s, A: the wing is at %.2f\n", falls ? "he jumps" : "NOTHING", player.wing.open);
  gwPad = GwPad(), gPad = false;
}
// lab jump [hour]: the same over the middle of the city, in pictures.
static void jumpShow(float hour) {
  quiet();
  alone = false;
  gEnv.hour = hour;
  const vec3 at{430, 330, 520};
  W.stream(at, {0, 0, 0}, true);
  const int i = aboard(VK_HELI, at, -PI / 2);
  own(i);
  play(1.5f);
  gEnv.hour = hour;
  shot("jump_0_helicopter", 4);
  key(K_ENTER, true), play(.1f), key(K_ENTER, false);
  play(2.2f);
  shot("jump_1_falling", 4);
  const vec3 f = yawDir(hero.yaw), rt{-f.z, 0, f.x};
  seen = from(hero.p + f * 2.4f + rt * 1.4f + vec3{0, .2f, 0}, hero.p + vec3{0, 1.0f, 0}, .9f);
  shot("jump_2_face", 3);
  play(1.2f);
  key(K_OLLIE, true), play(.1f), key(K_OLLIE, false);
  play(.42f);
  shot("jump_3_opens", 4);
  play(2.5f);
  shot("jump_4_glides", 4);
  key(K_RIGHT, true), play(1.6f);
  shot("jump_5_turns", 4);
  key(K_RIGHT, false);
  for (int k = 0; k < 2; k++) {
    const vec3 g = yawDir(hero.yaw), r{-g.z, 0, g.x}, m = hero.p + vec3{0, 4, 0};
    seen = k ? from(hero.p + g * 3.4f + r * 1.2f + vec3{0, 1.6f, 0}, hero.p + vec3{0, 1.5f, 0}, .9f) : from(m + g * 7 + r * 9.f + vec3{0, -1, 0}, m, 1);
    shot(k ? "jump_7_close" : "jump_6_wing", 3);
  }
  for (int n = 0; n < 60 * 90 && hero.mode == PM_CHUTE; n++) {
    key(K_DOWN, Player::above(hero.p) < 5);
    play(1 / 60.f);
    if (Player::above(hero.p) < 7 && Player::above(hero.p) > 6.8f) shot("jump_8_ground", 3);
  }
  key(K_DOWN, false);
  play(.5f);
  shot("jump_9_down", 3);
}
static void flight() {
  const Flown o = fly();
  printf("off the ground after %.1f s, climbs %.1f m/s, %.0f km/h, stops within %.0f m, turns %.0f degrees a second; hands off for ten seconds: %.1f m away, %.1f degrees askew at most\n", o.start, o.climb, o.top * KMH, o.stop, o.turn, o.drift, o.sway);
  printf("from 25 m down in %.1f s, touches at %.1f m/s, health %.2f; he gets out: %s; out of it at 60 m: %s\n", o.land, o.bump, o.whole, o.out ? "yes" : "NO", leapOut() ? "yes" : "NO");
  const Fallen f = parachute();
  printf("he falls: %s, %.0f m/s after 5 s; it opens: %s, carries him after %.1f s, sinks %.1f and flies %.1f m/s, W: down %.1f, S: ahead %.1f, turns %.0f degrees a second; touches at %.1f m/s, stands: %s; without it: %s\n", f.flies ? "yes" : "NO", f.fall,
         f.opens ? "yes" : "NO", f.jerk, f.sink, f.speed, f.dive, f.brake, f.turn, f.land, f.stands ? "yes" : "NO", f.dead ? "dead" : "ALIVE");
}
// From the dock into a boat and away, overboard, back in out of the water, and with the police behind him: all of it by the keys a player has.
struct Voyage {
  bool offered = false, taken = false, dock = false, away = false, swims = false, again = false, caught = false;
  float hp = 0, came = 99, close = 1e9f, stop = 99, fired = 0;  // came: seconds until the first launch is there, close: the nearest it gets, stop: seconds it takes them once he lies still
  std::string where;
};
static bool press(Key k, float sec, const std::function<bool()> &done) {
  int mode = -1;
  key(k, true), run(.1f), key(k, false);
  return run(sec, [&] {
           if (getenv("LAB_SAY") && hero.mode != mode) printf("  mode %d at %.1f %.1f %.1f, %.1f m/s\n", mode = (int)hero.mode, hero.p.x, hero.p.y, hero.p.z, len(hero.v));
           return done();
         }) < sec;
}
static int boatNear() {
  const int i = player.nearVeh;
  return i >= 0 && cars.v[i].s().boat() ? i : -1;
}
static Voyage voyage() {
  Voyage o;
  quiet();
  alone = false;
  W.stream({-494, 0, Kit::DOCK_W}, {0, 0, 0}, true);
  player.toFoot({-498.8f, WATER_Y + .5f, Kit::DOCK_W + .5f}, PI / 2);
  play(2);
  o.where = fmt("he stands at %.1f %.2f %.1f", hero.p.x, hero.p.y, hero.p.z);
  int i = boatNear();
  if (!(o.offered = i >= 0)) return o;
  o.taken = press(K_ENTER, 5, [&] { return hero.veh == i && hero.riding(); });
  run(1);
  o.dock = press(K_ENTER, 4, [] { return hero.mode == PM_FOOT; }) && hero.p.y > WATER_Y + .3f;
  o.where += fmt(", gets out at %.1f %.2f %.1f", hero.p.x, hero.p.y, hero.p.z);
  run(1);
  if ((i = boatNear()) < 0 || !press(K_ENTER, 5, [&] { return hero.veh == i && hero.riding(); })) return o;
  const Vehicle &c = cars.v[i];
  hands(0, 1);
  float t = 0;
  run(11, [&] { return t += DT, game.in.sx = t < 1 ? 0 : clampf(wrapPi(PI - c.yaw()) * 1.5f, -1, 1) + 1e-4f, false; });  // off the dock, then west
  hands(0, 0), game.in.sx = 0;
  o.away = hero.p.x < -600 && c.health > .99f, o.hp = hero.hp;
  o.where += fmt(", sails to %.0f %.1f %.0f", hero.p.x, hero.p.y, hero.p.z);
  run(20, [&] { return len(c.v) < 3; });
  o.swims = press(K_ENTER, 3, [] { return hero.mode == PM_SWIM; });
  run(1.5f);
  o.again = o.swims && boatNear() == i && press(K_ENTER, 5, [&] { return hero.veh == i && hero.riding(); });
  if (!o.again) o.where += fmt("; then mode %d at %.1f %.1f %.1f, the boat %.1f m off making %.1f m/s, near %d of %d", (int)hero.mode, hero.p.x, hero.p.y, hero.p.z, len(c.p - hero.p), len(c.v), boatNear(), i);
  // three stars, in the middle of the river
  gEnv.hour = 21;
  hero.heat = 2.6f, police.last = hero.p, police.unseen = 0;
  hands(0, 1);
  auto launch = [] {
    const Vehicle *b = nullptr;
    for (auto &u : police.u)
      if (u.on && u.law && cars.v[u.car].on && cars.v[u.car].s().boat() && (!b || len(cars.v[u.car].p - hero.p) < len(b->p - hero.p))) b = &cars.v[u.car];
    return b;
  };
  t = 0;
  bool north = true;
  auto watch = [&](bool still) {
    t += DT;
    hero.hp = std::max(hero.hp, .8f), hero.heat = std::max(hero.heat, 2.6f);
    if (hero.veh >= 0) cars.v[hero.veh].health = std::max(cars.v[hero.veh].health, .8f);
    if (hero.p.z < -900 || hero.p.z > 900) north = hero.p.z > 0;  // up and down the middle of the river
    if (!still) game.in.sx = clampf(wrapPi(atan2f(north ? -300.f : 300.f, -960 - hero.p.x) - c.yaw()) * 1.5f, -1, 1) + 1e-4f;
    if (const Vehicle *b = launch(); b && len(b->p - hero.p) < 60) o.came = std::min(o.came, t), o.close = std::min(o.close, len(b->p - hero.p));
    return still && hero.busted;
  };
  run(45, [&] { return watch(false); });
  hands(0, 0), game.in.sx = 0;
  o.stop = run(30, [&] { return watch(true); });
  o.caught = hero.busted;
  if (getenv("LAB_SAY")) {
    const Vehicle *b = launch();
    printf("mode %d, %s, at %.0f %.1f %.0f, %.1f m/s, %d stars, unseen %.1f; launch %s, %.1f m away, %.1f m/s\n", (int)hero.mode, hero.dead ? "dead" : "alive", hero.p.x, hero.p.y, hero.p.z, len(hero.v), hero.stars(), police.unseen,
           b ? "there" : "gone", b ? len(b->p - hero.p) : 0.f, b ? len(b->v) : 0.f);
    for (auto &u : police.u)
      if (u.on && cars.v[u.car].s().boat()) printf("  unit: task %d, t %.1f, hold %.2f, rank %d, still %.1f\n", u.task, u.t, u.hold, u.rank, u.still);
  }
  return o;
}
// lab riverlaw [hour]: three stars on the river, as the player sees it, and the launch from close by.
static void riverLaw(float hour) {
  quiet();
  dummy = -2;
  alone = false;
  gEnv.hour = hour;
  const vec3 at = emptyWater();
  W.stream(at, {0, 0, 0}, true);
  aboard(VK_RUNABOUT, at, PI / 2, 15);
  play(.3f);
  hero.heat = 2.6f, police.last = hero.p, police.unseen = 0;
  int n = 0;
  float after = 0;
  for (int f = 0; f < 60 * 60 && n < 5; f++) {
    hands(0, 1), game.in.sx = .25f * sinf(f / 60.f * .7f) + 1e-4f;
    hero.hp = 1, hero.heat = std::max(hero.heat, 2.6f), gEnv.hour = hour;
    play(1 / 60.f);
    after -= 1 / 60.f;
    const Vehicle *b = nullptr;
    for (auto &u : police.u)
      if (u.on && u.law && cars.v[u.car].on && cars.v[u.car].s().boat() && (!b || len(cars.v[u.car].p - hero.p) < len(b->p - hero.p))) b = &cars.v[u.car];
    if (!b || after > 0 || len(b->p - hero.p) > 32) continue;
    printf("after %.1f s: launch %.0f m away, %.0f km/h, he makes %.0f km/h\n", f / 60.f, len(b->p - hero.p), len(b->v) * KMH, len(hero.v) * KMH);
    shot(fmt("river_%d", n), 3);
    if (n == 1 || n == 3) {
      const vec3 d = norm(flat(hero.p - b->p));
      seen = from(b->p + d * 9.f + vec3{-d.z, 0, d.x} * 5.f + vec3{0, 2.6f, 0}, b->p + vec3{0, 1.2f, 0}, .9f);
      shot(fmt("river_%d_close", n), 3);
    }
    n++, after = 3;
  }
  hands(0, 0), game.in.sx = 0;
}
static void voyageShow() {
  const Voyage o = voyage();
  printf("%s\na boat is offered: %s, taken: %s, back on the dock: %s, away: %s, health %.2f, overboard: %s, in again: %s; a launch comes after %.1f s, gets within %.0f m, has him %s after %.1f s\n", o.where.c_str(), o.offered ? "yes" : "NO",
         o.taken ? "yes" : "NO", o.dock ? "yes" : "NO", o.away ? "yes" : "NO", o.hp, o.swims ? "yes" : "NO", o.again ? "yes" : "NO", o.came, o.close, o.caught ? "" : "NOT", o.stop);
}
}  // namespace lab
