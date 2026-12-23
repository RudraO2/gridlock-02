# makes a copy of a worktree's game with clocks between chosen lines: prof.py <worktree> <out folder> <marks file>
# marks: one per line, "name | text of the line it goes in front of | (optional) n-th hit, default 1"; the text is compared after stripping blanks
import sys, os, shutil
src, out, marks = sys.argv[1:4]
os.makedirs(out + '/windows', exist_ok=True)
for f in os.listdir(src + '/windows'):
    if os.path.isfile(src + '/windows/' + f): shutil.copy2(src + '/windows/' + f, out + '/windows/' + f)
for f in os.listdir(src):
    if f.endswith('.inc') or f.endswith('.h'): shutil.copy2(src + '/' + f, out + '/' + f)
s = open(src + '/gridlock.cpp', encoding='utf-8', newline='').read().replace('\r\n', '\n').split('\n')
want = []
for l in open(marks, encoding='utf-8'):
    l = l.rstrip('\n')
    if not l.strip() or l.startswith('#'): continue
    p = [x.strip() for x in l.split('|||')]
    want.append([p[0], p[1], int(p[2]) if len(p) > 2 else 1, False])
head = '''
#include <chrono>
#include <map>
#include <string>
#include <cstdio>
struct ProfClock {
  std::map<std::string, std::pair<double, long>> t;
  std::vector<std::string> order;
  std::chrono::steady_clock::time_point last;
  std::string cur;
  long pictures = 0;
  void at(const char *n) {
    auto now = std::chrono::steady_clock::now();
    if (!cur.empty()) {
      auto &q = t[cur];
      if (!q.second) order.push_back(cur);
      q.first += std::chrono::duration<double, std::milli>(now - last).count();
      q.second++;
    }
    cur = n;
    last = std::chrono::steady_clock::now();
  }
  void show(const char *title) {
    printf("  -- %s, %ld pictures\\n", title, pictures);
    if (pictures) for (auto &n : order) printf("  %-26s %8.3f ms  (%5.1f times)\\n", n.c_str(), t[n].first / pictures, (double)t[n].second / pictures);
    t.clear(), order.clear(), cur.clear(), pictures = 0;
    fflush(stdout);
  }
  void picture() {
    at("");
    if (++pictures == 12) t.clear(), order.clear(), pictures = 100;
    if (pictures == 160) pictures = 60, show("clocks");
  }
};
static ProfClock gProf;
#define PROF(n) gProf.at(n)
'''
o, done = [], False
cnt = {}
for no, l in enumerate(s):
    t = l.strip()
    for w in want:
        if not w[3] and (w[1] == '@%d' % (no + 1) if w[1][0] == '@' else t.startswith(w[1])):
            w[2] -= 1
            if w[2] == 0:
                w[3] = True
                o.append('PROF("%s");' % w[0].replace('none', '') if w[0] != '-' else 'gProf.picture();')
    o.append(l)
last = max(i for i, l in enumerate(o[:400]) if l.startswith('#include'))
o[last + 1:last + 1] = head.split('\n')
for w in want:
    if not w[3]: print('NOT FOUND', w[0], w[1])
open(out + '/gridlock.cpp', 'w', encoding='utf-8', newline='\n').write('\n'.join(o))
print('ok')
