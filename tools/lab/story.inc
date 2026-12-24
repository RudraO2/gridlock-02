// Plays the jobs of the story from their first word to JOB DONE. It does not drive from one place to the next, it jumps there: what is tried is whether the script
// goes on, whether every car, person and place it needs is there, and whether the end can be reached. How far one gets in how much time is another matter.
namespace lab {
struct Told {
  bool done = false;
  float secs = 0;
  int st = 0, stages = 0;
  std::string task;   // what he was to do when it stopped
  std::string mouse;  // a hint that speaks of a mouse to somebody who holds a gamepad or a phone
};
static void jump(vec3 p, vec3 v = {0, 0, 0}, bool air = false) {  // he, or whatever he sits in, is somewhere else
  W.stream({p.x, 0, p.z}, {0, 0, 0}, true);
  const float y = air ? p.y : W.ground(p.x, p.z, p.y + 1.5f).y;
  if (hero.veh < 0) {
    player.toFoot({p.x, y, p.z}, hero.yaw);
    return;
  }
  Vehicle &c = cars.v[hero.veh];
  for (auto &o : cars.v)
    if (o.on && o.id != c.id && !o.mission && len2(flat(o.p - p)) < 90) cars.remove(o.id);
  c.p = {p.x, y + (air ? 0 : .12f), p.z};
  c.v = v, c.w = {0, 0, 0};
  const float a = len(flat(v)) > 1 ? atan2f(v.z, v.x) : c.yaw();
  c.q = qaxis({0, 1, 0}, -a);
  hero.p = c.p;
}
static std::function<void(int, int, float)> watching;  // called again and again while a job is played: which, which stage, how long it has lasted
static Told job(int m, float most = 240) {
  Told o;
  missions.cur = -1;
  quiet();
  alone = false;
  traffic.level = .12f;
  missions.done = missions.told = (1u << DEF_N) - 1 & ~(1u << m);
  missions.failed = -1;
  missions.restT = missions.failT = 0;
  missions.call.clear();
  gDash.line.clear();
  gDash.big.clear();
  hero.veh = -1;
  hero.hp = 1;
  jump(DEF[m].at + yawDir(DEF[m].yaw) * 2.f);
  play(.5f);
  missions.begin(m, false);
  float next = 0, beat = 0, still = 0;
  int was = -1;
  const float step = 1 / 60.f;
  auto car = [&](int k) { return missions.veh(k); };
  for (; o.secs < most && missions.cur == m; o.secs += step) {
    play(step);
    hero.hp = 1, hero.dead = hero.busted = false;
    const int st = missions.st;
    still = st == was ? still + step : 0;
    if (st != was) o.stages++;
    was = o.st = st;
    if (watching) watching(m, st, still);
    if (!gDash.task.empty()) o.task = gDash.task;
    if (const std::string &q = gDash.tip; gDash.tipT > 0 && q.find("mouse") != q.npos && (padWords(q).find("mouse") != q.npos || fingerWords(q).find("mouse") != q.npos)) o.mouse = q;
    if (!gDash.line.empty() && (gDash.lineT += step * 4) > gDash.line.front().dur) gDash.line.pop_front(), gDash.lineT = 0;  // nobody draws the words, so nobody turns the page
    if ((missions.talking() || missions.own) && (beat += step) > .5f) {
      beat = 0;
      key(K_OK, true);
      play(step);
      key(K_OK, false);
    }
    if (missions.talking() || missions.own || places.busy() || (next -= step) > 0) continue;
    next = .4f;
    if (getenv("LAB_SAY")) printf("  %5.1f s, stage %d: he is at %.0f %.0f %.0f, goal %s %.0f %.0f %.0f, %zu men, \"%s\"\n", o.secs, st, hero.p.x, hero.p.y, hero.p.z, gDash.goalOn ? "at" : "none", gDash.goal.x, gDash.goal.y, gDash.goal.z, missions.goons.size(), gDash.task.c_str());
    // what only skill can do, he is given
    if (m == 0) {
      if (st == 0) player.toBoard(), sk8.cb.names.push_back("Kickflip");
      if (st == 1 && sk8.st != SK_GRIND) {
        int best = 0;
        for (size_t i = 0; i < W.rails.size(); i++)
          if (W.rails[i].p.size() > 1 && len(W.rails[i].p[0] - gDash.goal) < (W.rails[best].p.empty() ? 1e9f : len(W.rails[best].p[0] - gDash.goal))) best = (int)i;
        sk8.pos = W.rails[best].p[0], sk8.vel = norm(W.rails[best].p[1] - W.rails[best].p[0]) * 5.f;
        sk8.startGrind(best, .1f, 0);
      }
      if (st == 2) sk8.score += 500;
      continue;
    }
    if (hero.heat > 0 && still > 4 && m != 11) hero.heat = 0, police.clear();  // they have lost him
    if (m == 5 && st == 1 && missions.aboard(0)) {  // the stunt he really does: throttle open and nothing else, as the director says
      if (still > 1 && still < 2) {
        Vehicle &c = *car(0);
        c.p = {-279, W.ground(-279, 961, 4).y + .05f, 961}, c.q = qaxis({0, 1, 0}, -PI), c.v = c.w = {0, 0, 0};
        mcam.yaw = PI;
      }
      hands(0, 1);
      continue;
    }
    if (m == 5 && st == 2) continue;
    hands(0, 0);
    if (m == 6 && st == 2) {
      for (int i = 0; i < 6; i++)
        if (Vehicle *c = car(i))
          if (!c->wrecked) {
            c->health = .4f, c->hitT = 1;
            break;
          }
      continue;
    }
    if (m == 8 && st == 2) {
      if (Vehicle *c = car(0)) c->health = .5f;
      continue;
    }
    if (m == 10 && st == 2 && missions.aboard(0) && missions.num[1] == 1) {
      jump({DECK_END.x - 9, 14, DECK_END.z}, {-22, 0, 0}, true);
      next = 6;
      continue;
    }
    if (m == 11 && st == 4 && missions.num[2] >= 1) {
      jump({AT_RIVER.x + 40, 4, AT_RIVER.z}, {18, 0, 0}, true);
      next = 6;
      continue;
    }
    if (m >= 12) {  // Sal's: what is shot at falls
      for (size_t i = 0; i < gallery.mark.size(); i++)
        if (gallery.mark[i].down < 0) {
          gallery.hit((int)i, Gallery::middle(gallery.mark[i]), {-1, 0, 0});
          break;
        }
      if (m != 16 || st == 2)
        if (st == 2 || (m == 15 && st >= 2))
          for (int g : missions.goons)
            if (police.alive(g)) police.hit(g - NPC_N, police.a[g - NPC_N].p, {0, 0, 0}, 9);
      if (m == 14 && st == 1) {
        const vec3 p = hero.p + vec3{0, .5f, 3};
        const int i = cars.spawn(VK_SEDAN, p, 0, VM_PARKED);
        player.enter(i), player.wire = 0;
        continue;
      }
      if (m == 14 && st == 2)
        if (Vehicle *c = car(missions.cnt); c && !c->wrecked) {
          cars.explode(c->id, DR_PLAYER);
          continue;
        }
      if (m == 16 && st == 2) {
        for (int i = 0; i < 6; i++)
          if (Vehicle *c = car(i); c && !c->wrecked) {
            cars.explode(c->id, DR_PLAYER);
            break;
          }
        continue;
      }
      if (m == 15 && st == 2) continue;
    }
    if (!gDash.goalOn) continue;
    // into the car the job asks for, or on to the next place
    const int want = missions.pull;
    if (want >= 0 && want != hero.veh && cars.v[want].on && len(cars.v[want].p - gDash.goal) < 3) {
      if (hero.veh >= 0) cars.v[hero.veh].driver = DR_NONE, hero.veh = -1;
      jump(cars.v[want].p + vec3{0, .5f, 3});
      player.enter(want);
      player.wire = 0;
      continue;
    }
    int k = -1;
    for (int i = 0; i < 12; i++)
      if (const Vehicle *c = car(i); c && c->id != hero.veh && len(c->p - gDash.goal) < 1) k = c->id;
    if (k >= 0 && hero.veh < 0) {
      jump(cars.v[k].p + vec3{0, .5f, 3});
      player.enter(k);
      player.wire = 0;
      continue;
    }
    const vec3 to = gDash.goal + (m == 10 && st == 2 && missions.num[1] == 0 ? vec3{0, 0, 6} : vec3{0, 0, 0});  // there he has to be past the jets, not between them
    if (len(flat(to - hero.p)) > 20) {  // he comes along the streets, and looks where he is going
      const auto way = gMap.route(hero.p, to);
      for (size_t i = way.size(); i-- > 1;)
        if (const vec3 w = flat(way[i] - way[i - 1]); len(w) > 3) {
          hero.yaw = mcam.yaw = atan2f(w.z, w.x);
          break;
        }
    }
    jump(to);
  }
  o.done = missions.done >> m & 1;
  hands(0, 0);
  if (missions.cur >= 0) missions.clean(), missions.cur = -1;
  hero.veh = -1;
  return o;
}
static void story(int from, int to) {
  for (int m = from; m < to; m++) {
    const double t0 = gwNow();
    const Told o = job(m);
    printf("%2d %-26s %s after %5.1f s, %2d stages, stopped in stage %d: \"%s\"  (%.1f s of this machine)\n", m, DEF[m].name, o.done ? "done  " : "FAILED", o.secs, o.stages, o.st, o.task.c_str(), gwNow() - t0);
    fflush(stdout);
  }
}
// lab film <job>: pictures of a job, two of every stage: as he comes into it, and a while later.
static void film(int m) {
  std::map<int, int> n;
  watching = [&](int job_, int st, float still) {
    int &k = n[st];
    if ((k == 0 && still > .3f) || (k == 1 && still > 2.5f)) shot(fmt("film_%02d_%d%c", job_, st, 'a' + k), 2), k++;
  };
  const Told o = job(m, 60);
  watching = nullptr;
  printf("%s %s after %.0f s\n", DEF[m].name, o.done ? "done" : "not done", o.secs);
}
}  // namespace lab
