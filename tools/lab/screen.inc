// Pictures of what a test plays, drawn by the processor (Mesa) into a hidden buffer. Off until screen() is called; then the whole game runs with a real
// OpenGL, or OpenGL ES with LAB_ES=1. Good for looks, useless for times.
#include <dlfcn.h>
namespace lab {
static struct Screen {
  int w = 0, h = 0, n = 0;
  GLuint fb = 0;
  void(APIENTRY *read)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *) = nullptr;
  GLenum(APIENTRY *error)() = nullptr;
} scr;
// Before game.init(): everything the game uploads goes to this context.
static void screen(int w, int h) {
  typedef void *P;
  typedef int32_t I;
  P egl = dlopen("libEGL.so.1", RTLD_NOW | RTLD_GLOBAL);
  if (!egl) gwFail("libEGL.so.1 is missing: apt install libegl1 libgl1-mesa-dri");
  auto get = (P(*)(const char *))dlsym(egl, "eglGetProcAddress");
  auto platform = (P(*)(unsigned, P, const I *))get("eglGetPlatformDisplayEXT");
  auto init = (unsigned (*)(P, I *, I *))dlsym(egl, "eglInitialize");
  auto bind = (unsigned (*)(unsigned))dlsym(egl, "eglBindAPI");
  auto choose = (unsigned (*)(P, const I *, P *, I, I *))dlsym(egl, "eglChooseConfig");
  auto make = (P(*)(P, P, P, const I *))dlsym(egl, "eglCreateContext");
  auto cur = (unsigned (*)(P, P, P, P))dlsym(egl, "eglMakeCurrent");
  const bool es = getenv("LAB_ES");
  P d = platform(0x31DD, nullptr, nullptr);  // no window system at all
  I a = 0, b = 0, n = 0;
  if (!d || !init(d, &a, &b)) gwFail("EGL does not start");
  bind(es ? 0x30A0 : 0x30A2);
  P cfg = nullptr;
  const I want[] = {0x3033, 1, 0x3040, es ? 0x40 : 8, 0x3038};
  choose(d, want, &cfg, 1, &n);
  const I ver[] = {0x3098, es ? 3 : 4, 0x30FB, 1, es ? 0x3038 : 0x30FD, 1, 0x3038};
  P c = make(d, cfg, nullptr, ver);
  if (!c || !cur(d, nullptr, nullptr, c)) gwFail("no OpenGL context");
  gwLoadGL(get, es);
  scr.read = (decltype(scr.read))get("glReadPixels");
  scr.error = (decltype(scr.error))get("glGetError");
  scr.w = w, scr.h = h;
  GLuint t[2];
  glGenTextures(2, t);
  glBindTexture(GL_TEXTURE_2D, t[0]);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glBindTexture(GL_TEXTURE_2D, t[1]);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, w, h, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glGenFramebuffers(1, &scr.fb);
  glBindFramebuffer(GL_FRAMEBUFFER, scr.fb);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t[0], 0);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, t[1], 0);
}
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
static void grab(const std::string &name) {
  std::vector<uint8_t> a((size_t)scr.w * scr.h * 4), b((size_t)scr.w * scr.h * 3);
  glBindFramebuffer(GL_FRAMEBUFFER, scr.fb);
  scr.read(0, 0, scr.w, scr.h, GL_RGBA, GL_UNSIGNED_BYTE, a.data());
  for (size_t i = 0; i < b.size() / 3; i++)
    for (int k = 0; k < 3; k++) b[i * 3 + k] = a[i * 4 + k];
  const char *d = getenv("LAB_PICS") ? getenv("LAB_PICS") : "work/lab-pics";
  png((std::string(d) + "/" + name + ".png").c_str(), b, scr.w, scr.h);
  if (const GLenum e = scr.error()) printf("OpenGL error %x before picture %s\n", e, name.c_str());
  printf("picture %s\n", name.c_str());
  fflush(stdout);
}
// Draws the game as the player sees it now, some pictures in a row: parts of the light are gathered over several of them.
static View seen;
static void shot(const std::string &name, int warm = 3) {
  if (!scr.w) return;
  R.scale = 1;
  R.budget = 1e9f;  // slow as this is, nothing may be left out
  for (int k = 0; k < warm; k++) game.draw(seen, k ? 1 / 60.f : .4f, scr.fb, scr.w, scr.h, 1);  // the first one lets the interface come to rest
  grab(name);
}
}  // namespace lab
