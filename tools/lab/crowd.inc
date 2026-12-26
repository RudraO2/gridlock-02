// How many people are about, where and at what hour.
namespace lab {
// He comes from far away, so that everybody is placed anew, and stands there for a while.
static void visit(vec3 p, float hour, float sec, float rain = 0) {
  quiet();
  alone = false;
  gEnv.hour = hour, gEnv.rain = gEnv.rate = gEnv.wet = rain;
  W.stream(p, {0, 0, 0}, true);
  player.toFoot(p, 0);
  player.board = false;
  mcam.init = false;
  life.me = {1e6f, 0, 0};
  run(sec);
}
struct Crowd {
  int bodies = 0, figures = 0, fixed = 0;  // who lives near him; who walks farther off; those of the first who sell, sit or stand somewhere
  int all() const { return bodies + figures; }
};
static Crowd crowd() {
  Crowd o;
  for (const auto &n : life.npc) o.bodies += n.on, o.fixed += n.on && (n.site >= 0 || n.post >= 0 || n.puppet);
  for (const auto &f : life.fig) o.figures += f.link >= 0;
  return o;
}
static vec3 footing(float x, float z, float y = 5) { return {x, W.ground(x, z, y).y, z}; }
struct Steps {
  int seen = 0;               // how many different people
  float jump = 0, turn = 0;  // the longest step and the sharpest turn anybody makes within one tick
  std::string who;
};
// Follows everybody who walks, near and far, for some seconds.
static Steps follow(vec3 p, float sec) {
  visit(p, 15, 2);
  struct Was {
    vec3 p;
    float yaw;
    long at;
    bool far_;
    int link;
  };
  std::map<int, Was> was;
  Steps o;
  for (long t = 0; t < (long)(sec / DT); t++) {
    tick();
    auto look = [&](int id, vec3 q, float yaw, bool far_, int link) {
      auto [it, fresh] = was.try_emplace(id, Was{q, yaw, t, far_, link});
      if (Was &w = it->second; !fresh) {
        if (w.at == t - 1) {
          if (const float d = len(flat(q - w.p)); d > o.jump) {
            o.jump = d;
            if (getenv("LAB_SAY")) printf("%.2f s: %d makes %.2f m, %s to %s, way %d to %d\n", t * DT, id, d, w.far_ ? "figure" : "body", far_ ? "figure" : "body", w.link, link);
          }
          if (const float a = fabsf(wrapPi(yaw - w.yaw)); far_ && w.far_ && a > o.turn) o.turn = a, o.who = fmt("%.1f s, way %d to %d", t * DT, w.link, link);
        }
        w = {q, yaw, t, far_, link};
      }
    };
    for (const auto &n : life.npc)
      if (n.on && n.mode == Life::M_WALK && n.rag < 0) look(n.id, n.p, n.yaw, false, n.link);
    for (const auto &f : life.fig)
      if (f.link >= 0) look(f.id, life.spot(life.at(f.link), f.s, f.lat), Life::toYaw(life.at(f.link).d) + f.turn, true, f.link);
  }
  o.seen = (int)was.size();
  return o;
}
static void crowds() {
  static const struct {
    const char *name;
    float x, z;
  } PLACES[] = {{"the skate block", -10, 10},  {"theater district", 440, 60}, {"midtown", 595, 330},  {"garment district", 180, 640}, {"hell's kitchen", -330, 60},
                {"the east side", 1130, 250}, {"the upper side", 180, -1010},    {"park", 420, -1160},     {"piers", -690, -270},          {"palisade heights", -1550, 80},
                {"the fair", -1489, 478}};
  static const float HOURS[] = {4, 8, 13, 18, 22};
  printf("%-18s", "bodies+figures/stay");
  for (float h : HOURS) printf("  %12.0f:00", h);
  printf("\n");
  for (auto &q : PLACES) {
    printf("%-18s ", q.name);
    for (float h : HOURS) {
      W.stream({q.x, 0, q.z}, {0, 0, 0}, true);
      visit(footing(q.x, q.z, fair::in(q.x, q.z) ? fair::Y + 2 : 45), h, 12);
      const Crowd c = crowd();
      printf("  %3d+%3d/%2d r%2.0f", c.bodies, c.figures, c.fixed, life.rIn);
    }
    printf("  %s\n", DS_NAME[districtAt(hero.p)]);
  }
  alone = true;
}
}  // namespace lab
