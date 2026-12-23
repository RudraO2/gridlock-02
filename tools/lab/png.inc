// Uncompressed PNG: every program opens it, and no library is needed.
static void png(const char *path, const std::vector<uint8_t> &rgb, int w, int h) {
  static uint32_t tab[256];
  if (!tab[1])
    for (uint32_t i = 0; i < 256; i++) {
      uint32_t c = i;
      for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ c >> 1 : c >> 1;
      tab[i] = c;
    }
  FILE *f = fopen(path, "wb");
  if (!f) return;
  std::vector<uint8_t> o;
  auto be = [](std::vector<uint8_t> &v, uint32_t x) { for (int k = 24; k >= 0; k -= 8) v.push_back(x >> k & 255); };
  auto part = [&](const char *t, const std::vector<uint8_t> &q) {
    std::vector<uint8_t> v(t, t + 4), n;
    v.insert(v.end(), q.begin(), q.end());
    uint32_t c = ~0u;
    for (uint8_t b : v) c = tab[(c ^ b) & 255] ^ c >> 8;
    be(n, (uint32_t)q.size());
    be(v, ~c);
    fwrite(n.data(), 1, n.size(), f);
    fwrite(v.data(), 1, v.size(), f);
  };
  fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
  be(o, w), be(o, h);
  for (int k : {8, 2, 0, 0, 0}) o.push_back(k);
  part("IHDR", o);
  std::vector<uint8_t> raw;
  for (int y = 0; y < h; y++) {
    raw.push_back(0);
    raw.insert(raw.end(), rgb.begin() + (size_t)(h - 1 - y) * w * 3, rgb.begin() + (size_t)(h - y) * w * 3);
  }
  o = {0x78, 1};
  uint32_t s1 = 1, s2 = 0;
  for (uint8_t b : raw) s1 = (s1 + b) % 65521, s2 = (s2 + s1) % 65521;
  for (size_t i = 0; i < raw.size(); i += 65535) {
    const uint32_t n = (uint32_t)std::min<size_t>(65535, raw.size() - i);
    o.push_back(i + n == raw.size());
    for (uint32_t x : {n & 255, n >> 8, ~n & 255, ~n >> 8 & 255}) o.push_back((uint8_t)x);
    o.insert(o.end(), raw.begin() + i, raw.begin() + i + n);
  }
  be(o, s2 << 16 | s1);
  part("IDAT", o);
  part("IEND", {});
  fclose(f);
}
