# Numbers of the base game, taken from the source lines named beside them. Stand-alone arithmetic, no game code runs here.
import math, random
random.seed(7)

def norm(v):
    l = math.sqrt(sum(c*c for c in v)); return tuple(c/l for c in v)
def add(a, b, k=1): return tuple(x+y*k for x, y in zip(a, b))
def dot(a, b): return sum(x*y for x, y in zip(a, b))
def sub(a, b): return tuple(x-y for x, y in zip(a, b))

# ---- A. free aim: does the bullet reach what stands in the cross hairs? (56734-56739 aim ray, 56701 muzzle, 56863 direction, 62273-62275 camera, 30868 hand)
def miss(x, D, smg, pitch=0.10):
    yawd = (1, 0, 0); rt = (0, 0, 1)
    look = norm((1, -math.sin(pitch), 0))              # 74091
    piv = (0, 1.52, 0)
    p0 = add(piv, rt, .52)
    away = (-math.cos(pitch), math.sin(pitch), 0)
    eye = add(p0, away, 1.9)
    # background: a wall at x = D across the line of sight, or nothing within 120 m
    t = min(120.0, (D - eye[0]) / look[0])
    at = add(eye, look, t)
    e = (0, 1.45, 0)
    aimdir = norm(sub(at, e))
    ch = (0, .93 + .36, 0)
    r = (0, 0, 1)
    hand = add(add(add(ch, (0, .06 if smg else .15, 0)), aimdir, .30 if smg else .48), r, .12 if smg else .05)
    m = add(add(hand, aimdir, .46 if smg else .24), (0, .08, 0))
    d = norm(sub(at, m))
    # the person stands with the body axis on the camera ray at distance x in front of the hero
    s = (x - eye[0]) / look[0]
    axis = add(eye, look, s)
    k = (x - m[0]) / d[0]
    p = add(m, d, k)
    return abs(p[2] - axis[2])

print("A. sideways miss in metres at the person's axis (cylinder radius .27, line 56907)")
print("   person at   background at  pistol  SMG")
for D in (15, 20, 30, 45, 60, 120):
    for x in (4, 8, 12, 20, 30, 45):
        if x < D - 1:
            a, b = miss(x, D, False), miss(x, D, True)
            print(f"   {x:5d} m {D:12d} m   {a:6.2f} {'MISS' if a>.27 else 'hit '} {b:6.2f} {'MISS' if b>.27 else 'hit '}")
# nearest background for which the shot still lands
print("   farthest person that is missed when the cross hairs are exactly on the body axis")
for D in (15, 20, 30, 45, 60, 90, 120, 400):
    for smg in (False, True):
        far = max([x/2 for x in range(4, int(min(D, 90)*2)) if miss(x/2, D, smg) > .27], default=0)
        print(f"   background {D:4d} m  {'SMG   ' if smg else 'pistol'}: everybody nearer than {far:.1f} m")

# ---- B. hero under fire (58419-58443, 58534-58548, 56925)
def ok(d, hv, smg, first, behind):
    a = .42 + (.10-.42) * min(1, max(0, (d-4)/26))
    a *= .5 if hv > 5 else .75 if hv > 2.5 else 1
    if smg: a *= .62
    if first: a *= .25
    if behind: a *= .5
    return a
def survive(n, d, hv, smg, armor, most):
    hp, ar, t = 1.0, armor, 0.0
    k = min(n, most)
    nxt = [random.uniform(.2, 1.5) for _ in range(k)]; shots = [0]*k; blow = [0]*k
    while hp > 0 and t < 300:
        i = min(range(k), key=lambda j: nxt[j]); t = nxt[i]
        if random.random() < ok(d, hv, smg, shots[i] == 0, False):
            dmg = (.13 if smg else .22) * .3
            a = min(ar, .7*dmg); ar -= a; hp -= dmg - a
        shots[i] += 1
        if smg:
            blow[i] += 1
            nxt[i] = t + (.11 if blow[i] % 4 else random.uniform(.95, 1.7))
        else: nxt[i] = t + random.uniform(.95, 1.7)
    return t
print("\nB. median seconds until the hero is down (no regeneration, nobody ducks)")
for label, n, d, hv, smg, most in (("3 stars, 3 pistols, 10 m, standing", 3, 10, 0, 0, 3), ("3 stars, 3 pistols, 10 m, running", 3, 10, 5.6, 0, 3),
                             ("3 stars, 3 pistols, 20 m, standing", 3, 20, 0, 0, 3), ("5 stars, 4 SMG, 10 m, standing", 4, 10, 0, 1, 4), ("5 stars, 4 SMG, 10 m, running", 4, 10, 5.6, 1, 4)):
    for ar in (0, 1):
        v = sorted(survive(n, d, hv, smg, ar, most) for _ in range(2000))
        print(f"   {label:38s} vest {ar}: {v[1000]:6.1f} s  (10 %: {v[200]:.1f} s)")

# ---- C. his own shots, today (56859, 56865, 56871)
print("\nC. shots until hp is gone: civilian 1.0, officer .6 (58209), SWAT 1.1")
for w, dmg, iv in (("pistol", .35, .20), ("SMG", .22, .085)):
    for who, hp in (("civilian", 1.0), ("officer", .6), ("SWAT", 1.1)):
        n = math.ceil(hp/dmg - 1e-6)
        print(f"   {w:7s} {who:9s} {n} hits, {(n-1)*iv:.2f} s at full rate; impulse {2.5+dmg*8:.2f} m/s")
print("\nD. spread against the cross hairs, in units of the 720-high canvas (3804, 58134, 58140); fov .88")
k = 360/math.tan(.44)
for w, sp, iv in (("pistol", .007, .20), ("SMG", .022, .085)):
    lo = 6 + 9*math.exp(-14*iv)
    print(f"   {w:7s} real edge standing {sp*k:5.1f}, moving {sp*1.8*k:5.1f}; drawn {lo:4.1f} to 15.0 while firing, 6.0 at rest")
