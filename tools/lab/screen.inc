// Pictures of what a test plays, drawn by the processor (Mesa) into a hidden buffer. Off until screen() is called; then the whole game runs with a real
// OpenGL, or OpenGL ES with LAB_ES=1. Good for looks, useless for times.
#include <dlfcn.h>
namespace lab {
static struct Screen {
  int w = 0, h = 0, n = 0;
  GLuint fb = 0;
  void(APIENTRY *read)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *) = nullptr;
  GLenum(APIENTRY *error)() = nullptr;
  void(APIENTRY *finish)() = nullptr;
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
  scr.finish = (decltype(scr.finish))get("glFinish");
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
#include "png.inc"
static struct {
  GLenum error = 0;
  float mean = 0, black = 0, white = 0;  // brightness 0..255; shares of points that are nearly black or nearly white
} shotStats;
static std::vector<uint8_t> drawn;  // the last picture, three bytes to a point, from its lower left corner
static void grab(const std::string &name) {
  std::vector<uint8_t> a((size_t)scr.w * scr.h * 4), &b = drawn;
  b.resize((size_t)scr.w * scr.h * 3);
  glBindFramebuffer(GL_FRAMEBUFFER, scr.fb);
  scr.read(0, 0, scr.w, scr.h, GL_RGBA, GL_UNSIGNED_BYTE, a.data());
  for (size_t i = 0; i < b.size() / 3; i++)
    for (int k = 0; k < 3; k++) b[i * 3 + k] = a[i * 4 + k];
  const char *d = getenv("LAB_PICS") ? getenv("LAB_PICS") : "work/lab-pics";
  png((std::string(d) + "/" + name + ".png").c_str(), b, scr.w, scr.h);
  shotStats = {};
  for (size_t i = 0; i < b.size(); i += 3) {
    const float l = b[i] * .3f + b[i + 1] * .59f + b[i + 2] * .11f;
    shotStats.mean += l, shotStats.black += l < 6, shotStats.white += l > 250;
  }
  const float n = b.size() / 3.f;
  shotStats.mean /= n, shotStats.black /= n, shotStats.white /= n;
  shotStats.error = scr.error();
  if (shotStats.error) printf("OpenGL error %x before picture %s\n", shotStats.error, name.c_str());
  printf("picture %s\n", name.c_str());
  fflush(stdout);
}
// Draws the game as the player sees it now, some pictures in a row: parts of the light are gathered over several of them.
static View seen;
static void shot(const std::string &name, int warm = 3) {
  if (!scr.w) return;
  R.scale = 1;
  R.budget = 1e9f;  // slow as this is, nothing may be left out
  const float tip = gDash.tipT;
  for (int k = 0; k < warm; k++) gDash.tipT = tip, game.draw(seen, k ? 1 / 60.f : .4f, scr.fb, scr.w, scr.h, 1);  // the first one lets the interface come to rest
  gDash.tipT = tip;
  grab(name);
}
}  // namespace lab
