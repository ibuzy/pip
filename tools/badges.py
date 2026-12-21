"""The achievements' icons (ui/ach.c's fifty-five, a "?" for the secret ones and a padlock): ui/badge_art.c, A8 masks in flash.

    py tools/badges.py [--sheet out.png [--draft]]

Each icon is two masks the screen paints in two inks (ach_ui.c): the plate and the picture on it, so it takes the theme's
colours. Three sets, one a theme, each in two sizes (the list's and the card's that pops up):
  Стандартная - a medal: a disc and a fine ring round it, the picture drawn smooth;
  Ретро       - pixels: everything sampled on a 15 x 15 grid of cells, a tile with its corners cut (as th_cells);
  Барби       - a scalloped rosette, the picture's corners rounded off and its strokes a little fatter.
A picture is a shape over -1..1 (y down), sampled on a fine grid once (FINE) and boxed down to each size."""
import math, os, re, sys
from concurrent.futures import ProcessPoolExecutor
import numpy as np
from PIL import Image

os.environ["SPRITES_SHAPES_ONLY"] = "1"  # the shapes alone: working out the sprites' own list takes ten seconds, in every worker
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sprites import seg, ell, heart, star, cookie, anger, fir, crown, balloon, drop, bolt, poly, rbox  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DRAFT = "--draft" in sys.argv  # a quick look (--sheet) at a coarser grid; ui/badge_art.c is not written
FINE = 120 if DRAFT else 360
SIZES = {0: (44, 64), 1: (45, 60), 2: (44, 64)}  # a theme's list and card sizes (Ретро's: 15 cells of 3 and of 4 px)
GRID = 15
LOCK = 18  # the small padlock in a locked one's corner (Ретро: 9 cells of 2 px)


# ---------------- helpers ----------------
def ring(x, y, cx, cy, r, w):
    return abs(math.hypot(x - cx, y - cy) - r) < w


def arc(x, y, cx, cy, r, w, a0, a1):  # a stroke along a circle from a0 to a1 (rad, y down: clockwise)
    a = math.atan2(y - cy, x - cx)
    if a0 <= a1: inside = a0 <= a <= a1 or a0 <= a + 2 * math.pi <= a1
    else: inside = a >= a0 or a <= a1
    if inside and abs(math.hypot(x - cx, y - cy) - r) < w: return True
    for b in (a0, a1):  # round ends
        if math.hypot(x - cx - r * math.cos(b), y - cy - r * math.sin(b)) < w: return True
    return False


DIG = {  # strokes of a digit in a 0..1 box (y down)
    "0": None,
    "1": [((0.22, 0.22), (0.55, 0.0)), ((0.55, 0.0), (0.55, 1.0))],
    "8": None,
    "3": [((0.08, 0.0), (0.88, 0.0)), ((0.88, 0.0), (0.45, 0.4))],
    "7": [((0.0, 0.0), (0.95, 0.0)), ((0.95, 0.0), (0.38, 1.0))],
}


def digits(x, y, text, cx, cy, h, w_stroke, gap=0.18):  # distance-ish test: is (x, y) on the strokes of `text`
    cw = h * 0.6
    total = len(text) * cw + (len(text) - 1) * h * gap
    for i, ch in enumerate(text):
        x0 = cx - total / 2 + i * (cw + h * gap)
        u, v = (x - x0) / cw, (y - (cy - h / 2)) / h
        if ch == "0":
            if abs(rbox((u - 0.5) * cw, (v - 0.5) * h, cw / 2, h / 2, cw / 2) ) < w_stroke: return True
            continue
        if ch == "8":  # two rings, one on the other
            for v0, hh in ((0.25, 0.25), (0.74, 0.26)):
                if abs(rbox((u - 0.5) * cw, (v - v0) * h, cw / 2, hh * h, hh * h * 0.9)) < w_stroke: return True
            continue
        for a, b in DIG[ch]:
            if seg(x, y, x0 + a[0] * cw, cy - h / 2 + a[1] * h, x0 + b[0] * cw, cy - h / 2 + b[1] * h) < w_stroke: return True
        if ch == "3" and arc(x, y, x0 + 0.45 * cw, cy - h / 2 + 0.69 * h, 0.31 * h, w_stroke, -1.75, 2.6): return True
    return False


# ---------------- the pictures, each over -1..1 ----------------
def p_meet(x, y):  # Pip's own two eyes
    return rbox(x + 0.42, y, 0.26, 0.6, 0.24) < 0 or rbox(x - 0.42, y, 0.26, 0.6, 0.24) < 0


def p_feed(x, y):  # a bitten cookie with its chips
    return cookie(1)(x * 1.02, y * 1.02) > 0.5


def p_wash(x, y):  # soap bubbles
    for cx, cy, r in ((-0.3, 0.25, 0.6), (0.52, -0.42, 0.4), (0.62, 0.55, 0.26)):
        if ring(x, y, cx, cy, r, 0.11) or math.hypot(x - cx + r * 0.42, y - cy + r * 0.42) < r * 0.2: return True
    return False


def p_tumble(x, y):  # going round: a circle arrow
    if arc(x, y, 0, 0, 0.66, 0.15, -1.0, 4.1): return True
    hx, hy = 0.66 * math.cos(-1.0), 0.66 * math.sin(-1.0)  # the head at the arc's start, pointing on round
    return poly(x, y, ((hx - 0.42, hy - 0.05), (hx + 0.3, hy - 0.2), (hx + 0.08, hy + 0.48))) < 0


def p_fake(x, y):  # one eye shut, one peeking: caught pretending
    if arc(x, y, -0.42, -0.12, 0.3, 0.1, 0.35, 2.8): return True
    if rbox(x - 0.42, y + 0.02, 0.24, 0.52, 0.22) < 0: return True
    return seg(x, y, -0.86, -0.78, -0.5, -0.78) < 0.08 or seg(x, y, -0.5, -0.78, -0.86, -0.42) < 0.08 or seg(x, y, -0.86, -0.42, -0.5, -0.42) < 0.08


def p_xo(x, y):
    if seg(x, y, -0.88, -0.42, -0.2, 0.42) < 0.14 or seg(x, y, -0.88, 0.42, -0.2, -0.42) < 0.14: return True
    return ring(x, y, 0.5, 0, 0.36, 0.13)


def p_rofl(x, y):  # laughing eyes "^ ^" and a tear
    for sx in (-0.45, 0.45):
        if seg(x, y, sx - 0.34, -0.2, sx, -0.6) < 0.13 or seg(x, y, sx, -0.6, sx + 0.34, -0.2) < 0.13: return True
    return drop((x - 0.78) / 0.24, (y - 0.3) / 0.36) or drop((x + 0.78) / 0.24, (y - 0.3) / 0.36) or arc(x, y, 0, 0.15, 0.42, 0.11, 0.3, 2.84)


def p_madeup(x, y):  # two hearts together
    return heart((x + 0.3) / 0.62, (y + 0.12) / 0.62) or heart((x - 0.42) / 0.46, (y - 0.3) / 0.46)


def calendar(x, y, text, h, w):
    for sx in (-0.42, 0.42):  # the rings over the top
        if seg(x, y, sx, -0.98, sx, -0.66) < 0.1: return True
        if abs(x - sx) < 0.2 and -0.8 < y < -0.5: return False
    if rbox(x, y - 0.1, 0.86, 0.78, 0.2) > 0: return False
    if abs(y + 0.34) < 0.055: return False  # the line under its top
    return not (y > -0.3 and digits(x, y, text, 0, 0.3, h, w))


def p_week(x, y): return calendar(x, y, "7", 0.62, 0.1)
def p_month(x, y): return calendar(x, y, "30", 0.58, 0.09)


def p_berserk(x, y): return anger(x * 1.02, y * 1.02)


def p_hiccup(x, y):  # a speech bubble, "!" cut out of it: the fright that cures
    inb = ell(x, y, 0, -0.1, 0.92, 0.72) < 1 or poly(x, y, ((-0.45, 0.4), (-0.7, 0.95), (0.0, 0.5))) < 0
    if not inb: return False
    return not (seg(x, y, 0, -0.52, 0, 0.0) < 0.12 or math.hypot(x, y - 0.24) < 0.12)


def p_steps(x, y):  # two footprints
    for cx, cy, a in ((-0.42, 0.3, -0.18), (0.42, -0.2, 0.18)):
        if ell(x, y, cx, cy, 0.27, 0.42, a) < 1: return True
        for k, (tx, ty, r) in enumerate(((-0.17, -0.6, 0.12), (0.05, -0.66, 0.11), (0.24, -0.56, 0.1))):
            c, s = math.cos(a), math.sin(a)
            if math.hypot(x - cx - (tx * c - ty * s), y - cy - (tx * s + ty * c)) < r: return True
    return False


def p_fed100(x, y):  # a full bowl, steam over it
    if abs(y - 0.02) < 0.08 and abs(x) < 0.95: return True
    Y = y - 0.02
    if Y > 0 and math.hypot(x / 0.88, Y / 0.78) < 1: return True
    for sx in (-0.4, 0.0, 0.4):
        for i in range(8):
            t0, t1 = i / 8, (i + 1) / 8
            ya, yb = -0.2 - 0.7 * t0, -0.2 - 0.7 * t1
            if seg(x, y, sx + 0.12 * math.sin(t0 * 6.28), ya, sx + 0.12 * math.sin(t1 * 6.28), yb) < 0.07: return True
    return False


def p_charged(x, y):  # a battery, a bolt in it
    if rbox(x - 0.9, y, 0.08, 0.22, 0.04) < 0: return True
    d = rbox(x + 0.06, y, 0.8, 0.5, 0.12)
    if not (-0.12 < d < 0): return bolt((x + 0.06) / 0.62, y / 0.48) and d < -0.18
    return True


def p_bday(x, y):  # a present: box, lid, the ribbon, a bow
    if abs(x) < 0.08 and -0.4 < y < 0.92: return False
    if abs(y + 0.18) < 0.06 and abs(x) < 0.9: return False
    if rbox(x, y + 0.27, 0.9, 0.2, 0.06) < 0 or rbox(x, y - 0.42, 0.76, 0.5, 0.06) < 0: return True
    return ell(x, y, -0.3, -0.66, 0.3, 0.17, -0.5) < 1 or ell(x, y, 0.3, -0.66, 0.3, 0.17, 0.5) < 1


def p_newyear(x, y): return fir(x * 1.02, y * 1.02 + 0.0) > 0.5 or (abs(x) < 0.12 and 0.9 < y < 1.0)


def p_foods(x, y):  # a fork and a knife
    if seg(x, y, -0.45, -0.25, -0.45, 0.95) < 0.09: return True
    if rbox(x + 0.45, y + 0.48, 0.28, 0.28, 0.18) < 0 and not (y < -0.42 and (abs(x + 0.55) < 0.04 or abs(x + 0.35) < 0.04)): return True
    if seg(x, y, 0.45, 0.1, 0.45, 0.95) < 0.09: return True
    return poly(x, y, ((0.32, 0.12), (0.32, -0.75), (0.48, -0.95), (0.6, -0.6), (0.58, 0.12))) < 0


def p_days100(x, y):  # "100" on a ribbon's medal
    if digits(x, y, "100", 0, -0.08, 0.72, 0.1, 0.12): return True
    return seg(x, y, -0.8, 0.62, 0.8, 0.62) < 0.07


def p_pipwon(x, y): return crown(x * 1.42, y * 1.42 + 0.05)


def p_youwon(x, y):  # a cup
    if y < 0.15 and y > -0.82 and abs(x) < 0.55 * (1 - max(0, (y + 0.1) / 0.3) ** 2) ** 0.5 + (0.0 if y > -0.1 else 0): return True
    if -0.82 <= y <= -0.1 and abs(x) < 0.55: return True
    if arc(x, y, -0.55, -0.48, 0.25, 0.08, 1.5, 4.7) or arc(x, y, 0.55, -0.48, 0.25, 0.08, -1.57, 1.6): return True
    if abs(x) < 0.1 and 0.1 < y < 0.6: return True
    return rbox(x, y - 0.72, 0.45, 0.13, 0.05) < 0


def p_rare(x, y):  # a cut gem
    q = ((-0.85, -0.3), (-0.45, -0.75), (0.45, -0.75), (0.85, -0.3), (0, 0.88))
    if poly(x, y, q) > 0: return False
    if abs(y + 0.3) < 0.045: return False  # the girdle
    for a, b in (((-0.25, -0.75), (-0.38, -0.3)), ((0.25, -0.75), (0.38, -0.3)), ((-0.38, -0.3), (0, 0.85)), ((0.38, -0.3), (0, 0.85))):
        if seg(x, y, *a, *b) < 0.04: return False
    return True


def p_pipday(x, y):  # a balloon on its string
    if balloon(x / 0.72, (y + 0.28) / 0.72): return True
    for i in range(8):
        t0, t1 = i / 8, (i + 1) / 8
        if seg(x, y, 0.1 * math.sin(t0 * 7), 0.42 + 0.55 * t0, 0.1 * math.sin(t1 * 7), 0.42 + 0.55 * t1) < 0.05: return True
    return False


def p_candles(x, y):  # a cake, three candles lit
    if rbox(x, y - 0.55, 0.9, 0.34, 0.12) < 0:
        return not (abs(y - 0.42) < 0.06 and abs(x) < 0.8)
    for sx in (-0.5, 0, 0.5):
        if abs(x - sx) < 0.09 and -0.3 < y < 0.22: return True
        Y = y + 0.52
        if Y > -0.28 and math.hypot(x - sx, max(0, Y)) < 0.14 and abs(x - sx) < 0.14 * (1 - max(0, -Y) / 0.3): return True
    return False


def p_moon(x, y):  # a crescent and a star
    if math.hypot(x + 0.12, y) < 0.8 and math.hypot(x + 0.5, y + 0.22) > 0.62: return True
    return star((x + 0.55) / 0.34, (y + 0.5) / 0.34)


def p_boop(x, y):  # his eyes, a finger on his nose
    if rbox(x + 0.6, y + 0.35, 0.24, 0.52, 0.22) < 0 or rbox(x - 0.6, y + 0.35, 0.24, 0.52, 0.22) < 0: return True
    if seg(x, y, 0, 0.16, 0, 1.2) < 0.17: return True
    return seg(x, y, -0.36, 0.42, -0.58, 0.54) < 0.075 or seg(x, y, 0.36, 0.42, 0.58, 0.54) < 0.075


def p_peek(x, y):  # peeping over an edge
    if rbox(x, y - 0.62, 0.95, 0.24, 0.12) < 0: return True
    return y < 0.16 and (rbox(x + 0.42, y + 0.02, 0.28, 0.6, 0.26) < 0 or rbox(x - 0.42, y + 0.02, 0.28, 0.6, 0.26) < 0)


def p_chase(x, y):  # a ball running off, its trail behind it
    if math.hypot(x - 0.45, y + 0.4) < 0.42: return True
    return any(seg(x, y, *a) < 0.09 for a in ((-0.2, 0.0, -0.62, 0.42), (0.12, 0.22, -0.42, 0.78), (-0.3, -0.42, -0.8, 0.06)))


def p_spiral(x, y):
    r, a, b = math.hypot(x, y), math.atan2(y, x), 0.4 / (2 * math.pi)
    return r < 0.95 and any(abs(r - b * (a + 2 * math.pi * k)) < 0.1 and a + 2 * math.pi * k > 0 for k in range(4))


def p_dry(x, y):  # wind: three gusts, two curling up at the end
    if seg(x, y, -0.9, -0.28, 0.2, -0.28) < 0.1 or arc(x, y, 0.2, -0.56, 0.28, 0.1, -2.7, 1.57): return True
    if seg(x, y, -0.6, 0.06, 0.6, 0.06) < 0.1: return True
    return seg(x, y, -0.9, 0.4, 0.3, 0.4) < 0.1 or arc(x, y, 0.3, 0.64, 0.24, 0.1, -1.57, 2.7)


def p_photo(x, y):  # a camera
    if rbox(x, y + 0.58, 0.36, 0.2, 0.1) < 0: return True
    if rbox(x, y - 0.12, 0.95, 0.62, 0.18) > 0: return False
    r = math.hypot(x, y - 0.12)
    return not (0.24 < r < 0.4 or math.hypot(x - 0.68, y + 0.26) < 0.09)


def p_dance(x, y):  # two notes under one beam
    if ell(x, y, -0.55, 0.62, 0.32, 0.24, -0.3) < 1 or ell(x, y, 0.5, 0.42, 0.32, 0.24, -0.3) < 1: return True
    if seg(x, y, -0.32, 0.55, -0.32, -0.6) < 0.09 or seg(x, y, 0.73, 0.35, 0.73, -0.8) < 0.09: return True
    return poly(x, y, ((-0.41, -0.72), (0.82, -0.94), (0.82, -0.6), (-0.41, -0.38))) < 0


def zed(x, y, cx, cy, s, w):
    return seg(x, y, cx - s, cy - s, cx + s, cy - s) < w or seg(x, y, cx + s, cy - s, cx - s, cy + s) < w or seg(x, y, cx - s, cy + s, cx + s, cy + s) < w


def p_lull(x, y): return zed(x, y, -0.32, 0.32, 0.45, 0.14) or zed(x, y, 0.58, -0.52, 0.26, 0.11)  # "Z z"


def p_itch(x, y):  # three scratches and the spot
    for sx, l in ((-0.55, 0.62), (0.0, 0.8), (0.55, 0.62)):
        v = (y + l) / (2 * l)
        if 0 < v < 1 and abs(x - sx - 0.25 * (0.5 - v)) < 0.17 * math.sin(math.pi * v) ** 0.6: return True
    return False


def p_coin(x, y):  # a coin, a star on it
    r = math.hypot(x, y)
    return 0.76 < r < 0.95 or star(x / 0.6, y / 0.6)


def p_maze(x, y):  # walls going in, a way through
    w = 0.095
    for a in ((-0.85, -0.85, 0.85, -0.85), (0.85, -0.85, 0.85, 0.85), (0.85, 0.85, -0.3, 0.85), (-0.85, 0.85, -0.85, -0.85),
              (-0.42, -0.42, 0.42, -0.42), (0.42, -0.42, 0.42, 0.42), (-0.42, -0.42, -0.42, 0.42), (-0.42, 0.42, 0.0, 0.42)):
        if seg(x, y, *a) < w: return True
    return math.hypot(x, y) < 0.15


def p_unplug(x, y):  # a plug, its cord hanging
    if rbox(x + 0.28, y + 0.7, 0.09, 0.25, 0.05) < 0 or rbox(x - 0.28, y + 0.7, 0.09, 0.25, 0.05) < 0: return True
    if abs(x) < 0.6 and -0.46 < y < -0.1: return True
    if y >= -0.1 and math.hypot(x / 0.6, (y + 0.1) / 0.5) < 1: return True
    return seg(x, y, 0, 0.35, 0, 0.95) < 0.1


def p_rhythm(x, y):  # a drum and its sticks
    if seg(x, y, -0.8, -0.9, -0.12, -0.42) < 0.085 or seg(x, y, 0.8, -0.9, 0.12, -0.42) < 0.085: return True
    e = ell(x, y, 0, -0.12, 0.82, 0.26)
    if e < 1: return e > 0.52 or False
    return abs(x) < 0.82 and -0.12 < y and (y < 0.62 or ell(x, y, 0, 0.62, 0.82, 0.28) < 1) and ell(x, y, 0, 0.02, 0.82, 0.26) > 1


def p_snake(x, y):  # an S with a head
    if math.hypot(x - 0.62, y + 0.7) < 0.085: return False  # its eye
    if seg(x, y, 0.5, -0.66, 0.7, -0.66) < 0.29: return True
    if seg(x, y, 0.5, -0.66, -0.35, -0.66) < 0.14 or arc(x, y, -0.35, -0.33, 0.33, 0.14, 1.57, 4.71): return True
    if seg(x, y, -0.35, 0.0, 0.4, 0.0) < 0.14 or arc(x, y, 0.4, 0.33, 0.33, 0.14, -1.57, 1.57): return True
    return seg(x, y, 0.4, 0.66, -0.75, 0.66) < 0.14


def p_flight(x, y):  # his eyes flying at the gap between two columns
    if 0.3 < x < 0.84 and 0.4 < abs(y) < 1: return True
    if 0.16 < x < 0.98 and 0.4 < abs(y) < 0.64: return True
    return rbox(x + 0.76, y, 0.17, 0.36, 0.16) < 0 or rbox(x + 0.28, y, 0.17, 0.36, 0.16) < 0


def p_memory(x, y):  # the four pads
    for c, s in ((1, 0), (0, 1), (-1, 0), (0, -1)):
        u, v = x * c + y * s, -x * s + y * c
        if poly(u, v, ((0.95, 0), (0.42, -0.42), (0.42, 0.42))) < 0: return True
    return math.hypot(x, y) < 0.17


def p_reaction(x, y):  # a stopwatch
    if rbox(x, y + 0.86, 0.22, 0.1, 0.04) < 0 or abs(x) < 0.09 and -0.8 < y < -0.6: return True
    if seg(x, y, 0.58, -0.62, 0.68, -0.52) < 0.1: return True
    if ring(x, y, 0, 0.17, 0.66, 0.12): return True
    return seg(x, y, 0, 0.17, 0.27, -0.13) < 0.1


def p_baths(x, y):  # a bath with foam
    if any(math.hypot(x - cx, y - cy) < r for cx, cy, r in ((-0.5, -0.26, 0.24), (-0.1, -0.42, 0.33), (0.33, -0.26, 0.24))) and y < -0.2: return True
    if rbox(x, y - 0.05, 0.97, 0.1, 0.08) < 0: return True
    if y > 0.32: return math.hypot(x / 0.84, (y - 0.1) / 0.6) < 1 or seg(x, y, -0.5, 0.65, -0.58, 0.9) < 0.09 or seg(x, y, 0.5, 0.65, 0.58, 0.9) < 0.09
    return math.hypot(x - 0.68, y + 0.72) < 0.13


def p_happy(x, y):  # six petals, one for each need
    r = math.hypot(x, y)
    if r < 0.2: return True
    if r < 0.3: return False
    return any(math.hypot(x - 0.6 * math.sin(k * math.pi / 3), y + 0.6 * math.cos(k * math.pi / 3)) < 0.29 for k in range(6))


def p_strokes(x, y):  # an open hand
    if rbox(x - 0.04, y - 0.42, 0.45, 0.46, 0.26) < 0: return True
    for x0, y0, x1, y1 in ((-0.3, 0.3, -0.36, -0.52), (-0.07, 0.2, -0.09, -0.8), (0.17, 0.2, 0.19, -0.74), (0.39, 0.3, 0.47, -0.46), (-0.3, 0.6, -0.76, 0.12)):
        if seg(x, y, x0, y0, x1, y1) < 0.105: return True
    return False


def p_trust(x, y):  # a shield, a heart in it
    if abs(x) > 0.8 or y < -0.85: return False
    if y > 0 and abs(x) > 0.8 * math.sqrt(max(0, 1 - (y / 0.98) ** 1.7)): return False
    return not heart(x / 0.46, (y + 0.1) / 0.46)


def p_halfyear(x, y): return calendar(x, y, "180", 0.5, 0.075)


def p_million(x, y):  # a flag on a mountain's top
    if seg(x, y, 0.08, -0.95, 0.08, -0.3) < 0.055 or poly(x, y, ((0.08, -0.98), (0.62, -0.76), (0.08, -0.54))) < 0: return True
    if poly(x, y, ((0.08, -0.38), (0.98, 0.85), (-0.98, 0.85), (-0.5, 0.12), (-0.3, 0.3))) > 0: return False
    return not (abs(y - 0.02 - 0.09 * math.sin(x * 16)) < 0.06)


def p_calendar(x, y):  # a calendar, a star for the day
    if y > -0.3 and star(x / 0.44, (y - 0.3) / 0.44): return False
    return calendar(x, y, "", 0.5, 0.1)


def p_silent(x, y):  # a loudspeaker, crossed out
    if poly(x, y, ((-0.92, -0.26), (-0.58, -0.26), (-0.12, -0.7), (-0.12, 0.7), (-0.58, 0.26), (-0.92, 0.26))) < 0: return True
    return seg(x, y, 0.25, -0.32, 0.85, 0.32) < 0.11 or seg(x, y, 0.25, 0.32, 0.85, -0.32) < 0.11


def p_overfed(x, y):  # a queasy face: eyes screwed up, a wavy mouth
    for s in (-1, 1):
        if seg(x, y, s * 0.75, -0.62, s * 0.3, -0.36) < 0.11 or seg(x, y, s * 0.3, -0.36, s * 0.75, -0.1) < 0.11: return True
    return abs(x) < 0.76 and abs(y - 0.52 - 0.13 * math.sin(x * 8.3)) < 0.12


def p_scrubbed(x, y):  # a sparkle and two small ones: cleaner than clean
    for cx, cy, r in ((-0.15, 0.12, 0.8), (0.66, -0.62, 0.34), (0.68, 0.66, 0.26)):
        u, v = abs(x - cx) / r, abs(y - cy) / r
        if u < 1 and v < 1 and math.sqrt(u) + math.sqrt(v) < 1.06: return True
    return False


def p_sixes(x, y):  # a die, six up
    if rbox(x, y, 0.85, 0.85, 0.24) > 0: return False
    return not any(math.hypot(x - cx, y - cy) < 0.16 for cx in (-0.38, 0.38) for cy in (-0.5, 0, 0.5))


def p_night(x, y):  # three o'clock
    if ring(x, y, 0, 0, 0.82, 0.12): return True
    return seg(x, y, 0, 0, 0, -0.52) < 0.1 or seg(x, y, 0, 0, 0.4, 0) < 0.1


def p_friday(x, y):  # a black cat's head
    if any(rbox(x - sx, y - 0.12, 0.1, 0.19, 0.1) < 0 for sx in (-0.36, 0.36)): return False
    if poly(x, y, ((-0.1, 0.42), (0.1, 0.42), (0, 0.54))) < 0: return False
    if ell(x, y, 0, 0.2, 0.86, 0.68) < 1: return True
    return poly(x, y, ((-0.84, -0.92), (-0.12, -0.42), (-0.8, 0.1))) < 0 or poly(x, y, ((0.84, -0.92), (0.8, 0.1), (0.12, -0.42))) < 0


def p_secret(x, y):  # "?"
    if arc(x, y, 0, -0.3, 0.38, 0.14, 3.3, 0.75): return True
    if seg(x, y, 0.27, -0.03, 0, 0.18) < 0.14 or seg(x, y, 0, 0.18, 0, 0.32) < 0.14: return True
    return math.hypot(x, y - 0.72) < 0.15


def p_lock(x, y):  # the padlock on a locked one
    if arc(x, y, 0, -0.3, 0.4, 0.14, 3.14, 6.28) or (abs(abs(x) - 0.4) < 0.14 and -0.32 < y < 0.0): return True
    return rbox(x, y - 0.42, 0.72, 0.5, 0.14) < 0 and not (math.hypot(x, y - 0.32) < 0.12 or (abs(x) < 0.05 and 0.32 < y < 0.6))


# Ретро's own pixels where a shape sampled on its cells would be mush: drawn by hand, up to 13 x 13 (centred in the tile)
RETRO = {
    "WASH1": ["......###...", ".....#...#..", ".....#.#.#..", "..##.#...#..", ".#..#.###...", "#.#..#......",
        "#....#..##..", "#....#.#..#.", ".#..#..#..#.", "..##....##.."],                            # bubbles
    "FAKE": ["###..........", "..#..........", ".#.......##..", "###.....####.", "........####.", "........####.",
        "#...#...####.", ".###....####.", "........####.", ".........##.."],                         # a wink
    "ROFL": ["..#.......#..", ".#.#.....#.#.", "#...#...#...#", "#...........#", "##.........##", "##.#######.##",
        "...#######...", "...#######...", "....#####...."],                                           # laughing to tears
    "MADEUP": [".##.##.......", "#######......", "#######......", ".#####..##.##", "..###..######", "...#...######",
        "........####.", ".........##.."],                                                            # two hearts
    "STEPS": [".......#.#.#.", "........###..", ".......#####.", ".......#####.", ".......#####.", ".#.#.#..###..",
         "..###........", ".#####.......", ".#####.......", ".#####.......", "..###........"],           # footprints
    "MONTH": ["..#.....#..", "###########", "###########", "#.........#", "#.###.###.#", "#...#.#.#.#", "#.###.#.#.#",
         "#...#.#.#.#", "#.###.###.#", "#.........#", "###########"],                                 # a calendar, 30
    "WEEK": ["..#.....#..", "###########", "###########", "#.........#", "#..#####..#", "#......#..#", "#.....#...#",
        "#....#....#", "#....#....#", "#.........#", "###########"],                                  # a calendar, 7
    "CHARGED": ["##########...", "#........#...", "#....##..###.", "#...##...###.", "#..######.##.", "#.....##..##.",
         "#....##..###.", "#...#....#...", "##########..."],                                         # a battery, a bolt
    "DAYS100": [".#..###.###", "##..#.#.#.#", ".#..#.#.#.#", ".#..#.#.#.#", "###.###.###", "...........", "###########"],  # 100
    "RARE": ["..#######..", ".##.###.##.", "###########", ".#########.", "..#######..", "...#####...", "....###....",
         ".....#....."],                                                                              # a gem
    "CANDLES": ["..#...#...#..", "..#...#...#..", ".............", "..#...#...#..", "..#...#...#..", ".###########.",
         ".###########.", ".............", ".###########.", ".###########.", "#############"],          # a cake, candles lit
    "BOOP": ["###.......###", "###.......###", "###.......###", "###.......###", "###...#...###", ".....###.....", "..#..###..#..",
             ".#...###...#.", ".....###.....", ".....###....."],                                     # the nose touched
    "PEEK": [".###...###.", "#####.#####", "#####.#####", "#####.#####", "#####.#####", "...........", "###########", "###########",
             "###########"],                                                                         # over an edge
    "CHASE": [".......###..", "......#####.", "..#...#####.", ".#....#####.", "#..#...###..", "..#.........", ".#..#.......", "...#........",
              "..#........."],                                                                       # a ball running off
    "SPIRAL": ["..#######..", ".#.......#.", "#..#####..#", "#.#.....#.#", "#.#.###.#.#", "#.#.#...#.#", "#.#..###..#", "#..#.....#.",
               ".#..#####..", "..#........", "...######.."],                                         # round and in
    "DRY": [".....###....", "........#...", "########....", "............", "..##########", "............", "#########...", ".........#..",
            "......###..."],                                                                        # gusts of wind
    "PHOTO": ["....###....", "###########", "#######.###", "###.....###", "###.###.###", "###.###.###", "###.###.###", "###.....###",
              "###########"],                                                                        # a camera
    "DANCE": ["....########", "....########", "....#......#", "....#......#", "....#......#", "....#......#", "....#....###", ".####...####",
              "#####....##.", "####........", ".##........."],                                       # two notes
    "LULL": [".......####", ".........#.", "........#..", "######.####", "....##.....", "...##......", "..##.......", ".##........", "######....."],
    "ITCH": ["..#...#...#", ".##..##..##", ".##..##..##", ".##..##..##", ".#...#...#.", "##..##..##.", "##..##..##.", "##..##..##.", "#...#...#.."],
    "COIN": ["...#####...", ".##.....##.", ".#...#...#.", "#....#....#", "#.#######.#", "#..#####..#", "#...###...#", "#..##.##..#",
             ".#.......#.", ".##.....##.", "...#####..."],                                           # a coin, a star on it
    "MAZE": ["###########", "#.........#", "#.#######.#", "#.#.....#.#", "#.#.###.#.#", "#.#.#.#.#.#", "#.#...#.#.#", "#.#####.#.#",
             "#.......#.#", "#########.#"],                                                          # walls, a way in
    "UNPLUG": ["..#...#..", "..#...#..", "..#...#..", "#########", "#########", "#########", ".#######.", "..#####..", "....#....", "....#....",
               "....#...."],
    "RHYTHM": ["#.........#", ".#.......#.", "..#.....#..", ".#########.", "#.........#", ".#########.", "#.#.#.#.#.#", "##.#.#.#.##",
               "#.#.#.#.#.#", ".#########."],                                                        # a drum
    "SNAKE": ["......#####", ".######.###", "##....#####", "#..........", "##.........", ".#########.", ".........##", "..........#",
              ".........##", "##########."],
    "FLIGHT": [".......####.", ".......####.", "......######", "............", "##.##.......", "##.##.......", "##.##.......", "............",
               "......######", ".......####.", ".......####."],
    "MEMORY": [".....#.....", "....###....", "...#####...", "..#.....#..", ".##.....##.", "###..#..###", ".##.....##.", "..#.....#..",
               "...#####...", "....###....", ".....#....."],
    "REACTION": ["....###....", ".....#.....", "...#####.#.", "..#.....#..", ".#.....#.#.", ".#....#..#.", ".#...#...#.", ".#.......#.",
                 "..#.....#..", "...#####..."],
    "BATHS": ["...##....#..", ".#####......", ".#######.#..", "............", "############", "............", ".##########.", ".##########.",
              "..########..", "...######...", "..#......#.."],
    "HAPPY": ["....###....", "....###....", ".##.###.##.", "###.....###", "###..#..###", "....###....", "###..#..###", "###.....###",
              ".##.###.##.", "....###....", "....###...."],
    "STROKES": ["....#.#.....", "..#.#.#.#...", "..#.#.#.#...", "..#.#.#.#...", "..#.#.#.#...", "..#######...", "#.#######...", "#########...",
                ".########...", "..#######...", "...#####...."],
    "TRUST": ["###########", "###########", "##..#.#..##", "##.......##", "##.......##", "###.....###", ".###...###.", ".####.####.",
              "..#######..", "...#####...", ".....#....."],
    "HALFYEAR": ["..#.....#..", "###########", "###########", "#.........#", "##.###.####", "##.#.#.#.##", "##.###.#.##", "##.#.#.#.##", "##.###.####",
                 "#.........#", "###########"],
    "MILLION": [".....###...", ".....####..", ".....#.....", ".....#.....", "....###....", "...#.#.#...", ".#..#.#.#..", "###########",
                "###########"],
    "CALENDAR": ["..#.....#..", "###########", "###########", "#.........#", "#....#....#", "#..#####..#", "#...###...#", "#..##.##..#",
                 "#.........#", "###########"],
    "SILENT": ["....#......", "...##......", "..###.#...#", "#####..#.#.", "#####...#..", "#####..#.#.", "..###.#...#", "...##......", "....#......"],
    "OVERFED": ["##.......##", "..##...##..", "....#.#....", "..##...##..", "##.......##", "...........", ".##...##...", "#..#.#..#.#",
                "....#....#."],
    "SCRUBBED": ["....#....#.", "....#...###", "....#....#.", "...###.....", ".#######...", "...###.....", "....#....#.", "....#...###", "....#....#."],
    "SIXES": [".#########.", "###########", "##..###..##", "##..###..##", "###########", "##..###..##", "##..###..##", "###########",
              "##..###..##", "##..###..##", "###########", ".#########."],
    "NIGHT": ["...#####...", ".##.....##.", ".#...#...#.", "#....#....#", "#....#....#", "#....####.#", "#.........#", "#.........#",
              ".#.......#.", ".##.....##.", "...#####..."],
    "FRIDAY": ["#.........#", "##.......##", "###.....###", "###########", "###########", "##..###..##", "##..###..##", "###########",
               "#####.#####", ".#########.", "...#####..."],
}


def retro_cells(k):  # k: a picture's number;  # its hand-drawn cells on the GRID tile, or None
    if k >= N or NAMES[k] not in RETRO: return None
    rows = RETRO[NAMES[k]]
    c = np.zeros((GRID, GRID), np.float32)
    h, w = len(rows), max(len(r) for r in rows)
    y0, x0 = (GRID - h) // 2, (GRID - w + 1) // 2
    for j, r in enumerate(rows):
        for i, ch in enumerate(r):
            if ch == "#": c[y0 + j, x0 + i] = 1
    return c


# in ach.h's order (read from it), then the secret's "?" and the lock
NAMES = re.findall(r"\bACH_([A-Z0-9]+)(?=,)", re.search(r"enum \{(.*?)ACH_N\b", open(os.path.join(ROOT, "ui", "ach.h"), encoding="utf-8").read(), re.S)[1])
PICS = [globals()["p_" + {"FEED1": "feed", "WASH1": "wash", "DAYS100": "days100"}.get(n, n.lower())] for n in NAMES] + [p_secret, p_lock]
N = len(NAMES)
SECRET, LOCKED = N, N + 1


# ---------------- sampling ----------------
def fine(f, box):  # the picture over the fine grid, its -1..1 square drawn into box (x0, y0, x1, y1 of 0..1)
    x0, y0, x1, y1 = box
    u = (np.arange(FINE) + 0.5) / FINE
    X = (u - x0) / (x1 - x0) * 2 - 1
    Y = (u - y0) / (y1 - y0) * 2 - 1
    out = np.zeros((FINE, FINE), np.float32)
    for j, yy in enumerate(Y):
        if not -1.05 < yy < 1.05: continue
        for i, xx in enumerate(X):
            if -1.05 < xx < 1.05: out[j, i] = 1.0 if float(f(xx, yy)) >= 0.5 else 0.0
    return out


def grid(n):  # a worker starts without the command line's --draft
    global FINE
    FINE = n


def fine_job(j): return fine(PICS[j[0]], j[1])


def down(a, n):  # area average onto n x n
    return np.asarray(Image.fromarray((a * 255).astype(np.uint8)).resize((n, n), Image.BOX), np.float32) / 255


def blur(a, r):
    k = np.exp(-0.5 * (np.arange(-3 * r, 3 * r + 1) / r) ** 2)
    k /= k.sum()
    a = np.apply_along_axis(lambda v: np.convolve(v, k, "same"), 0, a)
    return np.apply_along_axis(lambda v: np.convolve(v, k, "same"), 1, a)


def disc_plate():
    u = (np.arange(FINE) + 0.5) / FINE * 2 - 1
    X, Y = np.meshgrid(u, u)
    r = np.hypot(X, Y)
    return ((r < 0.97) & ~((r > 0.82) & (r < 0.87))).astype(np.float32)


def rosette_plate():
    u = (np.arange(FINE) + 0.5) / FINE * 2 - 1
    X, Y = np.meshgrid(u, u)
    r, a = np.hypot(X, Y), np.arctan2(Y, X)
    edge = 0.86 + 0.1 * np.cos(a * 10) ** 2  # ten round scallops
    return (r < edge).astype(np.float32)


def tile_plate():  # cells: a tile, its corners cut
    p = np.ones((GRID, GRID), np.float32)
    for j in range(GRID):
        for i in range(GRID):
            e = min(i, j, GRID - 1 - i, GRID - 1 - j)
            c = min(i, GRID - 1 - i) + min(j, GRID - 1 - j)
            if c < 2: p[j, i] = 0  # the corners cut
    return p


def cells_up(c, n):  # GRID cells to n px, hard edges
    k = n // GRID
    return np.kron(c, np.ones((k, k), np.float32))


def make():
    """{theme: [(size, plate mask, [a mask a picture])...]}"""
    sets = {}
    plate0, plate2 = disc_plate(), rosette_plate()
    boxes = {0: (0.21, 0.21, 0.79, 0.79), 1: (2 / GRID, 2 / GRID, 13 / GRID, 13 / GRID), 2: (0.24, 0.24, 0.76, 0.76)}
    jobs = [(k, boxes[t] if k != LOCKED else (0.12, 0.08, 0.88, 0.92)) for t in (0, 1, 2) for k in range(len(PICS))]
    with ProcessPoolExecutor(max(1, (os.cpu_count() or 2) - 2), initializer=grid, initargs=(FINE,)) as pool:  # each a grid sampled point by point: a core each
        done = list(pool.map(fine_job, jobs, chunksize=4))
    pics = {t: done[t * len(PICS):(t + 1) * len(PICS)] for t in (0, 1, 2)}
    for t in (0, 1, 2):
        sets[t] = []
        for n in SIZES[t]:
            if t == 1:
                plate = cells_up(tile_plate(), n)
                ms = [cells_up(retro_cells(k) if retro_cells(k) is not None else (down(p, GRID) > 0.42).astype(np.float32), n) for k, p in enumerate(pics[t])]
            elif t == 0:
                plate = down(plate0, n)
                ms = [down(p, n) for p in pics[t]]
            else:
                plate = down(plate2, n)
                ms = []
                for p in pics[t]:  # rounded: blurred and cut a little outside the line, so strokes grow fat and corners soft
                    b = blur(p, FINE * 0.018)
                    ms.append(down(np.clip((b - 0.36) / 0.12, 0, 1), n))
            sets[t].append((n, plate, ms))
        lk = pics[t][LOCKED]  # the padlock small, for a locked one's corner
        sets[t].append((LOCK, None, [np.kron((down(lk, 9) > 0.42).astype(np.float32), np.ones((2, 2), np.float32)) if t == 1 else down(lk, LOCK)]))
    return sets


def sheet(sets, path):
    inks = {0: (0xFF5A1F, 0x000000, 0x000000), 1: (0xE6D8C3, 0x3A1F1B, 0x3A1F1B), 2: (0xE82088, 0xFFE0F0, 0x200818)}
    rows = []
    for t in (0, 1, 2):
        for n, plate, ms in sets[t]:
            if plate is None: continue
            plate_c, pic_c, bg = [np.array([(c >> 16) & 255, (c >> 8) & 255, c & 255], np.float32) for c in inks[t]]
            per = 19
            row = Image.new("RGB", (per * (n + 6), (len(ms) + per - 1) // per * (n + 6)), tuple(int(v) for v in bg))
            for k, m in enumerate(ms):
                a = plate[..., None] if k != LOCKED else np.zeros((n, n, 1), np.float32)
                img = bg * (1 - a) + plate_c * a
                b = m[..., None]
                img = img * (1 - b) + (pic_c if k != LOCKED else np.array([128, 128, 128], np.float32)) * b
                row.paste(Image.fromarray(img.astype(np.uint8)), (3 + k % per * (n + 6), 3 + k // per * (n + 6)))
            rows.append(row)
    w = max(r.width for r in rows)
    out = Image.new("RGB", (w, sum(r.height for r in rows)))
    y = 0
    for r in rows: out.paste(r, (0, y)), (y := y + r.height)
    out.save(path)


def c_array(name, m):
    v = (np.clip(m, 0, 1) * 255 + 0.5).astype(np.uint8).ravel().tolist()
    return [f"static const uint8_t {name}[{len(v)}] = {{"] + ["    " + ",".join(map(str, v[i:i + 48])) + "," for i in range(0, len(v), 48)] + ["};"]


def main():
    sets = make()
    if "--sheet" in sys.argv:
        sheet(sets, sys.argv[sys.argv.index("--sheet") + 1])
    if DRAFT: return
    out = ["/* Made by tools/badges.py: the achievements' icons (ach_ui.c), A8 masks a theme and a size: a plate and the",
           "   pictures (ach.h's order, then the secret's \"?\" and the padlock). Do not edit. */",
           '#include "ach_ui.h"', ""]
    table, locks, total = [], [], 0
    for t in (0, 1, 2):
        for z, (n, plate, ms) in enumerate(sets[t]):
            hdr = f"{{.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_A8, .w = {n}, .h = {n}, .stride = {n}}}"
            img = lambda v: f"{{.header = {hdr}, .data_size = {n * n}, .data = {v}}}"
            if plate is None:
                out += c_array(f"lock_{t}", ms[0])
                total += n * n
                locks.append(f"    [{t}] = {img(f'lock_{t}')},")
                continue
            out += c_array(f"plate_{t}_{z}", plate)
            total += n * n
            for k, m in enumerate(ms):
                out += c_array(f"pic_{t}_{z}_{k}", m)
                total += n * n
            table.append(f"    [{t}][{z}] = {{.plate = {img(f'plate_{t}_{z}')}, .pic = {{" +
                         ", ".join(img(f"pic_{t}_{z}_{k}") for k in range(len(ms))) + "}},")
    out += ["", "const badge_set_t badge_art[3][2] = {", *table, "};", "", "const lv_image_dsc_t badge_lock[3] = {", *locks, "};", ""]
    with open(os.path.join(ROOT, "ui", "badge_art.c"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(out))
    print(f"ui/badge_art.c: {len(PICS)} pictures x 3 themes x 2 sizes, {total} bytes")


if __name__ == "__main__":
    main()
