// What Android and the test rig on Linux share: files, time, lettering from TrueType files, and the pointers to OpenGL. The phone's own side (window, touch,
// sound) is in app.cpp, OpenGL ES in es.cpp.
#include "platform.h"

#include <dlfcn.h>
#include <time.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

#define X(n, T) T gw_##n = nullptr;
#include "../windows/gl_functions.inc"
#undef X

// ============================================================================
//  Files and time
// ============================================================================
int gwReplaceFile(const char *from, const char *to) { return rename(from, to); }
double gwNow() {
  timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}
void gwSleep(double s) {
  if (s <= 0) return;
  timespec t = {(time_t)s, (long)((s - std::floor(s)) * 1e9)};
  nanosleep(&t, nullptr);
}

#include "../shared/painter.inc"
#include "truetype.inc"

// ============================================================================
//  Lettering
// ============================================================================
struct Face {
  TrueType t;
  double sx = 1, sy = 1, fat = 0, slant = 0, cap = .7;  // how the font is stretched to take the room of the Mac one; fat: ems added on each side of a stroke
  std::map<int, Outline> glyph;
  std::map<int, double> kern;
  Face *other = nullptr;  // for letters this one lacks
  std::mutex lock;

  void kerning() {
    std::vector<int> g;
    std::map<int, std::vector<int>> back;
    for (int c = 32; c < 127; c++)
      if (const int k = t.glyph((uint32_t)c)) {
        if (!back.count(k)) g.push_back(k);
        back[k].push_back(c);
      }
    t.pairs(g);
    for (auto &q : t.kern) {
      const auto a = back.find((int)(q.first >> 16)), b = back.find((int)(q.first & 0xffff));
      if (a == back.end() || b == back.end()) continue;
      for (int i : a->second)
        for (int j : b->second) kern[i << 16 | j] = (double)q.second / t.em * sx;
    }
  }
  // Moves every point outwards along the middle of its two edges. Outer outlines run clockwise and inner ones the other way, so strokes grow on both sides.
  static void thicken(Poly &p, double d) {
    Poly o = p;
    if (o.size() > 1 && std::hypot(o[0].x - o.back().x, o[0].y - o.back().y) < 1e-6) o.pop_back();
    const size_t n = o.size();
    if (n < 3) return;
    p.assign(n, P2{0, 0});
    for (size_t i = 0; i < n; i++) {
      const P2 a = o[(i + n - 1) % n], b = o[i], c = o[(i + 1) % n];
      double ux = b.x - a.x, uy = b.y - a.y, vx = c.x - b.x, vy = c.y - b.y;
      const double ul = std::hypot(ux, uy), vl = std::hypot(vx, vy);
      if (ul < 1e-9 || vl < 1e-9) {
        p[i] = b;
        continue;
      }
      ux /= ul, uy /= ul, vx /= vl, vy /= vl;
      double nx = -(uy + vy), ny = ux + vx;
      const double l = std::hypot(nx, ny), k = l > .35 ? 2 / (l * l) : 0;  // as long as a corner is not too sharp its edges move by d
      p[i] = {b.x + nx * d * k, b.y + ny * d * k};
    }
  }
  const Outline &get(int c) {
    std::lock_guard<std::mutex> l(lock);
    auto it = glyph.find(c);
    if (it != glyph.end()) return it->second;
    const int g = t.glyph((uint32_t)c);
    if (!g && other) return glyph[c] = other->get(c);
    Outline o;
    o.p = t.outline(g, o.adv);
    double lx = 1e9, ly = 1e9, hx = -1e9, hy = -1e9;
    for (auto &p : o.p) {
      if (fat != 0) thicken(p, fat);
      for (auto &q : p) {
        q = {(q.x + q.y * slant + fat) * sx, q.y * sy};
        lx = std::min(lx, q.x), hx = std::max(hx, q.x);
        ly = std::min(ly, q.y), hy = std::max(hy, q.y);
      }
    }
    o.adv = (o.adv + 2 * fat) * sx;
    if (hx >= lx) o.box = CGRectMake(lx, ly, hx - lx, hy - ly);
    return glyph[c] = std::move(o);
  }
};

// Mac typefaces and what comes closest among the fonts every Android phone has (Roboto is one file for all weights and widths since Android 12, before that
// one file each). Below them those of a Linux machine, for the test rig. The first one that is there is taken.
static Face *faceFor(const std::string &mac) {
  struct Pick {
    const char *mac, *file;
    int wght, wdth;  // 0: the file has only one
    double sx, sy, fat, slant;
  };
  static const Pick PICK[] = {
      {"HelveticaNeue-CondensedBlack", "Roboto-Regular.ttf", 900, 75, .98, 1, .004, 0},
      {"HelveticaNeue-CondensedBlack", "Roboto-Black.ttf", 0, 0, .80, 1, 0, 0},
      {"HelveticaNeue-CondensedBlack", "liberation/LiberationSans-Bold.ttf", 0, 0, .74, 1, .022, 0},
      {"HelveticaNeue-CondensedBold", "Roboto-Regular.ttf", 700, 75, 1, 1, 0, 0},
      {"HelveticaNeue-CondensedBold", "RobotoCondensed-Bold.ttf", 0, 0, 1, 1, 0, 0},
      {"HelveticaNeue-CondensedBold", "liberation/LiberationSans-Bold.ttf", 0, 0, .82, 1, 0, 0},
      {"Helvetica-Bold", "Roboto-Regular.ttf", 700, 100, 1.02, 1, 0, 0},
      {"Helvetica-Bold", "Roboto-Bold.ttf", 0, 0, 1.02, 1, 0, 0},
      {"MarkerFelt-Wide", "ComingSoon.ttf", 0, 0, .86, 1.06, .030, 0},
      {"MarkerFelt-Wide", "liberation/LiberationSans-Bold.ttf", 0, 0, .80, 1, .006, .12},
      {"Impact", "Roboto-Regular.ttf", 900, 75, .90, 1.12, .012, 0},
      {"Impact", "RobotoCondensed-Bold.ttf", 0, 0, .92, 1.12, .030, 0},
      {"Impact", "liberation/LiberationSans-Bold.ttf", 0, 0, .66, 1.10, .030, 0},
      {"Futura-CondensedExtraBold", "Roboto-Regular.ttf", 900, 75, .86, 1.06, .012, 0},
      {"Futura-CondensedExtraBold", "RobotoCondensed-Bold.ttf", 0, 0, .88, 1.06, .028, 0},
      {"Futura-CondensedExtraBold", "liberation/LiberationSans-Bold.ttf", 0, 0, .64, 1.04, .028, 0},
      {"Copperplate-Bold", "NotoSerif-Bold.ttf", 0, 0, .95, .95, 0, 0},
      {"Copperplate-Bold", "liberation/LiberationSerif-Bold.ttf", 0, 0, 1, 1, 0, 0},
      {"BrushScriptMT", "DancingScript-Bold.ttf", 0, 0, 1, 1.05, .006, 0},
      {"BrushScriptMT", "DancingScript-Regular.ttf", 700, 0, 1, 1.05, .006, 0},
      {"BrushScriptMT", "liberation/LiberationSerif-BoldItalic.ttf", 0, 0, .9, 1, 0, .1},
      {"Rockwell-Bold", "NotoSerif-Bold.ttf", 0, 0, 1, 1, .006, 0},
      {"Rockwell-Bold", "liberation/LiberationSerif-Bold.ttf", 0, 0, 1.05, 1, .008, 0},
      {"Chalkduster", "ComingSoon.ttf", 0, 0, 1, 1, .018, 0},
      {"Chalkduster", "liberation/LiberationSans-Bold.ttf", 0, 0, .95, 1, -.01, .08},
      {"Menlo-Bold", "DroidSansMono.ttf", 0, 0, 1, 1, .018, 0},
      {"Menlo-Bold", "dejavu/DejaVuSansMono-Bold.ttf", 0, 0, 1, 1, 0, 0},
      {"DINCondensed-Bold", "Roboto-Regular.ttf", 700, 75, .88, 1.04, 0, 0},
      {"DINCondensed-Bold", "RobotoCondensed-Bold.ttf", 0, 0, .88, 1.04, 0, 0},
      {"DINCondensed-Bold", "liberation/LiberationSans-Bold.ttf", 0, 0, .70, 1.04, 0, 0},
      {"", "NotoSansSymbols-Regular-Subsetted.ttf", 0, 0, 1, 1, 0, 0},
      {"", "dejavu/DejaVuSans-Bold.ttf", 0, 0, 1, 1, 0, 0},
      {nullptr, "Roboto-Regular.ttf", 700, 100, 1.02, 1, 0, 0},
      {nullptr, "Roboto-Bold.ttf", 0, 0, 1.02, 1, 0, 0},
      {nullptr, "DroidSans-Bold.ttf", 0, 0, 1, 1, 0, 0},
      {nullptr, "liberation/LiberationSans-Bold.ttf", 0, 0, 1, 1, 0, 0},
      {nullptr, "dejavu/DejaVuSans-Bold.ttf", 0, 0, .9, 1, 0, 0},
      {nullptr, "Roboto-Regular.ttf", 0, 0, 1.02, 1, .016, 0}};
  static std::mutex m;
  static std::map<std::string, Face *> all;
  Face *spare = nullptr;
  if (!mac.empty()) spare = faceFor("");
  std::lock_guard<std::mutex> l(m);
  Face *&f = all[mac];
  if (f) return f;
  f = new Face;
  bool found = false;
  for (auto &p : PICK) {
    if (found) break;
    if (p.mac && mac != p.mac) continue;
    for (const char *dir : {(const char *)getenv("GRIDLOCK_FONTS"), "/system/fonts", "/usr/share/fonts/truetype"}) {
      if (!dir) continue;
      TrueType t;
      if (!t.open((std::string(dir) + "/" + p.file).c_str())) continue;
      if (p.wght && !t.table("fvar")) continue;  // an old Roboto of one weight only: its heavy sisters are further down the list
      if (p.wght || p.wdth) t.stand({{TrueType::T("wght"), (float)p.wght}, {TrueType::T("wdth"), (float)(p.wdth ? p.wdth : 100)}});
      f->t = std::move(t);
      f->sx = p.sx, f->sy = p.sy, f->fat = p.fat, f->slant = p.slant;
      found = true;
      break;
    }
  }
  if (!found) gwFail("No fonts were found on this device.");
  f->other = spare;
  f->kerning();
  if (const Outline &h = f->get('H'); h.box.size.height > 0) f->cap = h.box.size.height;
  return f;
}

#include "../shared/lettering.inc"

// ============================================================================
//  OpenGL
// ============================================================================
// Without a driver: names are handed out, everything succeeds and nothing happens.
namespace nothing {
static void none() {}
static void gen(GLsizei n, GLuint *o) {
  static std::atomic<GLuint> next{1};
  for (GLsizei i = 0; i < n; i++) o[i] = next++;
}
static GLuint make() {
  GLuint o;
  gen(1, &o);
  return o;
}
static GLuint shader(GLenum) { return make(); }
static void one(GLuint, GLenum, GLint *o) { *o = 1; }
static void time(GLuint, GLenum, GLuint64 *o) { *o = 1; }
static void log(GLuint, GLsizei n, GLsizei *l, GLchar *o) {
  if (l) *l = 0;
  if (n > 0) *o = 0;
}
static GLint place(GLuint, const GLchar *) { return 0; }
static GLuint block(GLuint, const GLchar *) { return 0; }
static void *find(const char *n) {
  if (!strncmp(n, "glGen", 5) && strcmp(n, "glGenerateMipmap")) return (void *)gen;
  if (!strcmp(n, "glCreateShader")) return (void *)shader;
  if (!strcmp(n, "glCreateProgram")) return (void *)make;
  if (!strcmp(n, "glGetShaderiv") || !strcmp(n, "glGetProgramiv") || !strcmp(n, "glGetQueryObjectiv")) return (void *)one;
  if (!strcmp(n, "glGetQueryObjectui64v")) return (void *)time;
  if (!strcmp(n, "glGetShaderInfoLog") || !strcmp(n, "glGetProgramInfoLog")) return (void *)log;
  if (!strcmp(n, "glGetUniformLocation")) return (void *)place;
  if (!strcmp(n, "glGetUniformBlockIndex")) return (void *)block;
  return (void *)none;
}
}  // namespace nothing

void *esFind(const char *name, void *(*get)(const char *));  // es.cpp
void gwLoadGL(void *(*get)(const char *), bool es) {
#define X(n, T) \
  if (!(gw_##n = (T)(get ? es ? esFind(#n, get) : get(#n) : nothing::find(#n)))) gwFail("The graphics driver lacks " #n ".");
#include "../windows/gl_functions.inc"
#undef X
}

#ifndef __ANDROID__
GwPad gwPad;
void gwRumble(float, float) {}
// ============================================================================
//  The test rig on Linux: no window, no input; sound is asked for by the test itself; packed files come from the folders they are kept in
// ============================================================================
void gwFail(const char *text) {
  fprintf(stderr, "%s\n", text);
  exit(1);
}
const uint8_t *gwPack(const char *name, size_t &n) {
  static std::map<std::string, std::vector<uint8_t>> all;
  const std::string root = getenv("GRIDLOCK_ROOT") ? getenv("GRIDLOCK_ROOT") : ".";
  std::vector<uint8_t> &v = all[name];
  if (v.empty())
    if (FILE *f = fopen((root + (!strcmp(name, "VOICES") ? "/voices/voices.pak" : "/sounds/sounds.pak")).c_str(), "rb")) {
      uint8_t b[65536];
      for (size_t k; (k = fread(b, 1, sizeof b, f)) > 0;) v.insert(v.end(), b, b + k);
      fclose(f);
    }
  n = v.size();
  return n ? v.data() : nullptr;
}
struct GwAudio {};
GwAudio *gwAudioStart(void (*)(void *, float *, float *, int), void *, int) { return new GwAudio; }
void gwAudioStop(GwAudio *a) { delete a; }
float gwAudioPeak() { return 0; }
bool gwOpen(int, int, const char *, void (*)(const GwEvent &)) { return true; }
void gwClose() {}
void gwPump() {}
void gwSize(int &, int &) {}
bool gwActive() { return true; }
bool gwSeen() { return true; }
bool gwPointerInside() { return true; }
void gwGrab(bool) {}
void gwToggleFull() {}
bool gwFull() { return true; }
double gwHz() { return 60; }
void gwSwap() {}
void gwIcon(const uint8_t *, int) {}
char gwKeyLabel(char c) { return c; }
bool gwWaits() { return true; }
void gwSetup() {}
#endif
