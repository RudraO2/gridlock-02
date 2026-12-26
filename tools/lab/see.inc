// lab see [names]: pictures of the places in scenes.txt, or of all. LAB_GLSL=gridlock.cpp reads the texts of the shaders from that file, so that work on them needs no build.
namespace lab {
struct Scene_ {
  std::string name;
  vec3 eye;
  float yaw, pitch, fov, hour, rain;
  bool land;
};
static std::vector<Scene_> scenes() {
  std::vector<Scene_> o;
  const char *root = getenv("GRIDLOCK_ROOT"), *own = getenv("LAB_SCENES");
  FILE *f = fopen(own ? own : (std::string(root ? root : ".") + "/tools/lab/scenes.txt").c_str(), "r");
  if (!f) return o;
  char line[400], n[80], y[40];
  while (fgets(line, sizeof line, f)) {
    Scene_ s;
    if (line[0] == '#' || sscanf(line, "%79s %f %39s %f %f %f %f %f %f", n, &s.eye.x, y, &s.eye.z, &s.yaw, &s.pitch, &s.fov, &s.hour, &s.rain) != 9) continue;
    s.name = n, s.land = y[0] == '~', s.eye.y = (float)atof(y + s.land);
    o.push_back(s);
  }
  fclose(f);
  return o;
}
static void see(int n, char **want) {
  for (const Scene_ &s : scenes()) {
    bool on = n == 0;
    for (int i = 0; i < n; i++) on |= s.name == want[i];
    if (!on) continue;
    const double t0 = gwNow();
    quiet();
    alone = false;
    traffic.level = 1;
    gEnv.hour = s.hour;
    gEnv.rain = gEnv.rate = std::max(0.f, s.rain);
    gEnv.wet = fabsf(s.rain);
    vec3 e = s.eye;
    W.stream({e.x, 0, e.z}, {0, 0, 0}, true);
    if (s.land) e.y += W.ground(e.x, e.z, 5).y;
    const float a = s.yaw * RAD, b = s.pitch * RAD;
    const vec3 d{cosf(a) * cosf(b), sinf(b), sinf(a) * cosf(b)}, back = e - flat(d) * 7.f;
    const vec3 stand = inRiver(back.x) ? vec3{-262, 0, e.z} : back;  // he himself stays out of the picture
    player.toFoot({stand.x, W.ground(stand.x, stand.z, 5).y, stand.z}, a);
    player.board = false;
    mcam.init = false;
    mcam.yaw = a;
    play(2.5f);
    W.stream({e.x, 0, e.z}, {0, 0, 0}, true);
    gEnv.hour = s.hour;
    seen = from(e, e + d * 20.f, s.fov * RAD);
    shot("see_" + s.name, 5);
    printf("  %.1f s\n", gwNow() - t0);
  }
}
}  // namespace lab
namespace lab {
// lab cars [hour] [rain]: one of each kind in the street, from close by. lab folk [hour]: people from close by.
static void closeCars(float hour, float rain) {
  quiet();
  alone = true;
  const vec3 at{796, 0, 640};
  W.stream(at, {0, 0, 0}, true);
  player.toFoot(at + vec3{0, W.ground(at.x, at.z, 5).y, 30}, -PI / 2);
  player.board = false;
  play(.5f);
  gEnv.rain = gEnv.rate = rain, gEnv.wet = rain;
  static const struct { int kind; uint32_t col; float turn; } K[] = {{VK_SPORT, 0xb01818, .8f}, {VK_SEDAN, 0x1c2a48, -.6f}, {VK_CAB, 0, 2.4f}, {VK_POLICE, 0, .7f}, {VK_MUSCLE, 0xf2b01a, -2.3f}, {VK_SUV, 0x15161a, .6f}, {VK_VAN, 0xd8d6cc, .9f}, {VK_SPORTBIKE, 0xd8201a, 1.1f}};
  int n = 0;
  for (auto &k : K) {
    for (auto &c : cars.v) c.on = false;
    const vec3 p{at.x, W.ground(at.x, at.z, 5).y, at.z};
    const int i = k.col ? cars.spawn(k.kind, p, -PI / 2 + k.turn, VM_PARKED, rgb(k.col)) : cars.spawn(k.kind, p, -PI / 2 + k.turn, VM_PARKED);
    own(i);
    play(.6f);
    gEnv.hour = hour;
    seen = from(p + vec3{-1.2f, 1.55f, 5.6f}, p + vec3{0, .62f, 0}, 50 * RAD);
    shot(fmt("car_%d_%s", n++, VEH[k.kind].name), 5);
  }
}
// lab car <kind> [hour] [rain] [mud] [dress]: one kind from all sides, then from as far as each simpler version of it is used, magnified so that they can be compared.
static void oneCar(const std::string &tag, float hour, float rain, float mud, int dress) {
  int kind = -1;
  for (int k = 0; k < VK_N; k++)
    if (tag == VEH_TAG[k]) kind = k;
  if (kind < 0) {
    printf("kinds:");
    for (const char *t : VEH_TAG) printf(" %s", t);
    printf("\n");
    return;
  }
  quiet();
  alone = true;
  const vec3 at{796, 0, 640};
  W.stream(at, {0, 0, 0}, true);
  player.toFoot(at + vec3{0, W.ground(at.x, at.z, 5).y, 30}, -PI / 2);
  player.board = false;
  play(.5f);
  gEnv.rain = gEnv.rate = gEnv.wet = rain;
  const vec3 p{at.x, W.ground(at.x, at.z, 5).y, at.z};
  const int i = cars.spawn(kind, p, -PI / 2, VM_PARKED);
  own(i);
  Vehicle &c = cars.v[i];
  c.mud = mud;
  if (dress >= 0) {
    c.dress = (int8_t)dress;
    if (kind == VK_BANGER) c.col = rgb(derby::ENTRANT[dress].col);
  }
  play(.6f);
  const float L = c.s().half.x, H = c.s().half.y * 2;
  struct View {
    const char *name;
    vec3 eye, to;
    float fov;
  };  // forward, up, to the right of the car
  const View V[] = {{"front", {L + 2.6f, 1.6f, 3.0f}, {L * .25f, H * .42f, 0}, 50},   {"rear", {-L - 2.6f, 1.7f, -3.0f}, {-L * .25f, H * .42f, 0}, 50},
                    {"side", {0, 1.1f, 6.6f}, {0, H * .45f, 0}, 50},                   {"above", {.6f, 6.4f, 2.6f}, {0, .4f, 0}, 50},
                    {"window", {.35f, 1.25f, 1.9f}, {-.3f, .75f, -.2f}, 62},           {"hood", {L + .9f, 1.75f, .9f}, {L * .5f, H * .55f, 0}, 60},
                    {"middle", {29, 3.4f, -4}, {0, H * .42f, 0}, 13},                  {"far", {80, 7, -5}, {0, H * .42f, 0}, 4.8f},
                    {"outline", {158, 11, -5}, {0, H * .42f, 0}, 2.5f}};
  const vec3 f = c.fwd(), r = c.right();
  auto P = [&](vec3 v) { return p + f * v.x + vec3{0, v.y, 0} + r * v.z; };
  for (const View &v : V) {
    if (v.eye.x > 20) c.q = qaxis({0, 1, 0}, PI / 2 + .7f), play(.1f);  // turned, for one can only look along the avenue
    gEnv.hour = hour;
    seen = from(P(v.eye), P(v.to), v.fov * RAD);
    shot(fmt("%s_%s", tag.c_str(), v.name), 5);
  }
}
// lab stance: how each car stands on its wheels at its limit: in a hard bend, and under the brakes.
static void stance() {
  alone = true;
  for (int k : {VK_CAB, VK_SPORT, VK_MUSCLE, VK_SUV, VK_VAN, VK_LIMO})
    for (int e = 0; e < 2; e++) {
      quiet();
      W.stream({796, 0, 640}, {0, 0, 0}, true);
      const int i = seat(k, {796, 0, 640}, -PI / 2, 62 / KMH);
      Vehicle &c = cars.v[i];
      play(.2f);
      hands(e ? 0 : 1, e ? -1 : 0);
      play(e ? .5f : .7f);
      gEnv.hour = 15;
      const vec3 f = c.fwd(), r = c.right();
      seen = e ? from(c.p + r * 6.2f + f * 1.2f + vec3{0, 1.1f, 0}, c.p + vec3{0, .7f, 0}, 50 * RAD) : from(c.p + f * 6.4f - r * 1.5f + vec3{0, 1.1f, 0}, c.p + vec3{0, .7f, 0}, 46 * RAD);
      shot(fmt("stance_%d_%s", k, e ? "brakes" : "bend"), 2);
      hands(0, 0);
    }
}
static void folk(float hour) {
  quiet();
  alone = false;
  const vec3 at{500, 0, 250};
  W.stream(at, {0, 0, 0}, true);
  player.toFoot({at.x, W.ground(at.x, at.z, 5).y, at.z}, -PI / 2);
  player.board = false;
  gEnv.hour = hour, gEnv.rain = gEnv.rate = gEnv.wet = 0;
  int n = 0;
  uint32_t had[8] = {};
  for (int go = 0; go < 60 && n < 8; go++) {
    play(.5f);
    for (int i = 0; i < NPC_N && n < 8; i++) {
      const auto &q = life.npc[i];
      if (!q.on || len(q.p - hero.p) > 14 || q.rag >= 0) continue;
      bool old = false;
      for (uint32_t h : had) old |= h == (uint32_t)q.id + 1;
      if (old) continue;
      had[n] = (uint32_t)q.id + 1;
      gEnv.hour = hour;
      const vec3 f = yawDir(q.yaw), r{-f.z, 0, f.x};
      const View keep = seen;
      seen = from(q.p + f * 1.7f + r * (n & 1 ? .8f : -.6f) + vec3{0, 1.6f, 0}, q.p + vec3{0, n & 2 ? 1.45f : 1.0f, 0}, (n & 2 ? 30 : 58) * RAD);
      shot(fmt("folk_%d", n++), 4);
      seen = keep;
    }
  }
}
}  // namespace lab
namespace lab {
// lab armory [weapon]: every weapon by itself, from the side it is loaded on, from the other, and from in front.
static void armoury(int from_, int to) {
  stage({796, 0, 640}, -PI / 2);
  gEnv.hour = 15;
  play(.4f);
  const vec3 at = hero.p + vec3{0, 1.25f, -4};
  for (int w = from_; w < to; w++) {
    if (w == WP_FISTS || w == WP_DECK) continue;
    const float L = w == WP_ROCKET ? 1.25f : longGun(w) ? w == WP_SMG ? .72f : 1.12f : w == WP_BAT ? .9f : w == WP_TIRE ? .55f : .30f, mid = w == WP_ROCKET ? .06f : w == WP_SNIPER ? .24f : longGun(w) ? .15f : w == WP_BAT || w == WP_TIRE ? 0 : .05f;
    struct { const char *name; float turn, up; } V[] = {{"right", 0, .12f}, {"left", PI, .12f}, {"front", .9f, .35f}};
    for (auto &v : V) {
      game.shown.deb[0] = {at, qmul(qaxis({0, 1, 0}, v.turn), qaxis({1, 0, 0}, -PI / 2)), (int16_t)(1000 + w), -1, {1, 1, 1}};
      const vec3 d{cosf(v.turn), 0, -sinf(v.turn)}, c = at + (ARMS[w].kind == WK_MELEE ? vec3{0, .2f, 0} : d * mid + vec3{0, .02f, 0});
      seen = from(c + norm(vec3{0, v.up, 1}) * std::max(L * 1.02f, .30f), c, 42 * RAD);
      shot(fmt("arm_%02d_%s", w, v.name), 3);
    }
  }
  game.shown.deb[0].mesh = -1;
}
}  // namespace lab
namespace lab {
// lab boom [hour]: a car goes up, and a bottle of petrol breaks, moment by moment.
static void booms(float hour) {
  for (int what = 0; what < 2; what++) {
    stage({796, 0, 640}, -PI / 2);
    gEnv.hour = hour;
    play(.5f);
    const vec3 at = hero.p + vec3{0, .5f, -13};
    if (!what) {
      const int i = cars.spawn(VK_SEDAN, at - vec3{0, .5f, 0}, .5f, VM_PARKED);
      own(i);
      play(.3f);
      arsenal.blast(at, 1.5f, 7, 0);
    } else
      arsenal.smash(at - vec3{0, .4f, 0}, 0);
    const View from_ = from(hero.p + vec3{1.2f, 1.9f, 0}, at + vec3{0, what ? .8f : 2.6f, 0}, 58 * RAD);
    float t = 0;
    for (float m : what ? std::vector<float>{.12f, .5f, 1.6f, 4} : std::vector<float>{.05f, .12f, .25f, .5f, .9f, 1.6f, 3.2f, 9}) {
      while (t < m) play(1 / 60.f), t += 1 / 60.f, gEnv.hour = hour, hero.hp = 1, player.shake = 0;
      seen = from_;
      for (int k = 0; k < (t < .1f ? 4 : 2); k++) game.draw(seen, 1 / 60.f, scr.fb, scr.w, scr.h, 1);
      grab(fmt("%s_%.0f_%04.0f", what ? "petrol" : "boom", hour, m * 100));
    }
  }
}
}  // namespace lab
namespace lab {
// lab what x y z yaw pitch [degrees right] [degrees up]: what the city is made of where that line of sight meets it: material, colour, and the corners of the triangle, by which
// the code that drew it can be found.
static void what(vec3 o, float yaw, float pitch) {
  static const char *N[] = {"PLAIN", "BRICK", "ASPHALT", "SIDEWALK", "WINDOW", "SHOPWIN", "SIGN", "METAL", "WOOD", "PLY", "WATER", "CLOTH", "LEAF", "FENCE", "STONE", "PAVER", "GLOW",
                            "CARPAINT", "SKIN", "PAINT", "ROOF", "CORRUGATE", "PANE", "RUBBER", "GRIP", "GRASS", "ROCK", "RIVER", "CURTAIN", "FACADE", "SCREEN", "LENS", "FUR", "LAND", "TREE", "HULL"};
  const float a = yaw * RAD, b = pitch * RAD;
  const vec3 d{cosf(a) * cosf(b), sinf(b), sinf(a) * cosf(b)};
  struct Hit {
    float t;
    const Tile *tile;
    Vtx v[3];
  };
  std::vector<Hit> hit;
  for (auto &t : W.tile) {
    if (t->kind == TK_WATER || t->dist(o) > 260) continue;
    std::unique_ptr<Kit> k(W.assemble(*t));
    for (const Mesh *m : {&k->mesh, &k->glass})
      for (size_t i = 0; i + 2 < m->i.size(); i += 3) {
        const Vtx &A = m->v[m->i[i]], &B = m->v[m->i[i + 1]], &C = m->v[m->i[i + 2]];
        const vec3 e = B.p - A.p, f = C.p - A.p, h = cross(d, f);
        const float q = dot(e, h);
        if (fabsf(q) < 1e-9f) continue;
        const vec3 s = o - A.p, g = cross(s, e);
        const float u = dot(s, h) / q, w = dot(d, g) / q, T = dot(f, g) / q;
        if (u < 0 || w < 0 || u + w > 1 || T < .05f) continue;
        hit.push_back({T, t.get(), {A, B, C}});
      }
  }
  std::sort(hit.begin(), hit.end(), [](const Hit &x, const Hit &y) { return x.t < y.t; });
  for (size_t i = 0; i < hit.size() && i < 4; i++) {
    const Hit &h = hit[i];
    const Vtx &v = h.v[0];
    const vec3 p = o + d * h.t;
    printf("%6.1f m  %-9s colour %02x%02x%02x rough %.2f glow %.2f param %.2f  at %.1f %.1f %.1f  tile kind %d (%d, %d)\n", h.t, v.m[0] < 36 ? N[v.m[0]] : "?", v.c[0], v.c[1], v.c[2], v.m[1] / 255.f, v.m[2] / 255.f,
           v.m[3] / 255.f, p.x, p.y, p.z, (int)h.tile->kind, h.tile->a, h.tile->b);
    printf("          corners");
    for (auto &q : h.v) printf("  %.2f %.2f %.2f", q.p.x, q.p.y, q.p.z);
    printf("\n");
  }
  if (hit.empty()) printf("nothing there\n");
}
}  // namespace lab
