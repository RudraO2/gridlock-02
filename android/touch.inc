// Playing with the fingers. The left thumb has a stick wherever it lands, the right one looks around and presses the buttons that make sense just now; every key
// cap the game draws in a hint can be tapped, and so can menus, the map and the counter of a shop. All of it ends up in the same Input as a keyboard. Positions
// are in canvas units, 720 to the height of the picture. Nothing here asks the phone for anything, so the test rig plays it too (tools/lab, touch).
struct Touch {
  enum What { NONE, STICK, LOOK, PAD, MENU, WHEEL };
  enum Kind { HOLD, TOGGLE, SHOOT, FLICK };  // SHOOT: hold, and moving the finger aims. FLICK: hold, and the direction it is let go in picks a trick
  struct Pad {
    int key, icon;
    const char *name;
    float x, y, r;
    int kind;
  };  // x, y: the middle
  struct Finger {
    int id = -1, what = NONE, pad = -1;
    vec2 p0, p, q;
    float t = 0;
  };  // p0: where it came down, p: where it is, q: where it was in the last picture
  Finger f[10];
  std::vector<Pad> pad;
  bool on = false, aim = false, duck = false;
  bool was[K_COUNT] = {};
  int pulse[K_COUNT] = {}, trick = -1;
  float trickT = 0, rim = 0, pinch = 0, used = 99, alpha = 1;
  vec2 stick;
  float loadT = 0;
  int mode = 1;

  static float dist(vec2 a, vec2 b) { return sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y)); }
  void tap(int k) { pulse[k] = 3; }
  Finger *finger(int id) {
    for (Finger &q : f)
      if (q.id == id) return &q;
    return nullptr;
  }
  static int keyOf(const std::string &c) {
    static const std::pair<const char *, int> k[] = {{"F", K_ENTER}, {"E", K_ACT},     {"Z", K_REPLAY}, {"SPACE", K_OLLIE}, {"ESC", K_PAUSE}, {"W", K_UP},   {"S", K_DOWN},   {"A", K_LEFT},
                                                    {"D", K_RIGHT}, {"T", K_T},       {"M", K_METHOD}, {"R", K_RESET},     {"G", K_BOARD},   {"Q", K_Q},    {"TAB", K_HELP}, {"C", K_CAM},
                                                    {"B", K_MUSIC}, {"P", K_PAUSE},   {"H", K_HORN},   {"J", K_KICK},      {"K", K_HEEL},    {"V", K_V},    {"X", K_X},      {"SHIFT", K_MANUAL}};
    for (auto &q : k)
      if (c == q.first) return q.second;
    return -1;
  }
  static bool pointed(int mode) { return mode != 1 && mode != 2; }  // title, pause and map: the finger is a mouse

  // ---- which buttons there are ----
  void layout(const Snap &s) {
    pad.clear();
    if (pointed(mode)) {
      if (front.page != Front::HOME) pad.push_back({K_PAUSE, -1, "", ink.W - 52, 52, 30, HOLD});  // out of a page of the menu, or of the map
      return;
    }
    if (missions.talking() || places.busy() || hero.dead || hero.busted) return;
    const float W = ink.W, H = ink.H;
    auto add = [&](int key, int icon, const char *name, float dx, float dy, float r, int kind = HOLD) { pad.push_back({key, icon, name, W - dx, H - dy, r, kind}); };
    const int m = s.mode, w = hero.weapon;
    if (m == PM_FOOT) {
      const bool gun = deadly(w);
      add(K_FIRE, gunIcon(w), "", 128, 236, 60, SHOOT);
      if (gun)
        add(K_AIM, -1, "", 262, 292, 42, TOGGLE);
      else
        add(K_AIM, -1, "GUARD", 262, 292, 42);  // held, not switched: fists that go up at the right moment parry
      add(K_OLLIE, -1, "JUMP", 104, 92, 48);
      add(K_X, -1, "DUCK", 224, 86, 38, TOGGLE);
      if (gun && ARMS[w].mag && hero.clip[w] < std::min(ARMS[w].mag, hero.ammo[w])) add(K_RESET, -1, "LOAD", 262, 188, 36);
      if (!gun) add(K_HEEL, -1, "KICK", 262, 188, 38);
      if (player.nearVeh >= 0) add(K_ENTER, IC_CAR, "", 336, 104, 44);
      if (player.board) add(K_BOARD, IC_BOARD, "", player.nearVeh >= 0 ? 436 : 336, 92, 36);
    } else if (m == PM_CAR || m == PM_BIKE) {
      const Vehicle *c = hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
      const int cls = c ? c->s().cls : VC_CAR;
      if (cls == VC_HELI) {  // the stick leans it
        add(K_OLLIE, -1, "UP", 108, 176, 62);
        add(K_MANUAL, -1, "DOWN", 176, 66, 48);
      } else {
        add(K_UP, -1, cls == VC_BICYCLE ? "PEDAL" : "GAS", 108, 132, 66);
        add(K_DOWN, -1, cls == VC_BOAT ? "ASTERN" : "BRAKE", 254, 100, 52);
        if (cls == VC_BICYCLE) {
          add(K_OLLIE, -1, "HOP", 112, 290, 48);
          add(K_KICK, -1, "TRICK", 236, 238, 44, FLICK);
          add(K_MANUAL, -1, "MANUAL", 372, 176, 38);
        } else {
          if (cls != VC_BOAT) add(K_OLLIE, -1, cls == VC_CAR ? "DRIFT" : "SLIDE", 112, 290, 46);
          if (cls == VC_MOTO) add(K_MANUAL, -1, "WHEELIE", 372, 176, 38);
          add(K_HORN, -1, c && patrol(c->kind) ? "SIREN" : "HORN", 350, 262, 32);
        }
      }
      add(K_ENTER, -1, "OUT", 372, 84, 36);
      if (Player::oneHanded(w) && hero.ammo[w] > 0 && cls != VC_BICYCLE) add(K_FIRE, gunIcon(w), "", 236, 222, 46, SHOOT);
    } else if (m == PM_BOARD) {
      add(K_OLLIE, IC_BOARD, "", 118, 128, 68, FLICK);
      add(K_UP, -1, "PUSH", 266, 104, 52);
      add(K_INDY, -1, "GRAB", 112, 288, 42);
      add(K_MANUAL, -1, "MANUAL", 226, 234, 42);
      add(K_DOWN, -1, "BRAKE", 384, 92, 38);
      add(K_BOARD, IC_WALK, "", 372, 184, 34);
    } else if (m == PM_CHUTE) {
      if (s.wing <= 0)
        add(K_OLLIE, -1, "OPEN", 118, 140, 66);
      else
        add(K_ENTER, -1, "LET GO", 112, 96, 46);
    } else if (m == PM_SEAT) {
      add(K_ACT, -1, "GET OFF", 118, 130, 56);
    } else if (m == PM_SWIM) {
      add(K_MANUAL, -1, "FAST", 118, 130, 56);
      add(K_OLLIE, -1, "CLIMB", 256, 104, 50);
    }
    pad.push_back({K_PAUSE, -1, "", W - 240, 38, 24, HOLD});
    pad.push_back({K_CAM, IC_TAPE, "", W - 300, 38, 24, HOLD});
    if (hero.riding() && hero.veh >= 0 && cars.v[hero.veh].s().cls != VC_BICYCLE) pad.push_back({K_MUSIC, IC_RADIO, "", W - 360, 38, 24, HOLD});
  }

  // ---- fingers ----
  // mode is the game's: 0 title, 1 play, 2 replay, 3 pause. x, y in canvas units.
  void down(int id, float x, float y, int mode) {
    Finger *q = finger(-1);
    if (!q) return;
    *q = Finger();
    q->id = id;
    q->p0 = q->p = q->q = {x, y};
    on = gTouch = true;
    gPad = false;
    used = 0;
    if (pointed(mode)) {
      for (const Pad &p : pad)
        if (front.page != Front::HOME && dist({p.x, p.y}, {x, y}) < p.r + 14) {
          q->what = NONE;
          tap(p.key);
          return;
        }
      q->what = MENU;
      int n = 0;
      for (Finger &o : f) n += o.id >= 0 && o.what == MENU;
      if (n == 1) {
        front.point(x / ink.W, y / ink.H);
        front.press = true;
      } else
        front.press = false;
      return;
    }
    if (player.wheelOn) {
      q->what = WHEEL;
      return;
    }
    if (mode == 2) {
      tap(x > ink.W * .75f && y < 120 ? K_REPLAY : K_OLLIE);
      return;
    }
    if (missions.talking()) {
      tap(K_OLLIE);
      return;
    }
    for (auto &r : hud.rows)
      if (x > r.x && x < r.x + r.w && y > r.y && y < r.y + r.h && places.shop >= 0) {  // a line on the counter: the first tap looks at it, the second one buys it
        if (places.sel == r.id)
          tap(K_ACT);
        else
          places.sel = r.id;
        return;
      }
    // buttons before hints, hints before the open picture
    int b = -1;
    float bd = 1e9f;
    for (int i = 0; i < (int)pad.size(); i++)
      if (const float d = dist({pad[i].x, pad[i].y}, {x, y}) - pad[i].r; d < 16 && d < bd) bd = d, b = i;
    if (b >= 0) {
      const Pad &p = pad[b];
      q->what = PAD;
      q->pad = p.key;
      if (p.kind == TOGGLE) {
        bool &t = p.key == K_AIM ? aim : duck;
        t = !t;
      } else if (p.key == K_PAUSE || p.key == K_CAM || p.key == K_MUSIC)
        tap(p.key), q->pad = -1;
      return;
    }
    int k = -1;
    float kd = 40;
    for (auto &c : gCaps) {
      const float dx = std::max(0.f, std::max(c.x - x, x - (c.x + c.w + 120))), dy = std::max(0.f, fabsf(y - (c.y + c.h * .5f)) - c.h * .5f), d = sqrtf(dx * dx + dy * dy) + (x > c.x + c.w ? 6 : 0);
      if (d < kd && keyOf(c.k) >= 0) kd = d, k = keyOf(c.k);
    }
    if (k >= 0) {
      tap(k);
      return;
    }
    if (x > ink.W - 100 && y < 104 && hero.mode != PM_BOARD) {  // the sticker with the weapon: a tap takes the next one, holding it opens the circle
      q->what = PAD;
      q->pad = K_T;
      loadT = 0;
      return;
    }
    if (dist({x, y}, {98, 98}) < 78) {
      tap(K_METHOD);
      return;
    }  // the small map opens the big one
    bool taken = false;
    for (Finger &o : f) taken |= &o != q && o.id >= 0 && o.what == STICK;
    q->what = x < ink.W * .42f && !taken ? STICK : LOOK;
    if (q->what == STICK) q->p0.x = std::max(x, 96.f), q->p0.y = std::min(y, ink.H - 96), rim = 0;
  }
  void move(int id, float x, float y, int mode) {
    Finger *q = finger(id);
    if (!q) return;
    q->p = {x, y};
    if (q->what != MENU || !pointed(mode)) return;
    Finger *o = nullptr;
    for (Finger &k : f)
      if (&k != q && k.id >= 0 && k.what == MENU) o = &k;
    if (o) {
      const float d = dist(o->p, q->p);
      if (pinch > 0) front.wheel += (d - pinch) * .02f;
      pinch = d;
    } else {
      pinch = 0;
      front.point(x / ink.W, y / ink.H);
    }
  }
  void up(int id, int mode, bool lost = false) {
    Finger *q = finger(id);
    if (!q) return;
    if (q->what == MENU) {
      pinch = 0;
      if (!lost) front.click = front.press;
      front.press = false;
    }
    if (q->what == WHEEL && player.wheelAt >= 0) pulse[K_T] = 0;
    if (q->what == PAD && q->pad == K_T && loadT < .16f && !player.wheelOn && !lost) next = true;
    if (q->what == PAD && !lost)
      for (auto &p : pad)
        if (p.key == q->pad && p.kind == FLICK) {
          const vec2 d{q->p.x - q->p0.x, q->p.y - q->p0.y};
          if (dist({0, 0}, d) > 34) {
            const int s = (int)floorf((atan2f(d.y, d.x) / TAU + 1) * 8 + .5f) % 8;  // 0 right, then clockwise
            static const int board[] = {K_HEEL, K_IMP, K_SHOVE, K_SHOVE, K_KICK, K_TRE, -1, K_HARD}, bmx[] = {K_HEEL, K_METHOD, K_SHOVE, K_INDY, K_KICK, K_TRE, K_HARD, K_IMP};
            trick = p.key == K_OLLIE ? board[s] : bmx[s];
            trickT = p.key == K_OLLIE ? .07f : 0;
          } else if (p.key == K_KICK)
            trick = K_KICK, trickT = 0;
        }
    *q = Finger();
  }
  bool next = false;  // the next weapon was asked for
  void none() {
    for (Finger &q : f) q = Finger();
    aim = duck = false;
    memset(pulse, 0, sizeof pulse);
  }

  // Once a picture, before the game moves on.
  void frame(Input &in, float dt, int now, const Snap &s) {
    if (!on) return;
    mode = now;
    layout(s);
    used += dt;
    bool want[K_COUNT] = {};
    vec2 st{0, 0};
    bool held = false, open = false;
    if (mode == 1) {
      if (s.mode != PM_FOOT) duck = false;
      if (s.mode == PM_FOOT ? !deadly(hero.weapon) : !hero.riding()) aim = false;
      for (Finger &q : f) {
        if (q.id < 0) continue;
        q.t += dt;
        const vec2 d{q.p.x - q.q.x, q.p.y - q.q.y};
        q.q = q.p;
        auto turn = [&](float k) {
          const float v = dist({0, 0}, d) / std::max(dt, .001f), g = k * (1 + std::min(1.2f, v / 2600));  // slowly for aiming, fast for turning round
          in.mx += d.x * g;
          in.my += d.y * g * .85f;
        };
        if (q.what == STICK) {
          vec2 e{q.p.x - q.p0.x, q.p.y - q.p0.y};
          const float l = dist({0, 0}, e), R = 74;
          if (l > R * 1.5f) q.p0 = {q.p.x - e.x / l * R * 1.5f, q.p.y - e.y / l * R * 1.5f};  // the stick comes along
          const float g = l < 9 ? 0 : std::min(1.f, (l - 9) / (R - 9)) / l;
          st = {e.x * g, -e.y * g};
          held = true;
          rim = l > R * .97f ? rim + dt : 0;
        } else if (q.what == LOOK)
          turn(1.15f);
        else if (q.what == PAD && q.pad >= 0) {
          if (q.pad == K_T) {
            loadT = q.t;
            if (q.t > .16f) want[K_T] = open = true;
            continue;
          }
          for (auto &p : pad)
            if (p.key == q.pad) {
              if (p.kind == SHOOT) turn(.95f);
              if (p.kind == HOLD || p.kind == SHOOT || (p.kind == FLICK && p.key == K_OLLIE)) want[p.key] = true;
            }
        }
      }
      want[K_AIM] |= aim;
      want[K_X] |= duck;
      if (player.wheelOn)  // the finger points at it
        for (Finger &q : f)
          if (q.id >= 0 && (q.what == WHEEL || (q.what == PAD && q.pad == K_T))) {
            const vec2 e{q.p.x - ink.W * .5f, q.p.y - ink.H * .5f};
            if (dist({0, 0}, e) > 60 && dist({0, 0}, e) < 330) player.wheelAt = ((int)floorf((atan2f(e.x, -e.y) / TAU + 1) * Player::WHEEL_N + .5f)) % Player::WHEEL_N;
            if (q.what == WHEEL) want[K_T] = true;
          }
      if (player.wheelOn && !open && !want[K_T]) want[K_T] = false;
      const bool walks = s.mode == PM_FOOT || s.mode == PM_SWIM;
      if (held && walks && rim > .22f) want[K_MANUAL] = true;  // pushed all the way: he runs
      const bool heli = hero.riding() && hero.veh >= 0 && cars.v[hero.veh].s().heli();
      if (s.mode == PM_BOARD || (hero.riding() && !heli))
        in.sx = st.x, in.sy = 0;
      else
        in.sx = st.x, in.sy = st.y;
      // up and down on the stick: balance on two wheels, flips in the air
      const Vehicle *c = s.mode == PM_BIKE && hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
      if ((s.mode == PM_BOARD && sk8.manual) || (c && (want[K_MANUAL] || !(c->contact[0] || c->contact[1] || c->contact[2] || c->contact[3]))))
        want[K_UP] |= st.y > .4f, want[K_DOWN] |= st.y < -.4f;
      want[K_UP] |= hero.mode == PM_RAGDOLL && st.y > .75f;
      if (next && s.mode != PM_BOARD) in.wheel -= 1;
      if (trick >= 0 && (trickT -= dt) <= 0) tap(trick), trick = -1;
      if (hero.dead || hero.busted) aim = duck = false;
    } else
      in.sx = in.sy = 0;
    next = false;
    stick = st;
    for (int k = 0; k < K_COUNT; k++) {
      if (pulse[k] > 0) want[k] = true, pulse[k]--;
      if (want[k] && !was[k]) in.hit[k] = true, in.any = true;
      if (want[k] != was[k]) in.down[k] = want[k];
      was[k] = want[k];
    }
    alpha = damp(alpha, used < 6 ? 1.f : .55f, 3, dt);
  }

  // ---- drawing, under the finger ----
  void draw(const Snap &s) {
    if (!on || player.wheelOn || (places.shop >= 0 && !pointed(mode))) return;
    Ink::Dim d(ink, alpha * (hero.dead || hero.busted ? 0 : 1));
    for (const Finger &q : f)
      if (q.id >= 0 && q.what == STICK) {
        const float R = 74;
        ink.disc(q.p0.x, q.p0.y, R + 14, Ink::C(Ink::NIGHT, .26f), 2.4f, Ink::C(rim > .22f ? Ink::CAB : Ink::PAPER, .60f));
        ink.disc(q.p0.x + stick.x * R, q.p0.y - stick.y * R, 34, Ink::C(Ink::PAPER, .72f), 2.4f, Ink::C(Ink::NIGHT, .5f));
      }
    for (const Pad &p : pad) {
      bool hot = (p.key == K_AIM && aim) || (p.key == K_X && duck);
      vec2 lean{0, 0};
      for (const Finger &q : f)
        if (q.id >= 0 && q.what == PAD && q.pad == p.key) hot = true, lean = {q.p.x - q.p0.x, q.p.y - q.p0.y};
      const vec4 c = hot ? Ink::C(Ink::NIGHT) : Ink::C(Ink::PAPER, .92f);
      ink.disc(p.x, p.y, p.r, hot ? Ink::C(Ink::CAB, .88f) : Ink::C(Ink::NIGHT, .38f), 2.2f, Ink::C(hot ? Ink::NIGHT : Ink::PAPER, .55f));
      if (p.kind == FLICK) {  // what lies in which direction
        for (int k = 0; k < 8; k++) {
          const float a = k * TAU / 8;
          ink.disc(p.x + cosf(a) * (p.r - 9), p.y + sinf(a) * (p.r - 9), 2.6f, Ink::C(hot ? Ink::NIGHT : Ink::PAPER, .6f));
        }
        const float l = dist({0, 0}, lean);
        if (hot && l > 34) ink.line({p.x, p.y}, {p.x + lean.x / l * (p.r + 26), p.y + lean.y / l * (p.r + 26)}, 6, Ink::C(Ink::CAB));
      }
      if (p.key == K_AIM && p.kind == TOGGLE) {  // cross hairs
        ink.ring(p.x, p.y, p.r * .42f, 2.6f, c);
        for (int k = 0; k < 4; k++) {
          const vec2 e{k & 1 ? 0.f : k ? -1.f : 1.f, k & 1 ? (k > 1 ? -1.f : 1.f) : 0.f};
          ink.line({p.x + e.x * p.r * .26f, p.y + e.y * p.r * .26f}, {p.x + e.x * p.r * .62f, p.y + e.y * p.r * .62f}, 2.6f, c);
        }
      } else if (p.key == K_PAUSE && pointed(mode)) {
        for (float q : {-1.f, 1.f}) ink.line({p.x - 9, p.y - 9 * q}, {p.x + 9, p.y + 9 * q}, 3.4f, c);
      } else if (p.key == K_PAUSE) {
        for (float q : {-5.f, 5.f}) ink.box(p.x + q - 2.6f, p.y - 9, 5.2f, 18, 1.5f, c);
      } else if (p.icon >= 0)
        ink.icon(p.icon, p.x, p.y, p.r * 1.15f, c);
      else
        ink.fit(FN_CAPS, std::min(17.f, p.r * .42f), p.x, p.y, c, p.name, p.r * 1.7f, 0);
    }
  }
};
static Touch touch;
