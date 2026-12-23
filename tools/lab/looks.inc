// Scenes to be looked at: played by script and drawn with screen.inc.
namespace lab {
static int steps = 0;  // pictures the game has shown so far, sixty a second
static void play(float sec) {  // like run(), but with the camera, the menus and the streaming of a real game
  for (int n = (int)lroundf(sec * 60); n-- > 0; steps++) {
    seen = game.advance(1 / 60.f, true);
    clean();
  }
}
static View from(vec3 eye, vec3 at, float fov = .8f) {
  View v;
  v.eye = eye, v.at = at, v.fov = fov;
  return v;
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
static void menus() {
  quiet();
  alone = false;
  player.toFoot({500, W.ground(500, 250, 5).y, 250}, -PI / 2);
  play(1);
  shot("street");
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
