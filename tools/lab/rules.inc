// Between him and the law: how stars come and how they go, and what a side job, a can of paint or a bribe changes about them.
namespace lab {
// Five stars, and nobody sees him any more. far_: he has got out of the circle in which they look for him.
struct Fading {
  std::vector<float> at;  // when each of them fell, seconds
  bool single = true;     // never two at once
};
static Fading fading(bool far_) {
  quiet();
  alone = true;
  const vec3 at{796, 0, 640};
  W.stream(at, {0, 0, 0}, true);
  player.toFoot({at.x, W.ground(at.x, at.z, 5).y, at.z}, 0);
  police.clear();
  hero.heat = police.shown = 5, police.spotted(), police.heliT = 999;  // as if they had been after him for a while. No helicopter comes and finds him
  if (far_) police.last = hero.p + vec3{0, 0, 420};
  Fading o;
  int was = hero.stars();
  float t = 0;
  run(200, [&] {
    t += DT;
    if (const int st = hero.stars(); st != was) o.single &= st == was - 1, o.at.push_back(t), was = st;
    return !was;
  });
  police.heliT = 0;
  return o;
}
// At the wheel of a cab, of a patrol car or of a helicopter he presses E. The job that has begun, or -1.
static int clockIn(int kind, float stars) {
  quiet();
  alone = true;
  const bool heli = VEH[kind].heli();
  const vec3 at = heli ? vec3{-502, CURB + .02f, 948} : vec3{796, 0, 640};
  W.stream(at, {0, 0, 0}, true);
  if (heli)
    own(aboard(kind, at, -PI / 2));
  else
    seat(kind, at, -PI / 2);
  missions.cur = -1, missions.restT = 0, police.clear();
  run(.2f);
  hero.heat = stars, police.spotted();
  key(K_ACT, true), run(.1f), key(K_ACT, false), run(.3f);
  return missions.cur;
}
static int officer(vec3 p) {  // stands there and looks on
  const int k = police.person(AR_COP, {p.x, W.ground(p.x, p.z, p.y + 2).y, p.z}, 0, WP_PISTOL);
  if (k >= 0) police.a[k].job = Actor::BEAT;
  return k;
}
// What one shot costs with an officer beside him: at the range nothing, elsewhere he is wanted.
static int oneShot(bool range) {
  quiet();
  alone = true, dummy = -2;
  missions.quit("");
  const vec3 at = range ? AT_TEE : vec3{796, 0, 640};
  W.stream(at, {0, 0, 0}, true);
  player.toFoot(onLand(at), PI);
  police.clear();
  arm(WP_PISTOL);
  if (range) missions.sideBegin(Missions::RANGE, 0);
  run(.3f);
  officer(hero.p + vec3{2, 0, 5});
  run(.2f);
  gEvents.push(EV_SHOT, hero.p + vec3{0, 1.4f, 0}, 1, -1, 0);
  run(.5f);
  const int st = hero.stars();
  missions.quit(""), police.clear();
  dummy = -1;
  return st;
}
// With a badge: what the suspect's car costs him, and what anybody else's does.
struct Badge {
  int suspect = 9, other = 0;
  bool sent = false;
};
static Badge badge() {
  Badge o;
  if (clockIn(VK_POLICE, 0) != Missions::VIGIL) return o;
  alone = false, dummy = -2;
  o.sent = run(40, [] { return missions.veh(0) != nullptr; }) < 40;
  if (!o.sent) return o;
  for (auto &c : cars.v)
    if (c.on && c.id != hero.veh && c.id != missions.veh(0)->id) c.on = false;
  alone = true, own(missions.veh(0)->id);
  auto wreck_ = [&](int id) {
    police.clear();
    officer(hero.p + vec3{4, 0, 4});
    run(.1f);
    gEvents.push(EV_WRECKED, hero.p + vec3{6, 1, 0}, 0, id, 0);
    run(.1f);
    return hero.stars();
  };
  o.suspect = wreck_(missions.veh(0)->id);
  const int k = cars.spawn(VK_SEDAN, hero.p + vec3{0, .5f, -24}, 0, VM_PARKED);
  own(k);
  o.other = wreck_(k);
  missions.quit(""), police.clear();
  dummy = -1;
  return o;
}
// In a sedan into the spray shop with so much money and so many stars. watched: they have him in sight.
struct Paint {
  long paid = 0;
  int stars = 0;
  bool done = false;
};
static int driveIn(const Booth &s) {  // comes rolling from the street and stops inside. The car
  quiet();
  alone = true;
  W.stream(s.p, {0, 0, 0}, true);
  police.clear(), places.sprayed = 0;
  const vec3 f = yawDir(s.yaw);
  return seat(VK_SEDAN, s.p + f * 15.f, s.yaw + PI, 7);
}
static void park_(const Booth &s, float sec, const std::function<void()> &each = [] {}) {
  run(sec, [&] {
    each();
    const float left = dot(hero.p - s.p, yawDir(s.yaw));
    key(K_DOWN, left < 2.5f && dot(hero.v, yawDir(s.yaw)) < -.5f), key(K_OLLIE, left < .5f);
    return false;
  });
  hands(0, 0);
}
static Paint respray(float stars, long cash, bool watched, bool favor = false) {
  missions.quit("");
  driveIn(SPRAY[0]);
  hero.cash = cash, places.freebie = favor;
  hero.heat = police.shown = stars, police.spotted(), police.unseen = watched ? 0 : 9, police.heliT = 999;
  Paint o;
  const auto before = places.spent;
  park_(SPRAY[0], 8, [&] {
    if (watched) police.unseen = 0;
    o.done |= places.spray >= 0;
  });
  if (getenv("LAB_SAY")) printf("  he stands %.1f m from the middle, %.1f m above the floor, %.1f m/s; $%ld\n", len(flat(hero.p - SPRAY[0].p)), hero.p.y - SPRAY[0].p.y, len(hero.v), hero.cash);
  o.paid = (long)(places.spent - before), o.stars = hero.stars();
  places.freebie = false, police.heliT = 0;
  return o;
}
// He owns a car and has it painted: does it stay that color when it is fetched again?
static bool keepsColor() {
  const auto owns = missions.owns;
  const size_t pick = missions.pick;
  missions.owns = {{VK_SEDAN, 0x2a4a8au}}, missions.pick = 0;
  const int i = driveIn(SPRAY[0]);
  missions.garage = VK_SEDAN, missions.garageCol = 0x2a4a8a, missions.giftGone = false, missions.gift = {i, cars.v[i].gen};
  hero.cash = 1000;
  park_(SPRAY[0], 8);
  const bool ok = missions.owns[0].second == places.paint && missions.garageCol == places.paint && len(cars.v[i].col - rgb(places.paint)) < .01f;
  missions.owns = owns, missions.pick = pick, missions.gift = {};
  return ok;
}
// Five stars and everybody has come; then somebody takes two of them away. How many are still after him, and how many of the others keep their sirens on?
struct Recall {
  int before = 0, after = 0, sirens = 0;
};
static Recall recalled() {
  Recall o;
  quiet();
  alone = false, dummy = -2;
  police.clear();
  for (auto &q : police.u) q.on = false;
  const vec3 at{796, 0, 640};
  W.stream(at, {0, 0, 0}, true);
  traffic.level = .3f;
  seat(VK_SEDAN, at, -PI / 2);
  hero.heat = police.shown = 5, police.spotted(), police.quick = 9;
  run(60, [&] {
    hero.hp = 1, hero.heat = 5, police.unseen = 0, police.last = hero.p, hero.busted = hero.dead = false;
    cars.v[hero.veh].health = 1;
    for (auto &n : police.a) n.hold = 0;
    if (police.tick % 20 == 0) W.stream(hero.p, hero.v, true);
    o.before = std::max(o.before, police.after().cars);
    return o.before >= 7;
  });
  police.forget(3);
  tick();
  o.after = police.after().cars;
  for (auto &q : police.u) o.sirens += q.on && q.law && cars.v[q.car].on && cars.v[q.car].siren;
  police.clear();
  alone = true, dummy = -1;
  quiet();
  return o;
}
// The buttons of a phone for bare hands: GUARD is held, and it raises his fists.
struct Buttons {
  bool there = false, up = false, down = false, gun = false;
};
static Buttons guardButton() {
  Buttons o;
  quiet();
  alone = true;
  player.toFoot({796, W.ground(796, 640, 5).y, 640}, 0);
  hero.weapon = WP_FISTS;
  gTouch = touch.on = true, touch.used = 0;
  play(.3f);
  auto find = [&]() -> const Touch::Pad * {
    for (auto &p : touch.pad)
      if (p.key == K_AIM) return &p;
    return nullptr;
  };
  if (const Touch::Pad *p = find()) {
    const float x = p->x, y = p->y;
    o.there = p->kind == Touch::HOLD && !strcmp(p->name, "GUARD");
    touch.down(1, x, y, 1), play(.5f);
    o.up = player.aiming;
    touch.up(1, 1), play(.3f);
    o.down = !player.aiming;
  }
  arm(WP_PISTOL), play(.2f);
  o.gun = find() && find()->kind == Touch::TOGGLE;
  hero.weapon = WP_FISTS;
  touch.none(), touch.on = gTouch = false;
  return o;
}
// lab stars: the corner of the screen while they have him, while they look for him, and as a star falls.
static void starLooks() {
  stage({796, 0, 640}, -PI / 2);
  auto look_ = [](const char *name, float heat, float unseen, float evade, float after = 0) {
    hero.heat = police.shown = heat, police.last = hero.p, police.heliT = 999;
    for (int f = 0; f < 60; f++) police.unseen = unseen, police.evade = evade, play(1 / 60.f);
    if (after > 0) police.evade = 1, play(after);
    shot(name, 2);
  };
  look_("stars5_seen", 5, 0, 0);
  look_("stars5_lost", 5, 6, .1f);
  look_("stars3_lost", 3, 6, .5f);
  look_("stars3_late", 3, 6, .9f);
  look_("stars3_falls", 3, 6, .9f, .12f);
  look_("stars1_late", 1, 6, .8f);
  police.clear(), police.heliT = 0;
}
static void rules() {
  for (int far_ = 0; far_ < 2; far_++) {
    const Fading f = fading(far_);
    printf("five stars, %s the circle they search:", far_ ? "outside" : "inside");
    for (float t : f.at) printf(" %.1f", t);
    printf(" s%s\n", f.single ? "" : ", NOT ONE AT A TIME");
  }
  printf("E with two stars: cab %d, patrol car %d, helicopter %d; with none: %d %d %d\n", clockIn(VK_CAB, 2), clockIn(VK_POLICE, 2), clockIn(VK_HELI, 2), clockIn(VK_CAB, 0), clockIn(VK_POLICE, 0), clockIn(VK_HELI, 0));
  printf("one shot beside an officer: %d stars at the range, %d in the street\n", oneShot(true), oneShot(false));
  const Badge b = badge();
  printf("with a badge: %s, the suspect's car costs %d stars, another one %d\n", b.sent ? "a suspect" : "NO SUSPECT", b.suspect, b.other);
  auto say = [](const char *what, const Paint &p) { printf("spray shop, %s: %s, paid $%ld, %d stars left\n", what, p.done ? "painted" : "refused", p.paid, p.stars); };
  say("three stars, watched, $5000", respray(3, 5000, true));
  say("three stars, hidden, $5000", respray(3, 5000, false));
  say("three stars, hidden, $280", respray(3, 280, false));
  say("three stars, hidden, $149", respray(3, 149, false));
  say("one star, watched, a favor", respray(1, 0, true, true));
  printf("his own car keeps the new color: %s\n", keepsColor() ? "yes" : "NO");
  const Recall q = recalled();
  printf("five stars: %d cars after him; three of them fall: %d, sirens %d\n", q.before, q.after, q.sirens);
  const Buttons g = guardButton();
  printf("phone: GUARD %s, raises his fists %d, lets them down %d; with a gun the cross hairs again: %d\n", g.there ? "there" : "MISSING", g.up, g.down, g.gun);
}
}  // namespace lab
