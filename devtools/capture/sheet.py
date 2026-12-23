# sheet.py <out.jpg> <columns> <width of one> <png> ...: pictures side by side with their names
import sys, os
from PIL import Image, ImageDraw
out, cols, w = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
fs = sys.argv[4:]
ims = [Image.open(f).convert("RGB") for f in fs]
h = [round(i.size[1] * w / i.size[0]) for i in ims]
H = max(h)
rows = (len(fs) + cols - 1) // cols
s = Image.new("RGB", (cols * w, rows * H))
for k, (f, i) in enumerate(zip(fs, ims)):
    x, y = k % cols * w, k // cols * H
    s.paste(i.resize((w, h[k]), Image.LANCZOS), (x, y))
    ImageDraw.Draw(s).text((x + 6, y + 4), os.path.basename(f)[:-4], fill=(255, 255, 0))
s.save(out, quality=88)
