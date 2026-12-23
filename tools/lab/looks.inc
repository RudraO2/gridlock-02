// Scenes to be looked at: played by script and drawn with screen.inc.
namespace lab {
static int steps = 0;  // pictures the game has shown so far, sixty a second
static void play(float sec) {  // like run(), but with the camera, the menus and the streaming of a real game
  for (int n = (int)lroundf(sec * 60); n-- > 0; steps++) {
    seen = game.advance(1 / 60.f, true);
    clean();
  }
}
static View from(vec3 eye, vec3 at, float fov = .8f) {
  View v;
  v.eye = eye, v.at = at, v.fov = fov;
  return v;
}
// A car after a crash at several speeds: as the player sees it, and the dented side from close by.
static void wreck(int kind, float only) {
  for (float kmh : {45.f, 80.f, 130.f}) {
    if (only > 0) kmh = only;
    quiet();
    alone = true;
    const vec3 at{796, 0, 640};
    const int i = seat(kind, at, -PI / 2, kmh / KMH);
    Vehicle &c = cars.v[i];
    c.p.y = W.ground(at.x, at.z, 5).y + .1f;
    const int wall = block(c.p + vec3{0, 0, -(6 + kmh / KMH * .3f)}, 0, 6, .5f, 3);
    hands(0, 0);
    play(1.5f);
    unblock(wall);
    hands(0, 1);
    play(.7f);
    shot(fmt("wreck%d_%.0f", kind, kmh));
    const vec3 f = c.fwd(), r = c.right();
    seen = from(c.p + f * 4.4f + r * 2.2f + vec3{0, 1.3f, 0}, c.p + vec3{0, .5f, 0});
    shot(fmt("wreck%d_%.0f_near", kind, kmh));
    seen = from(c.p + f * 3.1f + r * .9f + vec3{0, 1.7f, 0}, c.p + f * 1.3f + vec3{0, .75f, 0});
    shot(fmt("wreck%d_%.0f_hood", kind, kmh), 1);
    hands(0, 0);
    if (only > 0) break;
  }
}
static void menus() {
  quiet();
  alone = false;
  player.toFoot({500, W.ground(500, 250, 5).y, 250}, -PI / 2);
  play(1);
  shot("street");
  game.mode = Game::PAUSE;
  for (auto p : {Front::HOME, Front::KEYS, Front::OPTIONS, Front::STATS}) {
    front.page = p;
    front.pageT = 0;
    front.title = false;
    play(1);
    shot(fmt("menu_%d", (int)p), 1);
  }
  game.mode = Game::PLAY;
}
}  // namespace lab
