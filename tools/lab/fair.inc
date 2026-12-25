// The fair: its rides, its hours and who is about.
namespace lab {
static void fairAt(vec3 p, float yaw, float hour) {  // he stands there with $100, and nobody else does
  quiet();
  alone = true;
  gEnv.hour = hour;
  W.stream(p, {0, 0, 0}, true);
  player.toFoot(p, yaw);
  player.board = false;
  hero.cash = 100;
  mcam.init = false;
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
  while (extras.due()) extras.make();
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
