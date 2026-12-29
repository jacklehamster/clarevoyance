"""mirror.py - the blade at the King's collar, and who is in it (chapter 12: arc_mirror_a.jpg .. _d, `make arcana`).

Nobody holds the picture: the sword goes right across it, sharp, and the King is behind, out of focus. In the steel there is the hood of the
dream with nothing under it (a, then nearer, b); at the next beat of the heart somebody is in it (c), and then there are only her eyes (d). The faces are those of the
dialogues, drawn larger, under the very shadow that relief.py has computed for them.

  mirror.py OUT [letters]
"""
import sys
import relief as R
import faces as base
from faces import *
from PIL import Image, ImageDraw, ImageFilter
from scipy import ndimage as N
PW_, PH_, K = 960, 688, 2
RIDGE = -.30                                            # of the blade: between its narrow side and the wide one, which is the mirror
LOOKS = dict(a=(.60, 205, -60), b=(1.05, 222, 10), c=(1.05, 222, 10), d=(2.75, 326, 14))      # what the steel shows: how large, how high in her drawing, how far along
CX, CY = 300, 330                                       # of a face, in its drawing: between the eyes and the nose
smooth = R.smooth
HOOD = ('M300,20 C150,24 96,150 92,330 C90,470 120,600 180,700 L20,760 V-80 H580 V760 L420,700 C480,600 510,470 508,330 C504,150 450,24 300,20Z',   # the cloth round the opening, seen from the front
        'M300,20 C150,24 96,150 92,330 C90,470 120,600 180,700 L206,690 C150,590 126,466 128,334 C132,170 180,62 300,56 C420,62 468,170 472,334 C474,466 450,590 394,690 L420,700 C480,600 510,470 508,330 C504,150 450,24 300,20Z')      # its hem
def hood():
    o = fill(HOOD[0], '#24479c') + ''.join(brush([(300 + q * a, -40), (300 + q * (a + 60), 90), (300 + q * (a + 96), 300), (300 + q * (a + 40), 720)], w, '#132a68', .5, .2, 'opacity=".7"') for q in (-1, 1) for a, w in ((128, 22), (172, 30), (214, 20)))
    return o + fill(HOOD[1], '#3f6ed0') + line('M300,56 C180,62 132,170 128,334 C126,466 150,590 206,690', '#0e1c48', 5) + line('M300,56 C420,62 468,170 472,334 C474,466 450,590 394,690', '#0e1c48', 5) + line('M300,38 C164,44 114,160 110,332 C108,468 136,596 193,694', '#e8c060', 3.4, 'stroke-dasharray="11 8"') + line('M300,38 C436,44 486,160 490,332 C492,468 464,596 407,694', '#e8c060', 3.4, 'stroke-dasharray="11 8"')
def portrait(who, e, zoom, w, h, extra='', bare=False, mid=(CX, CY)):
    """`who` under its own light; `mid`, of its drawing, is in the middle of a picture of w x h"""
    CX, CY = mid; g = base.size.__globals__; k = {n: g[n] for n in ('W', 'H', 'VX', 'VY', 'ZOOM')}; f0 = CAST[who][1]
    if who not in R.GLOW: R.GLOW[who] = R.build(who)
    s, _, parts, _ = R.GLOW[who]; head_ = HEAD.get(who, 0); look = lambda v: np.asarray(v, float) if who in RIGHT else np.asarray(v, float)[:, ::-1]
    g.update(W=w, H=h, VX=CX - w / 2 / zoom, VY=CY - h / 2 / zoom, ZOOM=zoom); CAST['_mirror'] = (['shut'], lambda _e, _t: ('' if bare else f0(R.stare(who, 'calm', e), False)) + extra); R.NOW[0] = who; R.STAGE[0] = 'back'
    try: im = R.o_paint('_mirror')[1][0]
    finally: g.update(k); del CAST['_mirror']
    a = np.asarray(im, float) / 255; c, al = a[..., :3], a[..., 3]; y, x = np.mgrid[0:h, 0:w].astype(float); q = [(y / zoom + CY - h / 2 / zoom - k['VY'] - head_) * k['ZOOM'], (x / zoom + CX - w / 2 / zoom - k['VX']) * k['ZOOM']]
    at = lambda v, r=.8: N.map_coordinates(N.gaussian_filter(look(v), r), q, order=1, mode='nearest'); sh, skin = np.clip(at(s), 0, 1), np.clip(at(parts['face']), 0, 1); X, Y = x / zoom + CX - w / 2 / zoom, y / zoom + CY - h / 2 / zoom; eyes = np.maximum(*[np.clip((1.5 - np.hypot((X - ex) / 40, (Y - 322) / 25)) / .5, 0, 1) for ex in ((264, 356) if who in RIGHT else (336, 244))])
    if bare: sh = np.zeros_like(sh); skin = sh
    d = (sh * (1 - .55 * eyes * skin))[..., None]; m = (skin * 4 * sh * (1 - sh))[..., None] * .35; out = c * (1 - d * (1 - np.array(R.DARK[who]))); out = out * (1 - m) + c * np.array([.86, .42, .38]) * m
    return np.dstack([np.clip(out, 0, 1), al]), X, Y
def over(a, b): t = b[..., 3:]; return a * (1 - t) + b[..., :3] * t
def frost(w, h, roots, seed):
    im = Image.new('L', (w, h)); d = ImageDraw.Draw(im); r = random.Random(seed)
    def go(x, y, a, l, t):
        if l < 10: return
        for k in range(int(l / 7)):
            X, Y = x + 7 * math.cos(a), y + 7 * math.sin(a); d.line([x, y, X, Y], fill=int(130 + 120 * min(1, l / 110)), width=max(1, int(t))); x, y = X, Y; a += r.uniform(-.05, .05)
            if k % 2: [go(x, y, a + q * 1.05, l * .38 * (1 - k * 7 / l * .7), t * .62) for q in (-1, 1)]
    for x, y, a, l in roots: go(x, y, a, l, 5)
    return np.asarray(im.filter(ImageFilter.GaussianBlur(.8)), float) / 255
def room(w, h, blur, warm):
    y, x = np.mgrid[0:h, 0:w].astype(float); r = np.random.RandomState(5); o = np.array([.045, .05, .115]) + np.array([.05, .03, .09]) * (1 - y / h)[..., None]
    for _ in range(11): X, Y, z = r.uniform(0, w), r.uniform(0, h * .45), r.uniform(.5, 1) * blur; o = o + (np.clip((z - np.hypot(x - X, y - Y)) / (z * .16), 0, 1) * r.uniform(.10, .26))[..., None] * np.array([1, .62, .26]) * warm
    return o
def page(name):
    W_, H_ = PW_ * K, PH_ * K; near = name != 'a'; y, x = np.mgrid[0:H_, 0:W_].astype(float); r = np.random.RandomState(3)
    out = room(W_, H_, 70 * K if near else 44 * K, .8)
    king = dict(E['cold'], gy=.55, open=.74); z = (2.9 if near else 1.15) * K; p, _, _ = portrait('kingbare', king, z, W_, H_, mid=(316, 445) if near else (214, 326)); p[..., :3] *= p[..., 3:]; q = 15 * K if near else 1.9 * K; p = np.dstack([N.gaussian_filter(p[..., i], q) for i in range(4)])
    out = out * (1 - p[..., 3:]) + p[..., :3]; out = out * (.50 if near else .92)
    # the blade: `u` along it, `v` across it, from one edge (-1) to the other (1)
    ang, mid, half = (math.radians(-7), (480 * K, 366 * K), 214 * K) if near else (math.radians(-11), (400 * K, 502 * K), 104 * K); dx, dy = x - mid[0], y - mid[1]; u, v0 = dx * math.cos(ang) + dy * math.sin(ang), -dx * math.sin(ang) + dy * math.cos(ang)
    tip = 9e9 if near else 452 * K; wide = half * (1 - .05 * u / (480 * K)) * np.clip((tip - u) / (150 * K), 0, 1) ** .8; v = v0 / np.maximum(wide, 1e-3); on = N.gaussian_filter(((np.abs(v) < 1) & (u < tip)) * 1., .8)
    streak = N.gaussian_filter1d(N.gaussian_filter1d(r.normal(0, 1, (900, 1200)), 90, axis=1), 1.0, axis=0); streak /= streak.std(); st = N.map_coordinates(streak, [np.clip((v * .5 + .5) * 899, 0, 899), np.clip((u / (W_ * 1.1) + .5) * 1199, 0, 1199)], order=1)
    up = v > RIDGE; steel = np.where(up[..., None], np.array([.30, .37, .53]), np.array([.13, .16, .28])) * (1 + .055 * st)[..., None]; steel = steel + (np.exp(-((u / K + (120 if near else 330)) / 150) ** 2) * np.where(up, .24, .08))[..., None] * np.array([.8, .92, 1])
    # what it sees: the two sides of the ridge do not quite agree
    e = dict(E['surprised'], open=.90, low=.04, iris=.86, inner=12, outer=-5, arch=.6, mw=.72, mo=5, curl=-.4, gx=0, gy=0); zm, cy, sx = LOOKS[name]; zm *= K; h = int(2.6 * half); w = int(min(1.25 * W_, 640 * zm)); empty = name in 'ab'; face, FX, FY = portrait('clare', e, zm, w, h, hood(), empty, (CX, cy))
    if empty: face = np.dstack([over(np.ones((h, w, 3)) * np.array([.010, .010, .030]), face), np.ones((h, w))])
    else: inside = 1 - smooth((np.hypot((FX - 300) / 172, (FY - 350) / 294) - .93) / .05); under = (.20 + .80 * smooth((FY - 190) / 130)) * (.45 + .55 * smooth((176 - np.abs(FX - 300)) / 90)); face[..., :3] *= (1 - inside + inside * under)[..., None]; hole = np.ones((h, w, 3)) * np.array([.010, .010, .030]); face = np.dstack([over(hole, face), np.ones((h, w))])
    face[..., 3] *= smooth((300 - np.abs(FX - 300)) / 70); face = face[:, ::-1]      # it is a mirror
    jog = np.where(up, 0, 7 * K if near else 3 * K); wave = 1.6 * K * np.sin(u / (150 * K) + v * 2); see = (.29 * half) if name == 'd' else 0; q = [v0 - see + h / 2, u - sx * K + w / 2 + jog + wave]; ref = np.dstack([N.map_coordinates(face[..., i], q, order=1, cval=0) for i in range(4)])
    a = (ref[..., 3] * np.where(up, .93, .86))[..., None]; steel = steel * (1 - a) + (ref[..., :3] * np.where(up[..., None], np.array([.90, .94, 1.0]), np.array([.62, .68, .84])) + steel * .12) * a
    line_ = lambda c, t: np.exp(-(((v - c) * wide) / (t * K)) ** 2)[..., None]; steel = steel + line_(RIDGE, 1.5) * .5 - line_(RIDGE - .02, 2.4) * .14; bev = np.clip((np.abs(v) - .885) / .02, 0, 1)[..., None]; steel = steel * (1 - bev) + bev * np.where(up[..., None], np.array([.80, .88, 1.0]), np.array([.50, .58, .78])) * (1 + .05 * st)[..., None]; steel = steel - (line_(-.885, 1.3) + line_(.885, 1.3)) * .22
    # her frost (Desiris', of course): it grows from the two edges, towards the point
    rr = random.Random(9); roots = []
    for _ in range(46 if near else 40): t, s_ = rr.uniform(.30, .60) if near or rr.random() < .9 else rr.uniform(-.1, .3), rr.choice((-1, 1)); t = t * (1 if near else .82); wd = half * (1 - .05 * t * 2) * max(0, min(1, (tip - t * W_) / (150 * K))) ** .8; roots.append((mid[0] + t * W_ * math.cos(ang) - s_ * wd * math.sin(ang), mid[1] + t * W_ * math.sin(ang) + s_ * wd * math.cos(ang), ang - s_ * math.pi / 2 + rr.uniform(-.7, .7), rr.uniform(24, 92 if near else 60) * K * (.6 + max(0, t))))
    fr = frost(W_, H_, roots, 6); hoar = np.clip((np.abs(v) - .55) / .45, 0, 1) ** 2 * smooth((u / W_ - (.22 if near else .10)) / .3) * np.clip(.45 + .5 * N.gaussian_filter(r.normal(0, 1, (H_, W_)), 1.1 * K) * 3.2, 0, 1)
    steel = steel + ((fr * .55 + N.gaussian_filter(fr, 6 * K) * .45 + hoar * .42)[..., None]) * np.array([.72, .90, 1.0]); fall = N.gaussian_filter(np.roll(on, (16 * K, 0), (0, 1)), 12 * K)[..., None]; out = out * (1 - .62 * fall * (1 - on[..., None])); out = out * (1 - on[..., None]) + np.clip(steel, 0, 1.2) * on[..., None]
    ink = np.clip(N.maximum_filter(on, 3 * K) - on, 0, 1)[..., None]; out = out * (1 - ink * .8); glint = np.exp(-((x - (mid[0] + 270 * K)) / (90 * K)) ** 2)[..., None] * (line_(-.94, 5)) * on[..., None]; out = out + glint * .5
    vig = np.clip(1.10 - .62 * np.hypot((x / W_ - .5) * 1.25, (y / H_ - .5) * 1.1) ** 2 * 1.9, 0, 1.05)[..., None]; out = np.clip(out * vig, 0, 1)
    return Image.fromarray((out * 255).astype(np.uint8)).resize((PW_, PH_), Image.LANCZOS)
if __name__ == '__main__':
    for n in (sys.argv[2] if len(sys.argv) > 2 else 'abcd'): f = f'{sys.argv[1]}/arc_mirror_{n}.jpg'; page(n).save(f, quality=88, optimize=True); print(f, os.path.getsize(f) // 1024, 'KB')
