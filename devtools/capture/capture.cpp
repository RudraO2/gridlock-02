// Takes pictures of the city and measures what they cost: no window, no sound, no input, no saved game. README.txt beside this file says how to call it.
// The game file is taken as it is, whichever worktree it lies in; nothing here is ever part of the game.
#define main game_main
#include <functional>
#include <memory>
#include CAPTURE_GAME
#undef main
#include <ctime>
#include <map>

bool capOpen(std::string &chip);
void capLimits(double seconds, double megabytes);
const char *capBlocked();
bool capSave(const char *path, const uint8_t *rgb, int w, int h);
double capMemory();
int capClock();
extern PFNGLQUERYCOUNTERPROC xQueryCounter;
extern PFNGLREADPIXELSPROC xReadPixels;
extern PFNGLGETERRORPROC xGetError;

namespace cap {  // the game has a Shot of its own, among others
static const float RAD = PI / 180;
static double msSince(double t0) { return (gwNow() - t0) * 1000; }
static float mid(std::vector<float> v, float share = .5f) {
  if (v.empty()) return 0;
  const size_t k = std::min(v.size() - 1, (size_t)(share * v.size()));
  std::nth_element(v.begin(), v.begin() + k, v.end());
  return v[k];
}
[[noreturn]] static void leave(int code) {
  fflush(stdout);
  fflush(stderr);
  W.shut();
  _exit(code);
}

// ============================================================================
//  What the graphics card is asked to do: triangles and calls of every pass, and its time in each. Sits between the game and the driver.
// ============================================================================
struct Probe {
  struct Sum {
    double ms = 0, px = 0;  // px: samples that passed the depth test
    long tris = 0, calls = 0;
  };
  bool on = false, split = false, count = false;
  GLuint fbo = 0, prog = 0;
  std::map<GLuint, std::string> stage, name;
  std::map<GLuint, bool> frag;
  std::map<std::pair<GLuint, GLuint>, Sum> sum;
  std::vector<GLuint> q;
  std::vector<std::pair<GLuint, GLuint>> at;
  size_t used = 0;
  enum : GLuint { CLEAR = 0xfff0, BLIT, MIPS };
  void mark(GLuint p) {  // the work from here on belongs to program p in the picture being drawn to
    if (!split) return;
    const std::pair<GLuint, GLuint> k{fbo, p};
    if (used && at[used - 1] == k) return;
    if (used == q.size()) {
      q.resize(q.size() + 64);
      glGenQueries(64, &q[q.size() - 64]);
      at.resize(q.size());
    }
    xQueryCounter(q[used], GL_TIMESTAMP);
    at[used++] = k;
  }
  void draw(long tris) {
    mark(prog);
    auto &s = sum[{fbo, prog}];
    s.tris += tris;
    s.calls++;
  }
  std::vector<GLuint> sq;
  std::vector<std::pair<GLuint, GLuint>> sat;
  size_t sused = 0;
  template <class F>
  void draw(long tris, F &&f) {
    if (!on) return f();
    draw(tris);
    if (!count) return f();
    if (sused == sq.size()) {
      sq.resize(sq.size() + 256);
      glGenQueries(256, &sq[sq.size() - 256]);
      sat.resize(sq.size());
    }
    sat[sused] = {fbo, prog};
    glBeginQuery(GL_SAMPLES_PASSED, sq[sused++]);
    f();
    glEndQuery(GL_SAMPLES_PASSED);
  }
  // The processor's time in Renderer::render by the picture it is working for.
  enum : GLuint { NOBODY = ~0u, PREPARE = ~1u };
  std::map<GLuint, double> cpu;
  GLuint cpuAt = NOBODY;
  double cpuT = 0;
  void turn(GLuint f) {
    if (cpuAt == NOBODY && f != PREPARE) return;
    const double t = gwNow();
    if (cpuAt != NOBODY) cpu[cpuAt] += t - cpuT;
    cpuAt = f;
    cpuT = t;
  }
  void begin(bool times, bool samples = false) {
    on = true;
    split = times;
    count = samples;
    used = sused = 0;
  }
  void end() {
    on = false;
    if (count) {
      glFinish();
      for (size_t i = 0; i < sused; i++) {
        GLuint64 n = 0;
        glGetQueryObjectui64v(sq[i], GL_QUERY_RESULT, &n);
        sum[sat[i]].px += (double)n;
      }
      count = false;
    }
    if (!split) return;
    mark(0xffff);
    split = false;
    glFinish();
    GLuint64 a = 0, b = 0;
    for (size_t i = 0; i < used; i++, a = b) {
      glGetQueryObjectui64v(q[i], GL_QUERY_RESULT, &b);
      if (i) sum[at[i - 1]].ms += (b - a) * 1e-6;
    }
  }
  std::string pass(GLuint f, GLuint out) const {
    if (f == out) return "finish";
    if (f == R.msFb) return "main";
    if (f == R.refl.fb) return "mirror";
    if (f == R.hdr.fb) return "hdr";
    if (f == R.roofFb) return "rain shelter";
    for (int i = 0; i < Renderer::CASC; i++)
      if (f == R.smFb[i]) return "shadow " + std::to_string(i);
    for (int i = 0; i < 2; i++)
      if (f == R.keepFb[i]) return "shadow " + std::to_string(i + 1) + " still";
    for (auto &b : R.bloom)
      if (f == b.fb) return "bloom";
    const std::pair<GLuint, const char *> t[] = {{R.zT.fb, "depth"}, {R.ssrT.fb, "reflections"}, {R.aoT.fb, "ao"}, {R.aoB.fb, "ao blur"}, {R.airT.fb, "air"}, {R.eyeT.fb, "meter"}};
    for (auto &k : t)
      if (f == k.first) return k.second;
    return "target " + std::to_string(f);
  }
  std::string what(GLuint p) const {
    if (p == CLEAR) return "clear";
    if (p == BLIT) return "copy";
    if (p == MIPS) return "mip levels";
    const auto i = name.find(p);
    return i == name.end() ? "program " + std::to_string(p) : i->second;
  }
};
static Probe probe;
static std::map<const char *, std::string> glslName;  // text of a shader: its name in the source

#define HOOK(n) static decltype(gw_##n) real_##n;
HOOK(glCreateShader) HOOK(glShaderSource) HOOK(glAttachShader) HOOK(glUseProgram) HOOK(glBindFramebuffer) HOOK(glDrawElements) HOOK(glDrawElementsInstanced)
HOOK(glDrawArrays) HOOK(glClear) HOOK(glBlitFramebuffer) HOOK(glGenerateMipmap)
#ifdef CAPTURE_ARRAYS_INSTANCED
HOOK(glDrawArraysInstanced)
#endif
static void hookGL() {
#define TAKE(n, ...) real_##n = gw_##n, gw_##n = __VA_ARGS__
  TAKE(glCreateShader, [](GLenum t) -> GLuint {
    const GLuint s = real_glCreateShader(t);
    probe.frag[s] = t == GL_FRAGMENT_SHADER;
    return s;
  });
  TAKE(glShaderSource, [](GLuint s, GLsizei n, const GLchar *const *p, const GLint *l) {
    std::string k = "no colour";
    if (const auto i = glslName.find(p[n - 1]); i != glslName.end()) k = i->second;
    for (int j = 0; j + 1 < n; j++) {
      if (const char *d = strstr(p[j], "#define P_")) k = std::string(d + 8, strcspn(d + 8, "\r\n "));
      if (strstr(p[j], "#define LOW")) k += " low";
    }
    probe.stage[s] = k;
    real_glShaderSource(s, n, p, l);
  });
  TAKE(glAttachShader, [](GLuint p, GLuint s) {
    if (probe.frag[s]) probe.name[p] = probe.stage[s];
    real_glAttachShader(p, s);
  });
  TAKE(glUseProgram, [](GLuint p) {
    probe.prog = p;
    real_glUseProgram(p);
  });
  TAKE(glBindFramebuffer, [](GLenum t, GLuint f) {
    if (t != GL_READ_FRAMEBUFFER) probe.fbo = f, probe.turn(f);
    real_glBindFramebuffer(t, f);
  });
  TAKE(glDrawElements, [](GLenum m, GLsizei n, GLenum t, const void *o) {
    probe.draw(n / 3, [&] { real_glDrawElements(m, n, t, o); });
  });
  TAKE(glDrawElementsInstanced, [](GLenum m, GLsizei n, GLenum t, const void *o, GLsizei k) {
    probe.draw((long)n / 3 * k, [&] { real_glDrawElementsInstanced(m, n, t, o, k); });
  });
  TAKE(glDrawArrays, [](GLenum m, GLint a, GLsizei n) {
    probe.draw(m == GL_TRIANGLE_STRIP ? n - 2 : n / 3, [&] { real_glDrawArrays(m, a, n); });
  });
#ifdef CAPTURE_ARRAYS_INSTANCED
  TAKE(glDrawArraysInstanced, [](GLenum m, GLint a, GLsizei n, GLsizei k) {
    probe.draw((long)(m == GL_TRIANGLE_STRIP ? n - 2 : n / 3) * k, [&] { real_glDrawArraysInstanced(m, a, n, k); });
  });
#endif
  TAKE(glClear, [](GLbitfield b) {
    if (probe.on) probe.mark(Probe::CLEAR);
    real_glClear(b);
  });
  TAKE(glBlitFramebuffer, [](GLint a, GLint b, GLint c, GLint d, GLint e, GLint f, GLint g, GLint h, GLbitfield m, GLenum k) {
    if (probe.on) probe.mark(Probe::BLIT);
    real_glBlitFramebuffer(a, b, c, d, e, f, g, h, m, k);
  });
  TAKE(glGenerateMipmap, [](GLenum t) {
    if (probe.on) probe.mark(Probe::MIPS);
    real_glGenerateMipmap(t);
  });
}

// ---- shader texts -----------------------------------------------------------------
// Every text of the game by name. With a source file given, the texts are taken from there, so that a change can be seen without building.
static void shaderTexts(const char *file) {
  struct T {
    const char *name;
    const char **text;
  };
  static const T all[] = {
#define X(n) {#n, &n},
#include "glsl_names.inc"
#undef X
  };
  std::string src;
  if (file) {
    FILE *f = fopen(file, "rb");
    if (!f) {
      fprintf(stderr, "capture: cannot read %s\n", file);
      _exit(2);
    }
    char b[65536];
    for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) src.append(b, n);
    fclose(f);
    src.erase(std::remove(src.begin(), src.end(), '\r'), src.end());
  }
  int changed = 0;
  for (const T &t : all) {
    if (file) {
      const std::string head = std::string("static const char *") + t.name + " = R\"GLSL(";
      const size_t a = src.find(head), b = a == std::string::npos ? a : src.find(")GLSL\"", a);
      if (b == std::string::npos)
        fprintf(stderr, "capture: %s is not in %s, the built one stays\n", t.name, file);
      else if (std::string s = src.substr(a + head.size(), b - a - head.size()); s != *t.text) {
        printf("shader %s taken from the file\n", t.name);
        *t.text = strdup(s.c_str());
        changed++;
      }
    }
    std::string n = t.name;
    glslName[*t.text] = n.compare(0, 3, "FS_") ? n : n.substr(3);
  }
  if (file && !changed) printf("no shader text differs from the built one\n");
}

// ============================================================================
//  A picture and how it comes about
// ============================================================================
struct Put {
  bool people = false;
  int kind = 0, n = 1, lights = 0, car = -1;
  vec3 col{-1, 0, 0}, p;
  float yaw = 0, gap = .9f, walk = 0;
  bool bent = false, burnt = false;
  std::vector<int> look;
};
struct Ask {
  std::string what;
  vec3 p;
  float power = 1;
};
struct Shot {
  std::string name;
  enum How { FREE, FOOT, BOARD, CAR } how = FREE;
  vec3 eye, at, p, to;
  bool above = false, aimed = false, still = false, hud = false, lite = false, flight = false, nudgePic = false;  // above: the height of eye counts from the ground
  float yaw = 0, pitch = 0, fov = 1.05f, hour = 14, rain = 0, wet = -1, fog = 0, live = 4, run = 0, speed = 0, level = .4f, dist = 0, nudge = 0, secs = 8;
  int kind = VK_CAB, cam = 0, w = 1688, h = 950, frames = 60;
  std::string near;
  std::vector<float> times{0};
  std::vector<Put> put;
  std::vector<Ask> ask;
};
static std::vector<std::string> cut(const std::string &s, const char *by) {
  std::vector<std::string> o;
  for (size_t a = 0; a < s.size();) {
    const size_t b = std::min(s.size(), s.find_first_of(by, a));
    if (b > a) o.push_back(s.substr(a, b - a));
    a = b + 1;
  }
  return o;
}
static int kindOf(const std::string &s) {
  static const char *n[] = {"cab", "sedan", "compact", "sport", "muscle", "suv", "limo", "police", "van", "truck", "bus", "sportbike", "chopper", "scooter", "bmx"};
  for (int i = 0; i < (int)(sizeof n / sizeof *n); i++)
    if (s == n[i]) return i;
  return atoi(s.c_str());
}
static bool parse(const std::string &line, Shot &q, std::string &err) {
  const auto word = cut(line, " \t\r");
  q.name = word[0];
  int place = 0;
  for (size_t i = 1; i < word.size(); i++) {
    const std::string &w = word[i];
    const size_t e = w.find('=');
    const std::string k = w.substr(0, e), v = e == std::string::npos ? "" : w.substr(e + 1);
    const auto part = cut(v, ",");
    auto num = [&](size_t j, float d = 0) { return j < part.size() ? (float)atof(part[j].c_str()) : d; };
    auto spot = [&](size_t j) { return vec3{num(j), 0, num(j + 1)}; };
    if (e == std::string::npos) {  // name x y z yaw pitch fov hour rain
      const float f = (float)atof(w.c_str() + (w[0] == '~'));
      switch (place++) {
        case 0: q.eye.x = f; break;
        case 1: q.eye.y = f; q.above = w[0] == '~'; break;
        case 2: q.eye.z = f; break;
        case 3: q.yaw = f * RAD; break;
        case 4: q.pitch = f * RAD; break;
        case 5: q.fov = f * RAD; break;
        case 6: q.hour = f; break;
        case 7: q.rain = f; break;
        default: err = "too many numbers"; return false;
      }
    } else if (k == "eye") {
      q.above = v.find("~") != std::string::npos;
      q.eye = {num(0), part.size() > 1 ? (float)atof(part[1].c_str() + (part[1][0] == '~')) : 0, num(2)};
    } else if (k == "at") q.at = {num(0), num(1), num(2)}, q.aimed = true;
    else if (k == "look") q.yaw = num(0) * RAD, q.pitch = num(1) * RAD;
    else if (k == "to") q.to = {num(0), num(1), num(2)}, q.flight = true;
    else if (k == "secs") q.secs = num(0);
    else if (k == "fov") q.fov = num(0) * RAD;
    else if (k == "hour") q.hour = num(0);
    else if (k == "rain") q.rain = num(0);
    else if (k == "wet") q.wet = num(0);
    else if (k == "fog") q.fog = num(0);
    else if (k == "foot") q.how = Shot::FOOT, q.p = spot(0), q.yaw = num(2) * RAD;
    else if (k == "board") q.how = Shot::BOARD, q.p = spot(0), q.yaw = num(2) * RAD;
    else if (k == "car" && part.size() >= 4) q.how = Shot::CAR, q.kind = kindOf(part[0]), q.p = spot(1), q.yaw = num(3) * RAD;
    else if (k == "speed") q.speed = num(0);
    else if (k == "run") q.run = num(0);
    else if (k == "cam") q.cam = (int)num(0);
    else if (k == "live") q.live = num(0);
    else if (k == "static") q.still = num(0) != 0;
    else if (k == "level") q.level = num(0);
    else if (k == "near") q.near = v;
    else if (k == "dist") q.dist = num(0);
    else if (k == "nudge") q.nudge = num(0), q.nudgePic = true;
    else if (k == "frames") q.frames = std::max(1, (int)num(0));
    else if (k == "hud") q.hud = num(0) != 0;
    else if (k == "lite") q.lite = num(0) != 0;
    else if (k == "size") q.w = atoi(v.c_str()), q.h = atoi(v.c_str() + v.find('x') + 1);
    else if (k == "times") {
      q.times.clear();
      for (size_t j = 0; j < part.size(); j++) q.times.push_back(num(j));
    } else if (k == "fx" && part.size() >= 4) q.ask.push_back({part[0], {num(1), num(2), num(3)}, num(4, 1)});
    else if (k == "put" && part.size() >= 5 && part[0] == "people") {  // people,number,x,z,yaw,gap,speed
      Put o;
      o.people = true;
      o.n = (int)num(1);
      o.p = spot(2);
      o.yaw = num(4) * RAD;
      o.gap = num(5, .9f);
      o.walk = num(6);
      q.put.push_back(o);
    } else if (k == "put" && part.size() >= 6 && part[0] == "car") {  // car,kind,colour,x,z,yaw,head+brake+left+right+reverse+siren+fire+taxi+bent+burnt
      Put o;
      o.kind = kindOf(part[1]);
      if (part[2] != "-") o.col = rgb((unsigned)strtoul(part[2].c_str(), nullptr, 16));
      o.p = spot(3);
      o.yaw = num(5) * RAD;
      static const std::pair<const char *, int> f[] = {{"head", VL_HEAD}, {"brake", VL_BRAKE}, {"left", VL_LEFT}, {"right", VL_RIGHT}, {"reverse", VL_REVERSE},
                                                       {"siren", VL_SIREN}, {"fire", VL_FIRE}, {"taxi", VL_TAXI}};
      for (auto &s : part.size() > 6 ? cut(part[6], "+") : std::vector<std::string>()) {
        for (auto &g : f)
          if (s == g.first) o.lights |= g.second;
        o.bent |= s == "bent";
        o.burnt |= s == "burnt";
      }
      q.put.push_back(o);
    } else {
      err = "unknown or incomplete: " + w;
      return false;
    }
  }
  if (q.wet < 0) q.wet = q.rain > .05f ? 1.f : 0.f;
  return true;
}

static float groundAt(float x, float z, float from) { return std::max(W.ground(x, z, from).y, terrainY(x, z)); }

// One step of the city without a player in it: he is under water as far as drivers are concerned, so nobody brakes for him or stares at him.
static void city(vec3 focus, vec3 v) {
  static double clock = 0;
  if ((float)clock != gTime) clock = gTime;
  clock += DT;
  gTime = (float)clock;
  gEvents.flip();
  gDash.blips.clear();
  hero.mode = PM_SWIM;
  hero.veh = -1;
  hero.p = focus;
  hero.v = v;
  traffic.step(DT, hero.p);
  lots.step(hero.p);
  police.step(DT);
  cars.step(DT);
  life.step(DT, hero.p, hero.v, false);
  game.prev = game.cur;
  game.cur = Snap();
  game.cur.t = gTime;
  game.cur.hour = gEnv.hour;
  game.cur.pos = focus;
  game.cur.vel = v;
  game.cur.mode = PM_CAR;
  game.cur.flags = SNF_HIDE;
  cars.write(game.cur);
  life.write(game.cur);
  police.write(game.cur);
  recd.push(game.cur);
  fx.step(game.cur, DT);
}

// ---- processor time by part of the picture ------------------------------------------
static std::vector<std::pair<const char *, float>> lapNow;
static double lapAt = 0;
static bool lapOn = false;
static void lap(const char *what) {
  if (!lapOn) return;
  const double t = gwNow();
  if (!lapNow.empty()) lapNow.back().second += (float)(t - lapAt) * 1000;
  if (what) lapNow.push_back({what, 0});
  probe.turn(what && !strcmp(what, "R.render") ? Probe::PREPARE : Probe::NOBODY);
  lapAt = gwNow();
}
// What Game::draw does, up to the point where lettering is painted over the picture; the script cuts it out of the game file and puts the marks for lap() in.
static void scene(const View &v, GLuint fb, int pw, int ph) {
  const float scale = 1, dt = 1 / 60.f;
  Snap &shown = game.shown;
  auto &mode = game.mode;
  (void)dt, (void)mode, (void)scale;
#include "scene.inc"
  lap(nullptr);
}

struct Canvas {
  GLuint fb = 0, tex = 0, q[2] = {};
  int w = 0, h = 0;
  void size(int W_, int H_) {
    if (!q[0]) glGenQueries(2, q);
    if (W_ == w && H_ == h) return;
    if (fb) glDeleteFramebuffers(1, &fb), glDeleteTextures(1, &tex);
    w = W_;
    h = H_;
    glGenTextures(1, &tex);
    glActiveTexture(GL_TEXTURE0 + TU_A);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glGenFramebuffers(1, &fb);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  }
  std::vector<uint8_t> read() {
    std::vector<uint8_t> px((size_t)w * h * 3);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    xReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    return px;
  }
};
static Canvas canvas;
// Draws one picture and waits for the card. cpu, gpu: milliseconds.
static void frame(const View &v, float &cpu, float &gpu, bool letters = false) {
  R.budget = 1e9f;  // always at full size: the point is to see what it costs
  R.scale = 1;
  R.calm = 0;
  xQueryCounter(canvas.q[0], GL_TIMESTAMP);
  const double t0 = gwNow();
  if (letters)
    game.draw(v, 1 / 60.f, canvas.fb, canvas.w, canvas.h, 1);
  else
    scene(v, canvas.fb, canvas.w, canvas.h);
  cpu = (float)msSince(t0);
  xQueryCounter(canvas.q[1], GL_TIMESTAMP);
  glFinish();
  GLuint64 a = 0, b = 0;
  glGetQueryObjectui64v(canvas.q[0], GL_QUERY_RESULT, &a);
  glGetQueryObjectui64v(canvas.q[1], GL_QUERY_RESULT, &b);
  gpu = (b - a) * 1e-6f;
}

// ============================================================================
//  Setting a scene
// ============================================================================
// A table on disk. A picture taken again takes the place of its old row; the rows of other runs stay.
struct Table {
  std::string path, head;
  std::vector<std::pair<std::string, std::string>> row;  // name of the picture, line
  bool open(const std::string &path_, const char *head_) {
    path = path_;
    head = head_;
    if (FILE *f = fopen(path.c_str(), "rb")) {
      std::string all;
      char b[4096];
      for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) all.append(b, n);
      fclose(f);
      size_t a = all.find('\n');
      if (a != std::string::npos && all.compare(0, a, head) == 0)  // a table of an older kind starts afresh
        for (a++; a < all.size();) {
          const size_t e = std::min(all.size(), all.find('\n', a));
          const std::string l = all.substr(a, e - a);
          if (!l.empty()) row.push_back({l.substr(0, l.find(',')), l});
          a = e + 1;
        }
    }
    return save();
  }
  void drop(const std::string &name) {
    row.erase(std::remove_if(row.begin(), row.end(), [&](auto &r) { return r.first == name; }), row.end());
  }
  void put(const std::string &name, const std::string &line) {
    for (auto &r : row)
      if (r.first == name) {
        r.second = line;
        save();
        return;
      }
    row.push_back({name, line});
    save();
  }
  bool save() const {
    FILE *f = fopen(path.c_str(), "wb");
    if (!f) return false;
    fprintf(f, "%s\n", head.c_str());
    for (auto &r : row) fprintf(f, "%s\n", r.second.c_str());
    fclose(f);
    return true;
  }
};
static Table table, passes;
static std::string outDir = ".", when;  // when: the hour of this run, so that one can see which rows belong together
static bool wantSplit = false;
static float firstMs = 0;  // the first picture after arriving: what was loaded goes to the card now
static double spent[5];  // seconds of the tool's own time: loading, living, warming up, measuring, saving

static void guard() {
  if (const char *n = capBlocked()) {
    fprintf(stderr, "capture: %s is running, stopping\n", n);
    leave(3);
  }
}
// The city as it was right after the start. Every place begins from there, with chance at the same numbers, so that a picture does not depend on which others
// were taken before it.
struct Kept {
  std::vector<std::function<void()>> back;
  template <class T>
  void keep(T &t) {
    auto o = std::make_shared<T>(t);
    back.push_back([o, &t] { t = *o; });
  }
};
static Kept kept;
static void keepAll() {
  kept.keep(gDents);
  kept.keep(cars);
  kept.keep(hero);
  kept.keep(debris);
  kept.keep(crash);
  kept.keep(gWardrobe);
  kept.keep(life);
  kept.keep(traffic);
  kept.keep(police);
  kept.keep(sk8);
  kept.keep(player);
  kept.keep(lots);
  kept.keep(W.props);
}
static void clean(const Shot &q) {
  for (auto &f : kept.back) f();
  hero.dead = hero.busted = false;
  hero.hp = 1;
  hero.heat = 0;
  hero.veh = -1;
  hero.v = {0, 0, 0};
  for (auto &c : cars.v) c.on = false;
  for (auto &a : traffic.ag) a.on = false;
  for (auto &s : traffic.slot) s = 0;
  for (auto &s : traffic.spot) s.car = -1;
  traffic.stray.clear();
  traffic.last = {1e6f, 0, 0};
  traffic.r = Rng(313);
  traffic.level = q.still ? 0 : q.level;
  for (auto &h : lots.held) h.car = -1;
  life.me = {1e6f, 0, 0};
  life.r = Rng(2002);
  cars.r = Rng(808);
  player.r = Rng(5150);
  gRng = Rng(77);
  fx.ps.clear();
  fx.glow.clear();
  fx.marks.clear();
  fx.marked = 0;
  fx.spout.clear();
  fx.r = Rng(4);
  beacons.list.clear();  // columns of light and people waiting with a job: not part of the city
  for (auto &a : missions.act) a.on = false;
  for (auto &a : missions.host) a.on = false;
  uint32_t k = 2166136261u;
  for (char c : q.name) k = (k ^ (uint8_t)c) * 16777619u;
  gTime = 600.f + 120 * (k % 64);  // signals, water and signs as they are at that moment, whatever else is on the list
  gEnv.hour = q.hour;
  gEnv.rain = q.rain;
  gEnv.wet = q.wet;
  gEnv.fog = q.fog;
  gEnv.rate = 0;
  R.lite = q.lite;
  game.mode = Game::PLAY;
  game.in = Input();
  W.stream({0, 0, 1e5f}, {0, 0, 0}, true);  // nothing is left of the last place either
}
static void askFor(const Ask &a, bool first) {
  const vec3 up{0, 1, 0};
  const float k = a.power;
  if (a.what == "boom" && first) fx.explode(a.p, k);
  if (a.what == "sparks" && first) fx.sparks(a.p, vec3{3, 1, 0} * k, 24);
  if (a.what == "shards" && first) fx.shards(a.p, vec3{2, 1, 0} * k, 40);
  if (a.what == "splash" && first) fx.splash(a.p, k);
  if (a.what == "flash" && first) fx.flash(a.p, {1, 0, 0});
  if (a.what == "smoke") fx.smoke(a.p, up * 1.2f, .9f * k, .8f, 3);
  if (a.what == "steam") fx.smoke(a.p, up * 1.2f, .9f * k, 0, 3);
  if (a.what == "fire") fx.fire(a.p, up * 1.6f, .8f * k, .7f);
  if (a.what == "tyre") fx.tyre(a.p, {-1.5f, .2f, 0}, k, SF_ASPHALT);
  if (a.what == "dirt") fx.tyre(a.p, {-1.5f, .2f, 0}, k, SF_DIRT);
  if (a.what == "exhaust") fx.exhaust(a.p, {-.8f, .1f, 0}, k);
}
// Things the text file asks for that the snapshot has to say.
static void stage(Shot &q, Snap &s, vec3 eye) {
  int slot = NPC_N - 1;
  for (Put &o : q.put) {
    if (!o.people) {
      if (o.car < 0) continue;
      VehS &c = s.veh_[o.car];
      c.lights |= o.lights;
      if (o.burnt) c.burn = 1;
      continue;
    }
    if (o.look.empty()) {
      Rng r(4711 + (int)(o.p.x * 7 + o.p.z * 13));
      for (int i = 0; i < o.n; i++) {
        const Look l = randomLook(r);
        o.look.push_back(gWardrobe.put(l));
      }
    }
    const vec3 rt = yawDir(o.yaw + PI / 2);
    for (int i = 0; i < o.n && slot >= 0; i++, slot--) {
      NpcS n;
      n.p = o.p + rt * ((i - (o.n - 1) * .5f) * o.gap);
      n.p.y = groundAt(n.p.x, n.p.z, eye.y + 1);
      n.yaw = o.yaw;
      n.id = (int16_t)(9000 + i);
      n.look = (int16_t)o.look[i];
      n.speed = o.walk;
      n.phase = i * 1.7f + s.t * o.walk * 4;
      s.npc[slot] = n;
    }
  }
  if (q.still) {
    for (auto &n : s.npc) n.id = -1;
    for (auto &c : s.veh_) c.kind = -1;
    for (auto &f : s.far) f.link = -1;
    for (auto &d : s.deb) d.mesh = -1;
  }
}
// Somebody or some car close by with a clear view of the front, for a portrait.
static bool portrait(const Shot &q, const Snap &s, View &v) {
  const bool man = q.near == "person";
  const float D = q.dist > 0 ? q.dist : man ? 2.3f : 5.4f;
  float best = 1e9f;
  auto tryOne = [&](vec3 p, float yaw, vec3 mark, vec3 off, float bias) {
    const vec3 f = yawDir(yaw), rt = yawDir(yaw + PI / 2), e = p + f * off.x + rt * off.z + vec3{0, off.y, 0};
    float k = len(p - s.pos) + bias;
    const float far_ = len(p + mark - e);
    if (k > best || W.ray(e, (p + mark - e) / far_, far_, true) < far_ - .1f || W.ground(e.x, e.z, e.y).y > p.y + .5f) return;  // posts and signs count too
    for (auto &n : s.npc)
      if (n.id >= 0 && len(n.p - p) > .3f) {
        const vec3 a = n.p + vec3{0, 1.2f, 0} - e, d = norm(p + mark - e);
        const float t = dot(a, d);
        if (t > -.6f && t < len(p + mark - e) && len(a - d * t) < .75f) return;
      }
    for (auto &c : s.veh_)
      if (c.kind >= 0 && len(c.p - p) > .5f && len(flat(c.p - e)) < VEH[c.kind].half.x + .6f) return;
    best = k;
    v.eye = e;
    v.at = p + mark;
  };
  if (man) {
    for (int i = 0; i < NPC_N; i++)
      if (const NpcS &n = s.npc[i]; n.id >= 0 && n.pose == PK_NONE && !n.kit) tryOne(n.p, n.yaw, {0, 1.32f, 0}, vec3{.94f, 0, .34f} * D + vec3{0, 1.5f, 0}, 0);
  } else
    for (auto &c : s.veh_)
      if (c.kind >= 0 && VEH[c.kind].cls == VC_CAR && c.kind < VK_VAN) {
        const vec3 f = qrot(c.q, {1, 0, 0});
        for (float sd : {1.f, -1.f}) tryOne(c.p, atan2f(f.z, f.x), {0, .62f, 0}, vec3{.86f, 0, .52f * sd} * D + vec3{0, 1.25f, 0}, c.lights ? 0.f : 6.f);
      }
  v.fov = q.fov;
  return best < 1e8f;
}

static int peopleIn(const Snap &s) {
  int n = 0;
  for (auto &p : s.npc) n += p.id >= 0;
  for (auto &f : s.far) n += f.link >= 0;
  return n;
}
static int carsIn(const Snap &s) {
  int n = 0;
  for (auto &c : s.veh_) n += c.kind >= 0;
  return n;
}

static void savePasses(const std::string &name, int frames) {
  struct Row {
    std::string pass, what;
    Probe::Sum s;
  };
  std::map<std::pair<std::string, std::string>, Probe::Sum> by;
  for (auto &k : probe.sum) {
    const std::string pass = probe.pass(k.first.first, canvas.fb);
    auto &t = by[{pass, probe.what(k.first.second)}];
    const double area = pass == "main" ? 4.0 * canvas.w * canvas.h : pass == "mirror" ? (double)R.refl.w * R.refl.h : pass.compare(0, 6, "shadow") ? 0 : (double)Renderer::SM * Renderer::SM;
    if (area > 0) t.px += k.second.px / area;
    t.ms += k.second.ms / frames;
    t.tris += k.second.tris / frames;
    t.calls += k.second.calls / frames;
  }
  std::vector<Row> row;
  for (auto &k : by) row.push_back({k.first.first, k.first.second, k.second});
  std::sort(row.begin(), row.end(), [](const Row &a, const Row &b) { return a.s.ms > b.s.ms; });
  printf("    %-16s %-14s %8s %9s %6s %6s\n", "pass", "what", "ms", "triangles", "calls", "cover");
  int shown = 0;
  passes.drop(name);
  for (auto &r : row) {
    if (r.s.ms > .03 && shown++ < 26) printf("    %-16s %-14s %8.3f %9ld %6ld %6.2f\n", r.pass.c_str(), r.what.c_str(), r.s.ms, r.s.tris, r.s.calls, r.s.px);
    passes.row.push_back({name, fmt("%s,%s,%s,%.4f,%ld,%ld,%.3f", name.c_str(), r.pass.c_str(), r.what.c_str(), r.s.ms, r.s.tris, r.s.calls, r.s.px)});
  }
  passes.save();
}

// One finished scene: warms up, measures, counts and saves.
static void picture(const Shot &q, const std::string &name, const View &v, float tickMs) {
  guard();
  canvas.size(q.w, q.h);
  for (auto &c : R.cs) c = Renderer::Casc();
  R.roofAt = {1e9f, 0, 0};
  float c = 0, g = 0;
  double t0 = gwNow();
  auto part_ = [&](int k) {
    const double t = gwNow();
    spent[k] += t - t0;
    t0 = t;
  };
  for (int i = 0; i < 12; i++) {
    if (i == 1 && firstMs < 0) firstMs = (float)msSince(t0);
    if (i < 6) R.lastEye = {1e9f, 0, 0};  // the exposure of signs and windows comes from the picture before: a few rounds until it rests
    frame(v, c, g);
  }
  part_(2);
  std::vector<float> cpu, gpu;
  std::map<std::string, std::vector<float>> part;
  lapOn = true;
  probe.cpu.clear();
  long mhz = 0, looks = 0;
  for (int i = 0; i < q.frames; i++) {
    if (i % 10 == 5) mhz += capClock(), looks++;
    lapNow.clear();
    frame(v, c, g);
    cpu.push_back(c);
    gpu.push_back(g);
    for (auto &l : lapNow) part[l.first].push_back(l.second);
  }
  lapOn = false;
  probe.sum.clear();
  const int rounds = wantSplit ? 16 : 1;
  for (int i = 0; i < rounds; i++) {
    probe.begin(wantSplit);
    frame(v, c, g);
    probe.end();
  }
  if (wantSplit) {  // once more, counting the points that are painted; this makes no sense together with times
    const auto keep = probe.sum;
    probe.begin(false, true);
    frame(v, c, g);
    probe.end();
    for (auto &k : probe.sum) {
      const double px = k.second.px;
      const auto o = keep.find(k.first);
      k.second = o == keep.end() ? Probe::Sum() : o->second;
      k.second.px = px;
    }
  }
  long tris = 0, calls = 0, main_ = 0;
  for (auto &k : probe.sum) {
    tris += k.second.tris / rounds;
    calls += k.second.calls / rounds;
    if (k.first.first == R.msFb) main_ += k.second.tris / rounds;
  }
  part_(3);
  const auto px = canvas.read();
  const std::string path = outDir + "/" + name + ".png";
  if (!capSave(path.c_str(), px.data(), q.w, q.h)) fprintf(stderr, "capture: could not write %s\n", path.c_str());
  std::string parts;
  std::vector<std::pair<float, std::string>> o;
  for (auto &p : part) o.push_back({mid(p.second), p.first});
  std::sort(o.rbegin(), o.rend());
  for (auto &p : o)
    if (p.first >= .02f) parts += fmt("%s%s %.2f", parts.empty() ? "" : ", ", p.second.c_str(), p.first);
  std::map<std::string, double> in;
  for (auto &k : probe.cpu) in[k.first == Probe::PREPARE ? "prepare" : probe.pass(k.first, canvas.fb)] += k.second * 1000 / q.frames;
  std::vector<std::pair<double, std::string>> io;
  for (auto &k : in) io.push_back({k.second, k.first});
  std::sort(io.rbegin(), io.rend());
  std::string inside;
  for (auto &k : io)
    if (k.first >= .02) inside += fmt("%s%s %.2f", inside.empty() ? "" : ", ", k.second.c_str(), k.first);
  float jump = 0;
  if (q.nudge > 0) {  // the same moment from a hand's breadth further on: what flickers here flickers when walking
    View u = v;
    const vec3 d = norm(v.at - v.eye) * q.nudge;
    u.eye += d;
    u.at += d;
    frame(u, c, g);
    const auto b = canvas.read();
    long bad = 0;
    for (size_t i = 0; i < px.size(); i += 3) {
      const int e = (std::abs(px[i] - b[i]) + 2 * std::abs(px[i + 1] - b[i + 1]) + std::abs(px[i + 2] - b[i + 2])) / 4;
      bad += e > 20;
    }
    jump = 100.f * bad / (px.size() / 3);
    if (q.nudgePic) capSave((outDir + "/" + name + "_2.png").c_str(), b.data(), q.w, q.h);
  }
  if (q.hud) {
    frame(v, c, g, true);
    const auto b = canvas.read();
    capSave((outDir + "/" + name + "_hud.png").c_str(), b.data(), q.w, q.h);
  }
  const float G = mid(gpu), G9 = mid(gpu, .9f), C = mid(cpu), C9 = mid(cpu, .9f);
  const int clock = looks ? (int)(mhz / looks) : 0;
  printf("%-22s GPU %5.2f (90%% %5.2f, %d MHz)  CPU %4.2f (90%% %4.2f) + tick %.2f  tri %.2fM, seen %.2fM  calls %ld  people %d cars %d", name.c_str(), G, G9, clock, C, C9, tickMs,
         tris * 1e-6, main_ * 1e-6, calls, peopleIn(game.shown), carsIn(game.shown));
  if (q.nudge > 0) printf("  flicker %.2f%%", jump);
  printf("\n    [%s]\n    [render: %s]\n", parts.c_str(), inside.c_str());
  table.put(name, fmt("%s,%dx%d,%.3f,%.3f,%d,%.3f,%.3f,%.3f,%ld,%ld,%ld,%d,%d,%.3f,%s,\"%s\"", name.c_str(), q.w, q.h, G, G9, clock, C, C9, tickMs, tris, main_, calls,
                      peopleIn(game.shown), carsIn(game.shown), jump, when.c_str(), (parts + "; render: " + inside).c_str()));
  fflush(stdout);
  if (wantSplit) savePasses(name, rounds);
  part_(4);
  if (const GLenum e = xGetError()) fprintf(stderr, "capture: OpenGL error 0x%x in %s\n", e, name.c_str());
}

static View freeView(const Shot &q, vec3 eye) {
  View v;
  v.eye = eye;
  v.fov = q.fov;
  v.at = q.aimed ? q.at : eye + vec3{cosf(q.yaw) * cosf(q.pitch), sinf(q.pitch), sinf(q.yaw) * cosf(q.pitch)} * 10.f;
  return v;
}
// Where the city lives when the camera is at v: under it in the street, further ahead from the air.
static vec3 focusOf(const View &v) {
  const vec3 d = norm(flat(v.at - v.eye));
  const float g = terrainY(v.eye.x, v.eye.z);
  vec3 f = v.eye.y - g > 8 ? flat(v.eye) + d * std::min(70.f, len(flat(v.at - v.eye)) * .5f) : flat(v.eye);
  f.y = terrainY(f.x, f.z);
  return f;
}
static void shadowFocus(Snap &s, const View &v) {  // the sharpest shadows lie where the player would stand
  const vec3 d = norm(flat(v.at - v.eye));
  if (v.eye.y - terrainY(v.eye.x, v.eye.z) < 8) s.pos = flat(v.eye) + d * 5.f, s.pos.y = v.eye.y - 1.5f;
}

// A flight at sixty pictures a second with the city loading as it does in play: what stutters, and why.
static void flight(Shot &q, vec3 eye) {
  struct F {
    float all, stream, tick, draw, gpu, at;
    int tiles;
  };
  std::vector<F> f;
  const int n = (int)(q.secs * 60);
  const vec3 vel = (q.to - eye) / q.secs;
  View v = freeView(q, eye);
  float c, g;
  canvas.size(q.w, q.h);
  for (int i = 0; i < 30; i++) frame(v, c, g);
  double due = gwNow();
  for (int i = 0; i < n; i++) {
    const vec3 e = lerp(eye, q.to, (i + 1.f) / n);
    v = freeView(q, e);
    const vec3 at = focusOf(v);
    const double t0 = gwNow();
    const int ver = W.version;
    W.stream(at, vel);
    const double t1 = gwNow();
    for (int k = 0; k < 2; k++) city(at, vel);
    const double t2 = gwNow();
    mixSnap(game.shown, game.prev, game.cur, 1);
    stage(q, game.shown, v.eye);
    shadowFocus(game.shown, v);
    frame(v, c, g);
    f.push_back({(float)((t2 - t0) * 1000) + c, (float)((t1 - t0) * 1000), (float)((t2 - t1) * 1000), c, g, (float)i / 60, W.version - ver});
    if (i % 60 == 0) guard();
    due += 1 / 60.0;
    if (const double w = due - gwNow(); w > 0) gwSleep(w);
    else due = gwNow();
  }
  auto col = [&](float F::*m) {
    std::vector<float> o;
    for (auto &x : f) o.push_back(x.*m);
    return o;
  };
  const auto a = col(&F::all), gp = col(&F::gpu), st = col(&F::stream);
  printf("%-22s CPU half %.2f, 95%% %.2f, 99%% %.2f, worst %.2f   GPU half %.2f, 95%% %.2f, 99%% %.2f, worst %.2f   (%d pictures, %.0f m)\n", q.name.c_str(), mid(a), mid(a, .95f),
         mid(a, .99f), mid(a, 1), mid(gp), mid(gp, .95f), mid(gp, .99f), mid(gp, 1), n, len(q.to - eye));
  std::vector<int> o(f.size());
  for (size_t i = 0; i < o.size(); i++) o[i] = (int)i;
  std::sort(o.begin(), o.end(), [&](int x, int y) { return f[x].all + f[x].gpu > f[y].all + f[y].gpu; });
  for (int i = 0; i < 8 && i < (int)o.size(); i++) {
    const F &x = f[o[i]];
    printf("    at %5.2f s: CPU %6.2f = loading %.2f + world %.2f + drawing %.2f, GPU %.2f, tiles changed %d\n", x.at, x.all, x.stream, x.tick, x.draw, x.gpu, x.tiles);
  }
  table.put(q.name, fmt("%s,%dx%d,%.3f,%.3f,%d,%.3f,%.3f,%.3f,0,0,0,0,0,0,%s,\"flight: CPU 99%% %.2f worst %.2f, GPU 99%% %.2f worst %.2f, loading worst %.2f\"", q.name.c_str(), q.w,
                        q.h, mid(gp), mid(gp, .95f), capClock(), mid(a), mid(a, .95f), mid(col(&F::tick)), when.c_str(), mid(a, .99f), mid(a, 1), mid(gp, .99f), mid(gp, 1), mid(st, 1)));
  const auto px = canvas.read();
  capSave((outDir + "/" + q.name + ".png").c_str(), px.data(), q.w, q.h);
}

static void take(Shot &q) {
  guard();
  firstMs = -1;
  for (double &t : spent) t = 0;
  double t0 = gwNow();
  clean(q);
  const bool free_ = q.how == Shot::FREE;
  vec3 eye = q.eye;
  const vec3 there = free_ ? focusOf(freeView(q, eye)) : q.p;
  spent[0] = gwNow() - t0;
  t0 = gwNow();
  W.stream({there.x, terrainY(there.x, there.z), there.z}, {0, 0, 0}, true);
  const float load = (float)msSince(t0);
  spent[0] += load / 1000;
  t0 = gwNow();
  if (free_ && q.above) eye.y = q.eye.y + groundAt(eye.x, eye.z, terrainY(eye.x, eye.z) + 3);
  View v = freeView(q, eye);
  for (Put &o : q.put)
    if (!o.people) {
      o.p.y = groundAt(o.p.x, o.p.z, terrainY(o.p.x, o.p.z) + 3);
      o.car = cars.spawn(o.kind, o.p, o.yaw, VM_PARKED, o.col);
      if (o.car < 0) continue;
      Vehicle &c = cars.v[o.car];
      c.mission = true;
      if (o.bent)
        for (int i = 0; i < 7; i++) {
          const vec3 d = yawDir(o.yaw + PI + (i - 3) * .35f);
          cars.hurt(o.car, c.at({c.s().half.x * (i < 5 ? .95f : -.2f), .65f, c.s().half.z * (i - 3) * .3f}), d, .42f, -1);
        }
    }
  const vec3 focus = free_ ? focusOf(v) : q.p;
  mcam = ModeCam();
  mcam.yaw = cam.yaw = q.yaw;
  mcam.mode = cam.mode = q.cam;
  float tickMs = 0;
  double worst = 0;
  int ticks = 0;
  auto step = [&](bool drive) {
    game.in.down[K_UP] = drive;
    const double a = gwNow();
    if (free_)
      city(focus, {0, 0, 0});
    else
      game.tick(true);
    const double d = msSince(a);
    if (!ticks) worst = d;
    ticks++;
    if (ticks > 60) tickMs += (float)d;
    if (free_) return;
    if (ticks % 2 == 0) {
      mixSnap(game.shown, game.prev, game.cur, 1);
      v = game.shown.mode == PM_BOARD ? cam.update(game.shown, sk8, 2 * DT, false) : mcam.update(game.shown, 2 * DT);
      if (game.shown.mode == PM_BOARD) mcam.yaw = cam.yaw;
      W.stream(hero.p, {0, 0, 0}, true);
    }
  };
  if (!free_) {
    const float g = groundAt(q.p.x, q.p.z, terrainY(q.p.x, q.p.z) + 3);
    const vec3 p{q.p.x, g, q.p.z};
    player.toFoot(q.how == Shot::CAR ? p : Player::freeNear(p, g + .5f), q.yaw);
    player.board = true;
    if (q.how == Shot::BOARD) {
      player.toBoard();
      sk8.respawn(p, q.yaw);
      sk8.fade = 1;
      cam.init = false;
      cam.blend = 0;
    }
    if (q.how == Shot::CAR)
      if (const int i = cars.spawn(q.kind, p, q.yaw, VM_PARKED); i >= 0) player.enter(i), player.wire = 0;
  }
  for (int i = 0; i < (int)(q.live / DT); i++) step(false);
  if (!free_) {
    if (q.how == Shot::CAR && hero.veh >= 0) cars.v[hero.veh].v = yawDir(q.yaw) * q.speed;
    if (q.how == Shot::BOARD) sk8.vel = yawDir(q.yaw) * q.speed;
    for (int i = 0; i < (int)(q.run / DT); i++) step(true);
  }
  spent[1] = gwNow() - t0;
  if (q.flight) {
    flight(q, eye);
    return;
  }
  float at = 0;
  for (size_t k = 0; k < q.times.size(); k++) {
    for (bool first = true; at < q.times[k] - DT * .5f; at += DT, first = false) {
      if (k == 0 && first)
        for (auto &a : q.ask) askFor(a, true);
      else if ((int)(at / DT) % 4 == 0)
        for (auto &a : q.ask) askFor(a, false);
      step(q.run > 0);
    }
    mixSnap(game.shown, game.prev, game.cur, 1);
    game.shown.shake = 0;
    if (free_) {
      v = freeView(q, eye);
      if (!q.near.empty() && !portrait(q, game.shown, v)) fprintf(stderr, "capture: nobody to portray in %s\n", q.name.c_str());
      shadowFocus(game.shown, v);
    }
    stage(q, game.shown, v.eye);
    v.fade = 1;
    picture(q, q.times.size() > 1 ? q.name + fmt("_%.1fs", q.times[k]) : q.name, v, ticks > 60 ? tickMs / (ticks - 60) : 0);
  }
  printf("    arriving: %.0f ms of loading, %.0f ms for the first step of the city, %.0f ms for the first picture.  The tool: %.1f s loading, %.1f living, %.1f warming up, %.1f measuring, %.1f saving\n", load, worst,
         firstMs, spent[0], spent[1], spent[2], spent[3], spent[4]);
  fflush(stdout);
}

static int run(int n, char **arg) {
  const char *shots = nullptr, *glsl = nullptr;
  std::string only;
  std::vector<std::string> extra;
  double limit = 90;
  bool flicker = false;
  int W0 = 0, H0 = 0;
  for (int i = 1; i < n; i++) {
    const std::string a = arg[i];
    const char *v = i + 1 < n ? arg[i + 1] : "";
    if (a == "-p") wantSplit = true;
    else if (a == "-f") flicker = true;
    else if (a == "-s") shots = v, i++;
    else if (a == "-o") outDir = v, i++;
    else if (a == "-g") glsl = v, i++;
    else if (a == "-k") only = v, i++;
    else if (a == "-a") extra.push_back(v), i++;
    else if (a == "-t") limit = atof(v), i++;
    else if (a == "-z") W0 = atoi(v), H0 = atoi(v + strcspn(v, "x") + (strchr(v, 'x') != nullptr)), i++;
    else {
      fprintf(stderr, "capture: unknown switch %s\n", a.c_str());
      return 2;
    }
  }
  if (const char *g = capBlocked()) {
    fprintf(stderr, "capture: %s is running, nothing done\n", g);
    return 3;
  }
  const double born = gwNow();
  capLimits(std::min(limit, 90.0), 1500);
  std::vector<std::string> line;
  if (shots) {
    FILE *f = fopen(shots, "rb");
    if (!f) {
      fprintf(stderr, "capture: cannot read %s\n", shots);
      return 2;
    }
    char b[4096];
    while (fgets(b, sizeof b, f)) {
      std::string s = b;
      s = s.substr(0, s.find('#'));
      s.erase(s.find_last_not_of(" \t\r\n") + 1);
      if (s.empty()) continue;
      if ((s[0] == ' ' || s[0] == '\t') && !line.empty())
        line.back() += s;
      else
        line.push_back(s);
    }
    fclose(f);
  }
  const size_t listed = line.size();
  line.insert(line.end(), extra.begin(), extra.end());
  std::vector<Shot> todo;
  const auto wanted = cut(only, ",");
  for (size_t i = 0; i < line.size(); i++) {
    Shot q;
    std::string err;
    if (!parse(line[i], q, err)) {
      fprintf(stderr, "capture: %s: %s\n", q.name.c_str(), err.c_str());
      return 2;
    }
    if (W0 > 0 && H0 > 0) q.w = W0, q.h = H0;
    if (flicker && !q.nudge) q.nudge = .02f;
    bool yes = wanted.empty() ? i >= listed || extra.empty() : i >= listed;
    for (auto &w : wanted) yes |= w.back() == '*' ? !q.name.compare(0, w.size() - 1, w, 0, w.size() - 1) : q.name == w;
    if (yes) todo.push_back(q);
  }
  std::string chip;
  if (!capOpen(chip)) {
    fprintf(stderr, "capture: no OpenGL 4.1 without a window\n");
    return 2;
  }
  capClock();
  printf("%s, ready after %.1f s\n", chip.c_str(), gwNow() - born);
  hookGL();
  shaderTexts(glsl);
  snd.begun = true;  // no sound is made at all
  const double t0 = gwNow();
  game.init();
  glFinish();
  printf("city ready in %.1f s, %.0f MB\n", gwNow() - t0, capMemory());
  fflush(stdout);
  {
    const time_t t = time(nullptr);
    char b[32];
    strftime(b, sizeof b, "%H:%M:%S", localtime(&t));
    when = b;
  }
  keepAll();
  if (!table.open(outDir + "/times.csv", "name,size,gpu,gpu90,mhz,cpu,cpu90,tick,triangles,seen,calls,people,cars,flicker,when,parts") ||
      (wantSplit && !passes.open(outDir + "/passes.csv", "name,pass,what,ms,triangles,calls,cover"))) {
    fprintf(stderr, "capture: cannot write to %s\n", outDir.c_str());
    leave(2);
  }
  for (Shot &q : todo) take(q);
  printf("done in %.1f s, %.0f MB\n", gwNow() - t0, capMemory());
  leave(0);
}
}  // namespace cap

int main(int n, char **arg) { return cap::run(n, arg); }
