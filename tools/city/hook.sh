# usage: hook.sh <name filter>  checks the shaders of the worktree with stand-ins for hooks that are not merged yet
S="work"
python - "$S/agents/gfx-city/gridlock.cpp" "$S/citywork/t.cpp" <<'PY'
import sys
s=open(sys.argv[1],encoding='utf-8',newline='').read()
if 'float sunv=-1.;' not in s:
    s=s.replace("  float close=1.-smoothstep(.008,.05,fw),bh=0.,bk=0.;","  float ao=1.; float sunv=-1.;\r\n  float close=1.-smoothstep(.008,.05,fw),bh=0.,bk=0.;",1)
if 'vec3 envOpen(' not in s:
    s=s.replace("// Aerial perspective: a light, height-dependent haze.","vec3 envOpen(vec3 d,float rough){ return skyCol(vec3(d.x,abs(d.y),d.z)); }\r\n// Aerial perspective: a light, height-dependent haze.",1)
open(sys.argv[2],'w',encoding='utf-8',newline='').write(s)
PY
python -I "$S/agents/gfx-light/devtools/still/glsl_check.py" "$S/citywork/t.cpp" $1
