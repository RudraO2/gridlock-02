import sys
R = sys.argv[1]; p = R + '/world.md'; t = open(p, encoding='utf-8').read()
def rep(a, b, n=1):
    global t
    assert t.count(a) == n, (t.count(a), a[:70]); t = t.replace(a, b)
rep("`done` and `told` are 32 bit: make them `uint64_t` and every `1 <<` a `1ull <<`.", "`done` and `told` are 32 bits wide (73833–73837), and 24 jobs fit: they stay as they are.")
rep("8. `marks()` (73746) returns `std::array<long,10>` and must grow with the statistics.", "8. `marks()` (73746) returns `std::array<long,10>` and must grow with the statistics.\n9. **Stars fall one at a time.** Today `evade` (58967) needs (6 + 1.5 × stars) / .8 seconds out of sight and then `clear()` takes all stars at once (58968–58971): five stars are gone after 16.9 s, after 7.9 s outside the search circle, nearly twice as fast in another car [V]. New: when `evade` is full, heat drops by one and `evade` starts again; five stars then take about 66 s.\n10. **`police.cap` limits driving offences only.** Shots, blasts and deaths reach at least 3 stars in every job.")
rep("Corner banks wide enough to carve a lobby 8 m deep [depth U]:", "Banks with room for a lobby 9.5 m deep and 11 m wide [V, 138 of the 148 bank fronts pass this test, all seven named here do]:")
rep("Hospital: bill 10 % of cash, 100 to 2,500; weapons are kept, ammunition halved;", "Hospital: bill 10 % of cash, 100 to 2,500; weapons are kept, a quarter of the ammunition is lost (taken over from combat.md);")
rep("New: `jobs2` (upper 32 bits of `done`), `homes`,", "New: `homes`,")
i = t.index("- State of `more.exe` when this was saved:"); j = t.index("\n", i)
t = t[:i] + "- State of `more.exe`: it works. The first try left no output because `more.inc` named a prop `PR_TREE` that does not exist, so it never compiled, and a pipe into `head` hid the error. Now compiled and run: 148 banks, 138 deep enough; 79 jewellers, 61 with the shutter up; 6,935 doors; 3,982 plain wall pieces wider than 2.2 m, all in `more.csv`. The check of a list of points (`more.exe points.txt`) has not been used yet." + t[j:]
i = t.index("**Next steps, in this order**"); j = t.index("**Least sure about:**")
t = t[:i] + """**Next steps, in this order** (paused: graphics comes first, then sound, then Android, then this)
1. Choose from `more.csv`: the Turtle Bay stoop (brownstones on 47th St near the garage: (1723.7,11.5), (1731.0,11.5), (1756.6,11.5), all facing north [V]; the front steps themselves were not looked at), the Garment loft door (LOFT doors on 34th to 36th St, for example (-190.7,847.5) facing north) and the 40 notice walls, five per district.
2. Put every point marked [U] into a text file and run `more.exe points.txt`. For New Jersey and landmark blocks use a console program with the real collision world, like `feelwork/w/h1.cpp` of the feel critic (lines 1 to 65243 of the game with OpenGL replaced by empty calls): build the tiles round a point, then test ground, headroom and walls there.
3. Write the full dialogue into `dialogue.md` (outline and openings are there).
4. Finish `world_attacks.md` (entries marked [to check]) and answer the attacks of the others.
5. Design ten more jumps, or drop them with a reason. Measure `Stores::build()` and count solids per tile for `carveRoom`.

""" + t[j:]
open(p, 'w', encoding='utf-8', newline='\n').write(t); print('world.md', len(t.split('\n')), 'lines')
