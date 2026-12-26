// The fair: its rides, its hours and who is about.
namespace lab {
static void fairAt(vec3 p, float yaw, float hour) {  // he stands there with $100, and nobody else does
  quiet();
  alone = true;
  gEnv.hour = hour;
  W.stream(p, {0, 0, 0}, true);
  player.toFoot(p, yaw);
  player.board = false;
  mcam.init = false;
  tick();  // whoever lets a parking space is paid when it strikes eight
  hero.cash = 100;
  play(.5f);
}
static const char *RIDE_NAME[] = {"the wheel", "the chairs", "the carousel"};
struct Ridden {
  bool offered = false, sat = false, foot = false;
  long paid = 0;
  float top = 0, fast = 0, gap = 0, sec = 0, away = 99;  // how high and how fast he went, metres between him and his seat at the worst, seconds up there, metres to the gate when he is off again
  std::string where;
};
static Ridden rideOn(int ride, float sec, bool wait = false) {  // wait: until they let him off
  Ridden o;
  const vec3 g = Fairground::gate(ride);
  fairAt(g + vec3{-.3f, 0, .4f}, 0, 20.5f);
  o.where = fmt("at %.1f %.2f %.1f, \"%s\"", hero.p.x, hero.p.y - fair::Y, hero.p.z, gDash.tip.c_str());
  o.offered = gDash.tip.compare(0, 3, "E: ") == 0;
  const long had = hero.cash;
  o.sat = press(K_ACT, 2, [] { return hero.mode == PM_SEAT; });
  o.paid = had - hero.cash;
  if (!o.sat) return o;
  run(1);
  o.sec = run(wait ? 90 : sec, [&] {
    if (hero.mode != PM_SEAT) return true;
    o.top = std::max(o.top, hero.p.y - fair::Y), o.fast = std::max(o.fast, len(hero.v));
    o.gap = std::max(o.gap, len(xform(seatOf(), {0, -.43f, 0}) - hero.p));
    return false;
  });
  if (!wait) press(K_ACT, 3, [] { return hero.mode == PM_FOOT; });
  run(1.5f);
  o.foot = hero.mode == PM_FOOT && fabsf(hero.p.y - W.ground(hero.p.x, hero.p.z, hero.p.y + 1).y) < .1f;
  o.away = len(hero.p - g);
  return o;
}
static float seated(int ride) {  // the share of a ride's seats that are taken
  int n = 0, all = ride == RD_WHEEL ? fair::TUBS * 4 : ride == RD_CHAIRS ? Fairground::CHAIRS : Fairground::HORSES;
  for (int i = 0; i < all; i++) n += (ride == RD_WHEEL ? Fairground::inTub(fairground.s, i / 4, i % 4) : Fairground::onSeat(fairground.s, ride - 1, i)).who != 0;
  return n / (float)all;
}
static void people_() {
  while (extras.due()) extras.make(), std::this_thread::sleep_for(std::chrono::milliseconds(1));
}
// ---- the visitors ----
struct Visitors {
  int all = 0, figures = 0, sells = 0, plays = 0, buys = 0, looks = 0, balloons = 0, bears = 0, treats = 0;  // all: without those who sell
};
static Visitors visitors() {
  Visitors o;
  for (const auto &n : life.npc)
    if (n.on && fair::in(n.p.x, n.p.z)) {
      o.all += !n.vendor, o.sells += n.vendor, o.plays += n.mode == Life::M_ACT && n.act == Life::AC_PLAY, o.looks += n.mode == Life::M_ACT && n.act == Life::AC_WATCH;
      o.buys += n.mode == Life::M_ACT && n.act == Life::AC_BUY;
      if (!n.vendor) o.balloons += (n.kit & KT_BALLOON) != 0, o.bears += (n.kit & KT_PLUSH) != 0, o.treats += n.hold == HD_FLOSS || n.hold == HD_CUP || n.hold == HD_EAT;
    }
  for (int i = 0; i < FAR_N; i++)
    if (life.fig[i].link >= 0)
      if (const vec3 p = life.figAt(i); fair::in(p.x, p.z)) o.all++, o.figures++, o.balloons += (life.fig[i].kit & KT_BALLOON) != 0, o.bears += (life.fig[i].kit & KT_PLUSH) != 0;
  return o;
}
// The mean of so many moments two seconds apart: what somebody does at one single moment is chance.
struct Doing {
  float plays = 0, buys = 0, looks = 0, treats = 0;
};
static Doing doing(int moments = 25) {
  Doing o;
  for (int k = 0; k < moments; k++) {
    run(2);
    const Visitors v = visitors();
    o.plays += (float)v.plays / moments, o.buys += (float)v.buys / moments, o.looks += (float)v.looks / moments, o.treats += (float)v.treats / moments;
  }
  return o;
}
static const Life::Npc *whoever(const std::function<bool(const Life::Npc &)> &f) {  // the nearest one of that kind
  const Life::Npc *o = nullptr;
  for (const auto &n : life.npc)
    if (n.on && n.rag < 0 && fair::in(n.p.x, n.p.z) && f(n) && (!o || len(n.p - hero.p) < len(o->p - hero.p))) o = &n;
  return o;
}
static vec3 eyeFor(vec3 p, float yaw) {  // from where to look at somebody: before him if there is room, else over his shoulder
  const vec3 f = yawDir(yaw), s{-f.z, 0, f.x}, head = p + vec3{0, 1.4f, 0};
  for (vec2 q : {vec2{3.0f, .9f}, vec2{3.0f, -.9f}, vec2{.4f, 3.0f}, vec2{.4f, -3.0f}, vec2{-2.4f, 1.6f}, vec2{-2.4f, -1.6f}}) {
    const vec3 e = p + f * q.x + s * q.y + vec3{0, 1.65f, 0};
    bool in = false;  // in a stall: between what hangs there
    for (const fair::Stall &t : fair::STALL) in |= len(vec2{e.x, e.z} - t.p) < 2.3f;
    if (!in && W.clear(head, e) && fair::ring(e.x, e.z) > 1 && !life.crowded(e, .7f)) return e;
  }
  return p + f * -2.6f + vec3{0, 2.1f, 0};
}
static int tradeOf(const Life::Npc &n) { return n.site >= 0 ? life.sites[n.site].trade : -1; }
// Pictures of the visitors and of whoever sells them something.
static void fairFolk(float hour) {
  typedef const Life::Npc &N;
  const vec3 mid{-1486.5f, fair::Y, 482};
  static const struct {
    const char *name;
    std::function<bool(N)> f;
  } K[] = {{"cook", [](N n) { return n.vendor && fair::food(tradeOf(n)); }},
           {"showman", [](N n) { return n.vendor && fair::game(tradeOf(n)); }},
           {"balloons", [](N n) { return tradeOf(n) == fair::TR_BALLOONS; }},
           {"hand", [](N n) { return tradeOf(n) == fair::TR_RIDE; }},
           {"player", [](N n) { return !n.vendor && n.mode == Life::M_ACT && n.act == Life::AC_PLAY; }},
           {"buyer", [](N n) { return !n.vendor && n.mode == Life::M_ACT && n.act == Life::AC_BUY; }},
           {"balloon", [](N n) { return !n.vendor && n.kit & KT_BALLOON; }},
           {"bear", [](N n) { return (n.kit & KT_PLUSH) != 0; }},
           {"floss", [](N n) { return n.hold == HD_FLOSS; }},
           {"cup", [](N n) { return n.hold == HD_CUP; }},
           {"watcher", [](N n) { return n.mode == Life::M_ACT && n.act == Life::AC_WATCH; }}};
  visit(mid, hour, 30);
  people_();
  play(1);
  const Visitors v = visitors();
  printf("%d visitors (%d of them figures), %d sell, %d play, %d buy, %d look on, %d balloons, %d bears, %d eat\n", v.all, v.figures, v.sells, v.plays, v.buys, v.looks, v.balloons, v.bears, v.treats);
  auto pic = [&](const std::string &name, vec3 eye, vec3 to, float fov) {
    gEnv.hour = hour;
    const View keep = seen;
    seen = from(eye, to, fov * RAD);
    shot("folk_" + name, 4);
    seen = keep;
  };
  pic("alley", {-1489, fair::Y + 1.75f, 486}, {-1489, fair::Y + 1.4f, 440}, 60);
  pic("lane", {-1484, fair::Y + 1.75f, 489}, {-1430, fair::Y + 2.2f, 489.5f}, 62);
  pic("above", {-1470, fair::Y + 24, 540}, {-1480, fair::Y, 480}, 62);
  for (auto &k : K) {
    const Life::Npc *q = nullptr;
    for (int t = 0; t < 60 && !(q = whoever(k.f)); t++) play(1);
    if (!q) {
      printf("nobody: %s\n", k.name);
      continue;
    }
    const vec3 p = q->p;
    pic(k.name, eyeFor(p, q->yaw), p + vec3{0, tradeOf(*q) == fair::TR_BALLOONS || q->kit & KT_BALLOON ? 1.75f : 1.2f, 0}, 52);
  }
  alone = true;
}
// How near the next thing in a mesh comes to somebody who stands at p, from his middle and between ankle and head. 0: he stands in it.
static float elbowRoom(const Mesh &m, vec3 p, float most = 2) {
  float best = most;
  for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
    std::vector<vec3> o{m.v[m.i[i]].p - p, m.v[m.i[i + 1]].p - p, m.v[m.i[i + 2]].p - p};
    for (const vec2 cut : {vec2{1, .10f}, vec2{-1, -1.75f}}) {  // what lies lower or higher is cut off
      std::vector<vec3> in;
      for (size_t a = 0; a < o.size(); a++) {
        const vec3 u = o[a], v = o[(a + 1) % o.size()];
        const float du = u.y * cut.x - cut.y, dv = v.y * cut.x - cut.y;
        if (du >= 0) in.push_back(u);
        if ((du >= 0) != (dv >= 0)) in.push_back(lerp(u, v, du / (du - dv)));
      }
      o = in;
    }
    bool within = false;  // seen from above: is he inside, and how far is it to the nearest edge
    for (size_t a = 0; a < o.size(); a++) {
      const vec3 u = o[a], v = o[(a + 1) % o.size()], e = flat(v - u);
      if ((u.z > 0) != (v.z > 0) && u.x - u.z * e.x / e.z > 0) within = !within;
      best = std::min(best, len(flat(u) + e * clampf(-dot(flat(u), e) / std::max(dot(e, e), 1e-9f), 0, 1)));
    }
    if (within) return 0;
  }
  return best;
}
// The least room a keeper has in any stall, and in which.
static float keepersRoom(std::string *where = nullptr) {
  float room = 2;
  for (const fair::Stall &q : fair::STALL) {
    Kit k;
    Kit::Showground{k, {q.p.x - 4, q.p.y - 4, q.p.x + 4, q.p.y + 4}, true}.stall(q, 0);
    const float r = elbowRoom(k.mesh, fair::keeper(q));
    if (r < room) {
      room = r;
      if (where) *where = fmt("%d, trade %d", (int)(&q - fair::STALL), q.trade);
    }
  }
  return room;
}
// lab fairclose: how the fair empties when it shuts, and who is slow to go.
static void fairClose() {
  visit({-1489, fair::Y, 478}, .75f, 20);
  const Doing d = doing();
  printf("before: %.1f play, %.1f buy, %.1f look on, %.1f eat at any moment\n", d.plays, d.buys, d.looks, d.treats);
  for (int s = 0; s <= 420; s += 30) {
    if (s == 0) gEnv.hour = 1.6f;
    const Visitors v = visitors();
    printf("%3d s: %3d visitors, %3d of them figures, %d sell |", s, v.all, v.figures, v.sells);
    int told = 0;
    for (const auto &n : life.npc)
      if (n.on && !n.vendor && fair::in(n.p.x, n.p.z) && v.all < 14 && told++ < 7) printf(" %.0f %.0f mode %d act %d v %.1f home %.0f |", n.p.x, n.p.z, n.mode, n.act, len(flat(n.v)), n.link >= 0 ? life.net.home[life.at(n.link).b] : -1.f);
    for (int i = 0; i < FAR_N; i++)
      if (life.fig[i].link >= 0 && v.all < 14)
        if (const vec3 p = life.figAt(i); fair::in(p.x, p.z) && told++ < 7) printf(" (%.0f %.0f home %.0f) |", p.x, p.z, life.net.home[life.at(life.fig[i].link).b]);
    printf("\n");
    run(30);
  }
}
// Pictures of the rides from the seats and from the ground.
static void fairShow(float hour) {
  for (int ride = 0; ride < RD_N; ride++) {
    fairAt(Fairground::gate(ride) + vec3{-.3f, 0, .4f}, 0, hour);
    people_();
    shot(fmt("fair_%d_gate", ride));
    if (!press(K_ACT, 2, [] { return hero.mode == PM_SEAT; })) {
      printf("%s: not on it. \"%s\"\n", RIDE_NAME[ride], gDash.tip.c_str());
      continue;
    }
    mcam.mode = 0;
    play(ride == RD_WHEEL ? 14 : 12);
    for (int m = 0; m < 3; m++) {
      mcam.mode = m;
      play(ride == RD_WHEEL ? 9 : 1.4f);
      shot(fmt("fair_%d_view%d", ride, m));
    }
    mcam.mode = 0;
  }
}
}  // namespace lab
