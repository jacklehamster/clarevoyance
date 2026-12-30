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
if __name__ == '__main__':
    o = float(os.environ.get('OPENED', .25)); im = Image.fromarray(np.clip(hand_(o), 0, 255).astype(np.uint8)); im.save(sys.argv[1]); snow(900).save(sys.argv[1].replace('.png', '_flake.png')); print(im.size)
