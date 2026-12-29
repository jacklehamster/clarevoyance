"""fallen.py - Desiris takes the blow that was meant for Clare (chapter 12: arc_fallen_a.jpg, _b.jpg, `make arcana`; the user: "quand Desiris tombe, on a une cutscene").

Her face, very near, as she falls: the picture leans with her. First she is only surprised (a). Then she has understood, and she is bored again, almost (b).
Snow falls between her and us: it falls straight down, it is she who leans. The face is the one of the dialogues, under the shadow of relief.py (mirror.py).

  fallen.py OUT [letters]
"""
import sys
import mirror as M
from faces import *
from PIL import Image
from scipy import ndimage as N
W_, H_, K = 960, 688, 2
LOOK = dict(a=dict(E['surprised'], open=1.10, iris=.80, gx=.35, gy=0, mw=.62, mo=8), b=dict(E['tired'], open=.50, gy=.15, gx=.35, inner=9, outer=-4, mouth='line', mw=.80, curl=-.10, dark=0))
LEAN = dict(a=(-13, 2.0, (318, 336)), b=(-27, 2.25, (312, 336)))      # degrees, how large, what is in the middle of the picture
def page(n):
    lean, zoom, mid = LEAN[n]; w, h = W_ * K, H_ * K; big = int(math.hypot(w, h)) + 8; im, _, _ = M.portrait('desiris', LOOK[n], zoom * K, big, big, mid=mid); im[..., :3] *= im[..., 3:]
    im = np.dstack([N.rotate(im[..., i], lean, reshape=False, order=1, mode='constant') for i in range(4)]); y0, x0 = (big - h) // 2, (big - w) // 2; im = im[y0:y0 + h, x0:x0 + w]
    y, x = np.mgrid[0:h, 0:w].astype(float); r = np.random.RandomState(11); back = np.array([.020, .030, .085]) + np.array([.05, .10, .20]) * np.clip(1 - np.hypot((x - w * .30) / (w * .7), (y - h * .15) / (h * .9)), 0, 1)[..., None]
    for _ in range(26): X, Y, R, a = r.uniform(0, w), r.uniform(0, h), r.uniform(12, 44) * K, r.uniform(.05, .16); back += (np.clip((R - np.hypot(x - X, y - Y)) / (R * .3), 0, 1) * a)[..., None] * np.array([.55, .80, 1.0])
    o = back * (1 - im[..., 3:]) + im[..., :3]
    for q in range(46 if n == 'b' else 30):      # the snow that is nearer than she is
        X, Y = r.uniform(0, w), r.uniform(0, h); R = r.choice([3, 4, 5, 8, 15]) * K * r.uniform(.8, 1.2); a = .85 if R < 7 * K else .30; x1, x2, y1, y2 = int(max(0, X - R - 2)), int(min(w, X + R + 2)), int(max(0, Y - R * 1.6)), int(min(h, Y + R * 1.6)); d = np.hypot(x[y1:y2, x1:x2] - X, (y[y1:y2, x1:x2] - Y) / 1.4); k = (np.clip((R - d) / (R * .6), 0, 1) * a)[..., None]; o[y1:y2, x1:x2] = o[y1:y2, x1:x2] * (1 - k) + np.array([.86, .94, 1.0]) * k
    v = np.clip(1.12 - 1.05 * np.hypot((x / w - .5) * 1.15, (y / h - .5)) ** 2 * 1.5, 0, 1.05)[..., None]; o = np.clip(o * v, 0, 1)
    return Image.fromarray((o * 255).astype(np.uint8)).resize((W_, H_), Image.LANCZOS)
if __name__ == '__main__':
    for n in (sys.argv[2] if len(sys.argv) > 2 else 'ab'): f = f'{sys.argv[1]}/arc_fallen_{n}.jpg'; page(n).save(f, quality=88, optimize=True); print(f, os.path.getsize(f) // 1024, 'KB')
