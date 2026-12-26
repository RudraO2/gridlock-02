// What a picture costs: the processor's time in the game's own code (without a driver, so it is the same on every machine but for its speed), calls, triangles, and with
// Mesa the time of every pass, drawn by the processor. That last one says nothing about a graphics card, but it follows the work: half of it is half of it.
namespace lab {
struct Pass {
  long calls = 0, tris = 0, binds = 0;
  double ms = 0;
};
static std::map<std::string, Pass> passes;
static std::string passNow = "start";
static bool passTime = false;
static double passAt = 0;
static long sent = 0;  // bytes of tiles and other things that stay, handed to the driver
static std::map<GLuint, std::string> progName, fbName;
static GLuint progNow = 0, fbNow = 0;
static void passTurn() {  // from here on it counts for another pass
  if (passTime) {
    scr.finish();
    const double t = gwNow();
    passes[passNow].ms += (t - passAt) * 1000;
    passAt = t;
  }
  const auto f = fbName.find(fbNow);
  passNow = (f == fbName.end() ? "" : f->second + " ") + progName[progNow];
}
static long triOf(GLenum mode, GLsizei n) { return mode == GL_TRIANGLES ? n / 3 : mode == GL_TRIANGLE_STRIP ? n - 2 : 0; }
static void tapGl() {
  static bool done = false;
  if (done) return;
  done = true;
#define TAP(name, args, call, count)                          \
  static auto name##_ = gw_##name;                            \
  gw_##name = [] args {                                       \
    Pass &p = passes[passNow];                                \
    count;                                                    \
    name##_ call;                                             \
  };
  TAP(glDrawElements, (GLenum m, GLsizei n, GLenum t, const void *p_), (m, n, t, p_), (p.calls++, p.tris += triOf(m, n)))
  TAP(glDrawElementsInstanced, (GLenum m, GLsizei n, GLenum t, const void *p_, GLsizei k), (m, n, t, p_, k), (p.calls++, p.tris += triOf(m, n) * k))
  TAP(glDrawArrays, (GLenum m, GLint a, GLsizei n), (m, a, n), (p.calls++, p.tris += triOf(m, n)))
  TAP(glDrawArraysInstanced, (GLenum m, GLint a, GLsizei n, GLsizei k), (m, a, n, k), (p.calls++, p.tris += triOf(m, n) * k))
  TAP(glBindVertexArray, (GLuint a), (a), p.binds++)
#undef TAP
  static auto data_ = gw_glBufferData;
  gw_glBufferData = [](GLenum t, GLsizeiptr n, const void *p, GLenum u) {
    if (u == GL_STATIC_DRAW && p) sent += (long)n;
    data_(t, n, p, u);
  };
  static auto sub_ = gw_glBufferSubData;
  gw_glBufferSubData = [](GLenum t, GLintptr o, GLsizeiptr n, const void *p) { sent += (long)n, sub_(t, o, n, p); };
  static auto use_ = gw_glUseProgram;
  gw_glUseProgram = [](GLuint q) {
    if (q != progNow) progNow = q, passTurn();
    use_(q);
  };
  static auto bind_ = gw_glBindFramebuffer;
  gw_glBindFramebuffer = [](GLenum t, GLuint q) {
    if (t != GL_READ_FRAMEBUFFER && q != fbNow) fbNow = q, passTurn();
    bind_(t, q);
  };
  static const char *fam[FM_N] = {"base", "ground", "wall", "rich", "cut", "pane"};
  for (int f = 0; f < FM_N; f++) progName[R.scene[f].id] = fam[f], progName[R.low[f].id] = std::string("low ") + fam[f];
  const std::pair<Prog *, const char *> P[] = {{&R.depth, "depth"}, {&R.depthCut, "depth cut"}, {&R.sky, "sky"}, {&R.part, "particles"}, {&R.rainP, "rain"}, {&R.linz, "linear depth"}, {&R.half, "half"},
                                               {&R.ssr, "reflections"}, {&R.ssrAvg, "reflections mean"}, {&R.ssrMix, "reflections mix"}, {&R.air, "air light"}, {&R.haloP, "halos"}, {&R.resolve, "resolve"},
                                               {&R.meter, "meter"}, {&R.ao, "occlusion"}, {&R.blur, "blur"}, {&R.down, "glow down"}, {&R.up, "glow up"}, {&R.post, "last"}, {&R.ui, "ui"}};
  for (auto &q : P) progName[q.first->id] = q.second;
  for (int c = 0; c < 4; c++) fbName[R.smFb[c]] = "shadow" + std::to_string(c);
  for (int c = 0; c < 2; c++) fbName[R.keepFb[c]] = "keep" + std::to_string(c + 1);
  fbName[R.roofFb] = "roof";
}
struct Place {
  const char *name;
  vec3 at;
  float yaw, hour, rain;
  int ride;  // a car, or -1 on foot
};
static const Place PLACES[] = {{"skate", {-66, 0, 1}, 0, 17, 0, -1},          {"midtown", {611, 0, 330}, -90, 19.6f, 0, -1}, {"times", {497, 0, 352}, -96, 21.5f, 0, -1}, {"turtle", {1712, 0, 3}, 0, 15, 0, -1},
                               {"parkave", {1136, 0, 262}, -90, 13, 0, -1},   {"cpark", {505, 0, -1040}, -70, 16, 0, -1},    {"drive", {796, 0, 640}, -90, 16, 0, VK_CAB},   {"drivenight", {620, 0, 700}, -90, 21.5f, 0, VK_SEDAN},
                               {"rainday", {-66, 0, 1}, 0, 15, 1, -1},        {"raintimes", {497, 0, 352}, -96, 21.5f, 1, -1}, {"river", {-268, 0, 330}, 180, 18.7f, 0, -1},
                               {"quay", {-690, 0, -270}, 180, 15, 0, -1},     {"fair", {-1489, 40, 500}, -90, 20.5f, 0, -1},  {"fairlane", {-1484, 40, 489}, 0, 20.5f, 0, -1},  {"wood", {-2700, 0, -900}, 200, 15, 0, -1},     {"lake", {-2262, 0, 262}, 190, 15, 0, -1},      {"rim", {-2596, 0, -34}, 25, 15, 0, -1},       {"uphill", {-2447, 0, -264}, 85, 15, 0, VK_SEDAN},
                               {"aloft", {616, 240, 1000}, 90, 15, 0, VK_HELI}, {"aloftnorth", {616, 200, 900}, -90, 15, 0, VK_HELI}, {"aloftnight", {616, 240, 1000}, 90, 22, 0, VK_HELI}};
// Puts the player into a street that lives: people, traffic, light and weather of the place.
static void goTo(const Place &p) {
  quiet();
  alone = false;
  traffic.level = 1;
  W.stream(p.at, {0, 0, 0}, true);
  if (p.ride >= 0) {
    const int i = seat(p.ride, p.at, p.yaw * RAD, 11);
    if (VEH[p.ride].heli()) craftOf(cars.v[i]).turn = 1;
    traffic.level = 1;
    key(K_UP, true);
    (void)i;
  } else
    player.toFoot({p.at.x, W.ground(p.at.x, p.at.z, p.at.y + 5).y, p.at.z}, p.yaw * RAD);
  player.board = false;
  gEnv.hour = p.hour;
  gEnv.rain = gEnv.wet = gEnv.rate = p.rain;
  mcam.init = false;
  mcam.yaw = p.yaw * RAD;
  for (int k = 0; k < 6; k++) {
    play(p.ride >= 0 ? .2f : .8f);
    W.stream(hero.p, hero.v);
  }
  gEnv.hour = p.hour;
}
// valgrind --tool=callgrind --toggle-collect='*measured*' work/lab-2/lab cost midtown    then callgrind_annotate: which functions the time goes to
__attribute__((noinline)) static void measured() {
  seen = game.advance(1 / 60.f, true);
  game.draw(seen, 1 / 60.f, 0, 1600, 900, 1);
}
struct Bill {
  float game, draw, worst;  // milliseconds of the processor
  long calls, tris;
};
static Bill bill(const Place &p, int N = 40) {  // what a picture of this place costs, without a driver; times are those of the middle one of them all
  tapGl();
  R.scale = 1, R.budget = 1e9f;
  goTo(p);
  passes.clear();
  Bill o = {};
  std::vector<float> game_, draw_;
  for (int k = 0; k < N; k++) {
    const double a = gwNow();
    seen = game.advance(1 / 60.f, true);
    const double b = gwNow();
    game.draw(seen, 1 / 60.f, 0, 1600, 900, 1);
    const double c = gwNow();
    clean();
    game_.push_back((float)(b - a) * 1000), draw_.push_back((float)(c - b) * 1000), o.worst = std::max(o.worst, (float)(c - a) * 1000);
  }
  for (auto *q : {&game_, &draw_}) std::nth_element(q->begin(), q->begin() + N / 2, q->end());
  o.game = game_[N / 2], o.draw = draw_[N / 2];
  for (auto &q : passes) o.calls += q.second.calls / N, o.tris += q.second.tris / N;
  return o;
}
// lab sizes: what the look of the world from afar takes, by kind of tile, on the graphics card
static void sizes() {
  static const char *n[] = {"blocks", "Hudson shore", "East River shore", "park", "north end", "south end", "bridge", "New Jersey", "water, horizon", "hills", "ridges", "massifs", "city beyond"};
  size_t v[13] = {}, i[13] = {}, c[13] = {}, V = 0, I = 0;
  for (auto &t : W.tile) {
    Kit k;
    World::buildFar(*t, k);
    v[t->kind] += k.mesh.v.size(), i[t->kind] += k.mesh.i.size(), c[t->kind]++;
  }
  for (int k = 0; k < 13; k++) V += v[k], I += i[k], printf("%-18s %4zu tiles %8zu points %8zu triangles %6.1f MB\n", n[k], c[k], v[k], i[k] / 3, (v[k] * sizeof(GVtx) + i[k] * 4) / 1048576.);
  printf("%-18s            %8zu points %8zu triangles %6.1f MB\n", "all", V, I / 3, (V * sizeof(GVtx) + I * 4) / 1048576.);
}
static void cost(const char *only) {
  tapGl();
  R.scale = 1, R.budget = 1e9f;
  if (!scr.w) {
    printf("%-11s %8s %8s %8s | %7s %8s %9s %7s | people cars\n", "place", "game ms", "draw ms", "worst", "calls", "binds", "triangles", "insts");
    for (auto &p : PLACES) {
      if (only && strcmp(only, p.name)) continue;
      goTo(p);
      double g = 0, d = 0, w = 0;
      const int N = 90;
      size_t ins = 0;
      if (getenv("LAB_GRIND")) {
        for (int k = 0; k < 8; k++) measured(), clean();
        continue;
      }
      passes.clear();
      for (int k = 0; k < N; k++) {
        const double a = gwNow();
        seen = game.advance(1 / 60.f, true);
        const double b = gwNow();
        game.draw(seen, 1 / 60.f, 0, 1600, 900, 1);
        const double c = gwNow();
        clean();
        g += b - a, d += c - b, w = std::max(w, c - a);
      }
      Pass s;
      for (auto &q : passes) s.calls += q.second.calls, s.tris += q.second.tris, s.binds += q.second.binds;
      int men = 0, wheels = 0;
      for (auto &n : life.npc) men += n.on;
      for (auto &c : cars.v) wheels += c.on;
      if (getenv("LAB_WHO")) {  // of what the triangles are: one picture, main view
        long still = 0, inst = 0;
        std::map<const GpuMesh *, std::pair<int, long>> by;
        const Cull cu(mPersp(seen.fov, 16 / 9.f, R.nearZ, R.farZ) * mLook(seen.eye, seen.at, seen.up), true);
        for (auto &q : R.insts) {
          const vec3 c = xform(q.x, q.m->c);
          if (cu.out(c, len(q.m->h))) continue;
          auto &e = by[q.m];
          e.first++, e.second += q.m->n / 3, inst += q.m->n / 3;
        }
        for (const GpuMesh *m : R.statics) still += m->n / 3;
        std::vector<std::pair<long, const GpuMesh *>> top;
        for (auto &q : by) top.push_back({q.second.second, q.first});
        std::sort(top.rbegin(), top.rend());
        for (auto &q : R.dyn.ch) printf("   moving: family %d, %d triangles, middle %.0f %.0f %.0f, half %.0f %.0f %.0f, he is at %.0f %.0f\n", q.fam, q.n[0] / 3, q.c.x, q.c.y, q.c.z, q.h.x, q.h.y, q.h.z, hero.p.x, hero.p.z);
        for (auto &q : passes) printf("   pass %-22s %5ld calls %8ld triangles\n", q.first.c_str(), q.second.calls / N, q.second.tris / N);
        {
          std::vector<std::pair<long, const GpuMesh *>> t;
          for (auto &q : R.pick(Cull(R.fr.sh[0], false), seen.eye, 0, .0176f)) t.push_back({(long)q.n * q.m->n / 3, q.m});
          std::sort(t.rbegin(), t.rend());
          const CarArt &A = carArt;
          auto who = [&](const GpuMesh *m) -> std::string {
            for (int k = 0; k < VK_N; k++) {
              if (m == &A.guts[k]) return fmt("guts of %s", VEH[k].name);
              for (int l = 0; l < 3; l++)
                for (int p = 0; p < 40; p++)
                  if ((const char *)m >= (const char *)&A.lod[k][l] && (const char *)m < (const char *)(&A.lod[k][l] + 1)) return fmt("part of %s, level %d", VEH[k].name, l);
            }
            return "";
          };
          for (size_t k = 0; k < t.size() && k < 14; k++) printf("   shadow0: %6ld triangles, %.1f x %.1f x %.1f m  %s\n", t[k].first, t[k].second->h.x * 2, t[k].second->h.y * 2, t[k].second->h.z * 2, who(t[k].second).c_str());
        }
        for (int k = 0; k < 6; k++) printf("   %s: %d and %d triangles near and farther off, glass %d, wheel %d, %d, %d\n", VEH[k].name, carArt.lod[k][0].whole.n / 3, carArt.lod[k][1].whole.n / 3, carArt.lod[k][0].glass.n / 3, carArt.wheel[k][0][0].n / 3, carArt.wheel[k][0][1].n / 3, carArt.wheel[k][0][2].n / 3);
        long walls = 0, inView = 0, facing = 0, big = 0;
        for (const GpuMesh *m : R.statics) {
          walls += (long)m->wall.size() / 3;
          if (m->wall.empty() || cu.out(m->c, m->h)) continue;
          inView += (long)m->wall.size() / 3;
          for (size_t i = 0; i < m->wall.size(); i += 3) {
            const vec3 *p = &m->wall[i], n = cross(p[1] - p[0], p[2] - p[0]);
            if (dot(n, seen.eye - p[0]) <= 0) continue;
            facing++;
            const float d = std::max(4.f, len((p[0] + p[1] + p[2]) / 3 - seen.eye) - .5f * sqrtf(len(n)));
            big += len(n) / (d * d) > .003f;
          }
        }
        printf("   walls %ld in %zu tiles, in view %ld, facing %ld, big enough %ld\n", walls, R.statics.size(), inView, facing, big);
        printf("   moving mesh %ld triangles, instances in view %ld (full detail) of %zu, tiles %ld\n", (long)R.dyn.n / 3, inst, R.insts.size(), still);
        for (size_t k = 0; k < top.size() && k < 8; k++) printf("     %6ld triangles in %d of one mesh, %.1f x %.1f x %.1f m\n", top[k].first, by[top[k].second].first, top[k].second->h.x * 2, top[k].second->h.y * 2, top[k].second->h.z * 2);
      }
      printf("%-11s %8.2f %8.2f %8.2f | %7ld %8ld %9ld %7zu | %d %d\n", p.name, g / N * 1000, d / N * 1000, w * 1000, s.calls / N, s.binds / N, s.tris / N, ins, men, wheels);
      fflush(stdout);
    }
    return;
  }
  for (auto &p : PLACES) {
    if (only && strcmp(only, p.name)) continue;
    goTo(p);
    // once at full and once at half the size: what grows with the points is the work of the pixels, the rest that of corners and calls
    std::map<std::string, Pass> size[2];
    double all[2];
    for (int h = 1; h >= 0; h--) {
      const float sc = h ? .5f : 1;
      for (int k = 0; k < 3; k++) game.draw(seen, 1 / 60.f, scr.fb, scr.w, scr.h, sc);
      passes.clear();
      passTime = true;
      scr.finish();
      const double t = passAt = gwNow();
      const int N = 4;
      for (int k = 0; k < N; k++) game.draw(seen, 1 / 60.f, scr.fb, scr.w, scr.h, sc);
      passTurn();
      all[h] = (gwNow() - t) * 1000 / N;
      passTime = false;
      for (auto &q : passes) q.second.ms /= N, q.second.calls /= N, q.second.tris /= N;
      size[h] = passes;
    }
    std::vector<std::pair<double, std::string>> o;
    double px = 0;
    for (auto &q : size[0]) o.push_back({q.second.ms, q.first});
    std::sort(o.rbegin(), o.rend());
    auto pixels = [&](const std::string &n) { return std::max(0., (size[0][n].ms - size[1][n].ms) * 4 / 3); };
    for (auto &q : o) px += pixels(q.second);
    printf("%s, tier %d, %dx%d: %.0f ms, of that pixels %.0f\n", p.name, R.tier, scr.w, scr.h, all[0], px);
    for (size_t k = 0; k < o.size() && k < 18; k++) {
      const Pass &q = size[0][o[k].second];
      printf("  %-26s %7.1f ms   pixels %6.1f   the rest %6.1f   %5ld calls %8ld triangles\n", o[k].second.c_str(), q.ms, pixels(o[k].second), q.ms - pixels(o[k].second), q.calls, q.tris);
    }
    grab(fmt("cost%d_%s", R.tier, p.name));
  }
}
// What stutters: a car goes through the city at a steady speed for a while, and every picture is timed on its own. The driver's time is not in it, but what is handed to
// it is counted. Then the cuts: into the game, home, to a place far away.
struct Pic {
  float ms, game, draw, mb;
  vec3 p;
  int tiles, k;
};
struct Stutter {
  std::vector<Pic> o;  // quickest first
  float mb = 0, top = 0;  // megabytes handed over in all, and at most in one picture
  float at(float share) const { return o[std::min(o.size() - 1, (size_t)(o.size() * share))].ms; }
};
static Stutter ride_(float kmh, float secs) {
  tapGl();
  quiet();
  alone = false;
  traffic.level = 1;
  const vec3 way[] = {{796, 0, 900}, {796, 0, -500}, {497, 0, -500}, {497, 0, 700}, {-190, 0, 700}, {-190, 0, 1}, {1500, 0, 1}};
  W.stream(way[0], {0, 0, 0}, true);
  const int i = seat(VK_SEDAN, way[0], -PI / 2, 5);
  traffic.level = 1;
  for (int k = 0; k < 90; k++) play(1 / 60.f);
  std::vector<Pic> pic;
  int leg = 0;
  vec3 p = way[0];
  const int N = (int)(secs * 60);
  for (int k = 0; k < N && leg < 6; k++) {
    vec3 d = way[leg + 1] - p;
    const float step = kmh / KMH / 60;
    if (len(d) < step * 2) {
      leg++;
      continue;
    }
    d = norm(d);
    p += d * step;
    Vehicle &c = cars.v[i];
    c.p = {p.x, W.ground(p.x, p.z, 6).y + .45f, p.z};
    c.v = d * (kmh / KMH);
    c.w = {0, 0, 0};
    c.q = qbasis(d, {0, 1, 0});
    c.health = 1;
    const int v0 = W.version;
    sent = 0;
    const double a = gwNow();
    seen = game.advance(1 / 60.f, true);
    const double b = gwNow();
    game.draw(seen, 1 / 60.f, 0, 1600, 900, 1);
    const double e = gwNow();
    clean();
    pic.push_back({(float)(e - a) * 1000, (float)(b - a) * 1000, (float)(e - b) * 1000, sent / 1048576.f, p, W.version - v0, k});
    gwSleep(1 / 60. - (gwNow() - a));  // the workers get the time they have in the real game
  }
  Stutter w;
  for (auto &q : pic) w.mb += q.mb, w.top = std::max(w.top, q.mb);
  std::sort(pic.begin(), pic.end(), [](const Pic &a, const Pic &b) { return a.ms < b.ms; });
  w.o = std::move(pic);
  return w;
}
static void hitch(float kmh) {
  const Stutter w = ride_(kmh, 40);
  const auto &o = w.o;
  const float mb = w.mb, top = w.top;
  printf("%zu pictures at %.0f km/h: half below %.1f ms, 95%% below %.1f, 99%% below %.1f, worst %.1f; %.0f MB of tiles handed over, at most %.1f MB in one picture\n", o.size(), kmh, o[o.size() / 2].ms,
         o[o.size() * 95 / 100].ms, o[o.size() * 99 / 100].ms, o.back().ms, mb, top);
  for (size_t k = 0; k < 14; k++) {
    const Pic &q = o[o.size() - 1 - k];
    printf("  %5.1f ms: game %5.1f, drawing %5.1f, %4.1f MB, tiles changed %d, at %.0f %.0f, picture %d\n", q.ms, q.game, q.draw, q.mb, q.tiles, q.p.x, q.p.z, q.k);
  }
  // cuts
  auto cut = [&](const char *what, const std::function<void()> &f) {
    const double a = gwNow();
    f();
    const double b = gwNow();
    float w = 0;
    for (int k = 0; k < 30; k++) {
      const double c = gwNow();
      seen = game.advance(1 / 60.f, true);
      game.draw(seen, 1 / 60.f, 0, 1600, 900, 1);
      w = std::max(w, (float)(gwNow() - c) * 1000);
    }
    printf("cut %-34s %6.1f ms, worst picture in the half second after it %5.1f ms\n", what, (b - a) * 1000, w);
  };
  hero.veh = -1;
  for (auto &c : cars.v) c.on = false;
  cut("across the city, all tiles awaited", [&] { W.stream({-190, 0, 840}, {0, 0, 0}, true), player.toFoot({-190, W.ground(-190, 840, 5).y, 840}, 0); });
  cut("back to Midtown", [&] { W.stream({611, 0, 330}, {0, 0, 0}, true), player.toFoot({611, W.ground(611, 330, 5).y, 330}, 0); });
}
}  // namespace lab
