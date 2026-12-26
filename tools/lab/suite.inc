// lab suite [parts]: every system of the game is played by script and what comes out is held against limits. A limit says what the game is meant to be, not what it
// happens to do today: if a change breaks one, either the change is wrong or the aim has moved, and then the limit is changed on purpose, with a reason.
// Without a word it goes through all parts; it returns 1 if anything is outside. Times are judged by how quick the machine is at that moment, see pace().
namespace lab {
static struct Court {
  std::string part;
  int n = 0, all = 0;
  std::vector<std::string> bad;
  double t0 = 0;
  bool open = false;
  void close() {
    if (!open) return;
    open = false;
    int wrong = 0;
    for (auto &b : bad) wrong += b.compare(0, part.size() + 1, part + ":") == 0;
    printf("%-8s %3d limits, %s, %.1f s\n", part.c_str(), n, wrong ? fmt("%d BROKEN", wrong).c_str() : "all kept", gwNow() - t0);
    fflush(stdout);
    all += n;
  }
  void begin(const char *p) {
    close();
    part = p, n = 0, t0 = gwNow(), open = true;
  }
  void say(bool ok, const std::string &line) {
    n++;
    if (!ok) bad.push_back(part + ": " + line);
    if (!ok || getenv("LAB_SAY")) printf("  %s %s\n", ok ? "ok    " : "BROKEN", line.c_str());
  }
  void want(const std::string &what, float v, float lo, float hi, const char *unit = "") {
    say(v >= lo && v <= hi, lo <= -1e8f ? fmt("%s is %.4g%s, at most %.4g", what.c_str(), v, unit, hi) : hi >= 1e8f ? fmt("%s is %.4g%s, at least %.4g", what.c_str(), v, unit, lo)
                                                                                                                       : fmt("%s is %.4g%s, meant to be %.4g to %.4g", what.c_str(), v, unit, lo, hi));
  }
  void most(const std::string &what, float v, float hi, const char *unit = "") { want(what, v, -1e9f, hi, unit); }
  void least(const std::string &what, float v, float lo, const char *unit = "") { want(what, v, lo, 1e9f, unit); }
  void must(bool ok, const std::string &what) { say(ok, what); }
} court;
// How much slower this machine is just now than it was when the limits for times were set, at least 1. It lends its processor to others as well, and an hour in which
// everything takes a fifth longer is not the game's fault. The yardstick is work of the same kind: hops through more memory than fits near the processor, sums on the way.
static float pace() {
  static const std::vector<uint32_t> ring = [] {
    std::vector<uint32_t> v(3 << 20);
    for (uint32_t i = 0; i < v.size(); i++) v[i] = i;
    Rng r(5);
    for (uint32_t i = (uint32_t)v.size() - 1; i > 0; i--) std::swap(v[i], v[r.i((int)i)]);  // one circle through all of it
    return v;
  }();
  static volatile float sink;
  double best = 1e9;
  for (int k = 0; k < 7; k++) {
    const double t = gwNow();
    uint32_t at = k * 1009;
    float s = 0;
    for (int i = 0; i < 40000; i++) {
      at = ring[at];
      for (int q = 0; q < 4; q++) s += dot(norm(vec3{(float)(at >> q & 255), 1 + s * .001f, (float)(at >> (q + 7) & 255)}), vec3{.1f, .2f, .3f});
    }
    sink = s;
    best = std::min(best, gwNow() - t);
  }
  return std::max(1.f, (float)(best * 1000 / 4.0));  // ms it took then
}
static float slowness() {  // what every limit for a time is stretched by; LAB_SLOW for a machine that is known to be slow
  const char *s = getenv("LAB_SLOW");
  return std::max(pace(), s ? (float)atof(s) : 1);
}

// ---- driving: quick, planted, forgiving; every car its own --------------------------------
static void partRoad() {
  struct Aim {
    int kind;
    float quick, slow, stop, grip;  // 0-100 km/h between these, metres from 100 to a stand at most, sideways g at least
    float roll[2], dive[2], loose[2];  // its character: degrees it leans in a bend, goes down at the nose under the brakes, and swings its tail out of a corner under full power
  };
  static const Aim AIM[] = {{VK_CAB, 6.5f, 9, 36, 1.0f, {4, 7}, {3, 5.5f}, {1, 9}},           // a boat
                            {VK_SEDAN, 6, 8.5f, 36, 1.05f, {3, 5}, {1.7f, 3.5f}, {1, 9}},     // the same, looked after
                            {VK_COMPACT, 7.5f, 10, 36, 1.0f, {2.4f, 4.5f}, {1.5f, 3.5f}, {0, 7}},  // front wheels: never a tail
                            {VK_SPORT, 2.4f, 4, 26, 1.6f, {.4f, 1.8f}, {.3f, 1.4f}, {3, 14}},      // flat
                            {VK_MUSCLE, 3.8f, 5.5f, 34, 1.05f, {2.2f, 4.5f}, {2.4f, 4.5f}, {18, 40}},  // all tail
                            {VK_SUV, 6.5f, 9, 39, .95f, {5, 8}, {3.4f, 6}, {1, 9}},
                            {VK_LIMO, 8, 11, 39, .95f, {4, 6.5f}, {.9f, 2.5f}, {1, 13}},
                            {VK_POLICE, 4, 6, 32, 1.2f, {1.6f, 3.4f}, {.8f, 2.2f}, {2, 12}},
                            {VK_VAN, 8, 11.5f, 40, .9f, {5, 8.5f}, {2.2f, 4.5f}, {1, 12}},
                            {VK_TRUCK, 12, 17, 44, .8f, {4, 7.5f}, {1.2f, 3}, {1, 13}},
                            {VK_BUS, 20, 29, 46, .75f, {3, 6}, {.5f, 1.8f}, {1, 14}},
                            {VK_BANGER, 5.5f, 8, 37, .88f, {4, 7}, {3, 5.5f}, {1, 10}}};  // tired springs and too many horses
  static_assert(sizeof AIM / sizeof *AIM == VK_SPORTBIKE, "limits for every car");
  for (auto &a : AIM) {
    const Road o = road(a.kind);
    const std::string n = VEH[a.kind].name;
    court.want(n + ", 0-100", o.t100, a.quick, a.slow, " s");
    court.want(n + ", top speed against its data", o.top / (VEH[a.kind].vmax * KMH), .85f, 1.12f);
    court.most(n + ", 100-0", o.stop, a.stop, " m");
    court.least(n + ", grip at 72 km/h", o.g[0], a.grip, " g");
    court.most(n + ", tail at full lock", o.most, 22, " degrees");
    court.most(n + ", answer to the wheel", o.quick, .6f, " s");
    court.want(n + ", handbrake for a second turns it by", o.hb[1].turned, 40, 125, " degrees");
    court.most(n + ", straight again after the handbrake", o.hb[1].home, 1.8f, " s");
    court.most(n + ", tail after a swerve at 80", o.over, 14, " degrees");
    court.want(n + ", leans in a bend by", o.roll, a.roll[0], a.roll[1], " degrees");
    court.want(n + ", dives under the brakes by", o.dive, a.dive[0], a.dive[1], " degrees");
    court.most(n + ", rocks after a stop for", o.rock, 2.2f, " s");
    court.want(n + ", tail out of a corner under full power", o.loose, a.loose[0], a.loose[1], " degrees");
    court.most(n + ", tail when he lifts in a bend at 90", o.lift, 10, " degrees");
  }
  static const struct { int kind; float quick, slow, stop, grip; } SADDLE[] = {{VK_SPORTBIKE, 2.6f, 4, 21, 1.8f}, {VK_CHOPPER, 4.4f, 6.5f, 26, 1.0f}, {VK_SCOOTER, 16, 26, 26, 1.1f}, {VK_BMX, 0, 0, 10, .8f}};
  for (auto &a : SADDLE) {
    const Saddle o = saddle(a.kind);
    const std::string n = VEH[a.kind].name;
    court.must(o.up, n + ": full power, full brakes, full lock, and he is still in the saddle");
    court.want(n + ", 0-100", o.t100, a.quick, a.slow, " s");
    court.most(n + ", stops from 80 within", o.stop, a.stop, " m");
    court.least(n + ", grip in a bend at 60", o.g, a.grip, " g");
    court.want(n + ", leans by", o.lean, 25, 60, " degrees");
    court.most(n + ", falls into the bend within", o.quick, .8f, " s");
  }
}
// ---- crashes: seen, but the car drives on; out through the windscreen only in the worst -------
static void partCrash() {
  const float whole = wall(VK_SEDAN, 15).t100;
  for (int k : {VK_SEDAN, VK_SPORT, VK_CAB, VK_MUSCLE, VK_SUV}) {
    const std::string n = VEH[k].name;
    for (float v : {30.f, 60.f, 100.f}) {
      const After a = wall(k, v);
      const std::string w = fmt("%s into a wall at %.0f km/h", n.c_str(), v);
      court.must(!a.out, w + ": he stays in his seat");
      court.least(w + ", health", a.health, v < 50 ? .93f : v < 80 ? .85f : .70f);
      court.must(!a.wheel, w + ": the wheels stay on");
      court.most(w + ", pull over 100 m", fabsf(a.pull), 3, " m");
      if (v > 50) court.least(w + ", dent", a.dent, .15f, " m");
      if (k == VK_SEDAN) court.most(w + ", 0-100 afterwards against a whole one", a.t100 / whole, 1.25f);
    }
  }
  court.must(wall(VK_SEDAN, 160).out, "160 km/h into a wall without a belt: he goes through the windscreen");
  player.belt = true;
  court.must(!wall(VK_SEDAN, 160).out, "160 km/h into a wall with the belt on: he stays in");
  player.belt = false;
  for (float deg : {10.f, 20.f, 35.f}) {
    const After a = wall(VK_SEDAN, 90, deg);
    court.least(fmt("along a wall at %.0f degrees, km/h of 90 that are left", deg), a.left, deg < 30 ? 75 : 55);
    court.must(!a.out, fmt("along a wall at %.0f degrees: he stays in", deg));
  }
  // twenty knocks as in a careless drive through the city: the car must still be one
  quiet();
  plane();
  block({900, 0, 20}, 0, 30, 4, 12);
  const int i = seat(VK_SEDAN, {900, 0, 0}, PI / 2);
  Vehicle &c = cars.v[i];
  for (int k = 0; k < 20; k++) {
    c.p = {900, W.ground(900, 5, 2).y + .45f, 5}, c.q = qbasis({0, 0, 1}, {0, 1, 0}), c.v = {0, 0, 35 / KMH}, c.w = {0, 0, 0};
    hands(0, 0);
    run(1);
  }
  court.least("health after twenty knocks at 35 km/h", c.health, .45f);
  court.must(!(c.broken >> VP_WHEEL_FL & 15), "twenty knocks at 35 km/h: the wheels stay on");
  court.must(!c.wrecked && c.fireT <= 0, "twenty knocks at 35 km/h: no fire");
  // a derby car is made for this: he stays in its cage at any speed, and what crashes leave of it neither burns nor drives
  const After hard = wall(VK_BANGER, 160);
  court.must(!hard.out, "160 km/h into a wall in a derby car: he stays in");
  quiet();
  plane();
  block({900, 0, 20}, 0, 30, 4, 12);
  Vehicle &b = cars.v[seat(VK_BANGER, {900, 0, 0}, PI / 2)];
  int blows = 0;
  while (!b.dead() && blows < 60) {
    b.p = {900, W.ground(900, 5, 2).y + .45f, 0}, b.q = qbasis({0, 0, 1}, {0, 1, 0}), b.v = {0, 0, 90 / KMH}, b.w = {0, 0, 0};
    hands(0, 0);
    run(1), blows++;
  }
  court.want("walls at 90 km/h until a derby car stands still", (float)blows, 4, 20);
  b.p = {900, W.ground(900, -60, 2).y + .45f, -60}, b.v = b.w = {0, 0, 0};
  hands(0, 1);
  run(12);
  court.must(b.p.z < -58, "a knocked-out engine does not move it any more");
  court.must(!b.wrecked && b.fireT <= 0, "a derby car never burns from crashes");
  hands(0, 0);
}
// ---- the story: every job can be begun when it is meant to and leads to its end ----------------
static void partStory() {
  // the order: whoever does what he is offered gets through all of it, and never needs the skateboard for that
  uint32_t done = 0;
  missions.done = 0;
  for (int turn = 0; turn < DEF_N; turn++) {
    for (int m = 1; m < DEF_N; m++)
      if (missions.open(m)) done |= 1u << m;
    missions.done = done;
  }
  court.must(done == ((1u << DEF_N) - 1 & ~1u), "the story goes on from job to job without the skateboard");
  missions.done = 0;
  court.must(missions.open(1) && !missions.open(0), "it begins with Murray");
  for (int m = 0; m < DEF_N; m++) {
    const Told o = job(m);
    court.must(o.done, fmt("%s leads to its end (got to stage %d after %.0f s: \"%s\")", DEF[m].name, o.st, o.secs, o.task.c_str()));
    if (!o.mouse.empty()) court.must(false, fmt("%s has words of its own for a gamepad and for fingers: \"%s\"", DEF[m].name, o.mouse.c_str()));
  }
}
static void partLots() {
  const Pound o = pound();
  court.least("cars in the tow pound", (float)o.all, 60);
  court.must(o.near.real == o.near.spaces && o.near.spaces > 4, fmt("whatever stands within 25 m is a real car (%d of %d)", o.near.real, o.near.spaces));
  court.must(!o.near.twice && !o.near.hollow && !o.back.twice && !o.back.hollow, "a parked car is either real or a box, never both and never neither");
  court.most("one of them, woken, moves", o.hop, .06f, " m");
  court.must(o.shot, "a bullet from 72 m away hurts a car that was only drawn");
  court.least("cars hurt by a rocket at the far end", (float)o.blown, 2);
  court.must(o.taken, "one of them can be taken");
  court.must(o.empty, "and its space is empty then");
  court.most("real ones left behind when he is gone", (float)o.left, 0);
}
static void partKerb() {
  for (int k : {VK_SEDAN, VK_SPORT, VK_SUV})
    for (float deg : {90.f, 30.f, 10.f})
      for (float v : {30.f, 60.f, 100.f}) {
        const Hop o = overKerb(k, deg, v);
        const std::string n = fmt("%s over a kerb at %.0f km/h, %.0f degrees", VEH[k].name, v, deg);
        court.least(n + ", share of the speed kept", o.kept, .85f);
        court.most(n + ", lean", o.roll, 14, " degrees");
        court.most(n + ", off the ground", o.air, .75f, " s");
        court.least(n + ", health", o.health, .97f);
        court.most(n + ", dent", o.dent, .06f, " m");
      }
}
// ---- on foot ------------------------------------------------------------------------------
static void partFeet() {
  quiet();
  alone = true;
  const vec3 at{796, 0, 640};
  W.stream(at, {0, 0, 0}, true);
  auto start = [&] {
    hands(0, 0), key(K_MANUAL, false);
    player.toFoot({at.x, W.ground(at.x, at.z, 5).y, at.z}, -PI / 2);
    player.board = false;
    hero.stamina = 1;
    mcam.init = false, mcam.yaw = -PI / 2;
    for (int k = 0; k < 40; k++) game.advance(1 / 60.f, true), clean();
  };
  auto pace = [&](float sec) {
    const vec3 p = hero.p;
    for (int k = 0; k < (int)(sec * 60); k++) game.advance(1 / 60.f, true), clean();
    return len(hero.p - p) / sec;
  };
  start();
  key(K_UP, true);
  pace(.8f);
  court.want("running", pace(1), 3.4f, 4.6f, " m/s");
  key(K_MANUAL, true);
  pace(.8f);
  court.want("sprinting", pace(1), 6.2f, 7.8f, " m/s");
  const vec3 p = hero.p;
  hands(0, 0), key(K_MANUAL, false);
  for (int k = 0; k < 60; k++) game.advance(1 / 60.f, true), clean();
  court.most("way to a stand from a sprint", len(hero.p - p), 1.6f, " m");
  start();
  key(K_OLLIE, true);
  float up = 0;
  const float y0 = hero.p.y;
  for (int k = 0; k < 70; k++) {
    if (k == 6) key(K_OLLIE, false);
    game.advance(1 / 60.f, true), clean();
    up = std::max(up, hero.p.y - y0);
  }
  court.want("jump", up, .55f, 1.5f, " m");
  court.must(hero.mode == PM_FOOT && fabsf(hero.p.y - y0) < .1f, "he lands on his feet");
}
// ---- weapons --------------------------------------------------------------------------------
static void partArms() {
  {
    const Fists f = fists();
    court.want("fists, one light blow takes", f.light, .10f, .20f, " of a life");
    court.want("a heavy one held for a second", f.big, .45f, .65f, " of a life");
    court.must(f.floors, "and it floors whoever gets it");
    court.want("from the press to the light blow", f.quick, .05f, .14f, " s");
    court.most("a light one against raised fists", f.warded, .04f, " of a life");
    court.must(f.breaks, "a heavy one goes through raised fists, and he staggers");
    court.must(f.parry, "fists that go up at the last moment turn a blow aside, unhurt, and the other one staggers");
    court.want("the next blow after that, against a plain one", f.counter, 1.6f, 2.2f, " times");
    court.want("fists held up all the time take", f.guard, .15f, .35f, " of a blow");
    court.must(f.seen, "a heavy blow of theirs can be seen coming for a third of a second");
  }
  struct Aim {
    int w;
    float d;              // where it is at home, metres
    float shots;          // that put somebody down there, at most
    float useless;        // from here on it does little: fewer than half of six go down
  };
  static const Aim AIM[] = {{WP_PISTOL, 20, 4, 0}, {WP_SMG, 10, 7, 80}, {WP_REVOLVER, 25, 1.6f, 0}, {WP_SHOTGUN, 7, 1.4f, 35}, {WP_RIFLE, 40, 12, 0}, {WP_SNIPER, 90, 1.1f, 0}};
  for (auto &a : AIM) {
    const std::string n = ARMS[a.w].name;
    const Fight f = fight(a.w, a.d, AT_CHEST, 6), h = fight(a.w, std::min(a.d, 15.f), AT_HEAD, 6);
    court.must(f.down == 6, fmt("%s at %.0f m puts everybody down (%d of 6)", n.c_str(), a.d, f.down));
    court.most(n + ", shots for that", f.shots, a.shots);
    court.most(n + ", shots at the head against the chest", h.shots / std::max(1.f, fight(a.w, std::min(a.d, 15.f), AT_CHEST, 6).shots), ARMS[a.w].automatic ? 1.8f : 1.1f);  // a burst climbs off so small a mark
    if (a.useless > 0) court.most(fmt("%s at %.0f m, down of 6", n.c_str(), a.useless), (float)fight(a.w, a.useless, AT_CHEST, 6).down, 2);
  }
  // the magazine: fired empty it is filled by itself, in the time the data says
  for (int w = WP_PISTOL; w < WP_N; w++) {
    const WeaponSpec &s = ARMS[w];
    if (s.kind != WK_GUN) continue;
    quiet();
    plane();
    player.toFoot({900, 0, -300}, 0);
    tick();
    hero.has[w] = true, hero.ammo[w] = s.cap, hero.clip[w] = s.mag;
    player.choose(w);
    run(.8f);
    key(K_AIM, true);
    run(.5f);
    int fired = 0;
    float t = 0, empty = -1, full = -1;
    int was = hero.clip[w];
    run(30, [&] {
      t += DT;
      const bool ready = player.fireT <= 0 && player.loadT < 0 && hero.clip[w] > 0 && empty < 0;
      game.in.down[K_FIRE] = empty < 0 && (s.automatic || ready);
      game.in.hit[K_FIRE] = ready && !s.automatic;
      if (hero.clip[w] < was) fired += was - hero.clip[w];
      was = hero.clip[w];
      if (empty < 0 && !hero.clip[w]) empty = t, key(K_FIRE, false);
      if (empty > 0 && hero.clip[w] == s.mag && player.loadT < 0) full = t;
      return full > 0;
    });
    key(K_FIRE, false), key(K_AIM, false);
    court.want(fmt("%s, shots from one magazine", s.name), (float)fired, (float)s.mag, (float)s.mag);
    court.want(fmt("%s, time to load", s.name), full - empty, s.reload * (w == WP_SHOTGUN ? s.mag : 1) * .8f, s.reload * (w == WP_SHOTGUN ? s.mag : 1) * 1.3f + 1.1f, " s");
    court.want(fmt("%s, seconds between two shots", s.name), empty / std::max(1, fired - 1), s.every * .7f, s.every * 1.35f + .05f);
  }
  // the hands stay on the gun, whatever he does with it
  for (int w = WP_PISTOL; w < WP_N; w++) {
    if (!isGun(w)) continue;
    stage({900, 0, -300}, 0);
    arm(w);
    float worst[2] = {};
    std::string where[2];
    auto watch = [&](const char *what, float sec) {
      for (int k = 0; k < (int)(sec * 60); k++) {
        game.advance(1 / 60.f, true), clean();
        const Snap &q = game.shown;
        Skel b = q.sk;
        mat4 X;
        Grasp g;
        if (!holding(b, q.item, q.aim, q.grip, X, g)) continue;
        for (int h = 0; h < 2; h++)
          if (g.on[h] && g.off[h] > worst[h]) worst[h] = g.off[h], where[h] = what;
      }
    };
    watch("carried", .8f);
    key(K_UP, true), watch("running", 1), key(K_MANUAL, true), watch("sprinting", 1), key(K_MANUAL, false), key(K_UP, false);
    key(K_AIM, true), watch("aimed", 1), mcam.pitch = .6f, watch("aimed down", .6f), mcam.pitch = -.5f, watch("aimed up", .6f);
    key(K_X, true), watch("crouched", .8f), key(K_X, false);
    key(K_FIRE, true), watch("fired", .4f), key(K_FIRE, false), key(K_AIM, false), watch("let down", .6f);
    for (int h = 0; h < 2; h++)
      if (longGun(w) || !h) court.most(fmt("%s, %s hand off the gun (%s)", ARMS[w].name, h ? "right" : "left", where[h].c_str()), worst[h] * 100, 4, " cm");
  }
  plane();
  // what flies: a grenade kills at 3 m and hardly touches at 14, a bottle sets the ground on fire, a rocket does both at 80 m
  auto victims = [&](float near_, float far_) {
    quiet();
    plane();
    player.toFoot({900, 0, -300}, 0);
    tick();
    const int a = life.eject({940 + near_, 0, -300}, PI, player.look), b = life.eject({940, 0, -300 + far_}, PI, player.look);
    for (int k : {a, b}) life.npc[k].puppet = true, life.npc[k].mode = Life::M_PUPPET, life.npc[k].hp = 1;
    alone = false;
    return std::make_pair(a, b);
  };
  auto v = victims(3, 14);
  arsenal.blast({940, .3f, -300}, 1.15f, 7.5f, 0);
  run(.3f);
  court.most("grenade, 3 m away: health left", life.npc[v.first].hp, 0);
  court.least("grenade, 14 m away: health left", life.npc[v.second].hp, .7f);
  {  // a grenade under a car: it jumps, burns and is a wreck, and stays in the street
    quiet();
    plane();
    alone = true;
    player.toFoot({900, 0, -300}, 0);
    const int i = cars.spawn(VK_SEDAN, {940, 0, -300}, 0, VM_PARKED);
    own(i);
    run(.5f);
    const vec3 at = cars.v[i].p;
    arsenal.blast(at + vec3{0, .2f, 0}, 1.5f, 7, 0);
    float top = 0, far_ = 0;
    run(9, [&] { top = std::max(top, cars.v[i].p.y - at.y), far_ = std::max(far_, len(flat(cars.v[i].p - at))); return false; });
    court.want("a car with a blast under it jumps", top, .4f, 4, " m");
    court.most("and lands off its place by", far_, 12, " m");
    court.must(cars.v[i].wrecked || cars.v[i].health <= 0, "and burns");
  }
  v = victims(.6f, 9);
  fires.clear();
  arsenal.smash({940, .1f, -300}, 0);
  run(.4f);
  court.least("a broken bottle, squares of burning ground", (float)fires.burning, 5);
  run(4);
  court.most("in the fire for four seconds: health left", life.npc[v.first].hp, .3f);
  court.least("9 m from the fire: health left", life.npc[v.second].hp, .9f);
  alone = true;
}
// What bullets leave: every round a hole, on the surface it met and looking the way that looks.
static void partHoles() {
  struct Aim {
    const char *name;
    vec3 from, at, wide;  // wide: how far the rounds are spread
    int kind;
    vec3 n;
  };
  float kerb = 796;
  W.stream({796, 0, 640}, {0, 0, 0}, true);
  while (kerb < 830 && W.ground(kerb, 638, 1).y < .08f) kerb += .02f;
  const Aim AIM[] = {{"road", {796, 1.7f, 640}, {799, 0, 637}, {.4f, 0, .4f}, Fx::IN_ROAD, {0, 1, 0}},
                     {"kerb", {kerb - 2, 1.1f, 638}, {kerb, .075f, 638}, {0, .03f, .7f}, Fx::IN_STONE, {-1, 0, 0}},
                     {"shop window", {-80, 1.5f, 47}, {-76, 1.6f, 48}, {0, .4f, .8f}, Fx::IN_GLASS, {-1, 0, 0}}};
  for (auto &a : AIM) {
    quiet();
    alone = true;
    W.stream(a.from, {0, 0, 0}, true);
    player.toFoot(onLand(a.from + vec3{0, 1, 0} - norm(flat(a.at - a.from)) * 3.f), 0);
    play(.2f);
    const long n0 = fx.holed;
    Rng q(5);
    for (int i = 0; i < 9; i++) player.bullet(a.from, norm(a.at + a.wide * vec3{q.r(-1, 1), q.r(-1, 1), q.r(-1, 1)} - a.from), 60, 35, 0, -1);
    const int n = (int)(fx.holed - n0);
    float off = 0;
    int right = 0;
    for (long i = n0; i < fx.holed; i++) {
      const Fx::Hole &h = fx.hole[i % Fx::HOLES];
      right += h.kind == a.kind && dot(h.n, a.n) > .95f;
      if (a.n.y > 0) off = std::max(off, fabsf(h.p.y - W.ground(h.p.x, h.p.z, h.p.y + .3f).y));
    }
    court.least(fmt("nine rounds into the %s, holes", a.name), (float)n, 6);  // two into the same place are one
    court.least(fmt("nine rounds into the %s, holes that look the right way", a.name), (float)right, (float)n);
    if (a.n.y > 0) court.most(fmt("holes in the %s, off its surface", a.name), off, .01f, " m");
  }
}
// ---- the law --------------------------------------------------------------------------------
static void partLaw() {
  const Siege one = stand_off(1, STANDS, 2, 90);
  court.must(one.busted == 2, fmt("one star, he stands still: cuffed, not shot (%d cuffed, %d dead of 2)", one.busted, one.dead));
  court.want("one star, the first officer is there after", one.first, 2, 40, " s");
  const Siege three = stand_off(3, SHOOTS, 2, 90);
  court.want("three stars, he shoots back: seconds until it is over", three.end, 12, 90);
  court.least("three stars, officers there at once", (float)three.most, 4);
  const Pursuit two = pursuit(2, 3, VK_SEDAN, 70);
  court.must(two.dead == 0, "two stars at the wheel: nobody shoots him dead within 70 s");
  court.least("two stars at the wheel, km/h", two.kmh, 26);
  const Pursuit p = pursuit(3, 6, VK_SEDAN, 80);  // no two pursuits are alike: a mean of six, and wide limits
  court.least("three stars at the wheel, what is left of the car after 90 s", p.health, .4f);
  court.least("three stars at the wheel, km/h", p.kmh, 22);
  court.want("three stars, cruisers close to him", p.near_, .4f, 6);
  court.most("three stars, bumps a minute", p.bumps, 45);
}
// ---- how stars come and go ---------------------------------------------------------------------
static void partRules() {
  for (int far_ = 0; far_ < 2; far_++) {
    const Fading f = fading(far_);
    const std::string n = far_ ? "five stars, outside the circle they search" : "five stars, inside the circle they search";
    court.must(f.single && f.at.size() == 5, n + ": they fall one after the other");
    court.want(n + ": the last one is gone after", f.at.empty() ? 0 : f.at.back(), far_ ? 20.f : 45.f, far_ ? 45.f : 90.f, " s");
  }
  static const struct {
    int kind, job;
    const char *name;
  } WORK[] = {{VK_CAB, Missions::TAXI, "a cab"}, {VK_POLICE, Missions::VIGIL, "a patrol car"}, {VK_HELI, Missions::FLIGHTS, "a helicopter"}};
  for (auto &w : WORK) {
    court.must(clockIn(w.kind, 2) < 0 && hero.stars() == 2, std::string("E in ") + w.name + " with two stars: no work, and they are still there");
    court.must(clockIn(w.kind, 0) == w.job, std::string("E in ") + w.name + " without stars: the work begins");
  }
  court.must(oneShot(true) == 0, "a shot at the range is nobody's business");
  court.must(oneShot(false) == 2, "the same shot in the street, an officer beside him: two stars");
  const Badge b = badge();
  court.must(b.sent && b.suspect == 0, "with a badge: the car of the suspect may be wrecked");
  court.must(b.other >= 2, "with a badge: somebody else's may not");
  const Paint seen_ = respray(3, 5000, true), rich = respray(3, 5000, false), poor = respray(3, 280, false), broke = respray(3, 149, false), favor = respray(1, 0, true, true);
  court.must(!seen_.done && seen_.paid == 0 && seen_.stars == 3, "spray shop: not while they are watching");
  court.must(rich.done && rich.paid == 450 && rich.stars == 0, fmt("spray shop: three stars cost $%ld, and are gone", rich.paid));
  court.must(poor.done && poor.paid == 250 && poor.stars == 2, fmt("spray shop: with $280 one star is forgotten for $%ld, %d stay", poor.paid, poor.stars));
  court.must(!broke.done && broke.paid == 0, "spray shop: nothing for nothing");
  court.must(favor.done && favor.paid == 0 && favor.stars == 0, "spray shop: the favor in the story is one");
  court.must(keepsColor(), "a car of his own stays the color he had it painted");
  const Recall q = recalled();
  court.least("five stars, cars after him", (float)q.before, 6);
  court.most("two are left of them, cars after him", (float)q.after, 2);
  court.most("two are left of them, sirens on", (float)q.sirens, 2);
  const Buttons g = guardButton();
  court.must(g.there && g.up && g.down, "phone: with bare hands there is a button that holds up his fists as long as it is held");
  court.must(g.gun, "phone: with a gun it keeps the aim");
}
// ---- the street by itself -------------------------------------------------------------------
static void partTown() {
  for (const vec3 at : {vec3{611, 0, 330}, vec3{-190, 0, 640}}) {
    quiet();
    alone = false;
    W.stream(at, {0, 0, 0}, true);
    player.toFoot({at.x - 16, W.ground(at.x - 16, at.z, 5).y, at.z}, 0);
    traffic.level = 1;
    float v = 0, still = 0;
    long n = 0;
    int bumps = 0;
    for (int k = 0; k < 60 * 60; k++) {
      game.advance(1 / 60.f, true);
      hero.hp = 1;
      for (auto &e : gEvents.last) bumps += e.type == EV_CRASH && e.mag > 2.5f;
      if (k < 600 || k % 10) continue;
      for (auto &a : traffic.ag)
        if (a.on) v += a.v, still += a.slow > 75, n++;
    }
    const std::string w = fmt("traffic at %.0f %.0f", at.x, at.z);
    court.least(w + ", cars about", n / (3000 / 10.f), 12);
    court.least(w + ", mean speed", v / std::max(1L, n) * KMH, 7, " km/h");
    court.most(w + ", share that has waited for over 75 s", still / std::max(1L, n), .06f);
    court.most(w + ", collisions a minute", (float)bumps, 4);
  }
  // whoever looks down from sixty metres sees people in the streets, not an empty town
  const vec3 busy{611, 0, 330};
  int n[2];
  for (int up = 0; up < 2; up++) {
    visit({busy.x - 16, W.ground(busy.x - 16, busy.z, 5).y, busy.z}, 15, 5);
    const vec3 at = hero.p + vec3{0, up ? 60.f : 0.f, 0};
    for (int k = 0; k < 120 * 15; k++) hero.p = at, hero.v = {0, 0, 0}, hero.hp = 1, tick();
    n[up] = crowd().all();
  }
  court.least(fmt("of %d people in a busy street, seen from sixty metres above it", n[0]), n[1] / (float)std::max(1, n[0]), .7f);
  // the hour empties a street although he only stands there: before his eyes they walk away, behind his back they are gone
  visit(footing(-330, 60), 15, 10);
  const int noon = crowd().all();
  gEnv.hour = 4;
  run(40);
  court.most(fmt("of %d people in the afternoon, there at four in the morning", noon), crowd().all() / (float)std::max(1, noon), .6f);
  // whoever is far off walks as smoothly as whoever is near, round corners as well
  const Steps w = follow(footing(busy.x - 16, busy.z), 25);
  court.least("people walking in a busy street", (float)w.seen, 150);
  court.most("the longest step one of them makes from one picture to the next", w.jump, .12f, " m");
  court.most(fmt("and the sharpest turn of a far one, %s", w.who.c_str()), w.turn / RAD, 15, " degrees");
  // a shot, and those far off run too
  visit(footing(busy.x - 16, busy.z), 15, 5);
  const vec3 bang_ = hero.p;
  auto runs = [&](float r0, float r1) {
    int all = 0, run_ = 0;
    for (int i = 0; i < FAR_N; i++)
      if (life.fig[i].link >= 0)
        if (const float d = len(life.figAt(i) - bang_); d > r0 && d < r1) all++, run_ += (life.fig[i].kit & Life::FG_RUN) != 0;
    return run_ / (float)std::max(1, all);
  };
  court.most("of those thirty to sixty metres off, running before the shot", runs(30, 60), 0);
  gEvents.push(EV_SHOT, bang_, 1, 0, DR_CIVIL);
  run(1);
  court.least("and after it", runs(30, 60), .5f);
  // a grenade among people who are only figures yet
  visit(footing(busy.x - 16, busy.z), 15, 5);
  int near_ = -1, most_ = 0;
  auto around = [&](vec3 p) {
    int n = 0;
    for (int i = 0; i < FAR_N; i++) n += life.fig[i].link >= 0 && len(life.figAt(i) - p) < 3;
    return n;
  };
  for (int i = 0; i < FAR_N; i++)
    if (life.fig[i].link >= 0 && len(life.figAt(i) - hero.p) > 35)
      if (const int n = around(life.figAt(i)); n > most_) most_ = n, near_ = i;
  if (near_ >= 0) {
    const vec3 at = life.figAt(near_);
    gEvents.push(EV_EXPLODE, at + vec3{0, .3f, 0}, 1, 0, 0, 8);
    run(.5f);
    int hurt = 0;
    for (const auto &n : life.npc) hurt += n.on && len(n.p - at) < 14 && (n.rag >= 0 || n.hp < 1);
    court.least(fmt("a grenade among %d people, %.0f metres off, hits", most_, len(at - hero.p)), (float)hurt, std::min(3.f, (float)most_));
  }
  alone = true;
}
// ---- the whole map can be built, and no tile is out of proportion --------------------------
static bool sane(const Mesh &m) {
  for (auto &v : m.v)
    if (!(fabsf(v.p.x) < 1e5f && fabsf(v.p.y) < 1e5f && fabsf(v.p.z) < 1e5f)) return false;
  return true;
}
static void partMap() {
  tapGl();
  quiet();
  alone = true;
  int seen_ = 0, holes = 0;
  size_t top = 0;
  std::string where;
  std::vector<bool> had(W.tile.size());
  for (float z = -1400; z <= 1400; z += 220)
    for (float x = -3490; x <= 2000; x += 220) {
      W.stream({x, 0, z}, {0, 0, 0}, true);
      for (size_t i = 0; i < W.tile.size(); i++) {
        const Tile &t = *W.tile[i];
        if (t.state != Tile::LIVE || had[i]) continue;
        had[i] = true, seen_++;
        const size_t n = (size_t)(t.mesh.n + t.glass.n) / 3;
        if (n > top) top = n, where = fmt("%.0f %.0f", (t.x0 + t.x1) / 2, (t.z0 + t.z1) / 2);
      }
      const float y = W.ground(x, z, 200).y;
      holes += !(y > -20 && y < 500);
    }
  int missing = 0;
  for (size_t i = 0; i < had.size(); i++)
    if (const Tile &t = *W.tile[i]; !had[i] && !World::distant(t.kind)) {
      missing++;
      if (getenv("LAB_SAY")) printf("  never: kind %d at %.0f..%.0f %.0f..%.0f state %d\n", (int)t.kind, t.x0, t.x1, t.z0, t.z1, (int)t.state);
    }
  court.most("tiles that never came", (float)missing, 0);
  court.must(holes == 0, "there is ground everywhere");
  court.most(fmt("triangles of the heaviest tile (%s)", where.c_str()), (float)top, 330000);
}
// ---- what a picture may cost ----------------------------------------------------------------
static void partCost() {
  struct Aim {
    const char *name;
    float tris, calls;
  };
  static const Aim AIM[] = {{"midtown", 1.25e6f, 1650}, {"times", 1.35e6f, 1650}, {"skate", 1.35e6f, 1650}, {"cpark", 1.35e6f, 1650}, {"drivenight", 1.3e6f, 1650}, {"river", 1.0e6f, 1400}};
  for (auto &a : AIM)
    for (auto &p : PLACES) {
      if (strcmp(p.name, a.name)) continue;
      const Bill b = bill(p);
      court.most(std::string(p.name) + ", triangles", (float)b.tris, a.tris);
      court.most(std::string(p.name) + ", calls", (float)b.calls, a.calls);
      court.most(std::string(p.name) + ", processor without the driver", b.game + b.draw, 7 * slowness(), " ms");
    }
  const Stutter s = ride_(110, 20);
  court.most("driving through the city at 110: handed over in one picture", s.top, 2.2f, " MB");
  court.most("driving through the city at 110: 99 of 100 pictures below", s.at(.99f), 9 * slowness(), " ms");
}
static void partSmooth() {
  for (auto &t : smoothness({60, 75, 144})) {
    const std::string n = fmt("%s at %.0f Hz", t.name.c_str(), t.hz);
    court.most(n + ", tremble of himself", t.me[1], .20f, " pixels");
    if (t.name != "looking round") court.most(n + ", tremble of the street", t.near_[1], .60f, " pixels");
  }
}
// ---- a game that is saved is the same game ---------------------------------------------------
static void partSave() {
  quiet();
  SaveData d;
  d.cash = 4321, d.jobs = 5, d.weapon = WP_RIFLE, d.armor = .5f, d.hour = 21.25f, d.secs = 777, d.look = 2, d.belt = true;
  d.guns = 1 | 1ull << WP_RIFLE | 1ull << WP_PISTOL, d.ammo[WP_RIFLE] = 91, d.clip[WP_RIFLE] = 17, d.ammo[WP_PISTOL] = 33;
  d.rides = {{VK_MUSCLE, 0x336699}};
  const std::string a = Saves::text(d);
  SaveData q;
  court.must(Saves::parse(a, q), "what is written can be read");
  court.must(Saves::text(q) == a, "and says the same");
  saves.apply(q);
  const SaveData now_ = saves.take();
  court.must(now_.cash == 4321 && now_.weapon == WP_RIFLE && now_.ammo[WP_RIFLE] == 91 && now_.clip[WP_RIFLE] == 17 && (now_.guns & d.guns) == d.guns, "money and weapons come back");
  court.must(now_.rides == d.rides && now_.jobs == d.jobs, "cars and jobs come back");
  court.want("armour that comes back", now_.armor, .49f, .51f);
  // Vehicles stand in the file by name. A file from before that has numbers in it, and those were given out when there was no derby car yet
  court.must(a.find("rides muscle 0x336699") != std::string::npos, "a car is saved under its name");
  SaveData old, all;
  court.must(Saves::parse(std::string(a).replace(a.find("rides muscle"), 12, "rides 4 0xff0000 11"), old), "a file with numbers for its cars can be read");
  court.must(old.rides == std::vector<std::pair<int, unsigned>>{{VK_MUSCLE, 0xff0000}, {VK_SPORTBIKE, 0x336699}}, "old numbers mean the same vehicles");
  for (int k = 0; k < VK_N; k++) all.rides.push_back({k, 0x101010u * (unsigned)(k % 9)});
  SaveData back;
  court.must(Saves::parse(Saves::text(all), back) && back.rides == all.rides, "every kind of vehicle survives a save");
  std::string junk = a.substr(0, a.size() / 2) + "\xff\x01 nonsense 99999999999999999999\n\n";
  SaveData r;
  Saves::parse(junk, r);
  court.must(r.cash >= 0 && r.weapon >= 0 && r.weapon < WP_N, "a damaged file does no harm");
  saves.apply(SaveData());
  player.belt = false;
}
// ---- sounds -----------------------------------------------------------------------------------
static void partSound() {
  snd.begun = false;
  snd.prepare();
  while (!snd.settled()) gwSleep(.02);
  court.most("making every sound", snd.genMs / 1000, 8 * slowness(), " s");
  int none = 0, broken = 0;
  float peak = 0;
  std::string silent;
  for (int k = 0; k < SX_VOX; k++) {
    if (k == SX_SCRAPE_CAR || k == SX_SKID) continue;  // these are kept up by the vehicle itself
    if (snd.bank[k].empty()) none++, silent += " " + std::to_string(k);
    for (auto &w : snd.bank[k])
      for (float v : w) broken += !(fabsf(v) < 4), peak = std::max(peak, fabsf(v));
  }
  court.must(none == 0, "every sound is there" + silent);
  court.must(broken == 0, "no sound is out of bounds");
  court.most("loudest sample", peak, 1.2f);
  // a shot has to stand out: how far its front is above the loudest twentieth of a second
  for (int k : {SX_SHOT, SX_SMG, SX_MAGNUM, SX_SHOTGUN, SX_RIFLE, SX_SNIPE})
    for (auto &w : snd.bank[k]) {
      float top = 0;
      for (float v : w) top = std::max(top, fabsf(v));
      court.least(fmt("front of shot %d above its body", k), 20 * log10f(top / Audio::loudest(w)), 6, " dB");
    }
  // ten seconds of a street with shots: nothing may reach the ceiling for long
  stage({796, 0, 640}, -PI / 2);
  snd.music = false;
  alone = false;
  traffic.level = 1;
  arm(WP_SMG);
  tape.start();
  listen(6, [&](int f) { key(K_AIM, f > 60), key(K_FIRE, f > 120 && f < 260); });
  key(K_AIM, false), key(K_FIRE, false);
  size_t loud = 0, wrong = 0;
  for (size_t i = 0; i < tape.l.size(); i++) loud += std::max(fabsf(tape.l[i]), fabsf(tape.r[i])) > .885f, wrong += !(fabsf(tape.l[i]) <= 1);
  tape.on = false;
  court.must(wrong == 0, "the mixer never leaves its bounds");
  court.most("share of the time at the ceiling", loud / (float)tape.l.size(), .01f);
  alone = true;
  // places that can be heard: music comes out of an open door whole and through a wall as its bass, nothing drowns the street, and four of them at once cost next to nothing
  const double t0 = gwNow();
  for (int k = 0; k < VE_N; k++) {
    const VenueSound o = venueSound(k, false);
    const std::string n = VENUE_NAME[k];
    const float a = Ears::PLACE[k].loud;
    court.want(n + ", loudness at the door", o.open * a, .010f, .11f);
    court.most(n + ", highest point", o.peak * a, .6f);
    if (k < VE_KITCHEN || k == VE_ARCADE) court.most(n + ", through the wall against at the door", o.shut / o.open, .85f);
    if (k < VE_KITCHEN) court.least(n + ", share of the bass through the wall", o.low, .6f);
  }
  court.most("one place, a second of sound", (float)((gwNow() - t0) * 1000 / (VE_N * 24)), 6 * slowness(), " ms");
  struct Aim {
    const char *name;
    vec3 at;
    float hour;
    bool music;
  };
  for (const Aim &a : {Aim{"before the bar on 10th Avenue at nine in the evening", {-79, 0, 36}, 21, true}, Aim{"the same place in the morning", {-79, 0, 36}, 9, false}, Aim{"the lawn of the park", {600, 0, -960}, 21, false}}) {
    quiet();
    gEnv.hour = a.hour;
    W.stream(a.at, {0, 0, 0}, true);
    player.toFoot(onLand(a.at + vec3{0, 1, 0}), 0);
    mcam.init = false;
    listen(1.5f);
    bool music = false;
    for (const VenueIn &v : ears.spots) music = music || (v.gain > .01f && v.kind < VE_KITCHEN);
    court.must(music == a.music, fmt("%s %s music", a.name, a.music ? "has" : "has no"));
  }
  // out in the country the city is far away, and nobody talks (the table of the districts once ended before the mountains)
  for (const vec3 at : {vec3{-2700, 0, -300}, vec3{LAKE.x + 215, 0, LAKE.y}}) {
    quiet();
    W.stream(at, {0, 0, 0}, true);
    player.toFoot(onLand(at + vec3{0, 400, 0}), 0);
    mcam.init = false;
    listen(6);
    court.most(fmt("%s: the hum of the city", DS_NAME[districtAt(hero.p)]), snd.in.hum, .16f);
    court.most(fmt("%s: voices", DS_NAME[districtAt(hero.p)]), snd.in.crowd, .02f);
  }
  // the cathedral strikes twelve
  quiet();
  gEnv.hour = 11.995f, gEnv.rate = .5f;
  int strokes = 0, was = 0;
  listen(40, [&](int) { strokes += ears.tolls < was, was = ears.tolls; });
  court.want("strokes of the bell at noon", strokes + (was == 0 ? 1 : 0), 12, 12);
}
// ---- models --------------------------------------------------------------------------------------
static void partModels() {
  court.most(fmt("pages of signs, of 22 MB each, %.0f %% of them painted", 100 * gAtlas.used / ((double)Atlas::N * Atlas::N * gAtlas.pages)), (float)gAtlas.pages, 14);
  armory.make();
  for (int w = 1; w < WP_N; w++) {
    if (w == WP_DECK) continue;  // his own board
    const bool small = !isGun(w);
    court.want(fmt("%s, triangles", ARMS[w].name), (float)armory.triangles(w), small ? 200 : 1500, small ? 4000 : 9000);
    court.most(fmt("%s, triangles from across the street", ARMS[w].name), (float)armory.triangles(w, 1), small ? 900 : 2400);
  }
  for (int k = 0; k < VK_N; k++) {
    if (VEH[k].cls != VC_CAR) continue;
    court.want(fmt("%s, triangles close by", VEH[k].name), carArt.lod[k][0].whole.n / 3.f, 3000, 60000);
    court.most(fmt("%s, triangles farther off against close by", VEH[k].name), carArt.lod[k][1].whole.n / (float)std::max(1, carArt.lod[k][0].whole.n), .7f);
  }
}
// ---- animals ---------------------------------------------------------------------------------------
static void partZoo() {
  for (int k = 0; k < AN_FEET; k++) {
    const std::string n = zoo::BEAST[k].name;
    court.want(n + ", triangles close by", beasts.hide[k][0].i.size() / 3.f, 1500, 4800);
    court.most(n + ", triangles some way off", beasts.hide[k][1].i.size() / 3.f, 1900);
    court.most(n + ", triangles far off", beasts.hide[k][2].i.size() / 3.f, 1000);
  }
  for (int k : {AN_DUCK, AN_GOOSE, AN_SWAN, AN_CROW, AN_TURKEY, AN_HERON}) court.most(std::string(Menagerie::name(k)) + ", its feet slide on the ground by", skating(k), .05f, " of its way");  // hawk and owl never walk
  struct Aim {
    const char *name;
    vec3 at;
    float hour;
    int kind;
    float least, most;  // how many of that kind are about, on average
  };
  static const Aim AIM[] = {{"a side street by day", {-190, 0, 1}, 15, AN_CAT, 1.5f, 6.5f}, {"the busiest square", {497, 0, 352}, 14, AN_CAT, 0, 2.6f}, {"rubbish bags at night", {-190, 0, 640}, 22.5f, AN_RAT, 1, 4}, {"the park by day", {640, 0, -958}, 14, AN_SQUIRREL, 3, 7}};
  for (auto &a : AIM) {
    const ZooDay o = zooDay(a.at, a.hour, 2.5f);
    const std::string n = a.name;
    court.want(n + fmt(", %ss about", Menagerie::name(a.kind)), o.n[a.kind], a.least, a.most);
    court.most(n + ", share of their time on the roadway", o.road, .05f);
    court.most(n + ", longest stay on the roadway (" + o.roadWho + ")", o.roadMost, 14, " s");
    court.most(n + ", off the floor (" + o.airWho + ")", o.air, .25f, " m");
    court.most(n + ", off the floor for", o.hang, .30f, " s");
    court.most(n + ", inside a wall (" + o.wallWho + ")", o.wall, .05f, " m");
    court.most(n + ", one tick", o.ms, .10f * slowness(), " ms");
    court.most(n + ", one picture", o.msMost, 1.6f * slowness(), " ms");
    if (a.at.z < -900) court.least(n + ", ducks on the pond", o.n[AN_DUCK], 4), court.least(n + ", carriage horses", o.n[AN_HORSE], 2.5f);
  }
  for (int k = 1; k < 4; k++) {  // what befalls them is chance, and other processors roll other dice: the street where most is about has to hold with more than one
    fauna.r = Rng(717 + k * 7919);
    const ZooDay o = zooDay({-190, 0, 640}, 22.5f, 1.5f);
    court.most(fmt("luck %d, off the floor (", k) + o.airWho + ")", o.air, .25f, " m");
    court.most(fmt("luck %d, off the floor for", k), o.hang, .30f, " s");
    court.most(fmt("luck %d, inside a wall (", k) + o.wallWho + ")", o.wall, .05f, " m");
  }
  {  // a shot: whoever hears it is somewhere else, out of sight or up high soon after
    zooDay({-190, 0, 1}, 15, .7f);
    vec3 was[BEAST_N];
    int n = 0, moved = 0;
    std::string who;
    for (int i = 0; i < BEAST_N; i++) was[i] = fauna.b[i].p;
    const vec3 at = hero.p;
    gEvents.push(EV_SHOT, at, 1, -1, 0);
    for (int k = 0; k < 16; k++) {
      run(.25f);
      for (int i = 0; i < BEAST_N && getenv("LAB_SAY"); i++)
        if (const auto &q = fauna.b[i]; q.on && len(was[i] - at) <= 60) printf("    %4.2f s %-8s %2d at %.2f %.2f %.2f to %.2f %.2f %.2f does %d speed %.2f stuck %.1f t %.1f fear %.1f%s%s\n", (k + 1) * .25f, Menagerie::name(q.kind), i, q.p.x, q.p.y, q.p.z, q.goal.x, q.goal.y, q.goal.z, (int)q.doing, q.sp, q.stuck, q.t, q.fear, q.high ? " high" : "", q.under ? " under" : "");
    }
    for (int i = 0; i < BEAST_N; i++) {
      const auto &q = fauna.b[i];
      if (!q.on || len(was[i] - at) > 60) continue;
      const bool gone = len(q.p - was[i]) > 2.5f || q.under || q.high || q.doing == Fauna::DO_HIDE;
      n++, moved += gone;
      if (!gone) who += fmt(", the %s %.0f m off is at %d still", Menagerie::name(q.kind), len(was[i] - at), (int)q.doing);
    }
    court.must(n > 0 && moved == n, fmt("after a shot all of them have fled (%d of %d%s)", moved, n, who.c_str()));
  }
  for (float v : {30.f, 60.f, 100.f, 130.f})
    for (float a : {0.f, .7f, -.7f}) court.least(fmt("a car at %.0f km/h, %.1f m beside the middle: room left for the cat", v, a), dodge(v, a), .15f, " m");
  {  // he stands still: a tame one comes to him
    quiet();
    plane();
    alone = true;
    player.toFoot({900, 0, -300}, 0);
    player.board = false;
    tick();
    for (auto &q : fauna.b) q.on = false;
    Fauna::Beast &q = fauna.b[0] = Fauna::Beast();
    q.on = q.tame = true, q.id = 999, q.kind = AN_CAT, q.p = q.home = q.last = q.a = {906, W.ground(906, -300, 2).y, -300}, q.t = 3;
    const float t = run(20, [&] { return len(q.p - hero.p) < .45f; });
    court.most("he stands still: a tame cat 6 m away is at his feet after", t, 14, " s");
    q.on = false;
  }
  {  // the bear warns before it strikes, and whoever takes the hint is left alone
    const BearTale go = bearTale(false), stay = bearTale(true);
    court.most("a bear 11 m away stands up after", std::max(go.rears, stay.rears), 8, " s");
    court.must(go.rush > 98 && go.hits > 98 && go.near_ > 6, fmt("he turns round: the bear lets him go (rush after %.1f s, blow after %.1f, 99: never; it came as near as %.1f m)", go.rush, go.hits, go.near_));
    court.must(stay.rears < stay.rush && stay.rush < stay.hits && stay.hits < 20, fmt("he stays: it stands up, rushes, strikes, in this order (%.1f, %.1f, %.1f s)", stay.rears, stay.rush, stay.hits));
    court.least("he stays: what is left of him after one blow", stay.hp, .5f);
    court.least("and then it goes its way", stay.rest, 12, " m");
  }
  {  // a herd beside the mountain road and a car
    float room = 99, all = 0;
    std::string who;
    const float fast[] = {40, 80, 120, 160};
    for (int k = 0; k < 8; k++) {
      const Crossing o = crossing(fast[k % 4], k % 5);
      if (o.room < room) room = o.room, who = o.who;
      all += o.together / 8;
    }
    court.least("cars at 40 to 160 km/h past a herd of deer, room left (" + who + ")", room, .4f, " m");
    court.least("share of a herd that runs within a second after a shot", all, .85f);
  }
}
// ---- fire: it takes what burns, leaves what does not, and always comes to an end ----------------
static void partFire() {
  const vec3 lawn{663, 0, -950}, street{796, 0, 640};
  {
    const Burnt o = burnDown(lawn, 0, 1, 120);
    court.want("a bottle on dry grass, squares burnt", (float)o.all, 35, 210);
    court.want("a bottle on dry grass, seconds until it is out", o.out, 15, 80, " s");
    court.want("a bottle on dry grass, how far it came", o.far, 5, 26, " m");
  }
  {
    const Burnt o = burnDown(lawn, 1, 1, 60);
    court.most("a bottle on wet grass in the rain, squares burnt", (float)o.all, 24);
    court.most("a bottle on wet grass in the rain, seconds until it is out", o.out, 14, " s");
  }
  {
    const Burnt o = burnDown(street, 0, 1, 60);
    court.most("a bottle on asphalt, squares burnt", (float)o.all, 16);
    court.want("a bottle on asphalt, seconds until it is out", o.out, 7, 14, " s");
    court.most("a bottle on asphalt, how far it came", o.far, 2.8f, " m");
  }
  {  // the worst he can do: a park, and all he carries thrown into it
    const Burnt o = burnDown(lawn, 0, 20, 200);
    court.want("twenty bottles, squares that burn at once", (float)o.most, 110, (float)Fires::MOST + 1);
    court.most("twenty bottles, squares burnt", (float)o.all, 900);
    court.most("twenty bottles, seconds until it is out", o.out, 110, " s");
    court.most("twenty bottles, one tick", o.tick, .10f * slowness(), " ms");
    court.most("twenty bottles, one picture", o.quads, 1.6f * slowness(), " ms");
    court.most("twenty bottles, particles", (float)o.parts, 2600);
  }
  for (float d : {.6f, 1.9f}) {  // somebody in the middle of it, and somebody at its edge
    int dead = 0, caught = 0, rolled = 0;
    float ran = 0;
    for (int n = 0; n < 10; n++) {
      const Singed o = singed(d, n);
      dead += o.left <= 0, caught += o.caught, rolled += o.rolled, ran += o.ran / 10;
    }
    const std::string n = fmt("ten people %.1f m from a bottle, ", d);
    court.want(n + "dead", (float)dead, d < 1 ? 3 : 0, d < 1 ? 10 : 4);
    court.want(n + "whose clothes burnt", (float)caught, d < 1 ? 9 : 1, 10);
    court.least(n + "who threw themselves down and rolled", (float)rolled, d < 1 ? 1 : 2);
    court.least(n + "how far they ran", ran, 4, " m");
  }
  court.want("a car a bottle breaks on, seconds until it burns", toCar(.1f), 3, 8, " s");
  court.want("a car one metre from a bottle", toCar(1), 5, 14, " s");
  court.least("a car three metres from a bottle, seconds until it burns (99: never)", toCar(3), 90, " s");
  {
    float tank = 0;
    court.want("flames along a trail of petrol", trailSpeed(tank), 2.5f, 9, " m/s");
    court.want("from there until the car that leaks is on fire", tank, .8f, 6, " s");
  }
}
// ---- pictures (LAB_SEE=1): drawn by Mesa, not black, not burnt out, no error of the driver ------
static void partEyes() {
  if (!scr.w) return court.must(true, "no pictures without LAB_SEE=1");
  const char *names[] = {"sixth", "quay", "midtown", "times", "rainnight", "cpark"};
  for (auto n : names) {
    char *w[] = {(char *)n};
    see(1, w);
    court.must(shotStats.error == 0, fmt("%s: no OpenGL error (%x)", n, shotStats.error));
    court.want(fmt("%s, brightness", n), shotStats.mean, 24, 190);
    court.most(fmt("%s, share of black", n), shotStats.black, .30f);
    court.most(fmt("%s, share burnt out", n), shotStats.white, .10f);
  }
}
// ---- the ground: no pattern that comes again and again, and the night makes nothing blue or turquoise ----
static void partGround() {
  if (!scr.w) return court.must(true, "no pictures without LAB_SEE=1");
  for (const Cover &c : COVER) {
    const Covered day = covered(c, 14), night = covered(c, 22.5f);
    const std::string n = c.name;
    court.most(n + fmt(", its strongest echo in itself (%.2f m on)", day.every), day.echo, .34f);
    court.most(n + ", at night as much blue as", night.rgb.z / std::max(night.rgb.x, night.rgb.y), .92f, " of its red or green");
    court.most(n + ", and as much green as", night.rgb.y / night.rgb.x, std::max(1.f, day.rgb.y / day.rgb.x) + .05f, " of its red");
  }
}
// ---- on the water and in the air: quick, forgiving, and a way out for everybody ----
static void partCraft() {
  static const struct { int kind; float top[2], bend[2], lean[2], air; } AIM[] = {{VK_RUNABOUT, {70, 90}, {11, 24}, {18, 36}, .3f}, {VK_JETSKI, {80, 102}, {6, 15}, {30, 50}, .45f}, {VK_HARBOR, {66, 92}, {16, 32}, {8, 24}, .2f}};
  for (auto &a : AIM) {
    const Sailed o = sail(a.kind);
    const Leap l = leap(a.kind);
    const std::string n = VEH[a.kind].name;
    court.want(n + ", top speed", o.top * KMH, a.top[0], a.top[1], " km/h");
    court.most(n + ", up on the step", o.plane, 7.5f, " s");
    court.want(n + ", radius of a full turn", o.turn, a.bend[0], a.bend[1], " m");
    court.least(n + ", share of its speed left in it", o.bend / o.top, .45f);
    court.want(n + ", leans in it by", o.lean, a.lean[0], a.lean[1], " degrees");
    court.want(n + ", runs on without the engine for", o.coast, 50, 190, " m");
    court.most(n + ", leaves quiet water for", o.air, .12f, " s");
    court.want(n + ", over a ship's wake it flies for", l.t, a.air, 1.6f, " s");
    court.most(n + ", and lies askew when it is back by", l.askew, 45, " degrees");
    court.most(n + ", and has lost of its health", l.hurt, .05f);
  }
  const Flown f = fly();
  court.most("the helicopter is off the ground after", f.start, 5, " s");
  court.want("it climbs", f.climb, 6, 12, " m/s");
  court.want("its top speed", f.top * KMH, 180, 260, " km/h");
  court.most("it stops within", f.stop, 300, " m");
  court.want("it turns by", f.turn, 60, 140, " degrees a second");
  court.most("hands off for ten seconds it drifts", f.drift, 3, " m");
  court.most("and lies askew by", f.sway, 4, " degrees");
  court.most("SHIFT all the way down: it touches at", f.bump, 3.5f, " m/s");
  court.least("and is as good as new", f.whole, .99f);
  court.must(f.out, "he gets out of it on the ground");
  court.must(leapOut(), "he gets out of it at sixty metres as well");
  const Fallen j = parachute();
  court.must(j.flies && j.opens, "above fourteen metres he jumps with a parachute, and it opens");
  court.want("before that he falls at", j.fall, 30, 48, " m/s");
  court.most("it carries him after", j.jerk, 1.6f, " s");
  court.want("it sinks at", j.sink, 3.5f, 6, " m/s");
  court.want("and flies at", j.speed, 7, 12, " m/s");
  court.want("W: down at", j.dive, 6.5f, 11, " m/s");
  court.most("S: ahead at", j.brake, 7, " m/s");
  court.want("it turns by", j.turn, 45, 100, " degrees a second");
  court.most("braked he touches at", j.land, 4.2f, " m/s");
  court.must(j.stands, "and stands there unhurt, without it");
  court.must(j.dead, "without opening it he dies");
  const Voyage v = voyage();
  court.must(v.offered, "from the dock a boat can be taken (" + v.where + ")");
  court.must(v.taken && v.dock, "he steps in, and out onto the dock again");
  court.must(v.away && v.hp > .99f, "nothing is in the way out to the river");
  court.must(v.swims && v.again, "he goes overboard, and climbs back in");
  const std::vector<float> run_ = chases();
  court.least("chases on both rivers", run_.size(), 7);
  court.most("at full speed and three stars a launch is beside him after", run_[run_.size() / 2], 16, " s");
  court.most("and at the worst after", run_.back(), 28, " s");
  court.most("it gets as close as", v.close, 25, " m");
  court.must(v.caught, "and takes him once he lies still");
  bool told = false;
  court.most("whoever sails or flies out of the world gets past the line by", bounds(false, told), SEA_ROOM + 30, " m");
  court.must(told, "and is told so, and unhurt");
  std::string legs;
  court.must(!blockedLegs(legs), "from gate to gate there is open water" + legs);
  for (int k = 0; k < RACE_N; k++)
    if (VEH[RACES[k].kind].boat()) {
      const Work w = regatta(k);
      const std::string n = RACES[k].name;
      court.must(w.began && w.foes == 3, n + ": it begins, with three rivals");
      court.must(w.done, n + ": it can be finished");
      court.most(n + ": in", w.t, 150, " s");
      court.must(w.cash > 0, n + ": and won, which pays");
      court.least(n + ": the boat is as good as new", w.health, .85f);
    }
  court.must(fished(), "whoever falls out of his boat in a race gets another one at the last gate");
  const Work g = guests();
  court.must(g.began && g.done, "guests come aboard, see the sights and pay");
  court.least("flown gently they enjoy it", g.comfort, .75f);
}
// ---- the fair ------------------------------------------------------------------------------
// The figures on the rides and in the stands: made of the same points in every moment, or the card would blend an elbow with a knee.
static void extraLimits() {
  people_();
  for (bool rich : {false, true}) {
    const Extra_ e = extraMeasures(rich);
    const std::string n = rich ? "figures, near ones rich: " : "figures at LOW: ";
    court.must(!e.odd, n + fmt("each body has the same points in every moment (%d too many or too few)", e.odd));
    court.most(n + "how far they reach out of the ball by which they are found to be in sight", e.reach, .01f, " m");
    court.most(n + "how far a point gets between two moments of a step", e.far_, .55f, " m");
    court.most(n + "memory for all they can do", e.bytes / 1048576.f, 4.2f, " MB");
    court.most(n + "triangles of one near by, in the middle and far away", e.tri[0] / 6.f + e.tri[1] / 6.f + e.tri[2] / 6.f, rich ? 2500 : 1100);
  }
}
static void partFair() {
  extraLimits();
  static const float TOP[RD_N][2] = {{34, 40}, {1.2f, 3}, {1.1f, 1.6f}}, FAST[RD_N][2] = {{1, 1.5f}, {6, 9}, {2, 3.5f}};
  for (int ride = 0; ride < RD_N; ride++) {
    const std::string n = RIDE_NAME[ride];
    const Ridden r = rideOn(ride, ride == RD_WHEEL ? 60 : 25);
    court.must(r.offered && r.sat, n + ": he is asked, and one key puts him on it. He stood " + r.where);
    court.want(n + ": the fare", (float)r.paid, 3, 5, " dollars");
    court.want(n + ": it takes him up to", r.top, TOP[ride][0], TOP[ride][1], " m");
    court.want(n + ": and as fast as", r.fast, FAST[ride][0], FAST[ride][1], " m/s");
    court.most(n + ": he never leaves his seat by more than", r.gap, .02f, " m");
    court.must(r.foot && r.away < 3, n + fmt(": and off again he stands at the gate, %.1f m from it", r.away));
    court.want(n + ": share of the seats taken in the evening", seated(ride), .35f, .95f);
  }
  for (int ride : {RD_CHAIRS, RD_HORSES}) {
    const Ridden r = rideOn(ride, 0, true);
    court.want(std::string(RIDE_NAME[ride]) + ": it is over after", r.sec, 40, 75, " s");
    court.must(r.foot, std::string(RIDE_NAME[ride]) + ": and then he is let off");
  }
  // hours, the police, and an empty purse
  fairAt(Fairground::gate(RD_CHAIRS), 0, 5);
  run(1);
  court.must(!press(K_ACT, 2, [] { return hero.mode == PM_SEAT; }) && hero.cash == 100 && gDash.tip.find("open from noon") != std::string::npos, "at five in the morning it is closed, and says so");
  court.most("nobody sits there then", seated(RD_WHEEL) + seated(RD_CHAIRS) + seated(RD_HORSES), 0);
  court.most("and nothing turns or shines", fairground.wheelV + fairground.s.speed[0] + fairground.s.speed[1] + fairground.s.lamps, .01f);
  fairAt(Fairground::gate(RD_CHAIRS), 0, 20);
  hero.heat = 2.2f;
  court.must(!press(K_ACT, 1, [] { return hero.mode == PM_SEAT; }), "with the police behind him they do not let him on");
  fairAt(Fairground::gate(RD_CHAIRS), 0, 20);
  hero.cash = 1;
  court.must(!press(K_ACT, 1, [] { return hero.mode == PM_SEAT; }) && hero.cash == 1, "without money neither");
  // whoever climbs inside the fences
  fairAt(fair::SWING + vec3{6.2f, 0, 0}, 0, 20);
  hero.hp = 1;
  court.most("under the flying chairs one is knocked down when they come lower, within", run(90, [] { return hero.mode == PM_RAGDOLL; }), 80, " s");
  court.want("which hurts", 1 - hero.hp, .02f, .45f);
  fairAt(fair::CAROUSEL + vec3{3.8f, Fairground::DECK, 0}, 0, 20);
  const vec3 a = hero.p - fair::CAROUSEL;
  run(12);
  const vec3 b = hero.p - fair::CAROUSEL;
  court.must(hero.mode == PM_FOOT && fabsf(b.y - Fairground::DECK) < .1f, "on the floor of the carousel one can stand");
  court.least("and is carried round by", fabsf(wrapPi(atan2f(b.z, b.x) - atan2f(a.z, a.x))) * len(flat(b)), .8f, " m");
  // the visitors: how many come and when, what they do, and that they go home
  const vec3 mid{-1489, fair::Y, 478};
  visit(mid, 20.5f, 40);
  const Visitors eve = visitors();
  court.want("visitors in the evening", (float)eve.all, 90, 230);
  court.least("behind the counters and at the gates", (float)eve.sells, 14);
  court.least("some have a balloon or a bear", (float)(eve.balloons + eve.bears), 6);
  const Doing at = doing();
  court.least("at any moment some try the games or buy something", at.plays + at.buys, 3);
  court.least("some look on at the rides", at.looks, 1.5f);
  court.least("some eat and drink", at.treats, 1.5f);
  std::string tight;
  const float room = keepersRoom(&tight);
  court.least("no keeper stands in his goods; the least room is in stall " + tight, room, .25f, " m");
  court.must(placeName(hero.p) == fair::NAME && placeName({-190, 0, 640}) != fair::NAME, "the place has a name of its own");
  auto sign = [] {
    for (const Blip &b : gDash.blips)
      if (b.icon == BI_FAIR) return b;
    return Blip{};
  };
  const Blip lit = sign();
  court.must(lit.name && std::string(lit.name) == std::string(fair::NAME) + ", NOON TO 1:30 AM", "the map says when it is open");
  // from the top of the wheel they are all still there: whoever looks down from high up sees the same street
  player.toFoot(fair::HUB + vec3{0, fair::WHEEL_R, 0}, PI);
  for (int k = 0; k < 120 * 15; k++) hero.p = fair::HUB + vec3{0, fair::WHEEL_R, 0}, hero.v = {0, 0, 0}, tick();
  court.least("of them seen from the top of the wheel", visitors().all / (float)std::max(1, eve.all), .7f);
  visit(mid, 13, 20);
  court.want("visitors at one o'clock", (float)visitors().all, 12, (float)eve.all * .8f);
  visit(mid, 20.5f, 20, .8f);
  court.most("visitors in the rain", (float)visitors().all, eve.all * .75f);
  visit(mid, .75f, 20);
  const int last = visitors().all;
  gEnv.hour = 1.6f;  // it closes
  run(300);  // from the far end it is a walk of three minutes, and at the street they wait for the light
  const Visitors shut = visitors();
  int out = 0;
  for (const auto &n : life.npc) out += n.on && fair::in(n.p.x, n.p.z) && n.vendor && !life.behind(n);
  court.least("three quarters of an hour before it closes there are still", (float)last, 8, " visitors");
  court.most("five minutes after closing", (float)shut.all, 3, " visitors");
  court.most("whoever sold balloons or tickets has walked home as well", (float)out, 0);
  player.toFoot({fair::X0 - 60, fair::Y, fair::Z0 - 40}, PI);  // he turns his back on them
  run(8);
  court.most("and behind the counters nobody is left once nobody looks, except", (float)visitors().sells, 0);
  court.must(sign().col != lit.col, "and on the map its light is out");
  // over the counter
  for (const fair::Stall &q : fair::STALL) {
    if (!fair::food(q.trade)) continue;
    const vec3 at = vec3{q.p.x, fair::Y, q.p.y} + yawDir(q.yaw) * 1.75f;
    fairAt(at, wrapPi(q.yaw + PI), 19);
    hero.hp = .4f;
    press(K_ACT, 1, [] { return hero.cash < 100; });
    court.must(hero.cash == 97 && hero.hp > .5f, fmt("something to eat at %.0f %.0f: he pays $%ld and is at %.2f", at.x, at.z, 100 - hero.cash, hero.hp));
  }
  fairAt({fair::STALL[1].p.x + 1.75f, fair::Y, fair::STALL[1].p.y}, PI, 9);
  hero.hp = .4f;
  press(K_ACT, .5f, [] { return hero.cash < 100; });
  court.must(hero.cash == 100, "in the morning nobody sells anything");
  // a shot: they run, and let go of their balloons
  visit(mid, 20.5f, 25);
  const int had = visitors().balloons;
  gEvents.push(EV_SHOT, hero.p, 1, 0, DR_CIVIL);
  run(2);
  int up_ = 0;
  float low = 1e9f, high = 1e9f;
  for (const auto &o : life.loose)
    if (o.t > 0) up_++, low = std::min(low, o.p.y - fair::Y);
  run(4);
  for (const auto &o : life.loose)
    if (o.t > 0) high = std::min(high, o.p.y - fair::Y);
  court.least(fmt("of %d balloons in the evening, let go after a shot", had), (float)up_, 3);
  court.least("and they rise by", high - low, 4, " m in four seconds");
  // the organ plays by the horses, and a crowd is heard
  visit(fair::CAROUSEL + vec3{-9, 0, 0}, 20.5f, 5);
  listen(4);
  auto organ = [] {
    for (const VenueIn &v : ears.spots)
      if (v.kind == VE_ORGAN && v.key && v.gain > 0) return v.gain;
    return 0.f;
  };
  court.want("the organ, nine metres from the horses", organ(), .08f, .24f);
  court.want("the murmur of the crowd", snd.in.crowd, .10f, .60f);
  visit(fair::CAROUSEL + vec3{-9, 0, 0}, 5, 5);
  listen(4);
  court.most("the organ at five in the morning", organ(), 0);
  court.most("and the murmur", snd.in.crowd, .02f);
  alone = true;
}
// ---- Crunch Night -------------------------------------------------------------------------------
static void partDerby() {
  watch(bench_(), 0, 21);
  court.must(crunch.phase == CrunchNight::HEAT && crunch.running() > 2, "whoever comes in the evening finds a heat that has been going on");
  const Evening e = evening(2, 21, 1100);
  court.want("heats seen from beginning to end", (float)e.heat.size(), 2, 2);
  float blows = 0, walls = 0, shy = 0, vain = 0;
  int burned = 0, outside = 0;
  for (const Bout &b : e.heat) {
    blows += b.blows, walls += b.walls, shy += b.out[1] + b.out[2], vain = std::max(vain, b.vain), burned += b.fire, outside += b.off;
    court.want("a heat takes", b.sec, 35, CrunchNight::LONG + 1, " s");
    court.most("the hardest blow in it", b.hard, 24, " m/s");
    court.must(!b.won.empty(), "and somebody has won it");
  }
  court.least("blows in a heat", blows / 2, 45);
  court.most("share of them against the wall", walls / std::max(1.f, blows), .15f);
  court.most("drivers in a heat who are sent off for being shy or stuck", shy / 2, 3);
  court.most("share of the time they spend stuck", vain, .05f);
  court.must(!burned && !outside, fmt("nothing burns and nobody leaves the bowl (%d, %d)", burned, outside));
  court.must(!e.pinned, "the gate comes down on nobody");
  court.most("until all are on the grid", e.phase[CrunchNight::COME], 74, " s");
  court.most("until the bowl is empty again", e.phase[CrunchNight::CLEAR], 160, " s");
  court.most("cars that are not back in their bays by then", (float)e.astray, 1);
  court.must(repainted().empty(), "every car wears the colour of its driver" + repainted());
  // somebody walks about in the bowl
  watch({fair::AX + 19, fair::Y, fair::AZ - 4}, 0, 21);
  run(6);
  float fast = 0;
  for (const auto &q : crunch.r)
    if (const Vehicle *c = crunch.drives(q) ? crunch.car(q) : nullptr) fast = std::max(fast, len(c->v));
  court.must(crunch.phase == CrunchNight::HEAT, "a heat is on, and he walks in");
  court.most("six seconds later the fastest of them does", fast, .5f, " m/s");
  // he signs in
  hero.cash = 500;
  const Entry lost = derbyEntry(21);
  court.must(lost.sat, "E at the sign of the pits, and he sits in the rental");
  court.most("within", lost.wait, 2.5f, " s");
  court.want("the heat takes", lost.sec, 12, CrunchNight::LONG + 1, " s");
  court.must(lost.back && lost.free, "and afterwards he stands at the sign again and is free to go");
  court.want("what it cost and brought", (float)(lost.paid - heatPrize(lost.place, lost.wins - (lost.place == 1)) - lost.hits * HEAT_BLOW), -(float)HEAT_FEE, -(float)HEAT_FEE, " dollars beside the prizes");
  missions.heats = 2, missions.owns.clear();
  const Entry won = derbyEntry(21, true, [](int st) {
    if (st == 2 && crunch.t > 4)
      for (auto &q : crunch.r)
        if (&q != &crunch.r[derby::RENTAL]) q.left = 0;
  });
  court.must(won.place == 1 && won.wins == 3, "the last car running has won, the third heat for him");
  court.want("the prize goes up with every heat he wins", (float)(won.paid + HEAT_FEE - won.hits * HEAT_BLOW), 2500, 2500, " dollars");
  court.must(missions.owns.size() == 1 && missions.owns[0].first == VK_BANGER, "and the rental is his");
  court.must(saves.take().heats == 3, "a save knows of the heats");
  watch(fair::SIGN + vec3{0, .1f, 0}, 0, 13);
  hero.cash = 500;
  court.must(!press(K_ACT, 3, [] { return hero.veh >= 0; }) && hero.cash == 500 && crunch.phase == CrunchNight::SHUT, "at one in the afternoon there is no derby");
}
static const struct Part {
  const char *name;
  void (*f)();
  bool looks;  // draws pictures: only with LAB_SEE=1
  bool alone;  // holds the whole game against the clock on the wall: nothing may run beside it
} PARTS[] = {
    {"eyes", partEyes, true},  // the longest first, so that they do not come last when the others are done
    {"ground", partGround, true},
    {"law", partLaw},
    {"story", partStory},
    {"zoo", partZoo},
    {"map", partMap},
    {"craft", partCraft},
    {"fire", partFire},
    {"town", partTown},
    {"fair", partFair},
    {"derby", partDerby},
    {"arms", partArms},
    {"road", partRoad},
    {"rules", partRules},
    {"crash", partCrash},
    {"smooth", partSmooth},
    {"kerb", partKerb},
    {"lots", partLots},
    {"holes", partHoles},
    {"feet", partFeet},
    {"save", partSave},
    {"models", partModels},
    {"sound", partSound, false, true},
    {"cost", partCost, false, true},
};
// The parts by name; none: all of them. Each plays in a game of its own: what one leaves behind cannot spoil the next, and one that crashes does not hide the others.
// They run side by side, one for each core.
static int suite(int n, char **want) {
  if (n == 1) {
    for (auto &p : PARTS)
      if (!strcmp(p.name, *want)) {
        court.begin(p.name);
        p.f();
        court.close();
      }
    return !court.bad.empty();
  }
  std::vector<const Part *> side, alone_;
  for (auto &p : PARTS)
    if (n ? std::any_of(want, want + n, [&](const char *w) { return !strcmp(w, p.name); }) : !p.looks || getenv("LAB_SEE")) (p.alone ? alone_ : side).push_back(&p);
  std::string bad;
  std::mutex say;
  auto playPart = [&](const Part &p) {
    std::string told;
    FILE *f = popen(fmt("%s\"%s\" suite %s", p.looks ? "" : "env -u LAB_SEE ", getenv("LAB_SELF"), p.name).c_str(), "r");
    char b[4096];
    for (size_t k; f && (k = fread(b, 1, sizeof b, f)) > 0;) told.append(b, k);
    const int r = f ? pclose(f) : -1;
    std::lock_guard<std::mutex> one(say);
    fwrite(told.data(), 1, told.size(), stdout), fflush(stdout);
    if (r) bad += std::string(" ") + p.name;
  };
  std::atomic<size_t> next{0};
  std::vector<std::thread> hands;
  for (int i = std::max(1, std::min(4, (int)std::thread::hardware_concurrency())); i > 0; i--)
    hands.emplace_back([&] {
      for (size_t k; (k = next++) < side.size();) playPart(*side[k]);
    });
  for (auto &h : hands) h.join();
  for (auto &p : alone_) playPart(*p);
  printf(bad.empty() ? "the suite is content\n" : "NOT GOOD:%s\n", bad.c_str());
  return !bad.empty();
}
}  // namespace lab
