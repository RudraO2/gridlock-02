// Plays the real game by script, without window, sound or graphics card, and prints or draws what happens. See lab.sh.
#define GAME_TEST
#include "../../gridlock.cpp"
#include <list>
#include <map>
#include "screen.inc"
#include "tests.inc"
#include "looks.inc"
#include "cost.inc"
#include "cut.inc"
#include "ear.inc"
#include "see.inc"
#include "zoo.inc"
#include "suite.inc"

int main(int n, char **a) {
  const std::string what = n > 1 ? a[1] : "";
  auto num = [&](int i, float o) { return n > i ? (float)atof(a[i]) : o; };
  static const char *LOOK[] = {"wreck", "menus", "guns", "hud", "blasts", "probe", "ride", "siege", "gas", "touch", "pad", "park", "tiers", "see", "cars", "folk", "armory", "boom", "zoo", "zoowatch", "zooround", "zooleash", "zooeyes"};
  setenv("LAB_SELF", a[0], 1);
  if (what == "suite" && n == 2) return lab::suite(0, nullptr);  // it starts the parts one after the other, each in a game of its own
  bool look = getenv("LAB_SEE") || what == "passes";
  for (auto q : LOOK) look |= what == q;
  if (look) {
    int w = 1280, h = 720;
    if (const char *z = getenv("LAB_SIZE")) sscanf(z, "%dx%d", &w, &h);
    lab::screen(w, h);
  } else
    gwLoadGL(nullptr, false);
  snd.begun = what.compare(0, 4, "hear");  // sounds are only made for the tests that record them
  if (const char *t = getenv("LAB_TIER")) R.tier = atoi(t);
  lab::cutShaders();
  game.init();
  front.title = false;
  int result = 0;
  const int one = (int)num(2, -1);
  if (what == "drive") lab::drive(one < 0 ? 0 : one, one < 0 ? VK_SPORTBIKE : one + 1);
  else if (what == "crash") lab::crash();
  else if (what == "kerb") lab::kerb();
  else if (what == "arms") lab::arms();
  else if (what == "far") lab::far();
  else if (what == "chase") lab::chase((int)num(2, 3), (int)num(3, 4), (int)num(4, VK_SEDAN));
  else if (what == "law") lab::law((int)num(2, 3), (int)num(3, 4));
  else if (what == "lock") lab::lock((int)num(2, 0), num(3, 20));
  else if (what == "why") lab::why(num(2, 60));
  else if (what == "wreck") lab::wreck((int)num(2, VK_SEDAN), num(3, 0));
  else if (what == "menus") lab::menus();
  else if (what == "guns") lab::guns(one < 0 ? 1 : one, one < 0 ? WP_N : one + 1);
  else if (what == "hud") lab::hudParts();
  else if (what == "probe") lab::probe();
  else if (what == "blasts") lab::blasts();
  else if (what == "ride") lab::ride();
  else if (what == "siege") lab::siege();
  else if (what == "gas") lab::gasOnly();
  else if (what == "touch") lab::fingers();
  else if (what == "pad") lab::padHands();
  else if (what == "icon") lab::icon();
  else if (what == "park") lab::park();
  else if (what == "tiers") lab::tiers();
  else if (what == "hear-guns") lab::hearGuns();
  else if (what == "hear-car") lab::hearCar((int)num(2, VK_SEDAN));
  else if (what == "hear-street") lab::hearStreet();
  else if (what == "hear-trouble") lab::hearTrouble();
  else if (what == "hear-hits") lab::hearHits();
  else if (what == "suite") result = lab::suite(n - 2, a + 2);
  else if (what == "see") lab::see(n - 2, a + 2);
  else if (what == "cars") lab::closeCars(num(2, 15), num(3, 0));
  else if (what == "folk") lab::folk(num(2, 15));
  else if (what == "boom") lab::booms(num(2, 15));
  else if (what == "zoo") lab::zoo_(num(2, 15));
  else if (what == "zoowatch") lab::zooWatch({num(2, -190), 0, num(3, 1)}, num(4, 15), num(5, 3), (int)num(6, 8));
  else if (what == "zooround") lab::zooRound(num(2, 15));
  else if (what == "zooleash") lab::zooLeash(num(2, 11));
  else if (what == "zooeyes") lab::zooEyes(num(2, 22));
  else if (what == "hear-zoo") lab::hearZoo();
  else if (what == "zooday") lab::zooTalk({num(2, -190), 0, num(3, 1)}, num(4, 15), num(5, 3));
  else if (what == "armory") lab::armoury(one < 0 ? 1 : one, one < 0 ? WP_N : one + 1);
  else if (what == "smooth") lab::smooth_();
  else if (what == "hitch") lab::hitch(num(2, 110));
  else if (what == "cost" || what == "passes") lab::cost(n > 2 ? a[2] : nullptr);
  else printf("lab suite [road crash kerb feet arms law town cost smooth map save sound models zoo eyes] | see [places] | cars [hour] [rain] | folk [hour] | armory [weapon] | boom [hour] | zoo [hour] | zoowatch [x] [z] [hour] [minutes] [pictures] | zooday [x] [z] [hour] [minutes] | zooround | zooleash | zooeyes [hour] | drive [kind] | crash | kerb | arms | far | law [stars] [goes] | chase [stars] [goes] [kind] | lock [kind] [m/s] | why [km/h] | wreck [kind] [km/h] | menus | guns [weapon] | hud | blasts | ride | siege | touch | pad | icon | park | tiers | smooth | hear-guns | hear-car [kind] | hear-street | hear-trouble | hear-hits | hear-zoo | hitch [km/h] | cost [place] | passes [place]\n");
  fflush(stdout);
  W.shut();
  _exit(result);
}
