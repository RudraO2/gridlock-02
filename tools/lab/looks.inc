// Scenes to be looked at: played by script and drawn with screen.inc.
namespace lab {
static int steps = 0;  // pictures the game has shown so far, sixty a second
static void passHud(float dt) {  // what is written on the screen goes by as well, though nothing is drawn
  if (!gDash.big.empty() && (gDash.bigT += dt) > gDash.big.front().dur) gDash.big.pop_front(), gDash.bigT = 0;
  if (!gDash.line.empty() && (gDash.lineT += dt) > gDash.line.front().dur) gDash.line.pop_front(), gDash.lineT = 0;
  gDash.tipT -= dt;
}
static void play(float sec) {  // like run(), but with the camera, the menus and the streaming of a real game
  for (int n = (int)lroundf(sec * 60); n-- > 0; steps++) {
    passHud(1 / 60.f);
    seen = game.advance(1 / 60.f, true);
    clean();
  }
}
static View from(vec3 eye, vec3 at, float fov = .8f) {
  View v;
  v.eye = eye, v.at = at, v.fov = fov;
  return v;
}
// A place to look at something from: L metres away where nothing and nobody stands in between, with the light behind the camera if there is a choice. up: how steep
// it looks down; it goes higher only if it must. False: there is none.
static bool vantage(vec3 at, float L, vec3 &eye, float up = .30f, float yaw = -9) {
  float best = -9;
  for (float steep : {up, up + .35f, up + .9f, up + 2.2f}) {
    for (int i = 0; i < 24; i++) {
      const float a = i * TAU / 24;
      const vec3 d = norm(yawDir(a) + vec3{0, steep, 0}), side = norm(cross(d, {0, 1, 0}));
      float room = 1;
      for (int k = 0; k < 5 && room > .97f; k++) {  // a cone, so that the picture is free as well and not only its middle
        const vec3 e = at + d * L + side * ((k == 1 ? .16f : k == 2 ? -.16f : 0) * L) + vec3{0, (k == 3 ? .10f : k == 4 ? -.07f : 0) * L, 0}, r = norm(e - at);
        const float l = len(e - at);
        room = std::min(room, std::min(W.sight(at, r, l + .3f, true), carsRay(at, r, l + .3f)) / l);
      }
      if (room < .97f) continue;
      const vec3 e = at + d * L;
      for (const auto &n : life.npc)
        if (n.on)
          if (const vec3 h = n.p + vec3{0, clampf(e.y - n.p.y, .2f, 1.7f), 0}; len(h - e) < 1.2f || (len(h - at) > .7f && len(cross(h - at, d)) < .45f && dot(h - at, d) > 0 && dot(h - at, d) < L)) room = 0;
      if (room < .97f) continue;
      const float score = 1 - 2 * (steep - up) + .5f * dot(norm(flat(d)), norm(flat(R.sun))) + (yaw > -8 ? .8f * cosf(a - yaw) : 0);
      if (score > best) best = score, eye = e;
    }
    if (best > -9) return true;
  }
  return false;
}
// The world alone, without anything of the interface.
static void bare(const std::string &name, int warm = 2) {
  if (!scr.w) return;
  R.scale = 1, R.budget = 1e9f, game.plain = true;
  for (int k = 0; k < warm; k++) game.draw(seen, 1 / 60.f, scr.fb, scr.w, scr.h, 1);
  game.plain = false;
  grab(name);
}
// A car after a crash at several speeds: as the player sees it, and the dented side from close by.
static void wreck(int kind, float only) {
  for (float kmh : {45.f, 80.f, 130.f}) {
    if (only > 0) kmh = only;
    quiet();
    alone = true;
    const vec3 at{796, 0, 640};
    const int i = seat(kind, at, -PI / 2, kmh / KMH);
    Vehicle &c = cars.v[i];
    c.p.y = W.ground(at.x, at.z, 5).y + .1f;
    const int wall = block(c.p + vec3{0, 0, -(6 + kmh / KMH * .3f)}, 0, 6, .5f, 3);
    hands(0, 0);
    play(1.5f);
    unblock(wall);
    hands(0, 1);
    play(.7f);
    shot(fmt("wreck%d_%.0f", kind, kmh));
    const vec3 f = c.fwd(), r = c.right();
    seen = from(c.p + f * 4.4f + r * 2.2f + vec3{0, 1.3f, 0}, c.p + vec3{0, .5f, 0});
    shot(fmt("wreck%d_%.0f_near", kind, kmh));
    seen = from(c.p + f * 3.1f + r * .9f + vec3{0, 1.7f, 0}, c.p + f * 1.3f + vec3{0, .75f, 0});
    shot(fmt("wreck%d_%.0f_hood", kind, kmh), 1);
    hands(0, 0);
    if (only > 0) break;
  }
}
// lab first: a new game as somebody meets it who presses PLAY, looks about, answers the call, walks to the man on the corner and does as he is told.
static void walkTo(vec3 p, float R, float most, bool sprint = false) {
  float t = 0;
  while (len(flat(p - hero.p)) > R && t < most) {
    const vec3 d = p - hero.p;
    mcam.yaw = atan2f(d.z, d.x);
    key(K_UP, true);
    key(K_MANUAL, sprint);
    play(1 / 60.f);
    t += 1 / 60.f;
  }
  key(K_UP, false);
  key(K_MANUAL, false);
}
static void first() {
  alone = false;
  game.in = Input();
  front.title = true;
  front.go(Front::HOME);
  game.mode = Game::TITLE;
  play(2.5f);
  shot("first_00_title");
  key(K_OK, true);
  play(.05f);
  key(K_OK, false);
  int n = 1;
  auto look = [&](float sec, const char *what) {
    play(sec);
    shot(fmt("first_%02d_%s", n++, what));
    printf("  %s: mode %d, job %d.%d, \"%s\"%s%s\n", what, (int)hero.mode, missions.cur, missions.st, gDash.task.c_str(), gDash.line.empty() ? "" : ", says: ", gDash.line.empty() ? "" : gDash.line.front().text.c_str());
    gDash.lineT += sec;  // the lines run on while nobody draws them
    if (!gDash.line.empty() && gDash.lineT > gDash.line.front().dur) gDash.line.pop_front(), gDash.lineT = 0;
  };
  look(1, "start");
  look(3, "the_phone");
  look(6, "stands");
  walkTo({-58, 0, 8}, 2, 60);
  look(1, "on_his_way");
  walkTo({-77, 0, 9}, 2, 60);
  walkTo(DEF[1].at + yawDir(DEF[1].yaw) * 1.5f, .8f, 60);
  look(1, "murray");
  for (int i = 0; i < 4; i++) look(3.5f, "talks");
  look(2, "the_job");
  for (const vec3 p : {vec3{-90, 0, 40}, vec3{-96, 0, 72}, vec3{-96, 0, 108}, vec3{-150, 0, 143}, vec3{-184, 0, 140}}) walkTo(p, 3, 60, true);
  look(1, "the_lot");
}
static void menus() {
  quiet();
  alone = false;
  player.toFoot({500, W.ground(500, 250, 5).y, 250}, -PI / 2);
  play(1);
  shot("street");
  gWatch.on = true;  // the line that says what a picture costs
  for (int i = 0; i < 8; i++) game.frame(1 / 60.f, scr.fb, scr.w, scr.h, 1);
  grab("times");
  gWatch.on = false;
  game.mode = Game::PAUSE;
  for (auto p : {Front::HOME, Front::KEYS, Front::OPTIONS, Front::STATS}) {
    front.page = p;
    front.pageT = 0;
    front.title = false;
    play(1);
    shot(fmt("menu_%d", (int)p), 1);
  }
  game.mode = Game::PLAY;
}
}  // namespace lab

// ---- weapons ------------------------------------------------------------------------
namespace lab {
static void aimAtPoint(vec3 p) {  // turns the view until its middle rests on p, as a hand on the mouse would
  const vec3 d = norm(p - player.camEye);
  mcam.yaw = atan2f(d.z, d.x);
  mcam.pitch = -asinf(clampf(d.y, -1, 1)) + (mcam.pitch + asinf(clampf(player.camDir.y, -1, 1)));
  mcam.freeT = 1;
}
static void arm(int w, int n = 999) {
  hero.has[w] = true;
  hero.ammo[w] = std::min(std::max(1, ARMS[w].cap), n);
  hero.clip[w] = std::min(ARMS[w].mag, hero.ammo[w]);
  player.choose(w);
}
static void stage(vec3 at, float yaw) {
  quiet();
  alone = true;
  player.toFoot({at.x, W.ground(at.x, at.z, 5).y, at.z}, yaw);
  player.board = false;
  mcam.init = false;
  play(.6f);
}
// Every weapon in his hands: carried, aimed, and halfway through loading, all from the side.
static void guns(int from, int to) {
  const vec3 at{796, 0, 640};
  for (int w = from; w < to; w++) {
    stage(at, -PI / 2);
    if (w == WP_DECK) player.board = true;
    arm(w);
    play(.7f);
    auto side = [&](const char *what, float back = .25f) {
      const vec3 f = yawDir(hero.yaw), r = cross(f, vec3{0, 1, 0});
      const View keep = seen;
      seen = lab::from(hero.p + f * 1.25f + r * 1.5f + vec3{0, 1.5f, 0}, hero.p + f * back + vec3{0, 1.18f, 0}, .82f);
      shot(fmt("gun%02d_%s", w, what), 2);
      seen = keep;
    };
    side("carry", 0);
    if (deadly(w)) {
      key(K_AIM, true);
      if (ARMS[w].kind == WK_THROW) key(K_FIRE, true);
      play(.6f);
      aimAtPoint(hero.p + vec3{0, 1.4f, -20});
      play(.5f);
      side("aim");
      if (ARMS[w].mag) {
        hero.clip[w] = 0;
        player.fireT = 0;
        player.load();
        play(ARMS[w].reload * (w == WP_SHOTGUN ? 1.6f : .5f));
        side("load");
      } else {
        key(K_FIRE, false);
        play(.09f);
        side("throw");
      }
    } else {
      key(K_FIRE, true);
      play(player.clipHit > 0 ? .20f : .18f);
      side("swing");
    }
    key(K_FIRE, false), key(K_AIM, false);
  }
}
}  // namespace lab
namespace lab {
// The interface of weapons: the circle, the counter, cross hairs, telescope, the arc of a throw, hits given and taken.
static void hudParts() {
  const vec3 at{796, 0, 640};
  stage(at, -PI / 2);
  for (int w = 1; w < WP_N; w++) arm(w, 60);
  player.board = true;
  hero.cash = 5210;
  player.choose(WP_RIFLE);
  play(.5f);
  key(K_T, true);
  play(.5f);
  game.in.mx = 80, game.in.my = 60;
  play(.3f);
  shot("hud_wheel");
  key(K_T, false);
  play(.2f);
  places.shop = 0, places.sel = 7;
  player.toFoot({-76.6f, W.ground(-76.6f, 41.6f, 3).y, 41.6f}, PI);
  play(.8f);
  shot("hud_counter");
  places.shop = -1;
  stage(at, -PI / 2);
  arm(WP_SMG);
  key(K_AIM, true);
  play(.7f);
  const vec3 f = yawDir(hero.yaw);
  const int k = life.eject(hero.p + f * 9.f + cross(f, vec3{0, 1, 0}) * .4f, PI / 2, player.look);
  play(.1f);
  aimAtPoint(hero.p + f * 9.f + cross(f, vec3{0, 1, 0}) * .4f + vec3{0, 1.3f, 0});
  play(.2f);
  aimAtPoint(hero.p + f * 9.f + cross(f, vec3{0, 1, 0}) * .4f + vec3{0, 1.3f, 0});
  key(K_FIRE, true);
  play(.12f);
  const vec3 e = hero.p + vec3{8, 1, 3};
  hero.hurt(.1f, &e);
  play(.05f);
  shot("hud_smg");
  (void)k;
  key(K_FIRE, false);
  arm(WP_GRENADE);
  play(.5f);
  key(K_FIRE, true);
  play(.6f);
  mcam.pitch = .02f;
  play(.1f);
  shot("hud_arc");
  key(K_FIRE, false);
  play(.9f);
  arm(WP_SNIPER);
  play(.8f);
  aimAtPoint({hero.p.x + 3, 4, hero.p.z - 160});
  play(.3f);
  shot("hud_scope");
  key(K_AIM, false);
}
// What explodes and burns, moment by moment.
static void blasts() {
  const vec3 at{796, 0, 640};
  stage(at, -PI / 2);
  const int c = cars.spawn(VK_SEDAN, {at.x + 1, .1f, at.z - 15}, .4f, VM_PARKED);
  own(c);
  arsenal.toss(WP_GRENADE, {at.x, 1.5f, at.z - 8}, {0, 1, -3}, 0);
  auto wait = [&](float s, const char *n) {
    play(s);
    const View keep = seen;
    seen = from({at.x - 4, 2.2f, at.z + 2}, {at.x + .5f, 1.2f, at.z - 12}, .95f);
    shot(n, 2);
    seen = keep;
  };
  wait(Arsenal::FUSE + .05f, "blast_1");
  wait(.25f, "blast_2");
  wait(1.2f, "blast_3");
  arsenal.toss(WP_MOLOTOV, {at.x, 1.8f, at.z - 2}, {0, 3, -9}, 0);
  wait(.9f, "fire_1");
  wait(1.5f, "fire_2");
  gEnv.hour = 22;
  wait(1, "fire_3");
  arsenal.launch({at.x + 5, 1.5f, at.z + 6}, norm(vec3{-.35f, 0, -1}), 0);
  wait(.28f, "rocket_1");
}
}  // namespace lab
namespace lab {
static void probe() {
  stage({796, 0, 640}, -PI / 2);
  arm(WP_SMG);
  key(K_AIM, true);
  play(.7f);
  ui.begin(scr.w, scr.h);
  player.sight(seen);
  printf("aimW %.2f mode %d scope %.2f wheel %d charge %.2f vertices %zu aimAt %.1f %.1f %.1f eye %.1f %.1f %.1f gap %.4f\n", player.aimW, (int)hero.mode, player.scope, player.wheelOn, player.charge, ui.vb.size(), player.aimAt.x, player.aimAt.y, player.aimAt.z, seen.eye.x, seen.eye.y, seen.eye.z, player.gap);
  printf("ui program %u W %.0f H %.0f\n", R.ui.id, ui.W, ui.H);
}
}  // namespace lab
namespace lab {
// Shooting from a car to both sides and forward, from a motorcycle and from the board.
static void ride() {
  const vec3 at{796, 0, 640};
  auto go = [&](int kind, const char *what, float turn, int w) {
    quiet();
    alone = true;
    const int i = seat(kind, at, -PI / 2, 9);
    player.board = false;
    Vehicle &c = cars.v[i];
    for (int q = 0; q < WP_N; q++) hero.has[q] = false, hero.ammo[q] = 0;
    arm(w);
    mcam.init = false;
    hands(0, .5f);
    play(.5f);
    key(K_AIM, true);
    play(.2f);
    for (int n = 0; n < 40; n++) {
      mcam.yaw = c.yaw() + turn;
      mcam.pitch = .10f;
      mcam.freeT = 1;
      play(1 / 60.f);
    }
    key(K_FIRE, true);
    play(.12f);
    shot(fmt("ride_%s", what), 2);
    const View keep = seen;
    const vec3 r = c.right() * (turn > .3f ? 1.f : -1.f);
    seen = from(c.p + c.fwd() * 2.6f + r * 2.7f + vec3{0, 1.6f, 0}, c.p + vec3{0, 1, 0}, .8f);
    shot(fmt("ride_%s_near", what), 2);
    seen = keep;
    key(K_FIRE, false), key(K_AIM, false), hands(0, 0);
    printf("%s: %d rounds left, pane %s\n", what, hero.clip[w], c.broken >> (turn > .3f ? VP_GLASS_RT : VP_GLASS_L) & 1 ? "broken" : "whole");
  };
  go(VK_SEDAN, "left", -1.2f, WP_SMG);
  go(VK_SEDAN, "right", 1.3f, WP_PISTOL);
  go(VK_SEDAN, "front", 0, WP_SMG);
  go(VK_SPORTBIKE, "bike", -.8f, WP_SMG);
}
}  // namespace lab
namespace lab {
// The police at four and five stars, seen as the player sees them and from the side.
static void siege() {
  quiet();
  alone = false;
  dummy = -2;
  const vec3 at{796, 0, 640};
  player.toFoot({at.x, W.ground(at.x, at.z, 5).y, at.z}, -PI / 2);
  player.board = false;
  mcam.init = false;
  play(1);
  arm(WP_RIFLE);
  police.raise(4.6f, 5);
  int n = 0;
  float gasSeen = 0;
  for (float t = 0; t < 60 && n < 5; t += .25f) {
    hero.hp = 1, hero.heat = 4.8f;
    int b = -1, near_ = 0;
    float bd = 40;
    for (int k = 0; k < LAW_N; k++)
      if (police.a[k].on && !police.a[k].out)
        if (const float d = len(police.a[k].p - hero.p); d < bd) bd = d, b = k, near_++;
    key(K_AIM, b >= 0);
    if (b >= 0) aimAtPoint(police.a[b].p + vec3{0, 1.2f, 0});
    play(.25f);
    if (hero.dead || hero.busted) break;
    if (near_ >= 3 && bd < 22 && fmodf(t, 3) < .25f) {
      shot(fmt("siege_%d", n), 2);
      const View keep = seen;
      const Actor &q = police.a[b];
      const vec3 f = yawDir(q.yaw);
      seen = from(q.p + f * 3.4f + cross(f, vec3{0, 1, 0}) * 1.6f + vec3{0, 1.6f, 0}, q.p + vec3{0, 1.1f, 0}, .85f);
      shot(fmt("siege_%d_near", n), 2);
      seen = keep;
      n++;
    }
    gasSeen += !arsenal.clouds.empty() * .25f;
    if (gasSeen > 3 && gasSeen < 3.3f) {
      const View keep = seen;
      seen = from(hero.p + vec3{-9, 4, 9}, hero.p + vec3{0, 1, 0}, .9f);
      shot("siege_gas", 2);
      seen = keep;
      shot("siege_gas_eye", 2);
    }
  }
  key(K_AIM, false);
  alone = true;
  dummy = -1;
}
}  // namespace lab
namespace lab {
static void gasOnly() {
  const vec3 at{796, 0, 640};
  stage(at, -PI / 2);
  arsenal.toss(WP_GRENADE, {at.x, 1.5f, at.z - 9}, {0, 2, 7}, DR_COP, true);
  play(3.5f);
  printf("clouds %zu", arsenal.clouds.size());
  for (auto &c : arsenal.clouds) printf(" at %.1f %.1f %.1f, t %.1f, thickness at his face %.2f, choke %.2f", c.p.x - hero.p.x, c.p.y - hero.p.y, c.p.z - hero.p.z, c.t, arsenal.haze(hero.p + vec3{0, 1.3f, 0}), player.choke);
  printf("\n");
  shot("gas_eye", 2);
  const View keep = seen;
  seen = from(hero.p + vec3{-8, 3, 7}, hero.p + vec3{0, 1, 0}, .9f);
  shot("gas_side", 2);
  seen = keep;
}
}  // namespace lab
namespace lab {
// lab keys: the lists of what every key does, for a keyboard, a gamepad and fingers: the page in the menu, and the sheet behind TAB.
static void keyLooks() {
  stage({796, 0, 640}, -PI / 2);
  static const char *BY[] = {"keyboard", "pad", "touch"};
  for (int by = 0; by < 3; by++) {
    gPad = by == 1, gTouch = touch.on = by == 2, touch.used = 0;
    game.mode = Game::PAUSE;
    front.openPause(), front.go(Front::KEYS);
    for (int g : {GU_FOOT, GU_CAR}) front.tab = g, play(.5f), shot(fmt("keys_%s%d", BY[by], g), 2);
    game.mode = Game::PLAY;
    play(.3f);
    if (by == 2) continue;
    key(K_HELP, true), play(.05f), key(K_HELP, false), play(.8f), shot(fmt("sheet_%s", BY[by]), 2);
    key(K_HELP, true), play(.05f), key(K_HELP, false), play(.5f);
  }
  gPad = gTouch = touch.on = false, touch.none();
}
// A phone in his hands: every situation with its buttons, played with simulated fingers. LAB_SIZE=1600x720 or so.
static void fingers() {
  auto X = [] { return ink.W; };
  auto wait = [&](float s, const char *n = nullptr) {
    play(s);
    if (n) shot(n, 2);
  };
  gTouch = touch.on = true;
  touch.used = 0;
  quiet();
  alone = true;
  player.toFoot({796, W.ground(796, 640, 5).y, 640}, -PI / 2);
  player.board = true;
  mcam.init = false;
  wait(.5f);
  shot("touch_foot", 2);
  const vec3 p0 = hero.p;
  touch.down(1, 230, 520, 1);  // walks ahead, then runs
  touch.move(1, 232, 470, 1);
  wait(1);
  const float v1 = len(hero.v);
  touch.move(1, 236, 380, 1);
  wait(1.2f, "touch_run");
  printf("stick: %.1f m/s at two thirds, %.1f m/s pushed all the way, %.1f m from where he was\n", v1, len(hero.v), len(hero.p - p0));
  const float y0 = mcam.yaw;
  touch.down(2, X() - 400, 300, 1);  // looks round with the other thumb
  for (int i = 1; i <= 15; i++) touch.move(2, X() - 400 + i * 12, 300, 1), wait(1 / 60.f);
  touch.up(2, 1);
  touch.up(1, 1);
  wait(.6f);
  printf("look: a finger over 180 of 720 turns the view by %.0f degrees\n", (mcam.yaw - y0) / RAD);
  arm(WP_RIFLE), arm(WP_PISTOL), arm(WP_SHOTGUN), arm(WP_GRENADE), arm(WP_SMG);
  mcam.yaw = hero.yaw = -PI / 2;
  touch.down(3, X() - 262, 720 - 292, 1), touch.up(3, 1);
  wait(.8f);
  touch.down(4, X() - 128, 720 - 236, 1);
  wait(.4f, "touch_fire");
  printf("fire: %d of 30 left after .4 s\n", hero.clip[WP_SMG]);
  touch.up(4, 1);
  touch.down(3, X() - 262, 720 - 292, 1), touch.up(3, 1);
  touch.down(5, X() - 60, 50, 1);  // holds the sticker: the circle, the finger goes to the shotgun
  wait(.4f);
  touch.move(5, X() * .5f - 170, 360, 1);
  wait(.3f, "touch_circle");
  touch.up(5, 1);
  wait(.4f);
  printf("circle: %s in his hands\n", ARMS[hero.weapon].name);
  touch.down(5, X() - 60, 50, 1);
  wait(.05f);
  touch.up(5, 1);
  wait(.2f);
  printf("a tap on it: %s\n", ARMS[hero.weapon].name);
  const int i = seat(VK_SPORT, {796, 0, 640}, -PI / 2);
  wait(.8f);
  touch.down(6, X() - 108, 720 - 132, 1);
  touch.down(7, 220, 540, 1), touch.move(7, 250, 540, 1);
  wait(1.6f, "touch_car");
  printf("car: %.0f km/h, steering %.3f with the stick at half\n", len(cars.v[i].v) * KMH, cars.v[i].steer);
  touch.up(6, 1), touch.up(7, 1);
  wait(.5f);
  for (auto &c : cars.v) c.on = false;
  hero.veh = -1;
  player.toFoot({796, W.ground(796, 640, 5).y, 640}, -PI / 2);
  player.board = true;
  wait(.5f);
  touch.tap(K_BOARD);
  wait(1.2f);
  touch.down(8, X() - 266, 720 - 104, 1);
  wait(1.5f);
  touch.up(8, 1);
  touch.down(9, X() - 118, 720 - 128, 1);
  wait(.35f);
  touch.move(9, X() - 118 - 70, 720 - 128, 1);  // to the left: a kickflip
  wait(.1f, "touch_board");
  touch.up(9, 1);
  wait(1.2f);
  printf("board: mode %d, last trick %s\n", (int)hero.mode, sk8.cb.names.empty() ? "none" : sk8.cb.names.back().c_str());
  hud.live(sk8, game.shown, seen, 1 / 60.f);
  game.mode = Game::PAUSE;
  front.openPause();
  wait(.8f, "touch_pause");
  for (auto &q : front.spots)
    if (q.id == 0) touch.down(1, q.x + 40, q.y + 20, 3), wait(.05f), touch.up(1, 3);
  wait(.1f);
  printf("menu: after a tap on RESUME the game is %s\n", game.mode == Game::PLAY ? "running" : "still waiting");
  touch.down(1, 98, 98, 1), touch.up(1, 1);  // the small map opens the big one, the cross closes it
  wait(.8f, "touch_map");
  const bool map = game.mode == Game::PAUSE && front.page == Front::CHART;
  touch.down(1, X() - 52, 52, 3), wait(.05f), touch.up(1, 3);
  wait(.2f);
  printf("map: %s, and after a tap on the cross the game is %s\n", map ? "open" : "NOT OPEN", game.mode == Game::PLAY ? "running" : "STILL WAITING");
  game.mode = Game::PAUSE;
  front.openPause();
  front.go(Front::KEYS);
  for (int g : {GU_FOOT, GU_BOARD, GU_MOTO}) front.tab = g, wait(.5f, fmt("touch_keys%d", g).c_str());
  front.go(Front::OPTIONS);
  wait(.5f, "touch_options");
  game.mode = Game::PLAY;
  for (const char *q : {"Show Mina a kickflip: SPACE to jump, then J", "Hold SPACE to crouch, let go to ollie", "The right mouse button aims, the left one fires. Hold [T] for all you carry", "Press SPACE at a wall or a fence to climb it"})
    printf("hint: %s\n", fingerWords(q).c_str());
  gTouch = touch.on = false;
}
}  // namespace lab
namespace lab {
// The game with a gamepad that does not exist: what sticks, triggers and buttons do on foot, in a car, on a motorcycle, on the board and in the menus.
static void padHands() {
  auto wait = [&](float t, const char *n = nullptr) {
    for (int k = (int)lroundf(t * 60); k-- > 0;) gamepad.frame(game.in, 1 / 60.f, game.mode), play(1 / 60.f);
    if (n) shot(n, 2);
  };
  auto press = [&](int b, float t = .1f) {
    gwPad.buttons |= 1u << b, gwPad.hits |= 1u << b;
    wait(t);
    gwPad.buttons &= ~(1u << b);
    wait(.05f);
  };
  gwPad.on = true;
  quiet();
  alone = true;
  player.toFoot({796, W.ground(796, 640, 5).y, 640}, -PI / 2);
  player.board = true;
  mcam.init = false;
  wait(.4f);
  gwPad.ly = .5f;
  wait(1);
  const float half = len(hero.v);
  gwPad.ly = 1;
  wait(.8f);
  const float full = len(hero.v);
  gwPad.buttons = 1;
  wait(1.2f);
  shot("pad_strip", 2);
  printf("walking: %.1f m/s with the stick half way, %.1f at its end, %.1f with A\n", half, full, len(hero.v));
  gwPad.buttons = 0, gwPad.ly = 0;
  wait(.8f);
  const float y0 = mcam.yaw;
  gwPad.rx = 1;
  wait(.5f);
  gwPad.rx = 0;
  printf("looking: %.0f degrees in half a second\n", fabsf(wrapPi(mcam.yaw - y0)) / RAD);
  arm(WP_PISTOL), arm(WP_SHOTGUN), arm(WP_GRENADE), arm(WP_SMG);
  mcam.yaw = hero.yaw = -PI / 2;
  gwPad.lt = 1;
  wait(.7f);
  gwPad.rt = 1;
  wait(.4f, "pad_fire");
  gwPad.lt = gwPad.rt = 0;
  printf("firing: %d of 30 left after .4 s, light motor %.2f\n", hero.clip[WP_SMG], gamepad.small);
  gwPad.buttons = 1u << Gamepad::LB;
  wait(.3f);
  gwPad.rx = -.8f;
  wait(.3f, "pad_circle");
  gwPad.buttons = 0, gwPad.rx = 0;
  wait(.4f);
  printf("circle: %s in his hands\n", ARMS[hero.weapon].name);
  for (float t : {.4f, 1.f}) {
    const int i = seat(VK_SEDAN, {796, 0, 640}, -PI / 2);
    wait(.4f);
    gwPad.rt = t;
    wait(3);
    printf("car: %.0f km/h after 3 s with the trigger at %.1f\n", len(cars.v[i].v) * KMH, t);
    if (t == 1) gwPad.lx = .4f, wait(.5f, "pad_car"), printf("     steering %.3f with the stick at .4\n", cars.v[i].in.steer);
    gwPad.rt = gwPad.lx = 0;
    gwPad.lt = .3f;
    wait(.1f);
    printf("     brake %.2f with the left trigger at .3\n", cars.v[i].in.brk);
    gwPad.lt = 0;
    for (auto &c : cars.v) c.on = false;
    hero.veh = -1;
  }
  player.toFoot({796, W.ground(796, 640, 5).y, 640}, -PI / 2);
  wait(.5f);
  press(Gamepad::LEFT);
  wait(1.2f);
  gwPad.rt = 1;
  wait(1.5f, "pad_board");
  gwPad.rt = 0;
  gwPad.buttons = 1;
  wait(.35f);
  gwPad.buttons = 0;
  wait(.12f);
  press(Gamepad::B, .1f);
  wait(1);
  printf("board: mode %d, last trick %s\n", (int)hero.mode, sk8.cb.names.empty() ? "none" : sk8.cb.names.back().c_str());
  press(Gamepad::START, .1f);
  const bool stopped = game.mode == Game::PAUSE;
  wait(.4f, "pad_pause");
  gwPad.ly = -1;
  wait(.1f);
  gwPad.ly = 0;
  wait(.1f);
  gwPad.ly = -1;
  wait(.1f);
  gwPad.ly = 0;
  press(Gamepad::A, .1f);
  wait(.5f, "pad_keys");
  printf("menus: START %s, two lines down and A opens page %d (controls is %d)", stopped ? "pauses" : "DOES NOT PAUSE", (int)front.page, (int)Front::KEYS);
  press(Gamepad::B, .1f);
  press(Gamepad::B, .1f);
  printf(", B twice: %s\n", game.mode == Game::PLAY ? "back in the street" : "NOT BACK");
  for (const char *q : {"Press W to push", "Press F next to any car to take it", "The right mouse button aims, the left one fires. Hold [T] for all you carry"}) {
    printf("hint:");
    for (auto &l : Hud::set(18, q, 900))
      for (auto &w : l) printf(w.key ? " [%s]" : " %s", w.key ? ink.mark(w.s).c_str() : w.s.c_str());
    printf("\n");
  }
  gPad = false;
  gwPad = GwPad();
}
}  // namespace lab
namespace lab {
// The front layer of the app's icon on a phone, 432 square with nothing important outside the middle two thirds: phones cut it round, square or in between.
static void icon() {
  const int N = 432;
  std::vector<uint8_t> px((size_t)N * N * 4, 0);
  CGContextRef g = CGBitmapContextCreate(px.data(), N, N, 8, N * 4, CGColorSpaceCreateDeviceRGB(), kCGImageAlphaPremultipliedLast);
  Paint p{g, (float)N, (float)N};
  for (int j = 0; j < 2; j++)
    for (int i = 0; i < 24; i++) p.fill((i + j) % 2 ? 0xf7f0de : 0x14131a, i * 18.f, 84 + j * 18.f, 18.5f, 18.5f);
  p.text("GRID", F_IMPACT, 104, 216, 279, 0x14131a, 196);
  p.text("LOCK", F_IMPACT, 104, 216, 183, 0x14131a, 196);
  p.disc(0xe5361f, 282, 140, 42, 37);
  p.text("'02", F_MARK, 62, 280, 141, 0xffffff, 68, 0, 0x14131a, 6, .12f);
  CGContextRelease(g);
  const char *d = getenv("LAB_PICS") ? getenv("LAB_PICS") : "work/lab-pics";
  FILE *f = fopen((std::string(d) + "/icon.rgba").c_str(), "wb");
  if (f) fwrite(px.data(), 1, px.size(), f), fclose(f);
  printf("icon.rgba, %d square, alpha premultiplied\n", N);
}
}  // namespace lab
namespace lab {
// Cars from close by in low sun, for the shadows they throw on themselves and on the road. LAB_FULL=1: every mesh casts its own shadow, as it once was.
static void park() {
  stage({796, 0, 640}, -PI / 2);
  if (getenv("LAB_FULL"))
    for (int k = 0; k < VK_N; k++)
      for (int a = 0; a < 3; a++) {
        carArt.lod[k][0].whole.caster = nullptr;
        for (int l = 0; l < 3; l++) carArt.wheel[k][a][l].caster = nullptr;
      }
  const int K[] = {VK_CAB, VK_SEDAN, VK_SPORT, VK_MUSCLE, VK_SUV, VK_POLICE};
  for (int i = 0; i < 6; i++) {
    const vec3 p{790.f + (i % 3) * 5.f, 0, 630.f - (i / 3) * 9.f};
    own(cars.spawn(K[i], {p.x, W.ground(p.x, p.z, 5).y, p.z}, (i & 1 ? .5f : -.4f) + PI / 2, VM_PARKED));
  }
  const std::string x = getenv("LAB_FULL") ? "full" : "lean";
  for (float h : {11.4f, 12.3f, 13.2f}) {
    gEnv.hour = h;
    play(.3f);
    player.toFoot({800, W.ground(800, 632, 5).y, 636}, -PI / 2);
    play(.3f);
    for (int q = 0; q < 2; q++) {
      seen = from(q ? vec3{802, 2.2f, 624} : vec3{787, 1.9f, 635}, q ? vec3{794, .6f, 629} : vec3{796, .5f, 628}, .85f);
      shot(fmt("park_%s_%02d%c", x.c_str(), (int)h, 'a' + q), 3);
    }
  }
}
}  // namespace lab
namespace lab {
// Changes the quality in the middle of the game, there and back, and takes a picture of each: tier.
static void tiers() {
  stage({796, 0, 640}, -PI / 2);
  alone = false;
  traffic.level = 1;
  play(1.5f);
  game.mode = Game::PAUSE;
  front.openPause();
  front.go(Front::OPTIONS);
  front.opt = 8;
  play(.4f);
  shot("tier_options", 2);
  game.mode = Game::PLAY;
  for (int t : {2, 0, 1}) {
    front.look = t;
    const double a = gwNow();
    game.draw(seen, 1 / 60.f, scr.fb, scr.w, scr.h, 1);
    printf("to quality %d in %.1f s, shadow maps of %d\n", R.tier, gwNow() - a, R.SM);
    shot(fmt("tier_%d", t), 3);
  }
}
}  // namespace lab
namespace lab {
// Does what moves on the screen move evenly? At several rates of the screen: how far the player and points of the street lie from the middle between where they were a
// picture earlier and are a picture later, in pixels of a picture 900 high. Even movement gives next to nothing; what trembles shows at once.
struct Tremble {
  std::string name;
  float hz, me[2], near_[2], far[2];  // middle and worst twentieth, pixels: himself, the street close by, far off
};
static std::vector<Tremble> smoothness(std::vector<float> rates) {
  std::vector<Tremble> out;
  struct Track {
    std::vector<vec2> p;
    void add(vec3 q) {
      const vec3 f = norm(seen.at - seen.eye), r = norm(cross(f, seen.up)), u = cross(r, f), d = q - seen.eye;
      const float z = std::max(.1f, dot(d, f)), k = 450 / tanf(seen.fov * .5f) / z;
      p.push_back({dot(d, r) * k, dot(d, u) * k});
    }
    void say(float *o) const {
      std::vector<float> e;
      for (size_t i = 1; i + 1 < p.size(); i++) {
        const vec2 m = (p[i - 1] + p[i + 1]) * .5f - p[i];
        e.push_back(sqrtf(m.x * m.x + m.y * m.y));
      }
      std::sort(e.begin(), e.end());
      o[0] = e.empty() ? 0 : e[e.size() / 2], o[1] = e.empty() ? 0 : e[e.size() * 95 / 100];
    }
  };
  auto scene = [&](const char *name, float hz, float sec, const std::function<void()> &start, const std::function<vec3()> &who, const std::function<void(int)> &each) {
    start();
    for (int k = 0; k < (int)(1.5f * hz); k++) each(-1), seen = game.advance(1 / hz), clean();
    Track me, near_, far;
    const vec3 f = norm(flat(seen.at - seen.eye)), a = seen.eye + f * 45.f + vec3{-f.z, 0, f.x} * 6.f, b = seen.eye + f * 160.f;
    for (int k = 0; k < (int)(sec * hz); k++) {
      each(k);
      seen = game.advance(1 / hz);
      clean();
      me.add(who());
      if (dot(a - seen.eye, norm(seen.at - seen.eye)) > 12) near_.add(a);
      far.add(b);
    }
    Tremble o;
    o.name = name, o.hz = hz;
    me.say(o.me), near_.say(o.near_), far.say(o.far);
    out.push_back(o);
  };
  for (float hz : rates) {
    auto foot = [&] { stage({796, 0, 640}, -PI / 2), key(K_UP, true), key(K_MANUAL, true); };
    scene("running", hz, 1, foot, [] { return game.shown.pos + vec3{0, 1, 0}; }, [](int) {});
    int c = 0;
    auto car = [&](int kind, float v) {
      return [&, kind, v] { quiet(), alone = true, c = seat(kind, {796, 0, 640}, -PI / 2, v), mcam.init = false; };
    };
    auto body = [&] { return game.shown.veh_[c].p; };
    auto hold = [&](float v) { return [&, v](int) { hands(0, len(cars.v[c].v) < v ? 1.f : 0); }; };
    scene("car, 60 km/h", hz, 1.5f, car(VK_SEDAN, 17), body, hold(17));
    scene("car, 130 km/h", hz, 1.5f, car(VK_SPORT, 36), body, hold(36));
    scene("motorcycle, 90 km/h", hz, 1.5f, car(VK_SPORTBIKE, 25), body, hold(25));
    key(K_UP, false), key(K_MANUAL, false);
    scene("looking round", hz, 1, [&] { stage({796, 0, 640}, -PI / 2); }, [] { return game.shown.pos + vec3{0, 1, 0}; }, [&](int) { game.in.mx += 420 / hz; });
  }
  return out;
}
static void smooth_() {
  printf("middle and worst twentieth, pixels\n");
  for (auto &o : smoothness({50, 60, 75, 90, 144}))
    printf("%-22s %3.0f Hz:  himself %.2f / %.2f  street close by %.2f / %.2f  far off %.2f / %.2f\n", o.name.c_str(), o.hz, o.me[0], o.me[1], o.near_[0], o.near_[1], o.far[0], o.far[1]);
}
}  // namespace lab
namespace lab {
// lab holes [hour]: what bullets leave on stone, glass, wood, asphalt, an iron post and a car, from two metres and from eight.
static void holes(float hour) {
  auto rounds = [](vec3 from, vec3 at, int n, float spread, float dmg) {
    Rng q(77);
    for (int i = 0; i < n; i++) {
      const vec3 d = norm(at + q.dir() * (spread * q.f()) - from);
      player.bullet(from, d, 60, dmg, 0, -1);
    }
  };
  struct Spot_ {
    const char *name;
    vec3 stand, at;
    float dmg;
  };
  for (const Spot_ &s : {Spot_{"stone", {-79.2f, 1.6f, 28}, {-76, 1.7f, 30}, 35}, Spot_{"glass", {-80, 1.5f, 47}, {-76, 1.6f, 48}, 35}, Spot_{"road", {796, 1.7f, 640}, {799, 0, 637}, 45}, Spot_{"wood", {600, 0, -960}, {0, 0, 0}, 35}}) {
    quiet();
    alone = true;
    gEnv.hour = hour;
    vec3 eye = s.stand, at = s.at;
    W.stream(eye, {0, 0, 0}, true);
    if (len(at) < 1) {  // the nearest trunk
      float best = 1e9f;
      W.near(eye.x, eye.z, 60, [&](int, const Solid &q) {
        if (q.surf == SF_WOOD && q.t == SOL_CYL && len(vec3{q.cx, 0, q.cz} - flat(eye)) < best) best = len(vec3{q.cx, 0, q.cz} - flat(eye)), at = {q.cx, W.ground(q.cx + 1, q.cz, 5).y + 1.4f, q.cz};
        return false;
      });
      eye = at + vec3{1.9f, .1f, 1.2f};
    }
    player.toFoot(onLand(eye + vec3{0, 1, 0} - norm(flat(at - eye)) * 3.f), 0);
    play(.3f);
    rounds(eye, at, 9, .45f, s.dmg);
    if (s.at.y == 0 && s.at.x > 700) rounds(eye, at + vec3{1, 0, 1}, 9, .5f, 9);  // and a load of shot
    play(1.2f);
    gEnv.hour = hour;
    const vec3 to = norm(at - eye);
    seen = from(at - to * 2.1f + vec3{0, .15f, 0}, at, .75f);
    shot(fmt("holes_%s_near", s.name));
    seen = from(at - to * 6.5f + vec3{0, .8f, 0}, at, .75f);
    shot(fmt("holes_%s_far", s.name));
  }
  quiet();
  alone = true;
  gEnv.hour = hour;
  const int c = seat(VK_SEDAN, {796, 0, 640}, -PI / 2);
  hero.veh = -1;
  cars.v[c].driver = DR_NONE;
  player.toFoot(onLand({790, 1, 646}), 0);
  play(.5f);
  const Vehicle &v = cars.v[c];
  rounds(v.p + vec3{-5, 1.3f, .5f}, v.p + vec3{0, .62f, .4f}, 12, .8f, 35);
  play(1);
  seen = from(v.p + vec3{-3.2f, 1.3f, .9f}, v.p + vec3{0, .6f, .2f}, .75f);
  shot("holes_car");
  cars.v[c].v = {0, 0, -9}, cars.v[c].mode = VM_SIM;
  play(.8f);
  seen = from(v.p + vec3{-3.2f, 1.3f, .9f}, v.p + vec3{0, .6f, .2f}, .75f);
  shot("holes_car_later");
}
// lab fists [hour]: the numbers, and with pictures the stages of a heavy blow, a smash with the bat, a parry
static void fistShow(float hour) {
  if (!scr.w) {
    const Fists f = fists();
    printf("a tap lands after %.2f s and takes %.2f; a heavy one takes %.2f, floors him: %s; against raised fists: a tap %.3f, a heavy one breaks through: %s; parry: %s, the next blow %.1f times; guard lets %.2f through; their heavy one can be seen: %s\n", f.quick, f.light,
           f.big, f.floors ? "yes" : "NO", f.warded, f.breaks ? "yes" : "NO", f.parry ? "yes" : "NO", f.counter, f.guard, f.seen ? "yes" : "NO");
    return;
  }
  auto side = [&](const std::string &n) {
    seen = from(hero.p + vec3{.5f, 1.45f, 2.7f}, hero.p + vec3{.55f, 1.05f, 0}, .75f);
    shot(n, 2);
  };
  for (int w : {WP_FISTS, WP_BAT, WP_KNIFE}) {
    const int k = rival(1.15f);
    gEnv.hour = hour;
    hero.has[w] = true, hero.weapon = w;
    play(.5f);
    auto hold = [&](float s) { for (float t = 0; t < s; t += 1 / 60.f) police.a[k].fire = 99, police.a[k].saw = player.blows, police.a[k].stun = std::max(police.a[k].stun, .05f), gEnv.hour = hour, play(1 / 60.f); };
    hero.yaw = 0;
    key(K_KICK, true), hold(.10f), side(fmt("fist%d_0", w)), hold(.95f), side(fmt("fist%d_1", w)), key(K_KICK, false), hold(.10f), side(fmt("fist%d_2", w)), hold(.05f), side(fmt("fist%d_3", w)), hold(.12f), side(fmt("fist%d_4", w));
    hold(.5f);
  }
  for (int w : {WP_FISTS, WP_BAT, WP_KNIFE}) {
    const int k = rival(1.15f);
    hero.has[w] = true, hero.weapon = w;
    key(K_AIM, true);
    for (int f = 0; f < 45; f++) police.a[k].fire = 99, police.a[k].saw = player.blows, police.a[k].ward = 9, gEnv.hour = hour, play(1 / 60.f);
    side(fmt("guard%d", w)), key(K_AIM, false);
  }
  const int k = rival(1.0f);
  gEnv.hour = hour;
  auto &n = police.a[k];
  n.fire = 99, n.swing = 0, n.blow = 5, n.saw = player.blows;
  for (int f = 0; f < 60; f++) {
    n.fire = 99;
    if (n.swing > .45f) key(K_AIM, true);
    play(1 / 60.f);
    if (f == 18) side("parry_0");
    if (f == 36) side("parry_1");
    if (f == 44) side("parry_2");
  }
  key(K_AIM, false);
}
}  // namespace lab
