static const char *SHOP[] = {"LUCKY 7 DELI","NEEDLE DROP RECORDS","GOLDEN STAR PIZZA","CYBER LOUNGE","REWIND VIDEO","DOWNTOWN BOARDS","BEEPER KING","SUNSHINE LAUNDROMAT","JADE GARDEN","1 HOUR PHOTO","FULTON HARDWARE","99c DREAMS","FADE KINGS","CHECKS CASHED","ORCHARD LIQUORS","TWIN DONUT","KICKS & CAPS","ELDRIDGE PAWN","LUCKY NAILS","BOROUGH COMICS","INK & STEEL","LA FLOR BAKERY","DELANCEY FABRICS"};
static const char *INN[] = {"HOTEL WINTHROP","THE BELCOURT","HOTEL EDGEMONT","MIDTOWN PLAZA INN","THE COLLINS ARMS","HOTEL ST. CLAIR"};
int main(int argc, char **argv) {
  gMap.build();
  std::map<int,int> kinds, open_;
  std::map<char,int> trades;
  for (auto &b : gMap.block) {
    auto lots = Kit::plan(b);
    for (auto &l : lots)
      for (size_t ti = 0; ti < l.tier.size(); ti++) {
        const Kit::Tier &t = l.tier[ti];
        if (t.y0 >= .1f) continue;
        Kit::Lot q = l; q.p = t.p; q.face = t.face;
        for (size_t i = 0; i < t.p.size(); i++) {
          vec2 A = t.p[i], B = t.p[(i + 1) % t.p.size()];
          float w = len(B - A);
          if (w < .06f || t.face[i] < Kit::FC_STREET) continue;
          vec2 r = norm(B - A), n{-r.y, r.x};
          auto mods = Kit::modules(q, i, b.id);
          for (size_t k = 0; k < mods.size(); k++) {
            auto &m = mods[k];
            vec2 c = A + r * (m.x + m.w * .5f);
            const char *st = gMap.nameAt({c.x + n.x * 6, 0, c.y + n.y * 6});
            const char *ds = DS_NAME[districtAt({c.x, 0, c.y})];
            kinds[m.kind]++;
            if (m.kind == Kit::MD_SHOP) trades[Kit::fascias()[m.art].trade]++;
            if (m.kind == Kit::MD_OLD) {
              Rng rg(l.seed * 97 + (int)(i * 13 + k) + b.id * 5);
              bool gated = rg.chance(.12f);
              bool left = rg.chance(.5f);
              if (m.art == 12) left = false;
              float dx = (left ? m.x + .35f : m.x + m.w - .35f - 1.15f) + .575f;
              vec2 d = A + r * dx;
              if (!gated) open_[m.art]++;
              printf("OLD,%d,%s,%d,%.1f,%.1f,%.2f,%.2f,%.1f,%d,%d,%d,%s,%s,%.1f\n", m.art, SHOP[m.art], gated, d.x, d.y, n.x, n.y, m.w, b.id, b.i, b.n, st, ds, l.G);
            } else if (m.kind == Kit::MD_SHOP)
              printf("SHOP,%d,%s,%c,%.1f,%.1f,%.2f,%.2f,%.1f,%d,%d,%d,%s,%s\n", m.art, Kit::fascias()[m.art].name, Kit::fascias()[m.art].trade, c.x, c.y, n.x, n.y, m.w, b.id, b.i, b.n, st, ds);
            else if (m.kind == Kit::MD_BANK || m.kind == Kit::MD_HOTEL || m.kind == Kit::MD_THEATRE || m.kind == Kit::MD_FIRE || m.kind == Kit::MD_STOOP)
              printf("%s,%d,%s,%d,%.1f,%.1f,%.2f,%.2f,%.1f,%d,%d,%d,%s,%s\n", m.kind == Kit::MD_BANK ? "BANK" : m.kind == Kit::MD_HOTEL ? "HOTEL" : m.kind == Kit::MD_THEATRE ? "THEATRE" : m.kind == Kit::MD_FIRE ? "FIRE" : "STOOP", m.art, m.kind == Kit::MD_HOTEL ? INN[m.art] : "-", l.floors, c.x, c.y, n.x, n.y, m.w, b.id, b.i, b.n, st, ds);
          }
        }
        if (l.use == Kit::US_GARAGE) {
          float a = 0, e = 0; int g = Kit::garageBay(q, b.id, a, e);
          if (g >= 0) { vec2 A = t.p[g], r = norm(t.p[(g + 1) % t.p.size()] - A), n{-r.y, r.x}, c = A + r * ((a + e) * .5f);
            printf("GARAGE,0,-,%d,%.1f,%.1f,%.2f,%.2f,%.1f,%d,%d,%d,%s,%s\n", l.floors, c.x, c.y, n.x, n.y, e - a, b.id, b.i, b.n, gMap.nameAt({c.x + n.x * 6, 0, c.y + n.y * 6}), DS_NAME[districtAt({c.x, 0, c.y})]); }
        }
      }
    for (auto &l : lots) if (l.use == Kit::US_PARKING) { vec2 c{0,0}; for (vec2 q : l.p) c = c + q * (1.f / l.p.size()); printf("LOT,0,-,0,%.1f,%.1f,0,0,%.0f,%d,%d,%d,%s,%s\n", c.x, c.y, fabsf(polyArea(l.p)), b.id, b.i, b.n, "", DS_NAME[districtAt({c.x, 0, c.y})]); }
    auto f = Kit::furnish(b, lots);
    static const char *PN[] = {"LAMP","SIGNAL","HYDRANT","MAILBOX","NEWSBOX","TRASH","PHONE","METER","CONE","SAWHORSE","BENCH"};
    for (auto &it : f.item) printf("ITEM,%d,%s,0,%.2f,%.2f,%.3f,0,0,%d,%d,%d,,\n", it.kind, it.kind < 11 ? PN[it.kind] : it.kind == PR_HOTDOG ? "HOTDOG" : it.kind == PR_CART ? "CART" : it.kind == PR_NEWSSTAND ? "NEWSSTAND" : it.kind == PR_SHELTER ? "SHELTER" : it.kind == PR_SHED ? "SHED" : it.kind == Kit::IT_SUBWAY ? "SUBWAY" : it.kind == Kit::IT_VENT ? "VENT" : "OTHER", it.p.x, it.p.z, it.yaw, b.id, b.i, b.n);
    for (auto &it : f.spot) printf("SPOT,%d,-,0,%.2f,%.2f,%.3f,0,0,%d,%d,%d,,\n", it.want, it.p.x, it.p.z, it.yaw, b.id, b.i, b.n);
  }
  fprintf(stderr, "blocks %zu nodes %zu lanes %zu\n", gMap.block.size(), gMap.node.size(), gMap.lane.size());
  for (auto &k : kinds) fprintf(stderr, "module kind %d: %d\n", k.first, k.second);
  for (auto &k : open_) fprintf(stderr, "open room %d %s: %d\n", k.first, SHOP[k.first], k.second);
  for (auto &k : trades) fprintf(stderr, "painted front %c: %d\n", k.first, k.second);
}
