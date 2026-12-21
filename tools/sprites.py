"""The little pictures round Pip's eyes (hearts, stars, notes, the fire...): ui/sprite_art.c, A8 coverage masks kept in flash.

    py tools/sprites.py

Each is a shape function over -1..1 (y down), sampled 8x8 a pixel. Made here and not on the board: a big one takes it
a good part of a second (a hundred thousand hypotf). Only the sizes ui/pip.c uses are made (SIZES); a picture asked for in
another size is simply not drawn. ~85 KB of flash, no RAM."""
import math, os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PX = [18, 28, 44, 64, 92]  # sprite.c's sizes 0..4
SS = 6


def seg(x, y, ax, ay, bx, by):
    dx, dy = bx - ax, by - ay
    t = max(0, min(1, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy)))
    return math.hypot(x - ax - dx * t, y - ay - dy * t)


def ell(x, y, cx, cy, rx, ry, a=0):
    c, s = math.cos(a), math.sin(a)
    return math.hypot(((x - cx) * c + (y - cy) * s) / rx, (-(x - cx) * s + (y - cy) * c) / ry)


def heart(x, y):
    X, Y = x * 1.2, -y * 1.2 + 0.12
    a = X * X + Y * Y - 1
    return a ** 3 - X * X * Y ** 3 < 0


def star(x, y):  # a rounded five-pointed star (Inigo Quilez's sdStar5, drawn out by its rounding)
    r, rf = 0.82, 0.52
    y = -(y + 0.02)
    x = abs(x)
    d = max(0.809017 * x - 0.587785 * y, 0) * 2
    x, y = x - d * 0.809017, y + d * 0.587785
    d = max(-0.809017 * x - 0.587785 * y, 0) * 2
    x, y = x + d * 0.809017, y + d * 0.587785
    x, y = abs(x), y - r
    bx, by = rf * 0.587785, rf * 0.809017 - 1
    h = max(0, min(r, (x * bx + y * by) / (bx * bx + by * by)))
    l = math.hypot(x - bx * h, y - by * h)
    return (l if y * bx - x * by > 0 else -l) < 0.13


def spark(x, y):
    return math.sqrt(abs(x)) + math.sqrt(abs(y)) < 1 or math.hypot(x, y) < 0.2


def note(x, y):
    return (ell(x, y, -0.18, 0.58, 0.4, 0.3, -0.4) < 1 or seg(x, y, 0.13, 0.5, 0.13, -0.85) < 0.08 or
            seg(x, y, 0.13, -0.8, 0.5, -0.4) < 0.11 or seg(x, y, 0.5, -0.4, 0.55, -0.05) < 0.08)


def note2(x, y):
    return (ell(x, y, -0.6, 0.6, 0.32, 0.25, -0.4) < 1 or ell(x, y, 0.4, 0.45, 0.32, 0.25, -0.4) < 1 or
            seg(x, y, -0.35, 0.55, -0.35, -0.6) < 0.07 or seg(x, y, 0.65, 0.4, 0.65, -0.75) < 0.07 or
            seg(x, y, -0.35, -0.55, 0.65, -0.72) < 0.15)


def zed(x, y):
    return seg(x, y, -0.6, -0.65, 0.6, -0.65) < 0.17 or seg(x, y, 0.6, -0.65, -0.6, 0.65) < 0.17 or seg(x, y, -0.6, 0.65, 0.6, 0.65) < 0.17


def ring(x, y):  # a bubble: the rim, a glint, the film hardly there
    r = math.hypot(x, y)
    if r >= 0.96: return 0
    return 1 if r > 0.86 or ell(x, y, -0.4, -0.42, 0.22, 0.12, -0.8) < 1 else 0.14


def bfly(k):
    def f(x, y):
        X = abs(x) / k
        return ell(X, y, 0.5, -0.35, 0.5, 0.4, -0.6) < 1 or ell(X, y, 0.38, 0.4, 0.34, 0.36, 0.5) < 1 or seg(abs(x), y, 0, -0.45, 0, 0.5) < 0.1
    return f


def ear(side):  # a rounded triangle leaning out
    def f(x, y):
        x *= side
        p = ((-0.35, -0.75), (-0.7, 0.75), (0.75, 0.45))
        e = [(p[(i + 1) % 3][0] - p[i][0]) * (y - p[i][1]) - (p[(i + 1) % 3][1] - p[i][1]) * (x - p[i][0]) for i in range(3)]
        return all(v >= 0 for v in e) or all(v <= 0 for v in e) or min(seg(x, y, *p[i], *p[(i + 1) % 3]) for i in range(3)) < 0.2
    return f


def flame(lean):
    def f(x, y):
        v = (y + 1) / 2  # 0 the tip .. 1 the bottom
        if v < 0 or v > 0.98: return 0
        w = 0.62 * math.sqrt(max(0, 1 - (v - 0.68) ** 2 / 0.09)) if v > 0.68 else 0.62 * (v / 0.68) ** 1.25
        return abs(x - lean * (1 - v) ** 2) < w
    return f


def dot(x, y):
    return math.hypot(x, y) < 0.96


def bolt(x, y):
    q = ((.2, -.95), (-.58, .14), (-.06, .14), (-.24, .95), (.58, -.2), (.06, -.2))
    inside, d = False, 9
    for i in range(6):
        a, b = q[i], q[i - 1]
        if (a[1] > y) != (b[1] > y) and x < (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1]) + a[0]: inside = not inside
        d = min(d, seg(x, y, *a, *b))
    return inside or d < 0.05


def poly(x, y, q):
    inside, d = False, 9
    for i in range(len(q)):
        a, b = q[i], q[i - 1]
        if (a[1] > y) != (b[1] > y) and x < (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1]) + a[0]: inside = not inside
        d = min(d, seg(x, y, *a, *b))
    return -d if inside else d


ZIG = ((0.02, -1.1), (0.02, -0.6), (-0.16, -0.38), (0.2, -0.1), (-0.16, 0.22), (0.14, 0.5), (0, 1.1))


def half(sd):  # a heart broken along a zigzag
    def f(x, y):
        if not heart(x, y): return 0
        zx = 0.02
        for (ax, ay), (bx, by) in zip(ZIG, ZIG[1:]):
            if ay <= y <= by: zx = ax + (bx - ax) * (y - ay) / (by - ay)
        return (x - zx) * sd > 0.02
    return f


def flower(x, y):
    if math.hypot(x, y) < 0.2: return 0
    return any(ell(x, y, 0.56 * math.cos(a), 0.56 * math.sin(a), 0.4, 0.34, a) < 1 for a in (math.radians(-90 + 72 * i) for i in range(5)))


def leaf(sd):
    def f(x, y):
        x *= sd  # from the lower left up to the right
        u, v = (x - y) / 1.414, (x + y) / 1.414
        if abs(u) > 0.98: return 0
        w = 0.42 * (1 - u * u) ** 0.8 * (1 - 0.25 * u)
        return abs(v) < w and (u > 0.55 or abs(v) > 0.035)
    return f


def ribbon(x, y):  # a medal's: two bands meeting below
    return min(seg(x, y, -0.6, -0.95, -0.08, 0.8), seg(x, y, 0.6, -0.95, 0.08, 0.8)) < 0.23


def disco(x, y):
    r = math.hypot(x, y)
    if r > 0.97: return 0
    lat = math.asin(max(-1, min(1, y / 0.97)))
    lon = math.asin(max(-1, min(1, x / max(0.05, math.sqrt(max(0.002, 0.95 - y * y))))))
    g = abs((lat / 0.42) % 1 - .5) < .42 and abs((lon / 0.45 + .5) % 1 - .5) < .41
    return 1 if g else 0.35


def bulb(x, y):
    return math.hypot(x, y + 0.28) < 0.68 or poly(x, y, ((-0.5, 0.1), (0.5, 0.1), (0.3, 0.85), (-0.3, 0.85))) < 0.05


def bulbbase(x, y):
    return any(seg(x, y, -0.6 + i * .1, -0.62 + i * 0.6, 0.6 - i * .1, -0.62 + i * 0.6) < 0.22 for i in range(3))


def paw(x, y):  # a soft mitt: a palm and four fat toes
    if ell(x, y, 0, 0.2, 0.84, 0.76) < 1: return 1
    return any(ell(x, y, a, b, 0.28, 0.4, r) < 1 for a, b, r in ((-0.66, -0.28, -0.4), (-0.23, -0.56, -0.1), (0.23, -0.56, 0.1), (0.66, -0.28, 0.4)))


def pads(x, y):
    if ell(x, y, 0, 0.4, 0.42, 0.34) < 1: return 1
    return any(ell(x, y, a, b, 0.15, 0.18, r) < 1 for a, b, r in ((-0.6, -0.36, -0.4), (-0.22, -0.64, 0), (0.22, -0.64, 0), (0.6, -0.36, 0.4)))


def crown(x, y):
    q = ((-1.12, 0.86), (-1.3, -0.35), (-0.62, 0.16), (0, -0.68), (0.62, 0.16), (1.3, -0.35), (1.12, 0.86))
    return poly(x, y, q) < 0.06 or math.hypot(x + 1.28, y + 0.45) < 0.14 or math.hypot(x, y + 0.78) < 0.17 or math.hypot(x - 1.28, y + 0.45) < 0.14


def halo(x, y):
    return ell(x, y, 0, 0, 2.65, 0.95) < 1 and ell(x, y, 0, -0.04, 2.1, 0.52) > 1


def horn(sd):  # curling up and out, a point
    def f(x, y):
        x *= sd
        v = (0.95 - y) / 1.85  # 0 the root .. 1 the tip
        if v < 0 or v > 1: return 0
        return abs(x - (-0.25 + 0.95 * v ** 2.2)) < 0.47 * (1 - v) ** 0.75 + 0.02
    return f


def balloon(x, y):
    Y = y + 0.14
    if Y < 0: ok = math.hypot(x / 0.78, Y / 0.82) < 1
    else: ok = abs(x) < 0.78 * math.sqrt(max(0, 1 - (Y / 0.94) ** 2.2))
    return ok or poly(x, y, ((0, 0.74), (0.13, 0.95), (-0.13, 0.95))) < 0.02


def cone(x, y):
    if poly(x, y, ((-0.66, -0.92), (0.66, -0.92), (0.04, 0.95), (-0.04, 0.95))) > 0.03: return 0
    a, b = (x * 1.5 + y * 0.9) / 0.42, (x * 1.5 - y * 0.9) / 0.42
    return 0.62 if abs(a % 1 - .5) > .41 or abs(b % 1 - .5) > .41 else 1


def umbrella(x, y):
    Y = y - 0.82
    if Y > 0: return 0
    if math.hypot(x / 2.0, Y / 1.62) > 1: return seg(x, y, 0, -0.95, 0, -0.75) < 0.05
    for i in range(4):  # scalloped below
        if ell(x, Y, -1.5 + 1.0 * i, 0.05, 0.46, 0.26) < 1: return 0
    return 0.72 if abs(abs(x) - 1.0 * math.sqrt(max(0, 1 - (Y / 1.62) ** 2))) < 0.03 or abs(x) < 0.025 else 1


def cloud(x, y):
    return any(math.hypot(x - a, y - b) < r for a, b, r in ((-0.95, 0.3, 0.55), (-0.35, -0.22, 0.7), (0.42, -0.1, 0.62), (1.0, 0.32, 0.52))) or (abs(x) < 1.0 and 0.1 < y < 0.845)


def drop(x, y):
    if y > 0.2: return math.hypot(x, y - 0.3) < 0.62
    v = (y + 0.95) / 1.15
    return 0 <= v <= 1 and abs(x) < 0.62 * v ** 1.15


def wool(x, y):
    return any(math.hypot(x - a, y - b) < r for a, b, r in ((-0.62, 0.02, 0.4), (-0.4, -0.42, 0.38), (0.06, -0.5, 0.4), (0.42, -0.28, 0.36), (0.5, 0.12, 0.36), (0.1, 0.22, 0.42), (-0.3, 0.26, 0.4), (0, -0.1, 0.5)))


def sheepdark(x, y):
    return (ell(x, y, 0.8, -0.2, 0.26, 0.36, 0.25) < 1 or ell(x, y, 0.6, -0.46, 0.2, 0.1, 0.5) < 1 or
            any(seg(x, y, a, 0.5, a, 0.88) < 0.085 for a in (-0.5, -0.2, 0.15, 0.42)))


def shur(a0):
    def f(x, y):
        c, s = math.cos(a0), math.sin(a0)
        X, Y = abs(x * c + y * s), abs(y * c - x * s)
        return X ** 0.62 + Y ** 0.62 < 0.97 and math.hypot(X, Y) > 0.13
    return f


def tophat(x, y):  # standing on its crown: the brim up
    return seg(x, y, -1.42, -0.72, 1.42, -0.72) < 0.19 or poly(x, y, ((-0.95, -0.7), (0.95, -0.7), (0.8, 0.9), (-0.8, 0.9))) < 0.06


def bunny(x, y):
    return ell(x, y, 0, 0, 0.34, 0.97) < 1


def weed(a0):  # dry stalks rolled into a ball, turned by a0
    import random
    rr = random.Random(7)
    arcs = [(rr.uniform(0, 6.28), rr.uniform(0.15, 0.6), rr.uniform(0.35, 0.75)) for _ in range(11)]

    def f(x, y):
        c, s = math.cos(a0), math.sin(a0)
        X, Y = x * c + y * s, y * c - x * s
        r = math.hypot(X, Y)
        if r > 0.97: return 0
        return abs(r - 0.88) < 0.05 or any(abs(math.hypot(X - d * math.cos(a), Y - d * math.sin(a)) - q) < 0.045 for a, d, q in arcs if r < 0.93)
    return f


def ghost(x, y):
    if ell(x, y, -0.26, -0.3, 0.12, 0.17) < 1 or ell(x, y, 0.26, -0.3, 0.12, 0.17) < 1 or ell(x, y, 0, 0.1, 0.13, 0.17) < 1: return 0
    if y < -0.18: return math.hypot(x / 0.76, (y + 0.18) / 0.78) < 1
    return abs(x) < 0.76 and y < 0.76 + 0.17 * math.cos(x * 12.4)


CHIPS = ((-0.35, -0.4), (0.3, -0.5), (0.05, 0.02), (-0.5, 0.25), (0.5, 0.2), (-0.05, 0.55), (0.35, 0.62))


def cookie(bite):
    def f(x, y):
        if math.hypot(x, y) > 0.95 + 0.02 * math.sin(math.atan2(y, x) * 9): return 0
        if bite and any(math.hypot(x - a, y - b) < r for a, b, r in ((0.95, -0.6, 0.42), (0.6, -0.95, 0.42), (1.0, -0.1, 0.3))): return 0
        return 0.35 if any(math.hypot(x - a, y - b) < 0.125 for a, b in CHIPS) else 1
    return f


def puff(x, y):
    return any(math.hypot(x - a, y - b) < r for a, b, r in ((-0.45, 0.2, 0.48), (0.05, -0.35, 0.52), (0.5, 0.15, 0.44), (0.05, 0.4, 0.45)))


def anger(x, y):  # the comic book mark: four bent strokes
    X, Y = abs(x), abs(y)
    return min(seg(X, Y, 0.22, 0.88, 0.3, 0.45), seg(X, Y, 0.3, 0.45, 0.45, 0.3), seg(X, Y, 0.45, 0.3, 0.88, 0.22)) < 0.13


def hook(x, y):  # an umbrella handle
    return (abs(math.hypot(x, y + 0.4) - 0.62) < 0.2 and y > -0.4) or math.hypot(x + 0.62, y + 0.4) < 0.2 or math.hypot(x - 0.62, y + 0.4) < 0.2


def fir(x, y):  # a little New Year tree: three tiers, each a soft triangle with a scalloped hem
    for top, bot, hw in ((-0.98, -0.28, 0.46), (-0.6, 0.3, 0.7), (-0.2, 0.92, 0.97)):
        if top <= y <= bot + 0.06:
            v = (y - top) / (bot - top)
            w = hw * min(1, v) ** 0.95
            hem = bot - 0.05 * math.cos(x * 9.5) ** 2  # the boughs' tips droop a little
            if abs(x) < w + 0.02 and y <= hem: return 1
    return 0


def wreath(x, y):  # a Christmas wreath: a ring of fir with ragged, bushy edges
    r, a = math.hypot(x, y), math.atan2(y, x)
    inner = 0.5 + 0.05 * math.sin(a * 11) + 0.02 * math.sin(a * 23 + 1)
    outer = 0.92 + 0.045 * math.sin(a * 13 + 1) + 0.02 * math.sin(a * 29)
    return inner < r < outer


def bow(x, y):  # a ribbon bow: two loops, the knot, two tails
    return (ell(x, y, -0.48, -0.22, 0.46, 0.3, 0.35) < 1 or ell(x, y, 0.48, -0.22, 0.46, 0.3, -0.35) < 1 or ell(x, y, 0, -0.15, 0.17, 0.2) < 1 or
            seg(x, y, -0.08, 0, -0.42, 0.88) < 0.13 or seg(x, y, 0.08, 0, 0.42, 0.88) < 0.13)


def flake(x, y):  # a snowflake: six arms, each with two little branches
    r, a = math.hypot(x, y), math.atan2(y, x)
    if r > 0.97: return 0
    k = (a + math.pi / 6) % (math.pi / 3) - math.pi / 6  # into one arm's sector
    X, Y = r * math.cos(k), r * math.sin(k)
    return (abs(Y) < 0.1 and X < 0.93) or r < 0.2 or min(seg(X, abs(Y), 0.5, 0, 0.76, 0.24), seg(X, abs(Y), 0.25, 0, 0.42, 0.17)) < 0.075


# ---- the holidays (Dec 2026, on approval): Valentine's, Easter, 1 April, Cosmonautics Day, Halloween, Maslenitsa, 8 March,
# 23 February, 1 September and his own birthday. Shading by coverage: a flat colour at less than full is darker on the black glass

def rbox(x, y, hw, hh, r):  # a rounded box's signed distance
    qx, qy = abs(x) - hw + r, abs(y) - hh + r
    return math.hypot(max(qx, 0), max(qy, 0)) + min(max(qx, qy), 0) - r


def sub(f, W, H, w, h, dx, dy):  # a w x h piece of a W x H picture, its middle dx, dy px from the picture's (pip.c adds them)
    def g(x, y):
        return f((x * h / 2 + dx) / (H / 2), (y * h / 2 + dy) / (H / 2))
    return g


def envelope(x, y):  # a card's envelope: the body, the folds from the lower corners to the middle a shade darker
    if rbox(x, y, 1.38, 0.95, 0.12) > 0: return 0
    return 0.62 if min(seg(x, y, -1.3, 0.9, 0, 0.05), seg(x, y, 1.3, 0.9, 0, 0.05)) < 0.05 else 1


def flap(up):  # its flap: shut, pointing down over the body; open, standing up behind it
    def f(x, y):
        q = ((-1.08, 1), (1.08, 1), (0, -0.92)) if up else ((-1.08, -1), (1.08, -1), (0, 0.92))
        return poly(x, y, q) < 0.04
    return f


def arrow(x, y):  # Cupid's: a long shaft (it goes right through the heart: pip.c draws the heart over its middle), the head to the right, feathers to the left
    if seg(x, y, -3.9, 0, 3.6, 0) < 0.11: return 1
    if poly(x, y, ((3.25, -0.62), (4.5, 0), (3.25, 0.62), (3.5, 0))) < 0.02: return 1
    return any(seg(x, y, a, 0, a - 0.55, s * 0.62) < 0.12 for a in (-3.1, -3.5, -3.9) for s in (-1, 1)) * 0.8


def egg_in(x, y):
    a = 0.66 + 0.1 * y  # wider below
    return (x / a) ** 2 + (y / 0.97) ** 2 < 1


def egg(x, y):
    return 1 if egg_in(x, y) else 0


def eggband(kind):  # a painted band round the egg: a zigzag or a wave
    def f(x, y):
        if not egg_in(x, y): return 0
        if kind == 0:
            t = (x * 2.6) % 1
            return abs(y + 0.2 - 0.13 * (abs(t - 0.5) * 4 - 1)) < 0.075
        return abs(y - 0.38 - 0.07 * math.sin(x * 11)) < 0.07
    return f


def brush(x, y):  # a little paintbrush leaning right: the handle, the ferrule a shade darker; the tip is a dot of paint
    if seg(x, y, 0.25, -0.95, -0.12, 0.35) < 0.1: return 1
    return 0.6 if seg(x, y, -0.12, 0.35, -0.2, 0.6) < 0.13 else 0


ZAG = [(-0.9 + 0.15 * i, -0.18 + (0.12 if i % 2 else -0.1)) for i in range(13)]


def zag_y(x):
    for (ax, ay), (bx, by) in zip(ZAG, ZAG[1:]):
        if ax <= x <= bx: return ay + (by - ay) * (x - ax) / (bx - ax)
    return -0.18


def crack(x, y):  # the egg's crack along the zigzag, and two little ones off it
    if not egg_in(x, y): return 0
    d = min(seg(x, y, *a, *b) for a, b in zip(ZAG, ZAG[1:]))
    d = min(d, seg(x, y, -0.15, -0.06, -0.05, 0.2), seg(x, y, 0.3, -0.06, 0.42, 0.14))
    return d < 0.035


def shell(top):  # the egg's two halves, broken along the zigzag
    def f(x, y):
        return egg_in(x, y) and ((y < zag_y(x)) == top)
    return f


def chick(x, y):  # round, a tuft on top, two little wings
    if math.hypot(x, y - 0.12) < 0.78: return 1
    if any(seg(x, y, 0.0, -0.62, a, -0.95) < 0.07 for a in (-0.18, 0.05, 0.22)): return 1
    return 0.8 if ell(x, y, -0.78, 0.3, 0.2, 0.32, 0.5) < 1 or ell(x, y, 0.78, 0.3, 0.2, 0.32, -0.5) < 1 else 0


def beak(x, y):
    return poly(x, y, ((-1.1, -0.6), (1.1, -0.6), (0, 0.9))) < 0.08


HELM_R, HELM_T, HELM_N = 176, 13, 12  # the helmet's rim, px from its middle: radius, half its thickness; in 12 pieces (30 degrees)
HELM_A = 360 / HELM_N


def helm_box(k):  # one piece of the rim, its box set round its middle (pip.c puts it at HELM_R along k * 30 degrees)
    a0, a1 = math.radians(k * HELM_A - HELM_A / 2), math.radians(k * HELM_A + HELM_A / 2)
    mx, my = HELM_R * math.cos(math.radians(k * HELM_A)), HELM_R * math.sin(math.radians(k * HELM_A))
    xs, ys = [], []
    for i in range(41):
        a = a0 + (a1 - a0) * i / 40
        for r in (HELM_R - HELM_T, HELM_R + HELM_T):
            xs.append(r * math.cos(a) - mx), ys.append(r * math.sin(a) - my)
    hw, hh = max(abs(v) for v in xs) + 2, max(abs(v) for v in ys) + 2
    return 2 * math.ceil(hw), 2 * math.ceil(hh)


def helm(k):
    w, h = helm_box(k)
    mx, my = HELM_R * math.cos(math.radians(k * HELM_A)), HELM_R * math.sin(math.radians(k * HELM_A))
    def f(x, y):
        px, py = x * h / 2 + mx, y * h / 2 + my
        a = math.degrees(math.atan2(py, px))
        if (a - (k * HELM_A - HELM_A / 2)) % 360 > HELM_A + 0.5: return 0
        d = abs(math.hypot(px, py) - HELM_R)
        return 0 if d > HELM_T else 0.7 + 0.3 * (1 - d / HELM_T) ** 0.5  # a round tube: lighter along its middle
    return f


def glint(x, y):  # the glass's shine: a streak along the rim, up on the left (its middle 140 px from the helmet's, down-right of it)
    r, a = math.hypot(x - 2.83, y - 2.83), math.degrees(math.atan2(y - 2.83, x - 2.83))
    da = (a + 135 + 180) % 360 - 180
    if abs(da) > 13: return 0
    return 0.85 if abs(r - 4.0) < 0.22 * math.cos(da / 13 * math.pi / 2) else 0


def rocket(x, y):  # flying right: a body, the nose, two fins, a porthole cut out
    if math.hypot(x - 0.35, y) < 0.24: return 0
    body = ell(x, y, 0.1, 0, 1.25, 0.5) < 1
    nose = poly(x, y, ((0.9, -0.38), (1.85, 0), (0.9, 0.38))) < 0.04
    fins = poly(x, y, ((-0.75, -0.4), (-1.35, -0.95), (-1.15, -0.25))) < 0.03 or poly(x, y, ((-0.75, 0.4), (-1.35, 0.95), (-1.15, 0.25))) < 0.03
    return 1 if body or nose else 0.75 if fins else 0


def jack_holes(x, y):  # the jack-o'-lantern's face: two eyes, a nose, a grin with two teeth
    eyes = poly(x, y, ((-0.68, -0.05), (-0.22, -0.05), (-0.45, -0.45))) < 0 or poly(x, y, ((0.68, -0.05), (0.22, -0.05), (0.45, -0.45))) < 0
    nose = poly(x, y, ((-0.1, 0.18), (0.1, 0.18), (0, 0.02))) < 0
    m = 0.3 + 0.18 * (1 - (x / 0.85) ** 2)  # the grin's lower edge
    grin = abs(x) < 0.85 and 0.28 + 0.1 * (1 - (x / 0.85) ** 2) < y < m + 0.12 * (1 - (x / 0.85) ** 2)
    teeth = (abs(x - 0.3) < 0.09 or abs(x + 0.25) < 0.09) and y < 0.47
    return eyes or nose or (grin and not teeth)


def pumpkin(x, y):  # lobes, the lines between them a shade darker, the face cut out
    if not any(ell(x, y, a, 0.1, rx, 0.86) < 1 for a, rx in ((-0.62, 0.62), (0.62, 0.62), (-0.3, 0.6), (0.3, 0.6), (0, 0.55))): return 0
    if jack_holes(x, y): return 0
    return 0.72 if any(abs(abs(x) - a * math.sqrt(max(0, 1 - ((y - 0.1) / 0.86) ** 2))) < 0.035 for a in (0.38, 0.95)) else 1


def jackface(x, y):
    return 1 if jack_holes(x, y) else 0


def stem(x, y):
    return seg(x, y, -0.05, 0.95, 0.15, -0.6) < 0.32 or seg(x, y, 0.15, -0.6, 0.6, -0.85) < 0.2


def bat(up):
    def f(x, y):
        if ell(x, y, 0, 0.05, 0.22, 0.32) < 1: return 1
        if poly(x, y, ((-0.17, -0.18), (-0.1, -0.42), (-0.03, -0.2))) < 0.02 or poly(x, y, ((0.17, -0.18), (0.1, -0.42), (0.03, -0.2))) < 0.02: return 1
        X = abs(x)
        if X < 0.15 or X > 1.72: return 0
        tip = -0.85 if up else 0.55  # the wing's tip
        v = (X - 0.15) / 1.57
        top = -0.12 + (tip + 0.12) * v ** 1.2 if up else -0.15 + (tip + 0.3) * v
        bot = top + 0.55 * (1 - v) + 0.1 - 0.16 * abs(math.sin(v * math.pi * 3))  # scalloped below
        return top < y < bot
    return f


def pancake(x, y):  # a blin seen from the side: a flat ellipse with a lacy edge, browned spots a shade darker
    r = ell(x, y, 0, 0, 4.85, 0.9)
    if r > 1 + 0.03 * math.sin(x * 9): return 0
    return 0.8 if (math.sin(x * 5.3) * math.sin(y * 6 + x * 2) > 0.55) else 1


def sun(x, y):  # the sun as a blin: a lacy disc and twelve rays
    r, a = math.hypot(x, y), math.atan2(y, x)
    if r < 0.6:
        return 0.78 if math.sin(x * 14) * math.sin(y * 14) > 0.45 else 1
    k = (a % (math.pi / 6)) - math.pi / 12
    return r < 0.97 and abs(k) * r < 0.11 * (0.97 - r) / 0.37 + 0.005 and r > 0.66


def stems(x, y):  # a bouquet's stems from one point below, two leaves
    if any(seg(x, y, 0, 0.98, a, -0.9) < 0.045 for a in (-0.62, -0.3, 0, 0.3, 0.62)): return 1
    return 0.85 if leaf(1)((x - 0.35) * 3, (y - 0.15) * 3) or leaf(-1)((x + 0.35) * 3, (y - 0.15) * 3) else 0


def wrap(x, y):  # its paper: a cone, the top edge zigzag, a fold a shade darker
    v = (y + 1) / 2
    w = 1.15 - 0.85 * v
    top = -0.88 + 0.12 * abs(((x * 2.4) % 1) - 0.5) * 2
    if not (abs(x) < w and top < y < 0.98): return 0
    return 0.7 if abs(x - 0.25 * (1 - v)) < 0.03 else 1


def pilotka(x, y):  # a forage cap side on: low, its two ends peaked, the turned-up side a shade lighter than the crown
    u = x / 2.25
    if abs(u) > 1: return 0
    top, bot, fold = -0.15 - 0.68 * u ** 4, 0.86 - 0.22 * u ** 2, 0.14 + 0.12 * u ** 2
    if not (top < y < bot): return 0
    if abs(y - fold) < 0.05: return 0.6
    return 1 if y > fold else 0.8


def hand(x, y):  # a mitt at the brow in a salute: the palm, the fingers' lines a shade darker
    c, s = math.cos(-0.55), math.sin(-0.55)
    X, Y = x * c + y * s, -x * s + y * c
    if rbox(X, Y, 0.42, 0.78, 0.3) > 0 and ell(X, Y, 0.45, 0.45, 0.18, 0.3, 0.6) > 1: return 0
    return 0.7 if Y < 0.05 and any(abs(X - a) < 0.03 for a in (-0.14, 0.14)) else 1


def lens(x, y):
    return abs(math.hypot(x, y) - 0.9) < 0.07


def bell(x, y):  # a school handbell: the bell flaring out, the handle, the clapper
    if seg(x, y, 0, -0.95, 0, -0.55) < 0.14: return 1
    v = (y + 0.55) / 1.25
    if 0 <= v <= 1:
        w = 0.32 + 0.52 * v ** 2.2
        if abs(x) < w: return 0.72 if abs(y - 0.55) < 0.05 else 1
    return 1 if math.hypot(x, y - 0.85) < 0.14 else 0


def book(x, y):  # an open book: two pages bowed at the spine, the lines of text a shade darker
    X = abs(x)
    if X < 0.06 or X > 2.05: return 0
    top = -0.8 + 0.12 * math.sqrt(X / 2.05)
    if not (top < y < 0.85 + 0.08 * math.sqrt(X / 2.05)): return 0
    if 0.25 < X < 1.85 and y > top + 0.22 and y < 0.7 and ((y - top - 0.22) % 0.27) < 0.09: return 0.5
    return 1


def cake(x, y):  # a birthday cake: the sponge a shade darker, the icing dripping over it and a cream line, the plate below
    if abs(y - 0.9) < 0.07 and abs(x) < 1.42: return 1
    if rbox(x, y - 0.04, 1.15, 0.8, 0.14) > 0: return 0
    if y < -0.3 + 0.22 * max(0, math.cos(x * 6.5)) ** 3: return 1
    return 1 if abs(y - 0.35) < 0.05 else 0.7


# a balloon in the shape of each digit: fat round strokes, lighter along the middle like a tube; (strokes as points)
def _arc(cx, cy, r, a0, a1, ry=None, n=28):
    return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cy + (ry or r) * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]


def _bez(a, c, b, n=20):
    return [((1 - t) ** 2 * a[0] + 2 * (1 - t) * t * c[0] + t * t * b[0], (1 - t) ** 2 * a[1] + 2 * (1 - t) * t * c[1] + t * t * b[1]) for t in (i / n for i in range(n + 1))]


_SIX = [_arc(0, 0.3, 0.36, 0, 360), _bez((-0.36, 0.3), (-0.38, -0.62), (0.3, -0.7))]
DIGITS = [
    [_arc(0, 0, 0.36, 0, 360, 0.66)],
    [[(0.05, 0.72), (0.05, -0.72), (-0.25, -0.45)]],
    [_arc(0, -0.36, 0.34, 180, 395) + [(-0.36, 0.68), (0.38, 0.68)]],
    [_arc(0, -0.38, 0.31, 200, 450), _arc(0, 0.32, 0.36, 270, 520)],
    [[(0.18, 0.72), (0.18, -0.72), (-0.38, 0.3), (0.4, 0.3)]],
    [[(0.34, -0.7), (-0.26, -0.7), (-0.32, -0.06)] + _arc(0, 0.3, 0.38, 230, 510)],
    _SIX,
    [[(-0.38, -0.7), (0.38, -0.7), (-0.1, 0.72)]],
    [_arc(0, -0.38, 0.28, 0, 360), _arc(0, 0.32, 0.36, 0, 360)],
    [[(-x, -y) for x, y in s] for s in _SIX],
]


def digit(n, w=60, h=86):
    import numpy as np
    S = SS * 2
    ys, xs = np.mgrid[0:h * S, 0:w * S]
    X, Y = ((xs + 0.5) / (w * S) * 2 - 1) * (w / h), (ys + 0.5) / (h * S) * 2 - 1
    d = np.full(X.shape, 9.0)
    for s in DIGITS[n]:
        for (ax, ay), (bx, by) in zip(s, s[1:]):
            dx, dy = bx - ax, by - ay
            t = np.clip(((X - ax) * dx + (Y - ay) * dy) / max(1e-9, dx * dx + dy * dy), 0, 1)
            d = np.minimum(d, np.hypot(X - ax - dx * t, Y - ay - dy * t))
    R = 0.2
    v = np.where(d < R, 0.62 + 0.38 * np.sqrt(np.clip(1 - (d / R) ** 2, 0, 1)), 0)
    def f(x, y):
        i, j = int((y + 1) / 2 * h * S), int((x / (w / h) + 1) / 2 * w * S)
        return v[min(h * S - 1, max(0, i)), min(w * S - 1, max(0, j))]
    return f


# the bottom key and the rhythm game (Dec 2026)
def drum(x, y):  # a snare drum: the top an ellipse (the skin, lighter), the shell below with its rims and zigzag cords, a shade darker
    X = abs(x)
    if X > 1.25: return 0
    top = ell(x, y, 0, -0.45, 1.22, 0.32)
    if top < 1: return 1 if top < 0.82 else 0.85
    if -0.45 <= y <= 0.55:
        bot = ell(x, y, 0, 0.55, 1.22, 0.32)
        if y < 0.55 or bot < 1:
            if abs(y - 0.45) < 0.07 or abs(y + 0.32) < 0.06: return 1  # the rims
            k = (x + 1.25) % 0.42
            zig = -0.25 + 0.6 * (k / 0.42 if k < 0.21 else (0.42 - k) / 0.42) * 2
            if abs(y - zig) < 0.05 and -0.3 < y < 0.4: return 1  # the cords
            return 0.62
    return 0


def stick(a):  # a drumstick from the lower end (its grip) up at angle a (rad from upright, + to the right), a round tip
    def f(x, y):
        ax, ay = -math.sin(a) * 0.85, math.cos(a) * 0.85
        bx, by = math.sin(a) * 0.75, -math.cos(a) * 0.75
        if math.hypot(x - bx, y - by) < 0.13: return 1
        d = seg(x, y, ax, ay, bx, by)
        t = max(0, min(1, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / ((bx - ax) ** 2 + (by - ay) ** 2)))
        return 1 if d < 0.085 - 0.03 * t else 0
    return f


def cup(sd):  # a headphone's ear cup seen from the front: a rounded pad, the cushion lighter on the eye's side
    def f(x, y):
        r = rbox(x, y, 0.42, 0.85, 0.38)
        if r > 0: return 0
        return 0.75 if x * sd < -0.05 and r > -0.16 else 1
    return f


def band(x, y):  # the headphones' band: an arc over his head
    r = math.hypot(x / 3.0, (y - 1.6) / 2.45)
    return 1 if abs(r - 1) < 0.035 and y < 0.85 else 0


def wave(x, y):  # a sound wave: three arcs ")))"
    for i, r in enumerate((0.45, 0.75, 1.05)):
        if abs(math.hypot(x + 0.9, y) - r) < 0.07 and abs(y) < 0.7 * r and x > -0.9: return 1 - 0.15 * i
    return 0


# ---- food (Dec 2026): what he is fed falls in and is eaten in its own scene; each colour its own picture
BITES = ((0.92, -0.35, 0.34), (0.95, 0.35, 0.34), (-0.9, 0.0, 0.36))  # apple and donut: bites from the right, then the left


def apple(n):  # an apple, n bites out of it (its leaf and stem are pictures of their own)
    def f(x, y):
        r = math.hypot(x * (1 - 0.08 * y), (y - 0.05) / 0.92)
        if r > 0.9 or (y < -0.6 and abs(x) < 0.14 and y < -0.85 + 0.6 * abs(x)): return 0  # round, a dimple at the stem
        for a, b, rr in BITES[:n]:
            if math.hypot(x - a, (y - b) * 0.9) < rr: return 0
        return 0.84 if ell(x, y, -0.42, -0.3, 0.12, 0.22, 0.4) < 1 else 1  # a shine
    return f


def core(x, y):  # what is left: a waist of an apple between its top and bottom
    w = 0.22 + 0.55 * min(1, abs(y) / 0.9) ** 3
    if abs(y) > 0.9 or abs(x) > w: return 0
    return 0.6 if abs(x) < 0.08 and abs(y) < 0.35 and abs(y) % 0.2 < 0.08 else 1  # pips


def stalk(x, y):  # the apple's stem and a leaf
    if seg(x, y, 0, 1, 0.1, -0.2) < 0.17: return 1
    return 1 if ell(x, y, 0.55, -0.35, 0.5, 0.24, -0.5) < 1 else 0


MEL_FRONT = (None, 0.24, 0.4, 0.55, 0.7, 0.9, 2.0)  # how far down the bites have gone at each picture: 1..4 the red, 5 the rind's last


def mel_bitten(gx, gy, stage):  # eaten from the cut down: all above a front of round bites, so what is left always hangs together
    if stage == 0: return False
    d = MEL_FRONT[stage]
    if gy < d - 0.13: return True
    off = 0.11 * (stage % 2)
    return any(math.hypot(gx - (-1.1 + off + 0.27 * k), gy - (d - 0.08)) < 0.16 for k in range(10))


def melon(stage, rind=False):  # a watermelon slice (a half disc, the cut up): the red with its seeds, or the rind; stage: bites taken
    def f(x, y):
        gx, gy = x / 2, (y + 1) / 2  # the picture is 160 x 80: x runs -2..2, y -1..1 -> the slice's -1..1 across, 0 (cut)..1 down
        r = math.hypot(gx, gy)
        if gy < 0.02 or r > 1: return 0
        if (r > 0.84) != rind or (not rind and r > 0.8): return 0
        if mel_bitten(gx, gy, stage): return 0
        if rind: return 1
        for sx, sy in ((-0.55, 0.3), (-0.2, 0.45), (0.15, 0.3), (0.5, 0.45), (-0.35, 0.62), (0.3, 0.62), (0.0, 0.18)):
            if ell(gx, gy, sx, sy, 0.035, 0.06) < 1: return 0.25
        return 1
    return f


def bowl(x, y):  # a noodle bowl: a deep half, its rim, a band round it a shade darker
    if abs(y + 0.62) < 0.12 and abs(x) < 1.9: return 1  # the rim
    Y = y + 0.55
    if Y < 0 or math.hypot(x / 1.85, Y / 1.45) > 1: return 0
    return 0.72 if 0.35 < Y < 0.55 else 1


def donut(n, icing):  # a ring doughnut from above (dough, or the icing on it with its drips), n bites out
    def f(x, y):
        r = math.hypot(x, y)
        if r < 0.36 or r > 0.95: return 0
        for a, b, rr in BITES[:n]:
            if math.hypot(x - a, y - b) < rr + 0.06: return 0
        if not icing: return 1
        wav = 0.8 + 0.035 * math.sin(math.atan2(y, x) * 9)
        return 1 if 0.44 < r < wav else 0
    return f


def berry(x, y):  # a strawberry: round shoulders, a point below; its seeds a shade darker
    t = (y + 0.85) / 1.8
    if not 0 <= t <= 1: return 0
    w = 0.9 * min(1, math.sqrt(t / 0.28)) * (min(1, (1 - t) / 0.72)) ** 0.8
    if abs(x) > w: return 0
    if (math.sin(x * 11) * math.sin(y * 11 + x * 4)) > 0.8: return 0.45
    return 1


def calyx(x, y):  # the strawberry's green top: five leaves and a stalk
    if seg(x, y, 0, -0.2, 0.05, -0.95) < 0.09: return 1
    for i in range(5):
        a = math.pi * (0.1 + 0.2 * i)
        if ell(x, y, math.cos(a) * 0.55, -0.05 + math.sin(a) * 0.25, 0.42, 0.16, a) < 1: return 1
    return 0


# name (the enum in sprite.h, in its order): the shape, the sizes used

# ---- touch (Dec 2026): a tuft of hair on end (ruffled), a wave's crest (sailing)
def tuft(x, y):  # a cowlick: three curved strands from one root, tapering, the middle one tallest and curling over
    for ex, ey, cx, cy in ((0.15, -0.95, -0.45, -0.15), (-0.85, -0.4, -0.15, -0.25), (0.85, -0.3, 0.2, -0.35)):
        for i in range(16):
            t0, t1 = i / 16, (i + 1) / 16
            def at(t):  # a quadratic Bezier from the root (0, 0.85)
                return ((1 - t) ** 2 * 0 + 2 * (1 - t) * t * cx + t * t * ex, (1 - t) ** 2 * 0.85 + 2 * (1 - t) * t * cy + t * t * ey)
            a, b = at(t0), at(t1)
            if seg(x, y, a[0], a[1], b[0], b[1]) < 0.17 - 0.12 * t0: return 1
    return 0


def swell(x, y):  # the sea's edge: two crests rising to round points, troughs between, a flat bottom
    if y > 0.75: return 0
    u = ((x + 2.5) / 2.5) % 1  # x runs -2.5..2.5 (110 x 44): two crests
    u = (u + 0.1 * math.sin(2 * math.pi * u)) % 1  # leaning forward, to the right
    top = -0.8 + 1.3 * (abs(u - 0.5) * 2) ** 0.75
    return 1 if y > top else 0



ART = [] if os.environ.get("SPRITES_SHAPES_ONLY") else [("HEART", heart, (0, 1, 3, 4), (136, 124)), ("STAR", star, (0, 1, 2, 3, 4)), ("SPARK", spark, (0, 1, 2, 3)), ("NOTE", note, (2,)), ("NOTE2", note2, (2,)),
       ("ZED", zed, (0, 1, 2)), ("RING", ring, (0, 1, 2, 3)), ("BFLY0", bfly(1), (3,)), ("BFLY1", bfly(0.42), (3,)), ("EARL", ear(1), (2, 4)),
       ("EARR", ear(-1), (2, 4)), ("FLAME0", flame(-0.25), (1, 2, 3)), ("FLAME1", flame(0.05), (1, 2, 3)), ("FLAME2", flame(0.3), (1, 2, 3)),
       ("DOT", dot, (0, 1, 2, 3, 4)), ("BOLT", bolt, (1, 2, 3, 4)), ("HEART2", heart, (), (112, 102)),
       ("HALFL", half(-1), (4,)), ("HALFR", half(1), (4,)), ("FLOWER", flower, (1, 2, 3)), ("LEAFR", leaf(1), (1, 2, 3)),
       ("LEAFL", leaf(-1), (1, 2, 3)), ("RIBBON", ribbon, (3,)), ("DISCO", disco, (4,)), ("BULB", bulb, (), (72, 88)), ("SCREW", bulbbase, (), (38, 34)),
       ("PAW", paw, (), (134, 134)), ("PADS", pads, (), (104, 104)), ("CROWN", crown, (), (150, 104)), ("HALO", halo, (), (150, 54)),
       ("HORNL", horn(-1), (), (60, 74)), ("HORNR", horn(1), (), (60, 74)), ("BALLOON", balloon, (), (100, 122)), ("CONE", cone, (), (66, 92)),
       ("UMBRELLA", umbrella, (), (264, 130)), ("HOOK", hook, (2,)), ("CLOUD", cloud, (), (176, 100)), ("DROP", drop, (0, 1)), ("WOOL", wool, (), (92, 84)),
       ("SHEEP", sheepdark, (), (92, 84)), ("SHUR0", shur(0), (2, 3)), ("SHUR1", shur(.785), (3,)), ("TOPHAT", tophat, (), (150, 92)),
       ("BUNNY", bunny, (), (40, 104)), ("WEED0", weed(0), (), (76, 76)), ("WEED1", weed(-.8), (), (76, 76)), ("WEED2", weed(-1.6), (), (76, 76)),
       ("GHOST", ghost, (), (96, 108)), ("COOKIE", cookie(0), (3,)), ("COOKIE2", cookie(1), (3,)), ("PUFF", puff, (1, 2, 3)), ("ANGER", anger, (3,)),
       ("FIR", fir, (), (132, 136)), ("FLAKE", flake, (0, 1)), ("WREATH", wreath, (), (150, 150)), ("BOW", bow, (), (76, 58)),
       ("ENVELOPE", envelope, (), (120, 84)), ("FLAP", flap(0), (), (120, 50)), ("FLAPUP", flap(1), (), (120, 50)), ("ARROW", arrow, (), (190, 40)),
       # the egg 96 x 120; its bands, the crack and the halves are pieces of that frame (sub: pip.c puts each at the egg's middle + its dy)
       ("EGG", egg, (), (96, 120)), ("EGGZIG", sub(eggband(0), 96, 120, 96, 28, 0, -12), (), (96, 28)), ("EGGWAVE", sub(eggband(1), 96, 120, 96, 20, 0, 23), (), (96, 20)),
       ("BRUSH", brush, (), (34, 80)), ("CRACK", sub(crack, 96, 120, 96, 32, 0, -3), (), (96, 32)),
       ("SHELLTOP", sub(shell(True), 96, 120, 96, 58, 0, -32), (), (96, 58)), ("SHELLBOT", sub(shell(False), 96, 120, 96, 80, 0, 21), (), (96, 80)),
       ("CHICK", chick, (), (84, 80)), ("BEAK", beak, (), (22, 16)),
       ("HELM0", helm(0), (), helm_box(0)), ("HELM1", helm(1), (), helm_box(1)), ("HELM2", helm(2), (), helm_box(2)), ("HELM3", helm(3), (), helm_box(3)), ("HELM4", helm(4), (), helm_box(4)), ("HELM5", helm(5), (), helm_box(5)), ("HELM6", helm(6), (), helm_box(6)), ("HELM7", helm(7), (), helm_box(7)), ("HELM8", helm(8), (), helm_box(8)), ("HELM9", helm(9), (), helm_box(9)), ("HELM10", helm(10), (), helm_box(10)), ("HELM11", helm(11), (), helm_box(11)),
       ("GLINT", glint, (), (70, 70)), ("ROCKET", rocket, (), (100, 50)), ("PUMPKIN", pumpkin, (), (150, 120)), ("JACKFACE", sub(jackface, 150, 120, 108, 68, 0, 5), (), (108, 68)),
       ("STEM", stem, (), (24, 30)), ("BAT0", bat(True), (), (70, 40)), ("BAT1", bat(False), (), (70, 40)), ("PANCAKE", pancake, (), (130, 26)),
       ("SUN", sun, (), (110, 110)), ("STEMS", stems, (), (90, 110)), ("WRAP", wrap, (), (110, 90)), ("PILOTKA", pilotka, (), (170, 70)),
       ("HAND", hand, (), (60, 76)), ("LENS", lens, (), (130, 130)), ("BELL", bell, (), (70, 80)), ("BOOK", book, (), (190, 90)), ("CAKE", cake, (), (150, 100)),
       ("DIGIT0", digit(0), (), (60, 86)), ("DIGIT1", digit(1), (), (60, 86)), ("DIGIT2", digit(2), (), (60, 86)), ("DIGIT3", digit(3), (), (60, 86)), ("DIGIT4", digit(4), (), (60, 86)), ("DIGIT5", digit(5), (), (60, 86)), ("DIGIT6", digit(6), (), (60, 86)), ("DIGIT7", digit(7), (), (60, 86)), ("DIGIT8", digit(8), (), (60, 86)), ("DIGIT9", digit(9), (), (60, 86)),
       ("DRUM", drum, (), (150, 96)), ("STICKLU", stick(-0.95), (), (80, 80)), ("STICKLD", stick(-0.25), (), (80, 80)),
       ("STICKRU", stick(0.95), (), (80, 80)), ("STICKRD", stick(0.25), (), (80, 80)),
       ("CUPL", cup(-1), (), (44, 92)), ("CUPR", cup(1), (), (44, 92)), ("BAND", band, (), (330, 110)), ("WAVE", wave, (1, 2)),
       ("APPLE0", apple(0), (), (84, 88)), ("APPLE1", apple(1), (), (84, 88)), ("APPLE2", apple(2), (), (84, 88)), ("APPLE3", apple(3), (), (84, 88)),
       ("CORE", core, (), (40, 84)), ("STALK", stalk, (), (36, 30)),
       ("MELON0", melon(0), (), (160, 80)), ("MELON1", melon(1), (), (160, 80)), ("MELON2", melon(2), (), (160, 80)), ("MELON3", melon(3), (), (160, 80)),
       ("MELON4", melon(4), (), (160, 80)), *((f"RIND{k}", melon(k, True), (), (160, 80)) for k in range(6)),
       ("BOWL", bowl, (), (150, 80)),
       ("DONUT0", donut(0, 0), (), (110, 110)), ("DONUT1", donut(1, 0), (), (110, 110)), ("DONUT2", donut(2, 0), (), (110, 110)),
       ("ICING0", donut(0, 1), (), (110, 110)), ("ICING1", donut(1, 1), (), (110, 110)), ("ICING2", donut(2, 1), (), (110, 110)),
       ("BERRY", berry, (), (64, 76)), ("CALYX", calyx, (), (60, 40)),
       ("TUFT", tuft, (), (70, 70)), ("SWELL", swell, (), (110, 44))]


def mask(f, w, h=0):
    h = h or w
    o = [((i + 0.5) / SS) for i in range(SS)]
    return [round(sum(float(f(((x + a) / w * 2 - 1) * (w / h), (y + b) / h * 2 - 1)) for a in o for b in o) / SS / SS * 255) for y in range(h) for x in range(w)]


def main():
    out = ["/* Made by tools/sprites.py: A8 coverage of the little pictures round Pip's eyes (sprite.c). Do not edit. */",
           '#include "sprite.h"', ""]
    table, own, total = [], [], 0
    for name, f, sizes, *big in ART:
        row = []
        for z in range(len(PX)):
            if z not in sizes:
                row.append("NULL")
                continue
            m = mask(f, PX[z])
            total += len(m)
            v = f"{name.lower()}{z}"
            out.append(f"static const uint8_t {v}[{len(m)}] = {{")
            out += ["    " + ",".join(map(str, m[i:i + 46])) + "," for i in range(0, len(m), 46)]
            out.append("};")
            row.append(v)
        if big:
            w, h = big[0]
            m = mask(f, w, h)
            total += len(m)
            v = f"{name.lower()}_own"
            out.append(f"static const uint8_t {v}[{len(m)}] = {{")
            out += ["    " + ",".join(map(str, m[i:i + 46])) + "," for i in range(0, len(m), 46)]
            out.append("};")
            row.append(v)
            own.append(f"    [SP_{name}] = {{{w}, {h}}},")
        else:
            row.append("NULL")
        table.append(f"    [SP_{name}] = {{{', '.join(row)}}},")
    out += ["", "const uint8_t *const sprite_art[SP_KINDS][SPRITE_SIZES] = {", *table, "};", "", "const uint16_t sprite_own[SP_KINDS][2] = {", *own, "};", ""]
    with open(os.path.join(ROOT, "ui", "sprite_art.c"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(out))
    print(f"ui/sprite_art.c: {len(ART)} pictures, {total} bytes")


if __name__ == "__main__":
    main()
