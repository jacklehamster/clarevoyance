"""flake.py [0 1 2 ...] - Desiris, bored: an open palm, nothing else. The snowflake that turns over it is not drawn here (it is computed by FS_ARCANA);
what happens to her: her hair (desiris_a, at rest, then desiris_b, _c, _d... pushed back by the wave) and her hand, which opens all the way as the flake bursts. Her dress is the same pixels in every picture, and so is her face, but for her eyes: they shut as the flake bursts, and she looks no less bored.
FURY=1: the same pictures, fury_a.._g, for her answer to Dr. Mad: this once she is not bored at all."""
import os, sys, time
from poses import *
BORED = dict(E['calm'], open=.33, low=.04, lid=.02, tilt=0, inner=3, outer=1, arch=.7, drop=-3, iris=1.0, mw=.84, curl=-.16, gx=.12, gy=.30, mouth='closed', mo=0)
FURIOUS = dict(E['angry'], open=.74, low=.34, lid=-.44, tilt=.72, inner=-21, outer=13, arch=.45, drop=7, iris=.78, mw=1.12, gx=.12, gy=.26, mouth='grit', mo=9, crease=1)
FURY = bool(os.environ.get('FURY')); FACE_, NAME_ = (FURIOUS, 'fury') if FURY else (BORED, 'desiris'); BURST = dict(FACE_, open=.42, low=.50) if FURY else dict(FACE_, open=0, low=0)      # as the flake bursts: furious, she narrows her eyes; bored, she shuts them, and that is all
HX, HY, HS, FLAKE = 600, 268, 1.0, (300, 250)
FAR = 942                 # no lock leaves the page: its edge would be seen
PUSH = [(0, 0), (.42, .3), (.86, 1.1), (1.12, 2.0), (1.02, 3.1), (1.06, 4.4), (1.0, 5.6)]      # how far the hair is blown (over 1: the first gust), and where it is in its flutter
def ease(x): x = min(1, max(0, x)); return x * x * (3 - 2 * x)
def between(rest, blown, u, ph, i, lift=16):
    """a lock of four points: its root leaves first, its tip last"""
    o = []
    for j, (a, b) in enumerate(zip(rest, blown)):
        k = ease((u - .10 * j) / .72) if u < 1 else 1 + (u - 1) * j * .45; q = u * j / 3 * lift; o.append((a[0] + (b[0] - a[0]) * k + q * .4 * math.sin(ph * 2.1 + i * 1.7 - j), a[1] + (b[1] - a[1]) * k + q * math.sin(ph * 1.9 + i * 2.3 - j * 1.1)))
    return o
def mane(u, ph):
    """at rest: long, straight, over her shoulders. Blown: everything streams away from the flake"""
    r = random.Random(21); o = ''; away = unit(A(HX - FLAKE[0], HY - FLAKE[1] - 40))
    for pal, n, w in ((ICE2, 15, 62), (ICE, 13, 50)):
        for i in sorted(range(n), key=lambda i: -abs(i - (n - 1) / 2) + r.uniform(-1.2, 1.2)):
            t = (i + .5) / n * 2 - 1; a = t * 1.75; root = A(HX, HY - 8) + A(math.sin(a), -math.cos(a) * 1.04) * 82; s = 1 if t > 0 else -1; m = abs(t); X = HX + s * (96 + 62 * m + r.uniform(-12, 12)); Y = 600 + 70 * r.random() - 40 * (1 - m)
            rest = [tuple(root), (root[0] + s * (26 + 14 * m), root[1] + 26 + 40 * m), (X + s * 8, 390 + 30 * m), (X - s * 14, Y)]
            Q = r.uniform(330, 470); f = (-.95 + 1.55 * (i + .5) / n) + r.uniform(-.08, .08); d = A(math.cos(f) * away[0] - math.sin(f) * away[1], math.sin(f) * away[0] + math.cos(f) * away[1]); c = A(-d[1], d[0]) * r.uniform(-34, 34)
            Q = min(Q, (FAR - root[0]) / max(.2, d[0] * 1.05), (root[1] - 14) / max(.05, -d[1] * 1.05)); blown = [tuple(root), tuple(root + away * Q * .22 + d * Q * .12 + A(0, -14)), tuple(root + d * Q * .66 + c), tuple(root + d * Q * 1.05 - c * .8)]
            o += strand(between(rest, blown, u, ph, i, 20), w * r.uniform(.8, 1.2), pal, FLAKE, 'leaf' if i % 3 == 0 else 'taper', 420, None, 1.1, back=(1000, 60), hairs=.6, r=r)
    return o
SCALP = fill('M200,330 C174,190 212,110 306,106 C402,106 438,190 408,318 C402,262 396,226 380,196 C366,176 358,166 350,158 C300,176 232,222 212,300 C208,316 204,324 200,330Z', '#262878', f'stroke="{INKC}" stroke-width="2.2"')
COMBED = [([(350, 140), (300, 150), (246, 186), (206, 258)], 26), ([(350, 132), (290, 128), (226, 160), (196, 226)], 28), ([(350, 126), (290, 108), (222, 130), (196, 186)], 28), ([(352, 134), (376, 150), (396, 190), (406, 262)], 22), ([(352, 126), (390, 128), (414, 168), (416, 226)], 24)]     # the hair that lies on her head and stays there
def fringe(hd, u, ph, other=False):
    """what falls on her brow, in the axes of the head (it is mirrored: x goes to the left of the picture). other: the wave comes from her other side"""
    r = random.Random(4); o = hd.svg(SCALP) + ''.join(strand(p, w, ('#262878', '#5468cc', '#b8d0ff', '#8b9cf4'), FLAKE, 'leaf', 460, hd.tf, 1.1, back=(1000, 0), hairs=.6, r=r, ink=1.2) for p, w in COMBED)
    L = (([(352, 130), (420, 118), (446, 190), (452, 330)], [(352, 130), (416, 100), (380, 66), (262, 84)], 36, 'taper'), ([(350, 130), (404, 140), (424, 230), (430, 450)], [(350, 130), (404, 118), (340, 88), (190, 110)], 30, 'taper'),
         ([(340, 128), (222, 96), (176, 190), (166, 330)], [(340, 128), (240, 92), (130, 116), (-6, 96)], 44, 'taper'), ([(340, 130), (236, 118), (190, 230), (176, 460)], [(340, 130), (236, 112), (130, 160), (-20, 190)], 36, 'taper'),
         ([(352, 134), (300, 150), (236, 212), (208, 322)], [(352, 134), (290, 134), (200, 160), (90, 236)], 40, 'spike'), ([(352, 134), (324, 164), (276, 212), (232, 272)], [(352, 134), (306, 142), (240, 168), (170, 226)], 28, 'spike'), ([(354, 134), (372, 166), (398, 210), (414, 290)], [(354, 134), (386, 150), (352, 128), (240, 132)], 27, 'spike'))
    for i, (a, b, w, k) in enumerate(L): b = [(2 * a[0][0] - x, y) for x, y in b] if other else b; o += strand(between(a, b, u, ph, i, 12), w * 1.12, ('#262878', '#5468cc', '#d6eeff', '#8b9cf4'), FLAKE, k, 460, hd.tf, 1.25, back=(1000, 0), hairs=.6, r=r)
    all_ = desiris_locks(hd, FLAKE, random.Random(4)); return o + all_[all_.rindex('<g transform="matrix'):]                                   # and her crown, which does not move
def frame3(y, z): y = unit(A(*y)); z = A(*z); z = unit(z - y * (z @ y)); return np.stack([np.cross(y, z), y, z], 1)
OPEN = [0, .5, .9, 1.04, 1, 1, 1]         # how far her hand has opened, in each picture: round the flake, then all the way as it bursts
ROUND = dict(y=(-.62, .52, .42), z=(.10, .66, .74), f=[(6, 24, 26, 15), (1, 28, 30, 17), (-5, 34, 33, 18), (-13, 40, 38, 22)], t=[(.78, .50, .38), (.62, .66, .42), (.40, .84, .36), (-.55, .1, .84)])
WIDE = dict(y=(-.52, .82, .16), z=(.22, .14, .95), f=[(19, 1, 3, 2), (5, -2, 3, 2), (-10, 1, 4, 3), (-27, 5, 7, 4)], t=[(.95, .28, .14), (.96, .27, .04), (.94, .34, -.04), (-.25, -.05, .97)])
def palm(o=0, wrist=(366, 522, 456), elbow_=(474, 800, 600), wide=84):      # her elbow hangs at her right side, under her shoulder, not before her chest; and her wrist is hardly bent (under 35 degrees)
    """her right hand; nothing in it is tense. o: from 0, round the flake, to 1, every finger spread and the palm bare"""
    mix_ = lambda a, b: tuple(p + (q - p) * o for p, q in zip(a, b)); F_, C = 760, (480, 344); S = Solid(); M = frame3(mix_(ROUND['y'], WIDE['y']), mix_(ROUND['z'], WIDE['z'])); at = spot(*wrist, F_); elbow = (EYE @ M).T @ (spot(*elbow_, F_) - at)
    ha = hand(S, [mix_(a, b) for a, b in zip(ROUND['f'], WIDE['f'])], [mix_(a, b) for a, b in zip(ROUND['t'], WIDE['t'])], slim=.86, long=1.18, nail=1.45, arm=elbow); w = place(S, 0, M, at)
    a = w(unit(elbow) * 48); b = w(elbow * 1.25); sleeve(S, a, b, 47, wide, folds=2.2, n=7, deep=6); cuff(S, w(unit(elbow) * 36), b - a, 46, 24); side('desiris, open palm', w, ha, F_, C, False)
    l = [w((0, 74, 104)), A(*spot(FLAKE[0], FLAKE[1], 430, F_))]; d = render(S, l, F_, C); v = glow(d, S, l, power=[1.15, 1.1], reach=[92, 170], wrap=.10, sew=.12, thread=.5, amb=.05)
    im = shade(d, S, v, D['tones'], (.15, .40, .92), rimc=D['rim'], away=(.5, .6), ink=(1.6, 2.0), **RIM); return im, creases(ha['marks'], w, d, F_, C, '#5a5fc0', .7)
def still(e, lamp=(330, 330), cloak_=True):
    """everything that never moves. e: her face, before or after the burst"""
    r = random.Random(4); hd = Head(Z.DESIRIS, e, HX, HY, HS, -4, True, .0004); rel = blur(hd.relief((*lamp, 290), power=2.1, reach=420, sew=0, wrap=.12), 2 * K)
    B_ = Solid(); bust(B_, HX + 6, 480, 1.02, 146, True, 36); bt = body_of(B_, flatcam(*lamp, 260), 1.9, 360, D['tones'], (.16, .43, 1.05), D['rim'], away=(.7, .7), more=lambda b: region(b, f'M{HX-240},480 L{HX-62},450 C{HX-54},524 {HX-34},570 {HX-8},598 C{HX+16},570 {HX+44},524 {HX+52},450 L{HX+220},480 V700 H{HX-240}Z', 1, 5))
    cloak = fill('M560,500 C430,520 330,590 280,700 H980 C960,600 860,540 730,500Z', '#0f0a34') + ''.join(strand(p, k, ('#0f0a34', '#231f6c', '#4a62c8', '#3a3f9c'), FLAKE, 'leaf', back=(1000, 100), hairs=0, r=r, ink=0) for p, k in (([(540, 510), (440, 550), (360, 610), (300, 700)], 56), ([(760, 500), (850, 540), (920, 620), (950, 710)], 56)))
    P_ = Page(); P_.draw(cloak if cloak_ else '').put(bt).face(hd, D['looks'], rel, (.13, .34)).draw(line(f'M{HX+6},596 V690', '#9fe0ff', 4) + fur([([(HX - 58, 424), (HX - 122, 474), (HX - 74, 556), (HX + 4, 596)], 1), ([(HX + 72, 424), (HX + 134, 472), (HX + 82, 556), (HX + 8, 596)], -1)], FLAKE, r)); mid = P_.finish()
    return hd, mid
def front(o): hand_, cr = palm(o); return etch(hand_, pixels([cr])[0], (.6, .66, .88))
NAMES = 'abcdefg'
if __name__ == '__main__':
    t = time.time(); want = [int(i) for i in sys.argv[1:]] or range(len(PUSH)); two_ = {b: still(BURST if b else FACE_) for b in {i > 0 for i in want}}; hd = next(iter(two_.values()))[0]; L = pixels([s for i in want for s in (mane(*PUSH[i]), fringe(hd, *PUSH[i]))]); H_ = {o: front(o) for o in sorted({OPEN[i] for i in want})}
    for q, i in enumerate(want): im = over(over(over(L[2 * q], two_[i > 0][1]), tilt(L[2 * q + 1], hd.x, hd.y, hd.low)), H_[OPEN[i]]); f = f'{NAME_}_{NAMES[i]}.png'; s = save(im, f, 26); big(s, f'see_{f}', SEE['desiris']); print(f, os.path.getsize(f) // 1024, 'KB', f'{time.time()-t:.0f}s')
