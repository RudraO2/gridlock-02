// lab zoo [hour]: every kind of animal by itself in the street, in the poses it lives in.
namespace lab {
static BeastS stood(int kind, vec3 at, float yaw, int pose = BP_GO, float t = 1, int coat = 0, float v = 0, float step = 0) {
  BeastS q;
  at.y = W.ground(at.x, at.z, 5).y;
  q.p = at, q.yaw = yaw, q.kind = (int8_t)kind, q.pose = q.from = (int8_t)pose, q.t = t, q.coat = (uint8_t)coat, q.v = v, q.at = step, q.id = 1, q.mix = 1;
  return q;
}
static void zooStage(float hour) {
  quiet();
  alone = true;
  const vec3 at{796, 0, 640};
  W.stream(at, {0, 0, 0}, true);
  player.toFoot(at + vec3{0, W.ground(at.x, at.z, 5).y, 30}, -PI / 2);
  player.board = false;
  gEnv.hour = hour;
  play(.5f);
  gEnv.hour = hour;
}
static void zoo_(float hour) {
  zooStage(hour);
  const vec3 at{796 - 6, 0, 640};
  auto show = [&](const std::string &name, std::vector<BeastS> q, vec3 eye, vec3 to, float fov) {
    for (auto &b : game.shown.beast) b.id = -1;
    for (size_t i = 0; i < q.size() && i < BEAST_N; i++) q[i].id = (int16_t)(i + 1), game.shown.beast[i] = q[i];
    seen = from(at + eye, at + to, fov * RAD);
    shot(name, 4);
  };
  auto one = [&](int k, float x, float z, float yaw, int pose = BP_GO, int coat = 0, float t = 1, float v = 0, float step = 0) { return stood(k, at + vec3{x, 0, z}, yaw, pose, t, coat, v, step); };
  show("zoo_cats", {one(AN_CAT, -.5f, 0, .3f, BP_GO, 0, 1, .6f, .1f), one(AN_CAT, .15f, .1f, .9f, BP_SIT, 2), one(AN_CAT, .7f, -.05f, 2.1f, BP_WASH, 3), one(AN_CAT, -.25f, -.6f, .2f, BP_LOAF, 5), one(AN_CAT, .75f, -.7f, .6f, BP_SIDE, 4)},
       {0, .75f, 1.9f}, {.1f, .13f, -.1f}, 44);
  show("zoo_cats2", {one(AN_CAT, -.55f, 0, .3f, BP_ARCH, 1), one(AN_CAT, .1f, .1f, 1.2f, BP_GO, 7, 1, .6f, .4f), one(AN_CAT, .75f, -.05f, 2.6f, BP_STALK, 0, 1, .2f, .3f), one(AN_CAT, -.2f, -.7f, .2f, BP_STRETCH, 8, 1.6f), one(AN_CAT, .65f, -.75f, 1.9f, BP_FEED, 6)},
       {0, .75f, 1.9f}, {.1f, .13f, -.1f}, 44);
  show("zoo_face", {one(AN_CAT, 0, 0, PI / 2 - .25f, BP_SIT, 0)}, {.10f, .36f, .85f}, {0, .27f, 0}, 30);
  show("zoo_dogs", {one(AN_DOG, -.9f, 0, .4f, BP_GO, 0, 1, 1.0f, .1f), one(AN_DOG, .25f, .1f, 1.1f, BP_SIT, 1), one(AN_DOG, 1.2f, -.1f, 2.4f, BP_GO, 5, 1, 0, .1f), one(AN_DOG, -.2f, -1.2f, .3f, BP_LOAF, 2)}, {0, 1.25f, 3.6f}, {.1f, .28f, -.1f}, 44);
  show("zoo_small", {one(AN_SQUIRREL, -.28f, 0, .5f, BP_GO, 0), one(AN_SQUIRREL, .0f, .05f, .9f, BP_UP, 0), one(AN_RAT, .3f, .05f, 2.6f, BP_GO, 0, 1, .4f, .2f), one(AN_RABBIT, -.15f, -.45f, .4f, BP_GO, 0), one(AN_RABBIT, .35f, -.5f, 1.9f, BP_SIT, 1)}, {0, .42f, 1.05f}, {.03f, .07f, -.1f}, 44);
  show("zoo_night", {one(AN_RACCOON, -.45f, 0, .6f, BP_GO, 0, 1, .4f, .2f), one(AN_RACCOON, .15f, .1f, 1.5f, BP_UP, 0), one(AN_FOX, .75f, -.2f, 2.5f, BP_GO, 0, 1, .7f, .2f), one(AN_FOX, -.2f, -1.0f, .5f, BP_SIT, 0)}, {0, .95f, 2.6f}, {.1f, .2f, -.1f}, 44);
  auto wet = [&](BeastS q) { q.prop = 1; return q; };
  auto air = [&](BeastS q, float up, int pose, float at_) { q.p.y += up, q.wing = 1, q.pose = q.from = (int8_t)pose, q.at = at_; return q; };
  show("zoo_birds", {one(AN_DUCK, -1.0f, 0, .4f, BP_FOLD, 0), one(AN_DUCK, -.45f, .1f, 1.0f, BP_FEED, 1, 1), one(AN_GOOSE, .25f, -.1f, .7f, BP_FOLD, 0, 1, .4f, .2f), one(AN_SWAN, 1.35f, -.5f, 2.4f, BP_FOLD, 0), one(AN_CROW, -.1f, .35f, 2.0f, BP_FOLD, 0),
                     air(one(AN_CROW, -1.1f, -1.4f, .3f), 1.15f, BP_GO, .15f), air(one(AN_HAWK, .3f, -1.8f, .8f), 1.35f, BP_LEAP, 0)},
       {0, 1.15f, 3.4f}, {.1f, .48f, -.3f}, 46);
  show("zoo_big", {one(AN_HORSE, -1.6f, -1.2f, .5f, BP_GO, 0, 1, 1.5f, .1f), one(AN_HORSE, 1.6f, -1.8f, 2.4f, BP_GO, 1), one(AN_DEER, -.4f, .6f, .9f, BP_GO, 0), one(AN_DEER, 1.3f, .3f, 2.3f, BP_GO, 1, 1, 1.2f, .3f)}, {0, 2.1f, 6.6f}, {.1f, .85f, -.4f}, 46);
}
// ---- how they live: some minutes of a street, and what they did in it ----
struct ZooDay {
  float n[AN_N] = {}, sec = 0;                    // how many of each kind were about, on average
  float doing[Fauna::DO_HAUL + 1] = {};                            // share of the time in each Doing
  float road = 0, roadMost = 0, air = 0, wall = 0; // share of time on a lane and the longest stay; worst distance to the floor and depth in a wall, metres
  std::string airWho, wallWho, roadWho;
  float ms = 0, msMost = 0;                       // one tick, one picture, milliseconds
  int fled = 0;
};
static ZooDay zooDay(vec3 at, float hour, float minutes, bool talk = false, const std::function<void(int)> &each = [](int) {}) {
  quiet();
  alone = false;
  W.stream(at, {0, 0, 0}, true);
  player.toFoot({at.x, W.ground(at.x, at.z, 5).y, at.z}, 0);
  player.board = false;
  traffic.level = 1;
  for (auto &q : fauna.b) q.on = false;
  fauna.fled = 0;
  ZooDay o;
  float lane_[BEAST_N] = {};
  int seen_ = 0;
  const int n = (int)(minutes * 60 * 60);
  for (int k = 0; k < n; k++) {
    gEnv.hour = hour;
    each(k);
    game.advance(1 / 60.f, true);
    clean();
    hero.hp = 1;
    if (k % 6) continue;
    o.sec += .1f;
    for (int i = 0; i < BEAST_N; i++) {
      const auto &q = fauna.b[i];
      if (!q.on) {
        lane_[i] = 0;
        continue;
      }
      seen_++;
      o.n[q.kind] += .1f, o.doing[q.doing] += 1;
      if (Fauna::lane(q.p) && !q.under && !q.high && q.doing != Fauna::DO_FLY && q.kind != AN_HORSE) {
        o.road += 1, lane_[i] += .1f;
        if (lane_[i] > o.roadMost) o.roadMost = lane_[i], o.roadWho = fmt("%s doing %d pose %d at %.1f %.2f %.1f", Menagerie::name(q.kind), q.doing, q.pose, q.p.x, q.p.y, q.p.z);
      } else
        lane_[i] = 0;
      if (q.doing != Fauna::DO_LEAP && q.doing != Fauna::DO_CLIMB && q.doing != Fauna::DO_FLY && q.doing != Fauna::DO_SWIM && q.doing != Fauna::DO_HAUL && q.doing != Fauna::DO_STAND && q.car < 0) {
        const float a = fabsf(q.p.y - W.ground(q.p.x, q.p.z, q.p.y + .3f).y);
        if (a > o.air) o.air = a, o.airWho = fmt("%s doing %d at %.1f %.2f %.1f", Menagerie::name(q.kind), q.doing, q.p.x, q.p.y, q.p.z);
        vec3 p = q.p, nn;
        W.collide(p, .02f, .3f, .1f, nn);
        const float w = len(flat(p - q.p));
        if (w > o.wall) o.wall = w, o.wallWho = fmt("%s doing %d at %.1f %.2f %.1f", Menagerie::name(q.kind), q.doing, q.p.x, q.p.y, q.p.z);
      }
    }
    if (talk && k % 600 == 0) {
      printf("%4.0f s:", k / 60.f);
      for (const auto &q : fauna.b)
        if (q.on) printf("  %s/%d/%d %.0fm", Menagerie::name(q.kind), q.doing, q.pose, len(q.p - hero.p));
      printf("\n");
    }
  }
  for (float &v : o.n) v /= o.sec;
  for (float &v : o.doing) v /= std::max(1, seen_);
  o.road /= std::max(1, seen_);
  o.fled = fauna.fled;
  double t0 = gwNow();
  for (int k = 0; k < 1200; k++) fauna.step(DT);
  o.ms = (float)(gwNow() - t0) / 1200 * 1000;
  static Snap crowd;  // the dearest picture there can be: ten of them close by, the others behind
  crowd = Snap(), crowd.pos = hero.p;
  const vec3 e = hero.p + vec3{0, 1.6f, 0};
  for (int i = 0; i < BEAST_N; i++) crowd.beast[i] = stood(i % 3 ? AN_CAT : AN_DOG, hero.p + vec3{i < 10 ? 2.5f + i * .3f : 8.f + i, 0, (i % 5 - 2) * .8f}, i, BP_GO, i, i, .6f, i * .1f), crowd.beast[i].id = (int16_t)i;
  const View v = from(e, e + vec3{4, -.8f, 0});
  t0 = gwNow();
  for (int k = 0; k < 60; k++) R.moving.clear(), fauna.draw(crowd, v);
  o.msMost = (float)(gwNow() - t0) / 60 * 1000;
  R.moving.clear(), R.insts.clear(), R.halos.clear();
  return o;
}
static void zooTalk(vec3 at, float hour, float minutes) {
  const ZooDay o = zooDay(at, hour, minutes, true);
  printf("about:");
  for (int k = 0; k < AN_N; k++)
    if (o.n[k] > 0) printf(" %s %.1f", Menagerie::name(k), o.n[k]);
  printf("\nshare of rest %.2f go %.2f flee %.2f hide %.2f leap %.2f stalk %.2f greet %.2f climb %.2f\n", o.doing[0], o.doing[1], o.doing[2], o.doing[3], o.doing[4], o.doing[5], o.doing[6], o.doing[7]);
  printf("on a lane %.3f, longest %.1f s (%s); off the floor %.2f m (%s); in a wall %.2f m (%s); frightened %d; %.4f ms a tick, %.3f a picture\n", o.road, o.roadMost, o.roadWho.c_str(), o.air, o.airWho.c_str(), o.wall, o.wallWho.c_str(), o.fled, o.ms, o.msMost);
}
// Candid pictures: whenever one of them does something that has not been seen yet, from close by.
static void zooWatch(vec3 at, float hour, float minutes, int most) {
  std::map<int, int> had;
  int n = 0;
  zooDay(at, hour, minutes, false, [&](int k) {
    if (k % 30 || k < 240 || n >= most) return;
    for (int i = 0; i < BEAST_N && n < most; i++) {
      const auto &q = fauna.b[i];
      if (!q.on || (q.doing == Fauna::DO_REST && q.mix < 1)) continue;
      const int what = q.kind * 1000 + q.doing * 50 + q.pose + (q.high ? 500 : 0) + (q.car >= 0 ? 25 : 0);
      if (had[what]++ >= 1) continue;
      const float size = Menagerie::size(q.kind);
      vec3 best;
      float room = -1;
      for (int e = 0; e < 16; e++) {  // from where nothing stands in between
        const float a = q.yaw + .6f + e * TAU / 16;
        const vec3 h = q.p + vec3{0, size * .5f, 0}, d = norm(yawDir(a) + vec3{0, .34f, 0});
        const float L = std::min(W.ray(h, d, size * 5.2f, true), carsRay(h, d, size * 5.2f)) - .15f, s = L - .06f * e * size;
        if (s > room) room = s, best = h + d * L;
      }
      game.advance(1 / 60.f, true);
      seen = from(best, q.p + vec3{0, size * .38f, 0}, 46 * RAD);
      printf("%s doing %d pose %d%s%s at %.1f %.2f %.1f: ", Menagerie::name(q.kind), q.doing, q.pose, q.high ? " up" : "", q.car >= 0 ? " car" : "", q.p.x, q.p.y, q.p.z);
      shot(fmt("watch_%02d", n++), 3);
    }
  });
}
// The carriage on its way round the park, and a squirrel up a tree.
static void zooRound(float hour) {
  quiet();
  alone = false;
  const vec3 at{480, 0, -1060};
  W.stream(at, {0, 0, 0}, true);
  player.toFoot({at.x, W.ground(at.x, at.z, 5).y, at.z}, 0);
  player.board = false;
  int got = 0, had = 0;
  for (int k = 0; k < 60 * 150 && (got < 3 || had < 2); k++) {
    gEnv.hour = hour;
    game.advance(1 / 60.f, true), clean();
    for (auto &q : fauna.b) {
      if (q.on && q.doing == Fauna::DO_HAUL && got < 3 && k % 420 == 200) {
        const vec3 f = yawDir(q.yaw), r{-f.z, 0, f.x};
        printf("carriage at %.0f %.0f, %.1f m/s, pitch %.2f\n", q.p.x, q.p.z, q.sp, q.pitch);
        const vec3 e = q.p + (got == 1 ? f * 7.5f - r * 3.f : got == 2 ? f * -9.f + r * 3.f : r * -7.5f) + vec3{0, 1.9f, 0};
        seen = from({e.x, std::max(e.y, W.ground(e.x, e.z, e.y + 3).y + 1.2f), e.z}, q.p + f * (got == 2 ? 0.f : -1.2f) + vec3{0, .95f, 0}, 48 * RAD);
        shot(fmt("round_%d", got++), 3);
      }
      if (k == 600 && q.on && q.kind == AN_SQUIRREL) {
        int n = 0, m = 0;
        W.near(q.p.x, q.p.z, 40, [&](int, const Solid &s) { n += s.t == SOL_CYL, m += Fauna::isTrunk(s); return false; });
        printf("squirrel at %.0f %.0f: %d cylinders, %d trunks\n", q.p.x, q.p.z, n, m);
      }
      if (q.on && q.kind == AN_SQUIRREL && k == 600)
        if (const int t = fauna.trunk(q.p, 40); t >= 0) q.p = vec3{W.sol[t].cx, q.p.y, W.sol[t].cz} + yawDir(q.id) * .5f, q.p.y = W.ground(q.p.x, q.p.z, q.p.y + 3).y, fauna.frighten(q, q.p + yawDir(q.id) * 2.f, 9);
      if (q.on && q.doing == Fauna::DO_CLIMB && had < 2 && q.tall > (had ? 2.2f : .5f)) {
        const vec3 o = yawDir(q.round + .5f);
        seen = from(q.p + o * 1.25f + vec3{0, .1f, 0}, q.p, 40 * RAD);
        printf("squirrel %.1f m up: ", q.tall);
        shot(fmt("squirrel_%d", had++), 3);
      }
    }
  }
}
static void zooLeash(float hour) {  // people with dogs
  quiet();
  alone = false;
  const vec3 at{1700, 0, 120};
  W.stream(at, {0, 0, 0}, true);
  player.toFoot({at.x, W.ground(at.x, at.z, 5).y, at.z}, 0);
  player.board = false;
  int got = 0;
  std::map<int, bool> had;
  for (int k = 0; k < 60 * 240 && got < 6; k++) {
    gEnv.hour = hour;
    game.advance(1 / 60.f, true), clean();
    if (k % 20) continue;
    for (auto &n : life.folk())
      if (n.on && n.kit & KT_DOG && !had[n.id] && got < 6 && n.petV > (got & 1 ? .4f : -1)) {
        had[n.id] = true;
        const vec3 f = yawDir(n.petYaw), r{-f.z, 0, f.x};
        seen = from(n.pet + f * 1.6f - r * 1.7f + vec3{0, 1.1f, 0}, n.pet + vec3{0, .55f, 0} + r * .2f, 50 * RAD);
        printf("dog %d at %.1f m/s: ", n.id * 5 % 7, n.petV);
        shot(fmt("leash_%d", got++), 3);
      }
  }
}
static void zooEyes(float hour) {  // at the wheel, a cat and a raccoon in the headlamps
  quiet();
  alone = true;
  const vec3 at{796, 0, 640};
  W.stream(at, {0, 0, 0}, true);
  seat(VK_SEDAN, {792, 0, 640}, -PI / 2);
  play(1);
  gEnv.hour = hour;
  play(.3f);
  for (auto &b : game.shown.beast) b.id = -1;
  const vec3 p = cars.v[hero.veh].p, f = cars.v[hero.veh].fwd(), r = cars.v[hero.veh].right();
  BeastS a = stood(AN_CAT, p + f * 13.f + r * 1.2f, atan2f(-f.z, -f.x) + .3f, BP_SIT, 1, 0), c = stood(AN_RACCOON, p + f * 17.f - r * 1.5f, atan2f(-f.z, -f.x) - .2f), d = stood(AN_CAT, p + f * 11.f - r * 2.6f, atan2f(-f.z, -f.x) - .2f, BP_GO, 1, 1);
  a.id = 1, c.id = 2, d.id = 3;
  game.shown.beast[0] = a, game.shown.beast[1] = c, game.shown.beast[2] = d;
  shot("eyes_wheel", 5);
  seen = from(p + f * 6.f + vec3{0, 1.1f, 0}, p + f * 13.f + vec3{0, .3f, 0}, 42 * RAD);
  shot("eyes_near", 4);
}
// lab hear-zoo: every voice of the animals, one file each, all its versions one after the other.
static void hearZoo() {
  ears_();
  static const char *N[] = {"meow", "purr", "hiss", "chitter", "quack", "honk", "snort", "hoof", "crow", "hawk"};
  for (int k = SX_MEOW; k <= SX_HAWK; k++) {
    tape.start();
    for (auto &w : snd.bank[k]) {
      for (size_t i = 0; i < w.size(); i++) tape.l.push_back(w[i]), tape.r.push_back(w[i]);
      tape.l.resize(tape.l.size() + 6000, 0), tape.r.resize(tape.r.size() + 6000, 0);
    }
    tape.save(std::string("zoo_") + N[k - SX_MEOW]);
  }
}
// A car drives straight at a cat in the road. Returns how much room was left between them, metres.
static float dodge(float kmh, float aside, int kind = AN_CAT) {
  quiet();
  plane();
  alone = true;
  player.toFoot({945, 0, -286}, 0);
  tick();
  for (auto &q : fauna.b) q.on = false;
  const int i = cars.spawn(VK_SEDAN, {1000, 0, -300 + aside}, PI, VM_PARKED);
  own(i);
  Vehicle &c = cars.v[i];
  c.mode = VM_SIM;
  Fauna::Beast &q = fauna.b[0] = Fauna::Beast();
  q.on = true, q.id = 999, q.kind = kind, q.p = q.home = q.last = q.a = {955, W.ground(955, -300, 2).y, -300}, q.t = 99, q.pose = q.was = BP_SIT;
  float room = 1e9f;
  run(100 / (kmh / KMH), [&] {
    c.mode = VM_SIM, c.v = vec3{-kmh / KMH, 0, 0};
    c.w = {0, 0, 0};
    const vec3 l = c.local(q.p), h = c.s().half;
    room = std::min(room, len(vec2{std::max(0.f, fabsf(l.x) - h.x), std::max(0.f, fabsf(l.z) - h.z)}));
    return c.p.x < 925;
  });
  q.on = false;
  return room;
}
// The tests of animals, fire and the land outside, by name. Only these need a picture.
static const char *WILD_USE = " | zoo [hour] | zoowatch x z hour minutes pictures | zooday x z hour minutes | zooround | zooleash | zooeyes [hour] | hear-zoo";
static bool wildLooks(const std::string &what) { return what == "zoo" || what == "zoowatch" || what == "zooround" || what == "zooleash" || what == "zooeyes"; }
static bool wild(const std::string &what, const std::function<float(int, float)> &num) {
  if (what == "zoo") zoo_(num(2, 15));
  else if (what == "zoowatch") zooWatch({num(2, -190), 0, num(3, 1)}, num(4, 15), num(5, 3), (int)num(6, 8));
  else if (what == "zooround") zooRound(num(2, 15));
  else if (what == "zooleash") zooLeash(num(2, 11));
  else if (what == "zooeyes") zooEyes(num(2, 22));
  else if (what == "zooday") zooTalk({num(2, -190), 0, num(3, 1)}, num(4, 15), num(5, 3));
  else if (what == "hear-zoo") hearZoo();
  else return false;
  return true;
}
}  // namespace lab
