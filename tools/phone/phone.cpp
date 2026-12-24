// Runs the Android app itself (android/app.cpp and window.inc, not a copy) on Linux and treats it as Android does: starts it with the phone held upright, turns it,
// takes the screen away and gives it back, pulls out the headphones, taps, swipes, plugs in a gamepad, and ends it. Prints what went wrong. See phone.sh.
#include "../../gridlock.cpp"
#include <map>
namespace lab {
#include "../lab/png.inc"
}
#include "system.inc"
extern "C" void ANativeActivity_onCreate(ANativeActivity *, void *, size_t);

namespace phone {
static ANativeActivity act;
static ANativeActivityCallbacks cb;
static AInputQueue *queue = nullptr;
static int bad = 0;
static bool ok(bool good, const char *f, ...) {
  char b[512];
  va_list v;
  va_start(v, f);
  vsnprintf(b, sizeof b, f, v);
  va_end(v);
  say("%s %s", good ? "ok   " : "WRONG", b);
  bad += !good;
  return good;
}
static void send(AInputEvent *e) {
  {
    std::lock_guard<std::mutex> g(queue->m);
    queue->ev.push_back(e);
  }
  if (ALooper *l = queue->at) l->cv.notify_all();
}
static std::vector<AInputEvent::P> held;
static void finger(int what, int id, float fx, float fy) {  // 0 down, 1 move, 2 up, 3 taken away by the system; shares of the screen
  AInputEvent *e = new AInputEvent;
  e->type = AINPUT_EVENT_TYPE_MOTION, e->source = AINPUT_SOURCE_TOUCHSCREEN;
  size_t i = 0;
  while (i < held.size() && held[i].id != id) i++;
  if (i == held.size()) held.push_back({id, 0, 0});
  if (what < 2) held[i].x = fx * W, held[i].y = fy * H;
  e->p = held;
  const int ix = (int)i << AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
  e->action = what == 1 ? AMOTION_EVENT_ACTION_MOVE : held.size() == 1 ? (what ? AMOTION_EVENT_ACTION_UP : AMOTION_EVENT_ACTION_DOWN) : (what ? AMOTION_EVENT_ACTION_POINTER_UP : AMOTION_EVENT_ACTION_POINTER_DOWN) | ix;
  if (what == 3) e->action = AMOTION_EVENT_ACTION_CANCEL;
  if (what > 1) held.erase(held.begin() + i);
  send(e);
}
static void key(int code, int source = AINPUT_SOURCE_KEYBOARD) {
  for (int a : {AKEY_EVENT_ACTION_DOWN, AKEY_EVENT_ACTION_UP}) {
    AInputEvent *e = new AInputEvent;
    e->type = AINPUT_EVENT_TYPE_KEY, e->source = source, e->action = a, e->key = code;
    send(e);
    gwSleep(.05);
  }
}
static void stick(float lx, float ly) {
  AInputEvent *e = new AInputEvent;
  e->type = AINPUT_EVENT_TYPE_MOTION, e->source = AINPUT_SOURCE_JOYSTICK, e->action = AMOTION_EVENT_ACTION_MOVE;
  e->p.push_back({0, 0, 0});
  e->axis[AMOTION_EVENT_AXIS_X] = lx, e->axis[AMOTION_EVENT_AXIS_Y] = ly;
  send(e);
}
static bool until(const std::function<bool()> &f, double most) {
  for (const double t = gwNow(); gwNow() - t < most; gwSleep(.01))
    if (f()) return true;
  return false;
}
static int shown() { return ::window.pictures; }
static void frames(int n) {
  const int a = shown();
  until([&] { return shown() >= a + n; }, 60);
}
static void tap(float fx, float fy) {
  finger(0, 0, fx, fy);
  frames(2);
  finger(2, 0, fx, fy);
  frames(2);
}
static bool heard(const char *s) {
  std::lock_guard<std::mutex> g(saidLock);
  return said.find(s) != std::string::npos;
}
static float took(const std::function<void()> &f) {
  const double a = gwNow();
  f();
  return (float)(gwNow() - a) * 1000;
}
static void window(bool on) {
  if (on)
    cb.onNativeWindowCreated(&act, newWindow());
  else {
    const float ms = took([] { cb.onNativeWindowDestroyed(&act, (ANativeWindow *)(uintptr_t)xw); });
    endWindow();
    ok(ms < 1500, "the screen was let go of in %.0f ms", ms);
  }
}
static void live() {
  static std::string home = std::string(getcwd(nullptr, 0)) + "/work/phone/data";
  act.callbacks = &cb, act.env = java::env(), act.clazz = (jobject)1, act.internalDataPath = home.c_str(), act.sdkVersion = 34;
  mkdir(act.internalDataPath, 0700);
  const int w = W, h = H;
  std::swap(W, H);  // upright
  ANativeActivity_onCreate(&act, nullptr, 0);
  cb.onResume(&act);
  cb.onInputQueueCreated(&act, queue = new AInputQueue);
  window(true);
  cb.onWindowFocusChanged(&act, 1);
  gwSleep(.4);
  W = w, H = h;
  cb.onNativeWindowResized(&act, (ANativeWindow *)(uintptr_t)xw);
  // whoever touches the screen while the city is being built gets no answer yet, but Android has to get one, or it calls the app dead
  float worst = 0;
  const bool there = until(
      [&] {
        finger(0, 0, .98f, .02f);
        finger(3, 0, 0, 0);
        worst = std::max(worst, took([] { until([] { return queue->idle(); }, 60); }));
        return heard("loaded in");
      },
      900);
  if (!ok(there, "loaded")) return;
  ok(worst < 250, "a touch while it loads is answered within %.0f ms", worst);
  frames(4);
  ok(bw > bh, "the picture is wide after the phone was turned: %dx%d", bw, bh);
  ok(picture("phone_title") > 8, "the title is not black");
  ok(until([] { return gSpeaker.peak > .01f; }, 20), "music plays, peak %.2f", gSpeaker.peak.load());
  // a new game with the finger
  auto press = [&](const char *word) {  // a line of the menu
    const auto it = front.items();
    for (size_t i = 0; i < it.size(); i++)
      if (strstr(it[i].first, word))
        for (const auto &q : front.spots)
          if (q.id == (int)i) {
            tap((q.x + q.w * .5f) / ink.W, (q.y + q.h * .5f) / ink.H);
            return true;
          }
    return false;
  };
  ok(press("NEW") || press("CONTINUE") || press("PLAY"), "the title offers to play");
  if (!ok(until([] { return game.mode == Game::PLAY; }, 60), "a tap starts the game")) picture("phone_stuck");
  frames(20);
  picture("phone_street");
  // a new game begins on foot: walk, look round, then onto the board, push and step off
  auto pad = [&](float dx, float dy) { tap((ink.W - dx) / ink.W, (ink.H - dy) / ink.H); };
  until([] { return !missions.talking(); }, 20);
  ok(hero.mode == PM_FOOT, "a new game begins on foot");
  const vec3 at = hero.p;
  finger(0, 0, .14f, .72f);
  finger(1, 0, .14f, .52f);
  frames(30);
  finger(0, 1, .7f, .4f);
  const float yaw = mcam.yaw;
  for (int i = 1; i <= 8; i++) finger(1, 1, .7f + .02f * i, .4f), frames(1);
  picture("phone_walk");
  finger(2, 1, 0, 0);
  finger(2, 0, 0, 0);
  ok(len(hero.p - at) > .5f, "walked %.1f m with the stick", len(hero.p - at));
  ok(fabsf(mcam.yaw - yaw) > .1f, "looked round by %.0f degrees", (mcam.yaw - yaw) * 57.3f);
  pad(player.nearVeh >= 0 ? 436 : 336, 92);
  ok(until([] { return hero.mode == PM_BOARD; }, 20), "onto the board");
  frames(12);
  const vec3 start = hero.p;
  for (int i = 0; i < 3; i++) pad(266, 104), frames(8);
  ok(hero.mode == PM_BOARD && len(hero.p - start) > .5f, "rolled %.1f m on the board", len(hero.p - start));
  picture("phone_board");
  pad(372, 184);
  ok(until([] { return hero.mode == PM_FOOT; }, 20), "stepped off");
  frames(12);
  // back button
  key(AKEYCODE_BACK);
  ok(until([] { return game.mode == Game::PAUSE; }, 10), "BACK pauses");
  frames(3);
  picture("phone_pause");
  key(AKEYCODE_BACK);
  ok(until([] { return game.mode == Game::PLAY; }, 10), "BACK goes on");
  // another app in front, twice: once only for a moment, once with the screen taken away
  cb.onWindowFocusChanged(&act, 0);
  frames(3);
  ok(game.mode == Game::PAUSE, "something in front of the game pauses it");
  cb.onWindowFocusChanged(&act, 1);
  const float ms = took([] { cb.onPause(&act); });
  ok(ms < 100, "onPause came back after %.0f ms", ms);
  window(false);
  gwSleep(.3);
  const int n0 = shown();
  const long s0 = gSpeaker.samples;
  gwSleep(1);
  ok(shown() == n0, "no pictures behind another app (%d)", shown() - n0);
  ok(gSpeaker.samples == s0, "no sound behind another app");
  window(true);
  cb.onResume(&act);
  cb.onWindowFocusChanged(&act, 1);
  frames(4);
  ok(shown() > n0 + 2 && picture("phone_back") > 8, "pictures again");
  ok(gSpeaker.samples > s0, "sound again");
  ok(game.mode == Game::PAUSE, "still paused");
  ok(press("RESUME") && until([] { return game.mode == Game::PLAY; }, 10), "a tap on RESUME goes on");
  // headphones out
  const long o0 = gSpeaker.opened;
  AAudioStream *s = gSpeaker.s;
  s->on = false;
  s->b.error(s, s->b.eu, AAUDIO_ERROR_DISCONNECTED);
  ok(until([&] { return gSpeaker.opened > o0; }, 5), "sound is opened again after the headphones have gone");
  // the system tears the window down and puts up a new one in the same process, as after a change of the language
  {
    const int seen = shown();
    const vec3 was = hero.p;
    cb.onPause(&act);
    window(false);
    cb.onInputQueueDestroyed(&act, queue);
    cb.onDestroy(&act);
    static ANativeActivity second = act;
    static ANativeActivityCallbacks fresh{};
    second.callbacks = &fresh;
    ANativeActivity_onCreate(&second, nullptr, 0);
    cb = fresh, act.callbacks = &cb;
    cb.onResume(&act);
    cb.onInputQueueCreated(&act, queue = new AInputQueue);
    window(true);
    cb.onWindowFocusChanged(&act, 1);
    frames(4);
    ok(shown() > seen + 2 && game.mode == Game::PAUSE && len(hero.p - was) < 3, "a new window, the same game");
    ok(press("RESUME") && until([] { return game.mode == Game::PLAY; }, 10), "and it goes on");
  }
  // the queue of touches is replaced
  cb.onInputQueueDestroyed(&act, queue);
  cb.onInputQueueCreated(&act, queue = new AInputQueue);
  // gamepad
  const vec3 b = hero.p;
  stick(0, -1);
  frames(20);
  ok(len(hero.p - b) > .4f && !gTouch, "walked %.1f m with a gamepad, buttons on the screen are gone", len(hero.p - b));
  picture("phone_pad");
  stick(0, 0);
  frames(2);
  key(AKEYCODE_BUTTON_START, AINPUT_SOURCE_GAMEPAD);
  ok(until([] { return game.mode == Game::PAUSE; }, 10), "START pauses");
  frames(3);
  key(AKEYCODE_BUTTON_B, AINPUT_SOURCE_GAMEPAD);
  ok(until([] { return game.mode == Game::PLAY; }, 10), "B goes on");
  finger(0, 0, .6f, .4f);
  finger(2, 0, .6f, .4f);
  frames(3);
  ok(gTouch, "a finger brings the buttons back");
  say("worst sound callback %.2f ms, drawn at %.0f%%, lite %d, every %d", gSpeaker.worst.load(), R.scale * 100, R.lite, ::window.gov.every);
  ok(until([] { return queue->idle(); }, 1), "every touch was answered");
  // the end: the system closes the app in the middle of the game
  cb.onPause(&act);
  window(false);
  cb.onInputQueueDestroyed(&act, queue);
  say(bad ? "%d THINGS WRONG" : "all good", bad);
  java::finishing = true;
  cb.onDestroy(&act);  // does not come back
}
// Phones that do not exist: milliseconds the graphics chip needs for a full picture and for what does not depend on its size, the processor, and how much hotter and
// slower it gets. The pictures wait in line for the screen as they do on a real one.
static void govern() {
  struct { const char *name; float full, fixed, cpu, hz, hot; } P[] = {{"flagship, 120 Hz", 9, 2, 6, 120, 1},  {"good, 60 Hz", 17, 3, 9, 60, 1},  {"middling, 60 Hz", 30, 4, 12, 60, 1}, {"weak, 60 Hz", 70, 8, 17, 60, 1},
                                                                       {"slow processor", 14, 3, 21, 60, 1}, {"90 Hz", 16, 3, 9, 90, 1},     {"good one that gets hot", 17, 3, 9, 60, 1.9f}, {"hopeless", 200, 12, 40, 60, 1}};
  for (auto &p : P) {
    Governor g;
    g.every = g.least = p.hz > 100 ? 2 : 1;
    const float beat = 1000 / p.hz;
    Rng r{7};
    double t = 0, chip = 0, line[2] = {}, last = 0;
    int n = 0, late = 0, changes = 0, all = 0, lateAll = 0;
    printf("%-24s", p.name);
    for (double mark : {5., 20., 60., 300., 900.}) {
      while (t < mark * 1000) {
        const float heat = 1 + (p.hot - 1) * smooth(60, 240, (float)t * .001f), busy = 1 + .16f * sinf((float)t / 9000) + .06f * r.r(-1, 1);
        const float cpu = p.cpu * heat * busy * (g.lite ? .85f : 1), gpu = (p.full * g.scale * g.scale + p.fixed) * (g.lite ? .78f : 1) * heat * busy;
        t = std::max(t, line[n & 1]) + cpu;  // two pictures may be on their way
        chip = std::max(chip, t) + gpu;
        double show = std::max(ceil(chip / beat) * beat, last + beat * g.every);
        const float ms = (float)(show - last);
        line[n & 1] = show, last = show, n++;
        const auto a = std::make_tuple(g.scale, g.lite, g.every);
        const bool miss = ms > beat * g.every * 1.35f;
        g.step(ms, cpu, beat);
        const bool c = a != std::make_tuple(g.scale, g.lite, g.every);
        if (t > 60000) all++, lateAll += miss, changes += c;
      }
      printf("  %3.0fs: %3.0f%%%s/%.0f", mark, g.scale * 100, g.lite ? "L" : " ", p.hz / g.every);
    }
    (void)late;
    printf("   after a minute: %d changes, %.1f%% late\n", changes, 100.f * lateAll / all);
  }
}
}  // namespace phone

int main(int n, char **a) {
  if (n > 1 && !strcmp(a[1], "govern")) return phone::govern(), 0;
  phone::t0 = gwNow();
  phone::out = fdopen(dup(1), "w");
  if (const char *z = getenv("PHONE_SIZE")) sscanf(z, "%dx%d", &phone::W, &phone::H);
  XInitThreads();
  phone::x = XOpenDisplay(nullptr);
  if (!phone::x) gwFail("no X server: Xvfb :9 -screen 0 1700x1000x24 &  and DISPLAY=:9");
  phone::live();
  return 1;
}
