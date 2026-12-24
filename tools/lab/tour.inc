// lab tour [hour] [rain] [names]: the game as a player sees it: his own camera, his own interface, people and traffic about, in the middle of doing something.
namespace lab {
struct Stop {
  const char *name;
  vec3 at;
  float yaw;  // which way he looks; 0 is along +x, -PI/2 along -z (uptown)
  int ride;   // -1: on foot, -2: on the board
  float kmh;  // how fast he is on the way when it begins
  float sec;  // how long he goes on before the picture is taken
  int arm;    // a weapon he aims with, -2: he fires it too
  int stars;
};
static const Stop TOUR[] = {
    {"walk_7th", {452, 0, 300}, -PI / 2, -1, 0, 1.6f, -1, 0},      {"walk_side", {350, 0, 85}, 0, -1, 0, 1.6f, -1, 0},           {"walk_park", {600, 0, -960}, -.6f, -1, 0, 1.6f, -1, 0},
    {"walk_pier", {-470, 0, 60}, PI, -1, 0, 1.6f, -1, 0},          {"walk_east", {1155, 0, 300}, -PI / 2, -1, 0, 1.6f, -1, 0},    {"walk_nj", {-1568, 0, -250}, -PI / 2, -1, 0, 1.6f, -1, 0},
    {"aim_pistol", {260, 0, 210}, -PI / 2, -1, 0, 1.2f, WP_PISTOL, 0}, {"fire_smg", {788, 0, 480}, PI / 2, -1, 0, 1.2f, WP_SMG, 0}, {"fire_shotgun", {96, 0, -20}, -PI / 2, -1, 0, 1.2f, WP_SHOTGUN, 0},
    {"cab_7th", {440, 0, 620}, -PI / 2, VK_CAB, 45, 2.5f, -1, 0},  {"sedan_side", {700, 0, 380}, 0, VK_SEDAN, 40, 1.6f, -1, 0},  {"sport_west", {-458, 0, 700}, -PI / 2, VK_SPORT, 150, 2, -1, 0},
    {"muscle_5th", {792, 0, 900}, -PI / 2, VK_MUSCLE, 90, 2, -1, 0}, {"moto_8th", {264, 0, 700}, -PI / 2, VK_SPORTBIKE, 80, 2, -1, 0},  {"board_plaza", {470, 0, 200}, -PI / 2, -2, 0, 2.0f, -1, 0},
    {"chase_6th", {616, 0, 800}, -PI / 2, VK_SEDAN, 60, 9, -1, 3}, {"chase_foot", {968, 0, 200}, -PI / 2, -1, 0, 8, WP_PISTOL, 3}, {"bridge", {-700, 60, 0}, PI, VK_SEDAN, 70, 1.5f, -1, 0},
    {"swim", {-560, 0, -40}, PI, -1, 0, 3, -1, 0},
};
static void tour(float hour, float rain, int n, char **only) {
  alone = false;
  for (const Stop &s : TOUR) {
    if (n && std::none_of(only, only + n, [&](const char *w) { return strstr(s.name, w); })) continue;
    quiet();
    alone = false;
    dummy = -2;
    police.clear();
    traffic.level = 1;
    gEnv.hour = hour, gEnv.rain = gEnv.rate = rain, gEnv.wet = rain;
    vec3 at = s.at;
    if (s.at.y > 1) at.z = BR_Z;
    W.stream(at, {0, 0, 0}, true);
    int car = -1;
    if (s.ride >= 0) {
      std::vector<int> ln;
      gMap.around(at, 40, ln);
      float best = 1e9f, yaw = s.yaw;
      for (int l : ln)  // into the lane that goes his way
        for (float d = 0; d < gMap.lane[l].len; d += 2) {
          const vec3 p = gMap.at(l, d), e = gMap.at(l, std::min(gMap.lane[l].len, d + 1.f)) - p;
          if (gMap.lane[l].link || len(e) < .1f || dot(norm(e), yawDir(s.yaw)) < .8f) continue;
          if (const float q = len(flat(p - at)); q < best) best = q, at = {p.x, p.y, p.z}, yaw = atan2f(e.z, e.x);
        }
      const float deck = at.y;
      car = seat(s.ride, at, yaw, s.kmh / KMH);
      if (deck > 4) {  // seat() puts him on the ground, and a bridge is above that
        cars.v[car].p.y += deck - W.ground(at.x, at.z, 5).y;
        hero.p = cars.v[car].p;
      }
    } else {
      player.toFoot(onLand(at + vec3{0, 1.2f, 0}), s.yaw);
      player.board = s.ride == -2;
    }
    mcam.init = false;
    mcam.yaw = hero.yaw = s.yaw;
    gEnv.hour = hour;
    if (s.arm >= 0) arm(s.arm), hero.weapon = s.arm;
    if (s.stars) police.raise((float)s.stars, s.stars);
    if (car < 0) play(2.5f);  // the street fills
    Pilot me;
    if (s.ride == -2) key(K_BOARD, true), play(1 / 60.f), key(K_BOARD, false), play(.8f);
    const vec3 to = hero.p + yawDir(s.yaw) * 700;
    bool flash = false;
    for (float t = 0; t < s.sec && !flash; t += 1 / 60.f) {
      if (car >= 0 && hero.veh == car) {
        const VehCtl k = me.drive(cars.v[car], to, {0, 0, 0}, std::max(12.f, s.kmh / KMH), true, 1 / 60.f);
        game.in.down[K_UP] = k.thr > .1f, game.in.down[K_DOWN] = k.brk > .1f || k.thr < -.1f;
        game.in.down[K_LEFT] = k.steer < -.12f, game.in.down[K_RIGHT] = k.steer > .12f;
      } else if (s.arm < 0 || s.stars)
        key(K_UP, true), key(K_MANUAL, s.stars > 0);
      if (s.arm >= 0 && !s.stars) key(K_AIM, true), key(K_FIRE, strstr(s.name, "fire") && t > s.sec - .3f);
      if (s.stars) hero.heat = std::max(hero.heat, s.stars - .4f);
      play(1 / 60.f);
      if (strstr(s.name, "fire") && t > s.sec - .3f)
        for (auto &e : gEvents.last) flash = flash || (e.type == EV_SHOT && e.by == 0);
    }
    shot(fmt("tour_%s", s.name));
    game.in = Input();
  }
}
}  // namespace lab
