# sheet.py out.jpg cols width a.png b.png ...: contact sheet
import sys
from PIL import Image,ImageDraw
out,cols,w=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); A=[(f,Image.open(f).convert('RGB')) for f in sys.argv[4:]]
h=max(w*i.height//i.width for _,i in A); rows=(len(A)+cols-1)//cols; o=Image.new('RGB',(cols*w,rows*h)); d=ImageDraw.Draw(o)
for k,(f,i) in enumerate(A):
    x,y=k%cols*w,k//cols*h; o.paste(i.resize((w,w*i.height//i.width),Image.LANCZOS),(x,y)); d.text((x+5,y+4),f.split('/')[-1][:-4],fill=(255,255,0))
o.save(out,quality=88)
