// lab ground [hour]: what the land is covered with, seen from right above. Does its pattern repeat, and what colour has it at that hour?
namespace lab {
static const struct Cover {
  const char *name;
  float x, z;
} COVER[] = {{"lawn", 688, -935}, {"garden", 672, 452}, {"fairground", -1536, 600}, {"car park", -1548, 440}, {"quarry", -1688, 668}, {"building site", -392, 951}};
struct Covered {
  vec3 rgb;                      // its mean colour in the picture, 0..255
  float echo = 0, every = 0;     // how much like itself it is a little further on (1: the same again), and how far on that is, metres
};
// The strongest echo of a picture in itself: slid over itself by at least lo and at most hi points, where does it fit best? g: n x n points
static float echoOf(std::vector<float> g, int n, int lo, int hi, float &at) {
  std::vector<float> s((size_t)(n + 1) * (n + 1), 0), f = g;  // what changes slowly looks like itself anywhere, so it goes first
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++) s[(y + 1) * (n + 1) + x + 1] = g[y * n + x] + s[y * (n + 1) + x + 1] + s[(y + 1) * (n + 1) + x] - s[y * (n + 1) + x];
  double all = 0;
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++) {
      const int a = std::max(0, x - lo), b = std::min(n, x + lo + 1), c = std::max(0, y - lo), d = std::min(n, y + lo + 1);
      f[y * n + x] = g[y * n + x] - (s[d * (n + 1) + b] - s[c * (n + 1) + b] - s[d * (n + 1) + a] + s[c * (n + 1) + a]) / ((b - a) * (d - c));
      all += f[y * n + x] * f[y * n + x];
    }
  float best = 0;
  for (int dy = 0; dy <= hi; dy++)
    for (int dx = dy ? -hi : 0; dx <= hi; dx++) {
      if (dx * dx + dy * dy < lo * lo || dx * dx + dy * dy > hi * hi) continue;
      float m = 0;
      for (int y = 0; y + dy < n; y++)
        for (int x = std::max(0, -dx), e = std::min(n, n - dx); x < e; x++) m += f[y * n + x] * f[(y + dy) * n + x + dx];
      m = (float)(m / all * n * n / ((n - dy) * (n - abs(dx))));
      if (m > best) best = m, at = sqrtf((float)(dx * dx + dy * dy));
    }
  return best;
}
static Covered covered(const Cover &c, float hour) {
  quiet();
  alone = true;
  gEnv.hour = hour;
  W.stream({c.x, 0, c.z}, {0, 0, 0}, true);
  const vec3 at{c.x, W.ground(c.x, c.z, terrainY(c.x, c.z) + 6).y, c.z};
  player.toFoot({c.x - 14, W.ground(c.x - 14, c.z, at.y + 6).y, c.z}, 0);
  player.board = false;
  play(.5f);
  gEnv.hour = hour;
  const float up = 5.5f, fov = 60 * RAD;
  seen = from(at + vec3{0, up, 0}, at + vec3{.02f, 0, 0}, fov);
  std::string file = c.name;
  for (char &q : file)
    if (q == ' ') q = '_';
  shot(fmt("ground_%s_%02d", file.c_str(), (int)hour), 4);
  Covered o;
  const int side = std::min(scr.w, scr.h) * 5 / 8, n = 128, x0 = (scr.w - side) / 2, y0 = (scr.h - side) / 2;  // the middle: nothing of the interface lies there
  std::vector<float> g((size_t)n * n);
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++) {
      vec3 m;
      int k = 0;
      for (int v = y0 + y * side / n; v < std::max(y0 + y * side / n + 1, y0 + (y + 1) * side / n); v++)
        for (int u = x0 + x * side / n; u < std::max(x0 + x * side / n + 1, x0 + (x + 1) * side / n); u++, k++) {
          const uint8_t *q = &drawn[((size_t)v * scr.w + u) * 3];
          m += vec3{(float)q[0], (float)q[1], (float)q[2]};
        }
      m *= 1.f / k;
      o.rgb += m * (1.f / (n * n)), g[y * n + x] = m.x * .3f + m.y * .59f + m.z * .11f;
    }
  const float metres = 2 * up * tanf(fov / 2) * side / scr.h / n;
  o.echo = echoOf(g, n, (int)(.28f / metres), std::min(n / 2, (int)(2.f / metres)), o.every), o.every *= metres;
  return o;
}
static void ground(float hour) {
  for (const Cover &c : COVER) {
    const Covered o = covered(c, hour);
    printf("%-14s mean colour %5.1f %5.1f %5.1f, echo %.2f after %.2f m\n", c.name, o.rgb.x, o.rgb.y, o.rgb.z, o.echo, o.every);
  }
}
}  // namespace lab
