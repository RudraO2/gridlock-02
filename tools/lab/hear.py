#!/usr/bin/env python3
# hear.py out.png a.wav b.wav ...: a table and a picture of what tools/lab recorded (hear-guns, hear-car ...). Per sound: peak, loudness as the ear weighs it (LUFS, the
# whole, and the loudest .4 s and .1 s), how far the peak stands above that, and the shares of the frequency bands in dB during the loudest .3 s. In the picture: the wave above, below it the spectrum over time, 40 Hz to
# 16 kHz, a step in tone per line.
import sys, wave, numpy as np
from PIL import Image, ImageDraw
SR = 44100
def read(p):
    w = wave.open(p); n = w.getnframes(); return np.frombuffer(w.readframes(n), np.int16).reshape(-1, w.getnchannels()).astype(np.float64) / 32768
def biquad(x, b, a):  # second-order section; plain loop in blocks is fast enough through lfilter in the frequency domain
    n = len(x); N = 1 << (int(np.ceil(np.log2(n + 8192)))); w = np.exp(-2j * np.pi * np.arange(N // 2 + 1) / N)
    H = (b[0] + b[1] * w + b[2] * w * w) / (a[0] + a[1] * w + a[2] * w * w); return np.fft.irfft(np.fft.rfft(x, N) * H, N)[:n]
def kweight(x):  # ITU-R BS.1770 at 48 kHz, close enough at 44.1
    x = biquad(x, [1.53512485958697, -2.69169618940638, 1.19839281085285], [1, -1.69065929318241, .73248077421585]); return biquad(x, [1, -2, 1], [1, -1.99004745483398, .99007225036621])
def lufs(p): return -.691 + 10 * np.log10(max(p, 1e-12))
BANDS = [(20, 60), (60, 150), (150, 400), (400, 1000), (1000, 2500), (2500, 6000), (6000, 16000)]
def table(name, x):
    k = np.stack([kweight(x[:, c]) for c in range(2)], 1); e = (k ** 2).sum(1); c = np.concatenate([[0], np.cumsum(e)])
    def best(s):
        m = int(s * SR)
        return (c[m:] - c[:-m]).max() / m if len(e) > m else e.mean()
    m = int(.3 * SR); at = int(np.argmax(c[m:] - c[:-m])) if len(e) > m else 0; crest = 20 * np.log10(np.abs(x).max() + 1e-9) - lufs(best(.1))  # the bands are those of the loudest .3 s
    mono = x[at:at + m].mean(1); S = np.abs(np.fft.rfft(mono)) ** 2; f = np.fft.rfftfreq(len(mono), 1 / SR); tot = S.sum() + 1e-20
    b = [10 * np.log10(S[(f >= lo) & (f < hi)].sum() / tot + 1e-9) for lo, hi in BANDS]; wide = np.corrcoef(x[:, 0], x[:, 1])[0, 1] if x.std() > 0 else 1
    print('%-22s %6.2f %7.1f %7.1f %7.1f %6.1f   %s  %5.2f' % (name[:22], np.abs(x).max(), lufs(e.mean()), lufs(best(.4)), lufs(best(.1)), crest, ' '.join('%5.0f' % v for v in b), wide))
def picture(x, W=900, H=230):
    im = Image.new('RGB', (W, H + 60), (12, 12, 16)); d = ImageDraw.Draw(im); m = x.mean(1); n = len(m)
    for i in range(W):
        s = m[i * n // W:(i + 1) * n // W]
        if len(s): d.line([(i, 28 - 27 * s.max()), (i, 28 - 27 * s.min())], fill=(250, 180, 40))
    N = 2048; hop = max(1, (n - N) // W); win = np.hanning(N); f = np.fft.rfftfreq(N, 1 / SR); ys = 40 * (16000 / 40) ** (np.arange(H) / (H - 1)); idx = np.clip(np.searchsorted(f, ys), 1, len(f) - 1)
    a = np.zeros((H, W))
    for i in range(W):
        s = m[i * hop:i * hop + N]
        if len(s) < N: s = np.pad(s, (0, N - len(s)))
        P = np.abs(np.fft.rfft(s * win)) / (N / 4); a[:, i] = P[idx]
    v = np.clip((20 * np.log10(a + 1e-9) + 90) / 80, 0, 1)[::-1]; c = np.stack([np.clip(v * 2.4 - .5, 0, 1), np.clip(v * 2 - .9, 0, 1) ** 1.2, np.clip(np.sin(v * 3.1) * .75 + (v > .9) * .4, 0, 1)], 2)
    im.paste(Image.fromarray((c * 255).astype(np.uint8)), (0, 60))
    for q in (100, 1000, 10000): y = 60 + H - 1 - int((H - 1) * np.log(q / 40) / np.log(400)); d.line([(0, y), (6, y)], fill=(255, 255, 255)); d.text((8, y - 6), '%d' % q, fill=(220, 220, 220))
    for s in range(1, int(n / SR) + 1): xx = int(s * SR * W / n); d.line([(xx, 56), (xx, 60)], fill=(255, 255, 255))
    return im
out, files = sys.argv[1], sys.argv[2:]
print('%-22s %6s %7s %7s %7s %6s   %s  %5s' % ('', 'peak', 'LUFS', 'top .4s', 'top .1s', 'crest', ' '.join('%5d' % hi for _, hi in BANDS), 'width'))
ims = []
for p in files:
    x = read(p); n = p.split('/')[-1][:-4]; table(n, x); im = picture(x); ImageDraw.Draw(im).text((12, 62), n, fill=(255, 255, 0)); ims.append(im)
cols = 2 if len(ims) > 1 else 1; rows = (len(ims) + cols - 1) // cols; W, H = ims[0].size; sheet = Image.new('RGB', (W * cols, H * rows))
for i, im in enumerate(ims): sheet.paste(im, (i % cols * W, i // cols * H))
sheet.save(out)
