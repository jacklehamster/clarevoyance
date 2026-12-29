"""poppet.py - the doll of Clare (chapter 9; the user: "l'une d'elles tient la poupée, et met une aiguille dedans ou la serre, et Clare tombe").
Cloth, wool and two buttons, made of solids like the hands that hold it (lit/hands.py), under the lamp of the faces: nothing is shaded by hand.

  poppet.py OUT [name ...]     pin_r_a pin_r_b pin_r_c (the red twin: the needle near, the needle in, the doll squeezed), pin_b_*, poppet (Clare holds it, after)
"""
import math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, HERE + '/lit']
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as N
from hands import Solid, hand, place, carve, side, frame, unit, A, rot
K, F, INK = 2, 1100, np.array([18, 8, 32]) / 255
LAMP, DARK, EDGE = (-.70, .44, -.56), np.array([.64, .54, .72]), .34
SKIN, NAIL, ROBE, HEM, CLOTH, WOOL, COAT, DRESS, BUTTON, STEEL, SHOE, GEM = 1, 2, 5, 6, 10, 11, 12, 13, 14, 15, 16, 17
DOLL = {CLOTH: '#f3dcc0', WOOL: '#d8571c', COAT: '#2f62c4', DRESS: '#efe2c6', BUTTON: '#17131f', STEEL: '#ffe9a8', SHOE: '#5a3424', GEM: '#8fe0ff'}
TWIN = dict(r={SKIN: '#fffafa', NAIL: '#d81e34', ROBE: '#c01c34', HEM: '#ffd9c8'}, b={SKIN: '#fffafa', NAIL: '#d81e34', ROBE: '#2a2142', HEM: '#f04454'}, clare={SKIN: '#ffd9bd', NAIL: '#f7c0ac', ROBE: '#2f5cb8', HEM: '#e8c060'})
rgb = lambda h: np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)]) / 255
smooth = lambda v: (lambda t: t * t * (3 - 2 * t))(np.clip(v, 0, 1))
def doll(S, at, M, tight=0):
    """M: its own x (its left), y (up), z (its front), as we see them; `at`: the middle of its waist, for the camera; tight: how hard it is held"""
    start = len(S.g); w = 1 - .42 * tight; up = 14 * tight
    S.group(COAT, -1, 6); S.bone((0, 46 + up, 0), (0, 2, 0), 17 + 5 * tight, 24 * w, flat=.82, k=6); S.bone((0, 2, 0), (0, -58, 0), 24 * w, 36, flat=.84, k=8)
    for q in (-1, 1): S.group(COAT, -1, 4); S.bone((q * 17, 40 + up, 2), (q * (48 - 4 * tight), 12 + 52 * tight, 10), 9, 11.5, k=4); S.group(CLOTH); S.add('E', (q * (53 - 3 * tight), 7 + 62 * tight, 11), np.eye(3), (9.5, 10, 9))
    S.group(DRESS, -1, 3); S.bone((0, 42 + up, 8), (0, -56, 15), 8, 17, flat=.9, k=3)
    for q in (-1, 1): S.group(CLOTH, -1, 3); S.bone((q * 13, -56, 0), (q * 16, -92, 4), 9, 8.5, k=2); S.group(SHOE); S.add('E', (q * 17, -100, 9), np.eye(3), (10, 9, 15))
    y = 90 + up; S.group(CLOTH, -1, 4); S.add('E', (0, y, 0), np.eye(3), (41, 41, 35)); S.bone((0, y - 34, 0), (0, y - 50, 0), 11, 13, k=5)
    S.group(WOOL, -1, 3); S.add('E', (0, y + 9, -9), np.eye(3), (46, 44, 37))
    for i in range(7): x = -30 + i * 10; S.bone((x * .35, y + 45, 10), (x * 1.06, y + 15 - 2 * (i % 2), 31 - abs(x) * .30), 7.5, 5.2, k=2)
    for q in (-1, 1):
        for i in range(3): S.bone((q * (34 + 3 * i), y + 18, 12 - 11 * i), (q * (41 + 5 * i), y - 46 - 5 * i, 8 - 12 * i), 9, 6.5, k=2)
    S.group(WOOL, -1, 1.5)
    for i in range(7): S.add('E', (-29 + 2.2 * (i % 2) * 2, y - 32 - i * 10.5, 25 + i * .8), rot('z', 26 * (1 if i % 2 else -1)), (8.4 - .35 * i, 7.4, 7))
    S.group(GEM); S.add('E', (-28, y - 104, 31), np.eye(3), (5.5, 4, 5)); S.add('E', (0, y - 44, 17), np.eye(3), (5.5, 5.5, 4))
    for q in (-1, 1): S.group(BUTTON); S.add('E', (q * 15.5, y + 1, 32.5), rot('y', q * 18), (8.2, 8.2, 3.2))
    w_ = place(S, start, M, at, 1.0); return lambda x, yy, z=0: w_((x, yy + (y - 90 if yy > 30 else 0), z))
GRIP = [(2, 58, 78, 48), (0, 62, 80, 50), (-1, 66, 82, 50), (-3, 70, 84, 48)]; TIGHT = [(1, 68, 92, 58), (0, 74, 94, 60), (0, 78, 96, 60), (-1, 82, 96, 56)]
def sleeve(S, at, el, r=(50, 122)):
    way = el - at; a, b = at + way * .10, at + way * 1.3; S.group(ROBE); S.add('S', a, frame(b - a, A(0, 1, 0)), (r[0], r[1], np.linalg.norm(b - a), 3, 6, 5, .8, 2.0)); S.group(HEM); S.add('S', a - unit(way) * 5, frame(way, A(0, 1, 0)), (r[0] + 1, r[0] + 7, 20, 4, .8, 5, .2, 0))
def scene(name, who, state, W, H, C, z=1040, held=(170, 470), tilt=-7, needle=True, zoom=1):
    spot = lambda x, y, z: A((x - C[0]) / (F * zoom) * z, -(y - C[1]) / (F * zoom) * z, z); eye = A([1, 0, 0], [0, 1, 0], [0, 0, -1]); S = Solid(); FF = F * zoom
    tight = state == 'c'; T = rot('z', tilt) @ rot('y', 8 if state != 'c' else -4); waist = spot(*held, z); D = doll(S, waist, T, 1.0 if tight else 0)
    # the fist round it: its right hand, the thumb up, the palm to the right of the picture
    up = T @ A(0, 1, 0); y = unit(A(-.46, 0, .89) - up * np.dot(A(-.46, 0, .89), up)); zz = np.cross(up, y); M = np.stack([up, y, zz], 1); n = len(S.g)
    at = waist - eye @ (M @ A(18, 62, 30)); el = at + A(150, -230, 170); arm = (eye @ M).T @ (el - at)
    h = hand(S, TIGHT if tight else GRIP, [(.42, .78, .46), (.02, .80, .60), (-.10, .10, .99), (-.80, .05, -.2)], slim=.98, long=.92, nail=1.0, arm=unit(arm) * 150); w = place(S, n, M, at, 1.0); side(name + ' fist', w, h, FF, C, False); sleeve(S, at, el)
    if needle and not tight:   # the other one, with the needle
        goal = D(5, 28, 22); far = 62 if state == 'a' else 8; way = unit(A(-.93, -.16, .22)); tip = goal - way * far + (way * 16 if state == 'b' else 0); pinch = tip - way * 104
        M2 = frame(unit(A(-.80, .36, .30)), unit(A(-.30, -.66, .50))); thumb = [(.30, .60, .74), (-.10, .86, .50), (-.20, .72, .66), (0, .66, -.72)]; n = len(S.g); hh = Solid(); j = hand(hh, [(3, 55, 60, 22), (0, 58, 66, 34), (-3, 64, 72, 40), (-7, 70, 76, 42)], thumb, slim=.98, long=.92, nail=1.05)
        meet = (np.array(j['tips'][0]) + np.array(j['thumb'][3])) / 2; D2 = eye @ M2 @ np.diag([-1, 1, 1]); at2 = pinch - D2 @ meet; el2 = at2 + A(130, -250, 60); j = hand(S, [(3, 55, 60, 22), (0, 58, 66, 34), (-3, 64, 72, 40), (-7, 70, 76, 42)], thumb, slim=.98, long=.92, nail=1.05, arm=unit(D2.T @ (el2 - at2)) * 150)
        w = place(S, n, M2, at2, 1.0, True); side(name + ' needle', w, j, FF, C, True); sleeve(S, at2, el2); S.group(STEEL); a = pinch - way * 46; S.add('C', a, frame(tip - a, A(0, 0, 1)), (2.9, .7, np.linalg.norm(tip - a), 1)); S.add('E', a, frame(way, A(0, 0, 1)), (5.4, 8, 2.6))
    d = carve(S, W, H, FF, C, [waist + A(*LAMP) * 1500], K); zb, nn, m, mat, fold = d[..., 0], d[..., 1:4], d[..., 6] > 0, d[..., 7].astype(int), d[..., 8]; L = {**DOLL, **TWIN[who]}
    lit = (nn * unit(A(*LAMP))).sum(-1); form = smooth((lit - .10 + (EDGE - .16) / 2) / EDGE); s = 1 - form * N.gaussian_filter(d[..., 9], 2.4); c = np.zeros(zb.shape + (3,))
    for q, v in L.items(): c[mat == q] = rgb(v)
    yy, xx = np.mgrid[0:H * K, 0:W * K]; silk = .5 + .5 * np.sin((yy * .93 + xx * .22) * 2 * math.pi / 7); weave = .5 + .25 * np.sin(xx * 2 * math.pi / 8) * np.sin(yy * 2 * math.pi / 8) + .25 * np.sin((xx + yy) * 2 * math.pi / 8); wool = .5 + .5 * np.sin((xx * .92 + np.sin(yy * .05) * 9) * 2 * math.pi / 9)
    for q, t, a in ((ROBE, silk, .14), (HEM, silk, .12), (COAT, weave, .30), (DRESS, weave, .18), (CLOTH, weave, .13), (WOOL, wool, .36)): c[mat == q] *= (1 - a * .6 + a * t[mat == q])[:, None]
    out = c * (1 - s[..., None] * (1 - DARK)); skin = ((mat == SKIN) * 4 * s * (1 - s))[..., None]; out = out * (1 - skin * .30) + c * A(.90, .50, .46) * skin * .30; shine = smooth((lit - .80) / .16) * ((mat == NAIL) | (mat == BUTTON) | (mat == STEEL) | (mat == GEM)); out = out + (1 - out) * shine[..., None] * .7
    zz = np.where(m, zb, 1e5); r = 3; near = N.minimum_filter(zz, footprint=np.hypot(*np.mgrid[-r:r + 1, -r:r + 1]) <= r); gap = np.where(mat == NAIL, 60, 5.5); edge = (zz - near > gap) & (zz < 1e5) | (m & (fold < .12) & (mat == SKIN)) | (~m & (near < 1e5))
    turn = N.maximum_filter(mat, 3) != N.minimum_filter(mat, 3); edge |= turn & m & (mat != SKIN) & (mat != STEEL); ink = N.gaussian_filter(edge * 1., .8)[..., None]; out = out * (1 - ink) + INK * ink; al = np.maximum(m, edge) * 1.
    # its stitches: they lie on it, wherever it is seen
    pic = Image.fromarray((np.clip(out, 0, 1) * 255).astype(np.uint8)); dr = ImageDraw.Draw(pic); P = lambda x, y, z: (lambda p: (float((p[0] / p[2] * FF + C[0]) * K), float((-p[1] / p[2] * FF + C[1]) * K)))(D(x, y, z)); on = lambda x, y, z: (lambda q: 0 <= int(q[0]) < W * K and 0 <= int(q[1]) < H * K and mat[int(q[1]), int(q[0])] in (CLOTH, BUTTON, COAT, DRESS))(P(x, y, z))
    def stitch(a, b, col, wd):
        if on(*a) and on(*b): dr.line([P(*a), P(*b)], fill=col, width=wd)
    face = lambda x, y: 35 * math.sqrt(max(.05, 1 - (x / 41) ** 2 - ((y - 90) / 41) ** 2)) + 1
    for q in (-1, 1): X = q * 15.5; [stitch((X - 4, 91 - 4 * v, 36), (X + 4, 91 + 4 * v, 36), '#d8cbb0', 4) for v in (-1, 1)]
    ms = [(-13 + 26 * i / 6, 71 + (3.2 * ((i - 3) / 3) ** 2 if not tight else -3.0 * ((i - 3) / 3) ** 2)) for i in range(7)]
    for a, b in zip(ms, ms[1:]): stitch((*a, face(*a)), (*b, face(*b)), '#8c1c28', 5)
    for x, y in ms[::1]: stitch((x, y - 3.4, face(x, y)), (x, y + 3.4, face(x, y)), '#8c1c28', 4)
    for i in range(4): x, y = -28 + i * 2.6, 84 - i * 4.4; stitch((x - 3, y - 1.4, face(x, y)), (x + 3, y + 1.4, face(x, y)), '#a83c34', 4)   # the scar of last winter
    out = np.asarray(pic, float) / 255; q = lambda v: v.reshape(H, K, W, K, -1).mean((1, 3)); pa = q(al[..., None]); o = np.concatenate([q(out * al[..., None]) / np.maximum(pa, 1e-5), pa], -1); return Image.fromarray((np.clip(o, 0, 1) * 255 + .5).astype(np.uint8))
def deck(W, H):
    """the planks of the bridge, at night, far below the doll"""
    y, x = np.mgrid[0:H, 0:W]; n = N.gaussian_filter1d(np.random.default_rng(9).random((H, W)), 60, axis=1); n = (n - n.min()) / (n.max() - n.min()); p = (y * .96 + x * .06) / 92; g = np.abs(p - np.round(p)); c = np.array([.20, .085, .105]) * (.55 + .5 * n)[..., None] * (.75 + .25 * smooth(g * 14))[..., None]; far = np.hypot((x - W * .46) / W, (y - H * .42) / H); return Image.fromarray((np.clip(c * (1.55 - 2.0 * far)[..., None], .012, 1) * 255).astype(np.uint8)).filter(__import__('PIL.ImageFilter', fromlist=['x']).GaussianBlur(2))
def make(name):
    if name == 'poppet': im = deck(960, 688).convert('RGBA'); q = scene(name, 'clare', 'a', 960, 688, (480, 344), held=(470, 430), tilt=5, needle=False, zoom=1.75); sh = Image.new('RGBA', im.size, (4, 0, 8, 0)); sh.putalpha(q.getchannel('A').point(lambda v: int(v * .6))); im.alpha_composite(sh.filter(__import__('PIL.ImageFilter', fromlist=['x']).GaussianBlur(16)), (0, 0)); im.alpha_composite(q); return im
    _, who, state = name.split('_'); return scene(name, who, state, 600, 680, (300, 340))
NAMES = ['pin_r_a', 'pin_r_b', 'pin_r_c', 'pin_b_a', 'pin_b_b', 'pin_b_c', 'poppet']
if __name__ == '__main__':
    for n in sys.argv[2:] or NAMES: f = f'{sys.argv[1]}/arc_{n}.png'; im = make(n); (im.convert('RGB') if n == 'poppet' else im).quantize(255, method=Image.Quantize.FASTOCTREE if n != 'poppet' else Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE).save(f, optimize=True); print(f, os.path.getsize(f))
