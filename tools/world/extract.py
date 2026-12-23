import sys
base, out = sys.argv[1], sys.argv[2]
L = open(base, encoding='utf-8', newline='').read().replace('\r\n', '\n').split('\n')
def r(a, b): return '\n'.join(L[a-1:b]) + '\n'
src = '''#include <algorithm>
#include <array>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <string>
#include <vector>
'''
src += r(81, 397) + r(403, 435) + r(3834, 4895) + r(5374, 5408)
src += 'struct Kit {\n'
src += r(10039, 10136) + r(10487, 10496) + r(10523, 10567) + r(10808, 10808) + r(10811, 10827) + r(10829, 11512)
src += '  static constexpr float BAY_D = 9, BAY_H = 4.4f, BAY_UP = 2.0f;\n'
src += r(12395, 12406) + r(12691, 12708) + r(12915, 13135) + r(13509, 13545)
src += '};\n'
src += open(sys.argv[3], encoding='utf-8').read()
open(out, 'w', encoding='utf-8', newline='\n').write(src)
print(len(src.split('\n')), 'lines')
