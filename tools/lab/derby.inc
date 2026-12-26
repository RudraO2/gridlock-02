// Crunch Night: what the ten drivers, the gate and the crew do, watched from the stands.
namespace lab {
static const char *const PHASE[] = {"shut", "come", "set", "heat", "won", "clear", "rest"}, *const ROLE[] = {"parked", "coming", "ready", "hunts", "room", "stuck", "out", "bow", "home"};
struct Bout {  // one heat
  float sec = 0, hard = 0, vain = 0;         // how long it took, the hardest blow, and the share of the time the drivers spent stuck
  int blows = 0, walls = 0, fire = 0, off = 0;  // blows that count, those of them against the wall, cars that burned, cars outside the ring
  int out[3] = {0, 0, 0};                    // by engine, stuck, shy
  std::string won;
  float each[derby::CARS] = {};              // seconds until he was out
};
struct Evening {
  std::vector<Bout> heat;
  float phase[7] = {}, last[7] = {};  // the longest that each phase took, and the latest one
  bool pinned = false;                // the gate came down on somebody
  int astray = 0;                     // the most cars that stood elsewhere than in their bays when the next heat was called
};
static std::vector<std::pair<vec3, int>> trail;  // where everybody was, for the plan
static void roll(float t) {  // LAB_WHO=1: everybody by name, what he is about, and what his feet do
  printf("%.0f %s %.0f, %.0f left:", t, PHASE[crunch.phase], crunch.t, crunch.clock);
  for (const auto &q : crunch.r)
    if (const Vehicle *c = crunch.car(q))
      printf("\n  %-15s %-7s slot %2d at %5.1f %5.1f yaw %4.0f way %d/%d v %5.1f thr %4.1f brk %3.1f gap %3.0f left %.2f hits %d", derby::ENTRANT[&q - crunch.r].name, ROLE[q.role], q.in ? q.slot : -1, c->p.x - fair::AX, c->p.z, c->yaw() / RAD, q.way.k, q.way.n, c->speed(), c->in.thr, c->in.brk,
             CrunchNight::gap(*c, false, CrunchNight::any), q.left, q.hits);
  for (const auto &q : crunch.tug)
    if (const Vehicle *c = crunch.car(q))
      printf("\n  tug job %d for %3.0f s, load %d, at %5.1f %5.1f yaw %4.0f way %d/%d v %5.1f thr %4.1f brk %3.1f gap %4.1f %4.1f idle %.1f back %.1f cable %.1f", q.job, q.t, q.load, c->p.x - fair::AX, c->p.z, c->yaw() / RAD, q.way.k, q.way.n, c->speed(), c->in.thr, c->in.brk,
             CrunchNight::gap(*c, false, CrunchNight::any), CrunchNight::gap(*c, true, CrunchNight::any), q.way.idle, q.way.back, q.rope);
  printf("\n"), fflush(stdout);
}
static Evening evening(int heats, float hour, float limit, const std::function<void(float)> &each = nullptr) {  // plays until so many heats are over from start to end
  Evening o;
  Bout b;
  CrunchNight::Phase was = crunch.phase;
  float t = 0, steps_ = 0;
  uint8_t role[derby::CARS] = {};
  float fresh[derby::CARS] = {};  // q.last of the tick before
  bool whole = false;
  o.last[was] = 0;
  float in = 0, gate = crunch.s.gate;
  while (t < limit && (int)o.heat.size() < heats) {
    tick();
    t += DT, in += DT;
    if (each) each(t);
    o.pinned |= crunch.s.gate < gate && crunch.s.gate * fair::LIFT < 1.4f && crunch.passage(), gate = crunch.s.gate;
    if (getenv("LAB_WHO") && (int)(t / DT) % 1200 == 1) roll(t);
    if (crunch.phase != was) {
      o.last[was] = in, o.phase[was] = std::max(o.phase[was], in), in = 0;
      if (was == CrunchNight::HEAT) {
        for (const auto &q : crunch.r)
          if (q.place == 1) b.won = derby::ENTRANT[&q - crunch.r].name;
        b.sec = o.last[was], b.vain /= std::max(1.f, steps_);
        if (whole) o.heat.push_back(b);
      }
      if (crunch.phase == CrunchNight::HEAT) b = Bout(), steps_ = 0, whole = was == CrunchNight::SET;
      if (crunch.phase == CrunchNight::COME) {
        int n = 0;
        for (int i = 0; i < derby::CARS; i++)
          if (const Vehicle *c = crunch.car(crunch.r[i])) n += len(flat(c->p - CrunchNight::bay(i).p)) > 3;
        o.astray = std::max(o.astray, n);
      }
      was = crunch.phase;
    }
    for (int i = 0; i < derby::CARS; i++) {
      const auto &q = crunch.r[i];
      const Vehicle *c = crunch.car(q);
      if (!c || !q.in) continue;
      if (was == CrunchNight::HEAT) {
        if (crunch.drives(q)) steps_++, b.vain += q.role == CrunchNight::FREE;
        if (q.last < fresh[i]) b.blows++, b.walls += ::crash.sh[c->id].foe < 0, b.hard = std::max(b.hard, ::crash.sh[c->id].bang);
        if (q.role == CrunchNight::OUT && role[i] != CrunchNight::OUT) b.each[i] = crunch.t, b.out[q.left <= 0 ? 0 : q.still > CrunchNight::STILL ? 1 : 2]++;
        b.fire += c->fireT > 0 || c->wrecked, b.off += q.role != CrunchNight::PARKED && fair::ring(c->p.x, c->p.z) > .5f;
      }
      role[i] = q.role, fresh[i] = q.last;
      if ((int)(t * 120) % 24 == 0) trail.push_back({c->p, i});
    }
  }
  return o;
}
static std::string repainted() {  // whose car has a colour or a name on it that is not his
  std::string s;
  for (int i = 0; i < derby::CARS; i++)
    if (const Vehicle *c = crunch.car(crunch.r[i]))
      if (c->dress != i || len(c->col - rgb(derby::ENTRANT[i].col)) > .01f) s += std::string(" ") + derby::ENTRANT[i].name;
  return s;
}
static void tell(const Evening &e) {
  for (const Bout &b : e.heat) {
    printf("%5.0f s  %3d blows, %2d on the wall, hardest %4.1f m/s, stuck %4.1f%%  out: %d broken %d stuck %d shy  %d burn, %d outside  won by %s\n        ", b.sec, b.blows, b.walls, b.hard, b.vain * 100, b.out[0], b.out[1], b.out[2], b.fire, b.off, b.won.c_str());
    for (int i = 0; i < derby::RENTAL; i++) printf("%s %.0f  ", derby::ENTRANT[i].name, b.each[i]);
    printf("\n");
  }
  for (int i = 1; i < 7; i++) printf("%s %.0f s  ", PHASE[i], e.phase[i]);
  printf("(the longest of each)\n%d not in their bays by then%s%s\n", e.astray, e.pinned ? ", THE GATE CAME DOWN ON SOMEBODY" : "", repainted().c_str());
}
static void watch(vec3 p, float yaw, float hour) {  // he comes to the bowl
  quiet();
  alone = true;
  gEnv.hour = hour;
  W.stream(p, {0, 0, 0}, true);
  player.toFoot(p, yaw);
  player.board = false;
  mcam.init = false;
  play(.5f);
}
static vec3 bench_(int row = 3, float z = fair::AZ - 6) {  // in the west stand
  const fair::Stand &S = fair::stand(0);
  return {S.at(S.deep * row + .25f), S.floor(row), z};
}
static void derbyHeats(int n, float hour) {
  watch(bench_(), 0, hour);
  trail.clear();
  tell(evening(n, hour, n * 420.f + 200));
  if (const char *dir = getenv("LAB_PICS")) {  // a plan of who drove where: ten colours, north is up
    const int w = 560, h = 1040;
    std::vector<uint8_t> px((size_t)w * h * 3, 24);
    auto dot = [&](float x, float z, vec3 c, int r) {
      const int u = (int)((x - fair::AX) * 11 + w / 2), v = (int)((z - 594) * 7);
      for (int a = -r; a <= r; a++)
        for (int b = -r; b <= r; b++)
          if (u + a >= 0 && u + a < w && v + b >= 0 && v + b < h)
            for (int k = 0; k < 3; k++) px[((size_t)(v + b) * w + u + a) * 3 + k] = (uint8_t)(255 * sqrtf(sat((&c.x)[k])));
    };
    for (float z = 594; z < 742; z += .3f)
      for (float x = -25; x < 25; x += .2f)
        if (fabsf(fair::ring(fair::AX + x, z)) < .2f) dot(fair::AX + x, z, {.4f, .4f, .4f}, 0);
    for (const auto &q : trail) dot(q.first.x, q.first.z, rgb(derby::ENTRANT[q.second].col), 1);
    png((std::string(dir) + "/derby_plan.png").c_str(), px, w, h);
  }
}
// He signs in at the pits and drives a heat with the keys, as well as Mad Marge does. What came of it.
struct Entry {
  long paid = 0;           // what he has more afterwards than before, the fee included
  int place = 0, hits = 0, wins = 0;
  float wait = 0, sec = 0;  // from the key to the first tick at the wheel; the heat
  bool sat = false, back = false, free = false;  // he got the rental; he stands at the sign again; no job runs any more
};
static Entry derbyEntry(float hour, bool drives = true, const std::function<void(int)> &each = nullptr) {  // each: every tick, with the step of the job
  Entry o;
  watch(fair::SIGN + vec3{0, .1f, 0}, 0, hour);
  hero.cash = 500;
  run(1);
  key(K_ACT, true), tick(), key(K_ACT, false);
  o.wait = run(4, [] { return hero.veh >= 0; });
  o.sat = hero.veh >= 0 && hero.veh == crunch.r[derby::RENTAL].car;
  if (!o.sat) return o;
  auto &q = crunch.r[derby::RENTAL];
  run(200, [&] {
    if (missions.st == 2 && drives && hero.veh >= 0) {
      Vehicle &c = cars.v[hero.veh];
      const VehCtl keep = c.in;
      if (q.last == 0) crunch.ease(q, c, 7);
      crunch.fight(q, c, DT);
      const VehCtl k = c.in;
      c.in = keep;
      game.in.down[K_UP] = k.thr > .1f, game.in.down[K_DOWN] = k.thr < -.1f || (k.brk > .1f && c.speed() > 1);
      game.in.down[K_LEFT] = k.steer < -.12f, game.in.down[K_RIGHT] = k.steer > .12f;
    } else
      hands(0, 0);
    if (missions.st == 2) o.sec += DT, o.place = q.place;
    if (missions.st >= 2) o.hits = q.hits;
    if (missions.st == 3 && !o.place) o.place = q.place;
    if (each && missions.cur >= 0) each(missions.st);
    return missions.cur < 0;
  });
  hands(0, 0);
  if (!o.place) o.place = q.place;
  run(1);
  o.paid = hero.cash - 500, o.wins = missions.heats, o.free = missions.cur < 0;
  o.back = hero.mode == PM_FOOT && near2(fair::SIGN, hero.p, 2, 2);
  return o;
}
static void derbyJoin(int n, float hour) {
  for (int i = 0; i < n; i++) {
    int step = 0;
    const Entry e = derbyEntry(hour, true, [&](int st) {
      if (st == step || missions.t < (st == 1 ? 2.5f : st == 2 ? 6 : 1)) return;
      step = st;
      static const char *const N[] = {"", "derby_grid", "derby_mine", "derby_over"};
      if (getenv("LAB_PICS") && !i && st < 4) play(.05f), shot(N[st]);
    });
    printf("%s place %d of 8, %d hard hits, %+ld dollars, %d heats won so far. He sat after %.1f s, the heat took %.0f s%s%s\n", e.sat ? "" : "NOBODY LET HIM IN:", e.place, e.hits, e.paid, e.wins, e.wait, e.sec, e.back ? "" : ", HE IS NOT BACK AT THE SIGN", e.free ? "" : ", THE JOB STILL RUNS");
  }
}
// The same evening in pictures: what somebody in the stands and somebody at the gate sees of it.
static void derbyShow(float hour) {
  watch(bench_(), 0, hour);
  people_();
  auto until = [&](CrunchNight::Phase p, float sec) { run(sec, [&] { return crunch.phase == p; }); };
  auto look = [&](const char *name, vec3 eye, vec3 at, float fov = .9f) {
    play(.05f);
    const View keep = seen;
    seen = from(eye, at, fov);
    shot(name);
    seen = keep;
  };
  const vec3 mid{fair::AX, fair::Y + 1, fair::AZ}, gate{fair::AX, fair::Y + 1.5f, fair::GATE_Z};
  play(6);
  shot("derby_stands");
  look("derby_heat", mid + vec3{-27, 7, 12}, mid + vec3{4, 0, -4});
  look("derby_low", mid + vec3{-21, 1.2f, 20}, mid + vec3{3, 0, -6});
  look("derby_gate_in", gate + vec3{4, .4f, -14}, gate);
  look("derby_board", mid + vec3{3, 2, -14}, fair::BOARD + vec3{0, 2.5f, 0}, .7f);
  until(CrunchNight::WON, 200), play(3);
  look("derby_won", mid + vec3{-27, 7, 12}, mid);
  until(CrunchNight::CLEAR, 60), play(14);
  look("derby_crew", mid + vec3{-20, 5, 22}, mid + vec3{0, 0, 26});
  play(8);
  look("derby_crew2", gate + vec3{-9, 3, 14}, gate);
  for (const auto &q : crunch.tug)
    if (const Vehicle *c = crunch.car(q); c && q.job != CrunchNight::Tug::WAIT) {
      look("derby_tug", c->p + c->right() * 5.f + c->fwd() * 3.f + vec3{0, 2.4f, 0}, c->p - c->fwd() * 2.f + vec3{0, .8f, 0});
      break;
    }
  look("derby_pits", gate + vec3{-24, 9, 4}, gate + vec3{0, 0, 24});
  until(CrunchNight::COME, 200), play(16);
  look("derby_come", mid + vec3{-22, 6, 30}, mid);
  until(CrunchNight::SET, 100), play(2);
  look("derby_set", mid + vec3{-22, 8, 34}, mid);
}
}  // namespace lab
