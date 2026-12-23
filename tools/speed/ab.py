import sys,csv
t,n=sys.argv[1],int(sys.argv[2]); names=sys.argv[3:]
import re
r=[]
for k in range(1,n+1):
    d={}
    for l in open(f'{t}/ab{k}.txt',encoding='utf-8',errors='replace'):
        m=re.match(r'(\S+)\s+GPU\s+([\d.]+) \(90%\s+([\d.]+), (\d+) MHz\)\s+CPU ([\d.]+) \(90% ([\d.]+)\)',l)
        if m: d[m[1]]=tuple(map(float,m.groups()[1:]))
    r.append(d)
print('%-14s'%'GPU ms @1700'+' '.join('%16s'%x[-16:] for x in names))
tot=[0]*n; c=0
for p in r[0]:
    if not all(p in q for q in r): continue
    g=[q[p][0]*q[p][2]/1700 for q in r]; c+=1
    for i,x in enumerate(g): tot[i]+=x
    print('%-14s'%p+' '.join('%7.2f %+5.2f %s'%(x,x-g[0],'  ') for x in g)+'   CPU '+' '.join('%5.2f'%q[p][3] for q in r))
if c: print('%-14s'%'mean'+' '.join('%7.2f %+5.2f   '%(x/c,(x-tot[0])/c) for x in tot))
