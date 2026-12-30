#!/usr/bin/env python3
"""clasp.py OUTDIR - their two hands, between the two beds (the last game over, src/solstice/late.cpp; the user: "je pensais Clarisse et Deborah se tenaient la main"): arc_wake_h.jpg.

Hands of bones and flesh (lit/hands.py), carved by lit/carve.cpp, then lit as a photograph is: this is over there. Deborah's (left hand, from the left) lies open and is shut round
Clarisse's (right hand, from the right), which holds nothing any more. Nobody says a word about it."""
import sys, os, math
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'lit'))
import numpy as np
from hands import *
from PIL import Image, ImageFilter
from scipy import ndimage as N
W, H, K = 960, 688, float(os.environ.get('K', 1.5)); F, C, FAR = 2250, (478, 330), 1150
VIEW = rot('x', 52)                                                                               # from how high one looks at them
SKIN_D, NAIL_D, SKIN_C, NAIL_C, SLEEVE_D, SLEEVE_C, SHEET, BAND = 1, 2, 3, 4, 5, 6, 7, 8
def world(v): return VIEW @ A(*v)
def pose(fingers_to, palm_to): return VIEW @ frame(A(*fingers_to), A(*palm_to))
S = Solid(); TO_D, TO_C = (.80, -.05, .60), (-.80, -.10, .60)
# Deborah: palm up, her fingers come round the edge of the other hand and her thumb lies over it
n = len(S.g); hd = hand(S, ((3, 34, 74, 46), (1, 36, 76, 48), (-2, 38, 76, 48), (-6, 42, 74, 46)), ((.60, .55, .62), (.10, .72, .72), (-.35, .70, .60), (-.75, -.25, -.55)), slim=.90, long=1.06, arm=(6, -520, -8), mat=SKIN_D)
S.group(SLEEVE_D); S.add('S', (3, -250, -4), frame(A(0, -1, 0), A(0, 0, 1)), (44, 66, 330, 2.2, 5, 5, .5, 2)); S.group(BAND); S.add('S', (0, -34, -2), frame(A(0, -1, 0), A(0, 0, 1)), (27.5, 28.5, 15, .7, 0, 3, 0, 0))
wd = place(S, n, pose(TO_D, (0, 1, 0)), tuple(world((-62, -14, -44)) * A(1, 1, -1) + A(0, 0, FAR)), flip=True); side('deborah', wd, hd, F, C, True)
# Clarisse: palm down, limp
n = len(S.g); hc = hand(S, ((3, 16, 26, 12), (0, 20, 30, 14), (-3, 24, 34, 16), (-8, 26, 34, 16)), ((.72, .62, .22), (.42, .86, .30), (.30, .90, .34), (-.35, .10, .93)), slim=.86, long=1.0, arm=(-6, -520, -6), mat=SKIN_C)
S.group(SLEEVE_C); S.add('S', (-3, -235, -4), frame(A(0, -1, 0), A(0, 0, 1)), (45, 68, 340, 2.2, 5, 6, .4, 2))
wc = place(S, n, pose(TO_C, (0, -1, 0)), tuple(world((66, 26, -34)) * A(1, 1, -1) + A(0, 0, FAR))); side('clarisse', wc, hc, F, C, False)
# the two mattresses
for s in (-1, 1):
    S.group(SHEET); q = world((s * 560, -150, -160)); S.add('B', A(q[0], q[1], FAR - q[2]), A([1, 0, 0], [0, 1, 0], [0, 0, -1]) @ VIEW, (400, 90, 700, 34))
def soft(at, r, n, seed): g = np.random.RandomState(seed); return [tuple(world(A(*at) + g.normal(0, r, 3)) * A(1, 1, -1) + A(0, 0, FAR)) for _ in range(n)]
MOON, DOOR = soft((-260, 760, -620), 110, 14, 1), soft((900, 420, 300), 130, 8, 2)                   # the window behind their heads; the lamp of the corridor
def main(out):
    a = carve(S, W, H, F, C, MOON + DOOR, K); h, w = a.shape[:2]; z, nn, px, py, m, fold = a[..., 0], a[..., 1:4].copy(), a[..., 4], a[..., 5], a[..., 7].round().astype(int), a[..., 8]; hit = a[..., 6] > 0; P = np.stack([px, py, z], -1); rng = np.random.RandomState(4)
    noise = lambda s: (lambda q: q / q.std())(N.gaussian_filter(rng.normal(0, 1, (h, w)), s * K))
    def bump(k, height, where): gx = N.sobel(height, 1) / 8; gy = N.sobel(height, 0) / 8; nn[..., 0] -= where * k * gx; nn[..., 1] += where * k * gy
    skin = np.isin(m, (SKIN_D, SKIN_C)); cloth = np.isin(m, (SLEEVE_D, SLEEVE_C, SHEET)); bump(.05, noise(.7), skin); bump(.05, noise(2.6), skin); bump(.9, noise(16) * 3, m == SHEET); bump(.30, noise(5), cloth)
    crease = np.zeros((h, w))                                                                      # where the skin folds
    for who, wr in ((hd, wd), (hc, wc)):
        for kind, pts, nz in who['marks']:
            q = np.array([wr(p) for p in pts]); up = wr(np.array(nz, float)) - wr((0, 0, 0)); t = np.linspace(0, 1, 60)[:, None]; b = [(1 - t) ** 3, 3 * t * (1 - t) ** 2, 3 * t * t * (1 - t), t ** 3]; c = sum(k * p for k, p in zip(b, q))
            if up @ (-q.mean(0)) < 0: continue
            for i, p in enumerate(c):
                X, Y = int((p[0] / p[2] * F + C[0]) * K), int((-p[1] / p[2] * F + C[1]) * K)
                if 0 <= X < w and 0 <= Y < h and hit[Y, X] and abs(z[Y, X] - p[2]) < 11: crease[Y, X] += math.sin(math.pi * i / 59) * dict(palm=.7, soft=1, hard=.38)[kind]
    crease = N.gaussian_filter(crease, .9 * K); crease = np.clip(crease * 1.5, 0, .8); bump(1.6, -crease, skin)
    nn /= np.maximum(1e-6, np.linalg.norm(nn, axis=-1, keepdims=True)); eye = -P / np.maximum(1e-6, np.linalg.norm(P, axis=-1, keepdims=True)); occ = np.clip(.30 + .70 * fold, 0, 1)[..., None]
    T = {SKIN_D: (.80, .56, .47), NAIL_D: (.92, .62, .57), SKIN_C: (.88, .60, .49), NAIL_C: (.86, .66, .68), SLEEVE_D: (.56, .64, .72), SLEEVE_C: (.44, .62, .60), SHEET: (.40, .47, .50), BAND: (.88, .90, .92)}; alb = np.zeros((h, w, 3))
    for k, c in T.items(): alb[m == k] = c
    tip = np.zeros((h, w))                                                                         # knuckles and fingertips are redder; hers are pale now
    for who, wr, much in ((hd, wd, 1.0), (hc, wc, .45)):
        for p in list(who['joints']) + list(who['tips']) + list(who['knuckles']) + [who['thumb'][2], who['thumb'][3]]: tip += much * np.exp(-((P - wr(p)) ** 2).sum(-1) / 230)
    alb *= np.where(skin[..., None], 1 + np.clip(tip, 0, 1)[..., None] * np.array([.06, -.17, -.15]), 1)
    redder = np.clip(1.15 - .5 * fold, 0, 1) * .30 + .10 * noise(9); alb *= np.where(skin[..., None], 1 + redder[..., None] * np.array([.10, -.18, -.16]), 1); alb *= np.where(skin[..., None], 1 - crease[..., None] * np.array([.22, .36, .38]), 1); alb *= np.where(cloth[..., None], 1 + .03 * noise(.6)[..., None], 1)
    o = alb * np.array([.060, .078, .100]) * occ * (.75 + .25 * nn[..., 1:2])
    for ls, i0, col, wrap in ((MOON, 9, np.array([.70, .84, 1.06]) * 1.50, .30), (DOOR, 9 + len(MOON), np.array([1.20, .76, .42]) * .75, .22)):
        for j, l in enumerate(ls):
            d = np.array(l) - P; d /= np.linalg.norm(d, axis=-1, keepdims=True); nl = (nn * d).sum(-1); lit = a[..., i0 + j]; lam = np.clip(nl, 0, 1) * lit; red = np.clip((nl + wrap) / (1 + wrap), 0, 1) * (.35 + .65 * lit) - lam      # under the skin the light goes on a little, and comes out red
            hv = d + eye; hv /= np.linalg.norm(hv, axis=-1, keepdims=True); nh = np.clip((nn * hv).sum(-1), 0, 1); shine = lam * (np.where(np.isin(m, (NAIL_D, NAIL_C)), .55 * nh ** 70, np.where(skin, .16 * nh ** 26, np.where(m == BAND, .4 * nh ** 50, 0))))
            o += col / len(ls) * (alb * lam[..., None] + np.where(skin[..., None], alb * np.clip(red, 0, 1)[..., None] * np.array([.62, .20, .13]), 0) + shine[..., None])
    y, x = np.mgrid[0:h, 0:w] / K; back = np.array([.016, .022, .030]) * (1 + .5 * np.exp(-((x - 430) / 120) ** 2 - ((y - 40) / 200) ** 2))[..., None]; o = np.where(hit[..., None], o, back)
    # only the hands are sharp: the beds are blurred by themselves (nothing of a hand in them), then the arms, more and more towards the shoulder
    arms = (hit & (m != SHEET)).astype(float)
    def blurred(im, on, s): k = N.gaussian_filter(on, s * K); return N.gaussian_filter(im * on[..., None], (s * K, s * K, 0)) / np.maximum(k, 1e-4)[..., None], k
    bed, k = blurred(o, 1 - arms, 11); hole = blurred(o, 1 - arms, 60)[0]; bed = np.where((k > .02)[..., None], bed, hole); away = np.clip((np.hypot(x - 478, (y - 350) * 1.1) - 210) / 260, 0, 1); arm, edge = o, N.gaussian_filter(arms, .5 * K)
    for s, lo in ((2.2, .10), (5, .45), (8, .8)): b, e = blurred(o, arms, s); t = np.clip((away - lo) / .3, 0, 1); arm = arm * (1 - t[..., None]) + b * t[..., None]; edge = edge * (1 - t) + e * t
    under = N.gaussian_filter(np.roll(arms, (int(26 * K), int(-8 * K)), (0, 1)), 20 * K); o = bed * (1 - .45 * under[..., None]) * (1 - edge[..., None]) + arm * edge[..., None]
    o = o * (1.06 - .55 * np.clip(np.hypot((x - 480) / 620, (y - 344) / 470), 0, 1.3) ** 2)[..., None]; o = o * 1.02; o = o * (1 + o / 2.2) / (1 + o); o = np.clip(o, 0, 1) ** (1 / 2.2); o += rng.normal(0, .007, (h, w, 1))
    im = Image.fromarray(np.uint8(np.clip(o, 0, 1) * 255)).resize((W, H), Image.LANCZOS); f = f'{out}/arc_wake_h.jpg'; im.save(f, quality=86, optimize=True); print(f, os.path.getsize(f))
if __name__ == '__main__': main(sys.argv[1])
