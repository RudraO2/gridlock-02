static const char *UN[] = {"TENEMENT","BROWNSTONE","LOFT","PREWAR","POSTWAR","HOTEL","OFFICE","SLAB","THEATRE","GARAGE","BANK","RETAIL","SITE","PARKING","POCKET","SHED","FIRE"};
static const char *ITN(int k) { static const char *PN[] = {"LAMP","SIGNAL","HYDRANT","MAILBOX","NEWSBOX","TRASH","PHONE","METER","CONE","SAWHORSE","BENCH"}; return k < 11 ? PN[k] : k == PR_HOTDOG ? "HOTDOG" : k == PR_CART ? "CART" : k == PR_NEWSSTAND ? "NEWSSTAND" : k == PR_SHELTER ? "SHELTER" : k == PR_SHED ? "SHED" : k == Kit::IT_SUBWAY ? "SUBWAY" : k == Kit::IT_VENT ? "VENT" : k == Kit::IT_STEAM ? "STEAM" : "OTHER"; }
int main(int argc, char **argv) {
  gMap.build();
  if (argc > 1) {  // check a list of points: name x z
    FILE *f = fopen(argv[1], "r"); char nm[80]; float x, z;
    while (fscanf(f, "%79s %f %f", nm, &x, &z) == 3) {
      const Block *b = gMap.blockAt(x, z);
      const char *st = gMap.nameAt({x, 0, z});
      if (!b) { printf("%-22s (%8.1f,%8.1f) no block, near %s, %s\n", nm, x, z, st, DS_NAME[districtAt({x, 0, z})]); continue; }
      bool onpad = false; for (auto &p : b->pad) onpad |= Kit::inside(p, {x, z});
      auto lots = Kit::plan(*b); int in = -1; for (size_t i = 0; i < lots.size(); i++) if (Kit::inside(lots[i].p, {x, z})) in = (int)i;
      float kerb = 1e9f; for (auto &p : b->pad) for (auto &s : Kit::sides(p)) { vec2 q{x, z}; float t = clampf(dot(q - s.a, s.d), 0, s.L); kerb = std::min(kerb, len(q - s.a - s.d * t)); }
      auto fu = Kit::furnish(*b, lots); float best = 1e9f; const char *bn = "-"; for (auto &it : fu.item) { float d = len(vec2{it.p.x - x, it.p.z - z}); if (d < best) best = d, bn = ITN(it.kind); }
      float cs = 1e9f; for (auto &s : fu.spot) cs = std::min(cs, len(vec2{s.p.x - x, s.p.z - z}));
      printf("%-22s (%8.1f,%8.1f) %s kerb %.1f, %s, special %d, nearest %s %.1f, parked %.1f, %s, %s\n", nm, x, z, onpad ? "pad" : "ROAD", kerb, in >= 0 ? UN[lots[in].use] : "walk", b->special, bn, best, cs, st, DS_NAME[districtAt({x, 0, z})]);
    }
    return 0;
  }
  int deep[4] = {}, jopen = 0, jshut = 0; float jw = 0;
  for (auto &b : gMap.block) {
    auto lots = Kit::plan(b);
    for (auto &l : lots) for (auto &t : l.tier) {
      if (t.y0 >= .1f) continue;
      Kit::Lot q = l; q.p = t.p; q.face = t.face;
      for (size_t i = 0; i < t.p.size(); i++) {
        vec2 A = t.p[i], B = t.p[(i + 1) % t.p.size()]; float w = len(B - A);
        if (w < .06f || t.face[i] < Kit::FC_STREET) continue;
        vec2 r = norm(B - A), n{-r.y, r.x};
        auto mods = Kit::modules(q, i, b.id);
        for (size_t k = 0; k < mods.size(); k++) {
          auto &m = mods[k]; vec2 c = A + r * (m.x + m.w * .5f);
          const char *ds = DS_NAME[districtAt({c.x, 0, c.y})];
          auto deepOK = [&](float D, float hw) { return Kit::inside(q.p, c - n * D - r * hw) && Kit::inside(q.p, c - n * D + r * hw); };
          if (m.kind == Kit::MD_BANK) { deep[0]++; if (m.w > 13.5f && deepOK(9.5f, 5.5f)) deep[1]++, printf("BANKDEEP,%.1f,%.1f,%.2f,%.2f,%.1f,%s,%s\n", c.x, c.y, n.x, n.y, m.w, gMap.nameAt({c.x + n.x * 6, 0, c.y + n.y * 6}), ds); }
          if (m.kind == Kit::MD_SHOP && Kit::fascias()[m.art].trade == 'j') {
            const auto &s = Kit::fascias()[m.art]; int seed = l.seed * 97 + (int)(i * 13 + k) + b.id * 5; Rng rr(seed);
            (void)rr.i(4); (void)rr.r(2.7f, 12); (void)rr.chance(.5f); bool shut = rr.chance(.3f);
            (shut ? jshut : jopen)++; printf("JEWEL,%.1f,%.1f,%.2f,%.2f,%.1f,%d,%s,%s,%s\n", c.x, c.y, n.x, n.y, m.w, shut, s.name, gMap.nameAt({c.x + n.x * 6, 0, c.y + n.y * 6}), ds);
          }
          if (m.kind == Kit::MD_WALL && m.w > 2.2f) printf("WALL,%.1f,%.1f,%.2f,%.2f,%.1f,%d,%d,%s,%s,%s\n", c.x, c.y, n.x, n.y, m.w, b.i, b.n, gMap.nameAt({c.x + n.x * 6, 0, c.y + n.y * 6}), ds, UN[l.use]);
          if (m.kind == Kit::MD_LOBBY || m.kind == Kit::MD_DOCK || m.kind == Kit::MD_APT || m.kind == Kit::MD_DOOR || m.kind == Kit::MD_STOOP || m.kind == Kit::MD_FIRE) printf("DOOR,%d,%.1f,%.1f,%.2f,%.2f,%.1f,%d,%d,%s,%s,%s,%d\n", m.kind, c.x, c.y, n.x, n.y, m.w, b.i, b.n, gMap.nameAt({c.x + n.x * 6, 0, c.y + n.y * 6}), ds, UN[l.use], l.floors);
        }
      }
    }
  }
  fprintf(stderr, "banks %d, deep enough %d; jewellers open %d shut %d\n", deep[0], deep[1], jopen, jshut);
}
