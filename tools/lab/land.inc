// The hills west of the town: does the picture lie where feet and wheels stand, can the roads be driven at speed, what does it all cost?
namespace lab {
struct Fit {
  float off = 0, slow = 0;  // metres between what is drawn and what carries; milliseconds of the slowest tile to build
  vec3 where;
  int n = 0;
  size_t tris = 0;
};
static void fit(const Tile &t, Fit &o) {
  const double a = gwNow();
  std::unique_ptr<Kit> k(W.assemble(t));
  o.slow = std::max(o.slow, (float)(gwNow() - a) * 1000);
  const Mesh &m = k->mesh;
  o.tris = std::max(o.tris, m.i.size() / 3);
  for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
    const Vtx &A = m.v[m.i[i]], &B = m.v[m.i[i + 1]], &C = m.v[m.i[i + 2]];
    if (A.m[0] != M_LAND && A.m[0] != M_ASPHALT) continue;
    for (const vec3 w : {vec3{.34f, .33f, .33f}, vec3{.8f, .1f, .1f}, vec3{.1f, .8f, .1f}, vec3{.1f, .1f, .8f}}) {
      const vec3 p = A.p * w.x + B.p * w.y + C.p * w.z;
      if (const float d = fabsf(p.y - terrainY(p.x, p.z)); d > o.off) o.off = d, o.where = p;
      o.n++;
    }
  }
}
struct Climb {
  float secs = 0, top = 0, air = 0, off = 0, sink = 0, bump = 0;  // how long it took, highest speed, longest time without a wheel on the ground, farthest from the lane, deepest under
                                                                  // the road, hardest push from below in g
  vec3 where;     // that push
  bool there = false;
};
// The player drives one of the roads in the hills on its right side, as fast as the bends allow. grip: metres a second squared he dares to take sideways
static Climb climb(int road, bool back, int kind, float grip, float cap = 60) {
  quiet();
  alone = true;
  const HillLine &l = hills().line[road];
  const float all = l.d.back(), way = back ? -1.f : 1.f, lane = std::min(2.2f, l.hw[0] - 2.4f);  // on a narrow one in the middle
  auto at = [&](float s, vec3 &q, vec3 &d) { l.at(clampf(s, 0, all), q, d), d = d * way; };
  auto bend = [&](float s) {  // turn to a metre there
    vec3 a, b, u, v;
    at(s - 5, a, u), at(s + 5, b, v);
    return fabsf(cross(u, v).y) / 10;
  };
  float s = back ? all - 12 : 12;
  vec3 q, d;
  at(s, q, d);
  W.stream(q, {0, 0, 0}, true);
  const int i = seat(kind, q + vec3{-d.z, 0, d.x} * lane, atan2f(d.z, d.x));
  Vehicle &c = cars.v[i];
  Climb o;
  float air = 0, vy = 0;
  for (; o.secs < 900; o.secs += DT) {
    float off;
    s = l.nearest({c.p.x, c.p.z}, &off);
    if (back ? s < 14 : s > all - 14) {
      o.there = true;
      break;
    }
    const float v = len(flat(c.v));
    float want = cap;
    for (float a = 0; a < 90; a += 4) want = std::min(want, sqrtf(grip / std::max(1e-4f, bend(s + way * a)) + 2 * (l.kind == HK_ROAD ? 5.f : 2.5f) * std::max(0.f, a - 6)));
    at(s + way * (4 + v * (l.kind == HK_ROAD ? .40f : .30f)), q, d);
    const vec3 to = flat(q + vec3{-d.z, 0, d.x} * lane - c.p), f = c.fwd();
    const float e = atan2f(f.x * to.z - f.z * to.x, f.x * to.x + f.z * to.z);
    hands(e > .025f ? 1 : e < -.025f ? -1 : 0, v < want - .5f ? 1 : v > want + 1.5f ? -1 : 0);
    tick();
    if (o.secs > 2) {
      air = c.contact[0] | c.contact[1] | c.contact[2] | c.contact[3] ? 0 : air + DT;
      o.air = std::max(o.air, air), o.top = std::max(o.top, v * KMH);
      o.off = std::max(o.off, fabsf(off * way - lane)), o.sink = std::max(o.sink, terrainY(c.p.x, c.p.z) - c.p.y);
      if (const float b = (c.v.y - vy) / DT / 9.81f; b > o.bump) o.bump = b, o.where = c.p;
    }
    vy = c.v.y;
    W.stream(c.p, c.v);
  }
  hands(0, 0);
  return o;
}
// Down the hill, over the road and off the deck: how far, and does he get wet?
struct Dive {
  float lip = 0, far = 0, secs = 0;  // speed at the lip, metres and seconds through the air
  bool wet = false;
};
static Dive dive(int kind) {
  quiet();
  alone = true;
  const HillLine &l = hills().line[HR_LEAP];
  vec3 q, d;
  l.at(3, q, d);
  W.stream(q, {0, 0, 0}, true);
  Vehicle &c = cars.v[seat(kind, q, atan2f(d.z, d.x))];
  Dive o;
  vec3 from = c.p;
  float air = 0;
  for (float t = 0; t < 40; t += DT) {
    const vec3 aim{LEAP.x + LEAP_WAY.x * 60 - c.p.x, 0, LEAP.y + LEAP_WAY.y * 60 - c.p.z}, f = c.fwd();
    const float e = atan2f(f.x * aim.z - f.z * aim.x, f.x * aim.x + f.z * aim.z), s = dot(vec2{c.p.x, c.p.z} - LEAP, LEAP_WAY);
    hands(s > 12 ? 0 : e > .02f ? 1 : e < -.02f ? -1 : 0, 1);
    tick();
    W.stream(c.p, c.v);
    if (c.contact[0] | c.contact[1] | c.contact[2] | c.contact[3]) {
      if (air > 2) break;
      if (s < 17) from = c.p, o.lip = len(c.v) * KMH;
      air = 0;
    } else
      air += DT;
    o.far = len(flat(c.p - from)), o.secs = air;
    if (o.wet = waterY(c.p.x, c.p.z) > c.p.y; o.wet) break;
  }
  hands(0, 0);
  return o;
}
// From the dock on Lake Wannago into a boat, with the keys a player has, once round the lake and ashore at full speed.
struct Cruise {
  bool taken = false, swims = false;
  float top = 0, off = 0, bumps = 0, hp = 0, ashore = 0, up = 0;  // km/h; how far its middle was from the level of the lake; what the shore left of it, how far it slid up and how high above the ground it lies
  std::string where;
};
static Cruise cruise() {
  Cruise o;
  quiet();
  alone = false;
  W.stream({DOCK.x - 20, 0, DOCK.y}, {0, 0, 0}, true);
  const vec3 d = norm(vec3{-1, 0, -.10f}), r{-d.z, 0, d.x}, at = vec3{DOCK.x, LAKE_Y + .52f, DOCK.y} + d * 20.5f + r * .5f;
  player.toFoot(at, atan2f(r.z, r.x));
  play(2);
  o.where = fmt("he stands at %.1f %.2f %.1f", hero.p.x, hero.p.y, hero.p.z);
  const int i = boatNear();
  if (i < 0 || !(o.taken = press(K_ENTER, 5, [&] { return hero.veh == i && hero.riding(); }))) return o;
  const Vehicle &c = cars.v[i];
  run(1);
  hands(0, 1);
  auto towards = [&](vec3 g) { game.in.sx = clampf(wrapPi(atan2f(g.z - c.p.z, g.x - c.p.x) - c.yaw()) * 1.5f, -1, 1) + 1e-4f; };
  float t = 0;
  run(34, [&] {
    const vec3 e{c.p.x - LAKE.x, 0, c.p.z - LAKE.y};
    const float a = atan2f(e.z, e.x) + .7f;  // round the middle, well away from the shore
    if (t += DT; t > 1.2f) towards({LAKE.x + cosf(a) * 62, 0, LAKE.y + sinf(a) * 46});
    if (t > 4) o.off = std::max(o.off, fabsf(c.p.y - LAKE_Y));
    o.top = std::max(o.top, len(flat(c.v)) * 3.6f), o.bumps += c.hitT < DT * .5f;
    return false;
  });
  o.where += fmt(", after a round at %.0f %.1f %.0f", c.p.x, c.p.y, c.p.z);
  if (getenv("LAB_CRUISE_SHOT")) seen = from(c.p + vec3{16, 5, 12}, c.p + vec3{0, .8f, 0}), shot("cruise");
  run(9, [&] {
    towards({LAKE.x - 40, 0, LAKE.y + 400});
    o.ashore = std::max(o.ashore, lakeEdge(c.p.x, c.p.z));
    o.up = std::max(o.up, c.p.y - std::max(LAKE_Y, W.ground(c.p.x, c.p.z, c.p.y + 1).y));
    return false;
  });
  hands(0, 0), game.in.sx = 0;
  run(3);
  o.hp = c.health;
  o.where += fmt(", ashore at %.0f %.1f %.0f, %.1f m/s, ground %.1f", c.p.x, c.p.y, c.p.z, len(c.v), W.ground(c.p.x, c.p.z, c.p.y + 1).y);
  return o;
}
// What the tiles keep with the graphics card, and what the program itself holds, in megabytes.
static void holds(const char *where) {
  double far = 0, hills_ = 0, near_ = 0, rss = 0;
  for (auto &t : W.tile) {
    (t->kind == TK_HILL || t->kind == TK_MASSIF || t->kind == TK_RIDGE ? hills_ : far) += t->far.bytes;
    near_ += t->mesh.bytes + t->glass.bytes;
  }
  if (FILE *f = fopen("/proc/self/statm", "r")) {
    long a = 0, b = 0;
    if (fscanf(f, "%ld %ld", &a, &b) == 2) rss = b * 4096.0;
    fclose(f);
  }
  printf("%-12s far looks of the city %.1f MB, of the hills %.1f, tiles in full %.1f; the program itself %.0f\n", where, far / 1e6, hills_ / 1e6, near_ / 1e6, rss / 1e6);
}
static void land() {
  if (getenv("LAB_CRUISE")) {
    const Cruise o = cruise();
    printf("a boat from the dock: %s, %.0f km/h, %.2f m off the level of the lake at most, %.0f bumps; ashore: edge %.2f, %.1f m in the air, %.0f%% of it left\n%s\n", o.taken ? "taken" : "NOT TAKEN", o.top, o.off, o.bumps, o.ashore, o.up, o.hp * 100, o.where.c_str());
    return;
  }
  holds("at the start");
  for (vec3 p : {vec3{611, 0, 330}, vec3{-2700, 0, -900}, vec3{-2996, 0, -300}}) W.stream(p, {0, 0, 0}, true), holds(p.x > 0 ? "midtown" : p.z < -500 ? "in the wood" : "on the top");
  for (int k : {VK_SPORT, VK_SEDAN, VK_VAN, VK_SPORTBIKE}) {
    const Dive o = dive(k);
    printf("the leap, %-10s %3.0f km/h at the lip, %3.0f m in %.1f s, %s\n", VEH[k].name, o.lip, o.far, o.secs, o.wet ? "into the lake" : "not into the lake");
  }
  static const struct { int road; bool back; int kind; const char *name; float grip; } GO[] = {
      {HR_UP, false, VK_SPORT, "up in a sports car", 9}, {HR_UP, true, VK_SPORT, "down in a sports car", 8}, {HR_UP, false, VK_SEDAN, "up in a sedan", 7}, {HR_UP, true, VK_VAN, "down in a van", 5},
      {HR_LAKE, false, VK_MUSCLE, "to the lake", 9}, {HR_FIRE, false, VK_SUV, "round on the fire road", 3}, {HR_FIRE, true, VK_SUV, "and back", 3}};
  for (auto &g : GO) {
    const Climb o = climb(g.road, g.back, g.kind, g.grip, g.road == HR_FIRE ? 15.f : 60.f);
    printf("%-24s %s %5.0f s, top %3.0f km/h, in the air %.2f s, off its line %.1f m, under the road %.2f m, bump %.1f g at %.0f %.0f\n", g.name, o.there ? "there" : "LOST ", o.secs, o.top, o.air, o.off, o.sink, o.bump, o.where.x, o.where.z);
  }
  Fit f;
  std::vector<std::pair<float, std::string>> slow;
  for (auto &t : W.tile)
    if (t->kind == TK_HILL) {
      Fit one;
      fit(*t, one);
      if (one.off > f.off) f.off = one.off, f.where = one.where;
      f.n += one.n, f.tris = std::max(f.tris, one.tris), f.slow = std::max(f.slow, one.slow);
      slow.push_back({one.slow, fmt("%.0f %.0f", t->x0, t->z0)});
    }
  std::sort(slow.begin(), slow.end());
  printf("drawn against trodden: at most %.4f m off (%.0f %.0f) at %d points; heaviest tile %zu triangles; a tile takes %.1f ms, the slowest %.1f (%s)\n", f.off, f.where.x, f.where.z, f.n, f.tris, slow[slow.size() / 2].first, f.slow, slow.back().second.c_str());
}
// The portraits of the trees and the wood from above, as they lie on the card: colours stand for the way a leaf faces, then how light it is.
static void portraits() {
  for (int k = 0; k < GR_N; k++) {
    static const char *N[] = {"oak", "maple", "birch", "pine", "spruce", "snag", "bush", "fern", "tuft", "reed", "stone", "log", "stump"};
    printf("%-7s", N[k]);
    for (int l = 0; l < 2; l++)
      for (int v = 0; v < Flora::VAR; v++) printf(" %6u", flora.m[k][v][l].n / 3);
    printf(" triangles: both shapes near by, both farther off\n");
  }
  const char *d = getenv("LAB_PICS");
  const int S = 512, L = GR_TREES + 3, W = S * 3, H = S * ((L + 2) / 3);
  GLuint fb;
  glGenFramebuffers(1, &fb);
  glBindFramebuffer(GL_FRAMEBUFFER, fb);
  std::vector<uint8_t> px((size_t)S * S * 4), a((size_t)W * H * 3), b(a.size());
  for (int l = 0; l < L; l++) {
    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, R.port, 0, l);
    scr.read(0, 0, S, S, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    for (int y = 0; y < S; y++)
      for (int x = 0; x < S; x++) {
        const uint8_t *q = &px[((size_t)y * S + x) * 4];
        const size_t o = ((size_t)((L - 1 - l) / 3 * S + y) * W + l % 3 * S + x) * 3;
        const float c = l > GR_TREES ? 1 : q[3] / 255.f;
        for (int e = 0; e < 3; e++) a[o + e] = (uint8_t)(e < 2 ? q[e] + 70 * (1 - c) : 70 * (1 - c)), b[o + e] = (uint8_t)(l > GR_TREES && e == 2 ? q[3] : q[2] + 70 * (1 - c));
      }
  }
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glDeleteFramebuffers(1, &fb);
  png((std::string(d ? d : ".") + "/portraits_faces.png").c_str(), a, W, H), png((std::string(d ? d : ".") + "/portraits_light.png").c_str(), b, W, H);
}
// Everything that grows in the hills, set out on a flat meadow: what is small close by, then the trees as models and as portraits.
static void plants(float hour) {
  quiet();
  alone = true;
  const vec3 at{-2060, 0, 414};
  W.stream(at, {0, 0, 0}, true);
  player.toFoot({at.x, W.ground(at.x, at.z, 60).y, at.z + 40}, 0);
  player.board = false;
  gEnv.hour = hour;
  play(.5f);
  gEnv.hour = hour;
  Tile *t = nullptr;
  for (auto &q : W.tile)
    if (q->state == Tile::LIVE && q->kind == TK_HILL && q->dist(at) <= 0) t = q.get();
  if (!t) return;
  const Grove keep = t->plants;
  auto show = [&](const char *name, std::vector<Plant> p, vec3 eye, vec3 to, float fov) {
    for (Plant &q : p) q.p = q.p + at, q.p.y = terrainY(q.p.x, q.p.z);
    t->plants.p = p, t->plants.sort(t->x0, t->z0, 160);
    seen = from(at + eye + vec3{0, terrainY(at.x + eye.x, at.z + eye.z), 0}, at + to + vec3{0, terrainY(at.x + to.x, at.z + to.z), 0}, fov * RAD);
    shot(name, 4);
  };
  Rng r(9);
  auto one = [&](int kind, float x, float z, float size, int var = 0) {
    Plant q;
    q.p = {x, 0, z}, q.kind = (uint8_t)kind, q.var = (uint8_t)var, q.yaw = r.r(0, TAU), q.size = size, q.rank = 0;
    Woods::paint(q, Woods::hue(kind, at.x + x * 9, at.z + z * 9, r));
    return q;
  };
  std::vector<Plant> a;
  for (int i = 0; i < 4; i++) a.push_back(one(GR_FERN, -2.1f + i * .9f, -.2f - (i & 1) * .8f, .8f + i * .15f, i & 1)), a.push_back(one(GR_TUFT, 1.5f + i * .7f, .2f - (i & 1) * .8f, .8f + i * .15f, i & 1));
  show("plants_low", a, {0, 1.5f, 4.2f}, {.3f, .2f, -.4f}, 50);
  a.clear();
  for (int i = 0; i < 3; i++) a.push_back(one(GR_REED, -4.0f + i * .8f, -1.f - (i & 1) * .7f, 1, i & 1)), a.push_back(one(GR_BUSH, -.9f + i * 1.6f, -1.2f - (i & 1) * 1.2f, 1, i & 1));
  a.push_back(one(GR_STONE, 3.4f, -1, 1)), a.push_back(one(GR_STONE, 5.0f, -2, .7f, 1)), a.push_back(one(GR_STUMP, 2.2f, .8f, 1)), a.push_back(one(GR_LOG, -2.2f, .9f, .8f)), a.push_back(one(GR_MAPLE, 5.6f, -4, .3f)), a.push_back(one(GR_BIRCH, -5.6f, -4, .35f));
  show("plants_mid", a, {0, 1.7f, 8}, {0, .7f, -1}, 60);
  static const float AWAY[] = {21, 58, 110};
  for (int d = 0; d < 3; d++) {
    a.clear();
    for (int k = 0; k < GR_TREES; k++) a.push_back(one(k, (k - 2.5f) * 10.5f, -k % 2 * 3.f, k == GR_PINE ? 1.8f : 1.5f, 0));
    show(fmt("plants_trees%d", d).c_str(), a, {0, 5, AWAY[d]}, {0, 8, 0}, std::min(90.f, 2 * atanf(33 / AWAY[d]) / RAD * .62f));
  }
  a.assign(1, one(GR_SPRUCE, 0, 0, 1.6f)), a.push_back(one(GR_PINE, 7, -3, 1.9f));
  show("plants_firs", a, {-2, 1.7f, 9.5f}, {2, 5.2f, 0}, 75);
  t->plants = keep;
}
}  // namespace lab
