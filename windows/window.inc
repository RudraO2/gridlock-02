// The game's window on Windows. Included at the end of gridlock.cpp in place of the Cocoa one, and does the same things.
static double now() { return gwNow(); }

struct Window {
  Held held;
  Pacer pace;
  bool quit = false, ready = false, fresh = true, grabbed = false, busy = false, menus = true;
  int pw = 1, ph = 1;
  float scale = 1;
  double hidden = 0, touched = 0;

  void grab(bool on) {
    if (on == grabbed) return;
    grabbed = on;
    gwGrab(on);
  }
  // The player has gone elsewhere: nothing stays pressed, the pointer is free and the street waits.
  void away() {
    held.none(game.in);
    gamepad.none();
    front.press = false;
    grab(false);
    if (ready && game.mode == Game::PLAY) {
      game.mode = Game::PAUSE;
      front.openPause();
    }
  }
  // ALT F4 in the middle of a ride is asked for twice.
  bool sure() {
    if (!ready || (game.mode != Game::PLAY && game.mode != Game::REPLAY)) return true;
    if (game.mode == Game::REPLAY) game.endReplay();
    away();
    front.sel = (int)front.items().size() - 1;
    front.asked = true;
    return false;
  }
  void leave() {
    static bool done = false;
    if (done) return;
    done = true;
    saves.quit();
    grab(false);
    gwClose();
    snd.stop();
    W.shut();
  }
  static void labels() {
    for (int i = 0; i < 26; i++) ink.label[i] = gwKeyLabel((char)('A' + i));
  }
  // The picture in the taskbar: a cab-yellow plate with the name on it.
  static void icon() {
    const int N = 256;
    std::vector<uint8_t> px((size_t)N * N * 4, 0);
    CGContextRef g = CGBitmapContextCreate(px.data(), N, N, 8, N * 4, CGColorSpaceCreateDeviceRGB(), kCGImageAlphaPremultipliedLast);
    CGContextScaleCTM(g, N / 512.f, N / 512.f);
    Paint p{g, 512, 512};
    p.fill(0xfbb51c, 0, 0, 512, 512);
    for (int i = 0; i < 23; i++)
      for (int j = 0; j < 2; j++) p.fill((i + j) % 2 ? 0xf7f0de : 0x14131a, i * 23.f, 52 + j * 23.f, 23.5f, 23.5f);
    p.text("GRID", F_IMPACT, 236, 256, 392, 0x14131a, 430);
    p.text("LOCK", F_IMPACT, 236, 256, 212, 0x14131a, 430);
    p.disc(0xe5361f, 408, 92, 100, 88);
    p.text("'02", F_MARK, 150, 404, 94, 0xffffff, 160, 0, 0x14131a, 13, .12f);
    CGContextRelease(g);
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {  // round corners
        const float R = 52, dx = std::max(0.f, fabsf(x + .5f - N * .5f) - (N * .5f - R)), dy = std::max(0.f, fabsf(y + .5f - N * .5f) - (N * .5f - R));
        const float k = sat(R - sqrtf(dx * dx + dy * dy) + .5f);
        for (int c = 0; c < 4; c++) px[((size_t)y * N + x) * 4 + c] = (uint8_t)(px[((size_t)y * N + x) * 4 + c] * k);
      }
    gwIcon(px.data(), N);
  }
  float notch = 0;
  void event(const GwEvent &e) {
    if (e.type == GwEvent::PLACE) {
      fresh = true;
      return;
    }
    if (e.type == GwEvent::TICK) {
      if (ready) picture();
      return;
    }
    if (e.type == GwEvent::METER) {
      meter = !meter;
      return;
    }
    if (e.type == GwEvent::CLOSE) {
      if (e.code == 2) {
        leave();
        return;
      }
      quit |= e.code == 1 ? sure() : true;
      return;
    }
    if (e.type == GwEvent::AWAY) {
      away();
      return;
    }
    touched = now();
    if (!ready) return;
    Input &in = game.in;
    static const bool log = getenv("GRIDLOCK_STATS") != nullptr;
    if (log && (e.type == GwEvent::KEY || e.type == GwEvent::LEFT || e.type == GwEvent::RIGHT))
      fprintf(stderr, "%.2f input type %d code %d %s, mode %d\n", now(), (int)e.type, e.code, e.down ? "down" : "up", (int)game.mode);
    if (e.type == GwEvent::KEY || e.type == GwEvent::LEFT || e.type == GwEvent::RIGHT) gPad = false;  // back at the keyboard
    if (e.type == GwEvent::KEY) {
      held.set(e.code, e.down, in);
      return;
    }
    if (e.type == GwEvent::LEFT && !e.down) held.set(SRC_LEFT, false, in);
    if (e.type == GwEvent::RIGHT && !e.down) held.set(SRC_RIGHT, false, in);
    if (e.type == GwEvent::LOOK) {
      in.mx += e.x;
      in.my += e.y;
      return;
    }
    if (game.mode == Game::TITLE || game.mode == Game::PAUSE) {  // the menus and the map follow the pointer
      if (e.type == GwEvent::WHEEL)
        front.wheel += e.y;
      else
        front.point(e.x, e.y);
      if (e.type == GwEvent::LEFT) {
        if (!e.down) front.click = front.press;
        front.press = e.down;
      }
      return;
    }
    if (e.type == GwEvent::WHEEL) {  // a notch is a weapon; a touchpad sends crumbs of one
      notch += e.y;
      in.wheel += (int)notch;
      notch -= (int)notch;
      return;
    }
    if (e.type == GwEvent::LEFT && e.down) {
      if (grabbed)
        held.set(SRC_LEFT, true, in);
      else if (game.mode == Game::PLAY)
        grab(true);  // the first click only takes hold of the mouse
    }
    if (e.type == GwEvent::RIGHT && e.down && grabbed) held.set(SRC_RIGHT, true, in);
  }
  void place() {
    int w = pw, h = ph;
    gwSize(w, h);
    if (!fresh && w == pw && h == ph) return;
    fresh = false;
    pw = w;
    ph = h;
    scale = std::min(1.f, 1700.f / pw);
    pace.screen(gwHz());
    R.budget = (float)std::min(13.5, 1000 / pace.hz * (pace.hz > 90 ? 1.62 : .82));
  }
  void show() {
    double t = now();
    const double due = t + pace.wait(t);
    if (due > t) {
      glFlush();
      if (t = now(); t < due) gwSleep(due - t);
      t = now();
    }
    gwSwap();
    pace.shown(t, now());
  }
  void picture() {
    if (busy) return;
    busy = true;
    const double t0 = now();
    const float dt = pace.step(t0);
    place();
    gamepad.frame(game.in, dt, game.mode);
    if (gPad) touched = t0;
    const View v = game.advance(dt);
    const double t1 = now();
    game.mix();
    const double t2 = now();
    game.draw(v, dt, 0, pw, ph, scale * R.scale);
    static const bool log = getenv("GRIDLOCK_STATS") != nullptr;
    if (const double t3 = now(); log && t3 - t0 > .02)
      fprintf(stderr, "HITCH %.1f ms: game %.1f, sound %.1f, drawing %.1f\n", (t3 - t0) * 1000, (t1 - t0) * 1000, (t2 - t1) * 1000, (t3 - t2) * 1000);
    const float cpu = (float)(now() - t0) * 1000;
    pace.cost(std::max(cpu, R.gpuMs));
    if (meter) reading();
    show();
    stats(cpu, t0);
    busy = false;
  }
  // F3: pictures a second, the slowest of the last second as a rate, and what a picture costs the processor and the graphics chip.
  bool meter = true;
  struct {
    double t0 = 0, last = 0;
    int n = 0;
    float cpu = 0, top = 0;
    std::string line = "...";
    bool good = true;
  } m;
  void reading() {
    ink.begin(0, pw, ph);
    const float w = 14 + 6.6f * m.line.size();
    ink.box(ink.W * .5f - w * .5f, 3, w, 21, 4, Ink::C(0x000000, .72f));
    ink.text(FN_CAPS, 15, ink.W * .5f, 19, Ink::C(m.good ? 0x7be08a : 0xffb030), m.line, 0);
    ink.flush();
  }
  void stats(float cpu, double t0) {
    static const bool log = getenv("GRIDLOCK_STATS") != nullptr;
    const double t = now();
    if (m.last > 0) m.top = std::max(m.top, (float)(t - m.last) * 1000);
    m.last = t;
    m.n++;
    m.cpu += cpu;
    if (t - m.t0 < 1) return;
    const float fps = (float)(m.n / (t - m.t0));
    m.good = fps > pace.hz / pace.each * .95f;
    m.line = fmt("%.0f FPS   LOW %.0f   CPU %.1f   GPU %.1f MS   %dP", fps, 1000 / std::max(1.f, m.top), m.cpu / m.n, R.gpuMs, R.H);
    if (log) {
      fprintf(stderr, "%s, longest %.1f ms, driver vsync %d, own timer %d, mode %d, sound %.2f, at %.0f %.0f, %.0f km/h, hour %.1f\n", m.line.c_str(), m.top, gwWaits(),
              pace.loose, (int)game.mode, gwAudioPeak(), hero.p.x, hero.p.z, len(hero.v) * 3.6f, gEnv.hour);
      fflush(stderr);
    }
    m.t0 = t;
    m.n = 0;
    m.cpu = m.top = 0;
  }
  void loading(float k) {
    gwPump();
    place();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    gwSwap();
    if (quit) {
      leave();
      exit(0);
    }
  }
  void run();
};
static Window window;
void Window::run() {
  if (!gwOpen(0, 0, "Gridlock '02", [](const GwEvent &e) { window.event(e); }))
    gwFail("OpenGL 4.1 is not available on this PC. Please update the graphics driver.");
  icon();
  labels();
  const double t0 = now();
  saves.open(Saves::folder());
  game.init([this](float k) { loading(k); });
  game.warm(0, pw, ph, scale, [this](float k) { loading(.95f + .05f * k); });
  fprintf(stderr, "loaded in %.1f s\n", now() - t0);
  fflush(stderr);
  game.in = Input();
  held.none(game.in);
  ready = true;
  picture();
  snd.start();
  while (!quit && !front.quit) {
    gwPump();
    const bool m0 = menus;
    menus = game.mode == Game::TITLE || game.mode == Game::PAUSE;
    if (menus)
      grab(false);
    else if (m0) {
      front.press = false;
      if (gwActive() && gwPointerInside()) grab(true);
    }
    if (menus != m0) labels();  // back in the street the mouse looks around again
    const bool here = gwActive(), see = gwSeen();
    ears.away = !here || (hidden > 0 && now() - hidden > 1);
    if (!here) away();
    R.dozing = !see || !here || (game.mode == Game::PAUSE && now() - touched > 15);
    if (see) {
      hidden = 0;
      if (R.dozing) gwSleep(.04);
      picture();
    } else {
      const double t = now();
      if (hidden == 0) hidden = t;
      if (t - hidden > 1) away();
      gwSleep(.05);
      static int n = 0;
      if (++n % 10 == 0) picture();
    }
  }
  leave();
}

int main() {
  gwSetup();
  window.run();
  return 0;
}
