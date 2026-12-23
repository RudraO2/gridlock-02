import re,sys
src=open(sys.argv[1],encoding='utf8').read().replace('\r\n','\n'); out=sys.argv[2]
def cut(a,b,inc=False):
    i=src.index(a); j=src.index(b,i); return src[i:j+(len(b) if inc else 0)]
o='''#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <functional>
#include <atomic>
static const float PI = 3.14159265358979f, TAU = 6.28318530717959f;
static inline float clampf(float v,float a,float b){return !(v>=a)?a:v>b?b:v;} static inline float sat(float v){return clampf(v,0,1);} static inline float lerp(float a,float b,float t){return a+(b-a)*t;}
static inline float smooth(float a,float b,float x){x=sat((x-a)/(b-a));return x*x*(3-2*x);} static inline float damp(float a,float b,float k,float dt){return lerp(b,a,expf(-k*dt));}
struct vec3{float x=0,y=0,z=0;}; static float gTime=0;
'''
o+=cut('struct Rng {','\n};',True)+'\n'
i=src.index('  VK_CAB,'); o+='enum {\n'+src[i:src.index('};',i)]+'};\n'
i=src.index('enum VehClass'); o+=src[i:src.index('\n',i)]+'\n'
o+='struct V_{int cls;float axF,axR;}; static V_ VEHs(int k){return {k==VK_SPORTBIKE||k==VK_CHOPPER?VC_MOTO:k==VK_BMX?VC_BICYCLE:VC_CAR,1.4f,-1.4f};} struct VEH_{V_ operator[](int k)const{return VEHs(k);}} VEH;\n'
i=src.index('  SX_POP,'); i=src.rindex('enum',0,i); o+=src[i:src.index('};',i)+2]+'\n'
o+=cut('struct Svf {  //','// ---- one-shots, rendered once ----')
if 'struct Voices {' in src: o+=cut('enum Vox {','// ---- recorded effects' if '// ---- recorded effects' in src else 'struct Noises : Foley {').replace('p = gw','p = nullptr; //')+'\n'
if '// ---- recorded effects' in src: o+=cut('// ---- recorded effects','// ---- end of recorded effects')
o+=cut('struct MotorSpec {','// ---- sirens')
o+=open('scene.inc').read()
open(out,'w',encoding='utf8').write(o)
