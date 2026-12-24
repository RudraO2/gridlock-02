// Fire: how it develops, in pictures and in numbers.
namespace lab {
static vec3 burnSet(vec3 at, float hour, float rain = 0) {  // he stands near a place, nobody else is about
  quiet();
  alone = true;
  W.stream(at, {0, 0, 0}, true);
  at.y = W.ground(at.x, at.z, at.y + 6).y;
  player.toFoot({at.x, W.ground(at.x, at.z + 12, at.y + 5).y, at.z + 12}, 0);
  player.board = false;
  gEnv.hour = hour, gEnv.rain = gEnv.rate = rain, gEnv.wet = rain;
  play(.4f);
  return at;
}
static vec3 nearProp(vec3 at, std::initializer_list<int> kinds) {
  float best = 1e9f;
  vec3 o = at;
  for (const Prop &q : W.props)
    for (int k : kinds)
      if (q.kind == k && !q.broken && len(q.p - at) < best) best = len(q.p - at), o = q.p;
  return o;
}
// lab burn [hour] [scene]: 0 a bottle on the lawn, 1 among rubbish bags, 2 a leaking car and its trail, 3 a row of parked cars, 4 at the foot of a tree, 5 at a newsstand, 6 under an awning
static void burn(float hour, int only, float rain) {
  struct {
    const char *name;
    vec3 at;
    float far, up;
    std::vector<float> when;
  } S[] = {{"lawn", {663, 0, -950}, 11, .30f, {1.5f, 6, 14, 24, 40, 60}},  {"bags", {-177, 0, 615}, 6, .30f, {1, 4, 9, 18, 30, 45}},  {"trail", {796, 0, 640}, 12, .35f, {.5f, 1.2f, 2, 3, 8, 12}},
           {"row", {792, 0, 640}, 11, .30f, {1, 5, 9, 13, 17, 26}},          {"tree", {640, 0, -958}, 13, .16f, {2, 8, 16, 24, 32, 50}}, {"stand", {500, 0, 250}, 9, .25f, {2, 8, 16, 26, 40, 55}},     {"shop", {-190, 0, 1}, 8, .12f, {1, 4, 8, 12, 18, 30}}};
  for (int k = 0; k < 7; k++) {
    if (only >= 0 && k != only) continue;
    vec3 p = burnSet(S[k].at, hour, rain);
    if (k == 1) p = nearProp(p, {PR_GARBAGE}) + vec3{.6f, 0, .3f};
    if (k == 5) p = nearProp(p, {PR_NEWSSTAND}) + vec3{.9f, 0, .9f};
    if (k == 6) {
      float best = 1e9f;
      vec3 o = p;
      for (const Emitter &e : W.emit)
        if (e.kind == EM_AWNING && len(flat(e.p - p)) < best) best = len(flat(e.p - p)), o = {e.p.x, p.y, e.p.z};
      p = o;
    }
    if (k == 4) {
      float best = 1e9f;
      vec3 o = p;
      for (const auto &t : W.tile)
        if (t->state == Tile::LIVE) W.near(p.x, p.z, 40, [&](int, const Solid &q) {
          if (q.tree() && q.prop < 0 && len(vec3{q.cx, q.pt[2].x, q.cz} - p) < best) best = len(vec3{q.cx, q.pt[2].x, q.cz} - p), o = {q.cx + .7f, q.pt[2].x, q.cz};
          return false;
        });
      p = o;
    }
    if (k == 3)
      for (int q = 0; q < 3; q++) {
        const int c = cars.spawn(q == 1 ? VK_SEDAN : q ? VK_VAN : VK_COMPACT, p + vec3{1.4f, 0, (q - 1) * 6.2f}, PI / 2, VM_PARKED);
        own(c);
      }
    p.y = W.ground(p.x, p.z, p.y + 1).y;
    vec3 eye = p + vec3{6, 3, 6};
    const vec3 to = p + vec3{0, k == 4 ? 3.2f : k == 6 ? 1.8f : k == 5 ? 1.2f : .7f, k == 2 ? -4.f : 0};
    if (!vantage(to, S[k].far, eye, S[k].up)) printf("no free sight\n");
    if (k == 2) {
      const int car = cars.spawn(VK_SEDAN, p, -PI / 2, VM_PARKED);
      own(car);
      Vehicle &c = cars.v[car];
      play(.3f);
      fires.leaks(car, 9, 0);  // it rolls on with a hole in its tank and stops
      for (float t = 0; t < 3.2f; t += DT) c.mode = VM_SIM, c.v = {0, c.v.y, -std::min(3.2f, 1.6f * (3.2f - t) + .1f)}, tick();
      run(1.5f);
      arsenal.smash(p + vec3{0, .1f, 1.2f}, 0);
    } else
      arsenal.smash(p + vec3{0, .1f, 0}, 0);
    float t = 0;
    const View look = from(eye, to, 56 * RAD);
    for (float m : S[k].when) {
      while (t < m) play(1 / 60.f), t += 1 / 60.f, gEnv.hour = hour, hero.hp = 1, hero.heat = 0;
      seen = look;
      int hot = 0;
      for (const auto &c : fires.cell) hot += c.used && c.out;
      printf("%5.1f s: %d squares burn, %d burnt, %d things, %d hearths, %d particles: ", t, fires.burning, hot, fires.lit, (int)fx.hearth.size(), (int)fx.ps.size());
      bare(fmt("burn_%s_%02.0f_%04.0f", S[k].name, hour, m * 10));
    }
    alone = true;
  }
}
// ---- in numbers ----
struct Burnt {
  int most = 0, all = 0, parts = 0;  // squares that burnt at once and altogether, particles at most
  float out = 0, far = 0;            // seconds until nothing burnt any more, how far from its beginning it came
  float tick = 0, quads = 0;         // one step of the fires and one picture of them when it was at its worst, milliseconds
};
static Burnt burnDown(vec3 at, float wet, int bottles, float limit) {
  at = burnSet(at, 14, wet);
  for (int i = 0; i < bottles; i++) arsenal.smash(at + vec3{(i % 5) * 3.f, .1f, (i / 5) * 3.f}, 0);
  Burnt o;
  static Fires keep;
  bool measured = false;
  float t = 0;
  o.out = run(limit, [&] {
    hero.hp = 1, hero.heat = 0, t += DT;
    gEnv.rain = gEnv.rate = gEnv.wet = wet;
    o.most = std::max(o.most, fires.burning);
    if (!measured && t > 3) {
      measured = true, keep = fires;
      const auto marks = fx.marks;
      const auto hearth = fx.hearth;
      double t0 = gwNow();
      for (int k = 0; k < 240; k++) fires.step(DT);
      o.tick = (float)(gwNow() - t0) / 240 * 1000;
      fires = keep, fx.marks = marks, fx.hearth = hearth;
      static Snap now;
      now = Snap(), now.t = gTime, now.pos = at;
      for (int k = 0; k < 90; k++) fx.step(now, 1 / 60.f);
      const View v = from(at + vec3{14, 5, 14}, at);
      t0 = gwNow();
      for (int k = 0; k < 40; k++) fx.emitQuads(v, now);
      o.quads = (float)(gwNow() - t0) / 40 * 1000;
      o.parts = (int)fx.ps.size();
      if (getenv("LAB_SAY")) printf("%d burn: %.4f ms a tick, %.3f ms a picture, %d particles, %d quads\n", fires.burning, o.tick, o.quads, o.parts, (int)R.parts.size() / 6);
    }
    return t > 1 && !fires.burning && !fires.lit;
  });
  for (const auto &c : fires.cell)
    if (c.used && c.out) o.all++, o.far = std::max(o.far, len(flat(c.p() - at)));
  return o;
}
// Seconds until a car catches fire that stands with its side so many metres from where a bottle breaks; 99: it does not
static float toCar(float d) {
  const vec3 at = burnSet({796, 0, 640}, 14);
  const int i = cars.spawn(VK_SEDAN, at + vec3{d + VEH[VK_SEDAN].half.z, 0, 0}, PI / 2, VM_PARKED);
  own(i);
  run(.3f);
  arsenal.smash(at + vec3{0, .1f, 0}, 0);
  const float t = run(30, [&] { return hero.hp = 1, hero.heat = 0, cars.v[i].fireT > 0; });
  return t < 29.9f ? t : 99;
}
static float trailSpeed(float &toTank) {  // how fast flames run along a trail of petrol, metres a second, and seconds until the car at its end burns
  const vec3 at = burnSet({796, 0, 640}, 14);
  const int i = cars.spawn(VK_SEDAN, at + vec3{0, 0, -14}, -PI / 2, VM_PARKED);
  own(i);
  run(.3f);
  for (float z = 0; z < 12.5f; z += .25f) fires.pour(at + vec3{0, 0, -z}, .06f, 0);
  fires.leaks(i, 20, 0);
  run(1.5f);
  fires.light(at, 1, 0);
  const float t = run(20, [&] { const Fires::Cell *c = fires.find(at + vec3{0, 0, -11}); return hero.hp = 1, hero.heat = 0, c && c->lit; });
  toTank = run(20, [&] { return hero.hp = 1, hero.heat = 0, cars.v[i].fireT > 0; });
  return 11 / t;
}
// Somebody stands so many metres from where a bottle breaks. What becomes of him.
struct Singed {
  float left = 1, ran = 0;  // health after a quarter of a minute, how far he got
  bool caught = false, rolled = false;
};
static Singed singed(float d, int n, const std::function<void(const Life::Npc &, float)> &each = [](const Life::Npc &, float) {}) {
  const vec3 at = burnSet(n & 1 ? vec3{792, 0, 640} : vec3{792, 0, 628}, 14);
  const int k = stand(at + yawDir(n * 1.3f) * d, n);
  const int id = life.npc[k].id;
  life.npc[k].puppet = false, life.npc[k].mode = Life::M_WALK, life.npc[k].stopT = 9;
  tick();
  const vec3 from_ = life.npc[k].p;
  arsenal.smash(at + vec3{0, .1f, 0}, 0);
  Singed o;
  float t = 0;
  run(15, [&] {
    const auto &q = life.npc[k];
    hero.hp = 1, hero.heat = 0, t += DT;
    if (!q.on || q.id != id) return true;
    o.left = q.hp, o.ran = std::max(o.ran, len(flat(q.p - from_)));
    o.caught |= fires.alight[k] > 0, o.rolled |= o.caught && q.mode == Life::M_DIVE;
    each(q, t);
    return false;
  });
  dummy = -1;
  return o;
}
// lab singe [hour]: somebody whose clothes burn, from close by
static void singe(float hour) {
  for (int n = 0; n < 2; n++) {
    int shots = 0;
    singed(n ? 1.9f : .8f, n, [&](const Life::Npc &q, float t) {
      if (shots >= 6 || t < .35f + shots * .75f) return;
      gEnv.hour = hour;
      game.advance(1 / 60.f, true);
      const vec3 f = yawDir(q.yaw + .8f);
      seen = from(q.p + f * 3.4f + vec3{0, 1.5f, 0}, q.p + vec3{0, .85f, 0}, 50 * RAD);
      printf("%.1f s, health %.2f, mode %d, alight %.1f: ", t, q.hp, (int)q.mode, fires.alight[&q - life.npc]);
      bare(fmt("singe%d_%02.0f_%d", n, hour, shots++));
    });
  }
}
}  // namespace lab
