# pair.py out.png name x0 y0 x1 y1 [scale] [dirA] [dirB]: the same cut of two pictures above each other
import sys
from PIL import Image
A="work/agents/shots/"
o,n,x0,y0,x1,y1=sys.argv[1],sys.argv[2],*map(int,sys.argv[3:7])
s=float(sys.argv[7]) if len(sys.argv)>7 else 1
a=sys.argv[8] if len(sys.argv)>8 else "base"; b=sys.argv[9] if len(sys.argv)>9 else "gfx-city"
na,_,nb=n.partition("=")
ims=[Image.open(f"{A}{d}/{m}.png").convert("RGB").crop((x0,y0,x1,y1)) for d,m in((a,na),(b,nb or na))]
w,h=ims[0].size; w2,h2=int(w*s),int(h*s)
side=w2<h2*1.6
S=Image.new("RGB",(w2*2+8,h2) if side else (w2,h2*2+8),(255,0,255))
for i,m in enumerate(ims): S.paste(m.resize((w2,h2),Image.LANCZOS if s<1 else Image.BICUBIC),((w2+8)*i,0) if side else (0,(h2+8)*i))
S.save(o); print(o,S.size)
