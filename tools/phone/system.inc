// A small Android: the calls android/app.cpp makes, answered on Linux. The screen is a window of an X server without a monitor, drawn by Mesa through OpenGL ES;
// the loudspeaker is a thread that fetches sound at the right speed and measures it.
#define Window XWindow
#define Font XFont
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#undef Window
#undef Font
#undef None
#undef Bool
#undef Status
#include <aaudio/AAudio.h>
#include <android/asset_manager.h>
#include <android/choreographer.h>
#include <android/input.h>
#include <android/keycodes.h>
#include <android/log.h>
#include <android/looper.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <android/window.h>
#include <jni.h>

#include <deque>

namespace phone {
static double t0 = 0;
static FILE *out = nullptr;  // what this machine says; the app's own output comes through the log
static std::string said;     // all of the log
static std::mutex saidLock;
static void say(const char *f, ...) {
  va_list v;
  va_start(v, f);
  fprintf(out, "%6.2f  ", gwNow() - t0);
  vfprintf(out, f, v);
  fputc('\n', out);
  fflush(out);
  va_end(v);
}
// ---- the screen ----
static Display *x = nullptr;
static XWindow xw = 0;
static int W = 1280, H = 576, bw = 0, bh = 0;  // the screen, and the buffers the app has asked for
static ANativeWindow *newWindow() {
  xw = XCreateSimpleWindow(x, DefaultRootWindow(x), 0, 0, (unsigned)W, (unsigned)H, 0, 0, 0);
  XSetWindowAttributes a;
  a.override_redirect = 1;
  XChangeWindowAttributes(x, xw, CWOverrideRedirect, &a);
  XMapWindow(x, xw);
  XSync(x, 0);
  bw = W, bh = H;
  return (ANativeWindow *)(uintptr_t)xw;
}
static void endWindow() {
  XDestroyWindow(x, xw);
  XSync(x, 0);
  xw = 0;
}
static float picture(const char *name) {  // saves it, and says how bright it is
  XImage *i = XGetImage(x, xw, 0, 0, (unsigned)bw, (unsigned)bh, AllPlanes, ZPixmap);
  if (!i) return 0;
  std::vector<uint8_t> px((size_t)bw * bh * 3);
  double sum = 0;
  for (int r = 0; r < bh; r++)
    for (int c = 0; c < bw; c++) {
      const unsigned long p = XGetPixel(i, c, bh - 1 - r);
      for (int k = 0; k < 3; k++) sum += px[((size_t)r * bw + c) * 3 + k] = (uint8_t)(p >> (16 - 8 * k));
    }
  XDestroyImage(i);
  const char *d = getenv("LAB_PICS");
  lab::png((std::string(d ? d : "work/lab-pics") + "/" + name + ".png").c_str(), px, bw, bh);
  say("picture %s, %dx%d, brightness %.0f", name, bw, bh, sum / px.size());
  return (float)(sum / px.size());
}
}  // namespace phone

struct ALooper {
  std::mutex m;
  std::condition_variable cv;
  bool woken = false;
  struct AInputQueue *q = nullptr;
  int ident = 0;
  AChoreographer_frameCallback beat = nullptr;
  double next = 0;
};
struct AInputEvent {
  int type = 0, source = 0, action = 0, key = 0, repeat = 0;
  struct P { int id; float x, y; };
  std::vector<P> p;
  std::map<int, float> axis;
};
struct AInputQueue {
  std::mutex m;
  std::deque<AInputEvent *> ev;
  int open = 0, handled = 0;
  std::atomic<ALooper *> at{nullptr};  // whose thread takes them out
  bool idle() { return std::lock_guard<std::mutex>(m), ev.empty() && !open; }
};
static thread_local ALooper *myLooper = nullptr;  // every thread has its own
static const double BEAT = 1 / 120.;
extern "C" {
int32_t ANativeWindow_getWidth(ANativeWindow *) { return phone::W; }
int32_t ANativeWindow_getHeight(ANativeWindow *) { return phone::H; }
int32_t ANativeWindow_setBuffersGeometry(ANativeWindow *, int32_t w, int32_t h, int32_t) {
  phone::bw = w ? w : phone::W, phone::bh = h ? h : phone::H;
  XResizeWindow(phone::x, phone::xw, (unsigned)phone::bw, (unsigned)phone::bh);
  XSync(phone::x, 0);
  return 0;
}
ALooper *ALooper_prepare(int) { return myLooper = myLooper ? myLooper : new ALooper; }
void ALooper_wake(ALooper *l) {
  std::lock_guard<std::mutex> g(l->m);
  l->woken = true;
  l->cv.notify_all();
}
int ALooper_pollOnce(int ms, int *, int *, void **) {
  ALooper &l = *myLooper;
  const double until = gwNow() + ms * .001;
  std::unique_lock<std::mutex> g(l.m);
  for (;;) {
    const double t = gwNow();
    if (l.beat && t >= l.next) {
      auto f = l.beat;
      l.beat = nullptr;
      const double at = floor(t / BEAT) * BEAT;
      g.unlock();
      f((long)(at * 1e9), nullptr);
      return ALOOPER_POLL_CALLBACK;
    }
    if (l.woken) {
      l.woken = false;
      return ALOOPER_POLL_WAKE;
    }
    if (l.q) {
      std::lock_guard<std::mutex> k(l.q->m);
      if (!l.q->ev.empty()) return l.ident;
    }
    if (ms >= 0 && t >= until) return ALOOPER_POLL_TIMEOUT;
    l.cv.wait_for(g, std::chrono::duration<double>(std::max(.0005, std::min(l.beat ? l.next - t : 1, ms < 0 ? 1 : until - t))));
  }
}
AChoreographer *AChoreographer_getInstance() { return (AChoreographer *)myLooper; }
void AChoreographer_postFrameCallback(AChoreographer *c, AChoreographer_frameCallback f, void *) {
  ALooper *l = (ALooper *)c;
  std::lock_guard<std::mutex> g(l->m);
  l->beat = f;
  l->next = (floor(gwNow() / BEAT) + 1) * BEAT;
}
void AInputQueue_attachLooper(AInputQueue *q, ALooper *l, int ident, ALooper_callbackFunc, void *) {
  std::lock_guard<std::mutex> g(l->m);
  l->q = q, l->ident = ident, q->at = l;
}
void AInputQueue_detachLooper(AInputQueue *q) {
  ALooper *l = q->at.exchange(nullptr);
  if (!l) return;
  std::lock_guard<std::mutex> g(l->m);
  l->q = nullptr;
}
int32_t AInputQueue_getEvent(AInputQueue *q, AInputEvent **e) {
  std::lock_guard<std::mutex> g(q->m);
  if (q->ev.empty()) return -1;
  *e = q->ev.front();
  q->ev.pop_front();
  q->open++;
  return 0;
}
int32_t AInputQueue_preDispatchEvent(AInputQueue *, AInputEvent *) { return 0; }
void AInputQueue_finishEvent(AInputQueue *q, AInputEvent *e, int handled) {
  std::lock_guard<std::mutex> g(q->m);
  q->open--;
  q->handled += handled != 0;
  delete e;
}
int32_t AInputEvent_getType(const AInputEvent *e) { return e->type; }
int32_t AInputEvent_getSource(const AInputEvent *e) { return e->source; }
int32_t AKeyEvent_getAction(const AInputEvent *e) { return e->action; }
int32_t AKeyEvent_getKeyCode(const AInputEvent *e) { return e->key; }
int32_t AKeyEvent_getRepeatCount(const AInputEvent *e) { return e->repeat; }
int32_t AMotionEvent_getAction(const AInputEvent *e) { return e->action; }
size_t AMotionEvent_getPointerCount(const AInputEvent *e) { return e->p.size(); }
int32_t AMotionEvent_getPointerId(const AInputEvent *e, size_t i) { return e->p[i].id; }
float AMotionEvent_getX(const AInputEvent *e, size_t i) { return e->p[i].x; }
float AMotionEvent_getY(const AInputEvent *e, size_t i) { return e->p[i].y; }
float AMotionEvent_getAxisValue(const AInputEvent *e, int32_t a, size_t) { return e->axis.count(a) ? e->axis.at(a) : 0; }

struct AAsset { std::string s; };
AAsset *AAssetManager_open(AAssetManager *, const char *name, int) {
  FILE *f = fopen((std::string("work/phone/assets/") + name).c_str(), "rb");
  if (!f) return nullptr;
  AAsset *a = new AAsset;
  char b[65536];
  for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) a->s.append(b, n);
  fclose(f);
  return a;
}
off_t AAsset_getLength(AAsset *a) { return (off_t)a->s.size(); }
const void *AAsset_getBuffer(AAsset *a) { return a->s.data(); }

int __android_log_write(int, const char *, const char *s) {
  std::lock_guard<std::mutex> g(phone::saidLock);
  phone::said += s, phone::said += '\n';
  phone::say("  log: %s", s);
  return 1;
}
int __android_log_print(int p, const char *tag, const char *f, ...) {
  char b[2048];
  va_list v;
  va_start(v, f);
  vsnprintf(b, sizeof b, f, v);
  va_end(v);
  return __android_log_write(p, tag, b);
}
static std::atomic<bool> finished{false};
void ANativeActivity_finish(ANativeActivity *) { finished = true; }
void ANativeActivity_setWindowFlags(ANativeActivity *, uint32_t, uint32_t) {}
}
// ---- the loudspeaker ----
struct AAudioStreamBuilder {
  int rate = 48000;
  AAudioStream_dataCallback data = nullptr;
  AAudioStream_errorCallback error = nullptr;
  void *du = nullptr, *eu = nullptr;
};
struct AAudioStream {
  AAudioStreamBuilder b;
  std::atomic<bool> on{false}, end{false};
  std::thread t;
};
static struct { std::atomic<long> samples{0}, opened{0}; std::atomic<float> peak{0}; std::atomic<float> worst{0}; AAudioStream *s = nullptr; } gSpeaker;
extern "C" {
aaudio_result_t AAudio_createStreamBuilder(AAudioStreamBuilder **b) { return *b = new AAudioStreamBuilder, 0; }
void AAudioStreamBuilder_setFormat(AAudioStreamBuilder *, aaudio_format_t) {}
void AAudioStreamBuilder_setChannelCount(AAudioStreamBuilder *, int32_t) {}
void AAudioStreamBuilder_setSampleRate(AAudioStreamBuilder *b, int32_t r) { b->rate = r; }
void AAudioStreamBuilder_setPerformanceMode(AAudioStreamBuilder *, aaudio_performance_mode_t) {}
void AAudioStreamBuilder_setDataCallback(AAudioStreamBuilder *b, AAudioStream_dataCallback f, void *u) { b->data = f, b->du = u; }
void AAudioStreamBuilder_setErrorCallback(AAudioStreamBuilder *b, AAudioStream_errorCallback f, void *u) { b->error = f, b->eu = u; }
aaudio_result_t AAudioStreamBuilder_openStream(AAudioStreamBuilder *b, AAudioStream **o) {
  AAudioStream *s = new AAudioStream;
  s->b = *b;
  gSpeaker.s = s;
  gSpeaker.opened++;
  s->t = std::thread([s] {
    const int N = 192;
    std::vector<float> v(N * 2);
    double due = gwNow();
    while (!s->end) {
      if (!s->on) {
        gwSleep(.005);
        due = gwNow();
        continue;
      }
      const double a = gwNow();
      s->b.data(s, s->b.du, v.data(), N);
      gSpeaker.worst = std::max(gSpeaker.worst.load(), (float)(gwNow() - a) * 1000);
      for (float q : v) gSpeaker.peak = std::max(gSpeaker.peak.load(), fabsf(q));
      gSpeaker.samples += N;
      due += (double)N / s->b.rate;
      gwSleep(due - gwNow());
    }
  });
  *o = s;
  return 0;
}
aaudio_result_t AAudioStreamBuilder_delete(AAudioStreamBuilder *b) { return delete b, 0; }
int32_t AAudioStream_getFramesPerBurst(AAudioStream *) { return 192; }
aaudio_result_t AAudioStream_setBufferSizeInFrames(AAudioStream *, int32_t n) { return n; }
aaudio_result_t AAudioStream_requestStart(AAudioStream *s) { return s->on = true, 0; }
aaudio_result_t AAudioStream_requestPause(AAudioStream *s) { return s->on = false, 0; }
aaudio_result_t AAudioStream_requestStop(AAudioStream *s) { return s->on = false, 0; }
aaudio_result_t AAudioStream_close(AAudioStream *s) {
  s->end = true;
  s->t.join();
  delete s;
  return 0;
}
}
// ---- Java, as far as the app asks for it: every object and class is a number, methods answer by their names ----
namespace java {
static std::vector<std::string> names{""};
static jclass GetObjectClass(JNIEnv *, jobject) { return (jclass)1; }
static jmethodID GetMethodID(JNIEnv *, jclass, const char *n, const char *sig) {
  names.push_back(std::string(n) + sig);
  return (jmethodID)(names.size() - 1);
}
static jobject CallObjectMethodV(JNIEnv *, jobject, jmethodID, va_list) { return (jobject)2; }
static void CallVoidMethodV(JNIEnv *, jobject, jmethodID, va_list) {}
static bool finishing = false;  // what isFinishing() says
static jboolean CallBooleanMethodV(JNIEnv *, jobject, jmethodID, va_list) { return finishing; }
static jobject NewGlobalRef(JNIEnv *, jobject o) { return o; }
static jfloat CallFloatMethodV(JNIEnv *, jobject, jmethodID, va_list) { return 1 / (float)BEAT; }
static jboolean ExceptionCheck(JNIEnv *) { return 0; }
static void ExceptionClear(JNIEnv *) {}
static jint PushLocalFrame(JNIEnv *, jint) { return 0; }
static jobject PopLocalFrame(JNIEnv *, jobject o) { return o; }
static void DeleteLocalRef(JNIEnv *, jobject) {}
static JNIEnv *env() {
  static JNINativeInterface t = {};
  t.GetObjectClass = GetObjectClass, t.GetMethodID = GetMethodID, t.CallObjectMethodV = CallObjectMethodV, t.CallVoidMethodV = CallVoidMethodV, t.CallFloatMethodV = CallFloatMethodV;
  t.ExceptionCheck = ExceptionCheck, t.ExceptionClear = ExceptionClear, t.PushLocalFrame = PushLocalFrame, t.PopLocalFrame = PopLocalFrame, t.DeleteLocalRef = DeleteLocalRef, t.CallBooleanMethodV = CallBooleanMethodV, t.NewGlobalRef = NewGlobalRef;
  static JNIEnv e;
  e.functions = &t;
  return &e;
}
}  // namespace java
