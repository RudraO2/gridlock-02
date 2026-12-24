// Cars that stand about off the streets: in the tow pound, on the roof of the terminal, in driveways. From afar they are only drawn, close by they are real.
namespace lab {
struct Yard {
  int spaces = 0, real = 0, twice = 0, hollow = 0;  // twice: a real car and the box that stands for it at the same time. hollow: drawn, but nothing to bump into
};
template <class F>
static void spaces(F &&f) {
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE)
      for (int i = t->lot0; i < t->lot0 + t->nlot; i++) f(W.lot[i]);
}
static Yard yard(vec3 c, float R) {
  Yard o;
  spaces([&](ParkSpot &k) {
    if (k.kind < 0 || len(k.p - c) > R) return;
    const bool box = W.sol[k.sol0].yb > W.sol[k.sol0].y0, away = gTime - k.gone < 900;
    o.spaces++;
    o.real += k.car >= 0;
    o.twice += k.car >= 0 && box;
    o.hollow += k.car < 0 && !away && !box;
  });
  return o;
}
struct Pound {
  Yard near, back;
  int all = 0, shot = 0, blown = 0, left = 0;  // left: real ones that nobody touched and that are still there when he is far away
  float hop = 0;                               // how far one of them moves by itself when it wakes up
  bool taken = false, empty = false;           // he got in and drove off, and the space knows it
};
static Pound pound() {
  Pound o;
  quiet();
  alone = false;
  traffic.level = .2f;
  const vec3 lane{-512, 1, 634};
  player.toFoot(onLand(lane), PI);
  mcam.yaw = PI;
  W.stream(lane, {0, 0, 0}, true);
  play(2);
  o.near = yard(hero.p, 25);
  o.all = yard(hero.p, 140).spaces;
  // one that is left alone sleeps where it was drawn
  spaces([&](ParkSpot &k) {
    if (k.car < 0 || o.hop > 0) return;
    Vehicle &v = cars.v[k.car];
    const vec3 p = v.p;
    v.mode = VM_SIM, v.idle = 0;
    play(1);
    o.hop = std::max(len(v.p - p), 1e-4f);
  });
  // from as high as a roof at one far away that is the first thing on its line
  const vec3 eye = hero.p + vec3{0, 7, 0};
  ParkSpot *far_ = nullptr;
  vec3 d;
  spaces([&](ParkSpot &k) {
    if (far_ || k.kind < 0 || k.car >= 0 || !k.firm || len(k.p - eye) < 72) return;
    d = norm(k.p + vec3{0, .7f, 0} - eye);
    const Player::Struck h = Player::trace(eye, d, 160, 0, -1);
    if (h.sol == k.sol0 || h.sol == k.sol0 + 1) far_ = &k;
  });
  if (far_) {
    player.bullet(eye, d, 160, 30, 0, -1);
    const int c = cars.nearest(far_->p + vec3{0, .7f, 0}, .4f);
    o.shot = c >= 0 && cars.v[c].health < 1;
    if (getenv("LAB_SAY")) printf("  shot at %.0f %.1f %.0f from %.0f m: car %d, health %.2f\n", far_->p.x, far_->p.y, far_->p.z, len(far_->p - eye), c, c >= 0 ? cars.v[c].health : -1);
    play(.5f);
  }
  // a rocket among those at the far end
  const vec3 boom = onLand({-590, 1, 629.5f});
  arsenal.blast(boom, 1.6f, 9.5f, 0);
  play(.5f);
  for (auto &v : cars.v) o.blown += v.on && len(v.p - boom) < 14 && v.health < 1;
  police.clear(), hero.heat = 0;
  // he takes one and drives off
  ParkSpot *mine = nullptr;
  spaces([&](ParkSpot &k) {
    if (k.car >= 0 && !k.locked && cars.v[k.car].s().cls == VC_CAR && fabsf(k.p.z - 627) < 1 && (!mine || len(k.p - hero.p) < len(mine->p - hero.p))) mine = &k;
  });
  if (mine) {
    const int id = mine->car;
    const Vehicle &v = cars.v[id];
    player.toFoot(v.p + v.right() * -(v.s().half.z + .5f) + v.fwd() * .2f, v.yaw());
    play(.2f);
    key(K_ENTER, true), play(.1f), key(K_ENTER, false);
    play(4);
    o.taken = hero.veh == id;
    hands(0, v.fwd().z > 0 ? 1.f : -1.f);
    play(1.6f);
    hands(0, 0);
    o.empty = mine->car < 0 && gTime - mine->gone < 30 && !mine->firm;
  }
  o.back = yard(hero.p, 140);
  jump({796, 1, 640});
  play(2);
  for (auto &v : cars.v) o.left += v.on && v.gen >= Traffic::PARKED + Traffic::LOT && v.health >= 1 && v.id != hero.veh;
  if (hero.veh >= 0) cars.v[hero.veh].driver = DR_NONE, hero.veh = -1;
  return o;
}
static void lotsShow() {
  const Pound o = pound();
  printf("the pound: %d cars, within 25 m %d, of them %d real, %d twice, %d hollow\n", o.all, o.near.spaces, o.near.real, o.near.twice, o.near.hollow);
  printf("one moves %.3f m when it wakes; a bullet from 72 m finds a real car: %s; a rocket hurts %d; taken: %s, its space is empty: %s; %d are left behind\n", o.hop, o.shot ? "yes" : "NO", o.blown,
         o.taken ? "yes" : "NO", o.empty ? "yes" : "NO", o.left);
}
}  // namespace lab
