import sys
from PIL import Image
# crop.py out.jpg width cols file:x0,y0,x1,y1 ...
o_,w,c=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); ims=[]
for a in sys.argv[4:]:
    f,b=a.split(':'); im=Image.open(f).convert('RGB').crop(tuple(int(v) for v in b.split(','))); s=w/im.width; ims.append(im.resize((w,int(im.height*s)),Image.LANCZOS))
rows=[ims[i:i+c] for i in range(0,len(ims),c)]; H=[max(i.height for i in r) for r in rows]; o=Image.new('RGB',(w*c,sum(H))); y=0
for r,h in zip(rows,H):
    for k,i in enumerate(r): o.paste(i,(k*w,y))
    y+=h
o.save(o_,quality=92)
