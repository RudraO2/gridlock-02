// lab see [names]: pictures of the places in scenes.txt, or of all. LAB_GLSL=gridlock.cpp reads the texts of the shaders from that file, so that work on them needs no build.
namespace lab {
struct Scene_ {
  std::string name;
  vec3 eye;
  float yaw, pitch, fov, hour, rain;
  bool land;
};
static std::vector<Scene_> scenes() {
  std::vector<Scene_> o;
  const char *root = getenv("GRIDLOCK_ROOT"), *own = getenv("LAB_SCENES");
  FILE *f = fopen(own ? own : (std::string(root ? root : ".") + "/tools/lab/scenes.txt").c_str(), "r");
  if (!f) return o;
  char line[400], n[80], y[40];
  while (fgets(line, sizeof line, f)) {
    Scene_ s;
    if (line[0] == '#' || sscanf(line, "%79s %f %39s %f %f %f %f %f %f", n, &s.eye.x, y, &s.eye.z, &s.yaw, &s.pitch, &s.fov, &s.hour, &s.rain) != 9) continue;
    s.name = n, s.land = y[0] == '~', s.eye.y = (float)atof(y + s.land);
    o.push_back(s);
  }
  fclose(f);
  return o;
}
static void see(int n, char **want) {
  for (const Scene_ &s : scenes()) {
    bool on = n == 0;
    for (int i = 0; i < n; i++) on |= s.name == want[i];
    if (!on) continue;
    const double t0 = gwNow();
    quiet();
    alone = false;
    traffic.level = 1;
    gEnv.hour = s.hour;
    gEnv.rain = gEnv.rate = std::max(0.f, s.rain);
    gEnv.wet = fabsf(s.rain);
    vec3 e = s.eye;
    W.stream({e.x, 0, e.z}, {0, 0, 0}, true);
    if (s.land) e.y += W.ground(e.x, e.z, 5).y;
    const float a = s.yaw * RAD, b = s.pitch * RAD;
    const vec3 d{cosf(a) * cosf(b), sinf(b), sinf(a) * cosf(b)}, back = e - flat(d) * 7.f;
    const vec3 stand = inRiver(back.x) ? vec3{-262, 0, e.z} : back;  // he himself stays out of the picture
    player.toFoot({stand.x, W.ground(stand.x, stand.z, 5).y, stand.z}, a);
    player.board = false;
    mcam.init = false;
    mcam.yaw = a;
    play(2.5f);
    W.stream({e.x, 0, e.z}, {0, 0, 0}, true);
    gEnv.hour = s.hour;
    seen = from(e, e + d * 20.f, s.fov * RAD);
    shot("see_" + s.name, 5);
    printf("  %.1f s\n", gwNow() - t0);
  }
}
}  // namespace lab
