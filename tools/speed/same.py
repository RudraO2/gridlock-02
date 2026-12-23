# share of points that differ between two folders of pictures: same.py A B [threshold]
import sys, os
from PIL import Image, ImageChops
a, b = sys.argv[1:3]; th = int(sys.argv[3]) if len(sys.argv) > 3 else 6
for f in sorted(os.listdir(a)):
    if f.endswith('.png') and os.path.exists(b + '/' + f):
        x, y = Image.open(a + '/' + f).convert('RGB'), Image.open(b + '/' + f).convert('RGB')
        if x.size != y.size: print(f, 'size differs'); continue
        d = ImageChops.difference(x, y); m = d.split(); g = ImageChops.lighter(ImageChops.lighter(m[0], m[1]), m[2]); h = g.histogram(); n = sum(h)
        print('%-18s any %.3f %%   over %d: %.4f %%   greatest %d' % (f[:-4], 100 * (n - h[0]) / n, th, 100 * sum(h[th + 1:]) / n, max(i for i, c in enumerate(h) if c)))
