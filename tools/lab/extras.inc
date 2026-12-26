// The extras: whether what the card is given of them is sound, and how they look in every moment and in all degrees of detail.
namespace lab {
struct Extra_ {
  int n[Extras::LODS] = {}, tri[Extras::LODS] = {}, odd = 0;  // vertices and triangles of all six bodies
  float far_ = 0, reach = 0;                                  // metres: how far a vertex gets between two moments that follow each other; and from the middle of the ball round all of them
  size_t bytes = 0;
};
static Extra_ extraMeasures(bool rich) {
  Extra_ o;
  extras.dress();
  const Extras::Cast c = Extras::make(extras.look, rich);
  const size_t layer = c.at.size() / Extras::MOMENTS;
  auto at = [&](int f, int v) { const int16_t *p = &c.at[f * layer + v * 4]; return vec3{p[0] / 8192.f, p[1] / 8192.f, p[2] / 8192.f}; };
  auto follows = [&](int a, int b) {
    for (int f = 0; f < Extras::MOMENTS; f++)
      for (int v = 0; v < c.n && f == a; v++) o.far_ = std::max(o.far_, len(at(a, v) - at(b, v)));
  };
  for (int k = 0; k < Extras::BODIES * Extras::LODS; k++) o.n[k % Extras::LODS] += (int)c.body[k].v.size(), o.tri[k % Extras::LODS] += (int)c.body[k].i.size() / 3;
  for (int first : {(int)Extras::WALK, (int)Extras::RUN})
    for (int i = 0; i < 8; i++) follows(first + i, first + (i + 1) % 8);
  const GpuMesh &m = extras.mesh[0][0];
  for (int f = 0; f < Extras::MOMENTS; f++)
    for (int v = 0; v < c.n; v++) o.reach = std::max(o.reach, len(at(f, v) - m.c) - len(m.h));
  o.odd = c.odd, o.bytes = c.at.size() * 2;
  return o;
}
static const char *const MOMENT[Extras::MOMENTS] = {"sit -60", "sit -30", "sit", "sit 30", "sit 60", "lean -60", "lean -30", "lean", "lean 30", "lean 60", "stand -60", "stand -30", "stand", "stand 30", "stand 60",
                                                    "sip", "clap", "clap 2", "rise", "up", "up 2", "bravo", "bravo 2", "walk", "walk 2", "walk 3", "walk 4", "walk 5", "walk 6", "walk 7", "walk 8",
                                                    "run", "run 2", "run 3", "run 4", "run 5", "run 6", "run 7", "run 8", "chains", "fly", "astride"};
// lab extras [hour]: all moments of one body beside each other, then the six bodies in each degree of detail.
static void extraPictures(float hour) {
  if (getenv("LAB_SAY")) {  // which bodies have more in one moment than in another
    extras.dress();
    for (int b = 0; b < Extras::BODIES; b++)
      for (int d = 0; d < Extras::LODS; d++) {
        printf("body %d.%d:", b, d);
        for (int f = 0; f < Extras::MOMENTS; f++) {
          Mesh m;
          MB mb(&m);
          const Skel k = Extras::pose(extras.look[b], b, f);
          d == Extras::AWAY ? drawFar(mb, k, extras.look[b]) : drawPerson(mb, k, extras.look[b], d ? 2 : 1);
          const size_t n = m.v.size();
          Extras::prop(mb, k, b, f, d);
          printf(" %zu+%zu", n, m.v.size() - n);
        }
        printf("\n");
      }
  }
  people_();
  for (bool rich : {false, true}) {
    const Extra_ e = extraMeasures(rich);
    printf("%s: vertices %d / %d / %d, triangles of one %d / %d / %d, %.1f MB, %d odd ones, a step moves %.2f m at most, %.2f m outside its ball\n", rich ? "rich" : "low ", e.n[0], e.n[1], e.n[2], e.tri[0] / 6, e.tri[1] / 6,
           e.tri[2] / 6, e.bytes / 1048576.f, e.odd, e.far_, e.reach);
  }
  if (!scr.w) return;
  quiet();
  alone = true;
  const vec3 at{796, 0, 640};
  W.stream(at, {0, 0, 0}, true);
  player.toFoot(at + vec3{0, W.ground(at.x, at.z, 5).y, 40}, -PI / 2);
  player.board = false;
  play(.5f);
  gEnv.hour = hour;
  auto picture = [&](const std::string &name, const std::function<void()> &who, vec3 eye, vec3 to, float fov) {
    seen = from(eye, to, fov * RAD);
    game.also = who, shot(name), game.also = nullptr;
  };
  const float y = W.ground(at.x, at.z, 5).y;
  auto place = [&](int f, float x, float z) {  // feet on the ground, whatever he does
    const bool walks = f >= Extras::WALK && f < Extras::CHAINS;
    return mTrans(vec3{at.x + x, y + (walks ? 0 : f == Extras::CHAINS || f == Extras::FLY || f == Extras::ASTRIDE ? .6f : fair::BENCH), at.z + z}) * mQuat(qaxis({0, 1, 0}, -PI / 2 + .5f));
  };
  for (int b = 0; b < Extras::BODIES; b++)
    picture(fmt("extras_body%d", b), [&] {
      for (int f = 0; f < Extras::MOMENTS; f++) extras.show((uint32_t)(b + 6 * (256 * 9 + 100)), place(f, (f % 14 - 6.5f) * .95f, -(f / 14) * 2.2f), {f, f, 0}, 1);
    }, at + vec3{0, y + 3.4f, 9}, at + vec3{0, y + .7f, -2}, 58);
  for (int back = 0; back < 2; back++)
    picture(back ? "extras_behind" : "extras_side", [&] {  // how they sit, lean, get up: from the side and from behind
      static const int F[] = {Extras::SIT + 2, Extras::LEAN + 2, Extras::SIP, Extras::RISE, Extras::STAND + 2, Extras::UP, Extras::CHAINS, Extras::ASTRIDE};
      for (int i = 0; i < 24; i++) {
        const mat4 X = place(F[i % 8], (i % 8 - 3.5f) * 1.15f, -(i / 8) * 1.7f) * mQuat(qaxis({0, 1, 0}, back ? PI - .9f : PI / 2 - .5f));
        extras.show((uint32_t)(i / 8 * 2 + (i & 1) + 6 * (43 * (i * 5 % 16) + 11)), X, {F[i % 8], F[i % 8], 0}, 1);
      }
    }, at + vec3{0, y + 1.6f, 6.2f}, at + vec3{0, y + .55f, -1}, 62);
  for (int d = 0; d < Extras::LODS; d++)
    picture(fmt("extras_far%d", d), [&] {
      static const int F[] = {Extras::SIT + 2, Extras::LEAN + 3, Extras::STAND + 1, Extras::SIP, Extras::CLAP, Extras::UP, Extras::UP + 1, Extras::BRAVO, Extras::WALK + 1, Extras::RUN + 2, Extras::FLY, Extras::RISE};
      for (int i = 0; i < 24; i++) extras.show((uint32_t)(i % 6 + 6 * (43 * (i * 7 % 16) + 11)), place(F[i % 12], (i % 12 - 5.5f) * .95f, -(i / 12) * 1.9f), {F[i % 12], F[i % 12], 0}, d ? d == 1 ? 20.f : 90.f : 1.f);
    }, at + vec3{0, y + 2.4f, 7.5f}, at + vec3{0, y + .75f, -1}, 58);
}
}  // namespace lab
