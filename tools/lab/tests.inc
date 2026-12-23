// The tests. Each one is a function that sets a scene, presses keys as a player would and prints what came of it.
namespace lab {
static const float KMH = 3.6f, RAD = PI / 180;

// ---- setting the scene ----------------------------------------------------------
static void quiet() {  // nobody about but the player; it is a dry day
  for (auto &c : cars.v) c.on = false;
  for (auto &a : traffic.ag) a.on = false;
  for (auto &s : traffic.slot) s = 0;
  for (auto &s : traffic.spot) s.car = -1;
  traffic.stray.clear();
  traffic.level = 0;
  for (auto &h : lots.held) h.car = -1;
  for (auto &a : missions.act) a.on = false;
  for (auto &a : missions.host) a.on = false;
  for (auto &n : life.npc) n.on = false;
  for (auto &n : police.a) n.on = false;
  gEnv.hour = 14;
  gEnv.rain = gEnv.wet = gEnv.fog = gEnv.rate = 0;
  hero.dead = hero.busted = false;
  hero.hp = 1;
  hero.heat = 0;
  hero.veh = -1;
  game.mode = Game::PLAY;
  game.in = Input();
}
static void plane() {  // the houses and kerbs are gone: two kilometres of flat asphalt
  for (auto &c : W.cell) c.clear();
  for (auto &c : W.rcell) c.clear();
  for (auto &s : traffic.spot) s.kind = -1;  // nobody parks here
  for (auto &b : traffic.spotBin) b.clear();
}
static int solid(Solid s) {
  const int i = W.sSol.take(1);
  if (W.sSol.top > (int)W.sol.size()) W.sol.resize(W.sSol.top);
  W.mark.resize(W.sol.size(), 0);
  W.sol[i] = s;
  const vec2 r = s.reach();
  for (int b = World::cz(s.cz - r.y - World::PAD); b <= World::cz(s.cz + r.y + World::PAD); b++)
    for (int a = World::cx(s.cx - r.x - World::PAD); a <= World::cx(s.cx + r.x + World::PAD); a++) W.cell[b * World::GX + a].push_back(i);
  return i;
}
static int block(vec3 at, float yaw, float hx, float hz, float h) {  // a solid block of masonry. yaw: where its x side points
  Solid s = {};
  s.t = SOL_BOX;
  s.cx = at.x, s.cz = at.z, s.hx = hx, s.hz = hz, s.cs = cosf(yaw), s.sn = sinf(yaw);
  s.y0 = at.y - 1, s.ya = s.yb = at.y + h;
  s.surf = SF_BRICK;
  s.prop = -1;
  return solid(s);
}
static void unblock(int i) {
  for (auto &q : W.cell) q.erase(std::remove(q.begin(), q.end(), i), q.end());
}
static bool alone = true;  // nobody but the cars of the test: parking lots and the traffic would put theirs on the track
static uint32_t mine[VEH_MAX] = {};
static void own(int i) { mine[i] = cars.v[i].gen; }
static void clean() {
  if (alone) {
    for (auto &c : cars.v)
      if (c.on && mine[c.id] != c.gen) c.on = false;
    for (auto &n : life.npc) n.on = false;
    for (auto &n : police.a) n.on = false;
  }
  memset(game.in.hit, 0, sizeof game.in.hit);
}
static void tick() {
  game.tick(true);
  clean();
}
static int seat(int kind, vec3 p, float yaw, float speed = 0) {  // the player at the wheel
  p.y = W.ground(p.x, p.z, 5).y;
  player.toFoot(p + vec3{0, 0, 6}, yaw);
  for (int q = 0; q < 3; q++) tick();  // the traffic notices that he is somewhere else and starts afresh. Not while the car of the test stands there
  const int i = cars.spawn(kind, p, yaw, VM_PARKED);
  own(i);
  player.enter(i);
  player.wire = 0;
  cars.v[i].v = yawDir(yaw) * speed;
  cars.v[i].mode = VM_SIM;
  for (int w = 0; w < 4; w++) cars.v[i].wv[w] = speed / VEH[kind].wheelR;
  return i;
}
static void key(Key k, bool on) {
  if (on && !game.in.down[k]) game.in.hit[k] = true;
  game.in.down[k] = on;
}
static void hands(float steer, float thr, bool brake = false) {
  key(K_LEFT, steer < 0);
  key(K_RIGHT, steer > 0);
  key(K_UP, thr > 0);
  key(K_DOWN, thr < 0);
  key(K_OLLIE, brake);
}
template <class F>
static float run(float sec, F &&each) {  // until each() says true or the time is up. Returns the seconds that went by
  const int n = (int)lroundf(sec / DT);
  for (int i = 0; i < n; i++) {
    tick();
    if (each()) return (i + 1) * DT;
  }
  return sec;
}
static void run(float sec) {
  run(sec, [] { return false; });
}
static float slip(const Vehicle &c) {  // angle between where the car points and where it goes, degrees
  const float sp = dot(c.v, c.fwd()), sd = dot(c.v, c.right());
  return len(c.v) > 1 ? atan2f(sd, sp) / RAD : 0;
}
static float turnRate(const Vehicle &c) { return -dot(c.w, c.up()); }
static float dentDepth(const Vehicle &c) {
  float m = 0;
  for (const vec3 &d : c.d) m = std::max(m, len(d));
  return m;
}

// ---- how a car drives -------------------------------------------------------------
static void drive(int from, int to) {
  plane();
  printf("%-18s | 0-50 0-100 top | 100-0 m | full lock at 20 m/s: g, deg/s, to 90%% | 30 m/s: g | worst slip | handbrake at 65 km/h for .4 s        and 1 s: turned, slip, km/h left, s until straight | swerve at 80: deg over\n", "car");
  for (int k = from; k < to; k++) {
    const VehSpec &s = VEH[k];
    quiet();
    int i = seat(k, {1000, 0, -800}, PI / 2);
    Vehicle &c = cars.v[i];
    run(1);
    float t50 = 0, t100 = 0, t = 0, top = 0;
    hands(0, 1);
    run(38, [&] {
      t += DT;
      if (!t50 && len(c.v) > 50 / KMH) t50 = t;
      if (!t100 && len(c.v) > 100 / KMH) t100 = t;
      top = std::max(top, len(c.v) * KMH);
      return c.p.z > 850;
    });
    // braking
    quiet();
    i = seat(k, {500, 0, -600}, PI / 2, 100 / KMH);
    Vehicle &b = cars.v[i];
    run(.2f);
    b.v = yawDir(PI / 2) * (100 / KMH);
    const vec3 p0 = b.p;
    hands(0, -1);
    run(12, [&] { return len(b.v) < .5f; });
    const float stop = len(b.p - p0);
    // full lock
    float g[2] = {}, rate = 0, quick = 0, most = 0;
    for (int e = 0; e < 2; e++) {
      const float v = e ? 30 : 20;
      if (s.vmax < v + 3) continue;
      quiet();
      i = seat(k, {900, 0, -300}, PI / 2, v);
      Vehicle &q = cars.v[i];
      run(.3f);
      std::vector<float> w;
      hands(1, 1);
      float sum = 0;
      int n = 0;
      float tt = 0;
      run(2.2f, [&] {
        tt += DT;
        hands(1, len(q.v) < v ? 1 : 0);
        w.push_back(turnRate(q));
        most = std::max(most, fabsf(slip(q)));
        if (tt > 1.2f) sum += turnRate(q) * len(q.v), n++;
        return false;
      });
      g[e] = sum / n / 9.81f;
      if (!e) {
        rate = sum / n / v / RAD;
        for (size_t j = 0; j < w.size() && !quick; j++)
          if (w[j] > .9f * sum / n / v) quick = (j + 1) * DT;
      }
    }
    // handbrake with the wheel turned, then the wheel straight and the throttle down
    struct { float turned, slip, left, home; } hb[2];
    for (int e = 0; e < 2; e++) {
      quiet();
      i = seat(k, {900, 0, 300}, PI / 2, 18);
      Vehicle &h = cars.v[i];
      run(.3f);
      float last = h.yaw(), turned = 0, ms = 0;
      hands(1, 0, true);
      run(e ? 1 : .4f, [&] {
        turned += wrapPi(h.yaw() - last);
        last = h.yaw();
        ms = std::max(ms, fabsf(slip(h)));
        return false;
      });
      const float left = len(h.v) * KMH;
      hands(0, 1);
      const float home = run(4, [&] {
        turned += wrapPi(h.yaw() - last);
        last = h.yaw();
        ms = std::max(ms, fabsf(slip(h)));
        return fabsf(slip(h)) < 5 && fabsf(turnRate(h)) < .15f;
      });
      hb[e] = {turned / RAD, ms, left, home};
    }
    // round something in the road at 80: left, right, straight. How far the tail swings past where it should
    quiet();
    i = seat(k, {900, 0, 300}, PI / 2, 80 / KMH);
    Vehicle &z = cars.v[i];
    run(.3f);
    float over = 0;
    hands(-1, 1);
    run(.45f);
    hands(1, 1);
    run(.55f);
    hands(0, 1);
    run(1.5f, [&] { over = std::max(over, fabsf(slip(z))); return false; });
    const float off = fabsf(wrapPi(z.yaw() - PI / 2)) / RAD;
    printf("%-18s | %4.1f %5.1f %4.0f | %5.1f   | %11.2f %8.0f %8.2f     | %6.2f    | %6.0f     | %4.0f %4.0f %4.0f %4.1f               %4.0f %4.0f %4.0f %4.1f | slip %.0f, off line %.0f\n", s.name, t50, t100, top, stop, g[0], rate, quick,
           g[1], most, hb[0].turned, hb[0].slip, hb[0].left, hb[0].home, hb[1].turned, hb[1].slip, hb[1].left, hb[1].home, over, off);
    fflush(stdout);
  }
}

// ---- what a crash does --------------------------------------------------------------
struct After {
  float health, dent, toe, dv, bang, pull, t100, top;
  bool out, wheel, lamps;
  int gone;
};
// Drives the car on after the crash: how far it runs off a straight line in a hundred metres with the hands off the wheel, and how fast it still is.
static After after(int i, vec3 v0) {
  Vehicle &c = cars.v[i];
  After a = {};
  a.health = c.health;
  a.dent = dentDepth(c);
  for (float t : c.toe) a.toe = std::max(a.toe, fabsf(t) / RAD);
  a.out = hero.veh != i;
  a.wheel = c.broken >> VP_WHEEL_FL & 15;
  for (int p = 0; p < VP_N; p++) a.gone += c.broken >> p & 1;
  a.dv = len(c.v - v0) * KMH;
  plane();
  if (a.out) {
    player.toFoot(c.p + vec3{0, 0, 5}, 0);
    player.enter(i);
    player.wire = 0;
  }
  c.q = qbasis({0, 0, 1}, {0, 1, 0});
  c.p = {700, .3f, -700};
  c.v = c.w = {0, 0, 0};
  hands(0, 0);
  run(.5f);
  const vec3 p0 = c.p, f = c.fwd(), r = c.right();
  float t = 0;
  hands(0, 1);
  run(25, [&] {
    t += DT;
    if (!a.pull && dot(c.p - p0, f) > 100) a.pull = dot(c.p - p0, r);
    if (!a.t100 && len(c.v) > 100 / KMH) a.t100 = t;
    a.top = std::max(a.top, len(c.v) * KMH);
    return a.pull && a.t100;
  });
  return a;
}
static void crash() {
  printf("%-34s | hit    | health | dent  toe  | parts | thrown out | then: 0-100   pull per 100 m\n", "sedan, hands off");
  auto row = [&](const char *what, float kmh, const After &a, float bang) {
    printf("%-34s | %3.0f %3.0f | %5.2f  | %.2f %4.1f%s | %2d    | %s | %6.1f %8.1f m\n", fmt("%s at %.0f km/h", what, kmh).c_str(), a.dv, bang * KMH, a.health, a.dent, a.toe,
           a.wheel ? "*" : " ", a.gone, a.out ? "OUT       " : "          ", a.t100, a.pull);
    fflush(stdout);
  };
  for (float kmh : {15.f, 30.f, 45.f, 60.f, 80.f, 100.f, 130.f, 160.f}) {
    quiet();
    plane();
    block({900, 0, 20}, 0, 30, 4, 12);
    const int i = seat(VK_SEDAN, {900, 0, 16 - 3.2f - kmh / KMH * .4f}, PI / 2, kmh / KMH);
    float bang = 0;
    hands(0, 0);
    vec3 v0 = cars.v[i].v;
    run(1.6f, [&] {
      for (auto &e : gEvents.last)
        if (e.type == EV_CRASH && e.who == i) bang = std::max(bang, e.mag);
      return false;
    });
    row("wall, head on", kmh, after(i, v0), bang);
  }
  for (float deg : {10.f, 20.f, 35.f}) {
    const float kmh = 90;
    quiet();
    plane();
    block({900, 0, 20}, 0, 200, 4, 12);
    const float a = deg * RAD, L = 16 - 1.3f;
    const int i = seat(VK_SEDAN, {760 + 0 * L, 0, 16 - 1.2f - sinf(a) * kmh / KMH * .5f}, a, kmh / KMH);
    hands(0, 1);
    float bang = 0;
    vec3 v0 = cars.v[i].v;
    run(1.8f, [&] {
      for (auto &e : gEvents.last)
        if (e.type == EV_CRASH && e.who == i) bang = std::max(bang, e.mag);
      return false;
    });
    const float left = len(cars.v[i].v) * KMH;
    row(fmt("wall at %.0f deg, keeps %.0f km/h,", deg, left).c_str(), kmh, after(i, v0), bang);
  }
  struct Two {
    const char *what;
    float mine, his, ang, off;
  };
  for (const Two &q : {Two{"parked car from behind", 50, 0, 0, 0}, {"parked car from behind", 90, 0, 0, 0}, {"T-bone into a car", 60, 0, 90, 0}, {"T-bone into a car", 100, 0, 90, 0},
                       {"head on, he does 50", 50, 50, 180, 0}, {"head on, he does 50", 90, 50, 180, 0}, {"head on, half over, he does 60", 70, 60, 180, .9f}}) {
    quiet();
    plane();
    const float D = 20;
    const int o = cars.spawn(VK_SEDAN, {900 + q.off, 0, D}, PI / 2 + q.ang * RAD, VM_SIM);
    own(o);
    cars.v[o].driver = DR_CIVIL;
    const float t = (D - 6) / ((q.mine + q.his) / KMH);
    cars.v[o].p.z = D - 0 * t;
    cars.v[o].v = yawDir(PI / 2 + q.ang * RAD) * (q.his / KMH);
    const int i = seat(VK_SEDAN, {900, 0, 0}, PI / 2, q.mine / KMH);
    hands(0, 1);
    float bang = 0;
    vec3 v0 = cars.v[i].v;
    float keeps = 0, tt = 0;
    run(2.f, [&] {
      cars.v[o].in = VehCtl();
      for (auto &e : gEvents.last)
        if (e.type == EV_CRASH && e.who == i) bang = std::max(bang, e.mag);
      tt += DT;
      if (bang > 0 && keeps == 0 && tt > .2f) keeps = tt + .5f;
      if (keeps > 0 && tt > keeps) return true;
      return false;
    });
    const float left = dot(cars.v[i].v, vec3{0, 0, 1}) * KMH;
    row(fmt("%s, keeps %.0f,", q.what, left).c_str(), q.mine, after(i, v0), bang);
  }
}
// Over a kerb 14 cm high and back down, at several speeds and slants.
static void kerb() {
  printf("%-20s | speed kept | highest wheel off the ground, longest in the air | roll | dent  health  jolt\n", "kerb");
  for (int k : {VK_SEDAN, VK_SPORT, VK_SUV})
    for (float deg : {90.f, 30.f, 10.f})
      for (float kmh : {30.f, 60.f, 100.f}) {
        quiet();
        plane();
        block({900, 0, 0}, 0, 300, 3, CURB);
        const float a = deg * RAD, d = 3 / tanf(a) + 12;
        const int i = seat(k, {900 - (deg < 90 ? 8 / tanf(a) : 0), 0, -8}, a, kmh / KMH);
        Vehicle &c = cars.v[i];
        const float v0 = len(c.v);
        float up = 0, air = 0, t = 0, roll = 0, jolt = 0;
        hands(0, 1);
        run((d + 16 / sinf(a)) / v0, [&] {
          const bool off = !(c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3]);
          t = off ? t + DT : 0;
          air = std::max(air, t);
          up = std::max(up, c.p.y);
          roll = std::max(roll, fabsf(c.right().y));
          jolt = std::max(jolt, player.shake);
          return false;
        });
        printf("%-10s %3.0f km/h %2.0f d | %5.0f %%    | %.2f m %.2f s | %4.1f | %.2f %.2f %.2f\n", VEH[k].name, kmh, deg, 100 * len(c.v) / v0, up, air, asinf(roll) / RAD, dentDepth(c), c.health, jolt);
      }
}
// Full lock at a steady speed, tenth by tenth.
static void lock(int k, float v) {
  quiet();
  plane();
  const int i = seat(k, {900, 0, -300}, PI / 2, v);
  Vehicle &q = cars.v[i];
  run(.3f);
  for (int n = 0; n < 24; n++) {
    run(.1f, [&] {
      hands(1, len(q.v) < v ? 1 : 0);
      return false;
    });
    printf("%.1f s %5.1f km/h turn %5.1f deg/s slip %6.1f steer %.3f gear %d thr %.2f wheel slip %.2f %.2f %.2f %.2f susp %.2f %.2f %.2f %.2f roll %.1f\n", (n + 1) * .1f, len(q.v) * KMH, turnRate(q) / RAD, slip(q), q.steer, q.gear, q.thr, q.slip[0],
           q.slip[1], q.slip[2], q.slip[3], q.susp[0], q.susp[1], q.susp[2], q.susp[3], asinf(q.right().y) / RAD);
  }
}
// One crash looked at closely: what slows the car down afterwards.
static void why(float kmh) {
  quiet();
  plane();
  block({900, 0, 20}, 0, 30, 4, 12);
  const int i = seat(VK_SEDAN, {900, 0, 16 - 3.2f - kmh / KMH * .4f}, PI / 2, kmh / KMH);
  hands(0, 0);
  run(1.6f);
  plane();
  Vehicle &c = cars.v[i];
  c.q = qbasis({0, 0, 1}, {0, 1, 0});
  c.p = {700, .3f, -700};
  c.v = c.w = {0, 0, 0};
  hands(0, 0);
  run(.5f);
  hands(0, 1);
  for (int k = 0; k < 10; k++) {
    run(1);
    int hits = 0;
    float low = 9, push = 0;
    for (auto &h : ::crash.con.hit) hits++, push += h.jt / DT / c.s().mass;
    for (int q = 0; q < gHull[c.kind].n; q++) low = std::min(low, ::crash.sh[i].P[gHull[c.kind].skin[q]].y);
    printf("%2d s: %5.1f km/h gear %d rpm %4.0f thr %.2f, contacts %d (drag %.2f m/s2), lowest node %.3f, pitch %.3f roll %.3f, toe %.3f %.3f %.3f %.3f susp %.2f %.2f %.2f %.2f health %.2f loose %x broken %x\n", k + 1,
           len(c.v) * KMH, c.gear, c.rpm, c.thr, hits, push, low, c.fwd().y, c.right().y, c.toe[0], c.toe[1], c.toe[2], c.toe[3], c.susp[0], c.susp[1], c.susp[2], c.susp[3], c.health, c.loose, c.broken);
  }
}
}  // namespace lab
