"""sly.py - the twins laugh behind one hand (chapter 9; the user: "elles ferment les yeux, mettent la main devant la bouche, et rigolent sournoisement").
The face is drawn by faces.py (`slyr`, `slyb`: the same dolls, expression `sly`) and lit by relief.py, which calls this file. The hand is a posed hand made of
bones (lit/hands.py), under the same lamp as the face, and it throws its shadow on the chin: nothing here is shaded by hand.

  sly.py OUT        both of them, eyes ajar and eyes shut, to look at
"""
import math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, HERE + '/lit']
import numpy as np
from PIL import Image
from scipy import ndimage as N
from hands import Solid, hand, place, carve, side, frame, unit, A
W, H, K, F, C = 600, 680, 2, 1100, (300, 340)
INK = np.array([18, 8, 32]) / 255
LOOK = dict(slyr=dict(robe='#c01c34', hem='#ffd9c8', nail='#d81e34', lining='#7a0a20'), slyb=dict(robe='#2a2142', hem='#f04454', nail='#d81e34', lining='#7a0a20'))
SKIN, LAMP, DARK = '#fffafa', (-.70, .44, -.56), np.array([.64, .54, .72])      # as in relief.py, seen in the mirror
EDGE, SHADOW, SOFT = .34, (15, 11), 6                                           # how soft the edge of a shadow is; where the hand's shadow falls on the face, and how soft
WRIST, ELBOW = (366, 540, 1040), (448, 800, 1130)                               # in the picture, and how far
FINGERS = [(1, 14, 14, 8), (0, 12, 16, 9), (0, 15, 18, 10), (-1, 20, 22, 12)]
THUMB = [(.52, .74, .42), (.18, .92, .36), (-.02, .98, .20), (-.72, .1, .68)]
rgb = lambda h: np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)]) / 255
smooth = lambda v: (lambda t: t * t * (3 - 2 * t))(np.clip(v, 0, 1))
spot = lambda x, y, z: A((x - C[0]) / F * z, -(y - C[1]) / F * z, z)
DONE = {}
def arm(name):
    """-> colours and cover of the hand and its sleeve, the size of the picture"""
    if name in DONE: return DONE[name]
    S = Solid(); y = unit(A(-.62, .78, .08)); M = frame(y, A(.12, .10, -.99)); at = spot(*WRIST); eye = A([1, 0, 0], [0, 1, 0], [0, 0, -1]); el = spot(*ELBOW)
    D = eye @ M @ np.diag([-1, 1, 1]); ha = hand(S, FINGERS, THUMB, slim=1.0, long=.88, nail=1.05, arm=D.T @ (el - at)); w = place(S, 0, M, at, 1.04, True); side(name, w, ha, F, C, True)
    way = el - at; a, b = at + way * .02, at + way * 1.25
    S.group(5); S.add('S', a, frame(b - a, A(0, 1, 0)), (56, 128, np.linalg.norm(b - a), 3, 6, 5, .8, 2.0))
    S.group(6); S.add('S', a - unit(way) * 5, frame(way, A(0, 1, 0)), (57, 63, 20, 4, .8, 5, .2, 0))
    d = carve(S, W, H, F, C, [at + A(*LAMP) * 1500], K); z, n, m, mat, fold = d[..., 0], d[..., 1:4], d[..., 6] > 0, d[..., 7].astype(int), d[..., 8]
    lit = (n * unit(A(*LAMP))).sum(-1); form = smooth((lit - .10 + (EDGE - .16) / 2) / EDGE); s = 1 - form * N.gaussian_filter(d[..., 9], 2.4); c = np.zeros(z.shape + (3,)); L = LOOK[name]
    for q, h in {1: SKIN, 2: L['nail'], 5: L['robe'], 6: L['hem']}.items(): c[mat == q] = rgb(h)
    yy, xx = np.mgrid[0:H * K, 0:W * K]; silk = .5 + .5 * np.sin((yy * .93 + xx * .22) * 2 * math.pi / 7); cl = (mat == 5) | (mat == 6); c[cl] *= (.90 + .14 * silk[cl])[:, None]
    c[(mat == 5) & (n[..., 2] > -.02)] = rgb(L['lining'])
    out = c * (1 - s[..., None] * (1 - DARK)); skin = ((mat == 1) * 4 * s * (1 - s))[..., None]; out = out * (1 - skin * .30) + c * np.array([.90, .50, .46]) * skin * .30
    out *= (.88 + .12 * np.clip(fold * 1.8, 0, 1))[..., None]; shine = smooth((lit - .80) / .16) * (mat == 2); out = out + (1 - out) * shine[..., None] * .6
    # ink: where something stands before something else, and where two fingers meet
    zz = np.where(m, z, 1e5); g = d[..., 6]; r = 3; near = N.minimum_filter(zz, footprint=np.hypot(*np.mgrid[-r:r + 1, -r:r + 1]) <= r); gap = np.where(mat == 2, 60, 5.5); edge = (zz - near > gap) & (zz < 1e5) | (m & (fold < .12) & (mat == 1)) | (~m & (near < 1e5))
    turn = N.maximum_filter(mat, 3) != N.minimum_filter(mat, 3); edge |= turn & m & ((mat == 2) | (mat == 6)); ink = N.gaussian_filter(edge * 1., .8)[..., None]; out = out * (1 - ink) + INK * ink; al = np.maximum(m, edge) * 1.
    q = lambda v: v.reshape(H, K, W, K, -1).mean((1, 3)); pa = q(al[..., None]); o = np.concatenate([q(out * al[..., None]) / np.maximum(pa, 1e-5), pa], -1); DONE[name] = np.clip(o, 0, 1); return DONE[name]
def cover(name, im):
    """the hand before the mouth, and its shadow on the face"""
    h = arm(name); a = np.asarray(im.convert('RGBA'), float) / 255; own = h[..., 3]; sh = N.gaussian_filter(N.shift(own, (SHADOW[1], SHADOW[0]), order=1), SOFT) * (1 - own); c = a[..., :3] * (1 - (sh * .85)[..., None] * (1 - DARK))
    A_ = own + a[..., 3] * (1 - own); c = (h[..., :3] * own[..., None] + c * (a[..., 3] * (1 - own))[..., None]) / np.maximum(A_, 1e-5)[..., None]; return Image.fromarray((np.dstack([np.clip(c, 0, 1), A_]) * 255 + .5).astype(np.uint8))
def bare(name, im):
    """the map of the hair: no hair where the hand is"""
    a = np.asarray(im.convert('RGBA')).copy(); own = arm(name)[..., 3] > .1; a[own] = (0, 0, 0, 255); return Image.fromarray(a)
if __name__ == '__main__':
    import relief
    o = Image.new('RGB', (4 * W, H), (60, 66, 110))
    for i, n in enumerate(LOOK):
        ims = relief.paint(n)[1]
        for j, s in enumerate((0, 2)): o.paste(ims[s], ((2 * i + j) * W, 0), ims[s])
    o.save(sys.argv[1])
