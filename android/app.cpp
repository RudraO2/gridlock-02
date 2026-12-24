// The phone itself: a NativeActivity, so there is no line of Java. Android calls on its own thread, the game runs on another one and a third takes in touches and
// keys; they only ever wait for each other when a surface or the queue of touches is taken away. In here: start, pause and end, the picture through EGL, fingers
// and gamepads, sound (AAudio).
#include "platform.h"

#include <EGL/egl.h>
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
#include <dlfcn.h>
#include <jni.h>
#include <pthread.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#define SAY(...) __android_log_print(ANDROID_LOG_INFO, "gridlock", __VA_ARGS__)
void gridlockMain();  // window.inc

// Something the player did, as the listening thread writes it down for the game.
struct Note {
  enum What { KEY, BUTTON, STICKS, FINGER } what;
  int id, how;  // KEY, BUTTON: which and whether it is down. STICKS: how is the cross. FINGER: whose, and what it does as gwFinger wants to know it
  float v[6];
};
static struct App {
  ANativeActivity *act = nullptr;
  AAssetManager *assets = nullptr;
  std::mutex m;
  std::condition_variable cv;
  // what the system has given (its thread writes them) and what the game holds of it
  ANativeWindow *win = nullptr, *mine = nullptr;
  AInputQueue *queue = nullptr, *myQueue = nullptr;
  std::atomic<bool> resumed{false}, focus{false}, quit{false}, turned{false};
  bool over = false, running = false;
  ALooper *looper = nullptr, *ear = nullptr;  // the game's and the listener's
  std::vector<Note> notes;
  pthread_t thread = 0;
  std::atomic<double> hz{60};
  // the game's side
  EGLDisplay dpy = EGL_NO_DISPLAY;
  EGLConfig cfg = nullptr;
  EGLContext ctx = EGL_NO_CONTEXT;
  EGLSurface srf = EGL_NO_SURFACE, spare = EGL_NO_SURFACE;
  int fullW = 0, fullH = 0, w = 1, h = 1;  // the screen, and the picture that is stretched over it
  void (*on)(const GwEvent &) = nullptr;
  bool gone = false;  // the pause has been told to the game
  int every = 1;        // beats of the screen a picture stays
  double beat = 0, due = 0;  // when the screen last began a picture, and when the next one of ours is meant to appear
} app;
GwPad gwPad;
void (*gwFinger)(int what, int id, float x, float y) = nullptr;

// ---- the system's thread -------------------------------------------------------------------
static void wake() {
  if (app.looper) ALooper_wake(app.looper);
  if (app.ear) ALooper_wake(app.ear);
  app.cv.notify_all();
}
// Bars away, also after the player has pulled them in; and how often the screen shows a picture.
static void fullScreen(ANativeActivity *a) {
  JNIEnv *e = a->env;
  auto call = [&](jobject o, const char *name, const char *sig) -> jobject {
    if (!o) return nullptr;
    jclass c = e->GetObjectClass(o);
    jmethodID m = e->GetMethodID(c, name, sig);
    e->DeleteLocalRef(c);
    jobject r = m ? e->CallObjectMethod(o, m) : nullptr;
    if (e->ExceptionCheck()) e->ExceptionClear(), r = nullptr;
    return r;
  };
  e->PushLocalFrame(16);
  if (jobject view = call(call(a->clazz, "getWindow", "()Landroid/view/Window;"), "getDecorView", "()Landroid/view/View;")) {
    jclass c = e->GetObjectClass(view);
    if (jmethodID m = e->GetMethodID(c, "setSystemUiVisibility", "(I)V")) e->CallVoidMethod(view, m, 0x1706);  // immersive and sticky, laid out below the bars
    if (e->ExceptionCheck()) e->ExceptionClear();
  }
  if (jobject d = call(call(a->clazz, "getWindowManager", "()Landroid/view/WindowManager;"), "getDefaultDisplay", "()Landroid/view/Display;")) {
    jclass c = e->GetObjectClass(d);
    if (jmethodID m = e->GetMethodID(c, "getRefreshRate", "()F")) app.hz = e->CallFloatMethod(d, m);
    if (e->ExceptionCheck()) e->ExceptionClear();
  }
  e->PopLocalFrame(nullptr);
}
static void onResume(ANativeActivity *a) {
  fullScreen(a);
  std::lock_guard<std::mutex> l(app.m);
  app.resumed = true;
  wake();
}
static void onPause(ANativeActivity *) {
  std::lock_guard<std::mutex> l(app.m);
  app.resumed = false;
  wake();
}
static void onFocus(ANativeActivity *a, int on) {
  if (on) fullScreen(a);
  std::lock_guard<std::mutex> l(app.m);
  app.focus = on;
  wake();
}
static void onWindow(ANativeActivity *, ANativeWindow *w) {
  std::lock_guard<std::mutex> l(app.m);
  app.win = w;
  wake();
}
static void onWindowGone(ANativeActivity *, ANativeWindow *) {  // after this returns nobody may draw to it any more
  std::unique_lock<std::mutex> l(app.m);
  app.win = nullptr;
  wake();
  app.cv.wait_for(l, std::chrono::seconds(4), [] { return !app.mine || app.over; });
}
static void onTurn(ANativeActivity *, ANativeWindow *) {  // the phone was upright when the game was started
  std::lock_guard<std::mutex> l(app.m);
  app.turned = true;
  wake();
}
static void onQueue(ANativeActivity *, AInputQueue *q) {
  std::lock_guard<std::mutex> l(app.m);
  app.queue = q;
  wake();
}
static void onQueueGone(ANativeActivity *, AInputQueue *) {
  std::unique_lock<std::mutex> l(app.m);
  app.queue = nullptr;
  wake();
  app.cv.wait_for(l, std::chrono::seconds(4), [] { return !app.myQueue || app.over; });
}
// Does the player close the game, or does the system only want to put up a new window for it (another language, a SIM card that has just been read, memory needed
// while the game lay behind)? Then the city stays as it is and waits: onCreate comes again.
static bool leaving(ANativeActivity *a) {
  JNIEnv *e = a->env;
  jclass c = e->GetObjectClass(a->clazz);
  jmethodID m = e->GetMethodID(c, "isFinishing", "()Z");
  const bool b = !m || e->CallBooleanMethod(a->clazz, m);
  if (e->ExceptionCheck()) e->ExceptionClear();
  e->DeleteLocalRef(c);
  return b;
}
static void onDestroy(ANativeActivity *a) {
  if (!leaving(a)) {
    SAY("the system puts up a new window");
    return;
  }
  {
    std::unique_lock<std::mutex> l(app.m);
    app.quit = true;
    wake();
    app.cv.wait_for(l, std::chrono::seconds(6), [] { return app.over; });
  }
  _exit(0);  // the next start is a clean one: the city is built anew anyway
}
static void onBeat(long t, void *);
static void *hear(void *);
static void *listen(void *p) {  // what the game prints goes to the log of the phone: adb logcat -s gridlock
  FILE *f = fdopen((int)(intptr_t)p, "r");
  char line[1024];
  while (f && fgets(line, sizeof line, f)) {
    line[strcspn(line, "\n")] = 0;
    if (line[0]) __android_log_write(ANDROID_LOG_INFO, "gridlock", line);
  }
  return nullptr;
}
static void *body(void *) {
  {
    ALooper *l = ALooper_prepare(ALOOPER_PREPARE_ALLOW_NON_CALLBACKS);
    std::lock_guard<std::mutex> g(app.m);
    app.looper = l;
  }
  AChoreographer_postFrameCallback(AChoreographer_getInstance(), onBeat, nullptr);
  gridlockMain();
  {
    std::lock_guard<std::mutex> l(app.m);
    app.over = true;
    app.mine = nullptr;
    app.cv.notify_all();
  }
  ANativeActivity_finish(app.act);
  return nullptr;
}
extern "C" __attribute__((visibility("default"))) void ANativeActivity_onCreate(ANativeActivity *a, void *, size_t) {
  {
    std::lock_guard<std::mutex> l(app.m);
    app.act = a;
    a->env->NewGlobalRef(a->clazz);  // the game reads its recordings through the first window's assets for as long as it runs
    if (!app.assets) app.assets = a->assetManager;
  }
  auto *c = a->callbacks;
  c->onResume = onResume;
  c->onPause = onPause;
  c->onWindowFocusChanged = onFocus;
  c->onNativeWindowCreated = onWindow;
  c->onNativeWindowResized = onTurn;
  c->onNativeWindowDestroyed = onWindowGone;
  c->onInputQueueCreated = onQueue;
  c->onInputQueueDestroyed = onQueueGone;
  c->onDestroy = onDestroy;
  ANativeActivity_setWindowFlags(a, AWINDOW_FLAG_KEEP_SCREEN_ON | AWINDOW_FLAG_FULLSCREEN, 0);
  fullScreen(a);
  if (app.running) return;
  app.running = true;
  if (a->internalDataPath) setenv("HOME", a->internalDataPath, 1);  // saved games go there
  if (int fd[2]; !pipe(fd)) {
    dup2(fd[1], 1);
    dup2(fd[1], 2);
    setvbuf(stdout, nullptr, _IOLBF, 0);
    setvbuf(stderr, nullptr, _IOLBF, 0);
    pthread_t t;
    pthread_create(&t, nullptr, listen, (void *)(intptr_t)fd[0]);
    pthread_detach(t);
    atexit([] { fflush(stdout), fflush(stderr), usleep(300000); });  // the last words have to get through the pipe
  }
  pthread_t ear;
  pthread_create(&ear, nullptr, hear, nullptr);
  pthread_detach(ear);
  pthread_attr_t t;
  pthread_attr_init(&t);
  pthread_attr_setstacksize(&t, 16 << 20);  // as on Windows
  pthread_create(&app.thread, &t, body, nullptr);
  pthread_attr_destroy(&t);
}

// ---- the picture --------------------------------------------------------------------------------
static void *proc(const char *n) {
  static void *lib = dlopen("libGLESv3.so", RTLD_NOW);
  if (void *p = lib ? dlsym(lib, n) : nullptr) return p;
  return (void *)eglGetProcAddress(n);
}
static bool openEgl() {
  app.dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
  if (!eglInitialize(app.dpy, nullptr, nullptr)) return false;
  const EGLint want[] = {EGL_RENDERABLE_TYPE, 0x40, EGL_SURFACE_TYPE, EGL_WINDOW_BIT | EGL_PBUFFER_BIT, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_DEPTH_SIZE, 0, EGL_NONE};
  EGLint n = 0;
  if (!eglChooseConfig(app.dpy, want, &app.cfg, 1, &n) || !n) return false;
  for (EGLint minor : {2, 1}) {
    const EGLint v[] = {0x3098, 3, 0x30FB, minor, EGL_NONE};
    app.ctx = eglCreateContext(app.dpy, app.cfg, EGL_NO_CONTEXT, v);
    if (app.ctx != EGL_NO_CONTEXT) break;
  }
  const EGLint one[] = {EGL_WIDTH, 1, EGL_HEIGHT, 1, EGL_NONE};
  app.spare = eglCreatePbufferSurface(app.dpy, app.cfg, one);  // to keep the context alive while there is no window
  return app.ctx != EGL_NO_CONTEXT && eglMakeCurrent(app.dpy, app.spare, app.spare, app.ctx);
}
static void loseWindow() {
  if (app.srf == EGL_NO_SURFACE) return;
  eglMakeCurrent(app.dpy, app.spare, app.spare, app.ctx);
  eglDestroySurface(app.dpy, app.srf);
  app.srf = EGL_NO_SURFACE;
}
static void takeWindow(ANativeWindow *w) {
  ANativeWindow_setBuffersGeometry(w, 0, 0, 0);
  app.fullW = ANativeWindow_getWidth(w);
  app.fullH = ANativeWindow_getHeight(w);
  // More than 1080 lines nobody sees on a phone, but the chip pays for them; the screen itself stretches the picture for nothing
  const float k = std::min(1.f, 1080.f / std::max(1, std::min(app.fullW, app.fullH)));
  EGLint fmt = 0;
  eglGetConfigAttrib(app.dpy, app.cfg, EGL_NATIVE_VISUAL_ID, &fmt);
  ANativeWindow_setBuffersGeometry(w, (int)(app.fullW * k) & ~1, (int)(app.fullH * k) & ~1, fmt);
  app.srf = eglCreateWindowSurface(app.dpy, app.cfg, w, nullptr);
  if (app.srf == EGL_NO_SURFACE) return;
  eglMakeCurrent(app.dpy, app.srf, app.srf, app.ctx);
  eglSwapInterval(app.dpy, 1);
  eglQuerySurface(app.dpy, app.srf, EGL_WIDTH, &app.w);
  eglQuerySurface(app.dpy, app.srf, EGL_HEIGHT, &app.h);
  SAY("screen %dx%d, picture %dx%d, %.0f Hz", app.fullW, app.fullH, app.w, app.h, app.hz.load());
}

// ---- fingers, keys, gamepads -------------------------------------------------------------------------
static int macKey(int k) {  // the game asks for keys by the codes a Mac gives them
  static const uint8_t letter[] = {0, 11, 8, 2, 14, 3, 5, 4, 34, 38, 40, 37, 46, 45, 31, 35, 12, 15, 1, 17, 32, 9, 13, 7, 16, 6}, digit[] = {29, 18, 19, 20, 21, 23, 22, 26, 28, 25};
  if (k >= AKEYCODE_A && k <= AKEYCODE_Z) return letter[k - AKEYCODE_A];
  if (k >= AKEYCODE_0 && k <= AKEYCODE_9) return digit[k - AKEYCODE_0];
  switch (k) {
    case AKEYCODE_DPAD_UP: return 126;
    case AKEYCODE_DPAD_DOWN: return 125;
    case AKEYCODE_DPAD_LEFT: return 123;
    case AKEYCODE_DPAD_RIGHT: return 124;
    case AKEYCODE_SPACE: return 49;
    case AKEYCODE_ENTER: return 36;
    case AKEYCODE_TAB: return 48;
    case AKEYCODE_BACK: case AKEYCODE_ESCAPE: return 53;
    case AKEYCODE_SHIFT_LEFT: case AKEYCODE_SHIFT_RIGHT: return 128;
    case AKEYCODE_CTRL_LEFT: case AKEYCODE_CTRL_RIGHT: return 129;
    default: return -1;
  }
}
static int padButton(int k) {
  static const int b[] = {AKEYCODE_BUTTON_A, AKEYCODE_BUTTON_B, AKEYCODE_BUTTON_X, AKEYCODE_BUTTON_Y, AKEYCODE_BUTTON_L1, AKEYCODE_BUTTON_R1, AKEYCODE_BUTTON_THUMBL, AKEYCODE_BUTTON_THUMBR,
                          AKEYCODE_BUTTON_START, AKEYCODE_BUTTON_SELECT, AKEYCODE_DPAD_UP, AKEYCODE_DPAD_DOWN, AKEYCODE_DPAD_LEFT, AKEYCODE_DPAD_RIGHT, AKEYCODE_BUTTON_L2, AKEYCODE_BUTTON_R2};
  for (int i = 0; i < 16; i++)
    if (b[i] == k) return i;
  return -1;
}
// Writes down what an event means. False: it is none of ours, the system may have it.
static bool take(AInputEvent *e, std::vector<Note> &out) {
  const int src = AInputEvent_getSource(e);
  if (AInputEvent_getType(e) == AINPUT_EVENT_TYPE_KEY) {
    const int k = AKeyEvent_getKeyCode(e), act = AKeyEvent_getAction(e);
    if (act != AKEY_EVENT_ACTION_DOWN && act != AKEY_EVENT_ACTION_UP) return false;
    const bool down = act == AKEY_EVENT_ACTION_DOWN, pad = (src & AINPUT_SOURCE_GAMEPAD) == AINPUT_SOURCE_GAMEPAD || (src & AINPUT_SOURCE_JOYSTICK) == AINPUT_SOURCE_JOYSTICK;
    if (AKeyEvent_getRepeatCount(e)) return true;
    const int b = pad || k >= AKEYCODE_BUTTON_A ? padButton(k) : -1, c = b < 0 ? macKey(k) : -1;
    if (b >= 0) out.push_back({Note::BUTTON, b, down, {}});
    if (c >= 0) out.push_back({Note::KEY, c, down, {}});
    return b >= 0 || c >= 0;  // volume and the like are the system's
  }
  if (AInputEvent_getType(e) != AINPUT_EVENT_TYPE_MOTION) return false;
  if ((src & AINPUT_SOURCE_CLASS_JOYSTICK) == AINPUT_SOURCE_CLASS_JOYSTICK) {
    auto axis = [&](int a) {
      const float v = AMotionEvent_getAxisValue(e, a, 0);
      return fabsf(v) < .14f ? 0 : (v - (v > 0 ? .14f : -.14f)) / .86f;
    };
    const float hx = AMotionEvent_getAxisValue(e, AMOTION_EVENT_AXIS_HAT_X, 0), hy = AMotionEvent_getAxisValue(e, AMOTION_EVENT_AXIS_HAT_Y, 0);
    out.push_back({Note::STICKS, 0, (hy < -.5f ? 1 << 10 : 0) | (hy > .5f ? 1 << 11 : 0) | (hx < -.5f ? 1 << 12 : 0) | (hx > .5f ? 1 << 13 : 0),
                   {axis(AMOTION_EVENT_AXIS_X), -axis(AMOTION_EVENT_AXIS_Y), axis(AMOTION_EVENT_AXIS_Z), axis(AMOTION_EVENT_AXIS_RZ),
                    std::max(axis(AMOTION_EVENT_AXIS_LTRIGGER), axis(AMOTION_EVENT_AXIS_BRAKE)), std::max(axis(AMOTION_EVENT_AXIS_RTRIGGER), axis(AMOTION_EVENT_AXIS_GAS))}});
    return true;
  }
  if (!(src & AINPUT_SOURCE_CLASS_POINTER)) return false;
  const int32_t a = AMotionEvent_getAction(e), what = a & AMOTION_EVENT_ACTION_MASK;
  const size_t i = (size_t)((a & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT), n = AMotionEvent_getPointerCount(e);
  auto tell = [&](int how, size_t k) { out.push_back({Note::FINGER, AMotionEvent_getPointerId(e, k), how, {AMotionEvent_getX(e, k), AMotionEvent_getY(e, k)}}); };
  switch (what) {
    case AMOTION_EVENT_ACTION_DOWN:
    case AMOTION_EVENT_ACTION_POINTER_DOWN: tell(0, i); break;
    case AMOTION_EVENT_ACTION_MOVE:
      for (size_t k = 0; k < n; k++) tell(1, k);
      break;
    case AMOTION_EVENT_ACTION_UP:
    case AMOTION_EVENT_ACTION_POINTER_UP: tell(2, i); break;
    case AMOTION_EVENT_ACTION_CANCEL:
      for (size_t k = 0; k < n; k++) tell(3, k);
      break;
    default: break;
  }
  return true;
}
// The thread that listens. Android calls an app dead that leaves a touch or a key unanswered for five seconds, and a step of loading can take that long on a slow
// phone. So everything is taken out of the queue at once, and the game reads the notes when it has time.
static void *hear(void *) {
  ALooper *l = ALooper_prepare(ALOOPER_PREPARE_ALLOW_NON_CALLBACKS);
  {
    std::lock_guard<std::mutex> g(app.m);
    app.ear = l;
  }
  for (std::vector<Note> got;; got.clear()) {
    {
      std::lock_guard<std::mutex> g(app.m);
      if (app.queue != app.myQueue) {
        if (app.myQueue) AInputQueue_detachLooper(app.myQueue);
        if (app.queue) AInputQueue_attachLooper(app.queue, l, 1, nullptr, nullptr);
        app.myQueue = app.queue;
        app.cv.notify_all();
      }
    }
    if (app.myQueue)  // nobody else changes it
      for (AInputEvent *e = nullptr; AInputQueue_getEvent(app.myQueue, &e) >= 0;) {
        if (AInputQueue_preDispatchEvent(app.myQueue, e)) continue;
        AInputQueue_finishEvent(app.myQueue, e, take(e, got));
      }
    if (!got.empty()) {
      std::lock_guard<std::mutex> g(app.m);
      for (const Note &n : got) {  // where a finger or a stick has been on its way nobody asks later on, only where it is
        size_t i = app.notes.size();
        auto moves = [](const Note &q) { return q.what == Note::STICKS || (q.what == Note::FINGER && q.how == 1); };
        if (moves(n))
          while (i > 0 && moves(app.notes[i - 1]) && (app.notes[i - 1].what != n.what || app.notes[i - 1].id != n.id)) i--;
        if (moves(n) && i > 0 && moves(app.notes[i - 1]) && (n.what == Note::FINGER || app.notes[i - 1].how == n.how))
          app.notes[i - 1] = n;
        else
          app.notes.push_back(n);
      }
    }
    ALooper_pollOnce(-1, nullptr, nullptr, nullptr);
  }
}
// And what comes of a note, on the game's thread.
static void act(const Note &n) {
  auto press = [](unsigned bits, unsigned of) {
    gwPad.hits |= bits & ~gwPad.buttons;
    gwPad.buttons = (gwPad.buttons & ~of) | bits;
  };
  switch (n.what) {
    case Note::KEY:
      if (app.on) app.on({GwEvent::KEY, n.id, n.how != 0, 0, 0});
      break;
    case Note::BUTTON:
      gwPad.on = true;
      press(n.how ? 1u << n.id : 0, 1u << n.id);
      if (n.id >= 14) (n.id == 14 ? gwPad.lt : gwPad.rt) = (float)n.how;  // some only have triggers that are buttons
      break;
    case Note::STICKS:
      gwPad.on = true;
      gwPad.lx = n.v[0], gwPad.ly = n.v[1], gwPad.rx = n.v[2], gwPad.ry = n.v[3], gwPad.lt = n.v[4], gwPad.rt = n.v[5];
      press((unsigned)n.how, 15u << 10);
      break;
    case Note::FINGER:
      if (gwFinger) gwFinger(n.how, n.id, n.v[0] / (float)std::max(1, app.fullW), n.v[1] / (float)std::max(1, app.fullH));
      break;
  }
}

// ---- what the game asks for ------------------------------------------------------------------------------
static void sound();
// Everything that has happened since the last picture. Without a window, or while another app is in front, it does not return before that has changed.
void gwPump() {
  for (;;) {
    ANativeWindow *w;
    std::vector<Note> notes;
    bool wait, quit;
    {
      std::lock_guard<std::mutex> l(app.m);
      w = app.win;
      notes.swap(app.notes);
      quit = app.quit;
      wait = !w || !app.resumed;
    }
    if (app.turned.exchange(false) || w != app.mine) {
      loseWindow();
      if (w) takeWindow(w);
      std::lock_guard<std::mutex> l(app.m);
      app.mine = app.srf == EGL_NO_SURFACE ? nullptr : w;
      app.cv.notify_all();
      if (app.on) app.on({GwEvent::PLACE, 0, false, 0, 0});
    }
    for (const Note &n : notes) act(n);
    if (quit) {
      if (app.on) app.on({GwEvent::CLOSE, 0, false, 0, 0});
      return;
    }
    if (!wait) {
      app.gone = false;
      sound();
      ALooper_pollOnce(0, nullptr, nullptr, nullptr);  // the beat of the screen
      return;
    }
    if (!app.gone && app.on) app.on({GwEvent::AWAY, 0, false, 0, 0});
    app.gone = true;
    sound();
    ALooper_pollOnce(250, nullptr, nullptr, nullptr);
  }
}
bool gwOpen(int, int, const char *, void (*on)(const GwEvent &)) {
  app.on = on;
  if (!openEgl()) return false;
  gwLoadGL(proc, true);
  while (!app.mine && !app.quit) gwPump();
  return true;
}
void gwClose() {
  loseWindow();
  std::lock_guard<std::mutex> l(app.m);
  app.mine = nullptr;
  app.cv.notify_all();
}
void gwSize(int &w, int &h) { w = app.w, h = app.h; }
bool gwActive() { return app.resumed && app.focus; }
bool gwSeen() { return app.srf != EGL_NO_SURFACE; }
bool gwPointerInside() { return true; }
void gwGrab(bool) {}
void gwToggleFull() {}
bool gwFull() { return true; }
double gwHz() { return app.hz; }
// Hardly a phone's driver keeps to a swap interval above 1. So for every second or third beat the picture is held back here and handed over in the middle between
// two beats: far from both, no small delay can move it to the wrong one.
static void onBeat(long t, void *) {
  app.beat = (double)t * 1e-9;
  AChoreographer_postFrameCallback(AChoreographer_getInstance(), onBeat, nullptr);
}
void gwSwap() {
  if (app.srf == EGL_NO_SURFACE) return;
  if (app.every > 1 && app.beat > 0) {
    const double p = 1 / app.hz, t = gwNow(), grid = app.beat + .5 * p;
    app.due = std::max(app.due + p * app.every, t);
    app.due = grid + ceil((app.due - grid) / p - .25) * p;
    gwSleep(app.due - t);
  }
  if (!eglSwapBuffers(app.dpy, app.srf) && eglGetError() == EGL_CONTEXT_LOST) gwFail("The graphics chip was taken away.");
}
void gwSwapEvery(int n) { app.every = n; }
void gwRumble(float, float) {}
void gwIcon(const uint8_t *, int) {}
char gwKeyLabel(char c) { return c; }
bool gwWaits() { return true; }
void gwSetup() {}
void gwFail(const char *text) {
  __android_log_print(ANDROID_LOG_ERROR, "gridlock", "%s", text);
  _exit(1);
}
const uint8_t *gwPack(const char *name, size_t &n) {  // stored in the app as they are, so this is only a view into the file
  AAsset *a = AAssetManager_open(app.assets, !strcmp(name, "VOICES") ? "voices.pak" : "sounds.pak", AASSET_MODE_BUFFER);
  n = a ? (size_t)AAsset_getLength(a) : 0;
  return a ? (const uint8_t *)AAsset_getBuffer(a) : nullptr;
}

// ---- sound --------------------------------------------------------------------------------------------------
struct GwAudio {
  void (*fill)(void *, float *, float *, int);
  void *self;
  int rate;
  AAudioStream *s = nullptr;
  std::atomic<bool> lost{false};
  std::atomic<float> peak{0};
  std::vector<float> l, r;
};
static GwAudio *speaker = nullptr;
static aaudio_data_callback_result_t feed(AAudioStream *, void *p, void *out, int32_t n) {
  GwAudio &a = *(GwAudio *)p;
  float *o = (float *)out, top = 0;
  for (int32_t at = 0; at < n;) {
    const int k = std::min((int)a.l.size(), n - at);
    a.fill(a.self, a.l.data(), a.r.data(), k);
    for (int i = 0; i < k; i++) {
      *o++ = a.l[(size_t)i];
      *o++ = a.r[(size_t)i];
      top = std::max(top, std::max(fabsf(a.l[(size_t)i]), fabsf(a.r[(size_t)i])));
    }
    at += k;
  }
  if (top > a.peak.load(std::memory_order_relaxed)) a.peak = top;
  return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
static void lost(AAudioStream *, void *p, aaudio_result_t) { ((GwAudio *)p)->lost = true; }  // headphones out: opened again from the game's thread
static void openSpeaker(GwAudio &a) {
  AAudioStreamBuilder *b = nullptr;
  if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return;
  AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_FLOAT);
  AAudioStreamBuilder_setChannelCount(b, 2);
  AAudioStreamBuilder_setSampleRate(b, a.rate);  // the system turns it into what the speaker wants
  AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
  AAudioStreamBuilder_setDataCallback(b, feed, &a);
  AAudioStreamBuilder_setErrorCallback(b, lost, &a);
  if (AAudioStreamBuilder_openStream(b, &a.s) == AAUDIO_OK) {
    AAudioStream_setBufferSizeInFrames(a.s, AAudioStream_getFramesPerBurst(a.s) * 3);  // the mixer has work to do: three bursts never run dry
    AAudioStream_requestStart(a.s);
  } else
    a.s = nullptr;
  AAudioStreamBuilder_delete(b);
}
GwAudio *gwAudioStart(void (*fill)(void *, float *, float *, int), void *self, int rate) {
  GwAudio *a = new GwAudio;
  a->fill = fill;
  a->self = self;
  a->rate = rate;
  a->l.resize(1024);
  a->r.resize(1024);
  openSpeaker(*a);
  return speaker = a;
}
void gwAudioStop(GwAudio *a) {
  if (!a) return;
  if (a->s) {
    AAudioStream_requestStop(a->s);
    AAudioStream_close(a->s);
  }
  if (speaker == a) speaker = nullptr;
  delete a;
}
float gwAudioPeak() { return speaker ? speaker->peak.exchange(0) : 0; }
static void sound() {  // silent behind another app, and back after the headphones have gone
  if (!speaker) return;
  static bool still = false;
  if (speaker->lost.exchange(false)) {
    if (speaker->s) AAudioStream_close(speaker->s);
    speaker->s = nullptr;
    openSpeaker(*speaker);
    still = false;
  }
  if (app.gone != still && speaker->s) {
    still = app.gone;
    if (still)
      AAudioStream_requestPause(speaker->s);
    else
      AAudioStream_requestStart(speaker->s);
  }
}
