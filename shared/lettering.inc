// Stands in for Core Text. The platform file has to provide, before this: struct Face with get(character) -> Outline, kern, cap, and faceFor(name of the Mac face).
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
  std::vector<int> w;  // characters, from UTF-8
  for (const unsigned char *p = (const unsigned char *)a->s.c_str(); *p;) {
    int c = *p++, more = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : c >= 0xc0 ? 1 : 0;
    if (more) c &= 0x3f >> more;
    while (more-- && (*p & 0xc0) == 0x80) c = c << 6 | (*p++ & 0x3f);
    w.push_back(c);
  }
  const int n = (int)w.size() + 1;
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
