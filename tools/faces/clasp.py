#!/usr/bin/env python3
"""clasp.py OUTDIR - their two hands, from one bed to the other (the last game over, src/solstice/late.cpp; the user: "je pensais Clarisse et Deborah se tenaient la main"): arc_wake_h.jpg.

Deborah's left hand lies over Clarisse's right one, on the sheet, and her fingers go round it. The forms are bones and flesh (lit/hands.py, carved by lit/carve.cpp), so that nothing is bent
where it cannot bend; but it is DRAWN, like the face that one has just seen (wake.py): a flat skin, soft shadows, a fine brown line. A first one, lit as a photograph, looked like clay (the user)."""
import sys, os, math
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'lit'))
import numpy as np
from hands import *
from PIL import Image
from scipy import ndimage as N
W, H, K = 960, 688, float(os.environ.get('K', 2)); F, C, FAR = 2780, (474, 300), 1500      # the screen is wider than the picture: what matters is between y = 80 and y = 540
VIEW = rot('x', 66)                                                                               # from how high one looks at them
SKIN_D, NAIL_D, SKIN_C, NAIL_C, SLEEVE_D, SLEEVE_C, BAND = 1, 2, 3, 4, 5, 6, 7
def eye_(v): q = VIEW @ A(*v); return A(q[0], q[1], FAR - q[2])
def pose(fingers_to, palm_to): return VIEW @ frame(A(*fingers_to), A(*palm_to))
S = Solid(); TO_C, TO_D = unit(A(-.62, -.02, .78)), unit(A(.95, -.10, .30)); MID = A(18, 0, -14)      # where the middle of her palm is
n = len(S.g); hc = hand(S, ((5, 14, 24, 12), (1, 17, 27, 14), (-3, 19, 29, 15), (-9, 20, 27, 15)), ((.80, .60, .10), (.52, .84, .14), (.40, .90, .16), (-.30, .10, .95)), slim=.88, long=1.04, arm=(-4, -620, 4), mat=SKIN_C); S.group(BAND); S.add('S', (0, -96, 1), frame(A(0, -1, 0), A(0, 0, 1)), (30, 31.5, 17, .6, 0, 3, 0, 0))
wc = place(S, n, pose(TO_C, (.05, -1, 0)), eye_(MID - TO_C * 48 + A(0, 17, 0))); side('clarisse', wc, hc, F, C, False)
n = len(S.g); hd = hand(S, ((5, 15, 24, 16), (1, 17, 26, 17), (-3, 16, 25, 18), (-9, -3, 17, 14)), ((.74, .66, .10), (.46, .86, .22), (.26, .92, .30), (-.35, .0, .94)), slim=.87, long=1.12, arm=(4, -620, 10), mat=SKIN_D); S.group(BAND); S.add('S', (0, -52, 0), frame(A(0, -1, 0), A(0, 0, 1)), (28.5, 30, 17, .6, 0, 3, 0, 0))
wd = place(S, n, pose(TO_D, (-.12, -1, 0)), eye_(MID - TO_D * 108 + A(0, 56, 2)), flip=True); side('deborah', wd, hd, F, C, True)
def soft(at, r, n, seed): g = np.random.RandomState(seed); return [tuple(eye_(A(*at) + g.normal(0, r, 3))) for _ in range(n)]
LAMP = soft((-330, 820, -420), 150, 12, 1)                                                        # one lamp, large and soft, behind their heads
rgb = lambda h: np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)], float) / 255
#            in the light   half         in the shade   the line      the blood
INKS = {SKIN_C: ('#f3d8c6', '#dbb29c', '#9a6c66', '#5e322e', '#dc8f78'), SKIN_D: ('#f0dcd2', '#cdaaa4', '#83666e', '#4c3440', '#d99a94'), NAIL_C: ('#e6c4b8', '#c39a94', '#8a6668', '#7a4844', '#cda098'), NAIL_D: ('#f4dcd6', '#d2aeac', '#8c7078', '#7a545c', '#e0b0ac'), BAND: ('#f4f8fa', '#c4d0d8', '#7c8c9a', '#54646f', '#c4d0d8')}
def main(out):
    a = carve(S, W, H, F, C, LAMP, K); h, w = a.shape[:2]; z, nn, m, g, fold = a[..., 0], a[..., 1:4], a[..., 7].round().astype(int), a[..., 6].round().astype(int), a[..., 8]; hit = g > 0; P = np.stack([a[..., 4], a[..., 5], z], -1); rng = np.random.RandomState(4); blur = lambda q, s: N.gaussian_filter(q, s * K)
    lit = np.zeros((h, w))
    for j, l in enumerate(LAMP): d = np.array(l) - P; d /= np.maximum(1e-6, np.linalg.norm(d, axis=-1, keepdims=True)); lit += np.clip(((nn * d).sum(-1) + .25) / 1.25, 0, 1) * (.25 + .75 * a[..., 9 + j]) / len(LAMP)
    up = (nn @ (VIEW @ A(0, 1, 0) * A(1, 1, -1))); v = np.clip(lit * .78 + .20 * up + .12, 0, 1) * np.clip(.52 + .52 * fold, 0, 1)
    def inside(q, s, who): k = blur(who.astype(float), s); return np.where(who, blur(np.where(who, q, 0), s) / np.maximum(k, 1e-3), 0)
    o = np.zeros((h, w, 3)); D_, C_ = np.isin(m, (SKIN_D, NAIL_D)), np.isin(m, (SKIN_C, NAIL_C)); v = np.where(D_, inside(v, 2.2, D_), np.where(C_, inside(v, 2.2, C_), v))      # an airbrush, not a photograph
    tip = np.zeros((h, w))
    for who, wr in ((hd, wd), (hc, wc)):
        for p in list(who['joints']) + list(who['tips']) + list(who['knuckles']) + [who['thumb'][2], who['thumb'][3]]: tip = np.maximum(tip, np.exp(-((P - wr(p)) ** 2).sum(-1) / 300) * (1 if who is hd else .5))
    s_ = lambda x, a_, b_: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a_) / (b_ - a_), 0, 1))
    for k, (c0, c1, c2, _, c4) in INKS.items():
        t = s_(v, .30, .56)[..., None]; u = s_(v, .52, .84)[..., None]; c = rgb(c2) * (1 - t) + rgb(c1) * t; c = c * (1 - u) + rgb(c0) * u; c = c * (1 - .34 * tip[..., None]) + rgb(c4) * c.mean(-1, keepdims=True) / rgb(c4).mean() * .34 * tip[..., None]; o = np.where((m == k)[..., None], c, o)
    # the line: round each form, thicker where one is in front of the other, and fine where it only folds
    zz = np.where(hit, z, FAR + 60); jump = np.zeros((h, w)); r = max(1, int(round(.9 * K)))
    for dx, dy in ((r, 0), (-r, 0), (0, r), (0, -r), (r, r), (-r, -r), (r, -r), (-r, r)): jump = np.maximum(jump, np.roll(zz, (dy, dx), (0, 1)) - zz)
    nail = np.isin(m, (NAIL_D, NAIL_C)); line = np.clip((jump - 2.6) / 3, 0, 1) * hit; ring = np.zeros((h, w))
    for dx, dy in ((1, 0), (0, 1)): ring = np.maximum(ring, (nail != np.roll(nail, (dy, dx), (0, 1))).astype(float))
    crease = np.zeros((h, w))
    for who, wr in ((hd, wd), (hc, wc)):
        for kind, pts, nz in who['marks']:
            q = np.array([wr(p) for p in pts]); up_ = wr(np.array(nz, float)) - wr((0, 0, 0)); t = np.linspace(0, 1, 90)[:, None]; b = [(1 - t) ** 3, 3 * t * (1 - t) ** 2, 3 * t * t * (1 - t), t ** 3]; c = sum(k * p for k, p in zip(b, q))
            if up_ @ (-q.mean(0)) < 0: continue
            for i, p in enumerate(c[24:-24] if kind == 'hard' else c[14:-14]):
                X, Y = int((p[0] / p[2] * F + C[0]) * K), int((-p[1] / p[2] * F + C[1]) * K)
                if 0 <= X < w and 0 <= Y < h and hit[Y, X] and abs(z[Y, X] - p[2]) < 9: crease[Y, X] = 1
    crease = np.clip(blur(crease, .6) * .9, 0, .26); ring = np.clip(blur(ring, .5) * 1.1, 0, .6) * hit
    for k, q in INKS.items(): f = np.clip(blur(line, .35), 0, 1) * .85; f = np.maximum(np.maximum(f, crease), ring)[..., None] * (m == k)[..., None]; o = o * (1 - f) + rgb(q[3]) * f
    # her freckles go down to her wrist
    q = np.random.RandomState(12); arm = wc((0, -34, -26)), wc((0, -260, -26))
    y, x = np.mgrid[0:h, 0:w] / K
    for _ in range(46):
        t = q.uniform(-.25, .95) ; p = arm[0] * (1 - t) + arm[1] * t; X, Y = p[0] / p[2] * F + C[0] + q.normal(0, 26), -p[1] / p[2] * F + C[1] + q.normal(0, 26); rr = q.uniform(1.0, 2.0); f = np.clip(rr + .5 - np.hypot(x - X, y - Y), 0, 1)[..., None] * (m == SKIN_C)[..., None] * q.uniform(.25, .5); o = o * (1 - f) + rgb('#a8624c') * f
    # the sheet: white cloth, creased by the weight, and their shadow on it
    y, x = np.mgrid[0:h, 0:w] / K; r = np.random.RandomState(3); f = np.zeros((h, w))
    for _ in range(26): t = r.uniform(.2, 1.25); u = (x - r.uniform(0, W)) * math.cos(t) + (y - r.uniform(0, H)) * math.sin(t); f += r.uniform(-.045, .045) * np.tanh(u / r.uniform(6, 26)) * np.exp(-(u / r.uniform(50, 170)) ** 2)
    sh = hit.astype(float); near_ = blur(np.roll(sh, (int(9 * K), int(7 * K)), (0, 1)), 7); wide = blur(np.roll(sh, (int(26 * K), int(20 * K)), (0, 1)), 26); base = (.90 + f + .10 * np.exp(-((x - 300) / 460) ** 2 - ((y - 80) / 380) ** 2)) * (1 - .42 * near_) * (1 - .34 * wide); sheet = np.clip(base, 0, 1)[..., None] * np.array([.86, .90, .92])
    e = np.clip(blur(sh, .45), 0, 1)[..., None]; o = sheet * (1 - e) + np.where(hit[..., None], o, sheet * .5) * e
    l = np.exp(-((x - 400) / 520) ** 2 - ((y - 230) / 470) ** 2)[..., None]; o = o * (.36 + .56 * l) * np.array([.94, 1.0, 1.06]); o += rng.normal(0, .004, (h, w, 1))
    im = Image.fromarray(np.uint8(np.clip(o, 0, 1) * 255)).resize((W, H), Image.LANCZOS); f = f'{out}/arc_wake_h.jpg'; im.save(f, quality=88, optimize=True); print(f, os.path.getsize(f))
if __name__ == '__main__': main(sys.argv[1])
