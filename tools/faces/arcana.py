#!/usr/bin/env python3
"""arcana.py - draws the great techniques of Clarevoyance: Solstice (make arcana).

When somebody casts a great spell the cloth steps aside, and for two seconds the
game becomes a drawing: flat colours, one hard shadow, ink lines, hair that rises.
Each technique is two drawings, as in the animation of the eighties: the gesture
held (a), then let go (b). All that moves around them (the sign of who it is, the
lines, the light) is FS_ARCANA in src/stage/shaders.h.

The heads are those of faces.py, inked instead of sewn; the bodies, the arms and
above all the hands are here. No picture generator: everything is a curve.

  arcana.py [name ...]         paint art/solstice/arc_<name>_{a,b}.png (default: all)
  arcana.py --look OUT name..  both drawings of each, on a dark ground, to look at
"""
import math, os, random, re, shutil, subprocess, sys, tempfile, time
from PIL import Image
import faces as F
from faces import bez, P, B, fill, line, ell, turn, brush, mix, lerp, new, across, outline, skull, WOMAN, MAN, E, INK, CHROME, ROOT

CW, CH = 1200, 860                   # the drawing; the game shows it as high as the screen
OUT = .80                            # and the picture kept
LINE = '#160a24'                     # the ink

# ------------------------------------------------------------------ ink instead of silk
def flat(f):
    """faces.py draws its heads with this: no blur, so that every shadow has an edge"""
    def g(*a, **k):
        keep = F.soft; F.soft = lambda r: ''
        try: return f(*a, **k)
        finally: F.soft = keep
    return g
def cel(d, c, shade='', sc=None, light='', lc=None, lw=3.6):
    """a flat shape, its shadow and its light cut out of it, and the ink round it"""
    u = new(); sc = sc or mix(c, '#1a1040', .42); lc = lc or mix(c, '#ffffff', .45)
    return f'<clipPath id="{u}"><path d="{d}"/></clipPath>' + fill(d, c) + f'<g clip-path="url(#{u})">' + (fill(shade, sc) if shade else '') + (fill(light, lc) if light else '') + '</g>' + line(d, LINE, lw)
def lock(p, w, pal, kind='spike', side=1, lw=3.2, shine=(.30, .44)):
    """one lock of hair: base, a shadow along one side, a band of light that follows the head"""
    q = bez(p, 16); sh = F.SHAPE[kind]; N = across(q, lambda t: w / 2 * sh(t)); dk, md, lt, hi = pal; n = len(N) - 1
    half = P([(x + side * a, y + side * b) for x, y, a, b in N] + [(x + side * a * .10, y + side * b * .10) for x, y, a, b in N][::-1]); d = outline(N)
    i, j = int(shine[0] * n), int(shine[1] * n); m = N[i:j + 1]; k = len(m) - 1
    band = P([(x - side * a * .82, y - side * b * .82) for x, y, a, b in m] + [(x + side * a * (.25 - .5 * abs(2 * z / max(1, k) - 1)), y + side * b * (.25 - .5 * abs(2 * z / max(1, k) - 1))) for z, (x, y, a, b) in enumerate(m)][::-1]) if k > 1 else ''
    return line(d, LINE, lw * 1.7) + fill(d, md) + fill(half, dk) + (fill(band, hi if w > 20 else lt) if band else '')
def locks(A, C, n, w, pal, r, **k): return ''.join(lock(lerp(A, C, i / max(1, n - 1)), w * r.uniform(.8, 1.2), pal, side=r.choice((-1, 1, 1)), **k) for i in range(n))
def put(o, x, y, s=1, a=0, flip=False): return f'<g transform="translate({x:.1f} {y:.1f}) rotate({a}) scale({-s if flip else s} {s})">{o}</g>'

# ------------------------------------------------------------------ hands
def finger(x, y, a, L, w, skin, sk2, bend=0, nail=None, side=1):
    """three bones from the knuckle (x,y); a: its direction in degrees, 0 is up; bend: degrees at each joint; L 0: folded away"""
    pts = [(x, y)]; t = a
    for k, part in enumerate((.42, .32, .26)): t += bend * (.6 if k == 0 else 1); r = math.radians(t); x += math.sin(r) * L * part; y -= math.cos(r) * L * part; pts.append((x, y))
    q = []
    for i in range(3):                      # rounded at the joints
        p0, p1, p2, p3 = pts[max(0, i - 1)], pts[i], pts[i + 1], pts[min(3, i + 2)]
        for z in range(7):
            if i and not z: continue
            u = z / 6; q.append(tuple(.5 * (2 * p1[c] + (p2[c] - p0[c]) * u + (2 * p0[c] - 5 * p1[c] + 4 * p2[c] - p3[c]) * u * u + (3 * p1[c] - p0[c] - 3 * p2[c] + p3[c]) * u ** 3) for c in (0, 1)))
    N = across(q, lambda t: w / 2 * (1 - .34 * t) * (1 + .07 * math.cos(t * 3 * 2 * math.pi)) * (1 if t < .86 else math.sqrt(max(0, 1 - ((t - .86) / .141) ** 2))))
    d = outline(N); half = P([(X + side * p, Y + side * b) for X, Y, p, b in N] + [(X + side * p * .30, Y + side * b * .30) for X, Y, p, b in N][::-1]); o = line(d, LINE, 6.4) + fill(d, skin) + fill(half, sk2)
    if nail: X, Y = q[-3]; o += put(ell(0, 0, w * .20, w * .30, nail) + line(f'M{-w*.2:.1f},{w*.12:.1f} A{w*.2:.1f},{w*.3:.1f} 0 0,1 {w*.2:.1f},{w*.12:.1f}', LINE, 1.6), X, Y, 1, t)
    return o
def hand(skin, sk2, f, thumb, nail=None, palm=True, w=1.0, cup=0):
    """wrist at 0,0, fingers up, thumb to the left. f: four (direction, length, bend); thumb: (direction, length, bend).
    palm: the inside is towards us, with its lines; else the back, with its nails"""
    X = (-30, -10, 11, 30); Y = (-84, -90, -87, -76); W_ = (22, 23, 22, 18.5); o = ''
    for i in (3, 0, 2, 1) if palm else (0, 3, 1, 2): a, L, b = f[i]; o += finger(X[i] * w, Y[i] + 8, a, L, W_[i], skin, sk2, b, None if palm else nail) if L > 0 else ''
    d = B([(-24, 14), (-30, -8), (-46 * w, -34), (-43 * w, -76), (-42 * w, -92), (-20, -98), (-6, -97), (14, -99), (38 * w, -92), (41 * w, -74), (43 * w, -44), (32, -12), (25, 14)], True)
    sh = B([(4, 20), (16, -20), (30, -46), (20, -104), (60, -110), (70, 0), (30, 30), (4, 20)], True); o += cel(d, skin, sh, sk2, lw=3.4)
    for i in range(4): a, L, b = f[i]; r = math.radians(a); o += line(f'M{X[i]*w-9:.0f},{Y[i]+2} q9,-7 18,0', skin, 9) if L > 0 else line(f'M{X[i]*w-10:.0f},{Y[i]+4} q10,-9 20,0', LINE, 3)   # the skin goes on from the palm to each finger
    if palm: o += brush([(-26, -20), (-6, -30), (0, -52), (-20, -76)], 4, sk2, .5) + brush([(-34, -66), (-14, -56), (8, -54), (24, -60)], 3, sk2, .4) + brush([(-22, -80), (-2, -68), (18, -70), (34, -82)], 3, sk2, .5)
    else: o += ''.join(brush([(X[i] * w * .55, -44), (X[i] * w * .7, -56), (X[i] * w * .85, -66), (X[i] * w, -78)], 3, sk2, .5) for i in range(4))
    o += fill('M-21,4 L-21,20 H8 L6,4Z', skin) + fill('M6,4 L8,20 H22 L22,4Z', sk2)      # and from the arm to the hand
    a, L, b = thumb
    if L > 0: o += finger(-30 * w, -30, a, L, 25, skin, sk2, b, None if palm else nail, side=1) + fill(P(bez([(-26, -8), (-44, -20), (-44, -34), (-34, -44), (-20, -44), (-10, -34), (-14, -10)])), skin)
    return o
OPEN = dict(f=[(-17, 86, 1), (-5, 97, 0), (7, 90, 0), (21, 70, -1)], thumb=(-58, 74, 14))
WIDE = dict(f=[(-26, 88, -3), (-8, 100, -1), (10, 94, 2), (30, 74, 4)], thumb=(-72, 80, 10))
TWO = dict(f=[(-3, 92, 0), (3, 100, 0), (0, 0, 0), (0, 0, 0)], thumb=(14, 56, 34))                    # two fingers up, the others folded
ONE = dict(f=[(-2, 96, 0), (0, 0, 0), (0, 0, 0), (0, 0, 0)], thumb=(22, 56, 34))
CLAW = dict(f=[(-30, 82, 15), (-12, 92, 10), (8, 88, -8), (32, 70, -16)], thumb=(-80, 72, 26))
def fist(skin, sk2, cuff=''):
    """closed on something: a hilt, or nothing"""
    o = ''
    for i, (x, y) in enumerate(((-34, -66), (-13, -72), (9, -70), (30, -62))): d = f'M{x-11},{y+4} C{x-12},{y-14} {x+12},{y-14} {x+12},{y+4} L{x+11},{y+40} C{x+8},{y+52} {x-8},{y+52} {x-10},{y+40}Z'; o += cel(d, skin, f'M{x+2},{y-20} H{x+20} V{y+60} H{x+4}Z', sk2, lw=3.4)
    return cel(B([(-26, 14), (-40, -10), (-48, -40), (-44, -62), (-20, -74), (24, -74), (42, -56), (44, -34), (38, -10), (26, 14), (26, 14), (-26, 14), (-26, 14)], True), skin, 'M10,30 L26,-80 H70 V30Z', sk2) + o + cel(B([(-44, -44), (-40, -20), (-14, -14), (8, -20), (22, -22), (26, -36), (14, -40), (-6, -40), (-26, -52), (-44, -44)], True), skin, 'M-40,-26 L20,-16 L20,0 L-50,0Z', sk2, lw=3.4)
def limb(p, w0, w1, c, sc=None, side=1, lw=3.6, folds=()):
    """a sleeve or an arm along a curve"""
    q = bez(p, 20); N = across(q, lambda t: (w0 + (w1 - w0) * t) / 2 * (math.sqrt(max(.02, 1 - ((.14 - t) / .14) ** 2)) if t < .14 else 1)); half = P([(x + side * a, y + side * b) for x, y, a, b in N] + [(x + side * a * .25, y + side * b * .25) for x, y, a, b in N][::-1]); o = cel(outline(N), c, half, sc, lw=lw)
    for t, k in folds: i = int(t * (len(N) - 1)); x, y, a, b = N[i]; X, Y, A_, B_ = N[min(len(N) - 1, i + 5)]; o += brush([(x + k * a, y + k * b), (x + k * a * .4, y + k * b * .4), (X + k * A_ * .1, Y + k * B_ * .1), (X - k * A_ * .3, Y - k * B_ * .3)], 7, sc or mix(c, '#1a1040', .42), .3)
    return o

# ------------------------------------------------------------------ the people
def cuff(x, y, w, a, c='#eef4ff', c2='#a9b8ea', h=46): return put(cel(f'M{-w/2},{-h*.4} C{-w*.2},{-h*.62} {w*.2},{-h*.62} {w/2},{-h*.4} L{w*.54},{h*.5} C{w*.2},{h*.7} {-w*.2},{h*.7} {-w*.54},{h*.5}Z', c, f'M{w*.12},{-h} H{w} V{h} H{w*.12}Z', c2), x, y, 1, a)

@flat
def face(m, e): return F.head(m, dict(E[e]) if isinstance(e, str) else e, False)
CLARE = dict(WOMAN, skin='#ffe3cc', sk2='#f0b698', sk3='#d98a78', blush='#ff9a86', lash='#2a0f1e', iris=('#1f2a78', '#3f74d8', '#9fe0ff'), brow='#8a2a14', lip='#d8585e', lipi='#7e2430', undero=.75, near=[(206, 240), (204, 320), (222, 374), (290, 440)])
RED = ('#9c2212', '#e8481e', '#ff7a34', '#ffd08a'); RED2 = ('#5a1018', '#a4281a', '#c23e1c', '#e8763a')
DESIRIS = dict(WOMAN, face=skull(0, 6, 0), skin='#fbeef4', sk2='#cdb6e2', sk3='#b49ad2', blush='#f4a8c0', white='#fbfcff', ew=33, eh=22, ir=17, nx=263, fx=356, slant=8, lash='#1e1444', lw=8, wing=.55, iris=('#23418e', '#35a5cf', '#c8fbff'), bu=17, bw=5, brow='#7a78b4', mx=320, my=401, mw=16, lip='#b83a68', lipi='#6d1c46', lipo=.9, undero=.7, under='M196,150 H404 V214 C330,200 270,240 232,320 L196,350Z', marks=ell(286, 384, 1.8, 1.8, '#6d4a86'))
ICE = ('#7f93e0', '#cfe0ff', '#eef6ff', '#ffffff'); ICE2 = ('#3c4aa0', '#7c94dc', '#a8c0f4', '#dcecff')

def up(cx, cy, spread, high, n, w, pal, r, base=60, lean=0, curl=60, **k):
    """hair that rises, as if the ground were blowing: every lock leaves the skull its own way, then turns towards the sky"""
    o = ''; order = sorted(range(n), key=lambda i: -abs(i - (n - 1) / 2) + r.uniform(-1.5, 1.5))
    for i in order:
        t = (i + .5) / n * 2 - 1; a = t * spread; sx, sy = math.sin(a), -math.cos(a); x, y = cx + sx * base, cy + sy * base * 1.05; L = high * r.uniform(.72, 1.10); s = r.choice((-1, 1)); c = curl * r.uniform(.5, 1.1) * s; out = L * (.34 + .16 * abs(t))
        o += lock([(x, y), (x + sx * L * .30 + lean * L * .1, y + sy * L * .22 - L * .04), (x + sx * out * 1.25 + c + lean * L * .4, y - L * .46), (x + sx * out + lean * L * .8 - c * .5, y - L * (.96 - .22 * abs(t)))], w * r.uniform(.75, 1.25), pal, side=s, **k)
    return o
def cap(pal): return cel('M196,300 C178,190 214,112 306,108 C400,108 432,190 412,300 L396,300 C404,240 392,196 352,168 C300,176 236,220 222,306Z', pal[1], 'M196,300 C178,190 214,130 270,116 C230,160 214,220 214,306Z', pal[0], 'M250,132 C300,112 350,116 384,146 C350,132 300,134 262,152Z', pal[2])   # what the locks grow from

def desiris_head(e, r, wind=1):
    """in the axes of faces.py (the face looks right)"""
    h = face(DESIRIS, e) + cap(ICE)
    h += ''.join(lock(p, w, ICE, 'taper', s) for p, w, s in (([(352, 130), (420, 118), (440, 190), (446 + 40 * wind, 250)], 34, 1), ([(350, 130), (404, 140), (416, 210), (430 + 30 * wind, 330)], 26, 1), ([(340, 128), (222, 96), (176, 190), (150 - 50 * wind, 300)], 40, -1), ([(344, 130), (240, 118), (196, 220), (186 - 40 * wind, 400)], 36, -1),
        ([(352, 134), (300, 150), (236, 212), (214, 330)], 36, -1), ([(352, 134), (324, 164), (276, 216), (240, 296)], 28, -1), ([(354, 134), (366, 170), (388, 214), (402, 282)], 24, 1)))
    for x, y, n, a in ((212, 196, 44, -48), (236, 164, 62, -30), (268, 142, 78, -14), (304, 130, 96, 0), (342, 132, 74, 13), (376, 148, 56, 28), (402, 176, 38, 46)): h += turn(a, x, y, cel(f'M{x-9},{y+4} L{x-2},{y-n} L{x+9},{y+4}Z', '#8fdcff', f'M{x},{y-n-4} H{x+20} V{y+9} H{x}Z', '#3f8fd8', f'M{x-9},{y+4} L{x-2},{y-n} L{x-4},{y+4}Z', '#ffffff', 2.6))
    d = 'M206,206 C236,150 290,130 330,134 C372,138 398,160 410,190'; return h + line(d, LINE, 11) + line(d, '#7fd4ff', 6) + line(d, '#ffffff', 2) + cel('M352,136 L362,154 L352,180 L342,154Z', '#5fd0f5', 'M352,130 H370 V190 H352Z', '#2458a8', lw=2.6)
def ruff(q, w, r, n=26):
    """fur, in flat tufts"""
    pts = bez(q, 30); o = ''; tufts = ''
    for i in range(n):
        x, y = pts[int(i / n * (len(pts) - 1))]; j = min(len(pts) - 1, int(i / n * (len(pts) - 1)) + 2); a = math.atan2(pts[j][1] - y, pts[j][0] - x)
        for s in (-1, 1): b = a + s * 1.25 + r.uniform(-.25, .25); X, Y = x + math.cos(b) * w * .12, y + math.sin(b) * w * .12; L = w * r.uniform(.55, .85); tufts += lock([(X, Y), (X + math.cos(b) * L * .4, Y + math.sin(b) * L * .4), (X + math.cos(b + .3) * L * .7, Y + math.sin(b + .3) * L * .7), (X + math.cos(b + .5) * L, Y + math.sin(b + .5) * L)], w * .36, ('#a9b8ea', '#eef4ff', '#fff', '#fff'), lw=2)
    return tufts + line(P(pts, False), '#dbe5fb', w * .62) + line(P([(x - 2, y - w * .06) for x, y in pts], False), '#ffffff', w * .40)
GOWN, GOWN2, GOWN3 = '#34348a', '#191650', '#6a78e0'
def desiris(p):
    r = random.Random(31 + (p == 'b')); sk, s2 = DESIRIS['skin'], DESIRIS['sk2']; cx, cy = 600, 372; o = ''
    # behind her: the hair that rises, and the cloak
    big = p == 'b'; o += up(cx, cy + 20, 2.1, 640 if big else 520, 20, 92, ICE2, r, 84, .12 * big, 80) + up(cx, cy + 20, 1.9, 520 if big else 400, 17, 74, ICE, r, 90, .12 * big, 60)
    if p == 'a': o += cel('M470,590 C350,620 250,720 190,900 H1010 C960,720 860,620 730,590Z', '#23226a', 'M640,560 H1040 V900 H760Z', '#100d3a')
    else: o += cel('M470,590 C300,560 130,600 0,540 C60,700 150,820 220,900 H980 C1060,820 1150,700 1200,540 C1070,600 900,560 730,590Z', '#23226a', 'M640,560 L1220,520 V900 H760Z', '#100d3a')
    # body
    o += cel('M556,440 C558,496 548,530 474,560 L600,700 L726,560 C654,530 642,496 644,440Z', sk, 'M550,440 C580,512 630,520 650,480 V440 H740 V700 H618Z', s2)
    o += cel('M474,566 C440,584 420,610 416,650 C430,720 452,790 446,900 H752 C746,790 768,720 782,650 C778,610 758,584 724,566 C700,620 660,664 600,690 C540,664 500,620 474,566Z', GOWN, 'M640,560 H820 V900 H650 C690,800 690,740 640,690Z', GOWN2, 'M486,640 C476,740 480,820 474,900 H492 C500,820 500,740 502,650Z', GOWN3)
    o += line('M600,690 V900', '#bfe6ff', 6) + ''.join(line(f'M{600-q},{y} L600,{y+16} L{600+q},{y}', '#bfe6ff', 4) for y, q in ((730, 34), (780, 40), (830, 46)))
    if p == 'a':                            # her left hand on her heart, her right arm straight up: two fingers touch a flake
        o += limb([(742, 610), (860, 650), (900, 760), (800, 800)], 96, 66, GOWN, GOWN2, 1, folds=((.3, 1), (.6, 1))) + limb([(812, 806), (760, 806), (720, 780), (690, 756)], 44, 36, sk, s2, 1) + put(hand(sk, s2, **dict(f=[(-10, 84, -2), (-3, 94, -2), (5, 88, -2), (14, 70, -3)], thumb=(-50, 60, 20)), nail='#8fb4f0', palm=False), 700, 762, .92, -62) + cuff(806, 804, 76, 100)
        o += limb([(462, 616), (400, 560), (372, 470), (384, 380)], 98, 74, GOWN, GOWN2, -1, folds=((.2, 1), (.45, 1), (.7, -1))) + limb([(384, 384), (386, 330), (396, 280), (404, 226)], 46, 36, sk, s2, -1) + cuff(385, 380, 84, 2) + put(hand(sk, s2, **TWO, palm=True), 406, 222, .98, 4)
    o += ruff([(462, 556), (440, 610), (500, 660), (566, 690)], 58, r, 16) + ruff([(738, 556), (760, 610), (700, 660), (634, 690)], 58, r, 16)
    H = lambda e, a, s=1.04, x=cx, y=cy + 22: put(put(put(desiris_head(e, r, 1 if p == 'a' else 1.6), -300, -300), 0, 0, 1, a, True), x, y, s)
    if p == 'a': o += H(dict(E['calm'], open=0, curl=.1), 4)
    else:                                   # the same hand comes down: open, enormous, in our face
        o += H(dict(E['angry'], mouth='open', mo=10, low=.2, iris=.8, crease=.6), -3, 1.04, 604, 392)
        o += limb([(742, 612), (850, 600), (960, 620), (1040, 700)], 100, 84, GOWN, GOWN2, 1, folds=((.3, 1), (.6, 1))) + put(hand(sk, s2, **WIDE, palm=True), 1058, 716, 1.05, 62, True) + cuff(1034, 700, 92, 142)
        o += limb([(462, 620), (380, 640), (330, 680), (322, 740)], 104, 128, GOWN, GOWN2, 1, folds=((.3, 1), (.6, 1))) + put(hand(sk, s2, **WIDE, palm=True, w=1.05), 326, 752, 2.05, -8) + cuff(332, 806, 132, -4, h=70)
    return o

def clare_head(e, r, wind=1):
    h = face(CLARE, e) + cap(RED)
    for p, w, s in (([(326, 130), (214, 112), (178, 210), (130 - 40 * wind, 330)], 44, -1), ([(330, 130), (236, 120), (196, 230), (170 - 40 * wind, 420)], 36, -1), ([(344, 130), (416, 120), (438, 200), (470 + 30 * wind, 270)], 34, 1), ([(344, 132), (400, 138), (418, 220), (440 + 30 * wind, 360)], 26, 1),
                    ([(338, 136), (346, 186), (372, 226), (404, 262)], 30, 1), ([(334, 136), (290, 172), (250, 222), (222, 290)], 34, -1), ([(338, 136), (340, 190), (350, 234), (340, 286)], 22, 1), ([(334, 134), (306, 182), (286, 232), (256, 290)], 30, -1), ([(336, 134), (322, 186), (318, 236), (298, 284)], 26, -1)): h += lock(p, w, RED, 'taper', s)
    return h
BLUE, BLUE2, BLUE3 = '#2f58c4', '#16286e', '#7aa8ff'
def sword(L=640, w=40):
    """hilt at 0,0, point up"""
    d = f'M{-w/2},-34 L{-w*.42},{-L+70} L0,{-L} L{w*.42},{-L+70} L{w/2},-34Z'
    return cel(d, '#dff0ff', f'M0,0 V{-L-10} H{w} V0Z', '#7fa8e0', f'M{-w*.30},-40 L{-w*.25},{-L+90} L{-w*.08},{-L+70} V-40Z', '#ffffff', 3.4) + cel('M-74,-34 C-60,-48 60,-48 74,-34 C70,-18 40,-22 0,-20 C-40,-22 -70,-18 -74,-34Z', '#f0c050', 'M0,-50 H80 V0 H0Z', '#a8701c') + cel('M-11,-22 H11 L9,86 H-9Z', '#7a2a1c', 'M0,-30 H20 V90 H0Z', '#3c1018') + cel('M0,84 a15,15 0 1,1 -.1,0', '#f0c050', 'M0,80 H20 V120 H0Z', '#a8701c') + ell(0, -34, 10, 10, '#3fa0ff') + ell(-3, -37, 3, 3, '#fff')
def clare(p):
    r = random.Random(11 + (p == 'b')); sk, s2 = CLARE['skin'], CLARE['sk2']; cx, cy = 600, 380; o = ''; lean = 0 if p == 'a' else -.6
    o += up(cx, cy + 20, 2.1, 480 if p == 'a' else 600, 20, 92, RED2, r, 84, lean, 80) + up(cx, cy + 20, 1.9, 380 if p == 'a' else 500, 17, 74, RED, r, 90, lean, 60)
    if p == 'a': o += cel('M480,600 C380,610 270,560 170,640 C240,700 260,800 250,900 H960 C950,800 960,700 1040,640 C930,560 820,610 720,600Z', BLUE, 'M640,560 L1060,600 V900 H780 C800,760 740,680 640,650Z', BLUE2) + line('M170,640 C240,700 260,800 250,900 M1040,640 C960,700 950,800 960,900', '#f0c050', 9)
    else: o += cel('M480,600 C400,560 300,440 120,420 C200,520 180,640 60,700 C200,760 240,840 260,900 H900 C960,800 1000,700 1180,660 C1000,600 840,600 720,600Z', BLUE, 'M560,600 L1200,640 V900 H700Z', BLUE2) + line('M120,420 C200,520 180,640 60,700 C200,760 240,840 260,900', '#f0c050', 9)
    o += cel('M556,450 C558,506 546,540 482,568 L600,680 L716,568 C654,540 642,506 644,450Z', sk, 'M550,450 C580,520 630,530 650,490 V450 H740 V700 H618Z', s2)
    o += cel('M482,570 C440,590 430,640 440,700 C452,770 456,840 452,900 H748 C744,840 748,770 760,700 C770,640 760,590 716,570 C690,612 650,636 600,640 C550,636 510,612 482,570Z', '#f8edd8', 'M640,560 H800 V900 H650 C690,800 690,720 640,650Z', '#cdb09a') + line('M600,642 V900', '#a8701c', 4) + ''.join(line(f'M{588},{y} L612,{y+14} M612,{y} L588,{y+14}', '#e8b04a', 4) for y in (680, 724, 768, 812))
    o += cel('M446,780 C540,800 660,800 754,780 V826 C660,846 540,846 446,826Z', '#7a4a24', 'M620,770 H780 V850 H620Z', '#4a2818') + cel('M572,784 H628 V840 H572Z', '#f0c050', 'M604,770 H640 V850 H604Z', '#a8701c')
    H = lambda e, a, x=cx, y=cy + 22, s=1.04: put(put(clare_head(e, r, 1 if p == 'a' else 1.8), -300, -300), 0, 0, 1, a).join((f'<g transform="translate({x} {y}) scale({s})">', '</g>'))
    collar = cel('M470,596 C452,560 470,530 520,528 C536,580 566,610 600,628 C634,610 664,580 680,528 C730,530 748,560 730,596 C700,640 650,650 600,646 C550,650 500,640 470,596Z', BLUE3, 'M610,520 H760 V660 H610Z', BLUE) + ell(600, 640, 15, 17, LINE) + ell(600, 640, 12, 14, '#3fa0ff') + ell(596, 634, 4, 4, '#fff')
    if p == 'a':                            # the blade upright before her face: one eye on each side of it
        o += H(dict(E['calm'], open=0, curl=.1), -2) + collar
        o += limb([(474, 616), (400, 680), (430, 790), (552, 760)], 92, 58, BLUE, BLUE2, 1, folds=((.3, 1), (.6, 1))) + limb([(726, 616), (800, 680), (770, 800), (656, 792)], 92, 58, BLUE, BLUE2, -1, folds=((.3, -1), (.6, -1)))
        o += put(sword(700, 42), 606, 740) + put(fist(sk, s2), 584, 772, .86, 74) + put(fist(sk, s2), 626, 822, .86, -76, True)
    else:                                   # the cut: her arms are already on the other side of it
        o += limb([(470, 620), (560, 700), (700, 720), (842, 640)], 88, 56, BLUE, BLUE2, 1, folds=((.3, 1), (.6, 1)))
        o += H(dict(E['angry'], mouth='open', mo=12, low=.15, iris=.85, crease=.5), 6) + collar
        o += limb([(730, 612), (820, 590), (880, 600), (900, 610)], 96, 62, BLUE, BLUE2, 1, folds=((.4, 1),)) + put(sword(900, 58), 900, 640, 1, -112) + put(fist(sk, s2), 868, 650, .98, -30) + put(fist(sk, s2), 934, 618, .98, -26)
    return o

# --- the King: no magic, only the certainty of having read you
KING = dict(MAN, face=skull(8, 6, 10), skin='#eab68c', sk2='#c07c58', sk3='#a86248', blush='#e08058', ew=28, eh=16, ir=13, lash='#1c0c0c', iris=('#3a2008', '#c08020', '#ffe080'), brow='#4a4450', bw=12, bu=13, mw=19, my=404, lip='#a8503e', lipi='#4a1a18', lipo=.5, undero=.6, under='M196,150 H404 V244 C340,226 260,230 212,290Z')
GREY = ('#5a5266', '#a8a2b0', '#d8d4de', '#ffffff'); GREY2 = ('#332c40', '#6c6678', '#948e9e', '#c4bec8')
def king_head(e, r):
    beard = ''
    for i in sorted(range(11), key=lambda i: -abs(i - 5)): t = i / 10; x = 212 + 178 * t; b = math.sin(math.pi * t); beard += lock([(x, 336 + 84 * b ** .8), (x + (312 - x) * .02 - 6 * (1 - 2 * t), 400 + 34 * b), (x + (312 - x) * .45, 446 + 26 * b), (314 + (x - 314) * .22, 490 + 50 * b)], 34, GREY, 'taper', -1 if t < .5 else 1, 2.6, (.25, .40))
    lip = lock([(320, 380), (300, 378), (270, 386), (244, 422)], 19, GREY, 'taper', 1, 2.4) + lock([(322, 380), (340, 378), (358, 386), (378, 418)], 17, GREY, 'taper', 1, 2.4)
    h = locks([(250, 186), (190, 210), (176, 300), (150, 430)], [(280, 196), (226, 216), (212, 300), (204, 420)], 4, 40, GREY, r, kind='taper') + face(dict(KING, beard=beard, lip_over=lip), e) + locks([(390, 180), (420, 220), (414, 300), (440, 420)], [(360, 190), (396, 226), (400, 290), (412, 400)], 3, 34, GREY, r, kind='taper')
    c = 'M204,206 L176,92 L238,150 L258,60 L306,142 L354,56 L374,146 L430,86 L402,200 C352,222 254,226 204,206Z'
    return h + cel(c, '#ffc848', 'M306,142 L354,56 L374,146 L430,86 L402,200 C370,214 330,219 306,219Z', '#b8701c', 'M212,190 L192,120 L222,150 L226,196Z', '#fff0a8') + ''.join(ell(x, y, 11, 11, LINE) + ell(x, y, 8, 8, '#e8283c') + ell(x - 3, y - 3, 2.6, 2.6, '#fff') for x, y in ((176, 92), (258, 60), (354, 56), (430, 86))) + ''.join(ell(x, y, 10, 11, LINE) + ell(x, y, 7, 8, q) for x, y, q in ((240, 194, '#3a8fe0'), (306, 200, '#e02a3a'), (366, 190, '#3a8fe0')))
def king(p):
    r = random.Random(41); sk, s2 = KING['skin'], KING['sk2']; cx, cy = 620, 392; o = ''; crim, crim2 = '#c01f32', '#5c0a20'
    o += cel('M450,560 C330,590 220,690 150,900 H1090 C1030,690 920,590 790,560Z', crim, 'M690,540 H1100 V900 H820Z', crim2) + ''.join(brush([(q, 640), (q - 14 * k, 730), (q - 20 * k, 810), (q - 26 * k, 900)], 16, crim2, .8) for q, k in ((330, 1.6), (410, 1), (850, -1), (930, -1.8)))
    o += cel('M430,556 C330,580 262,640 250,720 C330,760 440,760 540,720 L620,900 L700,720 C800,760 910,760 990,720 C978,640 910,580 810,556 C760,540 480,540 430,556Z', '#fffaf2', 'M650,540 H1000 V780 H700 L640,860Z', '#c8bcd0')
    for x, y in ((310, 680), (372, 628), (384, 716), (452, 672), (478, 604), (520, 700), (716, 700), (762, 604), (788, 672), (856, 716), (868, 628), (930, 680)): o += fill(f'M{x},{y-15} C{x+9},{y} {x+7},{y+12} {x},{y+17} C{x-7},{y+12} {x-9},{y} {x},{y-15}Z', LINE)
    H = lambda e, a, s=1.02: put(put(put(king_head(e, r), -300, -300), 0, 0, 1, a, True), cx, cy, s)
    if p == 'a':                            # bored: one finger at his temple, he has finished before you begin
        o += H(dict(E['smirk'], open=0, low=.1), 3) + limb([(880, 900), (930, 800), (900, 690), (850, 620)], 130, 92, crim, crim2, 1, folds=((.4, 1), (.65, 1))) + put(hand(sk, s2, **dict(f=[(-6, 100, 3), (0, 0, 0), (0, 0, 0), (0, 0, 0)], thumb=(-40, 70, 22)), palm=False, nail='#ffd8b8', w=1.08), 836, 566, 1.18, -36, True) + cuff(858, 612, 122, -30, '#ffc848', '#a8641c', 40)
    else:                                   # he stops the blade between two fingers
        o += H(dict(E['smirk'], open=.95, iris=.8, low=.2), -3)
        o += put(sword(900, 66), -60, 980, 1, 44)
        o += limb([(900, 900), (840, 840), (740, 800), (640, 770)], 170, 130, crim, crim2, 1, folds=((.3, 1), (.6, 1))) + put(hand(sk, s2, **dict(f=[(-16, 104, 5), (9, 108, -7), (0, 0, 0), (0, 0, 0)], thumb=(4, 66, 32)), palm=False, nail='#ffd8b8', w=1.08), 556, 676, 1.9, -46) + cuff(628, 756, 176, -52, '#ffc848', '#a8641c', 62)
    return o

# --- Hiri: the gesture is a lie, and the greatest of all
HIRI = dict(MAN, face=[(194, 280), (192, 316), (200, 344)] + skull(8, 2, 8)[3:17] + [(398, 276), (400, 250), (402, 184), (360, 142), (298, 141), (232, 140), (186, 196), (194, 280)], man=0, skin='#e0a06c', sk2='#b06a44', sk3='#984e34', blush='#ec7850', white='#fff8ee', eh=20, ir=15, ew=30, lash='#1c0a08', lw=7, wing=.4, iris=('#3a1a10', '#b86a20', '#ffd870'), brow='#1c0c0c', bw=8, mw=20, lip='#b8463a', lipi='#5a1e1a', lipo=.8, undero=.5, under='M180,110 H410 V196 C340,176 250,186 200,260Z', near=[(196, 300), (196, 340), (214, 384), (300, 440)], marks=ell(322, 262, 9, 11, LINE) + ell(322, 262, 6, 8, '#ffd25e') + ell(320, 259, 2, 3, '#fff'))
JET = ('#0c0612', '#2c1c30', '#5a4060', '#b898c0'); SUN, SUN2 = '#f08a20', '#a03c14'
def prayer(sk, s2):
    """two palms pressed together, seen from the front: 0,0 is where the wrists meet"""
    o = ''
    for q in (-1, 1): o += cel(f'M0,30 C{q*26},30 {q*40},10 {q*44},-30 C{q*48},-70 {q*40},-110 {q*32},-150 C{q*26},-190 {q*16},-226 {q*7},-236 C{q*2},-240 0,-232 0,-226Z', sk if q < 0 else s2, f'M{q*26},40 C{q*36},-40 {q*30},-140 {q*10},-240 H{q*80} V40Z', s2 if q < 0 else mix(s2, LINE, .25)) + ''.join(brush([(q * (x + 10), y), (q * (x + 6), y - 40), (q * x, y - 80), (q * (x - 8), y - 112)], 3.4, LINE, .5) for x, y in ((24, -84), (14, -92)))
    return o + line('M0,30 V-228', LINE, 3.4) + ''.join(cel(f'M{q*38},-8 C{q*40},-44 {q*26},-74 {q*4},-92 C{-q*8},-96 {-q*8},-82 {q*2},-72 C{q*12},-56 {q*14},-30 {q*10},-4Z', sk if q < 0 else s2, f'M{q*24},0 C{q*34},-40 {q*20},-70 {q*2},-92 H{q*60} V0Z', s2 if q < 0 else mix(s2, LINE, .25), lw=3) for q in (1, -1))
def hiri_head(e, r):
    h = ell(190, 324, 19, 30, LINE) + ell(191, 324, 15, 26, HIRI['skin']) + line('M188,350 a13,15 0 1,0 .1,0', LINE, 11) + line('M188,350 a13,15 0 1,0 .1,0', '#ffd25e', 6)
    for i in sorted(range(9), key=lambda i: -abs(i - 4)): a = (i - 4) * .30; h += lock([(300 + 26 * math.sin(a), 142), (300 + 90 * math.sin(a), 104), (300 + 110 * math.sin(a), 40), (300 + 150 * math.sin(a), -40 + 50 * abs(math.sin(a)))], 40, JET, side=1 if a > 0 else -1)
    return h + face(HIRI, e) + cel('M196,262 C184,190 226,122 304,118 C384,120 416,190 402,262 C392,206 360,178 304,174 C250,178 212,206 196,262Z', JET[1], 'M196,262 C184,190 226,140 270,126 C230,170 216,206 196,262Z', JET[0], 'M250,140 C300,124 340,126 370,146 C330,140 290,142 258,158Z', JET[2]) + line('M268,122 Q301,136 334,122', LINE, 15) + line('M268,122 Q301,136 334,122', '#ffd25e', 9)
def hiri(p):
    r = random.Random(5); sk, s2 = HIRI['skin'], HIRI['sk2']; cx, cy = 600, 372; o = ''
    if p == 'b':                            # all the hands of God, in gold, behind her
        g, g2 = '#ffcf4a', '#e08a1c'
        for i in sorted(range(10), key=lambda i: abs(i - 4.5)): a = (i - 4.5) * 25; q = math.radians(a); X, Y = cx + math.sin(q) * 330, 470 - math.cos(q) * 330; o += limb([(cx + math.sin(q) * 90, 500 - math.cos(q) * 90), (cx + math.sin(q) * 160, 490 - math.cos(q) * 160), (cx + math.sin(q) * 240, 480 - math.cos(q) * 240), (X, Y)], 70, 48, g, g2) + put(hand(g, g2, **OPEN, palm=True), X, Y, 1.10, a, a > 0)
    o += cel('M556,440 C556,500 540,530 440,552 L600,720 L760,552 C660,530 644,500 644,440Z', sk, 'M550,440 C580,512 630,520 650,480 V440 H780 V720 H618Z', s2)
    o += cel('M452,548 C400,566 384,620 396,690 L430,900 H770 L804,690 C816,620 800,566 748,548 C700,580 500,580 452,548Z', sk, 'M640,540 H830 V900 H670Z', s2) + cel('M430,620 C480,700 620,800 790,830 L784,900 H424 C410,800 400,700 396,640Z', SUN, 'M560,740 C640,790 720,820 790,830 V900 H600Z', SUN2, 'M424,650 C470,730 560,800 640,850 L620,870 C540,820 460,750 418,680Z', '#ffc860')
    for i in range(13): t = i / 12; x, y = 484 + 232 * t, 566 + 92 * math.sin(math.pi * t); o += ell(x, y, 19, 19, LINE) + ell(x, y, 16, 16, '#c0341c') + ell(x - 5, y - 6, 5, 4, '#ffb08a')
    H = lambda e, a, s=1.02: put(put(put(hiri_head(e, r), -300, -300), 0, 0, 1, a, True), cx, cy, s)
    if p == 'a': o += H(dict(E['smug'], curl=.35, mw=1), 0) + limb([(414, 610), (370, 720), (440, 850), (580, 800)], 104, 58, sk, s2, 1) + limb([(786, 610), (830, 720), (760, 850), (620, 800)], 104, 58, sk, s2, -1) + put(prayer(sk, s2), 600, 790, 1.30) + ''.join(cuff(x, y, 80, a, '#ffcf4a', '#c07018', 26) for x, y, a in ((520, 824, 66), (680, 824, -66)))
    else: o += H(dict(E['grin'], open=1.0, iris=.8), 0) + limb([(420, 610), (330, 650), (240, 640), (196, 560)], 104, 74, sk, s2, 1) + limb([(780, 610), (870, 650), (960, 640), (1004, 560)], 104, 74, sk, s2, 1) + put(hand(sk, s2, **WIDE, palm=True, w=1.08), 190, 530, 1.75, -14) + put(hand(sk, s2, **WIDE, palm=True, w=1.08), 1010, 530, 1.75, 14, True) + cuff(200, 572, 104, -16, '#ffcf4a', '#c07018', 34) + cuff(1000, 572, 104, 16, '#ffcf4a', '#c07018', 34)
    return o

# --- Amblico: one eye tells the truth
AMBLICO = dict(MAN, face=skull(1, 7, 2), skin='#fbeaf4', sk2='#c6a2d4', sk3='#a87cc0', blush='#e898c0', white='#fdf8ff', ew=32, eh=21, ir=16, slant=6, lash='#1c0a30', lw=7, wing=.25, iris=('#3a1070', '#b040f0', '#ffc0ff'), brow='#7a68a4', bw=7, mw=19, lip='#b0507e', lipi='#4a1840', lipo=.55, undero=.65)
LILAC = ('#7a64b4', '#cbbcf0', '#eee4ff', '#ffffff'); LILAC2 = ('#3c2c70', '#7460b0', '#9c88d4', '#d0c4f4')
def amblico_head(e, r):
    h = face(AMBLICO, e) + cap(LILAC)
    for p, w, q in (([(300, 126), (206, 104), (176, 200), (130, 330)], 46, -1), ([(300, 128), (230, 120), (196, 220), (176, 380)], 38, -1), ([(306, 126), (410, 104), (436, 200), (470, 300)], 44, 1), ([(294, 132), (262, 172), (238, 222), (228, 300)], 36, -1), ([(296, 132), (278, 180), (270, 230), (250, 286)], 28, -1), ([(300, 130), (374, 166), (410, 260), (352, 396)], 46, 1), ([(300, 132), (326, 178), (352, 232), (328, 316)], 34, 1)): h += lock(p, w, LILAC, 'taper', q)
    return h
def amblico(p):
    r = random.Random(19 + (p == 'b')); sk, s2 = AMBLICO['skin'], AMBLICO['sk2']; cx, cy = 600, 372; V, V2, V3 = '#6a34b8', '#2a1058', '#b478ff'; o = ''; big = p == 'b'
    o += up(cx, cy + 20, 2.0, 460 if big else 340, 16, 78, LILAC2, r, 86, .3 * big, 90) + up(cx, cy + 20, 1.8, 360 if big else 270, 13, 62, LILAC, r, 92, .3 * big, 70)
    o += cel('M440,580 C330,560 240,470 120,500 C200,590 190,700 110,800 L130,900 H1070 L1090,800 C1010,700 1000,590 1080,500 C960,470 870,560 760,580Z', V, 'M640,560 L1090,480 V900 H760Z', V2) + ''.join(brush([(600 + q * 130, 620), (600 + q * 220, 700), (600 + q * 260, 800), (600 + q * 270, 900)], 20, V2, .8) for q in (-1, 1))
    o += cel('M556,450 C558,506 546,540 482,568 L600,740 L716,568 C654,540 642,506 644,450Z', sk, 'M550,450 C580,520 630,530 650,490 V450 H740 V740 H618Z', s2) + cel('M482,566 C450,590 440,640 452,900 H748 C760,640 750,590 716,566 C690,640 650,700 600,740 C550,700 510,640 482,566Z', '#f2e8ff', 'M640,560 H780 V900 H640Z', '#b49ad4')
    o += cel('M470,600 C410,540 400,470 420,420 C480,460 530,560 590,760 C550,720 500,660 470,600Z', V3, 'M470,600 C410,540 400,470 420,420 C440,500 500,620 590,760Z', V) + cel('M730,600 C790,540 800,470 780,420 C720,460 670,560 610,760 C650,720 700,660 730,600Z', V, 'M730,600 C790,540 800,470 780,420 C770,520 700,640 610,760Z', V2) + ell(600, 766, 17, 20, LINE) + ell(600, 766, 13, 16, '#e060ff') + ell(595, 759, 4, 4, '#fff')
    H = lambda e, a, s=1.04: put(put(put(amblico_head(e, r), -300, -300), 0, 0, 1, a, True), cx, cy + 20, s)
    if p == 'a':                            # his own hand over half of his face; between two fingers, an eye
        o += H(dict(E['calm'], open=.95, iris=.85, curl=.3), 5) + limb([(330, 960), (330, 850), (420, 740), (506, 620)], 150, 84, V, V2, 1, folds=((.35, 1), (.6, 1))) + put(hand(sk, s2, **dict(f=[(-20, 92, 2), (-4, 108, 0), (9, 100, 0), (24, 78, -2)], thumb=(-58, 72, 18)), palm=False, nail='#b478ff'), 534, 548, 1.42, 6, True) + cuff(512, 602, 104, 22, '#f2e8ff', '#b49ad4', 40)
    else:                                   # the hand opens: a false thread from every finger
        for q, X in ((-1, 210), (1, 990)):
            for i in range(5): a = q * (100 - i * 26) + (0 if q > 0 else 0); b = math.radians(a); x0, y0 = X + math.sin(b) * 130, 420 - math.cos(b) * 130; o += line(f'M{x0:.0f},{y0:.0f} C{x0+math.sin(b)*160:.0f},{y0-math.cos(b)*160+40*i-60:.0f} {x0+math.sin(b)*300-q*80:.0f},{y0-math.cos(b)*300:.0f} {x0+math.sin(b)*620:.0f},{y0-math.cos(b)*620:.0f}', LINE, 8) + line(f'M{x0:.0f},{y0:.0f} C{x0+math.sin(b)*160:.0f},{y0-math.cos(b)*160+40*i-60:.0f} {x0+math.sin(b)*300-q*80:.0f},{y0-math.cos(b)*300:.0f} {x0+math.sin(b)*620:.0f},{y0-math.cos(b)*620:.0f}', '#f08aff', 4)
        o += H(dict(E['smirk'], open=1.12, iris=.72, mouth='open', mo=8), -4) + limb([(452, 620), (380, 700), (280, 700), (236, 540)], 118, 84, V, V2, 1, folds=((.3, 1), (.6, 1))) + limb([(748, 620), (820, 700), (920, 700), (964, 540)], 118, 84, V, V2, 1, folds=((.3, 1), (.6, 1))) + put(hand(sk, s2, **CLAW, palm=True), 222, 500, 1.55, -12) + put(hand(sk, s2, **CLAW, palm=True), 978, 500, 1.55, 12, True) + cuff(232, 546, 108, -14, '#f2e8ff', '#b49ad4', 40) + cuff(968, 546, 108, 14, '#f2e8ff', '#b49ad4', 40)
    return o

# --- the twins: one drawing, and its mirror
DOLL = dict(WOMAN, face=skull(5, -6, 6), skin='#fffafa', sk2='#dcb8d4', sk3='#c08cb0', blush='#ff8a9a', lash='#160a1c', lw=8, wing=.45, eh=22, slant=5, iris=('#1c0a18', '#a01a34', '#ff7a8a'), brow='#2a1a34', bw=6, bu=12, my=390, mw=14, lip='#e01832', lipi='#7a0a20', lipo=1, under='M196,150 H404 V292 H196Z', undero=.45)
INKY = ('#0a0614', '#241c3c', '#4a4078', '#b0a8f0')
def doll_head(e, flower):
    h = cel('M206,190 C170,240 166,360 184,420 L240,424 L230,220Z', INKY[1], 'M206,190 C170,240 166,360 184,420 L204,420 C190,340 196,260 226,200Z', INKY[0]) + cel('M396,200 C424,250 424,350 412,410 L372,412 L384,220Z', INKY[1], 'M400,200 H440 V420 H396Z', INKY[0]) + face(DOLL, e)
    h += cel('M204,290 C190,170 230,112 312,110 C396,112 420,180 406,290 L394,290 C392,280 390,276 388,274 H222 C218,278 216,284 214,292Z', INKY[1], 'M204,290 C190,170 230,130 270,120 C230,170 224,230 222,292Z', INKY[0], 'M240,168 C290,150 350,152 384,176 L382,192 C340,172 290,170 244,186Z', INKY[3]) + ''.join(line(f'M{x},{y} V272', INKY[0], 3) for x, y in ((246, 236), (272, 226), (300, 222), (328, 224), (354, 232), (376, 240)))
    for q in (-1, 1): h += lock([(312, 122), (312 + q * 40, 60), (312 + q * 110, 60), (312 + q * 96, 112)], 60, INKY, 'leaf', q)
    h += line('M206,72 L420,132', LINE, 12) + line('M206,72 L420,132', '#ffd25e', 6)
    for x, y, k in ((214, 128, 2.2), (252, 92, 1.5)): h += ''.join(turn(i * 72, x, y, ell(x, y - 12 * k, 9.6 * k, 12.6 * k, LINE) + ell(x, y - 12 * k, 7.6 * k, 10.6 * k, flower) + ell(x - 2 * k, y - 14 * k, 2.6 * k, 5 * k, '#ffffff')) for i in range(5)) + ell(x, y, 5 * k, 5 * k, '#ffd25e')
    return h + ''.join(line(f'M{x},150 V{y}', '#ffd25e', 3) + ell(x, y, 6, 7, LINE) + ell(x, y, 4, 5, flower) for x, y in ((198, 210), (212, 232), (226, 214)))
def doll(p, robe, robe2, trim, flower):
    """she stands at the left and reaches the middle, x = 600"""
    sk, s2 = DOLL['skin'], DOLL['sk2']; o = cel('M346,440 L342,540 C340,570 320,580 300,600 H440 C424,580 406,570 402,540 L400,440Z', sk, 'M346,440 C360,520 390,520 404,470 L430,600 H380Z', s2); H = lambda e, a, x, y, s=1.0: put(put(doll_head(e, flower), -300, -300), x, y, s, a)
    o += cel('M250,900 C240,760 246,620 316,566 L372,650 L428,566 C500,620 520,760 520,900Z', robe, 'M400,560 H540 V900 H430Z', robe2) + cel('M334,536 L373,632 L412,536 L442,580 L388,740 H358 L304,580Z', trim, 'M384,530 H450 V740 H376Z', mix(trim, LINE, .4)) + cel('M252,770 C340,800 430,800 516,770 V850 C430,880 340,880 250,850Z', '#ffc848', 'M400,760 H530 V890 H400Z', '#b8701c')
    if p == 'a': o += H(dict(E['smile'], open=0, curl=.8), 4, 380, 396) + cel('M430,620 C500,640 540,650 566,640 L574,730 C560,860 500,900 430,900 C450,820 440,720 410,660Z', robe, 'M540,640 H590 V900 H470Z', robe2) + limb([(540, 690), (560, 690), (576, 690), (590, 690)], 44, 40, sk, s2, 1) + cel('M600,720 C570,720 558,690 556,650 C552,590 566,540 580,500 C586,470 594,452 600,450Z', sk, 'M584,440 H610 V730 H580Z', s2) + ''.join(brush([(572 + i * 9, 600 - i * 6), (578 + i * 8, 560), (586 + i * 5, 530), (592 + i * 3, 500)], 3.4, LINE, .5) for i in (0, 1))
    else: o += H(dict(E['mad'], iris=.7), -5, 372, 392, 1.05) + cel('M420,610 C500,560 540,520 556,470 L640,540 C620,660 560,800 450,880 C470,780 450,700 410,660Z', robe, 'M560,560 L650,540 V900 H470Z', robe2) + limb([(560, 540), (580, 510), (590, 490), (598, 470)], 64, 56, sk, s2, 1) + put(hand(sk, s2, **CLAW, palm=False, nail='#e01832'), 604, 452, 1.5, 24, True)
    return o
def twins(p):
    F.IDS[0] = 0; a = doll(p, '#c81c34', '#6a0a24', '#ffe6d4', '#ffd0dc'); b = doll(p, '#2e2650', '#100a24', '#ff4a5a', '#ff3a4a'); return b.join(('<g transform="translate(1200,0) scale(-1,1)">', '</g>')) + a

# --- the man, who believes that he does it; and the cat, who does
MANM = dict(MAN, face=skull(3, 19, 1), skin='#fcead8', sk2='#cfa0a8', sk3='#a86a80', blush='#d08a9a', white='#fff6f4', ew=33, eh=16, ir=13, slant=11, lash='#160a18', lw=7, wing=.25, iris=('#4a0416', '#f01838', '#ffa070'), brow='#0c0814', bw=11, bu=10, my=411, mw=24, lip='#a05a62', lipi='#4a1424', lipo=.35, undero=.6)
NIGHT_ = ('#08060f', '#25233e', '#4a4e80', '#a8b8ff'); NIGHT2 = ('#040308', '#14121f', '#2c2c48', '#5c64a0')
def cat(p):
    """on his shoulder: 0,0 is under it. Nobody looks at the cat"""
    f, f2, g = '#f2e2c4', '#c8a888', '#8a7060'; o = lock([(40, -10), (110, 0), (130, 50), (90, 90)], 34, (f2, g, f, f), 'leaf')
    o += cel('M-46,6 C-60,-50 -30,-90 4,-90 C40,-90 62,-50 50,6Z', f, 'M10,-100 H70 V10 H20Z', f2)
    for q in (-1, 1): o += cel(f'M{q*52},-116 L{q*50},-186 L{q*8},-160Z', g, f'M{q*50},-190 L{q*30},-120 H{q*60}Z', '#54463e') + fill(f'M{q*44},-128 L{q*44},-166 L{q*20},-150Z', '#f0a0a0')
    o += cel('M0,-172 C44,-172 66,-142 62,-110 C58,-78 32,-66 0,-66 C-32,-66 -58,-78 -62,-110 C-66,-142 -44,-172 0,-172Z', f, 'M16,-180 H80 V-60 H8 C40,-90 40,-140 16,-180Z', f2) + ''.join(brush([(q * 14, -170), (q * 14, -158), (q * 12, -150), (q * 8, -140)], 9, g, .3) for q in (-1, 0, 1))
    if p == 'a': o += ''.join(brush([(q * 42, -112), (q * 34, -102), (q * 22, -102), (q * 14, -110)], 5, LINE, .5) for q in (-1, 1)) + limb([(-40, -30), (-66, -50), (-60, -80), (-40, -92)], 30, 26, f, f2) + ell(-38, -92, 15, 13, LINE) + ell(-38, -92, 12, 10, f)
    else: o += ''.join(ell(q * 28, -114, 18, 17, LINE) + ell(q * 28, -114, 15, 14, '#7affd0') + ell(q * 28, -114, 4, 13, LINE) + ell(q * 28 - 5, -120, 4, 4, '#fff') for q in (-1, 1)) + limb([(-36, -30), (-76, -50), (-96, -110), (-88, -190)], 32, 30, f, f2) + ell(-88, -204, 25, 23, LINE) + ell(-88, -204, 21, 19, f) + ell(-88, -198, 9, 7, '#f0808a') + ''.join(ell(-88 + x, y, 4.4, 5.4, '#f0808a') for x, y in ((-13, -211), (-5, -217), (5, -217), (13, -211)))
    return o + fill('M-7,-98 H7 L0,-90Z', '#d86a78') + line('M0,-90 q-6,8 -14,4 M0,-90 q6,8 14,4', LINE, 2.6) + ''.join(line(f'M{q*24},{-92+j*7} l{q*42},{-8+j*9}', '#ffffff', 2) for q in (-1, 1) for j in (0, 1, 2)) + cel('M-44,-70 C-20,-56 20,-56 44,-70 L46,-56 C20,-42 -20,-42 -46,-56Z', '#3c5cc8', 'M8,-80 H60 V-40 H8Z', '#1c2c70', lw=2.6) + ell(0, -50, 9, 9, LINE) + ell(0, -50, 6.5, 6.5, '#ffd25e')
def man_head(e, r):
    h = locks([(300, 128), (200, 100), (164, 210), (130, 420)], [(300, 136), (240, 142), (206, 230), (196, 430)], 4, 52, NIGHT_, r, kind='taper') + face(MANM, e) + cap(NIGHT_) + locks([(320, 126), (420, 100), (450, 220), (470, 420)], [(320, 134), (384, 146), (410, 230), (414, 430)], 3, 46, NIGHT_, r, kind='taper')
    for p, w, q in (([(338, 134), (262, 142), (212, 226), (214, 350)], 40, -1), ([(340, 134), (276, 146), (232, 206), (222, 306)], 32, -1), ([(340, 134), (376, 142), (412, 206), (408, 340)], 36, 1), ([(343, 132), (362, 170), (370, 218), (348, 296)], 28, 1), ([(343, 132), (318, 160), (288, 214), (304, 314)], 30, -1)): h += lock(p, w, NIGHT_, 'taper', q)
    return h
def man(p):
    r = random.Random(23 + (p == 'b')); sk, s2 = MANM['skin'], MANM['sk2']; cx, cy = 590, 392; C, C2, C3 = '#e0203a', '#6c0820', '#ff6a5a'; K, K2 = '#28243e', '#0c0a18'; big = p == 'b'; o = up(cx, cy + 10, 1.5, 480 if big else 330, 15, 74, NIGHT2, r, 80, .5, 100) + up(cx, cy + 10, 1.3, 380 if big else 250, 11, 60, NIGHT_, r, 84, .5, 80)
    if big: o += cel('M450,580 C320,540 200,420 40,470 C140,560 130,680 20,760 C120,800 180,850 200,900 H1000 C1020,850 1080,800 1180,760 C1070,680 1060,560 1160,470 C1000,420 880,540 750,580Z', C, 'M640,560 L1180,440 V900 H760Z', C2, 'M120,490 C260,500 380,600 440,700 C340,640 240,560 120,490Z', C3)
    else: o += cel('M440,580 C320,600 220,700 180,900 H1020 C980,700 880,600 760,580Z', C, 'M690,560 H1040 V900 H800Z', C2, 'M330,640 C280,710 250,800 240,900 H280 C290,800 310,710 360,640Z', C3)
    o += cel('M470,566 C440,620 440,760 456,900 H744 C760,760 760,620 730,566 C690,600 510,600 470,566Z', K, 'M640,560 H780 V900 H660Z', K2) + line('M600,600 V900', '#c8ccdc', 4) + cel('M550,470 H650 L664,590 C630,612 570,612 536,590Z', K, 'M610,460 H680 V620 H616Z', K2)
    for q in (-1, 1): o += cel(f'M{600+q*40},640 C{600+q*140},620 {600+q*190},520 {600+q*200},400 C{600+q*150},480 {600+q*90},520 {600+q*56},560Z', C if q < 0 else mix(C, C2, .4), f'M{600+q*40},640 C{600+q*120},600 {600+q*160},520 {600+q*200},400 C{600+q*150},480 {600+q*90},520 {600+q*56},560Z', K2)
    o += ell(600, 650, 34, 34, LINE) + ell(600, 650, 29, 29, '#ffc848') + ell(600, 660, 12, 10, '#a01028') + ''.join(ell(600 + x, 650 + y, 5, 7, '#a01028') for x, y in ((-18, -3), (-7, -15), (7, -15), (18, -3)))
    H = lambda e, a, s=1.04: put(put(put(man_head(e, r), -300, -300), 0, 0, 1, a, True), cx, cy, s)
    if big: o += H(dict(E['mad'], iris=.8, open=1.0, mw=1.5), -7) + limb([(456, 630), (340, 640), (260, 520), (262, 380)], 116, 80, K, K2, 1, folds=((.3, 1), (.6, 1))) + limb([(744, 630), (860, 640), (950, 520), (956, 380)], 116, 80, K, K2, 1, folds=((.3, 1), (.6, 1))) + put(hand(sk, s2, **CLAW, palm=True, w=1.05), 258, 330, 1.6, -10) + put(hand(sk, s2, **CLAW, palm=True, w=1.05), 962, 330, 1.6, 10, True) + cuff(262, 380, 100, -4, C, C2, 40) + cuff(956, 380, 100, 4, C, C2, 40) + put(cat(p), 838, 660, 1.12)
    else: o += H(dict(E['smirk'], open=.7), 4) + limb([(320, 970), (310, 880), (390, 790), (472, 716)], 150, 86, K, K2, 1, folds=((.35, 1), (.6, 1))) + put(fist(sk, s2), 500, 660, 1.45, 18) + cuff(478, 706, 104, 28, C, C2, 44) + put(cat(p), 826, 640, 1.12)
    return o

CAST = dict(desiris=desiris, clare=clare, king=king, hiri=hiri, amblico=amblico, twins=twins, man=man)

def save(im, path, solid=52, edge=8):
    """few colours and a short soft edge: flat drawings pack small"""
    a = im.getchannel('A'); data = [p for p, k in zip(im.convert('RGB').getdata(), a.getdata()) if k > 250]; data += data[:(-len(data)) % 1000]; only = Image.new('RGB', (1000, len(data) // 1000)); only.putdata(data)
    p = only.quantize(solid, method=Image.Quantize.MEDIANCUT, kmeans=3, dither=Image.Dither.NONE); out = im.convert('RGB').quantize(palette=p, dither=Image.Dither.NONE); pal = (p.getpalette() + [0] * 768)[:solid * 3]
    soft = a.point(lambda v: 0 if v < 12 or v > 250 else solid + min(edge - 1, v * edge // 256)); out.paste(solid + edge, (0, 0), a.point(lambda v: 255 if v < 12 else 0)); out.paste(soft, (0, 0), soft.point(lambda v: 255 if v else 0))
    out.putpalette(pal + list(F.rgb(LINE)) * (edge + 1)); out.save(path, optimize=True, transparency=bytes([255] * solid + [int((i + .5) * 256 / edge) for i in range(edge)] + [0]))

# ------------------------------------------------------------------ SVG -> pixels
def paint(jobs):
    """[(name, pose)] -> pictures, all in one page"""
    d = tempfile.mkdtemp(); cells = []; w, h = round(CW * OUT), round(CH * OUT)
    for n, p in jobs: F.IDS[0] = 0; cells.append(CAST[n](p))
    html = '<meta charset="utf-8"><body style="margin:0;background:transparent"><svg width="0" height="0" style="position:absolute">' + F.DEFS + '<defs>' + ''.join(f'<linearGradient id="{k}" {b}</linearGradient>' for b, k in F.GRADS.items()) + '</defs></svg>'
    for i, s in enumerate(cells): html += f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {CW} {CH}" style="position:absolute;left:{i%2*w}px;top:{i//2*h}px;overflow:hidden">' + re.sub(r'(id="|url\(#)(u\d+x|fc|nk)\b', rf'\1c{i}_\2', s) + '</svg>'
    open(d + '/p.html', 'w').write(html); rows = -(-len(cells) // 2)
    c = subprocess.Popen([CHROME, '--headless=new', '--disable-gpu', '--hide-scrollbars', '--force-device-scale-factor=1', '--default-background-color=00000000', f'--user-data-dir={d}/u', f'--window-size={2*w},{rows*h}', f'--screenshot={d}/p.png', f'file://{d}/p.html'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    for _ in range(600):
        if os.path.exists(d + '/p.png') and open(d + '/p.png', 'rb').read()[-8:-4] == b'IEND': break
        time.sleep(.1)
    c.terminate(); c.wait(); im = Image.open(d + '/p.png').convert('RGBA'); shutil.rmtree(d, ignore_errors=True)
    return [im.crop((i % 2 * w, i // 2 * h, (i % 2 + 1) * w, (i // 2 + 1) * h)) for i in range(len(cells))]
if __name__ == '__main__':
    a = sys.argv[1:]
    if a and a[0] == '--look':
        names = a[2:] or list(CAST); ims = paint([(n, p) for n in names for p in 'ab']); w, h = ims[0].size; o = Image.new('RGB', (2 * w, len(names) * h), (52, 40, 96))
        for i, im in enumerate(ims): o.paste(im, (i % 2 * w, i // 2 * h), im)
        o.save(a[1])
    elif a and a[0] == '--old':      # the first drawings, kept for their helpers: the game's pages are made by `make arcana` (tools/faces/lit)
        names = a[1:] or list(CAST); ims = paint([(n, p) for n in names for p in 'ab'])
        for (n, p), im in zip([(n, p) for n in names for p in 'ab'], ims): f = f'{ROOT}/art/solstice/arc_{n}_{p}.png'; save(im, f); print(n, p, im.size, os.path.getsize(f) // 1024, 'KB')
    else: print('the pages of the game are drawn by `make arcana` (tools/faces/lit); --old NAME draws the first version again')
