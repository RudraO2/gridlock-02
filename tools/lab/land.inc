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
}  // namespace lab
