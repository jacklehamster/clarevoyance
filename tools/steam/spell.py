"""spell.py OUT.png - the right hand of Desiris for the cover, open round a snowflake: the hand of flake.py (bones, so that the thumb is where it must be),
in the soft shadows and the colours of her portrait. Around it 1920 x 1376, transparent; the flake is drawn at FLAKE."""
import os, sys, math
os.environ.setdefault('K', '3')
FACES = os.environ.get('FACES', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'faces'))
for p in ('', '/lit', '/lit/first'): sys.path.insert(0, FACES + p)
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
import flake as X
from flake import *
K = X.K
def ramp(v, stops):
    x = [s[0] for s in stops]; c = np.array([rgb(s[1]) for s in stops]); return np.stack([np.interp(v, x, c[:, i]) for i in range(3)], -1)
SKIN = [(0, '#5a55a4'), (.12, '#8d84c8'), (.30, '#cdb9e4'), (.55, '#f3dcec'), (.9, '#fff4f8')]
CLOTH = [(0, '#0d0b30'), (.18, '#1c1c58'), (.5, '#3a4aa0'), (1.0, '#9cc0f4')]
FUR = [(0, '#5560a8'), (.2, '#93a4e0'), (.5, '#d8e6ff'), (1.0, '#ffffff')]
NAIL = [(0, '#5a62b8'), (.3, '#8fb0ec'), (.8, '#e4f4ff')]
def hand_(o):
    mix_ = lambda a, b: tuple(p + (q - p) * o for p, q in zip(a, b)); F_, C = 760, (480, 344); S = Solid(); M = frame3(mix_(ROUND['y'], WIDE['y']), mix_(ROUND['z'], WIDE['z'])); at = spot(366, 522, 456, F_); elbow = (EYE @ M).T @ (spot(474, 800, 600, F_) - at)
    ha = hand(S, [mix_(a, b) for a, b in zip(ROUND['f'], WIDE['f'])], [mix_(a, b) for a, b in zip(ROUND['t'], WIDE['t'])], slim=.86, long=1.18, nail=1.45, arm=elbow); w = place(S, 0, M, at)
    a = w(unit(elbow) * 48); b = w(elbow * 1.25); sleeve(S, a, b, 47, 84, folds=2.2, n=7, deep=6); cuff(S, w(unit(elbow) * 36), b - a, 46, 24); side('the cover', w, ha, F_, C, False)
    l = [w((0, 74, 104)), A(*spot(FLAKE[0], FLAKE[1], 430, F_)), A(-500, 520, -200)]; d = render(S, l, F_, C)
    v = glow(d, S, l[:2], power=[.70, .95], reach=[120, 230], wrap=.35, sew=.05, thread=.5, amb=.08); day = lit(d, S, l[2], power=.42, reach=4000, wrap=.3, i=2, sew=.04, thread=.5)[0]
    v = np.maximum(v, 0) + day; v = v * np.clip(.45 + .75 * d[..., 8], 0, 1.05); m = d[..., 6] > 0; mat = d[..., 7].astype(int); print('matters', np.unique(mat[m]), 'light', np.percentile(v[m], [5, 50, 95]).round(2))
    soft = np.where(m, v, 0); w_ = blur(m.astype(float), K); soft = blur(soft, K) / np.maximum(w_, 1e-3); im = np.zeros(v.shape + (4,)); T = {1: SKIN, 2: NAIL}
    for q in np.unique(mat[m]): s = m & (mat == q); im[s, :3] = ramp(soft[s], T.get(q, FUR if q == 6 else CLOTH))
    im[..., 3] = blur(m * 255., K / 2); z = np.where(m, d[..., 0], 1e5); q = near(z, disc(1.3 * K)); s = (z - q > 5 + (z < 1e5) * z * .012); im[s] = [*rgb('#241f5c'), 255]
    e = Image.fromarray((m * 255).astype(np.uint8)); fat = np.array(e.filter(ImageFilter.MaxFilter(2 * K + 1)).filter(ImageFilter.GaussianBlur(K * .4)), float); o_ = np.zeros_like(im); o_[..., :3] = rgb('#241f5c'); o_[..., 3] = fat; im = over(o_, im)      # the thin dark line of the portraits
    cr = pixels([creases(ha['marks'], w, d, F_, C, '#7a70b8', .7)])[0]; return etch(im, cr, (.78, .74, .88))
def snow(size, turn=8, tilt=.80):
    """a perfect snowflake, seen a little from below"""
    n = size * 3; g = Image.new('L', (n, n)); r = ImageDraw.Draw(g); c = n / 2; R_ = n * .40
    def pt(a, q): x, y = math.sin(a) * q, -math.cos(a) * q; t = math.radians(turn); x, y = x * math.cos(t) - y * math.sin(t), x * math.sin(t) + y * math.cos(t); y2 = y * tilt; k = 1 + y2 / n * .35; return c + x * k, c + y2 * k
    def seg(a, b, w): r.line([a, b], fill=255, width=int(w)); [r.ellipse([p[0] - w / 2, p[1] - w / 2, p[0] + w / 2, p[1] + w / 2], fill=255) for p in (a, b)]
    for i in range(6):
        a = i * math.pi / 3; seg((c, c), pt(a, R_), n * .020); tip = pt(a, R_ * 1.06)
        for f, l in ((.30, .15), (.46, .25), (.63, .21), (.80, .12)):
            for s in (-1, 1): x, y = math.sin(a) * R_ * f, math.cos(a) * R_ * f; b = a + s * math.pi / 3; ex, ey = x + math.sin(b) * R_ * l, y + math.cos(b) * R_ * l; seg(pt(a, R_ * f), pt(math.atan2(ex, ey), math.hypot(ex, ey)), n * .014)
        for q, w in ((.17, .015), (.25, .010)): seg(pt(a, R_ * q), pt(a + math.pi / 3, R_ * q), n * w)
        w = n * .017; r.polygon([(tip[0], tip[1] - w * 1.6), (tip[0] + w, tip[1]), (tip[0], tip[1] + w * 1.6), (tip[0] - w, tip[1])], fill=255)
    return g.resize((size, size), Image.LANCZOS)
def needle(n):
    """a needle of ice, upright, and the thread of light in its eye. -> what it is made of (RGBA), what shines (L)"""
    k = 3; N_ = n * k; im = Image.new('RGBA', (N_, N_)); g = Image.new('L', (N_, N_)); d = ImageDraw.Draw(im); e = ImageDraw.Draw(g); c = N_ / 2; H_ = N_ * .47; w = N_ * .030; tl = math.radians(9)
    def pt(x, y): return c + x * math.cos(tl) - y * math.sin(tl), c + x * math.sin(tl) + y * math.cos(tl)
    wide = lambda y: w * (1 - max(0, (y / H_ + .62) / 1.62) ** 1.5) if y > -.62 * H_ else w * math.sqrt(max(0, 1 - ((-y / H_ - .62) / .38) ** 2)) * 1.0
    ys = np.linspace(-H_, H_, 120); turns = 2.35
    def thread(front):
        q = []
        for a in np.linspace(0, 1, 420):
            t = a * turns * 2 * math.pi + .5; y = -H_ * .66 + a * H_ * 1.45; r = N_ * (.03 + .20 * math.sin(math.pi * min(1, a * 1.02)) ** .8); q.append((pt(math.sin(t) * r, y + math.cos(t) * r * .26), math.cos(t) > 0))
        for (p, f), (p2, _) in zip(q, q[1:]):
            if f == front: d.line([p, p2], fill=(226, 246, 255, 255), width=int(N_ * .0085)); e.line([p, p2], fill=255, width=int(N_ * .012))
    thread(False)
    L_ = [pt(-wide(y), y) for y in ys]; R_ = [pt(wide(y), y) for y in ys]; M_ = [pt(-wide(y) * .15, y) for y in ys]
    d.polygon(L_ + R_[::-1], fill=(20, 30, 90, 255)); o = N_ * .003
    d.polygon(L_ + M_[::-1], fill=(206, 240, 255, 255)); d.polygon(M_ + R_[::-1], fill=(84, 142, 222, 255)); d.line(M_, fill=(255, 255, 255, 255), width=int(o * 1.4)); d.line(L_, fill=(18, 24, 82, 255), width=int(o * 1.6)); d.line(R_, fill=(18, 24, 82, 255), width=int(o * 1.6))
    eye_ = [pt(math.cos(a) * w * .42, -H_ * .68 + math.sin(a) * H_ * .13) for a in np.linspace(0, 2 * math.pi, 40)]; d.polygon(eye_, fill=(12, 14, 58, 255)); d.line(eye_ + eye_[:1], fill=(240, 252, 255, 255), width=int(o * 1.5)); e.polygon(L_ + R_[::-1], fill=120)
    thread(True)
    for a, r, l, q in ((.5, .27, .055, 20), (2.2, .29, .040, -35), (3.6, .25, .050, 60), (4.3, .30, .035, 10), (5.6, .27, .045, -20)):      # splinters round it
        x, y = math.cos(a) * r * N_, math.sin(a) * r * N_ * .8; t = math.radians(q); u = (math.sin(t) * l * N_, -math.cos(t) * l * N_); v = (-u[1] * .22, u[0] * .22); A_, B_, C_, D_ = [(c + x + p[0], c + y + p[1]) for p in (u, v, (-u[0] * .7, -u[1] * .7), (-v[0], -v[1]))]
        d.polygon([A_, B_, C_], fill=(190, 232, 255, 255)); d.polygon([A_, D_, C_], fill=(70, 118, 204, 255)); d.line([A_, B_, C_, D_, A_], fill=(18, 24, 82, 255), width=int(o)); e.polygon([A_, B_, C_, D_], fill=110)
    return im.resize((n, n), Image.LANCZOS), g.resize((n, n), Image.LANCZOS)
if __name__ == '__main__':
    o = float(os.environ.get('OPENED', .25)); im = Image.fromarray(np.clip(hand_(o), 0, 255).astype(np.uint8)); im.save(sys.argv[1]); a, b = needle(1100); a.save(sys.argv[1].replace('.png', '_needle.png')); b.save(sys.argv[1].replace('.png', '_glow.png')); print(im.size)
