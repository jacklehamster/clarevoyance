"""relief.py - the portraits of the dialogues under one real light (`make faces`).

faces.py draws each person flat. Here the drawing becomes a relief (skull, nose, sockets, lips, locks, neck, clothes: a cushion
is blown up under each outline, and the nose and the sockets are carved in it), and the shadow is computed on that relief: what
turns away from the light, and what something else hides from it (the fringe on the brow, the nose on the cheek, the jaw on
the neck). Nobody paints a shadow by hand. The two people who speak stand on each side of the screen: the light is between them.
What a person hides is in the shadow: frost in the hair of Desiris, stars in Mochi, and the next second beside Clare.
The modern world (gown, wheel, cashier: MODERN) keeps its own faces, untouched.

  relief.py [name ...]        paint into art/solstice (default: all)
  relief.py --look OUT name   the calm face, its shadow and its relief, to look at
"""
import sys, math, random, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import faces as base
from faces import *
from PIL import ImageDraw, ImageFilter
from scipy import ndimage as N, sparse
from scipy.sparse.linalg import spsolve

YY, XX = np.mgrid[0:H, 0:W].astype(float)
def smooth(v): v = np.clip(v, 0, 1); return v * v * (3 - 2 * v)
def blob(x, y, a, b, soft=.35): return np.clip((1 + soft - np.hypot((XX - x) / a, (YY - y) / b)) / soft, 0, 1)
def smooth(v): v = np.clip(v, 0, 1); return v * v * (3 - 2 * v)
def rim(al, dx, dy, r=2.0): a = N.gaussian_filter(al, r); return np.clip(a - N.shift(a, (dy, dx), order=1, mode='constant'), 0, 1) * (al > .5)
def frost(seed, roots, n):
    im = Image.new('L', (2 * W, 2 * H)); d = ImageDraw.Draw(im); r = random.Random(seed)
    def go(x, y, a, l, w):
        if l < 9: return
        for k in range(int(l / 7)):
            X, Y = x + 7 * math.cos(a), y + 7 * math.sin(a); d.line([2 * x, 2 * y, 2 * X, 2 * Y], fill=int(120 + 110 * min(1, l / 90)), width=max(1, int(w))); x, y = X, Y; a += r.uniform(-.05, .05)
            if k % 2: [go(x, y, a + q * 1.05, l * .36 * (1 - k * 7 / l * .7), w * .6) for q in (-1, 1)]
    for x, y, a, l in roots: go(x, y, a, l, 4)
    return np.asarray(im.resize((W, H), Image.LANCZOS), float) / 255
def stars():
    im = Image.new('L', (2 * W, 2 * H)); d = ImageDraw.Draw(im); r = random.Random(8)
    for _ in range(90):
        x, y, s = r.uniform(300, 600) * 2, r.uniform(20, 680) * 2, r.choice((2, 2, 3, 3, 9))
        if s < 9: d.ellipse([x - s, y - s, x + s, y + s], fill=230)
        else: d.polygon([(x, y - 16), (x + 3, y - 3), (x + 16, y), (x + 3, y + 3), (x, y + 16), (x - 3, y + 3), (x - 16, y), (x - 3, y - 3)], fill=255)
    return np.asarray(im.resize((W, H), Image.LANCZOS), float) / 255

# The look of each one. Nobody here is innocent: heavy lids, the inner corner low, the outer one high, the iris bitten by the lid.
#   tall: height of the eye; slant: outer corner up; open: how far the lid goes up; low: how far the lower lid does; lid: the inner end hangs; brow: its inner end comes down; iris: its size
GAZE = dict(skiv=dict(tall=.84, slant=7, open=.80, low=.16, lid=-.18, brow=5, iris=.94), captain=dict(tall=.94, slant=5, open=.80, low=.18, lid=-.20, brow=8, iris=.90), wick=dict(tall=.92, slant=0, open=.82, low=.10, lid=.05, brow=0, iris=.96),
            mercer=dict(tall=.80, slant=6, open=.70, low=.16, lid=-.16, brow=3, iris=.94), clare=dict(tall=.84, slant=5, open=.88, low=.10, lid=-.12, brow=4, iris=.96), desiris=dict(tall=.80, slant=6, open=.80, low=.14, lid=-.16, brow=6, iris=.92), king=dict(tall=.92, slant=7, open=.84, low=.20, lid=-.22, brow=8, iris=.90),
            cat=dict(tall=1, slant=4, open=.58, low=.12, lid=-.16, brow=0, iris=.92), hiri=dict(tall=.86, slant=7, open=.84, low=.16, lid=-.18, brow=5, iris=.90), spirolo=dict(tall=.92, slant=4, open=.80, low=.16, lid=-.22, brow=7, iris=.80),
            amblico=dict(tall=.82, slant=7, open=.78, low=.16, lid=-.20, brow=8, iris=.92), seam=dict(tall=.80, slant=8, open=.74, low=.16, lid=-.18, brow=8, iris=.88), mad=dict(tall=.96, slant=5, open=.92, low=.16, lid=-.24, brow=10, iris=.70), man=dict(tall=1, slant=3, open=.84, low=.14, lid=-.14, brow=5, iris=.94))
TENDER = dict(surprised=.35, fear=.3, tears=.3, sad=.4, worried=.45, smile=.75, tired=.7, shut=.5)      # what is felt comes first
def stare(name, x, e):
    g = GAZE.get(name)
    if not g: return e
    k = TENDER.get(x, 1); wide = e['open'] > .06; return dict(e, open=e['open'] * (1 - (1 - g['open']) * k) if wide else e['open'], low=e['low'] + g['low'] * k, lid=e['lid'] + g['lid'] * k, inner=e['inner'] - g['brow'] * k, outer=e['outer'] + g['brow'] * .6 * k, drop=e['drop'] + g['brow'] * .5 * k, iris=e['iris'] * (1 - (1 - g['iris']) * k))
FACE_POLY = {}; STAGE = ['back']; IRIS = {}; NOW = ['']; TURN = dict(skiv=-3, captain=2, wick=4, mercer=3, clare=-3, desiris=4, king=2, hiri=2, spirolo=5, amblico=4, mad=3, man=3, dollr=-2, dollb=-2)
# where the light comes from, everyone being drawn looking to the right: right, down, towards us
LAMP = dict(skiv=(.80, -.36, .46), captain=(.74, -.48, .56), wick=(.70, -.38, .66), mercer=(.80, -.10, .52), clare=(.76, -.46, .52), desiris=(.84, -.34, .44), king=(.13, -.82, .43), cat=(.80, -.40, .46), hiri=(.62, -.62, .50), spirolo=(.82, -.36, .46),
            dollr=(.70, -.44, .56), dollb=(.70, -.44, .56), amblico=(.84, -.32, .40), seam=(.40, -.66, .60), mad=(.42, .70, .52), man=(.80, -.42, .42))      # Dr. Mad is lit from below, by what he brews
GLOBE = dict(guard=(300, 300, 150))     # he is a lantern: the light is his own head
# what is left of the colours in the shadow
DARK = dict(skiv=(.56, .44, .66), captain=(.48, .46, .64), wick=(.66, .52, .56), mercer=(.52, .46, .68), clare=(.66, .58, .74), desiris=(.58, .61, .86), king=(.47, .37, .48), cat=(.54, .52, .78), hiri=(.60, .48, .56), spirolo=(.46, .60, .70), dollr=(.64, .54, .72), dollb=(.64, .54, .72),
            amblico=(.50, .44, .70), seam=(.62, .50, .60), mad=(.52, .58, .62), man=(.55, .44, .60), guard=(.42, .38, .60))
BACK_LIGHT = dict(skiv=(1., .25, .6), captain=(1., .42, .12), wick=(1., .62, .22), mercer=(.55, .65, 1.), clare=(.25, .55, 1.), desiris=(.4, .8, 1.1), king=(.9, .28, .12), cat=(.2, .8, .6), hiri=(1., .5, .15), spirolo=(.2, .9, .7), dollr=(.9, .2, .3), dollb=(.9, .2, .3), amblico=(.6, .25, 1.), seam=(.9, .5, .2), mad=(.3, .9, .5), man=(.9, .15, .2), guard=(0, 0, 0))
for d_ in (GAZE, TURN, LAMP, DARK, BACK_LIGHT): d_['kingbare'] = d_['king']      # the same man, once his crown has fallen
for n_, g_ in base.kings.P7.items():      # the portraits of the long gallery: one chandelier for all of them, and their own colour behind
    LAMP[n_] = (.62, -.62, .50); DARK[n_] = (.52, .44, .56); q_ = [int(g_['coat'][0][i:i + 2], 16) / 255 for i in (1, 3, 5)]; BACK_LIGHT[n_] = tuple(1.1 * v / max(q_) * (.35 + .65 * v / max(q_)) for v in q_)
_G = lambda **k: dict(dict(tall=1, slant=0, open=.88, low=.10, lid=-.05, brow=3, iris=.95), **k)
GAZE.update(glut=_G(slant=-3, open=.80, brow=0), waltz=_G(tall=.88, slant=4, open=.80, low=.14), coward=_G(tall=1.06, slant=-5, open=1, low=0, lid=.12, brow=-5), spouse=_G(tall=.92, slant=3, brow=8), consort=_G(tall=.90, slant=4, brow=7), pip=_G(open=1, low=0, lid=.05, brow=-2), iron=_G(tall=.82, slant=4, open=.76, low=.20, lid=-.20, brow=8), lampman=_G(tall=.82, slant=-5, open=.80, low=.16, lid=.14, brow=-4, iris=.94))
for d_ in (TURN, LAMP, DARK, BACK_LIGHT): d_.update(slyr=d_['dollr'], slyb=d_['dollb'])
EDGE_FORM, EDGE_CAST, EDGE_FAR = .34, 2.2, .11      # how soft the edge of a shadow is: on what turns, on what is hidden, and more so far from what hides it
C = dict(face='#ff0000', front='#00ff00', back='#0000ff', neck='#ffff00', cloth='#ff00ff')
o_cloth, o_head, o_neck, o_rib, o_eye, o_fill, o_paint = base.cloth, base.head, base.neck, base.rib, base.eye, base.fill, base.paint
idm = lambda: LAYER[0] == 'id'
def tag(d, k): return f'<path d="{d}" style="fill:{C[k]};stroke:{C[k]};stroke-width:1.5"/>'
def cloth(d, c, c2=None, shade='', lw=2.4):          # no painted shade any more: there is only one light
    if idm(): return tag(d, 'neck' if c in SKINS else 'front' if STAGE[0] == 'front' and NOW[0] != 'king' else 'cloth')
    return o_cloth(d, c, c2, shade if REAL[0] else '', lw)
SKINS = ('#fbeaf0', '#ffe3cc', '#e8b48a', '#dc9a66', '#fffafa', '#f6e4ee', '#fdf3ea', '#f0dcc0', '#f8e2d6', '#e6b795', '#f2cdb0')
def rib(p, w, pal, rnd, kind='taper'):
    if idm(): return tag(outline(across(bez(p), lambda t: w / 2 * SHAPE[kind](t))), STAGE[0])
    return o_rib(p, w, pal, rnd, kind)
def neck(m, w=0): return o_neck(m, w) if REAL[0] else cloth(f'M{262-w},388 C{262-w},430 {258-w},456 {236-w},478 L300,560 L{366+w},482 C{346+w},462 {342+w},440 {342+w},404Z', m['skin'], m['sk2'])
def head(m, e, talk):
    if REAL[0]: return o_head(m, e, talk)
    FACE_POLY[NOW[0]] = m['face']; IRIS[NOW[0]] = m['iris']
    if idm(): STAGE[0] = 'front'; return tag(B(m['face'], True), 'face') + (m.get('beard', '') + m.get('lip_over', '')).replace(C['back'], C['front'])
    g = GAZE.get(NOW[0], dict(tall=1, slant=0)); m = dict(m, undero=0, eh=m['eh'] * g['tall'], slant=m['slant'] + g['slant']); s = o_head(m, e, talk); return s.replace('opacity=".48"', 'opacity=".10"', 1)
def eye(m, far, e): return '' if idm() else o_eye(m, far, e)
def fill(d, c, x=''):
    if idm() and c == '#f2e6d2': STAGE[0] = 'front'; return tag(d, 'face')
    return o_fill(d, c, x)
for k, v in dict(cloth=cloth, rib=rib, neck=neck, head=head, eye=eye, fill=fill).items(): setattr(base, k, v)
base.CSS['id'] = base.CSS['map']
def poly(name):
    q = [(304,196),(376,196),(422,236),(436,300),(452,330),(464,352),(458,378),(436,424),(376,442),(304,442),(232,442),(172,424),(150,378),(144,352),(156,330),(172,300),(186,236),(232,196),(304,196)] if name == 'cat' else FACE_POLY[name]
    a = math.radians(TURN.get(name, 0)); return [(300 + (x - 300) * math.cos(a) - (y - 430) * math.sin(a), 430 + (x - 300) * math.sin(a) + (y - 430) * math.cos(a)) for x, y in bez(q)]
px = lambda name, x, y: ((x - VX) * ZOOM, (y - VY - HEAD.get(name, 0)) * ZOOM)
def swell(m, k=4):
    """a cushion on any outline: a disc gives a ball"""
    h, w = m.shape; s = N.zoom(m.astype(float), 1 / k, order=1) > .5; s[0] = s[:, 0] = s[:, -1] = 0; n = int(s.sum())
    s = np.pad(s, ((0, 60), (0, 0)), mode='edge'); s[-1] = 0; n = int(s.sum()); idx = -np.ones(s.shape, int); idx[s] = np.arange(n); ys, xs = np.nonzero(s); r, c, v = [np.arange(n)], [np.arange(n)], [np.full(n, 4.)]
    for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0)): j = idx[ys + dy, xs + dx]; g = j >= 0; r.append(np.nonzero(g)[0]); c.append(j[g]); v.append(np.full(g.sum(), -1.))
    u = np.zeros(s.shape); u[s] = spsolve(sparse.csc_matrix((np.concatenate(v), (np.concatenate(r), np.concatenate(c))), (n, n)), np.full(n, 4.)); u = u[:-60]
    u = N.zoom(u, (h / u.shape[0], w / u.shape[1]), order=1) * k * k; return np.sqrt(np.maximum(N.gaussian_filter(u, k * .8), 0)) * m
def bump(x, y, a, b, t=0): c, s = math.cos(t), math.sin(t); X, Y = XX - x, YY - y; return np.exp(-(((X * c + Y * s) / a) ** 2 + ((Y * c - X * s) / b) ** 2))
KIDS = ('dollr', 'dollb', 'slyr', 'slyb'); MEN = ('glut', 'coward', 'spouse', 'king', 'kingbare', 'hiri', 'spirolo', 'amblico', 'mad', 'man', 'captain')
def features(name):
    P_ = lambda x, y: px(name, *((x, y) if name == 'cat' else turned(name, x, y))); z = 0
    if name == 'cat':
        for x, y, a, b, h in ((286, 390, 44, 38, 17), (330, 390, 42, 38, 17), (308, 374, 26, 24, 12), (306, 330, 24, 60, 12), (236, 318, 46, 30, -9), (368, 318, 46, 30, -9)): z = z + h * bump(*P_(x, y), a, b)
        return z
    for x, y, a, b, h in ((262, 322, 40, 24, -13), (357, 320, 30, 24, -13), (300, 288, 80, 15, 5), (256, 356, 34, 22, 8), (370, 354, 20, 22, 8), (319, 395, 30, 24, 8), (319, 409, 24, 5, -4), (318, 424, 24, 13, 9)): z = z + h * bump(*P_(x, y), a, b)
    if name in KIDS: return z * .8 + 9 * bump(*P_(320, 368), 13, 11) + 7 * bump(*P_(250, 384), 40, 30) + 7 * bump(*P_(380, 384), 30, 28)      # a button of a nose, and cheeks
    (x0, y0), (x1, y1) = P_(318, 306), P_(*((334, 367) if name in MEN else (329, 362))); t = np.clip((YY - y0) / (y1 - y0), 0, 1); mid = x0 + (x1 - x0) * t; wide = 8 + 7 * t ** 2; big = 1.2 if name in MEN else 1
    ridge = (5 + 27 * t ** 1.2) * big * np.exp(-((XX - mid) / wide) ** 2) * smooth((YY - y0 + 22) / 26) * smooth((y1 + 10 - YY) / 14); return z + ridge
def turned(name, x, y): a = math.radians(TURN.get(name, 0)); return 300 + (x - 300) * math.cos(a) - (y - 430) * math.sin(a), 430 + (x - 300) * math.sin(a) + (y - 430) * math.cos(a)
def relief(name, ident, al):
    a = np.asarray(ident.convert('RGBA'), int); r, g, b, o = [a[..., i] > 127 for i in range(4)]; front, back, neck_, cl = g & ~r & o, b & ~r & ~g & o, r & g & o, r & b & ~g & o; low = YY > px(name, 0, 496)[1]; cl, neck_ = (cl | neck_ & low, neck_ & ~low) if name == 'hiri' else (cl, neck_); black = o & ~r & ~g & ~b; thin = lambda m: N.binary_dilation(N.binary_opening(m, iterations=3), iterations=2) & m; cl, black = thin(cl), black if name == 'desiris' else thin(black)
    im = Image.new('L', (W, H)); ImageDraw.Draw(im).polygon([px(name, *p) for p in poly(name)], fill=255); face = np.asarray(im) > 127; front = front | back & face; back = back & ~face; brow_y = px(name, 0, 226 if name == 'king' else 215)[1]; top_ = (YY < brow_y) & (name == 'king'); seen = face & (r & ~g & ~b | black & ~top_)
    crown = (cl | black) & (YY < brow_y) & ~seen if name == 'king' else np.zeros_like(face); ears = cl & (YY < px(name, 0, 300)[1]) if name == 'cat' else np.zeros_like(face)
    body = (cl | black | neck_ | back) & ~crown & ~ears & ~seen & (YY > px(name, 0, 440)[1]); torso = N.binary_fill_holes(N.binary_closing(np.pad((cl | black | (front & (name not in base.kings.P7)) | (back & (name == 'cat'))) & ~crown & ~ears & ~seen & (YY > px(name, 0, 436)[1]), 12, mode='edge'), iterations=9)[12:-12, 12:-12] | neck_ & (YY > px(name, 0, 470)[1])) & al; torso = N.binary_opening(np.pad(torso, 9, mode='edge'), iterations=7)[9:-9, 9:-9]; neck_ |= N.binary_dilation(neck_, iterations=30) & face
    Z = np.full((H, W), -160.); near = lambda m: N.binary_dilation(m, iterations=2)
    zb = swell(back | face | front) * .35 - 70; zt = swell(torso) * .34 - 30; zn = swell(N.binary_closing(neck_, iterations=4)) * .9 - 34; zf = swell(face) * (.55 if name == 'cat' else .82) + 34
    Z = np.where(near(back), zb, Z); Z = np.where(neck_, np.maximum(zn, -60), Z); Z = np.where(torso & ~neck_ & ~(back & ~cl & ~black & (name != 'cat')), np.maximum(zt, np.where(neck_, zn + 5, -99)), Z); zf0 = zf; zf = zf + features(name) + 12 * N.gaussian_filter((black & face) * 1., 1) * (name == 'mad')
    lock = np.minimum(swell(front), 26); zh = np.maximum(np.where(face, zf0, -99), swell(face | front | crown) * .62 + 24); k = 0 if name == 'king' else smooth((YY - px(name, 0, 420)[1]) / 90); hair = np.maximum(zh * (1 - k) + (np.maximum(zt, -20) + 10) * k, np.where(torso, zt + 8, -99)) + 4 + lock * (.3 if name == 'king' else .55)
    Z = np.where(face & (seen | front | crown), zf, Z); Z = np.where(front, np.maximum(hair, Z + 3), Z); Z = np.where(ears, swell(ears) * .5 - 6, Z)
    if name not in ('king', 'cat', 'desiris'): Z = np.where(black & ~seen & ~torso, np.maximum(Z, zh + 12), Z)      # flowers, pins, earrings
    if name == 'mercer': h = N.binary_opening(cl, iterations=4) & (YY < px(name, 0, 250)[1]); Z = np.where(h, swell(h) * .55 + 84, Z)      # her hat, as wide as a table: the light goes under it
    if name == 'seam': Z = np.where(front & (YY < px(name, 0, 232)[1]), Z + 40, Z)      # the rim of her hat
    if name == 'king': Z = np.where(crown, N.gaussian_filter(np.maximum(zh, zf0), 6) + 92, Z)
    if name == 'desiris': d = black & (YY < px(name, 0, 230)[1]); Z = np.where(d, zh + 14, Z)
    void = (Z < -150) & al; i = N.distance_transform_edt((Z < -150), return_indices=True)[1]; Z = np.where(void, Z[tuple(i)], Z)
    return Z, dict(face=seen, hair=(front | back), front=front, crown=crown)
def shadow(name, Z, al, lum, hair):
    if name in GLOBE:
        x, y = px(name, *GLOBE[name][:2]); S = N.gaussian_filter(Z, 3); gy, gx = np.gradient(S); d = np.stack([x - XX, y - YY, GLOBE[name][2] - S]); far = np.sqrt((d ** 2).sum(0)); d = d / far; lit = (-gx * d[0] - gy * d[1] + d[2]) / np.sqrt(1 + gx ** 2 + gy ** 2)
        return 1 - smooth((lit * (260 / far) ** 1.4 - .15) / .7), lit
    L = np.array(LAMP[name]); L = L / np.linalg.norm(L); S = N.gaussian_filter(Z, 1.6); gy, gx = np.gradient(S); n = 1 / np.sqrt(1 + gx ** 2 + gy ** 2); lit = (-gx * L[0] - gy * L[1] + L[2]) * n
    grain = lum - N.gaussian_filter(lum, 5); lit = lit + hair * grain * 1.6; form = smooth((lit - .10 + (EDGE_FORM - .16) / 2) / EDGE_FORM)
    cast = np.zeros((H, W)); flat = math.hypot(L[0], L[1]); ux, uy, up = L[0] / flat, L[1] / flat, L[2] / flat; base_ = S + 2.5
    for t in np.concatenate([np.arange(3, 40, 1.5), np.arange(40, 230, 4)]):
        q = N.shift(Z, (-uy * t, -ux * t), order=1, cval=-160.); cast = np.maximum(cast, np.clip((q - base_ - up * t) / (1.2 + t * EDGE_FAR), 0, 1))
    cast = N.gaussian_filter(cast, EDGE_CAST); return 1 - form * (1 - cast), lit
GLOW = {}
def build(name):
    exprs, f = CAST[name]; CAST[name] = (exprs[:1], f); STAGE[0] = 'back'; NOW[0] = name; FACE_POLY.setdefault(name, [(300, 140), (405, 140), (405, 432), (300, 432), (195, 432), (195, 140), (300, 140)])
    try: plain = o_paint(name)[1][0]; ident = o_paint(name, 'id')[1][0]
    finally: CAST[name] = (exprs, f); STAGE[0] = 'back'
    if name not in RIGHT: ident, plain = [i.transpose(Image.FLIP_LEFT_RIGHT) for i in (ident, plain)]
    a = np.asarray(plain, float); al = a[..., 3] > 127; lum = (a[..., :3] @ [.3, .59, .11]) / 255; Z, parts = relief(name, ident, al); s, lit = shadow(name, Z, al, lum, parts['hair'])
    if name in GLOBE: im = Image.new('L', (W, H)); (x0, y0), (x1, y1) = px(name, 196, 118), px(name, 404, 436); ImageDraw.Draw(im).ellipse([x0, y0, x1, y1], fill=255); s = s * (1 - np.asarray(im.filter(ImageFilter.GaussianBlur(2)), float) / 255)
    return s, Z, parts, plain
def light(name, im):
    """the same shadow under every expression, and in the shadow what each one hides"""
    if name not in GLOW: GLOW[name] = build(name)
    s, Z, parts, _ = GLOW[name]; flip = name not in RIGHT; im = im.transpose(Image.FLIP_LEFT_RIGHT) if flip else im; a = np.asarray(im, float); c, al = a[..., :3] / 255, a[..., 3] / 255
    P_ = lambda x, y: px(name, *turned(name, x, y)); nx, fx, ey = (236, 368, 318) if name == 'cat' else (254, 361, 334) if name in KIDS else (254, 363, 318) if name == 'mad' else (264, 356, 322); e = np.maximum(blob(*P_(nx, ey), 60 if name == 'cat' else 42, 40 if name == 'cat' else 27, .5), blob(*P_(fx, ey), 60 if name == 'cat' else 38, 40 if name == 'cat' else 27, .5))
    mx, mn = c.max(-1), c.min(-1); pale = smooth((mn - .80) / .1); hue = c[..., 2] - c[..., 0] if name in ('clare', 'desiris') else c[..., 1] - c[..., 0] if name == 'cat' else (mx - mn - .42) * (c[..., 0] > .5)
    rgb1 = lambda k: np.array(rgb(IRIS[name][k])) / 255; near = lambda q: 1 - smooth((np.sqrt(((c - q) ** 2).sum(-1)) - .10) / .12)
    if name not in ('clare', 'desiris', 'king', 'kingbare', 'cat'): hue = 0 if name not in IRIS else .2 * np.maximum.reduce([near(rgb1(1) * (1 - t) + rgb1(2) * t) for t in (0, .25, .5, .75, 1)])
    keep = e * parts['face'] * np.clip(N.gaussian_filter(np.maximum(smooth((hue - .05) / .1) + 0 * mx, pale * (name == 'cat')), .8), 0, 1); dark = np.array(DARK[name])
    k = (s * (1 - keep * (.85 if name in ('king', 'cat', 'spirolo', 'seam', 'man', 'amblico', 'captain', 'kingbare') else .5)))[..., None]; out = c * (1 - k * (1 - dark)); skin = parts['face'][..., None] * (4 * s * (1 - s))[..., None]; out = out * (1 - skin * .35) + c * np.array([.86, .42, .38]) * skin * .35     # light that has gone through the skin
    back = rim(al, 5, 1, 1.6) * s; out = out + back[..., None] * np.array(BACK_LIGHT[name]) * .9
    if name == 'king': out = out + (keep * s)[..., None] * np.array([.55, .34, .02])
    if name == 'desiris': f = (.8 * FROST[:, ::-1] * s * (1 - parts['face']) * (al > .5))[..., None]; out = out * (1 - f) + f * np.array([.80, .95, 1])
    if name == 'cat': f = (STARS[:, ::-1] * s * (1 - e * parts['face']))[..., None]; out = out * (1 - f) + f * np.array([1, .96, .8])
    under = None
    if name == 'clare':
        lum = c @ [.3, .59, .11]; l, m = (N.shift(v, (-8, 78), order=1) for v in (lum, al)); on = m > .5; g = on & ~N.binary_erosion(on, iterations=4); ang = np.arctan2(YY - 330, XX - 378); l = N.gaussian_filter(l, .6); under = np.dstack([.05 + .30 * l, .13 + .52 * l, .40 + .50 * l, on * 1.])
        under[..., :3] = np.where((g & (np.sin(ang * 46) > -.3))[..., None], [.80, .92, 1], under[..., :3]); under[..., 3] *= smooth((594 - XX) / 60)
    if name == 'cat':
        hat = Image.new('L', (W, H)); d = ImageDraw.Draw(hat); d.polygon([(470, 236), (362, 60), (300, 6), (208, 0), (248, 44), (180, 236)], fill=255); d.ellipse([40, 196, 560, 268], fill=255); h = (np.asarray(hat.filter(ImageFilter.GaussianBlur(3)), float) > 127) * 1.; g = (h - N.binary_erosion(h > .5, iterations=4)) * (np.sin(np.arctan2(YY - 170, XX - 300) * 40) > -.3); under = np.dstack([.09 + .45 * g, .06 + .85 * g, .24 + .50 * g, h])
    out = np.dstack([np.clip(out, 0, 1), al])
    if under is not None: A = al + under[..., 3] * (1 - al); out = np.dstack([np.clip((out[..., :3] * al[..., None] + np.clip(under[..., :3], 0, 1) * (under[..., 3] * (1 - al))[..., None]) / np.maximum(A, 1e-4)[..., None], 0, 1), A])
    out = Image.fromarray((out * 255 + .5).astype(np.uint8)); return out.transpose(Image.FLIP_LEFT_RIGHT) if flip else out
def paint(name, layer='bust'):
    if name in ('slyr', 'slyb') and layer != 'back': import sly; x, ims = paint_(name, layer); return x, [(sly.bare if layer == 'map' else sly.cover)(name, i) for i in ims]
    return paint_(name, layer)
def paint_(name, layer='bust'):
    if name in base.MODERN or layer != 'bust': return o_paint(name, layer)
    if name not in GLOW: GLOW[name] = build(name)
    keep = {k: dict(v) for k, v in E.items()}; NOW[0] = name
    for x in E: E[x] = stare(name, x, E[x])
    try: x, ims = o_paint(name)
    finally: E.clear(); E.update(keep)
    return x, [light(name, i) for i in ims]
base.paint = paint
FROST, STARS = frost(4, [(600, 60, 2.5, 190), (600, 250, 2.9, 170), (600, 430, 3.3, 180), (590, 640, 4.0, 220), (420, 0, 1.9, 120), (400, 680, -1.3, 170)], 1), stars()
if __name__ == '__main__':
    a = sys.argv[1:]
    if a and a[0] == '--look':
        n, _, x = a[2].partition(':'); CAST[n] = ([x] if x else CAST[n][0][:1], CAST[n][1]); o = Image.new('RGBA', (3 * W, H), '#0a0d22'); b, p = o_paint(n, 'back')[1][0], paint(n)[1][0]; s, Z = GLOW[n][:2]; o.alpha_composite(b); o.alpha_composite(p); o.paste(Image.fromarray((s * 255).astype(np.uint8)), (W, 0)); o.paste(Image.fromarray(np.clip(Z + 80, 0, 255).astype(np.uint8)), (2 * W, 0)); o.convert('RGB').save(a[1])
    else:
        from concurrent.futures import ProcessPoolExecutor
        with ProcessPoolExecutor(2) as pool: list(pool.map(base.sheet, a or list(CAST)))
        base.index()
