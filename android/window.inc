// The game's window on a phone. Included at the end of gridlock.cpp in place of the Cocoa one: starts the game, draws picture after picture, and gives fingers and
// gamepads to it. No mouse is caught, and instead of a timer in the graphics chip a watch over whole pictures decides how finely it draws.
static double now() { return gwNow(); }
#include "governor.inc"

struct Window {
  Held held;
  Governor gov;
  Pacer pace;
  bool quit = false, ready = false, fresh = true;
  int pw = 1, ph = 1, pictures = 0;
  double last = 0;

  void away() {
    held.none(game.in);
    touch.none();
    gamepad.none();
    front.press = false;
    if (ready && game.mode == Game::PLAY) {
      game.mode = Game::PAUSE;
      front.openPause();
    }
    if (ready) {  // nobody knows whether the system lets it live: written now, and going on afterwards
      saves.quit();
      saves.off = false;
    }
  }
  void event(const GwEvent &e) {
    if (e.type == GwEvent::PLACE) fresh = true;
    if (e.type == GwEvent::AWAY) away();
    if (e.type == GwEvent::CLOSE) quit = true;
    if (e.type == GwEvent::KEY && ready) {
      if (e.code == 53 && e.down && game.mode == Game::TITLE && front.page == Front::HOME) {  // "back" on the title leaves
        quit = true;
        return;
      }
      if (e.code != 53) gPad = gTouch = touch.on = false;  // a keyboard is there after all
      held.set(e.code, e.down, game.in);
    }
  }
  void place() {
    if (!fresh) return;
    fresh = false;
    gwSize(pw, ph);
  }
  void picture() {
    const double t0 = now();
    const float ms = last > 0 ? (float)(t0 - last) * 1000 : 16.7f;
    last = t0;
    place();
    pace.screen(gwHz());
    const float dt = pace.step(t0);  // in whole beats of the screen: the bare time between two pictures trembles, and everything that moves would tremble with it
    gamepad.frame(game.in, dt, game.mode);
    if (gPad) touch.on = false;
    const View v = game.advance(dt);
    game.mix();
    game.draw(v, dt, 0, pw, ph, R.scale);
    if (const int e = gov.every; game.mode == Game::PLAY || game.mode == Game::REPLAY) {
      gov.step(ms, (float)(now() - t0) * 1000, 1000.f / (float)std::max(30., gwHz()));
      R.scale = gov.scale, R.lite = gov.lite;
      if (e != gov.every) gwSwapEvery(gov.every);
    }
    static const bool log = true;
    if (static double t = 0, n = 0, cpu = 0; log) {
      n++;
      cpu += now() - t0;
      if (t0 - t > 5) {
        if (t > 0) fprintf(stderr, "%.0f pictures a second, processor %.1f ms, drawn at %.0f%%%s, every %d\n", n / (t0 - t), cpu / n * 1000, R.scale * 100, R.lite ? " lite" : "", gov.every);
        t = t0, n = cpu = 0;
      }
    }
    gwSwap();
    pictures++;
  }
  void loading(float k) {
    static double t0 = now(), said = -1;
    if (const double t = now(); t - said > .9 || said < 0) said = t, fprintf(stderr, "loading %.0f%% after %.1f s\n", k * 100, t - t0);
    gwPump();
    place();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    gwSwap();
    if (quit) _exit(0);
  }
  void run();
};
static Window window;
void Window::run() {
  gTouch = touch.on = true;
  gwFinger = [](int what, int id, float x, float y) {
    if (!window.ready) return;
    x *= ink.W, y *= ink.H;
    const int m = game.mode;
    if (what == 0)
      touch.down(id, x, y, m);
    else if (what == 1)
      touch.move(id, x, y, m);
    else
      touch.up(id, m, what == 3);
  };
  if (!gwOpen(0, 0, "Gridlock '02", [](const GwEvent &e) { window.event(e); })) gwFail("This device has no OpenGL ES 3.1.");
  R.tier = 0;
  R.budget = 1e9f;  // see governor.inc
  const double t0 = now();
  saves.open(Saves::folder());
  game.init([this](float k) { loading(k); });
  game.warm(0, pw, ph, 1, [this](float k) { loading(.95f + .05f * k); });
  fprintf(stderr, "loaded in %.1f s\n", now() - t0);
  game.in = Input();
  R.scale = gov.scale;
  gov.every = gov.least = gwHz() > 100 ? 2 : 1;
  gwSwapEvery(gov.every);
  ready = true;
  snd.start();
  while (!quit && !front.quit) {
    gwPump();
    if (quit) break;
    ears.away = !gwActive();
    if (!gwSeen()) continue;
    if (!gwActive() && game.mode == Game::PLAY) away();
    picture();
  }
  saves.quit();
  snd.stop();
  gwClose();
  W.shut();
}
void gridlockMain() { window.run(); }
