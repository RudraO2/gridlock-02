// A small reader of TrueType files: outlines, widths and kerning, with the axes of variable fonts (Android ships Roboto as one file for all weights).
// Included by platform.cpp after ../shared/painter.inc, which has P2, Poly and Outline.
struct TrueType {
  std::vector<uint8_t> f;
  std::map<uint32_t, std::pair<uint32_t, uint32_t>> tab;  // tag: offset, length
  int em = 1000, glyphs = 0, hms = 0;
  bool longLoca = false;
  std::vector<float> at;                                  // where the font stands on each of its axes, -1..1. Empty: not a variable font
  std::map<uint32_t, int> kern;                           // left glyph << 16 | right glyph: font units

  static constexpr uint32_t T(const char *s) { return (uint32_t)(uint8_t)s[0] << 24 | (uint32_t)(uint8_t)s[1] << 16 | (uint32_t)(uint8_t)s[2] << 8 | (uint8_t)s[3]; }
  // Every read is checked against the end of the file: a damaged font draws nonsense, but it does not crash the game.
  int u8(size_t o) const { return o < f.size() ? f[o] : 0; }
  int u16(size_t o) const { return u8(o) << 8 | u8(o + 1); }
  int s16(size_t o) const { return (int16_t)u16(o); }
  uint32_t u32(size_t o) const { return (uint32_t)u16(o) << 16 | (uint32_t)u16(o + 2); }
  size_t table(const char *t) const {
    const auto i = tab.find(T(t));
    return i == tab.end() ? 0 : i->second.first;
  }

  bool open(const char *path) {
    FILE *h = fopen(path, "rb");
    if (!h) return false;
    fseek(h, 0, SEEK_END);
    const long n = ftell(h);
    fseek(h, 0, SEEK_SET);
    f.resize(n > 0 ? (size_t)n : 0);
    const bool ok = n > 12 && fread(f.data(), 1, (size_t)n, h) == (size_t)n;
    fclose(h);
    if (!ok) return false;
    size_t o = 0;
    if (u32(0) == T("ttcf")) o = u32(12);  // the first face of a collection
    const uint32_t kind = u32(o);
    if (kind != 0x00010000 && kind != T("true")) return false;
    for (int i = 0, m = u16(o + 4); i < m; i++) tab[u32(o + 12 + i * 16)] = {u32(o + 12 + i * 16 + 8), u32(o + 12 + i * 16 + 12)};
    const size_t head = table("head");
    if (!head || !table("glyf") || !table("loca") || !table("cmap") || !table("hhea") || !table("hmtx")) return false;
    em = std::max(16, u16(head + 18));
    longLoca = u16(head + 50) != 0;
    glyphs = table("maxp") ? u16(table("maxp") + 4) : 0;
    hms = std::max(1, u16(table("hhea") + 34));
    return true;
  }

  // ---- axes -----------------------------------------------------------------
  // want: pairs of an axis ("wght", "wdth") and a value in the units of the font
  void stand(const std::vector<std::pair<uint32_t, float>> &want) {
    const size_t v = table("fvar");
    if (!v || !table("gvar")) return;
    const int n = u16(v + 8), size = u16(v + 10);
    const size_t a = v + u16(v + 4);
    auto fix = [&](size_t o) { return (float)(int32_t)u32(o) / 65536.f; };
    at.assign(n, 0.f);
    for (int i = 0; i < n; i++) {
      const size_t q = a + (size_t)i * size;
      const float lo = fix(q + 4), mid = fix(q + 8), hi = fix(q + 12);
      float x = mid;
      for (auto &w : want)
        if (w.first == u32(q)) x = std::clamp(w.second, lo, hi);
      at[i] = x < mid ? (mid > lo ? -(mid - x) / (mid - lo) : 0) : hi > mid ? (x - mid) / (hi - mid) : 0;
    }
    if (const size_t m = table("avar")) {  // some fonts bend the scale of an axis
      size_t q = m + 8;
      for (int i = 0, k = u16(m + 6); i < k && i < n; i++) {
        const int c = u16(q);
        q += 2;
        float x0 = -1, y0 = -1;
        bool done = false;
        for (int j = 0; j < c; j++, q += 4) {
          const float x = s16(q) / 16384.f, y = s16(q + 2) / 16384.f;
          if (!done && j && at[i] <= x) {
            at[i] = x > x0 ? y0 + (y - y0) * (at[i] - x0) / (x - x0) : y;
            done = true;
          }
          x0 = x, y0 = y;
        }
      }
    }
  }

  // ---- characters and widths --------------------------------------------------
  int glyph(uint32_t c) const {
    const size_t m = table("cmap");
    size_t s4 = 0, s12 = 0;
    for (int i = 0, n = u16(m + 2); i < n; i++) {
      const size_t s = m + u32(m + 4 + i * 8 + 4);
      const int fmt = u16(s);
      if (fmt == 12) s12 = s;
      if (fmt == 4) s4 = s;
    }
    if (s12) {
      uint32_t lo = 0, hi = u32(s12 + 12);
      while (lo < hi) {
        const uint32_t k = (lo + hi) / 2;
        const size_t g = s12 + 16 + (size_t)k * 12;
        if (c < u32(g))
          hi = k;
        else if (c > u32(g + 4))
          lo = k + 1;
        else
          return (int)(u32(g + 8) + c - u32(g));
      }
    }
    if (s4 && c < 0x10000) {
      const int seg = u16(s4 + 6) / 2;
      const size_t end = s4 + 14, start = end + seg * 2 + 2, delta = start + seg * 2, range = delta + seg * 2;
      for (int i = 0; i < seg; i++)
        if ((int)c <= u16(end + i * 2)) {
          const int s = u16(start + i * 2), r = u16(range + i * 2);
          if ((int)c < s) return 0;
          if (!r) return (int)(c + u16(delta + i * 2)) & 0xffff;
          const int g = u16(range + i * 2 + r + ((int)c - s) * 2);
          return g ? (g + u16(delta + i * 2)) & 0xffff : 0;
        }
    }
    return 0;
  }
  int width(int g) const { return u16(table("hmtx") + (size_t)std::min(g, hms - 1) * 4); }
  bool place(int g, size_t &o, size_t &n) const {
    if (g < 0 || (glyphs && g >= glyphs)) return false;
    const size_t l = table("loca");
    const size_t a = longLoca ? u32(l + (size_t)g * 4) : (size_t)u16(l + (size_t)g * 2) * 2, b = longLoca ? u32(l + (size_t)g * 4 + 4) : (size_t)u16(l + (size_t)g * 2 + 2) * 2;
    o = table("glyf") + a;
    n = b > a ? b - a : 0;
    return n >= 10 && o + n <= f.size();
  }

  // ---- outlines ---------------------------------------------------------------
  struct Pt {
    float x, y;
    bool on;
  };
  struct Shape {
    std::vector<Pt> p;
    std::vector<int> end;  // last point of each contour
  };
  // Moves the points of a glyph, and its width (the two points after the last), to where the axes stand.
  void vary(int g, std::vector<Pt> &p, const std::vector<int> &end) const {
    const size_t v = table("gvar");
    if (!v || at.empty() || g >= u16(v + 12)) return;
    const int axes = u16(v + 4), shared = u16(v + 6);
    if (axes != (int)at.size()) return;
    const size_t sh = v + u32(v + 8), data = v + u32(v + 16);
    const bool big = u16(v + 14) & 1;
    const size_t a = big ? u32(v + 20 + (size_t)g * 4) : (size_t)u16(v + 20 + (size_t)g * 2) * 2,
                 b = big ? u32(v + 20 + (size_t)g * 4 + 4) : (size_t)u16(v + 20 + (size_t)g * 2 + 2) * 2;
    if (b <= a) return;
    const size_t base = data + a;
    const int many = u16(base) & 0xfff;
    const bool common = u16(base) & 0x8000;
    size_t ser = base + u16(base + 2), h = base + 4;
    const int n = (int)p.size();
    auto points = [&](size_t &o, std::vector<int> &l) {  // empty: all of them
      l.clear();
      int c = u8(o++);
      if (c & 128) c = (c & 127) << 8 | u8(o++);
      int last = 0;
      while ((int)l.size() < c && o < f.size()) {
        const int r = u8(o++), k = (r & 127) + 1;
        for (int i = 0; i < k && (int)l.size() < c; i++) {
          last += r & 128 ? u16(o) : u8(o);
          o += r & 128 ? 2 : 1;
          l.push_back(last);
        }
      }
    };
    auto deltas = [&](size_t &o, int c, std::vector<float> &l) {
      l.clear();
      while ((int)l.size() < c && o < f.size()) {
        const int r = u8(o++), k = (r & 63) + 1;
        for (int i = 0; i < k && (int)l.size() < c; i++) {
          if (r & 128)
            l.push_back(0);
          else if (r & 64)
            l.push_back((float)s16(o)), o += 2;
          else
            l.push_back((float)(int8_t)u8(o)), o++;
        }
      }
      l.resize(c, 0.f);
    };
    std::vector<int> all, own;
    if (common) points(ser, all);
    const std::vector<Pt> from = p;
    std::vector<float> dx, dy, sx(n), sy(n);
    std::vector<char> has(n);
    for (int t = 0; t < many; t++) {
      const int size = u16(h), idx = u16(h + 2);
      h += 4;
      size_t peak = sh + (size_t)(idx & 0xfff) * axes * 2, mid = 0;
      if (idx & 0x8000)
        peak = h, h += axes * 2;
      else if ((idx & 0xfff) >= shared)
        return;
      if (idx & 0x4000) mid = h, h += axes * 4;
      float k = 1;
      for (int i = 0; i < axes && k > 0; i++) {
        const float q = s16(peak + i * 2) / 16384.f, x = at[i];
        if (q == 0) continue;
        if (mid) {
          const float lo = s16(mid + i * 2) / 16384.f, hi = s16(mid + axes * 2 + i * 2) / 16384.f;
          k *= x < lo || x > hi ? 0 : x == q ? 1 : x < q ? (x - lo) / (q - lo) : (hi - x) / (hi - q);
        } else
          k *= x == 0 || (x < 0) != (q < 0) || fabsf(x) > fabsf(q) + 1e-6f ? (fabsf(x) > fabsf(q) && (x < 0) == (q < 0) ? 1.f : 0.f) : x / q;
      }
      size_t o = ser;
      ser += size;
      if (k <= 0) continue;
      const std::vector<int> *l = &all;
      if (idx & 0x2000) points(o, own), l = &own;
      const int c = l->empty() ? n : (int)l->size();
      deltas(o, c, dx);
      deltas(o, c, dy);
      if (l->empty()) {
        for (int i = 0; i < n; i++) p[i].x += dx[i] * k, p[i].y += dy[i] * k;
        continue;
      }
      std::fill(has.begin(), has.end(), 0);
      for (int i = 0; i < c; i++)
        if ((*l)[i] < n) has[(*l)[i]] = 1, sx[(*l)[i]] = dx[i], sy[(*l)[i]] = dy[i];
      int s = 0;
      for (int e : end) {  // points nobody speaks of go along with their neighbours on the contour
        int first = -1;
        for (int i = s; i <= e && first < 0; i++)
          if (has[i]) first = i;
        if (first >= 0) {
          int a_ = first;
          do {
            int b_ = a_ == e ? s : a_ + 1;
            while (!has[b_]) b_ = b_ == e ? s : b_ + 1;
            for (int i = a_ == e ? s : a_ + 1; i != b_; i = i == e ? s : i + 1) {
              auto mix = [](float x, float xa, float xb, float da, float db) {
                if (xa == xb) return da == db ? da : 0.f;
                if (xa > xb) std::swap(xa, xb), std::swap(da, db);
                return x <= xa ? da : x >= xb ? db : da + (db - da) * (x - xa) / (xb - xa);
              };
              sx[i] = mix(from[i].x, from[a_].x, from[b_].x, sx[a_], sx[b_]);
              sy[i] = mix(from[i].y, from[a_].y, from[b_].y, sy[a_], sy[b_]);
            }
            a_ = b_;
          } while (a_ != first);
          for (int i = s; i <= e; i++) p[i].x += sx[i] * k, p[i].y += sy[i] * k;
        }
        s = e + 1;
      }
      for (int i = s; i < n; i++)
        if (has[i]) p[i].x += sx[i] * k, p[i].y += sy[i] * k;
    }
  }
  // Adds a glyph to o. adv: its width in font units
  void shape(int g, Shape &o, float &adv, int deep = 0) const {
    adv = (float)width(g);
    size_t q, len;
    std::vector<Pt> p;
    std::vector<int> end;
    if (!place(g, q, len)) {
      if (!at.empty()) {  // a space has a width that varies too
        p.assign(4, {0, 0, true});
        p[1].x = adv;
        vary(g, p, end);
        adv = p[1].x - p[0].x;
      }
      return;
    }
    const int nc = s16(q);
    size_t r = q + 10;
    if (nc >= 0) {
      for (int i = 0; i < nc; i++, r += 2) end.push_back(u16(r));
      const int n = nc ? end.back() + 1 : 0;
      if (n > 8000) return;
      r += 2 + u16(r);
      std::vector<uint8_t> fl;
      while ((int)fl.size() < n && r < f.size()) {
        const uint8_t b = (uint8_t)u8(r++);
        fl.push_back(b);
        if (b & 8)
          for (int k = u8(r++); k > 0 && (int)fl.size() < n; k--) fl.push_back(b);
      }
      fl.resize(n);
      p.resize(n);
      int v = 0;
      for (int i = 0; i < n; i++) {
        if (fl[i] & 2)
          v += fl[i] & 16 ? u8(r) : -u8(r), r++;
        else if (!(fl[i] & 16))
          v += s16(r), r += 2;
        p[i].x = (float)v;
        p[i].on = fl[i] & 1;
      }
      v = 0;
      for (int i = 0; i < n; i++) {
        if (fl[i] & 4)
          v += fl[i] & 32 ? u8(r) : -u8(r), r++;
        else if (!(fl[i] & 32))
          v += s16(r), r += 2;
        p[i].y = (float)v;
      }
      const float lsb = (float)s16(g < hms ? table("hmtx") + (size_t)g * 4 + 2 : table("hmtx") + (size_t)hms * 4 + (size_t)(g - hms) * 2), x0 = (float)s16(q + 2);
      for (int i = 0; i < 4; i++) p.push_back({i == 1 ? x0 - lsb + adv : x0 - lsb, 0, true});  // the phantom points that carry the width
      vary(g, p, end);
      const float left = p[n].x;
      adv = p[n + 1].x - left;
      const int at0 = (int)o.p.size();
      for (int i = 0; i < n; i++) o.p.push_back({p[i].x - left, p[i].y, p[i].on});
      for (int e : end) o.end.push_back(at0 + e);
      return;
    }
    if (deep > 5) return;
    struct Part {
      int g, flags;
      float a, b, c, d;
    };
    std::vector<Part> part;  // a letter with an accent: several glyphs, each with its own place
    int flags;
    do {
      flags = u16(r);
      Part k{u16(r + 2), flags, 1, 0, 0, 1};
      r += 4;
      const float x = flags & 1 ? (float)s16(r) : (float)(int8_t)u8(r), y = flags & 1 ? (float)s16(r + 2) : (float)(int8_t)u8(r + 1);
      r += flags & 1 ? 4 : 2;
      auto two = [&] {
        const float v = s16(r) / 16384.f;
        r += 2;
        return v;
      };
      if (flags & 8)
        k.a = k.d = two();
      else if (flags & 0x40)
        k.a = two(), k.d = two();
      else if (flags & 0x80)
        k.a = two(), k.b = two(), k.c = two(), k.d = two();
      part.push_back(k);
      p.push_back(flags & 2 ? Pt{x, y, true} : Pt{0, 0, true});
      end.push_back((int)p.size() - 1);
    } while (flags & 0x20 && part.size() < 32);
    for (int i = 0; i < 4; i++) p.push_back({i == 1 ? adv : 0, 0, true});
    vary(g, p, end);
    adv = p[part.size() + 1].x - p[part.size()].x;
    for (size_t i = 0; i < part.size(); i++) {
      Shape s;
      float w;
      shape(part[i].g, s, w, deep + 1);
      const int at0 = (int)o.p.size();
      for (auto &u : s.p) o.p.push_back({u.x * part[i].a + u.y * part[i].c + p[i].x, u.x * part[i].b + u.y * part[i].d + p[i].y, u.on});
      for (int e : s.end) o.end.push_back(at0 + e);
    }
  }
  // Straight pieces in ems, curves in eight steps.
  std::vector<Poly> outline(int g, double &adv) const {
    Shape s;
    float w = 0;
    shape(g, s, w);
    adv = w / em;
    std::vector<Poly> o;
    int a = 0;
    for (int e : s.end) {
      const int n = e - a + 1;
      if (n >= 3) {
        auto at_ = [&](int i) -> const Pt & { return s.p[a + (i % n + n) % n]; };
        int k = 0;
        while (k < n && !at_(k).on) k++;
        P2 c;
        if (k == n)
          k = 0, c = {(at_(0).x + at_(-1).x) * .5, (at_(0).y + at_(-1).y) * .5}, k = -1;
        else
          c = {at_(k).x, at_(k).y};
        Poly p = {c};
        const P2 first = c;
        for (int i = 1; i <= n; i++) {
          const Pt &q = at_(k + i);
          if (q.on) {
            c = {q.x, q.y};
            p.push_back(c);
            continue;
          }
          const Pt &z = at_(k + i + 1);
          P2 t = z.on ? P2{z.x, z.y} : P2{(q.x + z.x) * .5, (q.y + z.y) * .5};
          if (i == n) t = first;
          for (int j = 1; j <= 8; j++) {
            const double v = j / 8., u = 1 - v;
            p.push_back({u * u * c.x + 2 * u * v * q.x + v * v * t.x, u * u * c.y + 2 * u * v * q.y + v * v * t.y});
          }
          c = t;
          if (z.on) i++;
        }
        for (auto &q : p) q.x /= em, q.y /= em;
        o.push_back(std::move(p));
      }
      a = e + 1;
    }
    return o;
  }

  // ---- kerning ------------------------------------------------------------------
  // Pairs among the given glyphs, from the old table or from GPOS (pair adjustment, single pairs and classes).
  void pairs(const std::vector<int> &g) {
    if (const size_t k = table("kern"))
      if (u16(k) == 0) {
        size_t o = k + 4;
        for (int t = 0, m = u16(k + 2); t < m; t++) {
          if ((u16(o + 4) & 0xff07) == 1)
            for (int i = 0, n = u16(o + 6); i < n; i++) kern[u32(o + 14 + i * 6)] = s16(o + 14 + i * 6 + 4);
          o += u16(o + 2);
        }
        if (!kern.empty()) return;
      }
    const size_t p = table("GPOS");
    if (!p) return;
    const size_t features = p + u16(p + 6), lookups = p + u16(p + 8);
    std::set<int> use;
    for (int i = 0, n = u16(features); i < n; i++)
      if (u32(features + 2 + i * 6) == T("kern")) {
        const size_t q = features + u16(features + 2 + i * 6 + 4);
        for (int j = 0, m = u16(q + 2); j < m; j++) use.insert(u16(q + 4 + j * 2));
      }
    auto covered = [&](size_t c, int x) {
      const int fmt = u16(c), n = u16(c + 2);
      for (int i = 0; i < n; i++)
        if (fmt == 1) {
          if (u16(c + 4 + i * 2) == x) return i;
        } else if (const size_t r = c + 4 + i * 6; x >= u16(r) && x <= u16(r + 2))
          return u16(r + 4) + x - u16(r);
      return -1;
    };
    auto classOf = [&](size_t c, int x) {
      if (u16(c) == 1) {
        const int s = u16(c + 2);
        return x >= s && x < s + u16(c + 4) ? u16(c + 6 + (x - s) * 2) : 0;
      }
      for (int i = 0, n = u16(c + 2); i < n; i++)
        if (const size_t r = c + 4 + i * 6; x >= u16(r) && x <= u16(r + 2)) return u16(r + 4);
      return 0;
    };
    auto bits = [](int v) {
      int n = 0;
      for (; v; v &= v - 1) n++;
      return n;
    };
    for (int l : use) {
      const size_t L = lookups + u16(lookups + 2 + l * 2);
      for (int i = 0, n = u16(L + 4); i < n; i++) {
        size_t s = L + u16(L + 6 + i * 2);
        int type = u16(L);
        if (type == 9) type = u16(s + 2), s += u32(s + 4);
        if (type != 2) continue;
        const int v1 = u16(s + 4), v2 = u16(s + 6), z = (bits(v1) + bits(v2)) * 2, x = (v1 & 1 ? 2 : 0) + (v1 & 2 ? 2 : 0);
        if (!(v1 & 4)) continue;
        for (int a : g) {
          const int c = covered(s + u16(s + 2), a);
          if (c < 0) continue;
          for (int b : g) {
            const uint32_t key = (uint32_t)a << 16 | (uint32_t)b;
            if (kern.count(key)) continue;
            if (u16(s) == 1) {
              const size_t set = s + u16(s + 10 + c * 2);
              for (int j = 0, m = u16(set); j < m; j++)
                if (const size_t r = set + 2 + (size_t)j * (2 + z); u16(r) == b) {
                  kern[key] = s16(r + 2 + x);
                  break;
                }
            } else if (const int k = s16(s + 16 + ((size_t)classOf(s + u16(s + 8), a) * u16(s + 14) + classOf(s + u16(s + 10), b)) * z + x))
              kern[key] = k;
          }
        }
      }
    }
  }
};
