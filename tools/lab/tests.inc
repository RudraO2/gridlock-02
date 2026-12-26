// The tests. Each one is a function that sets a scene, presses keys as a player would and prints what came of it.
namespace lab {
static const float KMH = 3.6f, RAD = PI / 180;
// Seconds this thread has worked. What other programs do meanwhile does not count, so whatever is measured with it may run beside them.
static double busy() {
  timespec t;
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
  return t.tv_sec + t.tv_nsec * 1e-9;
}

// ---- setting the scene ----------------------------------------------------------
static void quiet() {  // nobody about but the player; it is a dry day
  crunch.leave(true);
  for (auto &c : cars.v) c.on = false;
  for (auto &a : traffic.ag) a.on = false;
  for (auto &s : traffic.slot) s = 0;
  for (auto &s : traffic.spot) s.car = -1;
  traffic.stray.clear();
  traffic.level = 0;
  for (auto &h : lots.held) h.car = -1;
  for (auto &a : missions.act) a.on = false;
  for (auto &a : missions.host) a.on = false;
  for (auto &n : life.npc) n.on = false, n.rag = -1;
  for (auto &n : police.a) n.on = false, n.rag = -1;
  std::fill(std::begin(life.ragOf), std::end(life.ragOf), -1), std::fill(std::begin(police.ragOf), std::end(police.ragOf), -1);
  fires.clear(), fires.scar.clear(), fx.hearth.clear();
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
static int dummy = -1;  // the one passer-by who may stay (his id); -2: the police may
static void own(int i) { mine[i] = cars.v[i].gen; }
static void clean() {
  if (alone) {
    for (auto &c : cars.v)
      if (c.on && mine[c.id] != c.gen && !crunch.owns(c)) c.on = false;  // the derby is always there in the evening, near its bowl
    for (int i = 0; i < NPC_N; i++)
      if (life.npc[i].on && life.npc[i].id != dummy) life.npc[i].on = false;
    if (dummy != -2)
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
struct Road {
  float t50, t100, top, stop;       // seconds to 50 and to 100 km/h, top speed, metres from 100 to a stand
  float g[2], rate, quick, most;    // full lock at 20 and 30 m/s: sideways g; degrees a second, seconds until nine tenths of it, the worst slip
  struct { float turned, slip, left, home; } hb[2];  // the handbrake for .4 s and for 1 s: degrees turned, worst slip, km/h left, seconds until it runs straight again
  float over, off;                  // round something in the road at 80: how far the tail swings, how far off the line it ends
  float roll, dive, squat, rock;    // degrees the body leans in a bend, goes down at the front under the brakes and at the back under power; seconds until it stands still after a stop
  float loose, lift;                // out of a tight corner with the throttle down: how far the tail comes round; and when he takes his foot off in the middle of a bend
};
static Road road(int k) {
  Road o = {};
  const VehSpec &s = VEH[k];
  plane();
  quiet();
  int i = seat(k, {1000, 0, -800}, PI / 2);
  Vehicle &c = cars.v[i];
  run(1);
  auto pitch = [](const Vehicle &q) { return asinf(clampf(q.fwd().y, -1, 1)) / RAD; };
  float t = 0;
  const float flat0 = pitch(c);
  hands(0, 1);
  run(38, [&] {
    t += DT;
    if (t < 3) o.squat = std::max(o.squat, pitch(c) - flat0);
    if (!o.t50 && len(c.v) > 50 / KMH) o.t50 = t;
    if (!o.t100 && len(c.v) > 100 / KMH) o.t100 = t;
    o.top = std::max(o.top, len(c.v) * KMH);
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
  run(12, [&] {
    o.dive = std::max(o.dive, flat0 - pitch(b));
    return len(b.v) < .5f;
  });
  o.stop = len(b.p - p0);
  hands(0, 0);
  t = 0;
  run(4, [&] {
    t += DT;
    if (fabsf(pitch(b) - flat0) > .15f) o.rock = t;
    return false;
  });
  // full lock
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
      o.most = std::max(o.most, fabsf(slip(q)));
      if (tt > 1.2f) sum += turnRate(q) * len(q.v), n++, o.roll += e ? 0 : asinf(clampf(-q.right().y, -1, 1)) / RAD;
      return false;
    });
    o.g[e] = sum / n / 9.81f;
    if (!e) {
      o.roll = fabsf(o.roll) / n;
      o.rate = sum / n / v / RAD;
      for (size_t j = 0; j < w.size() && !o.quick; j++)
        if (w[j] > .9f * sum / n / v) o.quick = (j + 1) * DT;
    }
  }
  // handbrake with the wheel turned, then the wheel straight and the throttle down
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
    o.hb[e] = {turned / RAD, ms, left, home};
  }
  // out of a tight corner: half a turn at 40 km/h, then everything the engine has. And a bend at 90 in which he takes his foot off
  for (int e = 0; e < 2; e++) {
    quiet();
    i = seat(k, {900, 0, 300}, PI / 2, (e ? 90 : 40) / KMH);
    Vehicle &h = cars.v[i];
    run(.3f);
    hands(1, e ? 1 : 0);
    run(.7f);
    hands(1, e ? 0 : 1);
    run(1.3f, [&] {
      float &m = e ? o.lift : o.loose;
      m = std::max(m, fabsf(slip(h)));
      return false;
    });
  }
  // round something in the road at 80: left, right, straight. How far the tail swings past where it should
  quiet();
  i = seat(k, {900, 0, 300}, PI / 2, 80 / KMH);
  Vehicle &z = cars.v[i];
  run(.3f);
  hands(-1, 1);
  run(.45f);
  hands(1, 1);
  run(.55f);
  hands(0, 1);
  run(1.5f, [&] { o.over = std::max(o.over, fabsf(slip(z))); return false; });
  o.off = fabsf(wrapPi(z.yaw() - PI / 2)) / RAD;
  hands(0, 0);
  return o;
}
static void ridden();
static void drive(int from, int to) {
  printf("%-18s | 0-50 0-100 top | 100-0 m | full lock at 20 m/s: g, deg/s, to 90%% | 30 m/s: g | worst slip | handbrake at 65 km/h for .4 s        and 1 s: turned, slip, km/h left, s until straight | swerve at 80: deg over\n", "car");
  std::string body;
  for (int k = from; k < to; k++) {
    const Road o = road(k);
    printf("%-18s | %4.1f %5.1f %4.0f | %5.1f   | %11.2f %8.0f %8.2f     | %6.2f    | %6.0f     | %4.0f %4.0f %4.0f %4.1f               %4.0f %4.0f %4.0f %4.1f | slip %.0f, off line %.0f\n", VEH[k].name, o.t50, o.t100, o.top, o.stop, o.g[0], o.rate, o.quick,
           o.g[1], o.most, o.hb[0].turned, o.hb[0].slip, o.hb[0].left, o.hb[0].home, o.hb[1].turned, o.hb[1].slip, o.hb[1].left, o.hb[1].home, o.over, o.off);
    body += fmt("%-18s | %5.1f %5.1f %5.1f %5.1f | %5.0f %5.0f\n", VEH[k].name, o.roll, o.dive, o.squat, o.rock, o.loose, o.lift);
    fflush(stdout);
  }
  printf("%-18s | rolls, dives, squats, degrees; still after s | tail out of a corner under power, and when he lifts in a bend, degrees\n%s", "", body.c_str());
  if (to - from > 1) ridden();
}

// The same for two wheels.
struct Saddle {
  float t50, t100, top, stop, g, lean, quick;  // seconds to 50 and to 100, km/h, metres from 80 to a stand, sideways g and degrees of lean in a bend at 60, seconds until it leans nine tenths of that
  bool up;                                     // still in the saddle after all this
};
static Saddle saddle(int k) {
  Saddle o = {};
  plane();
  quiet();
  int i = seat(k, {1000, 0, -800}, PI / 2);
  run(1);
  float t = 0;
  hands(0, 1);
  run(24, [&] {
    Vehicle &c = cars.v[i];
    t += DT;
    if (!o.t50 && len(c.v) > 50 / KMH) o.t50 = t;
    if (!o.t100 && len(c.v) > 100 / KMH) o.t100 = t;
    o.top = std::max(o.top, len(c.v) * KMH);
    return c.p.z > 850;
  });
  o.up = hero.riding();
  const float v = std::min(60 / KMH, VEH[k].vmax * .8f);
  quiet();
  i = seat(k, {500, 0, -600}, PI / 2, std::min(80 / KMH, VEH[k].vmax * .9f));
  run(.4f);
  const vec3 p0 = cars.v[i].p;
  hands(0, -1);
  run(12, [&] { return len(cars.v[i].v) < .5f; });
  o.stop = len(cars.v[i].p - p0);
  o.up &= hero.riding();
  quiet();
  i = seat(k, {900, 0, -300}, PI / 2, v);
  Vehicle &q = cars.v[i];
  run(.4f);
  std::vector<float> w;
  float sum = 0, last = q.yaw();
  int n = 0;
  t = 0;
  run(2.5f, [&] {
    t += DT;
    hands(1, len(q.v) < v ? 1 : 0);
    w.push_back(fabsf(q.lean));
    const float r = fabsf(wrapPi(q.yaw() - last)) / DT;
    last = q.yaw();
    if (t > 1.4f) sum += r * len(q.v), n++, o.lean += fabsf(q.lean) / RAD;
    return false;
  });
  o.g = sum / n / 9.81f, o.lean /= n;
  for (size_t j = 0; j < w.size() && !o.quick; j++)
    if (w[j] > .9f * o.lean * RAD) o.quick = (j + 1) * DT;
  o.up &= hero.riding();
  hands(0, 0);
  return o;
}
static void ridden() {
  printf("%-18s | 0-50 0-100  top | 80-0 m | bend at 60 km/h: g, lean, s to nine tenths\n", "two wheels");
  for (int k = VK_SPORTBIKE; k < VK_N; k++) {
    const Saddle o = saddle(k);
    printf("%-18s | %4.1f %5.1f %4.0f | %6.1f | %4.2f %4.0f %5.2f  %s\n", VEH[k].name, o.t50, o.t100, o.top, o.stop, o.g, o.lean, o.quick, o.up ? "" : "HE FELL OFF");
  }
}

// ---- what a crash does --------------------------------------------------------------
struct After {
  float health, dent, toe, dv, bang, pull, t100, top, left;  // left: km/h just after the crash
  bool out, wheel;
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
// A car runs into a wall at so many km/h, square on or at a slant, and is driven on.
static After wall(int kind, float kmh, float deg = 90) {
  quiet();
  plane();
  const bool square = deg > 89;
  block({900, 0, 20}, 0, square ? 30 : 200, 4, 12);
  const float a = deg * RAD;
  const int i = square ? seat(kind, {900, 0, 16 - VEH[kind].half.x - .9f - kmh / KMH * .4f}, PI / 2, kmh / KMH) : seat(kind, {760, 0, 16 - 1.2f - sinf(a) * kmh / KMH * .5f}, a, kmh / KMH);
  float bang = 0;
  hands(0, square ? 0 : 1);
  const vec3 v0 = cars.v[i].v;
  run(square ? 1.6f : 1.8f, [&] {
    for (auto &e : gEvents.last)
      if (e.type == EV_CRASH && e.who == i) bang = std::max(bang, e.mag);
    return false;
  });
  const float left = len(cars.v[i].v) * KMH;
  After o = after(i, v0);
  o.bang = bang * KMH, o.left = left;
  return o;
}
static void crash() {
  printf("%-34s | hit    | health | dent  toe  | parts | thrown out | then: 0-100   pull per 100 m\n", "sedan, hands off");
  auto row = [&](const char *what, float kmh, const After &a) {
    printf("%-34s | %3.0f %3.0f | %5.2f  | %.2f %4.1f%s | %2d    | %s | %6.1f %8.1f m\n", fmt("%s at %.0f km/h", what, kmh).c_str(), a.dv, a.bang, a.health, a.dent, a.toe,
           a.wheel ? "*" : " ", a.gone, a.out ? "OUT       " : "          ", a.t100, a.pull);
    fflush(stdout);
  };
  for (float kmh : {15.f, 30.f, 45.f, 60.f, 80.f, 100.f, 130.f, 160.f}) row("wall, head on", kmh, wall(VK_SEDAN, kmh));
  for (float deg : {10.f, 20.f, 35.f}) {
    const After a = wall(VK_SEDAN, 90, deg);
    row(fmt("wall at %.0f deg, keeps %.0f km/h,", deg, a.left).c_str(), 90, a);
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
    After a = after(i, v0);
    a.bang = bang * KMH;
    row(fmt("%s, keeps %.0f,", q.what, left).c_str(), q.mine, a);
  }
}
// Over a kerb 14 cm high and back down, at several speeds and slants.
struct Hop {
  float kept, up, air, roll, dent, health, jolt;  // share of the speed, metres off the ground, seconds in the air, degrees
};
static Hop overKerb(int k, float deg, float kmh) {
  quiet();
  plane();
  block({900, 0, 0}, 0, 300, 3, CURB);
  const float a = deg * RAD, d = 3 / tanf(a) + 12;
  const int i = seat(k, {900 - (deg < 90 ? 8 / tanf(a) : 0), 0, -8}, a, kmh / KMH);
  Vehicle &c = cars.v[i];
  const float v0 = len(c.v);
  Hop o = {};
  float t = 0;
  hands(0, 1);
  run((d + 16 / sinf(a)) / v0, [&] {
    const bool off = !(c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3]);
    t = off ? t + DT : 0;
    o.air = std::max(o.air, t);
    o.up = std::max(o.up, c.p.y);
    o.roll = std::max(o.roll, asinf(std::min(1.f, fabsf(c.right().y))) / RAD);
    o.jolt = std::max(o.jolt, player.shake);
    return false;
  });
  o.kept = len(c.v) / v0, o.dent = dentDepth(c), o.health = c.health;
  hands(0, 0);
  return o;
}
static void kerb() {
  printf("%-20s | speed kept | highest wheel off the ground, longest in the air | roll | dent  health  jolt\n", "kerb");
  for (int k : {VK_SEDAN, VK_SPORT, VK_SUV})
    for (float deg : {90.f, 30.f, 10.f})
      for (float kmh : {30.f, 60.f, 100.f}) {
        const Hop o = overKerb(k, deg, kmh);
        printf("%-10s %3.0f km/h %2.0f d | %5.0f %%    | %.2f m %.2f s | %4.1f | %.2f %.2f %.2f\n", VEH[k].name, kmh, deg, 100 * o.kept, o.up, o.air, o.roll, o.dent, o.health, o.jolt);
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

// ---- what a gun does -------------------------------------------------------------------
static void look(vec3 p) {  // the view turns to p at once
  if (len(player.camEye - hero.p) > 25) player.camEye = hero.p + vec3{0, 1.7f, 0};  // ticks alone leave the eye where he was before he was set down here
  const vec3 d = norm(p - player.camEye);
  player.camDir = d;
  mcam.yaw = atan2f(d.z, d.x);
  mcam.pitch = -asinf(clampf(d.y, -1, 1));
  hero.look = d;
}
static int stand(vec3 p, float yaw) {
  p.y = W.ground(p.x, p.z, 5).y;
  const int k = life.eject(p, yaw, player.look);
  dummy = life.npc[k].id;
  for (int q = 0; q < 900 && life.npc[k].rag >= 0; q++) tick();  // he starts on the ground
  life.npc[k].p = p;
  life.npc[k].yaw = yaw;
  life.npc[k].puppet = true;
  life.npc[k].mode = Life::M_PUPPET;
  return k;
}
// A gun against somebody who stands d metres off, N times: shots and time until he is down, and how much of what is fired meets him.
enum { AT_CHEST, AT_HEAD, WALKING };
struct Fight {
  float shots, secs, hits;  // each mean; hits: share of the shots
  int down;
};
static Fight fight(int w, float d, int way, int N) {
  const WeaponSpec &s = ARMS[w];
  Fight o = {};
  float hits = 0;
  for (int n = 0; n < N; n++) {
    quiet();
    player.toFoot({900, 0, -300}, 0);
    tick();
    hero.has[w] = true;
    hero.ammo[w] = s.cap;
    hero.clip[w] = s.mag;
    player.choose(w);
    const int k = stand({900 + d, 0, -300}, PI);
    const int id = life.npc[k].id;
    auto aimed = [&] {
      player.camEye = hero.p + vec3{-1.6f, 1.75f, .5f};
      look(way == AT_HEAD && life.npc[k].rag < 0 ? life.npc[k].p + vec3{0, 1.68f, 0} : player.chestOf(k));
      game.in.down[K_AIM] = true;
    };
    for (int q = 0; q < 70; q++) aimed(), tick();
    float t = 0;
    const int a0 = hero.ammo[w];
    float hp = life.npc[k].hp;
    while (life.npc[k].on && life.npc[k].id == id && life.npc[k].hp > 0 && t < 9) {
      aimed();
      if (way == WALKING) key(K_UP, fmodf(t, 1.2f) < .6f), key(K_DOWN, fmodf(t, 1.2f) >= .6f);
      const bool ready = player.fireT <= 0 && player.loadT < 0;
      game.in.down[K_FIRE] = s.automatic || ready;
      game.in.hit[K_FIRE] = ready;
      const int a1 = hero.ammo[w];
      game.tick(true);
      clean();
      t += DT;
      if (hero.ammo[w] < a1 && getenv("LAB_SAY") && !n) printf("\n  %.2f s hp %.2f -> %.2f npc %.2f %.2f %.2f v %.2f mode %d rag %d over %d aimAt %.2f %.2f %.2f gap %.4f cone %.4f", t, hp, life.npc[k].hp, life.npc[k].p.x, life.npc[k].p.y, life.npc[k].p.z, len(life.npc[k].v), (int)life.npc[k].mode, life.npc[k].rag, player.over, player.aimAt.x, player.aimAt.y, player.aimAt.z, player.gap, player.cone());
      if (hero.ammo[w] < a1 && life.npc[k].hp < hp) hits++;
      hp = life.npc[k].hp;
    }
    o.down += !(life.npc[k].hp > 0);
    o.shots += a0 - hero.ammo[w];
    o.secs += t;
    key(K_FIRE, false), key(K_UP, false), key(K_DOWN, false), key(K_AIM, false);
  }
  o.hits = hits / std::max(1.f, o.shots);
  o.shots /= N, o.secs /= N;
  dummy = -1;
  return o;
}
static void arms() {
  plane();
  printf("%-16s | mag, reload s | then for each distance: shots to put him down, seconds, share of shots that hit; aimed at the chest, standing | at the head from 15 m | walking, 15 m\n", "");
  const float D[] = {4, 12, 25, 50, 90, 15, 15};
  for (int w = WP_PISTOL; w < WP_N; w++) {
    const WeaponSpec &s = ARMS[w];
    if (s.kind != WK_GUN) continue;
    printf("%-16s | %2d %4.1f |", s.name, s.mag, w == WP_SHOTGUN ? s.reload * s.mag : s.reload);
    for (int e = 0; e < 7; e++) {
      const Fight o = fight(w, D[e], e == 5 ? AT_HEAD : e == 6 ? WALKING : AT_CHEST, 12);
      if (o.down == 12)
        printf(" %s%.0f m: %.1f %.2fs %.0f%%", e > 4 ? "| " : "", D[e], o.shots, o.secs, 100 * o.hits);
      else
        printf(" %s%.0f m: %d of 12 down, %.0f%%", e > 4 ? "| " : "", D[e], o.down, 100 * o.hits);
      fflush(stdout);
    }
    printf("\n");
  }
}
}  // namespace lab
namespace lab {
// The long rifle in a real street: do those far down the road fall when they are hit, and stay?
static void far() {
  quiet();
  alone = false;
  player.toFoot({500, W.ground(500, 250, 5).y, 250}, -PI / 2);
  for (int q = 0; q < 240; q++) tick();
  hero.has[WP_SNIPER] = true, hero.ammo[WP_SNIPER] = 40, hero.clip[WP_SNIPER] = 5;
  player.choose(WP_SNIPER);
  int shots = 0, fell = 0, stay = 0;
  float mean = 0;
  for (int n = 0; n < 12; n++) {
    int f = -1;
    float best = 0;
    player.camEye = hero.p + vec3{0, 1.62f, 0};
    for (int i = 0; i < FAR_N; i++)
      if (life.fig[i].link >= 0) {
        const vec3 p = life.figAt(i) + vec3{0, 1.1f, 0}, e = p - player.camEye;
        const float L = len(e);
        if (L > best && Player::trace(player.camEye, e / L, 400, 0, -1).fig == i) best = L, f = i;
      }
    if (f < 0) break;
    const int id = life.fig[f].id;
    player.scope = 1;
    game.in.down[K_AIM] = true;
    for (int q = 0; q < 40; q++) {
      player.camEye = hero.p + vec3{0, 1.62f, 0};
      if (life.fig[f].link >= 0 && life.fig[f].id == id) look(life.figAt(f) + vec3{0, 1.1f, 0});
      tick();
    }
    player.fireT = 0, player.loadT = -1, hero.clip[WP_SNIPER] = 5;
    player.camEye = hero.p + vec3{0, 1.62f, 0};
    if (life.fig[f].link >= 0) look(life.figAt(f) + vec3{0, 1.1f, 0});
    game.in.hit[K_FIRE] = true;
    game.tick(true);
    memset(game.in.hit, 0, sizeof game.in.hit);
    shots++;
    int who = -1;
    for (int q = 0; q < NPC_N; q++)
      if (life.npc[q].on && life.npc[q].id == id) who = q;
    const bool hit = who >= 0 && life.npc[who].hp <= 0;
    fell += hit;
    mean += best;
    for (int q = 0; q < 360; q++) tick();
    const bool there = hit && life.npc[who].on && life.npc[who].id == id;
    stay += there;
    printf("  %.0f m%s: %s%s\n", best, who < 0 ? " (nobody there)" : "", hit ? "down" : "missed", hit ? there ? ", still lies there after 3 s" : ", but has vanished" : "");
  }
  printf("%d shots at figures, %.0f m away on average: %d fell, %d still there after 3 s\n", shots, mean / std::max(1, shots), fell, stay);
  alone = true;
}
}  // namespace lab
namespace lab {
// What happens at so many stars: he stands in the street and does nothing, runs, or shoots at whoever he sees. Several goes each.
enum { STANDS, RUNS, SHOOTS, CROUCHES };
struct Siege {
  float first = 0, end = 0;  // seconds until they are there, and until it is over; means
  int goes = 0, dead = 0, busted = 0, kills = 0, most = 0, gas = 0, loads = 0;
  float all = 0;  // seconds of all goes together
  std::map<int, int> arms;
};
static Siege stand_off(int st, int way, int goes, float T = 150) {
  float first = 0, end = 0;
  int dead = 0, busted = 0, kills = 0, most = 0, gas = 0, loads = 0;
  std::map<int, int> seen_;
    for (int g = 0; g < goes; g++) {
      quiet();
      alone = false;
      dummy = -2;
      gFallen.clear();
      police.clear();
      police.gasT = 0;
      for (auto &q : police.u) q.on = false;
      const vec3 at = g & 1 ? vec3{796, 0, 640} : vec3{270, 0, 250};
      W.stream(at, {0, 0, 0}, true);
      player.toFoot({at.x, W.ground(at.x, at.z, 5).y, at.z}, 0);
      traffic.level = .4f;
      for (int q = 0; q < 60; q++) tick();
      hero.has[WP_RIFLE] = true, hero.ammo[WP_RIFLE] = 300, hero.clip[WP_RIFLE] = 30, hero.hp = 1, hero.armor = 0;
      if (way > 1) player.choose(WP_RIFLE);
      police.raise((float)st, st);
      float t = 0, met = 0;
      bool out[LAW_N] = {};
      while (t < T && !hero.dead && !hero.busted) {
        hero.heat = std::max(hero.heat, st - .4f);
        police.unseen = 0;
        police.last = hero.p;
        hands(0, 0);
        if (way == 1) {
          key(K_UP, true);
          key(K_MANUAL, hero.stamina > .3f);
          mcam.yaw += sinf(t * .4f) * .006f;
          hero.look = yawDir(mcam.yaw);
        }
        key(K_X, way == 3);
        if (way > 1) {
          int b = -1;
          float bd = 60;
          for (int k = 0; k < LAW_N; k++)
            if (police.a[k].on && !police.a[k].out)
              if (const float d = len(police.a[k].p - hero.p); d < bd && W.clear(hero.p + vec3{0, 1.5f, 0}, police.a[k].p + vec3{0, 1.2f, 0})) bd = d, b = k;
          player.camEye = hero.p + vec3{0, 1.7f, 0};
          if (b >= 0) look(player.chestOf(NPC_N + b) + police.r.dir() * .22f);
          game.in.down[K_AIM] = true;
          game.in.down[K_FIRE] = b >= 0 && fmodf(t, .75f) < .34f;  // bursts, and he is no machine
        }
        tick();
        if (police.tick % 20 == 0) W.stream(hero.p, hero.v, true);
        t += DT;
        int n = 0;
        for (int k = 0; k < LAW_N; k++) {
          const Actor &q = police.a[k];
          if (!q.on) out[k] = false;
          if (q.on && q.out && !out[k]) out[k] = true, kills++;
          n += q.on && !q.out;
          if (q.on && !q.out && len(q.p - hero.p) < 30) {
            if (!met) met = t;
            if (police.tick % 120 == 0) seen_[q.weapon]++;
          }
          loads += q.on && q.load > 0 && police.tick % 120 == 0;
        }
        most = std::max(most, n);
        gas += !arsenal.clouds.empty() && police.tick % 120 == 0;
      }
      first += met;
      end += t;
      dead += hero.dead;
      busted += hero.busted;
      hero.dead = hero.busted = false;
      hero.deadT = 0;
      key(K_AIM, false), key(K_FIRE, false), key(K_X, false), key(K_MANUAL, false), hands(0, 0);
    }
  alone = true;
  dummy = -1;
  Siege o;
  o.first = first / goes, o.end = end / goes, o.all = end, o.goes = goes, o.dead = dead, o.busted = busted, o.kills = kills, o.most = most, o.gas = gas, o.loads = loads, o.arms = seen_;
  return o;
}
static void law(int st, int goes) {
  static const char *WAY[] = {"stands still", "runs about", "shoots back, rifle", "shoots back, crouched"};
  for (int way = 0; way < 4; way++) {
    const Siege o = stand_off(st, way, goes);
    printf("%d stars, %-22s | met after %4.1f s | over after %5.1f s: %d dead, %d cuffed, %d still standing | %.1f officers down a minute, at most %d there | gas %.0f s | loading %.0f s |", st, WAY[way], o.first, o.end, o.dead, o.busted, goes - o.dead - o.busted, o.kills * 60 / o.all, o.most, (float)o.gas / goes, (float)o.loads / goes);
    int all = 0;
    for (auto &q : o.arms) all += q.second;
    for (auto &q : o.arms) printf(" %s %d%%", ARMS[q.first].name, 100 * q.second / std::max(1, all));
    printf("\n");
    fflush(stdout);
  }
}
}  // namespace lab
namespace lab {
// A pursuit: he drives away through the real streets at so many stars, along the roads and as fast as a decent player would. What do they manage, and how much
// is left of his car?
struct Pursuit {
  float secs, km, kmh, health, hurt, near_, bumps, shots, stopped;  // health: what is left of the car, hurt: what he has lost, 0..1; near_: cruisers within 40 m; bumps and shots a minute
  int goes, dead, busted, wreck, units;
};
static Pursuit pursuit(int st, int goes, int kind, float T = 120) {
  float dist = 0, secs = 0, health = 0, near_ = 0, hit = 0, shotsAt = 0, block = 0, stopped = 0, hurt = 0;
  int dead = 0, busted = 0, wreck = 0, lost = 0, units = 0;
  for (int g = 0; g < goes; g++) {
    quiet();
    alone = false;
    dummy = -2;
    police.clear();
    for (auto &q : police.u) q.on = false;
    const vec3 at = g % 3 == 0 ? vec3{796, 0, 640} : g % 3 == 1 ? vec3{270, 0, 250} : vec3{1140, 0, -200};
    W.stream(at, {0, 0, 0}, true);
    traffic.level = .4f;
    const int i = seat(kind, at, -PI / 2);
    Vehicle &c = cars.v[i];
    c.stolen = true;
    hero.hp = 1, hero.armor = 0;
    police.raise((float)st, st);
    Pilot me;
    vec3 to = at;
    float t = 0, stuckT = 0, toT = 0, free_ = 0;
    vec3 was = c.p;
    while (t < T && !hero.dead && !hero.busted && hero.veh == i && !c.wrecked) {
      hero.heat = std::max(hero.heat, st - .4f);
      if ((toT -= DT) <= 0 || len(flat(to - c.p)) < 45) {  // on to some place three to six hundred metres on, not back the way he came
        toT = 30;
        for (int q = 0; q < 12; q++) {
          std::vector<int> ln;
          gMap.around(c.p + turned(norm(flat(c.v) + flat(c.fwd())), police.r.r(-1.2f, 1.2f)) * police.r.r(300, 600), 60, ln);
          if (ln.empty()) continue;
          to = gMap.at(ln[0], gMap.lane[ln[0]].len * .5f);
          break;
        }
      }
      const VehCtl k = me.drive(c, to, {0, 0, 0}, 30, true, DT);
      hands(0, 0);
      game.in.down[K_UP] = k.thr > .1f;
      game.in.down[K_DOWN] = k.brk > .1f || k.thr < -.1f;
      game.in.down[K_OLLIE] = k.hand;
      game.in.down[K_LEFT] = k.steer < -.12f, game.in.down[K_RIGHT] = k.steer > .12f;
      const float h0 = hero.hp;
      tick();
      if (police.tick % 20 == 0) W.stream(hero.p, hero.v, true);  // it waits for the city: the clock of the test runs faster than the workers that build it
      for (auto &e : gEvents.last) {
        if (e.type == EV_CRASH && e.who == i && e.by == DR_COP) hit++;
        if (e.type == EV_SHOT && e.by == DR_COP) shotsAt++;
      }
      hurt += std::max(0.f, h0 - hero.hp);
      t += DT;
      dist += len(c.p - was);
      was = c.p;
      int n = 0;
      for (auto &q : police.u)
        if (q.on && q.law && q.crew > 0 && q.task == Squad::CHASE && len(cars.v[q.car].p - c.p) < 40) n++;
      near_ += n * DT;
      units = std::max(units, n);
      if (len(c.v) < 2) stopped += DT;
      if (police.unseen > 1.2f) free_ += DT;
      for (float s : police.stripT) block += s > 0 ? DT : 0;
    }
    secs += t;
    lost += free_ > 0;
    health += c.health;
    dead += hero.dead, busted += hero.busted, wreck += c.wrecked;
    hero.dead = hero.busted = false;
    hero.deadT = 0;
    hands(0, 0);
    key(K_OLLIE, false);
  }
  alone = true;
  dummy = -1;
  return {secs / goes, dist / goes / 1000, dist / secs * 3.6f, health / goes, hurt / goes, near_ / secs, hit * 60 / secs, shotsAt * 60 / secs, stopped / secs, goes, dead, busted, wreck, units};
}
static void chase(int st, int goes, int kind) {
  const Pursuit o = pursuit(st, goes, kind);
  printf("%d stars, %s: %.0f s and %.1f km each, %.0f km/h; %d dead, %d cuffed, %d burnt out of %d | car %.0f%% well, he lost %.0f%% | %.1f cruisers within 40 m, at most %d; %.1f bumps and %.0f shots a minute; standing %.0f%% of the time\n", st,
         VEH[kind].name, o.secs, o.km, o.kmh, o.dead, o.busted, o.wreck, goes, 100 * o.health, 100 * o.hurt, o.near_, o.units, o.bumps, o.shots, 100 * o.stopped);
}
// ---- fists -----------------------------------------------------------------------------------
// One of the Boot Boys stands before him with bare hands; what happens to both is done by the keys a player has.
struct Fists {
  float light = 0, big = 0, quick = 9, warded = 9, counter = 0, guard = 9;
  bool floors = false, breaks = false, parry = false, seen = false;
};
static int rival(float d = .95f) {
  quiet();
  alone = false, dummy = -2;
  const vec3 at{-66, 0, 1};
  W.stream(at, {0, 0, 0}, true);
  player.toFoot({at.x, W.ground(at.x, at.z, 5).y, at.z}, 0);
  hero.weapon = WP_FISTS, hero.armor = 0;
  mcam.yaw = 0;
  run(.3f);
  hero.yaw = 0;
  const int k = police.person(AR_THUG, hero.p + vec3{d, 0, 0}, PI, WP_FISTS);
  police.a[k].hostile = true, police.a[k].fire = 99, police.a[k].saw = player.blows;
  run(.2f);
  return k;
}
static Fists fists() {
  Fists o;
  auto &a = police.a;
  auto still = [&](int k) { a[k].fire = 99, a[k].saw = player.blows, a[k].ward = 0, a[k].stun = std::max(a[k].stun, .05f), hero.hp = 1; };  // he stands there and does nothing
  {  // a tap
    const int k = rival();
    const float hp = a[k].hp;
    key(K_KICK, true);
    o.quick = run(1, [&] { still(k); return a[k].hp < hp; });
    key(K_KICK, false);
    o.light = hp - a[k].hp;
  }
  for (int ward = 0; ward < 2; ward++) {  // kept down for a second
    const int k = rival();
    key(K_KICK, true);
    run(.42f, [&] { still(k), a[k].ward = ward ? 5 : 0; return player.heavyT >= 0; });
    const float hp = a[k].hp;
    run(.7f, [&] { still(k), a[k].ward = ward ? 5 : 0; return false; });
    key(K_KICK, false);
    run(.5f, [&] { still(k); return a[k].hp < hp; });
    if (ward)
      o.breaks = hp - a[k].hp > .3f && (a[k].stun > .8f || a[k].rag >= 0);
    else
      o.big = hp - a[k].hp, o.floors = a[k].rag >= 0;
  }
  {  // against raised fists
    const int k = rival();
    const float hp = a[k].hp;
    key(K_KICK, true), run(.1f, [&] { still(k), a[k].ward = 5; return false; }), key(K_KICK, false);
    run(.3f, [&] { still(k), a[k].ward = 5; return a[k].hp < hp; });
    o.warded = hp - a[k].hp;
  }
  for (int late = 0; late < 2; late++) {  // his own guard: lifted just before a blow, or long before it
    const int k = rival();
    Actor &n = a[k];
    float hurt = 0;
    if (!late) key(K_AIM, true), run(.6f, [&] { still(k); return false; });
    n.fire = 99, n.swing = 0, n.blow = 2, n.stun = 0;
    hero.hp = 1;
    run(.45f, [&] {
      n.fire = 99, n.saw = player.blows;
      if (late && n.swing > .06f) key(K_AIM, true);
      return hurt = 1 - hero.hp, hurt > 0 || n.stun > .5f;
    });
    if (!late)
      o.guard = hurt / .06f;
    else {
      o.parry = hurt == 0 && n.stun > .8f && player.edge > 0;
      key(K_AIM, false), run(.05f);
      const float hp = n.hp;
      key(K_KICK, true), run(.5f, [&] { still(k); return n.hp < hp; }), key(K_KICK, false);
      o.counter = (hp - n.hp) / std::max(.01f, o.light);
    }
    key(K_AIM, false);
  }
  {  // how long the arm of a heavy one is back before it comes
    const int k = rival();
    a[k].fire = 99, a[k].swing = 0, a[k].blow = 5, a[k].stun = 0, hero.hp = 1;
    const float t = run(1.5f, [&] { a[k].saw = player.blows; return hero.hp < 1; });
    o.seen = t > .5f && t < .9f && hero.hp < .9f;
  }
  quiet();
  hero.hp = 1, alone = true, dummy = -1;  // as he found it
  return o;
}
}  // namespace lab
