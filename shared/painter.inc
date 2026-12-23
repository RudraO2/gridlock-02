// Stands in for Core Graphics. Included by the platform file of every machine that is not a Mac, after the standard headers.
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

struct Outline {  // in ems
  std::vector<Poly> p;
  double adv = 0;
  CGRect box{{0, 0}, {0, 0}};
};
