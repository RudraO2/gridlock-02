# cost.py [dirA] [dirB] [places]: milliseconds of the scene programs before and after at the clock of the first, the cover and the sum
import sys,csv
A="work/agents/shots/"
a=sys.argv[1] if len(sys.argv)>1 else "base"; b=sys.argv[2] if len(sys.argv)>2 else "gfx-city"; only=sys.argv[3].split(",") if len(sys.argv)>3 else None
def t(d): return {r['name']:r for r in csv.DictReader(open(A+d+"/times.csv"))}
def p(d):
    o={}
    for r in csv.DictReader(open(A+d+"/passes.csv")): o.setdefault(r['name'],{})[r['pass']+' '+r['what']]=(float(r['ms']),float(r['cover']))
    return o
ta,tb,pa,pb=t(a),t(b),p(a),p(b); W=["main P_WALL","main P_GROUND","main P_BASE","main P_CUT","main P_RICH","main P_PANE"]
print("%-10s %6s %6s %6s | "%("place","before","after","diff")+" ".join("%-22s"%w[5:] for w in W))
for n in tb:
    if n not in ta or n not in pa or n not in pb or (only and n not in only): continue
    k=float(tb[n]['mhz'])/float(ta[n]['mhz']); ga,gb=float(ta[n]['gpu']),float(tb[n]['gpu'])*k
    s="%-10s %6.2f %6.2f %+6.2f | "%(n,ga,gb,gb-ga)
    for w in W:
        x=pa[n].get(w,(0,0)); y=pb[n].get(w,(0,0)); s+="%4.2f>%4.2f %+5.2f @%.2f  "%(x[0],y[0]*k,y[0]*k-x[0],y[1])
    print(s)
