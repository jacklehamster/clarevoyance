"""stage.py - what every drawing shares: the page and its layers, the bust, hair that burns, the low angle of the camera."""
from light import *
D3 = 4000; EYE = A([1, 0, 0], [0, 1, 0], [0, 0, -1])
def flatcam(x, y, z=0): return (x - W / 2, -(y - H / 2), D3 - z)      # the body is seen from far away: a pixel is a unit
def spot(px, py, z, F, C=(480, 344)): return A((px - C[0]) / F * z, -(py - C[1]) / F * z, z)
def seen(v, F_, C=(480, 344)): return v[0] / v[2] * F_ + C[0], -v[1] / v[2] * F_ + C[1]
def render(S, lamp, F_=D3, C=(480, 344)): return carve(S, W, H, F_, C, lamp if isinstance(lamp, list) else [lamp], K)
def tilt(a, cx, cy, g):
    """seen from below: what is under cy comes nearer, what is over it goes away"""
    if not g: return a
    cx, cy, g = cx * K, cy * K, g / K; k = 1 - g * cy; co = (1 + cx * 0, g * cx, -g * cx * cy, 0, 1 + g * cy, -g * cy * cy, 0, g, k)
    co = [v / k for v in co[:8]]; one = lambda b: np.array(Image.fromarray(b.astype(np.float32), 'F').transform((W * K, H * K), Image.Transform.PERSPECTIVE, co, Image.Resampling.BILINEAR))
    if a.ndim == 2: return one(a)
    p = a.copy(); p[..., :3] *= p[..., 3:] / 255; p = np.stack([one(p[..., i]) for i in range(4)], -1); p[..., :3] /= np.maximum(p[..., 3:] / 255, 1e-3); return p.clip(0, 255)
class Page:
    """layers, from the back to the front. An svg layer is painted with all the others, in one go"""
    def __init__(s): s.l = []; s.svg = []
    def draw(s, svg, then=None):
        """svg: text or list of texts; then: from their pixels to one layer"""
        q = [svg] if isinstance(svg, str) else svg; i = len(s.svg); s.svg += q; s.l.append(lambda L: (then or (lambda *a: a[0]))(*L[i:i + len(q)])); return s
    def put(s, im): s.l.append(lambda L: im); return s
    def face(s, hd, looks, rel, cuts=(.13, .36)):
        """looks: the same face in the dark, half lit, lit; rel: how lit"""
        n = tidy((rel > cuts[0]).astype(int) + (rel > cuts[1]), 1100, 3); s.draw([hd.draw(l) for l in looks], lambda a, b, c: tilt(np.where((n > 1)[..., None], c, np.where((n > 0)[..., None], b, a)), hd.x, hd.y, hd.low)); return s
    def over_face(s, hd, svg): return s.draw(svg, lambda a: tilt(a, hd.x, hd.y, hd.low))
    def finish(s):
        L = pixels(s.svg); o = np.zeros((H * K, W * K, 4), np.float32)
        for f in s.l: o = over(o, f(L)).astype(np.float32)
        return o
def bust(S, x, y, s=1, wide=150, woman=True, neck=40, lean=0, drop=(0, 0), mat=1):
    """neck, shoulders, chest. x, y: the hollow of the throat; drop: how much each shoulder is lifted"""
    p = lambda a, b, c=0: A(*flatcam(x + a * s, y + b * s, c * s)); f = lambda a, b, ra, rb, k=10, flat=1: S.bone(p(*a), p(*b), ra * s, rb * s, (0, 0, -1), flat, k * s); e = lambda c, r, k=16, a=0: S.add('E', p(*c), EYE @ rot('z', a), tuple(v * s for v in r), k * s)
    S.group(mat); f((0, 10, -20), (-lean, -120, -10), neck * 1.02, neck * .95)
    for q, up in zip((-1, 1), drop):
        f((q * neck * .5, -40, -24), (q * wide * .80, 24 - up, -30), neck * .5, 26, 26); e((q * wide * .93, 52 - up, -20), (34 if woman else 46, 46, 42), 24); f((q * 9, 6, 26), (q * wide * .8, 6 - up * .8, 6), 6, 7, 12); f((q * neck * .82, -90, 0), (q * 8, 0, 24), 9, 6, 10)
        if woman: e((q * 46, 150, 20), (46, 56, 42), 34)
        else: e((q * 60, 120, 14), (74, 60, 44), 30)
    e((0, 120, -30), (wide * .80, 150, 62), 40); e((0, 250, -34), (wide * .66, 190, 58), 40); return S
def flame(hx, hy, L, pals, r, n=(12, 11), high=(330, 250), wide=(74, 66), lean=(0, -1), root=84, back=(1000, 40), reach=330, spread=1.7, curl=.32, blow=.6, hairs=.15):
    """hair that burns: every lock leaves the skull its own way, is taken by the wind (lean), and ends in a tongue of its own that turns back"""
    o = ''; W_ = unit(A(*lean))
    for pal, m, hi, w in zip(pals, n, high, wide):
        for i in sorted(range(m), key=lambda i: -abs(i - (m - 1) / 2) + r.uniform(-1.6, 1.6)):
            t = (i + .5) / m * 2 - 1; a = t * spread; d = A(math.sin(a), -math.cos(a)); Q = hi * r.uniform(.72, 1.18) * (.72 + .28 * max(0, d @ W_)); e = unit(d * (1 - blow) + W_ * blow); q = A(-e[1], e[0]) * (1 if t * 1.0 + r.uniform(-.5, .5) > 0 else -1); p = A(hx, hy) + d * root * A(.98, 1.05)
            o += strand([tuple(p), tuple(p + d * Q * .30 + e * Q * .10), tuple(p + e * Q * .66 + q * Q * curl * .75), tuple(p + e * Q * 1.02 - q * Q * curl * .35)], w * r.uniform(.8, 1.2), pal, L, 'leaf' if r.random() < .35 else 'spike', reach=reach, back=back, hairs=hairs, r=r)
    return o
def sleeve(S, a, b, ra, rb, mat=5, folds=2.0, n=6, deep=5): S.group(mat); S.add('S', a, frame(b - a, A(0, 1, 0)), (ra, rb, np.linalg.norm(b - a), 2.5, n, 5, .8, folds) if deep == 5 else (ra, rb, np.linalg.norm(b - a), 2.5, n, deep, .8, folds))
def cuff(S, a, way, ra, h=28, mat=6, wall=3.5): S.group(mat); S.add('S', a, frame(way, A(0, 1, 0)), (ra, ra * 1.05, h, wall, .5, 4, 0, 0))
def big(im, name, col=(30, 40, 110)):
    y, x = np.mgrid[0:H, 0:W]; g = np.array(col) * (1.5 - np.hypot((x - 480) / 480, (y - 300) / 344)[..., None] * .7).clip(.2); b = Image.fromarray(np.concatenate([g, g[..., :1] * 0 + 255], -1).clip(0, 255).astype(np.uint8)); b.alpha_composite(im); b.convert('RGB').save(name)
