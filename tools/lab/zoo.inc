// lab zoo [hour]: every kind of animal by itself in the street, in the poses it lives in.
namespace lab {
static BeastS stood(int kind, vec3 at, float yaw, int pose = BP_GO, float t = 1, int coat = 0, float v = 0, float step = 0) {
  BeastS q;
  at.y = W.ground(at.x, at.z, 5).y;
  q.p = at, q.yaw = yaw, q.kind = (int8_t)kind, q.pose = q.from = (int8_t)pose, q.t = t, q.coat = (uint8_t)coat, q.v = v, q.at = step, q.id = 1, q.mix = 1;
  return q;
}
// How far the feet of a bird slide while they stand on the ground, as a share of the way it goes.
static float skating(int kind) {
  const float v = .4f, dx = zoo::strideOf(kind, v) / 40;
  float slid = 0;
  int n = 0;
  std::vector<vec3> was;
  for (int k = 0; k <= 40; k++) {
    BeastS q = stood(kind, {k * dx, 0, 0}, 0, BP_FOLD, 1, 0, v, k / 40.f);
    Mesh m;
    MB b(&m);
    zoo::drawFowl(b, q, true);
    std::vector<vec3> now;
    for (auto &p : m.v) now.push_back(p.p);
    for (size_t i = 0; i < now.size() && was.size() == now.size(); i++)
      if (now[i].y < .0065f && was[i].y < .0065f) slid += fabsf(now[i].x - was[i].x) / dx, n++;  // lower than any foot on its way forward
    was = now;
  }
  return n ? slid / n : 1;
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
    if (const char *only = getenv("LAB_ZOO"); only && name.find(only) == std::string::npos) return;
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
  show("zoo_bear", {one(AN_BEAR, -2.0f, -.2f, .5f, BP_GO, 0, 1, 1.f, .1f), one(AN_BEAR, .5f, -.7f, 1.35f, BP_UP, 1), one(AN_BEAR, 2.4f, .5f, 2.5f, BP_FEED, 0, 1)}, {0, 1.6f, 6.6f}, {.2f, .95f, -.3f}, 46);
  {
    std::vector<BeastS> q{one(AN_OWL, -.34f, 0, PI / 2 + .2f, BP_FOLD), one(AN_OWL, .12f, -.1f, .7f, BP_FOLD), air(one(AN_OWL, .55f, -.7f, 2.4f), .75f, BP_GO, .2f)};
    q[1].look = -.9f;
    show("zoo_owl", q, {0, .55f, 1.5f}, {.08f, .32f, -.1f}, 46);
  }
  show("zoo_bearface", {one(AN_BEAR, 0, 0, PI / 2 - .5f, BP_GO, 0, 1, 0, .1f)}, {.35f, 1.25f, 3.1f}, {.25f, .72f, .3f}, 40);
  show("zoo_bearside", {one(AN_BEAR, 0, 0, 0, BP_GO, 0, 1, 1.f, .35f)}, {0, 1.1f, 4.2f}, {0, .55f, 0}, 40);
  show("zoo_flagside", {one(AN_DEER, -.3f, 0, 0, BP_GO, 1, 1, 11, .1f)}, {-1.6f, 1.2f, 3.0f}, {-.3f, .75f, 0}, 42);
  show("zoo_flag", {one(AN_DEER, -1.5f, .4f, -2.3f, BP_GO, 0, 1, 11, .1f), one(AN_DEER, .4f, -.8f, -1.9f, BP_GO, 1, 1, 11, .45f), one(AN_DEER, 2.0f, .5f, .9f, BP_FEED, 0, 1)}, {0, 1.7f, 6.2f}, {.2f, .75f, -.3f}, 46);
  show("zoo_fowl", {one(AN_TURKEY, -1.1f, .1f, .5f, BP_FOLD, 0, 1, .4f, .2f), one(AN_TURKEY, -.25f, .3f, 1.9f, BP_FEED, 1, 1), one(AN_HERON, .75f, -.2f, 2.5f, BP_FOLD, 0), air(one(AN_HERON, -.2f, -1.6f, .4f), 1.2f, BP_GO, .15f), air(one(AN_TURKEY, 1.5f, -1.5f, 2.6f), .9f, BP_GO, .6f)}, {0, 1.1f, 3.3f}, {.1f, .62f, -.3f}, 48);
}
// ---- how they live: some minutes of a street, and what they did in it ----
struct ZooDay {
  float n[AN_N] = {}, sec = 0;                    // how many of each kind were about, on average
  float doing[Fauna::DO_SOAR + 1] = {};            // share of the time in each Doing
  float road = 0, roadMost = 0, air = 0, wall = 0; // share of time on a lane and the longest stay; worst distance to the floor for more than a moment and depth in a wall, metres
  float hang = 0, edge = 0;                        // the longest anything was a hand's breadth or more off the floor without leaping, seconds; how high it was for no more than a moment, as it walked over an edge
  std::string airWho, wallWho, roadWho;
  float ms = 0, msMost = 0;                       // one tick, one picture, milliseconds
  int fled = 0;
};
static ZooDay zooDay(vec3 at, float hour, float minutes, bool talk = false, const std::function<void(int)> &each = [](int) {}) {
  quiet();
  alone = false;
  W.stream(at, {0, 0, 0}, true);
  player.toFoot({at.x, W.ground(at.x, at.z, terrainY(at.x, at.z) + 5).y, at.z}, 0);
  player.board = false;
  traffic.level = 1;
  for (auto &q : fauna.b) q.on = false;
  fauna.fled = 0;
  ZooDay o;
  float lane_[BEAST_N] = {}, hang_[BEAST_N] = {};
  int seen_ = 0;
  auto walks = [](const Fauna::Beast &q) { return q.on && q.car < 0 && (q.doing == Fauna::DO_REST || q.doing == Fauna::DO_GO || q.doing == Fauna::DO_STALK || q.doing == Fauna::DO_FLEE || q.doing == Fauna::DO_HIDE || q.doing == Fauna::DO_GREET || q.doing == Fauna::DO_CHARGE); };
  auto lift = [](const Fauna::Beast &q) { return fabsf(q.p.y - W.ground(q.p.x, q.p.z, q.p.y + .3f).y); };
  const int n = (int)(minutes * 60 * 60);
  for (int k = 0; k < n; k++) {
    gEnv.hour = hour;
    each(k);
    game.advance(1 / 60.f, true);
    clean();
    hero.hp = 1;
    for (int i = 0; i < BEAST_N; i++) {  // whoever walks over an edge notices it within three ticks, and that is no hanging in the air
      const auto &q = fauna.b[i];
      const float a = walks(q) ? lift(q) : 0;
      hang_[i] = a > .10f ? hang_[i] + 1 / 60.f : 0;
      if (hang_[i] < 3.5f / 60) {
        o.edge = std::max(o.edge, a);
        continue;
      }
      if (hang_[i] > o.hang) o.hang = hang_[i];
      if (a > o.air) o.air = a, o.airWho = fmt("%s doing %d at %.1f %.2f %.1f", Menagerie::name(q.kind), q.doing, q.p.x, q.p.y, q.p.z);
    }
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
        if (getenv("LAB_WHY") && lane_[i] > 5 && fmodf(lane_[i], 1) < .1f) printf("    %s on the road for %.0f s at %.1f %.1f: doing %d, goal %.1f m off at %.1f %.1f, %.2f of %.2f m/s, heads %.2f turns %.2f, stuck %.1f, t %.1f, fear %.1f, home %.1f %.1f\n", Menagerie::name(q.kind), lane_[i], q.p.x, q.p.z, q.doing, len(flat(q.goal - q.p)), q.goal.x, q.goal.z, q.sp, q.want, q.yaw, q.turn, q.stuck, q.t, q.fear, q.home.x, q.home.z);
        if (lane_[i] > o.roadMost) o.roadMost = lane_[i], o.roadWho = fmt("%s doing %d pose %d at %.1f %.2f %.1f", Menagerie::name(q.kind), q.doing, q.pose, q.p.x, q.p.y, q.p.z);
      } else
        lane_[i] = 0;
      if (walks(q)) {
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
  double t0 = busy();
  for (int k = 0; k < 1200; k++) fauna.step(DT);
  o.ms = (float)(busy() - t0) / 1200 * 1000;
  static Snap crowd;  // the dearest picture there can be: ten of them close by, the others behind
  crowd = Snap(), crowd.pos = hero.p;
  const vec3 e = hero.p + vec3{0, 1.6f, 0};
  for (int i = 0; i < BEAST_N; i++) crowd.beast[i] = stood(i % 3 ? AN_CAT : AN_DOG, hero.p + vec3{i < 10 ? 2.5f + i * .3f : 8.f + i, 0, (i % 5 - 2) * .8f}, i, BP_GO, i, i, .6f, i * .1f), crowd.beast[i].id = (int16_t)i;
  const View v = from(e, e + vec3{4, -.8f, 0});
  t0 = busy();
  for (int k = 0; k < 60; k++) R.moving.clear(), fauna.draw(crowd, v);
  o.msMost = (float)(busy() - t0) / 60 * 1000;
  R.moving.clear(), R.insts.clear(), R.halos.clear();
  return o;
}
// lab zooseeds [x] [z] [hour] [from] [to]: the same place with other luck each time, and what went wrong in each. What happens to animals hangs on chance, and one machine shows another chance than the next
static void zooSeeds(vec3 at, float hour, int from_, int to) {
  for (int s = from_; s < to; s++) {
    fauna.r = Rng(717 + s * 7919);
    const ZooDay o = zooDay(at, hour, 2.5f);
    printf("seed %3d: over an edge %.2f m, off the floor %.2f m, longest %.2f s (%s); in a wall %.2f m (%s); on the road %.1f s (%s)\n", s, o.edge, o.air, o.hang, o.airWho.c_str(), o.wall, o.wallWho.c_str(), o.roadMost, o.roadWho.c_str());
  }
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
      if (!vantage(q.p + vec3{0, size * .5f, 0}, size * 5, best, .34f, q.yaw + .6f)) {
        had[what] = 0;  // another time, from another side
        continue;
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
  player.toFoot({at.x, W.ground(at.x, at.z, terrainY(at.x, at.z) + 5).y, at.z}, 0);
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
  player.toFoot({at.x, W.ground(at.x, at.z, terrainY(at.x, at.z) + 5).y, at.z}, 0);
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
// ---- the animals of the hills ----
// Dex and a bear, eleven metres apart in the wood. He comes closer and stays, or turns round as soon as it stands up. Seconds, 99: never; hp: what he has left; near_: how close it came
struct BearTale {
  float rears = 99, rush = 99, hits = 99, hp = 1, near_ = 99, rest = 99;  // rest: how far it is from him in the end
};
static BearTale bearTale(bool stays, const std::function<void(const Fauna::Beast &, float)> &each = [](const Fauna::Beast &, float) {}) {
  BearTale o;
  quiet();
  alone = true;
  const vec3 at{-2752, 0, -1012};
  W.stream(at, {0, 0, 0}, true);
  player.toFoot({at.x, terrainY(at.x, at.z), at.z}, 0);
  player.board = false;
  run(1);
  hero.hp = 1, hero.armor = 0;
  for (auto &q : fauna.b) q.on = false;
  Fauna::Beast &q = fauna.b[0];
  q = Fauna::Beast();
  q.on = q.own = true, q.id = 1, q.kind = AN_BEAR, q.p = at + vec3{0, 0, -11};
  q.p.y = terrainY(q.p.x, q.p.z), q.home = q.a = q.last = q.p, q.pose = q.was = BP_FEED, q.t = 5;
  look(q.p + vec3{0, .8f, 0});
  for (float t = 0; t < 45; t += DT) {
    const float L = len(q.p - hero.p);
    const bool up = q.pose == BP_UP;
    if (up && o.rears > 98) o.rears = t;
    if (q.doing == Fauna::DO_CHARGE && o.rush > 98) o.rush = t;
    if (hero.hp < .95f && L < 5 && o.hits > 98) o.hits = t;  // its own blow, not a fall somewhere on the way
    o.near_ = std::min(o.near_, L);
    const bool away = !stays && o.rears < 98 && t > o.rears + .8f;
    look(away ? hero.p + norm(flat(hero.p - q.p)) * 20.f + vec3{0, 1.5f, 0} : q.p + vec3{0, .9f, 0});
    key(K_UP, hero.mode == PM_FOOT && (away || (stays && L > 4 && o.hits > 98)));
    if (getenv("LAB_SAY") && fmodf(t, .5f) < DT) printf("  %4.1f s: %.1f m, he makes %.1f m/s; doing %d pose %d t %.1f fear %.1f, has had %.2f of him, means it %.0f\n", t, L, len(hero.v), q.doing, q.pose, q.t, q.fear, q.air, q.lift);
    each(q, t);
    tick();
  }
  key(K_UP, false);
  o.hp = hero.hp, o.rest = len(q.p - hero.p);
  q.own = q.on = false;
  return o;
}
static void bearShow(float hour) {
  for (int stays = 0; stays < 2; stays++) {
    int n = 0, was = -1;
    float next = 0;
    gEnv.hour = hour;
    const BearTale o = bearTale(stays, [&](const Fauna::Beast &q, float t) {
      const int what = q.doing * 100 + q.pose + (hero.mode == PM_RAGDOLL ? 5000 : 0);
      if (!scr.w || n > 5 || (what == was && t < next)) return;
      if (what != was) {
        was = what, next = t + .7f;
        if (hero.mode != PM_RAGDOLL) return;
      }
      next = t + 1e9f;
      const vec3 e = flat(hero.p - q.p), d = norm(e + vec3{.01f, 0, 0}), r{-d.z, 0, d.x}, m = (hero.p + q.p) * .5f, eye = m + r * (3.5f + len(e) * .8f) + d * 1.5f;
      gEnv.hour = hour;
      game.advance(1 / 60.f, true);
      seen = from({eye.x, std::max(terrainY(eye.x, eye.z), m.y) + 1.6f, eye.z}, m + vec3{0, .8f, 0}, 55 * RAD);
      shot(fmt("bear_%s%d", stays ? "stays" : "goes", n++), 3);
    });
    printf("he %s: it stands up after %.1f s, rushes at him after %.1f, knocks him down after %.1f; %.0f%% left, it came as near as %.1f m and is %.0f m away in the end\n", stays ? "stays" : "goes ", o.rears, o.rush, o.hits, o.hp * 100, o.near_, o.rest);
  }
}
// A herd beside the road and a car that comes along: do they cross, and is there room?
struct Crossing {
  int herd = 0, crossed = 0;
  std::string who;
  float room = 99, together = 0;  // the nearest the car came to one of them; the share of them that flee within a second of the first after a shot
};
static Crossing crossing(float kmh, int go) {
  Crossing o;
  quiet();
  alone = true;
  const HillLine &l = hills().line[HR_UP];
  const float s0 = 900 + go * 260.f;
  vec3 q, d;
  l.at(s0, q, d);
  const vec3 r{-d.z, 0, d.x};
  W.stream(q, {0, 0, 0}, true);
  vec3 a, b;
  l.at(s0 - 170, a, b);
  const int i = seat(VK_SEDAN, a, atan2f(b.z, b.x), kmh / KMH);
  for (auto &e : fauna.b) e.on = false;
  float side_[4];
  for (int k = 0; k < 4; k++) {
    Fauna::Beast &e = fauna.b[k];
    e = Fauna::Beast();
    e.on = e.own = true, e.id = k + 1, e.kind = AN_DEER, e.lead = k ? 0 : -1, e.p = q + r * (l.hw[0] + 3.2f + k * .8f) + d * (k * 2.2f);
    e.p.y = W.ground(e.p.x, e.p.z, q.y + 4).y, e.home = e.a = e.last = e.p, e.pose = e.was = BP_FEED, e.t = .5f + .3f * k;
    l.nearest({e.p.x, e.p.z}, &side_[k]), o.herd++;
  }
  for (float t = 0; t < 14; t += DT) {
    float off;
    const float s = l.nearest({cars.v[i].p.x, cars.v[i].p.z}, &off);
    vec3 g, e;
    l.at(std::min(l.d.back() - 2, s + kmh / KMH * DT), g, e);
    Vehicle &c = cars.v[i];
    const vec3 p = g + vec3{-e.z, 0, e.x} * 1.9f;
    c.p = {p.x, W.ground(p.x, p.z, g.y + 3).y + .45f, p.z}, c.v = e * (kmh / KMH), c.w = {0, 0, 0}, c.q = qbasis(e, {0, 1, 0}), c.health = 1;
    tick();
    for (int k = 0; k < 4; k++) {
      const Fauna::Beast &m = fauna.b[k];
      if (!m.on || m.kind != AN_DEER) continue;
      const vec3 f = c.fwd(), w = m.p - c.p;
      const float x = std::max(0.f, fabsf(dot(w, f)) - c.s().half.x - .8f), z = std::max(0.f, fabsf(dot(w, vec3{-f.z, 0, f.x})) - c.s().half.z - .30f);
      if (const float R_ = sqrtf(x * x + z * z); fabsf(w.y) < 2 && R_ < o.room) {
        float at, my;
        l.nearest({m.p.x, m.p.z}, &at), l.nearest({c.p.x, c.p.z}, &my);
        o.room = R_, o.who = fmt("deer %d doing %d then %d at %.1f m/s, %.1f m from the middle, afraid %.1f, the car %.1f m from the middle, %.1f s", k, m.doing, m.then, m.sp, at, m.fear, my, t);
      }
      if (float at; getenv("LAB_SAY") && fmodf(t, .5f) < DT) l.nearest({m.p.x, m.p.z}, &at), printf("%s%5.1f m does %d/%d %4.1f m/s t %.1f", k ? " |" : fmt("%5.1f s, car %4.0f m away: ", t, len(w)).c_str(), at, m.doing, m.pose, m.sp, m.t);
    }
    if (getenv("LAB_SAY") && fmodf(t, .5f) < DT) {
      const Fauna::Beast &m = fauna.b[0];
      const vec3 g = flat(m.goal - m.p), e = norm(g + vec3{1e-3f, 0, 0});
      int who = -1;
      const float a = W.ray(m.p + vec3{0, .28f, 0}, e, 8, true, &who), z = W.ray(m.p + vec3{0, 1.15f, 0}, e, 8, true);
      printf("\n      the first: at %.1f %.2f %.1f, ground %.2f, heads %.2f, turns to %.2f, the goal %.1f m off at %.2f and %.1f higher, free %.1f m low and %.1f high, stuck %.1f, wants %.1f%s\n", m.p.x, m.p.y, m.p.z, terrainY(m.p.x, m.p.z), m.yaw, m.turn, len(g), atan2f(g.z, g.x), m.goal.y - m.p.y, a, z, m.stuck, m.want, who >= 0 ? fmt(", solid from %.2f to %.2f", W.sol[who].y0, W.sol[who].yb).c_str() : "");
    }
  }
  for (int k = 0; k < 4; k++) {
    float off = 0;
    l.nearest({fauna.b[k].p.x, fauna.b[k].p.z}, &off);
    o.crossed += fauna.b[k].on && off * side_[k] < 0;
  }
  // a shot some way off
  l.at(std::max(5.f, l.nearest({fauna.b[0].p.x, fauna.b[0].p.z}) - 45), a, b);
  player.toFoot(a, 0);
  for (int k = 0; k < 4; k++) fauna.b[k].fear = 0, fauna.b[k].doing = Fauna::DO_REST, fauna.b[k].t = 3;
  run(.5f);  // the game holds its breath for a moment after such a change
  for (int k = 0; k < 4; k++) fauna.b[k].fear = 0;
  gEvents.push(EV_SHOT, fauna.b[0].p + vec3{25, 0, 0}, 1, -1, 0);
  run(1);
  int run_ = 0;
  for (int k = 0; k < 4 && getenv("LAB_SAY"); k++) printf("  after the shot %d: on %d doing %d fear %.2f, %.0f m from him\n", k, fauna.b[k].on, fauna.b[k].doing, fauna.b[k].fear, len(fauna.b[k].p - hero.p));
  for (int k = 0; k < 4; k++) run_ += fauna.b[k].on && (fauna.b[k].doing == Fauna::DO_FLEE || fauna.b[k].doing == Fauna::DO_LEAP);
  o.together = run_ / 4.f;
  for (int k = 0; k < 4; k++) fauna.b[k].on = fauna.b[k].own = false;
  return o;
}
static void deerShow() {
  for (float v : {40.f, 80.f, 120.f, 160.f}) {
    int crossed = 0, herd = 0;
    float room = 99, all = 0;
    for (int g = 0; g < 5; g++) {
      const Crossing o = crossing(v, g);
      crossed += o.crossed, herd += o.herd, room = std::min(room, o.room), all += o.together / 5;
      if (o.room < 1) printf("  %.0f km/h, herd %d: %.2f m: %s\n", v, g, o.room, o.who.c_str());
    }
    printf("a car at %3.0f km/h: %d of %d deer cross the road before it or after it, room left at least %.2f m; after a shot %.0f%% of them run within a second\n", v, crossed, herd, room, all * 100);
  }
}
}  // namespace lab
