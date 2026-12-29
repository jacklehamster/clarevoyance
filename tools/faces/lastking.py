"""lastking.py - the last picture of the long gallery (chapter 12: arc_portrait.jpg, `make arcana`): Donovan, in his frame, already.

He looks out of it, as they all do. Behind his shoulder somebody is standing: a blue hood, and nothing under it. He knew that she would come, and
from where: it is the dream, painted. The face is the one of the dialogues (mirror.py); over it the varnish, the cracks of the paint, and one drop that is still running.

  lastking.py OUT
"""
import sys
import mirror as M
from faces import *
from PIL import Image, ImageDraw, ImageFilter
from scipy import ndimage as N
W_, H_, K = 960, 688, 2
HZ, HM = .66, (4, 296)                                 # the hood: how large, what of its drawing is in the middle of the picture
FX, FY = 74, 62                                          # of the frame: how wide, how high
def hooded():
    """somebody in a blue hood, down to the shoulders; the face is not painted"""
    o = fill('M300,-36 C262,-22 120,60 92,300 C80,430 96,520 70,590 C-30,640 -110,720 -130,900 H730 C710,720 630,640 530,590 C504,520 520,430 508,300 C480,60 338,-22 300,-36Z', '#24479c')
    o += ''.join(brush([(300 + q * 8, -28), (300 + q * a, 110), (300 + q * (a + 60), 420), (300 + q * (a + 90), 900)], w, c, .4, .2, 'opacity=".75"') for q in (-1, 1) for a, w, c in ((150, 20, '#132a68'), (178, 14, '#3a63bd'), (120, 16, '#132a68')))
    o += fill('M300,60 C196,74 140,190 140,330 C140,470 190,580 300,650 C410,580 460,470 460,330 C460,190 404,74 300,60Z', '#3f6ed0') + fill('M300,92 C214,106 166,206 166,332 C166,456 208,556 300,618 C392,556 434,456 434,332 C434,206 386,106 300,92Z', '#04050c')
    return o + line('M300,76 C205,90 153,198 153,331 C153,463 199,568 300,634 C401,568 447,463 447,331 C447,198 395,90 300,76Z', '#c8b070', 3, 'stroke-dasharray="12 8"') + line('M300,640 C296,720 304,800 300,900', '#132a68', 7)
def mould(w, h):
    """the frame: how much of it there is at each point, and its colour, lit from above"""
    y, x = np.mgrid[0:h, 0:w].astype(float); d = np.minimum(np.minimum(x / FX, (w - 1 - x) / FX) if w < 1000 else np.minimum(x, w - 1 - x) / (FX * K), np.minimum(y, h - 1 - y) / (FY * K)); u = np.clip(d, 0, 1)
    prof = .55 + .45 * np.sin(u * 3.14 * 2.5) * np.exp(-((u - .5) * 1.1) ** 2) - .5 * (u > .93); r = np.random.RandomState(3); leaf = N.gaussian_filter(r.rand(h, w), 9); leaf = (leaf - leaf.min()) / (leaf.max() - leaf.min())
    top = np.where(np.minimum(y, h - 1 - y) / (FY * K) < np.minimum(x, w - 1 - x) / (FX * K), np.where(y < h / 2, .86, 1.12), np.where(x < w / 2, 1.05, .80)); bead = .5 + .5 * np.cos(np.where(np.minimum(y, h - 1 - y) / (FY * K) < np.minimum(x, w - 1 - x) / (FX * K), x, y) / K * .42)
    v = (.30 + .75 * prof + .25 * bead * (np.abs(u - .72) < .10) + .22 * (leaf - .5)) * top; return (d < 1).astype(float), np.clip(v[..., None] * np.array([.86, .60, .24]) + (np.clip(v - .95, 0, 1) * 1.5)[..., None], 0, 1)
def page():
    w, h = W_ * K, H_ * K; y, x = np.mgrid[0:h, 0:w].astype(float); r = np.random.RandomState(8); strokes = N.gaussian_filter(r.rand(h, w), (2.2, 26)); strokes = (strokes - strokes.mean()) / strokes.std()
    o = np.array([.105, .062, .055]) + np.array([.30, .17, .10]) * np.clip(1 - np.hypot((x - w * .40) / (w * .55), (y - h * .30) / (h * .75)), 0, 1)[..., None] ** 1.4; o *= (1 + .09 * strokes)[..., None]
    hood, _, _ = M.portrait('clare', dict(E['calm']), HZ * K, w, h, extra=hooded(), bare=True, mid=HM); hood[..., :3] *= np.array([.60, .62, .72]) * np.clip(1.15 - y / h * .75, 0, 1)[..., None]; o = o * (1 - hood[..., 3:]) + hood[..., :3] * hood[..., 3:]
    king, _, _ = M.portrait('king', dict(E['cold']), 1.16 * K, w, h, mid=(430, 330)); o = o * (1 - king[..., 3:]) + king[..., :3] * king[..., 3:]
    o = o * np.array([1.02, .93, .74]) + np.array([.022, .014, .002]); o *= (1 + .035 * strokes)[..., None]      # the varnish, the brush
    pts = r.uniform(0, 1, (900, 2)) * [w, h]; from scipy.spatial import cKDTree; dd, _ = cKDTree(pts).query(np.stack([x[::2, ::2].ravel(), y[::2, ::2].ravel()], 1), k=2); c = (dd[:, 1] - dd[:, 0]).reshape(x[::2, ::2].shape); c = N.zoom(c, 2, order=1)[:h, :w]; o *= (1 - .26 * np.exp(-(c / 2.2) ** 2))[..., None]      # cracks
    v = np.clip(1.16 - 1.0 * np.hypot((x / w - .47), (y / h - .46)) ** 1.6 * 1.5, .12, 1.1)[..., None]; o = o * v
    dx, dy = w * .815, h * .60; run = np.exp(-((x - dx - 2.5 * np.sin(y / 40)) / (3.2 * K)) ** 2) * ((y > dy) & (y < dy + 150 * K)); drop = np.exp(-(((x - dx - 2) / (5.4 * K)) ** 2 + ((y - dy - 150 * K) / (8 * K)) ** 2) ** 1.6); wet = np.clip(run * .85 + drop, 0, 1)[..., None]; o = o * (1 - wet) + np.array([.16, .30, .66]) * wet; g = np.exp(-(((x - dx + 4) / (1.7 * K)) ** 2 + ((y - dy - 146 * K) / (3 * K)) ** 2))[..., None]; o = o + g * .8      # still wet
    m, gold = mould(w, h); sh = N.gaussian_filter(m, 16)[..., None]; o = o * (1 - .75 * np.clip(sh, 0, 1)); o = o * (1 - m[..., None]) + gold * m[..., None]; o *= np.clip(1.12 - .55 * np.hypot(x / w - .45, y / h - .35), 0, 1)[..., None]
    return Image.fromarray((np.clip(o, 0, 1) * 255).astype(np.uint8)).resize((W_, H_), Image.LANCZOS)
if __name__ == '__main__': f = f'{sys.argv[1]}/arc_portrait.jpg'; page().save(f, quality=88, optimize=True); print(f, os.path.getsize(f) // 1024, 'KB')
