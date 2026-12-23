import glob,numpy as np,collections,sys
from ana import desc
g=collections.defaultdict(list)
for f in sorted(glob.glob(sys.argv[1]+'/*.f32')): g[f.replace('\\','/').split('/')[-1].rsplit('_',1)[0]].append(np.fromfile(f,np.float32))
rows=[]
for k,v in g.items():
    a=np.concatenate(v); e,pf,pt=desc(a); r=max(np.sqrt((x[i:i+2205]**2).mean()) for x in v for i in range(0,max(1,len(x)-2205),1100)); rows.append((k,len(v),r,e,np.median(pf),np.median(pt)))
for k,n,r,e,p,t in sorted(rows,key=lambda q:-q[2]*q[3][4]): print(f'{k:16} x{n:2} loud {20*np.log10(r):.0f}dB bands',(e*100).round().astype(int).tolist(),f'tone {p:.0f} +{t:.0f}')
