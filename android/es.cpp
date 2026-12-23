// OpenGL ES 3.1 or 3.2 behind the desktop OpenGL 4.1 the game speaks. The game keeps calling what it always called; whatever ES does not have, or wants said
// differently, is put right here: the texts of the shaders, the formats of textures, a few states. Tested on Linux with the test rig: LAB_ES=1 tools/lab/lab.sh.
#include "platform.h"

#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace es {
// ---- what the driver can do ----
static struct {
  bool v32 = false, clip = false, clamp = false, norm16 = false, timer = false, aniso = false, half = false;
  int samples = 4;  // the most it can do for half floats, at most four
} has;
static void *(*get)(const char *) = nullptr;
template <class F>
static F need(const char *n) {
  return (F)get(n);
}
#ifndef GL_RGBA16_EXT
#define GL_RGBA16_EXT 0x805B
#endif
static const GLenum TIME_ELAPSED = 0x88BF, CLIP0 = 0x3000, DCLAMP = 0x864F, MULTISAMPLE = 0x809D;

// ---- shaders ----
static void swap(std::string &s, const char *a, const std::string &b, bool all = true) {
  const size_t n = strlen(a);
  for (size_t i = 0; (i = s.find(a, i)) != std::string::npos; i += b.size()) {
    s.replace(i, n, b);
    if (!all) return;
  }
}
// The text of a shader the way ES wants it. frag: a fragment shader.
static std::string translate(std::string s, bool frag) {
  std::string head = has.v32 ? "#version 320 es\n" : "#version 310 es\n";
  const bool mirror = s.find("#define MIRROR") != std::string::npos;
  if (has.clip && mirror && !frag) head += "#extension GL_EXT_clip_cull_distance : require\n";
  head +=
      "precision highp float;\nprecision highp int;\nprecision highp sampler2D;\nprecision highp usampler2D;\nprecision highp sampler2DArray;\nprecision highp "
      "sampler2DArrayShadow;\nprecision highp sampler2DMS;\n";
  swap(s, "#version 410 core\n", head, false);
  if (mirror && !has.clip) {  // without clip distances the half under the water is thrown away by the pixel
    if (frag)
      swap(s, "vec3 Ng=normalize(", "if(vP.y<uPlane+.012) discard; vec3 Ng=normalize(", false);
    else
      swap(s, "gl_ClipDistance[0]=w.y-uPlane-.012;", "");
  }
  if (!frag && !has.clamp && s.find("#define COLOUR") == std::string::npos && s.find("gl_Position=uVP*w;") != std::string::npos)
    swap(s, "gl_Position=uVP*w;", "gl_Position=uVP*w; gl_Position.z=max(gl_Position.z,-gl_Position.w);", false);  // what stands nearer to the sun than the map begins still casts
  return s;
}
static std::vector<std::pair<GLuint, bool>> kind;  // every shader with whether it is a fragment shader
static PFNGLCREATESHADERPROC create_;
static PFNGLSHADERSOURCEPROC source_;
static GLuint createShader(GLenum t) {
  const GLuint s = create_(t);
  kind.push_back({s, t == GL_FRAGMENT_SHADER});
  return s;
}
static void shaderSource(GLuint s, GLsizei n, const GLchar *const *p, const GLint *l) {
  std::string all;
  for (GLsizei i = 0; i < n; i++) all += l && l[i] >= 0 ? std::string(p[i], (size_t)l[i]) : std::string(p[i]);
  bool frag = false;
  for (auto &k : kind)
    if (k.first == s) frag = k.second;
  all = translate(all, frag);
  if (const char *d = getenv("GRIDLOCK_DUMP"))  // for tools/shaders/es_check.sh
    if (FILE *f = fopen((std::string(d) + "/" + std::to_string(s) + (frag ? ".frag" : ".vert")).c_str(), "w")) {
      fputs(all.c_str(), f);
      fclose(f);
    }
  const char *q = all.c_str();
  source_(s, 1, &q, nullptr);
}

// ---- textures ----
static PFNGLTEXIMAGE2DPROC image2_;
static PFNGLTEXIMAGE3DPROC image3_;
static uint16_t halfFloat(float f) {
  uint32_t x;
  memcpy(&x, &f, 4);
  const uint32_t s = x >> 16 & 0x8000;
  const int e = (int)(x >> 23 & 255) - 112;
  if (e <= 0) return (uint16_t)s;
  if (e > 30) return (uint16_t)(s | 0x7bff);
  return (uint16_t)(s | (uint32_t)e << 10 | (x >> 13 & 1023));
}
// ES wants the format and type that belong to an internal format, even when no picture comes with it.
static void suit(GLint &in, GLenum &f, GLenum &t) {
  switch (in) {
    case GL_R11F_G11F_B10F: f = GL_RGB, t = GL_FLOAT; break;
    case GL_R32F: case GL_R16F: f = GL_RED, t = GL_FLOAT; break;
    case GL_RG16F: f = GL_RG, t = GL_FLOAT; break;
    case GL_RG8: f = GL_RG, t = GL_UNSIGNED_BYTE; break;
    case GL_DEPTH_COMPONENT24: f = GL_DEPTH_COMPONENT, t = GL_UNSIGNED_INT; break;
    case GL_DEPTH_COMPONENT16: f = GL_DEPTH_COMPONENT, t = GL_UNSIGNED_SHORT; break;
    default: break;
  }
}
static void texImage2D(GLenum g, GLint l, GLint in, GLsizei w, GLsizei h, GLint b, GLenum f, GLenum t, const void *p) {
  if (in == GL_RGBA16 && !has.norm16) {  // sixteen bits a channel only as half floats
    std::vector<uint16_t> o;
    if (p) {
      o.resize((size_t)w * h * 4);
      for (size_t i = 0; i < o.size(); i++) o[i] = halfFloat(((const uint16_t *)p)[i] / 65535.f);
    }
    image2_(g, l, GL_RGBA16F, w, h, b, GL_RGBA, GL_HALF_FLOAT, p ? o.data() : nullptr);
    return;
  }
  suit(in, f, t);
  image2_(g, l, in, w, h, b, f, t, p);
}
static void texImage3D(GLenum g, GLint l, GLint in, GLsizei w, GLsizei h, GLsizei d, GLint b, GLenum f, GLenum t, const void *p) {
  suit(in, f, t);
  image3_(g, l, in, w, h, d, b, f, t, p);
}
// Multisampled pictures have a fixed storage in ES, so a texture that is given one again has to be a new one: the game deletes them on every change of size.
typedef void(APIENTRY *STORAGE2MS)(GLenum, GLsizei, GLenum, GLsizei, GLsizei, GLboolean);
static STORAGE2MS storage_;
static void texImage2DMultisample(GLenum g, GLsizei n, GLenum in, GLsizei w, GLsizei h, GLboolean fix) { storage_(g, n < has.samples ? n : has.samples, in, w, h, fix); }
static PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC rbStorage_;
static void renderbufferStorageMultisample(GLenum g, GLsizei n, GLenum in, GLsizei w, GLsizei h) { rbStorage_(g, n < has.samples ? n : has.samples, in, w, h); }
static PFNGLTEXPARAMETERFPROC paramf_;
static PFNGLTEXPARAMETERIPROC parami_;
static void texParameterf(GLenum g, GLenum p, GLfloat v) {
  if (p != GL_TEXTURE_MAX_ANISOTROPY_EXT || has.aniso) paramf_(g, p, v);
}
static void texParameteri(GLenum g, GLenum p, GLint v) {
  if (p != GL_TEXTURE_MAX_ANISOTROPY_EXT || has.aniso) parami_(g, p, v);
}

// ---- state ----
static PFNGLENABLEPROC enable_;
static PFNGLDISABLEPROC disable_;
static bool known(GLenum c) { return c != MULTISAMPLE && (c != CLIP0 || has.clip) && (c != DCLAMP || has.clamp); }
static void enable(GLenum c) {
  if (known(c)) enable_(c);
}
static void disable(GLenum c) {
  if (known(c)) disable_(c);
}
static PFNGLDRAWBUFFERSPROC drawBuffers_;
static void drawBuffer(GLenum b) { drawBuffers_(1, &b); }
static PFNGLDRAWARRAYSPROC drawArrays_;
static void multiDrawArrays(GLenum m, const GLint *first, const GLsizei *n, GLsizei k) {
  for (GLsizei i = 0; i < k; i++) drawArrays_(m, first[i], n[i]);
}

// ---- time of the graphics chip: only where the driver measures it; elsewhere the answer is zero and the window's own watch has to do ----
static PFNGLGENQUERIESPROC genQ_;
static PFNGLBEGINQUERYPROC beginQ_;
static PFNGLENDQUERYPROC endQ_;
static PFNGLGETQUERYOBJECTIVPROC getQi_;
static PFNGLGETQUERYOBJECTUI64VPROC getQ_;
static void genQueries(GLsizei n, GLuint *o) {
  if (has.timer)
    genQ_(n, o);
  else
    for (GLsizei i = 0; i < n; i++) o[i] = (GLuint)i + 1;
}
static void beginQuery(GLenum t, GLuint q) {
  if (has.timer) beginQ_(t, q);
}
static void endQuery(GLenum t) {
  if (has.timer) endQ_(t);
}
static void getQueryObjectiv(GLuint q, GLenum p, GLint *o) {
  *o = 1;
  if (has.timer) getQi_(q, p, o);
}
static void getQueryObjectui64v(GLuint q, GLenum p, GLuint64 *o) {
  *o = 0;
  if (has.timer) getQ_(q, p, o);
}

static void look() {
  const auto str = need<const GLubyte *(APIENTRY *)(GLenum)>("glGetString");
  const auto stri = need<const GLubyte *(APIENTRY *)(GLenum, GLuint)>("glGetStringi");
  const auto geti = need<void(APIENTRY *)(GLenum, GLint *)>("glGetIntegerv");
  const auto fmti = need<void(APIENTRY *)(GLenum, GLenum, GLenum, GLsizei, GLint *)>("glGetInternalformativ");
  GLint major = 3, minor = 0, n = 0;
  geti(0x821B, &major);
  geti(0x821C, &minor);
  has.v32 = major > 3 || minor >= 2;
  geti(GL_NUM_EXTENSIONS, &n);
  for (GLint i = 0; i < n; i++) {
    const char *e = (const char *)stri(GL_EXTENSIONS, (GLuint)i);
    if (!e) continue;
    auto is = [&](const char *q) { return !strcmp(e, q); };
    has.clip |= is("GL_EXT_clip_cull_distance");
    has.clamp |= is("GL_EXT_depth_clamp");
    has.norm16 |= is("GL_EXT_texture_norm16");
    has.timer |= is("GL_EXT_disjoint_timer_query");
    has.aniso |= is("GL_EXT_texture_filter_anisotropic");
    has.half |= is("GL_EXT_color_buffer_half_float") || is("GL_EXT_color_buffer_float");
  }
  GLint most[4] = {1, 0, 0, 0};
  if (fmti) fmti(GL_TEXTURE_2D_MULTISAMPLE, GL_RGBA16F, GL_SAMPLES, 1, most);
  has.samples = most[0] >= 4 ? 4 : most[0] >= 2 ? 2 : 1;
  if (getenv("GRIDLOCK_NO_EXT")) has.v32 = has.clip = has.clamp = has.norm16 = has.timer = has.aniso = false;  // for tests: a phone that has nothing beyond the standard
  if (getenv("GRIDLOCK_STATS") || getenv("LAB_SAY"))
    fprintf(stderr, "%s, %s: clip %d clamp %d norm16 %d timer %d anisotropy %d samples %d\n", (const char *)str(GL_RENDERER), (const char *)str(GL_VERSION), has.clip, has.clamp, has.norm16,
            has.timer, has.aniso, has.samples);
  if (major < 3 || (major == 3 && minor < 1)) gwFail("This device has no OpenGL ES 3.1.");
}
}  // namespace es

int esSamples() { return es::has.samples; }

void *esFind(const char *name, void *(*get)(const char *)) {
  using namespace es;
  if (!es::get) {
    es::get = get;
    look();
  }
  auto real = [&](auto &p, const char *n) { p = (std::remove_reference_t<decltype(p)>)get(n); };
  auto is = [&](const char *n) { return !strcmp(name, n); };
#define MINE(gl, keep, fn) \
  if (is(gl)) {            \
    real(keep, gl);        \
    return (void *)fn;     \
  }
  MINE("glCreateShader", create_, createShader)
  MINE("glShaderSource", source_, shaderSource)
  MINE("glTexImage2D", image2_, texImage2D)
  MINE("glTexImage3D", image3_, texImage3D)
  MINE("glRenderbufferStorageMultisample", rbStorage_, renderbufferStorageMultisample)
  MINE("glTexParameterf", paramf_, texParameterf)
  MINE("glTexParameteri", parami_, texParameteri)
  MINE("glEnable", enable_, enable)
  MINE("glDisable", disable_, disable)
#undef MINE
  if (is("glTexImage2DMultisample")) {
    real(storage_, "glTexStorage2DMultisample");
    return (void *)texImage2DMultisample;
  }
  if (is("glDrawBuffer")) {
    real(drawBuffers_, "glDrawBuffers");
    return (void *)drawBuffer;
  }
  if (is("glMultiDrawArrays")) {
    real(drawArrays_, "glDrawArrays");
    return (void *)multiDrawArrays;
  }
  if (is("glGenQueries")) {
    real(genQ_, "glGenQueries");
    return (void *)genQueries;
  }
  if (is("glBeginQuery")) {
    real(beginQ_, "glBeginQuery");
    return (void *)beginQuery;
  }
  if (is("glEndQuery")) {
    real(endQ_, "glEndQuery");
    return (void *)endQuery;
  }
  if (is("glGetQueryObjectiv")) {
    real(getQi_, "glGetQueryObjectivEXT");
    if (!getQi_) has.timer = false;
    return (void *)getQueryObjectiv;
  }
  if (is("glGetQueryObjectui64v")) {
    real(getQ_, "glGetQueryObjectui64vEXT");
    if (!getQ_) has.timer = false;
    return (void *)getQueryObjectui64v;
  }
  return get(name);
}
