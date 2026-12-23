// The Windows side of GRIDLOCK '02: window and input (Win32), OpenGL 4.1 (WGL), sound (WASAPI), and a small painter that
// stands in for Core Graphics and Core Text. Glyph outlines come from the fonts installed on this PC, through GDI.
#define _WIN32_WINNT 0x0A00
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define UNICODE
#define _UNICODE
#include <initguid.h>
#include <windows.h>
#include <windowsx.h>
#include <audioclient.h>
#include <avrt.h>
#include <dwmapi.h>
#include <mmdeviceapi.h>
#include <mmsystem.h>
#include <shellapi.h>

#include "platform.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// Laptops with two graphics chips: ask for the fast one.
extern "C" {
__declspec(dllexport) DWORD NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

#define X(n, T) T gw_##n = nullptr;
#include "gl_functions.inc"
#undef X

// ============================================================================
//  Files, memory, time
// ============================================================================
void *mmap(void *, size_t bytes, int, int, int, int) {
  void *p = VirtualAlloc(nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
  if (!p) gwFail("Not enough memory.");
  return p;
}
int munmap(void *p, size_t) { return VirtualFree(p, 0, MEM_RELEASE) ? 0 : -1; }
int gwReplaceFile(const char *from, const char *to) {
  return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ? 0 : -1;
}
double gwNow() {
  static const double k = [] {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return 1.0 / (double)f.QuadPart;
  }();
  LARGE_INTEGER t;
  QueryPerformanceCounter(&t);
  return (double)t.QuadPart * k;
}
void gwSleep(double s) {
  if (s <= 0) return;
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 2
#endif
  static thread_local HANDLE t = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
  LARGE_INTEGER d;
  d.QuadPart = -(LONGLONG)(s * 1e7);
  if (t && SetWaitableTimer(t, &d, 0, nullptr, nullptr, FALSE))
    WaitForSingleObject(t, INFINITE);
  else
    Sleep((DWORD)(s * 1000));
}
static HWND wnd;
void gwFail(const char *text) {
  fprintf(stderr, "%s\n", text);
  fflush(stderr);
  if (!GetEnvironmentVariableA("GRIDLOCK_QUIET", nullptr, 0)) MessageBoxA(wnd, text, "Gridlock '02", MB_OK | MB_ICONERROR);
  ExitProcess(1);
}

// ============================================================================
//  Painter: coverage is computed exactly from signed areas, then blended
// ============================================================================
struct P2 {
  double x, y;
};
typedef std::vector<P2> Poly;

struct GwContext {
  uint8_t *px;
  int w, h, stride, comp;
  struct State {
    double a = 1, b = 0, c = 0, d = 1, tx = 0, ty = 0, lw = 1;
    double fill[4] = {0, 0, 0, 1}, stroke[4] = {0, 0, 0, 1};
    int cap = kCGLineCapButt, text = kCGTextFill;
    bool clear = false;
    int x0, y0, x1, y1;  // clip in memory rows and columns
  } s;
  std::vector<State> stack;
  struct Sub {
    Poly p;
    bool closed = false;
  };
  std::vector<Sub> path;
  P2 pen{0, 0};

  P2 dev(P2 p) const { return {s.a * p.x + s.c * p.y + s.tx, h - (s.b * p.x + s.d * p.y + s.ty)}; }
  double zoom() const { return std::sqrt(std::fabs(s.a * s.d - s.b * s.c)); }

  void dab(uint8_t *q, const double *c, double k, bool clear) const {  // k: how much of the pixel is covered
    if (clear) {
      for (int i = 0; i < comp; i++) q[i] = (uint8_t)(q[i] * (1 - k) + .5);
      return;
    }
    const double a = c[3] * k, r = 1 - a;
    if (comp == 1)
      q[0] = (uint8_t)std::min(255., (.299 * c[0] + .587 * c[1] + .114 * c[2]) * 255 * a + q[0] * r + .5);
    else {
      for (int i = 0; i < 3; i++) q[i] = (uint8_t)std::min(255., c[i] * 255 * a + q[i] * r + .5);
      q[3] = (uint8_t)std::min(255., 255 * a + q[3] * r + .5);
    }
  }

  // Polygons in memory coordinates. Windings add up, so the inner outline of a ring or a letter runs the other way round.
  void fillDev(const std::vector<Poly> &ps, const double *col) {
    double lx = 1e9, ly = 1e9, hx = -1e9, hy = -1e9;
    for (auto &p : ps)
      for (auto &q : p) {
        lx = std::min(lx, q.x), hx = std::max(hx, q.x);
        ly = std::min(ly, q.y), hy = std::max(hy, q.y);
      }
    if (hx < lx) return;
    const int x0 = std::max(s.x0, (int)std::floor(std::max(lx, -1e6))), x1 = std::min(s.x1, (int)std::ceil(std::min(hx, 1e6)));
    const int y0 = std::max(s.y0, (int)std::floor(std::max(ly, -1e6))), y1 = std::min(s.y1, (int)std::ceil(std::min(hy, 1e6)));
    if (x0 >= x1 || y0 >= y1) return;
    const int W = x1 - x0, H = y1 - y0, S = W + 3;
    std::vector<double> acc((size_t)S * H, 0.);
    for (auto &p : ps)
      for (size_t i = 0; i < p.size(); i++) {
        P2 a = p[i], b = p[(i + 1) % p.size()];
        edge(acc.data(), S, W, H, a.x - x0, a.y - y0, b.x - x0, b.y - y0);
      }
    for (int y = 0; y < H; y++) {
      const double *r = &acc[(size_t)y * S];
      uint8_t *q = px + (size_t)(y + y0) * stride + (size_t)x0 * comp;
      double sum = 0;
      for (int x = 0; x < W; x++, q += comp) {
        sum += r[x];
        const double k = std::min(1., std::fabs(sum));
        if (k > .002) dab(q, col, k, s.clear);
      }
    }
  }
  static void edge(double *acc, int S, int W, int H, double x0, double y0, double x1, double y1) {
    if (y0 == y1) return;
    double dir = 1;
    if (y0 > y1) std::swap(x0, x1), std::swap(y0, y1), dir = -1;
    if (y1 <= 0 || y0 >= H) return;
    const double k = (x1 - x0) / (y1 - y0);
    if (y0 < 0) x0 -= y0 * k, y0 = 0;
    if (y1 > H) y1 = H;
    double x = x0;
    for (int y = (int)y0; y < H && y < y1; y++) {
      double *a = acc + (size_t)y * S;
      const double dy = std::min(y + 1., y1) - std::max((double)y, y0), nx = x + k * dy, d = dy * dir;
      double l = std::clamp(std::min(x, nx), 0., (double)W), r = std::clamp(std::max(x, nx), 0., (double)W);
      x = nx;
      const double lf = std::floor(l);
      const int li = (int)lf, ri = (int)std::ceil(r);
      if (ri <= li + 1) {
        const double m = .5 * (l + r) - lf;
        a[li] += d - d * m;
        a[li + 1] += d * m;
      } else {
        const double s = 1 / (r - l), f = l - lf, a0 = .5 * s * (1 - f) * (1 - f), e = r - ri + 1, am = .5 * s * e * e;
        a[li] += d * a0;
        if (ri == li + 2)
          a[li + 1] += d * (1 - a0 - am);
        else {
          const double a1 = s * (1.5 - f);
          a[li + 1] += d * (a1 - a0);
          for (int i = li + 2; i < ri - 1; i++) a[i] += d * s;
          a[ri - 1] += d * (1 - (a1 + (ri - li - 3) * s) - am);
        }
        a[ri] += d * am;
      }
    }
  }
  void fillUser(const std::vector<Poly> &ps, const double *col) {
    std::vector<Poly> o = ps;
    for (auto &p : o)
      for (auto &q : p) q = dev(q);
    fillDev(o, col);
  }
  void rect(CGRect r, const double *col, bool clear) {
    if (s.b != 0 || s.c != 0) {
      const double x = r.origin.x, y = r.origin.y, X = x + r.size.width, Y = y + r.size.height;
      const bool was = s.clear;
      s.clear = clear;
      fillUser({{{x, y}, {X, y}, {X, Y}, {x, Y}}}, col);
      s.clear = was;
      return;
    }
    P2 a = dev({r.origin.x, r.origin.y}), b = dev({r.origin.x + r.size.width, r.origin.y + r.size.height});
    if (a.x > b.x) std::swap(a.x, b.x);
    if (a.y > b.y) std::swap(a.y, b.y);
    a = {std::max(a.x, (double)s.x0), std::max(a.y, (double)s.y0)};
    b = {std::min(b.x, (double)s.x1), std::min(b.y, (double)s.y1)};
    if (a.x >= b.x || a.y >= b.y) return;
    const int x0 = (int)std::floor(a.x), x1 = (int)std::ceil(b.x), y0 = (int)std::floor(a.y), y1 = (int)std::ceil(b.y);
    uint8_t solid[4] = {};
    if (!clear) dab(solid, col, 1, false);
    for (int y = y0; y < y1; y++) {
      const double ky = std::min(b.y, y + 1.) - std::max(a.y, (double)y);
      uint8_t *q = px + (size_t)y * stride + (size_t)x0 * comp;
      for (int x = x0; x < x1; x++, q += comp) {
        const double k = ky * (std::min(b.x, x + 1.) - std::max(a.x, (double)x));
        if (k > .998 && (clear || col[3] >= 1))
          memcpy(q, solid, comp);
        else if (k > .002)
          dab(q, col, k, clear);
      }
    }
  }

  // Lines are measured, not outlined: a pixel is covered by how near it is to the line. Joins are round.
  void strokeUser(const std::vector<Sub> &subs, const double *col) {
    const double z = zoom(), half = s.lw * .5 * z, det = s.a * s.d - s.b * s.c;
    if (det == 0 || half <= 0) return;
    double lx = 1e9, ly = 1e9, hx = -1e9, hy = -1e9;
    const double stretch = std::max(std::hypot(s.a, s.b), std::hypot(s.c, s.d)) * s.lw * .5 + 1.5;
    for (auto &q : subs)
      for (auto &u : q.p) {
        const P2 p = dev(u);
        lx = std::min(lx, p.x), hx = std::max(hx, p.x);
        ly = std::min(ly, p.y), hy = std::max(hy, p.y);
      }
    if (hx < lx) return;
    const int x0 = std::max((double)s.x0, std::floor(lx - stretch)), x1 = std::min((double)s.x1, std::ceil(hx + stretch));
    const int y0 = std::max((double)s.y0, std::floor(ly - stretch)), y1 = std::min((double)s.y1, std::ceil(hy + stretch));
    if (x0 >= x1 || y0 >= y1) return;
    const int W = x1 - x0;
    std::vector<float> cov((size_t)W * (y1 - y0), 0.f);
    for (auto &q : subs) {
      const size_t n = q.p.size(), m = q.closed ? n : n - 1;
      if (n < 2) continue;
      for (size_t i = 0; i < m; i++) {
        const P2 a = q.p[i], b = q.p[(i + 1) % n];
        const double dx = b.x - a.x, dy = b.y - a.y, L2 = dx * dx + dy * dy, L = std::sqrt(L2);
        if (L2 < 1e-12) continue;
        const bool butt0 = !q.closed && i == 0 && s.cap == kCGLineCapButt, butt1 = !q.closed && i + 1 == m && s.cap == kCGLineCapButt;
        const P2 A = dev(a), B = dev(b);
        const int sx0 = std::max((double)x0, std::floor(std::min(A.x, B.x) - stretch)), sx1 = std::min((double)x1, std::ceil(std::max(A.x, B.x) + stretch));
        const int sy0 = std::max((double)y0, std::floor(std::min(A.y, B.y) - stretch)), sy1 = std::min((double)y1, std::ceil(std::max(A.y, B.y) + stretch));
        for (int y = sy0; y < sy1; y++)
          for (int x = sx0; x < sx1; x++) {
            const double X = x + .5 - s.tx, Y = h - (y + .5) - s.ty;
            const double ux = (s.d * X - s.c * Y) / det - a.x, uy = (s.a * Y - s.b * X) / det - a.y, t = (ux * dx + uy * dy) / L2;
            const double tc = std::clamp(t, butt0 ? -1e9 : 0., butt1 ? 1e9 : 1.);
            const double d = std::hypot(ux - dx * tc, uy - dy * tc) * z;
            double k = std::clamp(half - d + .5, 0., 1.) - std::clamp(-half - d + .5, 0., 1.);
            if (butt0) k *= std::clamp(t * L * z + .5, 0., 1.);
            if (butt1) k *= std::clamp((1 - t) * L * z + .5, 0., 1.);
            float &o = cov[(size_t)(y - y0) * W + x - x0];
            o = std::max(o, (float)k);
          }
      }
    }
    for (int y = y0; y < y1; y++)
      for (int x = x0; x < x1; x++)
        if (const float k = cov[(size_t)(y - y0) * W + x - x0]; k > .002f) dab(px + (size_t)y * stride + (size_t)x * comp, col, k, s.clear);
  }
  Poly ellipse(double cx, double cy, double rx, double ry, bool back) const {
    const int n = std::clamp((int)(std::sqrt(std::max(rx, ry) * zoom()) * 8), 12, 256);
    Poly p(n);
    for (int i = 0; i < n; i++) {
      const double a = (back ? -i : i) * 6.283185307179586 / n;
      p[i] = {cx + std::cos(a) * rx, cy + std::sin(a) * ry};
    }
    return p;
  }
};

CGContextRef CGBitmapContextCreate(void *px, size_t w, size_t h, size_t, size_t stride, CGColorSpaceRef cs, int) {
  GwContext *g = new GwContext;
  g->px = (uint8_t *)px;
  g->w = (int)w;
  g->h = (int)h;
  g->stride = (int)stride;
  g->comp = cs;
  g->s.x0 = g->s.y0 = 0;
  g->s.x1 = g->w;
  g->s.y1 = g->h;
  return g;
}
void CGContextRelease(CGContextRef g) { delete g; }
void CGContextSaveGState(CGContextRef g) { g->stack.push_back(g->s); }
void CGContextRestoreGState(CGContextRef g) {
  if (g->stack.empty()) return;
  g->s = g->stack.back();
  g->stack.pop_back();
}
void CGContextTranslateCTM(CGContextRef g, double x, double y) {
  auto &s = g->s;
  s.tx += s.a * x + s.c * y;
  s.ty += s.b * x + s.d * y;
}
void CGContextScaleCTM(CGContextRef g, double x, double y) {
  auto &s = g->s;
  s.a *= x, s.b *= x, s.c *= y, s.d *= y;
}
void CGContextRotateCTM(CGContextRef g, double t) {
  auto &s = g->s;
  const double k = std::cos(t), n = std::sin(t), a = s.a, b = s.b, c = s.c, d = s.d;
  if (n == 0) return;
  s.a = a * k + c * n, s.b = b * k + d * n;
  s.c = c * k - a * n, s.d = d * k - b * n;
}
void CGContextClipToRect(CGContextRef g, CGRect r) {
  double lx = 1e9, ly = 1e9, hx = -1e9, hy = -1e9;
  for (int i = 0; i < 4; i++) {
    const P2 p = g->dev({r.origin.x + (i & 1) * r.size.width, r.origin.y + (i >> 1) * r.size.height});
    lx = std::min(lx, p.x), hx = std::max(hx, p.x);
    ly = std::min(ly, p.y), hy = std::max(hy, p.y);
  }
  auto &s = g->s;
  s.x0 = std::max((double)s.x0, std::round(lx)), s.x1 = std::min((double)s.x1, std::round(hx));
  s.y0 = std::max((double)s.y0, std::round(ly)), s.y1 = std::min((double)s.y1, std::round(hy));
}
static void colour(double *o, double r, double g, double b, double a) {
  o[0] = std::clamp(r, 0., 1.), o[1] = std::clamp(g, 0., 1.), o[2] = std::clamp(b, 0., 1.), o[3] = std::clamp(a, 0., 1.);
}
void CGContextSetRGBFillColor(CGContextRef c, double r, double g, double b, double a) { colour(c->s.fill, r, g, b, a); }
void CGContextSetRGBStrokeColor(CGContextRef c, double r, double g, double b, double a) { colour(c->s.stroke, r, g, b, a); }
void CGContextSetGrayFillColor(CGContextRef c, double g, double a) { colour(c->s.fill, g, g, g, a); }
void CGContextSetLineWidth(CGContextRef g, double w) { g->s.lw = w; }
void CGContextSetLineCap(CGContextRef g, int c) { g->s.cap = c; }
void CGContextSetBlendMode(CGContextRef g, int) { g->s.clear = true; }
void CGContextSetTextDrawingMode(CGContextRef g, int m) { g->s.text = m; }
void CGContextSetTextPosition(CGContextRef g, double x, double y) { g->pen = {x, y}; }
void CGContextFillRect(CGContextRef g, CGRect r) { g->rect(r, g->s.fill, g->s.clear); }
void CGContextClearRect(CGContextRef g, CGRect r) { g->rect(r, g->s.fill, true); }
void CGContextStrokeRect(CGContextRef g, CGRect r) {
  const double k = g->s.lw * .5, x = r.origin.x, y = r.origin.y, X = x + r.size.width, Y = y + r.size.height;
  std::vector<Poly> p = {{{x - k, y - k}, {X + k, y - k}, {X + k, Y + k}, {x - k, Y + k}}};
  if (X - x > 2 * k && Y - y > 2 * k) p.push_back({{x + k, y + k}, {x + k, Y - k}, {X - k, Y - k}, {X - k, y + k}});
  g->fillUser(p, g->s.stroke);
}
void CGContextFillEllipseInRect(CGContextRef g, CGRect r) {
  const double a = r.size.width * .5, b = r.size.height * .5;
  g->fillUser({g->ellipse(r.origin.x + a, r.origin.y + b, a, b, false)}, g->s.fill);
}
void CGContextStrokeEllipseInRect(CGContextRef g, CGRect r) {
  const double a = r.size.width * .5, b = r.size.height * .5, x = r.origin.x + a, y = r.origin.y + b, k = g->s.lw * .5;
  std::vector<Poly> p = {g->ellipse(x, y, a + k, b + k, false)};
  if (a > k && b > k) p.push_back(g->ellipse(x, y, a - k, b - k, true));
  g->fillUser(p, g->s.stroke);
}
void CGContextMoveToPoint(CGContextRef g, double x, double y) { g->path.push_back({{{x, y}}, false}); }
void CGContextAddLineToPoint(CGContextRef g, double x, double y) {
  if (!g->path.empty()) g->path.back().p.push_back({x, y});
}
void CGContextAddQuadCurveToPoint(CGContextRef g, double cx, double cy, double x, double y) {
  if (g->path.empty()) return;
  Poly &p = g->path.back().p;
  const P2 a = p.back();
  for (int i = 1; i <= 16; i++) {
    const double t = i / 16., u = 1 - t;
    p.push_back({u * u * a.x + 2 * u * t * cx + t * t * x, u * u * a.y + 2 * u * t * cy + t * t * y});
  }
}
void CGContextClosePath(CGContextRef g) {
  if (!g->path.empty()) g->path.back().closed = true;
}
void CGContextFillPath(CGContextRef g) {
  std::vector<Poly> p;
  for (auto &q : g->path) p.push_back(q.p);
  g->path.clear();
  g->fillUser(p, g->s.fill);
}
void CGContextStrokePath(CGContextRef g) {
  g->strokeUser(g->path, g->s.stroke);
  g->path.clear();
}

// ============================================================================
//  Lettering
// ============================================================================
struct Outline {  // in ems
  std::vector<Poly> p;
  double adv = 0;
  CGRect box{{0, 0}, {0, 0}};
};
struct Face {
  static constexpr int EM = 1024;
  HDC dc = nullptr;
  HFONT font = nullptr;
  bool rounded = false;
  double sx = 1, sy = 1, cap = .7;  // how this PC's font is stretched to take the room of the Mac one
  std::map<int, Outline> glyph;
  std::map<int, double> kern;
  Face *other = nullptr;  // for letters this one lacks
  std::mutex lock;

  bool open(const wchar_t *name, int weight) {
    LOGFONTW f = {};
    f.lfHeight = -EM;
    f.lfWeight = weight;
    f.lfCharSet = DEFAULT_CHARSET;
    f.lfOutPrecision = OUT_TT_ONLY_PRECIS;
    wcsncpy(f.lfFaceName, name, LF_FACESIZE - 1);
    font = CreateFontIndirectW(&f);
    dc = CreateCompatibleDC(nullptr);
    SelectObject(dc, font);
    wchar_t got[LF_FACESIZE] = {};
    GetTextFaceW(dc, LF_FACESIZE, got);
    if (!_wcsicmp(got, name)) return true;
    DeleteDC(dc);
    DeleteObject(font);
    return false;
  }
  void kerning() {
    const DWORD n = GetKerningPairsW(dc, 0, nullptr);
    std::vector<KERNINGPAIR> k(n);
    if (n) GetKerningPairsW(dc, n, k.data());
    for (auto &q : k) kern[q.wFirst << 16 | q.wSecond] = (double)q.iKernAmount / EM * sx;
  }
  static double fx(FIXED f) { return f.value + f.fract / 65536.; }
  const Outline &get(int c) {
    std::lock_guard<std::mutex> l(lock);
    auto it = glyph.find(c);
    if (it != glyph.end()) return it->second;
    Outline o;
    WORD ix = 0xffff;
    const wchar_t ch = (wchar_t)c;
    GetGlyphIndicesW(dc, &ch, 1, &ix, GGI_MARK_NONEXISTING_GLYPHS);
    if (ix == 0xffff && other) return glyph[c] = other->get(c);
    GLYPHMETRICS gm = {};
    const MAT2 id = {{0, 1}, {0, 0}, {0, 0}, {0, 1}};
    const UINT how = GGO_NATIVE | GGO_UNHINTED;
    const DWORD n = GetGlyphOutlineW(dc, c, how, &gm, 0, nullptr, &id);
    if (n != GDI_ERROR) {
      std::vector<uint8_t> b(n);
      if (n) GetGlyphOutlineW(dc, c, how, &gm, n, b.data(), &id);
      o.adv = (double)gm.gmCellIncX / EM * sx;
      for (DWORD i = 0; i + sizeof(TTPOLYGONHEADER) <= n;) {
        const auto *h = (const TTPOLYGONHEADER *)&b[i];
        Poly p = {{fx(h->pfxStart.x), fx(h->pfxStart.y)}};
        for (DWORD j = i + sizeof *h; j < i + h->cb;) {
          const auto *c = (const TTPOLYCURVE *)&b[j];
          if (c->wType == TT_PRIM_LINE)
            for (int k = 0; k < c->cpfx; k++) p.push_back({fx(c->apfx[k].x), fx(c->apfx[k].y)});
          else if (c->wType == TT_PRIM_QSPLINE)
            for (int k = 0; k + 1 < c->cpfx; k++) {
              const P2 a = p.back(), m = {fx(c->apfx[k].x), fx(c->apfx[k].y)};
              P2 e = {fx(c->apfx[k + 1].x), fx(c->apfx[k + 1].y)};
              if (k + 2 < c->cpfx) e = {(m.x + e.x) * .5, (m.y + e.y) * .5};
              for (int t = 1; t <= 8; t++) {
                const double v = t / 8., u = 1 - v;
                p.push_back({u * u * a.x + 2 * u * v * m.x + v * v * e.x, u * u * a.y + 2 * u * v * m.y + v * v * e.y});
              }
            }
          j += offsetof(TTPOLYCURVE, apfx) + c->cpfx * sizeof(POINTFX);
        }
        o.p.push_back(std::move(p));
        i += h->cb;
      }
      double lx = 1e9, ly = 1e9, hx = -1e9, hy = -1e9;
      for (auto &p : o.p)
        for (auto &q : p) {
          q = {q.x / EM * sx, q.y / EM * sy};
          lx = std::min(lx, q.x), hx = std::max(hx, q.x);
          ly = std::min(ly, q.y), hy = std::max(hy, q.y);
        }
      if (hx >= lx) o.box = CGRectMake(lx, ly, hx - lx, hy - ly);
    }
    return glyph[c] = std::move(o);
  }
};

// Mac typefaces and what comes closest here. The first one installed is taken; those without Office have the later ones.
static Face *faceFor(const std::string &mac) {
  struct Pick {
    const char *mac;
    const wchar_t *name;
    int weight;
    double sx, sy;
  };
  static const Pick PICK[] = {
      {"HelveticaNeue-CondensedBlack", L"Arial Black", 900, .72, 1},
      {"HelveticaNeue-CondensedBold", L"Arial Narrow", 700, 1, 1},
      {"HelveticaNeue-CondensedBold", L"Arial", 700, .82, 1},
      {"Helvetica-Bold", L"Arial", 700, 1, 1},
      {"MarkerFelt-Wide", L"Comic Sans MS", 700, .84, 1},
      {"Impact", L"Impact", 400, 1, 1},
      {"Futura-CondensedExtraBold", L"Tw Cen MT Condensed Extra Bold", 400, 1.08, 1.08},
      {"Futura-CondensedExtraBold", L"Impact", 400, .95, .95},
      {"Copperplate-Bold", L"Copperplate Gothic Bold", 400, 1, 1},
      {"Copperplate-Bold", L"Georgia", 700, .95, .95},
      {"BrushScriptMT", L"Brush Script MT", 400, 1, 1},
      {"BrushScriptMT", L"Segoe Script", 700, .75, .9},
      {"Rockwell-Bold", L"Rockwell", 700, 1, 1},
      {"Rockwell-Bold", L"Georgia", 700, 1, 1},
      {"Chalkduster", L"Segoe Print", 700, 1, 1},
      {"Menlo-Bold", L"Consolas", 700, 1.09, 1.09},
      {"DINCondensed-Bold", L"Bahnschrift SemiBold Condensed", 700, 1, 1},
      {"DINCondensed-Bold", L"Bahnschrift", 700, .72, 1},
      {"", L"Segoe UI Symbol", 400, 1, 1},
      {nullptr, L"Arial", 700, 1, 1}};
  static std::mutex m;
  static std::map<std::string, Face *> all;
  Face *spare = nullptr;
  if (!mac.empty()) spare = faceFor("");
  std::lock_guard<std::mutex> l(m);
  Face *&f = all[mac];
  if (f) return f;
  f = new Face;
  for (auto &p : PICK)
    if ((!p.mac || mac == p.mac) && f->open(p.name, p.weight)) {
      f->sx = p.sx;
      f->sy = p.sy;
      break;
    }
  f->other = spare;
  f->kerning();
  if (const Outline &h = f->get('H'); h.box.size.height > 0) f->cap = h.box.size.height;
  return f;
}

struct GwString {
  std::string s;
};
struct GwFont {
  Face *f;
  double size;
};
struct GwDict {
  GwFont f;
};
struct GwAttr {
  std::string s;
  GwFont f;
};
struct GwLine {
  GwFont f;
  std::vector<int> c;
  std::vector<double> x;
  double w = 0;
};
static void drawGlyph(GwContext *g, const GwFont &f, int c, P2 at) {
  const Outline &o = f.f->get(c);
  if (o.p.empty()) return;
  std::vector<Poly> p = o.p;
  for (auto &q : p)
    for (auto &v : q) v = {at.x + v.x * f.size, at.y + v.y * f.size};
  g->fillUser(p, g->s.fill);
  if (g->s.text == kCGTextFillStroke) {
    std::vector<GwContext::Sub> s;
    for (auto &q : p) s.push_back({std::move(q), true});
    g->strokeUser(s, g->s.stroke);
  }
}
CFStringRef CFStringCreateWithCString(const void *, const char *s, int) { return new GwString{s}; }
CFDictionaryRef CFDictionaryCreate(const void *, const void **, const void **v, int, const int *, const int *) { return new GwDict{*(const GwFont *)v[0]}; }
CFAttributedStringRef CFAttributedStringCreate(const void *, CFStringRef s, CFDictionaryRef d) { return new GwAttr{s->s, d->f}; }
CTFontRef CTFontCreateWithName(CFStringRef s, double size, const void *) { return new GwFont{faceFor(s->s), size}; }
CTLineRef CTLineCreateWithAttributedString(CFAttributedStringRef a) {
  GwLine *l = new GwLine{a->f, {}, {}, 0};
  const int n = MultiByteToWideChar(CP_UTF8, 0, a->s.c_str(), -1, nullptr, 0);
  std::vector<wchar_t> w(n + 1);
  MultiByteToWideChar(CP_UTF8, 0, a->s.c_str(), -1, w.data(), n);
  int last = 0;
  for (int i = 0; i < n - 1; i++) {
    const auto k = l->f.f->kern.find(last << 16 | w[i]);
    if (last && k != l->f.f->kern.end()) l->w += k->second * l->f.size;
    l->c.push_back(w[i]);
    l->x.push_back(l->w);
    l->w += l->f.f->get(w[i]).adv * l->f.size;
    last = w[i];
  }
  return l;
}
double CTLineGetTypographicBounds(CTLineRef l, void *, void *, void *) { return l->w; }
void CTLineDraw(CTLineRef l, CGContextRef g) {
  for (size_t i = 0; i < l->c.size(); i++) drawGlyph(g, l->f, l->c[i], {g->pen.x + l->x[i], g->pen.y});
}
double CTFontGetCapHeight(CTFontRef f) { return f->f->cap * f->size; }
bool CTFontGetGlyphsForCharacters(CTFontRef, const UniChar *u, CGGlyph *g, long n) {  // a glyph is known by its character here
  std::copy(u, u + n, g);
  return true;
}
void CTFontGetBoundingRectsForGlyphs(CTFontRef f, int, const CGGlyph *g, CGRect *o, long n) {
  for (long i = 0; i < n; i++) {
    const CGRect b = f->f->get(g[i]).box;
    o[i] = CGRectMake(b.origin.x * f->size, b.origin.y * f->size, b.size.width * f->size, b.size.height * f->size);
  }
}
void CTFontGetAdvancesForGlyphs(CTFontRef f, int, const CGGlyph *g, CGSize *o, long n) {
  for (long i = 0; i < n; i++) o[i] = {f->f->get(g[i]).adv * f->size, 0};
}
void CTFontDrawGlyphs(CTFontRef f, const CGGlyph *g, const CGPoint *p, size_t n, CGContextRef c) {
  for (size_t i = 0; i < n; i++) drawGlyph(c, *f, g[i], {p[i].x, p[i].y});
}
void CFRelease(CFStringRef p) { delete p; }
void CFRelease(CFDictionaryRef p) { delete p; }
void CFRelease(CFAttributedStringRef p) { delete p; }
void CFRelease(CTFontRef p) { delete p; }
void CFRelease(CTLineRef p) { delete p; }

// ============================================================================
//  Sound: shared-mode WASAPI. Windows converts to whatever the device runs at.
// ============================================================================
static std::atomic<float> peak{0};
float gwAudioPeak() { return peak.exchange(0); }
struct GwAudio {
  void (*fill)(void *, float *, float *, int);
  void *self;
  int rate;
  std::atomic<bool> quit{false};
  std::thread th;

  static std::wstring idOf(IMMDevice *d) {
    LPWSTR s = nullptr;
    std::wstring r;
    if (d && SUCCEEDED(d->GetId(&s))) {
      r = s;
      CoTaskMemFree(s);
    }
    return r;
  }
  // Plays on the default device until that changes or goes away.
  void play(IMMDeviceEnumerator *en, HANDLE ready) {
    IMMDevice *dev = nullptr;
    IAudioClient *cl = nullptr;
    IAudioRenderClient *out = nullptr;
    WAVEFORMATEX f = {WAVE_FORMAT_IEEE_FLOAT, 2, (DWORD)rate, (DWORD)rate * 8, 8, 32, 0};
    UINT32 size = 0;
    if (SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eConsole, &dev)) &&
        SUCCEEDED(dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void **)&cl)) &&
        SUCCEEDED(cl->Initialize(AUDCLNT_SHAREMODE_SHARED,
                                 AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 400000, 0,
                                 &f, nullptr)) &&
        SUCCEEDED(cl->SetEventHandle(ready)) && SUCCEEDED(cl->GetBufferSize(&size)) &&
        SUCCEEDED(cl->GetService(__uuidof(IAudioRenderClient), (void **)&out)) && SUCCEEDED(cl->Start())) {
      const std::wstring id = idOf(dev);
      double look = gwNow();
      float l[512], r[512];
      while (!quit) {
        WaitForSingleObject(ready, 200);
        UINT32 pad = 0;
        if (FAILED(cl->GetCurrentPadding(&pad))) break;
        UINT32 n = size - pad;
        BYTE *b = nullptr;
        if (n) {
          if (FAILED(out->GetBuffer(n, &b))) break;
          float *o = (float *)b;
          for (UINT32 i = 0; i < n;) {
            const int k = (int)std::min<UINT32>(512, n - i);
            fill(self, l, r, k);
            float top = 0;
            for (int j = 0; j < k; j++) {
              *o++ = l[j], *o++ = r[j];
              top = std::max(top, std::max(std::fabs(l[j]), std::fabs(r[j])));
            }
            if (top > peak) peak = top;
            i += k;
          }
          out->ReleaseBuffer(n, 0);
        }
        if (gwNow() - look > 1) {
          look = gwNow();
          IMMDevice *now = nullptr;
          const bool same = SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eConsole, &now)) && idOf(now) == id;
          if (now) now->Release();
          if (!same) break;
        }
      }
      cl->Stop();
    }
    if (out) out->Release();
    if (cl) cl->Release();
    if (dev) dev->Release();
  }
  void run() {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    DWORD task = 0;
    HANDLE mm = AvSetMmThreadCharacteristicsW(L"Games", &task), ready = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    IMMDeviceEnumerator *en = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void **)&en))) {
      while (!quit) {
        play(en, ready);
        for (int i = 0; i < 10 && !quit; i++) Sleep(50);
      }
      en->Release();
    }
    CloseHandle(ready);
    if (mm) AvRevertMmThreadCharacteristics(mm);
    CoUninitialize();
  }
};
GwAudio *gwAudioStart(void (*fill)(void *, float *, float *, int), void *self, int rate) {
  GwAudio *a = new GwAudio;
  a->fill = fill;
  a->self = self;
  a->rate = rate;
  a->th = std::thread([a] { a->run(); });
  return a;
}
void gwAudioStop(GwAudio *a) {
  a->quit = true;
  a->th.join();
  delete a;
}

// ============================================================================
//  Window
// ============================================================================
static HDC dc;
static HGLRC rc;
static void (*onEvent)(const GwEvent &);
static bool grabbed, altF4;
static POINT before;  // where the pointer was when it was taken
static STICKYKEYS sticky = {sizeof(STICKYKEYS), 0};
typedef BOOL(WINAPI *SwapInterval)(int);

static void send(GwEvent::Type t, int code = 0, bool down = false, float x = 0, float y = 0) {
  if (onEvent) onEvent({t, code, down, x, y});
}
// SHIFT is sprint: tapping it five times must not bring up the Sticky Keys question. Only while the game is in front.
static void quietShift(bool on) {
  static bool now = false;
  if (on == now || !sticky.dwFlags || (sticky.dwFlags & SKF_STICKYKEYSON)) return;
  now = on;
  STICKYKEYS s = sticky;
  if (on) s.dwFlags &= ~(SKF_HOTKEYACTIVE | SKF_CONFIRMHOTKEY);
  SystemParametersInfoW(SPI_SETSTICKYKEYS, sizeof s, &s, 0);
}
static void fence() {
  if (!grabbed) return;
  RECT r;
  GetClientRect(wnd, &r);
  MapWindowPoints(wnd, nullptr, (POINT *)&r, 2);
  const int x = (r.left + r.right) / 2, y = (r.top + r.bottom) / 2;
  const RECT c = {x, y, x + 1, y + 1};
  ClipCursor(&c);
}
void gwGrab(bool on) {
  if (on == grabbed) return;
  grabbed = on;
  if (on) {
    GetCursorPos(&before);
    fence();
    SetCursor(nullptr);
  } else {
    ClipCursor(nullptr);
    SetCursorPos(before.x, before.y);
    SetCursor(LoadCursorW(nullptr, IDC_ARROW));
  }
}
// Scan codes stand for places on the keyboard, as the game's own (macOS) key codes do.
static int macKey(int scan, bool ext) {
  if (ext) switch (scan) {
      case 0x48: return 126;
      case 0x50: return 125;
      case 0x4b: return 123;
      case 0x4d: return 124;
      case 0x1c: return 76;
      case 0x1d: return 129;
      default: return -1;
    }
  static const short K[] = {-1, 53, 18, 19, 20, 21, 23, -1, -1, -1, -1, -1, -1, -1, -1, 48,        // 00
                            12, 13, 14, 15, 17, 16, 32, 34, 31, 35, -1, -1, 36, 129, 0, 1,         // 10
                            2,  3,  5,  4,  38, 40, 37, -1, -1, -1, 128, -1, 6, 7, 8, 9,           // 20
                            11, 45, 46, -1, -1, -1, 128, -1, -1, 49};                              // 30
  return scan < (int)(sizeof K / sizeof *K) ? K[scan] : -1;
}
static void at(LPARAM l, float &x, float &y) {
  RECT r;
  GetClientRect(wnd, &r);
  x = (float)GET_X_LPARAM(l) / std::max(1L, (long)r.right);
  y = (float)GET_Y_LPARAM(l) / std::max(1L, (long)r.bottom);
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  float x, y;
  switch (m) {
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP: {
      const bool down = m == WM_KEYDOWN || m == WM_SYSKEYDOWN, again = down && (l & 1 << 30);
      if (down && !again && (w == VK_F11 || (w == VK_RETURN && m == WM_SYSKEYDOWN))) {
        gwToggleFull();
        return 0;
      }
      if (down && !again && w == VK_F3) {
        send(GwEvent::METER);
        return 0;
      }
      if (down && w == VK_F4 && m == WM_SYSKEYDOWN) {
        altF4 = true;
        PostMessageW(h, WM_CLOSE, 0, 0);
        return 0;
      }
      const int k = macKey(l >> 16 & 0xff, l & 1 << 24);
      if (k >= 0 && !again && !(down && m == WM_SYSKEYDOWN && k != 128 && k != 129)) send(GwEvent::KEY, k, down);
      return 0;
    }
    case WM_CHAR:
    case WM_SYSCHAR:
      return 0;
    case WM_SYSCOMMAND:
      if ((w & 0xfff0) == SC_KEYMENU) return 0;
      if (((w & 0xfff0) == SC_SCREENSAVE || (w & 0xfff0) == SC_MONITORPOWER) && gwActive()) return 0;
      break;
    case WM_MOUSEACTIVATE:
      if (LOWORD(l) == HTCLIENT && GetForegroundWindow() != h) return MA_ACTIVATEANDEAT;  // that click only brings the window back
      break;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP: {
      const bool down = m == WM_LBUTTONDOWN || m == WM_RBUTTONDOWN;
      if (down)
        SetCapture(h);
      else if (!(w & (MK_LBUTTON | MK_RBUTTON)))
        ReleaseCapture();
      at(l, x, y);
      send(m == WM_LBUTTONDOWN || m == WM_LBUTTONUP ? GwEvent::LEFT : GwEvent::RIGHT, 0, down, x, y);
      return 0;
    }
    case WM_MOUSEMOVE:
      if (!grabbed) {
        at(l, x, y);
        send(GwEvent::POINT, 0, false, x, y);
      }
      return 0;
    case WM_MOUSEWHEEL:
      send(GwEvent::WHEEL, 0, false, 0, (float)GET_WHEEL_DELTA_WPARAM(w) / WHEEL_DELTA);
      return 0;
    case WM_INPUT: {
      RAWINPUT r;
      UINT n = sizeof r;
      if (grabbed && GetRawInputData((HRAWINPUT)l, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE) {
        const RAWMOUSE &q = r.data.mouse;
        const float k = 96.f / GetDpiForWindow(h);
        if (q.usFlags & MOUSE_MOVE_ABSOLUTE) {  // remote desktops and tablets tell places, not steps
          static LONG px = -1, py = -1;
          if (px >= 0)
            send(GwEvent::LOOK, 0, false, (q.lLastX - px) * k * GetSystemMetrics(SM_CXSCREEN) / 65535.f, (q.lLastY - py) * k * GetSystemMetrics(SM_CYSCREEN) / 65535.f);
          px = q.lLastX;
          py = q.lLastY;
        } else if (q.lLastX || q.lLastY)
          send(GwEvent::LOOK, 0, false, q.lLastX * k, q.lLastY * k);
      }
      break;
    }
    case WM_SETCURSOR:
      if (LOWORD(l) == HTCLIENT) {
        SetCursor(grabbed ? nullptr : LoadCursorW(nullptr, IDC_ARROW));
        return TRUE;
      }
      break;
    case WM_SETFOCUS:
      quietShift(true);
      return 0;
    case WM_KILLFOCUS:
      quietShift(false);
      send(GwEvent::AWAY);
      return 0;
    case WM_SIZE:
    case WM_MOVE:
    case WM_DISPLAYCHANGE:
      fence();
      send(GwEvent::PLACE);
      return 0;
    case WM_DPICHANGED: {
      const RECT *r = (const RECT *)l;
      if (!gwFull()) SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
      return 0;
    }
    case WM_GETMINMAXINFO:
      ((MINMAXINFO *)l)->ptMinTrackSize = {656, 399};
      return 0;
    case WM_ENTERSIZEMOVE:  // Windows keeps the loop to itself until the mouse lets go
    case WM_ENTERMENULOOP:
      SetTimer(h, 1, 16, nullptr);
      return 0;
    case WM_EXITSIZEMOVE:
    case WM_EXITMENULOOP:
      KillTimer(h, 1);
      return 0;
    case WM_TIMER:
      send(GwEvent::TICK);
      return 0;
    case WM_ERASEBKGND:
      return 1;
    case WM_PAINT:
      ValidateRect(h, nullptr);
      return 0;
    case WM_CLOSE:
      send(GwEvent::CLOSE, altF4);
      altF4 = false;
      return 0;
    case WM_ENDSESSION:
      if (w) send(GwEvent::CLOSE, 2);
      return 0;
  }
  return DefWindowProcW(h, m, w, l);
}

static void *glFind(const char *n) {
  void *p = (void *)wglGetProcAddress(n);
  if ((intptr_t)p <= 3 && (intptr_t)p >= -1) p = (void *)GetProcAddress(GetModuleHandleW(L"opengl32.dll"), n);
  return p;
}
bool gwOpen(int w, int h, const char *title, void (*on)(const GwEvent &)) {
  const HINSTANCE in = GetModuleHandleW(nullptr);
  WNDCLASSEXW c = {sizeof c};
  c.style = CS_OWNDC;
  c.lpfnWndProc = DefWindowProcW;
  c.hInstance = in;
  c.lpszClassName = L"GridlockProbe";
  RegisterClassExW(&c);
  c.lpfnWndProc = proc;
  c.lpszClassName = L"Gridlock02";
  c.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
  RegisterClassExW(&c);

  // The functions that make a modern context can only be asked for once an old one exists.
  const HWND probe = CreateWindowW(L"GridlockProbe", L"", WS_OVERLAPPED, 0, 0, 16, 16, nullptr, nullptr, in, nullptr);
  const HDC pdc = GetDC(probe);
  PIXELFORMATDESCRIPTOR pf = {sizeof pf, 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32};
  SetPixelFormat(pdc, ChoosePixelFormat(pdc, &pf), &pf);
  const HGLRC old = wglCreateContext(pdc);
  wglMakeCurrent(pdc, old);
  const auto choose = (BOOL(WINAPI *)(HDC, const int *, const FLOAT *, UINT, int *, UINT *))wglGetProcAddress("wglChoosePixelFormatARB");
  const auto create = (HGLRC(WINAPI *)(HDC, HGLRC, const int *))wglGetProcAddress("wglCreateContextAttribsARB");

  RECT work;
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
  const int WW = work.right - work.left, WH = work.bottom - work.top;
  if (!w || !h) {
    h = std::min(WH * 88 / 100, WW * 92 / 100 * 9 / 16);
    w = h * 16 / 9;
  }
  RECT r = {0, 0, w, h};
  AdjustWindowRectExForDpi(&r, WS_OVERLAPPEDWINDOW, FALSE, 0, GetDpiForSystem());
  const int fw = r.right - r.left, fh = r.bottom - r.top;
  std::wstring name(strlen(title) + 1, 0);
  MultiByteToWideChar(CP_UTF8, 0, title, -1, &name[0], (int)name.size());
  wnd = CreateWindowW(L"Gridlock02", name.c_str(), WS_OVERLAPPEDWINDOW, work.left + (WW - fw) / 2, work.top + std::max(0, (WH - fh) / 2), fw, fh, nullptr,
                      nullptr, in, nullptr);
  dc = GetDC(wnd);
  int fmt = 0;
  UINT n = 0;
  const int want[] = {0x2001, 1, 0x2010, 1, 0x2011, 1, 0x2003, 0x2027, 0x2013, 0x202B, 0x2014, 24, 0};  // window, GL, double buffer, accelerated, RGBA, colour bits
  if (choose && create && choose(dc, want, nullptr, 1, &fmt, &n) && n) {
    DescribePixelFormat(dc, fmt, sizeof pf, &pf);
    SetPixelFormat(dc, fmt, &pf);
    const int at[] = {0x2091, 4, 0x2092, 1, 0x9126, 1, 0};  // 4.1 core
    rc = create(dc, nullptr, at);
  }
  wglMakeCurrent(nullptr, nullptr);
  wglDeleteContext(old);
  ReleaseDC(probe, pdc);
  DestroyWindow(probe);
  if (!rc || !wglMakeCurrent(dc, rc)) return false;
#define X(n, T) \
  if (!(gw_##n = (T)glFind(#n))) gwFail("The graphics driver lacks " #n ". Please update it.");
#include "gl_functions.inc"
#undef X
  const auto str = (const char *(WINAPI *)(unsigned))glFind("glGetString");
  if (str) fprintf(stderr, "OpenGL %s on %s\n", str(0x1F02), str(0x1F01)), fflush(stderr);
  if (const auto si = (SwapInterval)wglGetProcAddress("wglSwapIntervalEXT")) si(1);

  const RAWINPUTDEVICE rid = {1, 2, 0, wnd};
  RegisterRawInputDevices(&rid, 1, sizeof rid);
  SystemParametersInfoW(SPI_GETSTICKYKEYS, sizeof sticky, &sticky, 0);
  onEvent = on;
  ShowWindow(wnd, SW_SHOWNORMAL);
  SetForegroundWindow(wnd);
  return true;
}
void gwClose() {
  gwGrab(false);
  quietShift(false);
  onEvent = nullptr;
  ShowWindow(wnd, SW_HIDE);
}
void gwPump() {
  MSG m;
  while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
    TranslateMessage(&m);
    DispatchMessageW(&m);
  }
}
void gwSize(int &w, int &h) {
  RECT r;
  GetClientRect(wnd, &r);
  if (r.right > 0 && r.bottom > 0) w = r.right, h = r.bottom;
}
bool gwActive() { return GetForegroundWindow() == wnd; }
bool gwSeen() { return IsWindowVisible(wnd) && !IsIconic(wnd); }
bool gwPointerInside() {
  POINT p;
  RECT r;
  GetCursorPos(&p);
  ScreenToClient(wnd, &p);
  GetClientRect(wnd, &r);
  return PtInRect(&r, p);
}
static WINDOWPLACEMENT was = {sizeof was};
bool gwFull() { return !(GetWindowLongW(wnd, GWL_STYLE) & WS_CAPTION); }
void gwToggleFull() {
  const LONG s = GetWindowLongW(wnd, GWL_STYLE);
  if (!gwFull()) {
    MONITORINFO m = {sizeof m};
    GetWindowPlacement(wnd, &was);
    GetMonitorInfoW(MonitorFromWindow(wnd, MONITOR_DEFAULTTONEAREST), &m);
    SetWindowLongW(wnd, GWL_STYLE, s & ~WS_OVERLAPPEDWINDOW);
    // One line taller than the screen: a window that fits it exactly is taken off the desktop by the driver, and the beat with it.
    SetWindowPos(wnd, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top + 1,
                 SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
  } else {
    SetWindowLongW(wnd, GWL_STYLE, s | WS_OVERLAPPEDWINDOW);
    SetWindowPlacement(wnd, &was);
    SetWindowPos(wnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
  }
}
double gwHz() {
  MONITORINFOEXW m = {};
  m.cbSize = sizeof m;
  DEVMODEW d = {};
  d.dmSize = sizeof d;
  GetMonitorInfoW(MonitorFromWindow(wnd, MONITOR_DEFAULTTONEAREST), &m);
  return EnumDisplaySettingsW(m.szDevice, ENUM_CURRENT_SETTINGS, &d) ? d.dmDisplayFrequency : 60;
}
bool gwWaits() {
  static const auto get = (int(WINAPI *)())wglGetProcAddress("wglGetSwapIntervalEXT");
  return get && get() == 1;
}
// The control panel of the graphics driver can switch waiting for the screen off for every program, and then it does not say so when asked for it, only when
// asked about it. The desktop's own beat takes its place: without one pictures tear, and a moving car drags a double edge behind it.
void gwSwap() { static const bool waits = gwWaits();
  SwapBuffers(dc);
  if (!waits && gwSeen()) DwmFlush();
}
void gwIcon(const uint8_t *px, int n) {
  BITMAPV5HEADER b = {};
  b.bV5Size = sizeof b;
  b.bV5Width = n;
  b.bV5Height = -n;
  b.bV5Planes = 1;
  b.bV5BitCount = 32;
  b.bV5Compression = BI_BITFIELDS;
  b.bV5RedMask = 0xff0000;
  b.bV5GreenMask = 0xff00;
  b.bV5BlueMask = 0xff;
  b.bV5AlphaMask = 0xff000000;
  void *q = nullptr;
  const HDC s = GetDC(nullptr);
  const HBITMAP colour = CreateDIBSection(s, (BITMAPINFO *)&b, DIB_RGB_COLORS, &q, nullptr, 0), mask = CreateBitmap(n, n, 1, 1, nullptr);
  ReleaseDC(nullptr, s);
  if (!q) return;
  for (int i = 0; i < n * n; i++) {
    const uint8_t *p = px + i * 4;
    const int a = p[3], k = a ? a : 1;
    ((uint32_t *)q)[i] = (uint32_t)a << 24 | std::min(255, p[0] * 255 / k) << 16 | std::min(255, p[1] * 255 / k) << 8 | std::min(255, p[2] * 255 / k);
  }
  ICONINFO i = {TRUE, 0, 0, mask, colour};
  const HICON ic = CreateIconIndirect(&i);
  SendMessageW(wnd, WM_SETICON, ICON_BIG, (LPARAM)ic);
  SendMessageW(wnd, WM_SETICON, ICON_SMALL, (LPARAM)ic);
  DeleteObject(colour);
  DeleteObject(mask);
}
char gwKeyLabel(char letter) {
  static const uint8_t SCAN[] = {30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50, 49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44};
  const UINT vk = MapVirtualKeyW(SCAN[letter - 'A'], MAPVK_VSC_TO_VK), c = vk ? MapVirtualKeyW(vk, MAPVK_VK_TO_CHAR) & 0x7fffffff : 0;
  return c > 32 && c < 127 ? (char)toupper((int)c) : letter;
}
void gwSetup() {
  _set_fmode(_O_BINARY);
  timeBeginPeriod(1);
  // Laptops: no efficiency cores and no slowed-down clocks or timers for this program, plugged in or not.
  PROCESS_POWER_THROTTLING_STATE p = {PROCESS_POWER_THROTTLING_CURRENT_VERSION, PROCESS_POWER_THROTTLING_EXECUTION_SPEED, 0};
  SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &p, sizeof p);
  SetPriorityClass(GetCurrentProcess(), ABOVE_NORMAL_PRIORITY_CLASS);
}

const uint8_t *gwPack(const char *name, size_t &n) {
  n = 0;
  HRSRC h = FindResourceA(nullptr, name, (LPCSTR)RT_RCDATA);
  HGLOBAL g = h ? LoadResource(nullptr, h) : nullptr;
  if (!g) return nullptr;
  n = SizeofResource(nullptr, h);
  return (const uint8_t *)LockResource(g);
}
