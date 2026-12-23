# compare.py <folder before> <folder after> [folder for the sheets]: times side by side, and for every picture in both a sheet with before, after and what changed.
import csv, os, sys
from PIL import Image, ImageChops, ImageDraw

a, b = sys.argv[1], sys.argv[2]
out = sys.argv[3] if len(sys.argv) > 3 else os.path.join(b, "against_" + os.path.basename(os.path.normpath(a)))


def table(d):
    p = os.path.join(d, "times.csv")
    return {r["name"]: r for r in csv.DictReader(open(p, encoding="utf-8"))} if os.path.exists(p) else {}


def passes(d):
    t = {}
    p = os.path.join(d, "passes.csv")
    if os.path.exists(p):
        for r in csv.DictReader(open(p, encoding="utf-8")):
            t.setdefault(r["name"], {})[(r["pass"], r["what"])] = float(r["ms"])
    return t


A, B, PA, PB = table(a), table(b), passes(a), passes(b)
print("%-14s %21s %7s   %21s   %17s   %s" % ("", "GPU ms (MHz)", "even", "CPU ms", "triangles M", "changed"))
sums = [0, 0, 0, 0, 0]
os.makedirs(out, exist_ok=True)
for n in B:
    if n not in A:
        continue
    x, y = A[n], B[n]
    g, h, c, d = float(x["gpu"]), float(y["gpu"]), float(x["cpu"]), float(y["cpu"])
    m0, m1 = float(x["mhz"] or 0), float(y["mhz"] or 0)
    even = h * m1 / m0 - g if m0 and m1 else h - g  # as if both had run at the same clock
    diff = ""
    pa, pb = os.path.join(a, n + ".png"), os.path.join(b, n + ".png")
    if os.path.exists(pa) and os.path.exists(pb):
        p, q = Image.open(pa).convert("RGB"), Image.open(pb).convert("RGB")
        if p.size == q.size:
            e = ImageChops.difference(p, q)
            grey = e.convert("L").histogram()
            diff = "%5.1f%%" % (100.0 * sum(grey[13:]) / (p.size[0] * p.size[1]))
            w, k = p.size
            s = Image.new("RGB", (w * 2, k + k // 2), (20, 20, 20))
            s.paste(p, (0, 0))
            s.paste(q, (w, 0))
            s.paste(e.point(lambda v: min(255, v * 4)).resize((w // 2, k // 2)), (w // 2 + w // 4, k))
            t = ImageDraw.Draw(s)
            t.text((8, 8), "before  %.2f ms" % g, fill=(255, 255, 0))
            t.text((w + 8, 8), "after  %.2f ms" % h, fill=(255, 255, 0))
            t.text((w // 2 + w // 4 + 8, k + 8), "difference x 4", fill=(255, 255, 0))
            s.save(os.path.join(out, n + ".png"))
    print("%-14s %5.2f %5.2f (%4d %4d) %+6.2f   %6.2f %6.2f %+6.2f   %5.2f %5.2f %+5.2f   %s" % (
        n, g, h, m0, m1, even, c, d, d - c, float(x["triangles"]) / 1e6, float(y["triangles"]) / 1e6, (float(y["triangles"]) - float(x["triangles"])) / 1e6, diff))
    for i, v in enumerate((g, h, even, c, d)):
        sums[i] += v
    if n in PA and n in PB:
        ks = sorted(set(PA[n]) | set(PB[n]), key=lambda k: -abs(PB[n].get(k, 0) - PA[n].get(k, 0)))
        for k in ks[:6]:
            u, v = PA[n].get(k, 0), PB[n].get(k, 0)
            if abs(v - u) > .04:
                print("      %-14s %-14s %6.3f %6.3f %+6.3f" % (k[0], k[1], u, v, v - u))
k = max(1, len([n for n in B if n in A]))
print("%-14s %5.2f %5.2f             %+6.2f   %6.2f %6.2f %+6.2f" % ("on average", sums[0] / k, sums[1] / k, sums[2] / k, sums[3] / k, sums[4] / k, (sums[4] - sums[3]) / k))
print("sheets in", out)
