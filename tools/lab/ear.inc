// Records what a player would hear: the game runs as usual, and after every picture its mixer is asked for the sound of that picture. WAV files go to where the pictures
// go; tools/lab/hear.py measures them and draws them. Nobody here can listen, so this is how sounds are judged: by level, spectrum and shape in time.
namespace lab {
static struct Tapes {
  std::vector<float> l, r;
  bool on = false;
  void picture() {  // 1/60 of a second
    float a[735], b[735];
    game.mix();
    for (int at = 0; at < 735; at += 245) snd.Mixer::render(a + at, b + at, 245);
    if (!on) return;
    l.insert(l.end(), a, a + 735), r.insert(r.end(), b, b + 735);
  }
  void start() { on = true, l.clear(), r.clear(); }
  void save(const std::string &name) {
    on = false;
    const char *d = getenv("LAB_PICS") ? getenv("LAB_PICS") : "work/lab-pics";
    FILE *f = fopen((std::string(d) + "/" + name + ".wav").c_str(), "wb");
    if (!f) return;
    const uint32_t n = (uint32_t)l.size(), bytes = n * 4;
    auto u32 = [&](uint32_t v) { fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { fwrite(&v, 2, 1, f); };
    fwrite("RIFF", 1, 4, f), u32(36 + bytes), fwrite("WAVEfmt ", 1, 8, f), u32(16), u16(1), u16(2), u32(44100), u32(44100 * 4), u16(4), u16(16), fwrite("data", 1, 4, f), u32(bytes);
    for (uint32_t i = 0; i < n; i++)
      for (float v : {l[i], r[i]}) u16((uint16_t)(int16_t)lroundf(clampf(v, -1, 1) * 32767));
    fclose(f);
    printf("sound %s, %.1f s\n", name.c_str(), n / 44100.f);
    fflush(stdout);
  }
} tape;
static void listen(float sec, const std::function<void(int)> &each = [](int) {}) {
  for (int k = 0; k < (int)lroundf(sec * 60); k++) {
    each(k);
    seen = game.advance(1 / 60.f, true);
    clean();
    tape.picture();
  }
}
static void ears_() {
  while (!snd.settled()) gwSleep(.02);
  printf("all sounds were made in %.1f s\n", snd.genMs / 1000);
  snd.music = false;
}
static void hearGuns() {
  ears_();
  stage({796, 0, 640}, -PI / 2);
  for (int w : {WP_PISTOL, WP_REVOLVER, WP_SMG, WP_SHOTGUN, WP_RIFLE, WP_SNIPER}) {
    arm(w);
    mcam.yaw = hero.yaw = -PI / 2;
    key(K_AIM, true);
    listen(1.2f);
    tape.start();
    const bool full = w == WP_SMG || w == WP_RIFLE;
    listen(.25f);
    for (int s = 0; s < (full ? 1 : 2); s++) {
      key(K_FIRE, true);
      listen(full ? .8f : .08f);
      key(K_FIRE, false);
      listen(1.7f);
    }
    key(K_RESET, true);
    listen(.1f);
    key(K_RESET, false);
    listen(3);
    tape.save(fmt("gun_%02d", w));
    key(K_AIM, false);
    listen(.3f);
  }
}
static void hearCar(int kind) {
  ears_();
  quiet();
  alone = true;
  const int i = seat(kind, {796, 0, 900}, -PI / 2, 0);
  listen(1);
  snd.tune(ST_OFF);  // the engine alone; before this the car tunes in for itself
  listen(1);
  tape.start();
  listen(1.5f);
  hands(0, 1);
  listen(9);
  hands(0, 0);
  listen(1.5f);
  hands(0, -1);
  listen(2.5f);
  hands(0, 0);
  printf("speed at the end %.0f km/h; station %d, radio %.2f, boom box %.2f, title music %.2f, music %d\n", len(cars.v[i].v) * KMH, (int)snd.station, snd.in.radio, snd.in.boom, snd.in.theme, (int)snd.music);
  listen(.6f);
  tape.save(fmt("car_%02d", kind));
}
static void hearStreet() {
  ears_();
  for (auto &p : PLACES) {
    goTo(p);
    listen(2);
    tape.start();
    listen(10);
    tape.save(std::string("street_") + p.name);
    hands(0, 0);
  }
}
// Places that can be heard. First each kind by itself, at its open door and through the wall, then three streets in the evening: how far a place stands out from the street
// around it, near its door and twenty metres on.
static const char *VENUE_NAME[VE_N] = {"blues", "house", "latin", "kitchen", "laundry", "arcade", "grill", "sign", "organ"};
static float rms(const std::vector<float> &v) {
  double q = 0;
  for (float x : v) q += x * x;
  return (float)sqrt(q / std::max<size_t>(1, v.size()));
}
struct VenueSound {
  float open, shut, peak, low;  // loudness at the door and through the wall, highest point, share of the power below 200 Hz through the wall
};
static VenueSound venueSound(int kind, bool save) {
  VenueSound o{};
  for (int shut = 0; shut < 2; shut++) {
    Venue v;
    VenueIn q;
    q.key = 4711 + kind * 97, q.kind = kind, q.gain = 1, q.open = shut ? 0 : 1;
    v.begin(q);
    std::vector<float> w(44100 * 12), lo(w.size());
    for (size_t i = 0; i + 32 <= w.size(); i += 32) v.run(&w[i], 32);
    Svf f;
    f.set(200, .7f);
    for (size_t i = 0; i < w.size(); i++) lo[i] = f.lp(w[i]);
    (shut ? o.shut : o.open) = rms(w);
    if (shut) o.low = powf(rms(lo) / std::max(1e-9f, rms(w)), 2);
    for (float x : w) o.peak = std::max(o.peak, fabsf(x));
    if (!save) continue;
    tape.l = w, tape.r = w;
    for (auto *t : {&tape.l, &tape.r})
      for (float &x : *t) x *= .5f;
    tape.save(fmt("venue_%s_%s", VENUE_NAME[kind], shut ? "wall" : "door"));
  }
  return o;
}
static void hearVenues() {
  ears_();
  for (int k = 0; k < VE_N; k++) {
    const VenueSound o = venueSound(k, true);
    printf("%-8s at the door %.3f, through the wall %.3f (%.0f %% of it below 200 Hz), peak %.2f\n", VENUE_NAME[k], o.open, o.shut, o.low * 100, o.peak);
  }
  static const struct {
    const char *name;
    vec3 at;
    float hour;
  } S[] = {{"10th", {-79, 0, 36}, 21}, {"9th", {100, 0, -150}, 21}, {"8th", {276, 0, 80}, 22}};
  for (auto &q : S) {
    quiet();
    alone = false;
    traffic.level = .3f;
    gEnv.hour = q.hour;
    W.stream(q.at, {0, 0, 0}, true);
    // the nearest door with something behind it
    float best = 1e9f;
    vec3 door = q.at;
    int kind = 0;
    for (const Emitter &e : W.emit)
      if (e.kind >= EM_VENUE && e.kind < EM_VENUE + VE_KITCHEN && len(e.p - q.at) < best) best = len(e.p - q.at), door = e.p, kind = e.kind - EM_VENUE;
    const vec3 along{0, 0, 1};
    for (float d : {1.5f, 7.f, 20.f, 45.f}) {
      const vec3 p = onLand(door + vec3{door.x < q.at.x ? 1.5f : -1.5f, 1, 0} + along * d);
      player.toFoot(p, 0);
      mcam.init = false;
      listen(2.5f);
      std::string who;
      for (const VenueIn &v : ears.spots)
        if (v.gain > .002f) who += fmt(" %s %.3f%s", VENUE_NAME[v.kind], v.gain, v.open > .5f ? " open" : "");
      tape.start();
      listen(5);
      const float all = rms(tape.l);
      if (d < 21) tape.save(fmt("venue_%s_%.0f", q.name, d));
      tape.on = false;
      printf("%s, %s %.0f m along the street: loudness %.4f; heard:%s\n", q.name, VENUE_NAME[kind], d, all, who.c_str());
    }
  }
}
static void hearTrouble() {
  ears_();
  stage({796, 0, 640}, -PI / 2);
  listen(1);
  tape.start();
  listen(.5f);
  const vec3 h = hero.p;
  Vehicle dummyCar = cars.v[cars.spawn(VK_SEDAN, h + vec3{0, 0, -16}, 0, VM_PARKED)];
  own(dummyCar.id);
  arsenal.blast(h + vec3{0, .5f, -16}, 1, 7, 0);
  listen(3.5f);
  hero.dead = false, hero.hp = 1;
  arsenal.blast(h + vec3{4, .5f, -70}, 1, 7, 0);
  listen(3.5f);
  tape.save("blast");
  quiet();
  alone = true;
  const int i = seat(VK_SEDAN, {796, 0, 640}, -PI / 2, 17);
  const int wall = block(cars.v[i].p + vec3{0, 0, -30}, 0, 6, .5f, 3);
  tape.start();
  hands(0, 1);
  listen(4);
  hands(0, 0);
  listen(1);
  tape.save("crash");
  unblock(wall);
}
// What bullets do: each kind of hit by itself, then real bullets past his head and into a car, a pool of fire, and a blast close by.
static void hearHits() {
  ears_();
  stage({796, 0, 640}, -PI / 2);
  quiet();
  alone = true;
  listen(1);
  static const struct { int sfx, n; const char *name; } KIND[] = {{SX_WHIZ, 5, "whiz"}, {SX_TUNK, 4, "tunk"}, {SX_CLINK, 3, "clink"}, {SX_THUP, 3, "thup"}, {SX_PLANK, 3, "plank"}, {SX_RICO, 5, "rico"}};
  for (auto &k : KIND) {
    tape.start();
    listen(k.n * .7f + .4f, [&](int f) {
      if (f % 42 == 6 && f / 42 < k.n) snd.push({k.sfx, f / 42, .5f, 0, 1, 0, 0, true});
    });
    tape.save(std::string("hit_") + k.name);
  }
  const int before = (int)snd.notes;
  int heard[SX_N] = {};
  Vehicle &c = cars.v[cars.spawn(VK_SEDAN, hero.p + vec3{0, 0, -9}, 0, VM_PARKED)];
  own(c.id);
  tape.start();
  listen(6, [&](int f) {
    hero.hp = 1;
    if (f % 30 == 0 && f < 240) {  // a policeman 25 m behind him who misses to the left, to the right, over his head
      const vec3 o = hero.p + vec3{2, 1.6f, 25}, to = hero.p + vec3{f % 60 ? 1.1f : -1.1f, 1.6f + (f % 90 ? 0 : .5f), 0};
      noiseAt(SX_SHOT, o, 1.15f);
      player.bullet(o, norm(to - o), 70, .2f, DR_COP, -1);
    }
  });
  tape.save("shot_at");
  for (long i = before; i < snd.notes; i++) heard[snd.note[i % Audio::NOTES].sfx]++;
  printf("noted: whiz %d, tunk %d, stone %d, clink %d\n", heard[SX_WHIZ], heard[SX_TUNK], heard[SX_RICO], heard[SX_CLINK]);
  quiet();
  tape.start();
  listen(.5f);
  arsenal.smash(hero.p + vec3{0, .2f, -5}, 0);
  listen(7);
  tape.save("fire");
  fires.clear(), fx.hearth.clear();
  snd.music = false;
  listen(3);
  hero.hp = 1;
  tape.start();
  listen(1);
  arsenal.blast(hero.p + vec3{0, .5f, -11}, 1, 6, 0);
  float most = 0;
  listen(7, [&](int) { most = std::max(most, ears.daze), hero.hp = std::max(hero.hp, .5f); });
  tape.save("blast_near");
  printf("his ears were dulled to %.2f\n", most);
}
}  // namespace lab
