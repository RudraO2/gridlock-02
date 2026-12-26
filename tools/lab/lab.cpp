// Plays the real game by script, without window, sound or graphics card, and prints or draws what happens. See lab.sh.
#define GAME_TEST
#include "../../gridlock.cpp"
#include <list>
#include <map>
#include "screen.inc"
#include "tests.inc"
#include "looks.inc"
#include "tour.inc"
#include "craft.inc"
#include "cost.inc"
#include "cut.inc"
#include "ear.inc"
#include "see.inc"
#include "ground.inc"
#include "story.inc"
#include "lots.inc"
#include "zoo.inc"
#include "fire.inc"
#include "rules.inc"
#include "land.inc"
#include "crowd.inc"
#include "fair.inc"
#include "derby.inc"
#include "extras.inc"
#include "suite.inc"

namespace lab {
struct Args {
  int n;
  char **a;
  float num(int i, float o) const { return n > i ? (float)atof(a[i]) : o; }  // the first word after the name of the test is 2
  int whole(int i, int o) const { return (int)num(i, (float)o); }
  const char *word(int i) const { return n > i ? a[i] : nullptr; }
};
// Every test has its line here: its name, what may follow it, whether it needs pictures, and what it does.
static const struct Test {
  const char *name, *takes;
  bool looks;
  std::function<int(const Args &)> run;
} TESTS[] = {
    // held against limits
    {"suite", "[story road crash kerb feet arms law rules town fair lots cost smooth map save sound models zoo fire eyes ground]", false, [](const Args &q) { return suite(q.n - 2, q.a + 2); }},
    // driving
    {"drive", "[kind]", false, [](const Args &q) { const int k = q.whole(2, -1); return drive(k < 0 ? 0 : k, k < 0 ? VK_SPORTBIKE : k + 1), 0; }},
    {"crash", "", false, [](const Args &) { return crash(), 0; }},
    {"kerb", "", false, [](const Args &) { return kerb(), 0; }},
    {"stance", "", true, [](const Args &) { return stance(), 0; }},
    {"wreck", "[kind] [km/h]", true, [](const Args &q) { return wreck(q.whole(2, VK_SEDAN), q.num(3, 0)), 0; }},
    {"why", "[km/h]", false, [](const Args &q) { return why(q.num(2, 60)), 0; }},
    {"lots", "", false, [](const Args &) { return lotsShow(), 0; }},
    {"ride", "", true, [](const Args &) { return ride(), 0; }},
    {"cars", "[hour] [rain]", true, [](const Args &q) { return closeCars(q.num(2, 15), q.num(3, 0)), 0; }},
    {"car", "<kind> [hour] [rain] [mud] [dress]", true, [](const Args &q) { return oneCar(q.word(2) ? q.word(2) : "", q.num(3, 15), q.num(4, 0), q.num(5, 0), q.whole(6, -1)), 0; }},
    // weapons and trouble
    {"arms", "", false, [](const Args &) { return arms(), 0; }},
    {"far", "", false, [](const Args &) { return far(), 0; }},
    {"armory", "[weapon]", true, [](const Args &q) { const int w = q.whole(2, -1); return armoury(w < 0 ? 1 : w, w < 0 ? WP_N : w + 1), 0; }},
    {"guns", "[weapon]", true, [](const Args &q) { const int w = q.whole(2, -1); return guns(w < 0 ? 1 : w, w < 0 ? WP_N : w + 1), 0; }},
    {"holes", "[hour]", true, [](const Args &q) { return holes(q.num(2, 14)), 0; }},
    {"blasts", "", true, [](const Args &) { return blasts(), 0; }},
    {"boom", "[hour]", true, [](const Args &q) { return booms(q.num(2, 15)), 0; }},
    {"gas", "", true, [](const Args &) { return gasOnly(), 0; }},
    {"siege", "", true, [](const Args &) { return siege(), 0; }},
    {"lock", "[kind] [m/s]", false, [](const Args &q) { return lock(q.whole(2, 0), q.num(3, 20)), 0; }},
    {"rules", "", false, [](const Args &) { return rules(), 0; }},
    {"keys", "", true, [](const Args &) { return keyLooks(), 0; }},
    {"stars", "", true, [](const Args &) { return starLooks(), 0; }},
    {"law", "[stars] [goes]", false, [](const Args &q) { return law(q.whole(2, 3), q.whole(3, 4)), 0; }},
    {"fists", "[hour]", false, [](const Args &q) { return fistShow(q.num(2, 15)), 0; }},
    {"fistshow", "[hour]", true, [](const Args &q) { return fistShow(q.num(2, 15)), 0; }},
    {"chase", "[stars] [goes] [kind]", false, [](const Args &q) { return chase(q.whole(2, 3), q.whole(3, 4), q.whole(4, VK_SEDAN)), 0; }},
    // the story and the way into it
    {"story", "[job]", false, [](const Args &q) { const int m = q.whole(2, -1); return story(m < 0 ? 0 : m, m < 0 ? DEF_N : m + 1), 0; }},
    {"film", "job", true, [](const Args &q) { return film(q.whole(2, 1)), 0; }},
    {"first", "", true, [](const Args &) { return first(), 0; }},
    // looks
    {"crafts", "[hour] [name]", true, [](const Args &q) { return crafts(q.num(2, 15), q.word(3)), 0; }},
    {"wakes", "[hour]", true, [](const Args &q) { return wakes(q.num(2, 15)), 0; }},
    {"signs", "[page]", true, [](const Args &q) { return signs(q.whole(2, -1)), 0; }},
    {"boats", "", false, [](const Args &) { return boats(), 0; }},
    {"riverlaw", "[hour]", true, [](const Args &q) { return riverLaw(q.num(2, 21)), 0; }},
    {"voyage", "", false, [](const Args &) { return voyageShow(), 0; }},
    {"crafthands", "", true, [](const Args &) { return craftHands(), 0; }},
    {"jump", "[hour]", true, [](const Args &q) { return jumpShow(q.num(2, 15)), 0; }},
    {"work", "", false, [](const Args &) { return workShow(), 0; }},
    {"workshow", "[hour]", true, [](const Args &q) { return workLooks(q.num(2, 16)), 0; }},
    {"shoals", "x0 x1 z0 z1 step", false, [](const Args &q) { return shoals(q.num(2, -820), q.num(3, -480), q.num(4, -200), q.num(5, 520), q.num(6, 10)), 0; }},
    {"bounds", "", false, [](const Args &) { bool told; return printf("%.0f m past the line at the worst\n", bounds(true, told)), 0; }},
    {"chases", "", false, [](const Args &) { return chaseShow(), 0; }},
    {"flight", "", false, [](const Args &) { return flight(), 0; }},
    {"tour", "[hour] [rain] [names]", true, [](const Args &q) { return tour(q.num(2, 15), q.num(3, 0), std::max(0, q.n - 4), q.a + 4), 0; }},
    {"see", "[places]", true, [](const Args &q) { return see(q.n - 2, q.a + 2), 0; }},
    {"what", "x y z yaw pitch", false, [](const Args &q) { return what({q.num(2, 0), q.num(3, 1.7f), q.num(4, 0)}, q.num(5, 0), q.num(6, 0)), 0; }},
    {"folk", "[hour]", true, [](const Args &q) { return folk(q.num(2, 15)), 0; }},
    {"menus", "", true, [](const Args &) { return menus(), 0; }},
    {"hud", "", true, [](const Args &) { return hudParts(), 0; }},
    {"touch", "", true, [](const Args &) { return fingers(), 0; }},
    {"pad", "", true, [](const Args &) { return padHands(), 0; }},
    {"icon", "", false, [](const Args &) { return icon(), 0; }},
    {"park", "", true, [](const Args &) { return park(), 0; }},
    {"tiers", "", true, [](const Args &) { return tiers(), 0; }},
    {"probe", "", true, [](const Args &) { return probe(), 0; }},
    {"crowds", "", false, [](const Args &) { return crowds(), 0; }},
    {"fair", "[hour]", true, [](const Args &q) { return fairShow(q.num(2, 20.5f)), 0; }},
    {"fairclose", "", false, [](const Args &) { return fairClose(), 0; }},
    {"fairfolk", "[hour]", true, [](const Args &q) { return fairFolk(q.num(2, 20.5f)), 0; }},
    {"derby", "[hour]", true, [](const Args &q) { return derbyShow(q.num(2, 21)), 0; }},
    {"entry", "[how many] [hour]", true, [](const Args &q) { return derbyJoin(q.whole(2, 1), q.num(3, 21)), 0; }},
    {"heats", "[how many] [hour]", false, [](const Args &q) { return derbyHeats(q.whole(2, 3), q.num(3, 19)), 0; }},
    {"extras", "[hour]", false, [](const Args &q) { return extraPictures(q.num(2, 15)), 0; }},
    // animals
    {"zoo", "[hour]", true, [](const Args &q) { return zoo_(q.num(2, 15)), 0; }},
    {"zoowatch", "[x] [z] [hour] [minutes] [pictures]", true, [](const Args &q) { return zooWatch({q.num(2, -190), 0, q.num(3, 1)}, q.num(4, 15), q.num(5, 3), q.whole(6, 8)), 0; }},
    {"zooday", "[x] [z] [hour] [minutes]", false, [](const Args &q) { return zooTalk({q.num(2, -190), 0, q.num(3, 1)}, q.num(4, 15), q.num(5, 3)), 0; }},
    {"ground", "[hour]", true, [](const Args &q) { return ground(q.num(2, 14)), 0; }},
    {"zooseeds", "[x] [z] [hour] [from] [to]", false, [](const Args &q) { return zooSeeds({q.num(2, -190), 0, q.num(3, 640)}, q.num(4, 22.5f), q.whole(5, 0), q.whole(6, 4)), 0; }},
    {"zooround", "[hour]", true, [](const Args &q) { return zooRound(q.num(2, 15)), 0; }},
    {"zooleash", "[hour]", true, [](const Args &q) { return zooLeash(q.num(2, 11)), 0; }},
    {"zooeyes", "[hour]", true, [](const Args &q) { return zooEyes(q.num(2, 22)), 0; }},
    {"bear", "[hour]", true, [](const Args &q) { return bearShow(q.num(2, 15)), 0; }},
    {"deer", "", false, [](const Args &) { return deerShow(), 0; }},
    // fire
    {"burn", "[hour] [scene] [rain]", true, [](const Args &q) { return burn(q.num(2, 15), q.whole(3, -1), q.num(4, 0)), 0; }},
    {"singe", "[hour]", true, [](const Args &q) { return singe(q.num(2, 15)), 0; }},
    // sound
    {"hear-guns", "", false, [](const Args &) { return hearGuns(), 0; }},
    {"hear-car", "[kind]", false, [](const Args &q) { return hearCar(q.whole(2, VK_SEDAN)), 0; }},
    {"hear-street", "", false, [](const Args &) { return hearStreet(), 0; }},
    {"hear-venues", "", false, [](const Args &) { return hearVenues(), 0; }},
    {"hear-trouble", "", false, [](const Args &) { return hearTrouble(), 0; }},
    {"hear-hits", "", false, [](const Args &) { return hearHits(), 0; }},
    {"hear-zoo", "", false, [](const Args &) { return hearZoo(), 0; }},
    // time
    {"smooth", "", false, [](const Args &) { return smooth_(), 0; }},
    {"hitch", "[km/h]", false, [](const Args &q) { return hitch(q.num(2, 110)), 0; }},
    {"land", "", false, [](const Args &) { return land(), 0; }},
    {"portraits", "", true, [](const Args &) { return portraits(), 0; }},
    {"plants", "[hour]", true, [](const Args &q) { return plants(q.num(2, 15)), 0; }},
    {"cost", "[place]", false, [](const Args &q) { return cost(q.word(2)), 0; }},
    {"sizes", "", false, [](const Args &) { return sizes(), 0; }},
    {"passes", "[place]", true, [](const Args &q) { return cost(q.word(2)), 0; }},
};
}  // namespace lab

int main(int n, char **a) {
  const lab::Test *test = nullptr;
  for (auto &t : lab::TESTS)
    if (n > 1 && !strcmp(t.name, a[1])) test = &t;
  if (!test) {
    for (auto &t : lab::TESTS) printf("%s %s\n", t.name, t.takes);
    return 1;
  }
  setenv("LAB_SELF", a[0], 1);
  if (!strcmp(test->name, "suite") && n != 3) return lab::suite(n - 2, a + 2);  // it starts the parts one after the other, each in a game of its own
  if (test->looks || getenv("LAB_SEE")) {
    int w = 1280, h = 720;
    if (const char *z = getenv("LAB_SIZE")) sscanf(z, "%dx%d", &w, &h);
    lab::screen(w, h);
  } else
    gwLoadGL(nullptr, false);
  snd.begun = strncmp(test->name, "hear", 4) != 0;  // sounds are only made for the tests that record them
  if (const char *t = getenv("LAB_TIER")) R.tier = atoi(t);
  lab::cutShaders();
  game.init();
  front.title = false;
  missions.done = missions.told = (1u << DEF_N) - 1;  // nobody rings while something else is being tried. A test of the story, or a new game, begins at the beginning again
  missions.call.clear(), gDash.clearJob(), gDash.line.clear();
  const int result = test->run({n, a});
  fflush(stdout);
  W.shut();
  _exit(result);
}
