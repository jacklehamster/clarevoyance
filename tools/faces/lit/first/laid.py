"""laid.py [0 1 2 ...] - Desiris casts for the last time, and she cannot stand up any more (chapter 12, SOLSTICE; the user: "on le montre au sol dans son close up", then "d'un angle bas"): laid_a.._g.

Seen from the ground, as everything great is here: she lies on her right side on the flagstones, all of her in one line, her elbow on the floor and her hand up, with the flake over it. Her face, her crown and her hand
are those of flake.py, as bored as ever; they are drawn standing, with the lamp where the flake is FOR HER, then laid down. It is only ever shown beside Clare (laid+clare): what matters is between x = 120 and x = 760."""
import flake as Q
from flake import *
from scipy import ndimage as N
FLAKE = (452, 150)         # Craft::hand in arcana.cpp
WRIST, ELBOW = (522, 418, 456), (566, 704, 560)      # her RIGHT arm: that side is on the floor, and so is her elbow
THETA = math.radians(-80); PX, PY = 292, 506; C_, S_ = math.cos(THETA), math.sin(THETA)      # how far she has fallen over, and where her head is on the page
HORIZON = 452
def lay(x, y): return A(x * C_ - y * S_, x * S_ + y * C_)                                    # a direction of hers, on the page
def page_(x, y): return A(PX, PY) + lay(x - HX, y - HY)
_d = A(FLAKE[0] - PX, FLAKE[1] - PY); HERS = (HX + _d[0] * C_ + _d[1] * S_, HY - _d[0] * S_ + _d[1] * C_)      # the flake, for somebody who lies there
def laid(im):
    """a picture of her standing, turned round her head"""
    m = np.array([[C_, -S_], [S_, C_]]); c = np.array([PY, PX]) * K; o = np.array([HY, HX]) * K      # rows first
    return np.dstack([N.affine_transform(im[..., i], m, o - m @ c, order=1, mode='constant', output=np.float32) for i in range(im.shape[2])])
MANE = 60                  # strands
def mane_(u, ph):
    """at rest: long hair that has fallen from her head to the floor and spread there, towards us. Blown: it all streams along the ground"""
    r = random.Random(33); o = ''; todo = []; away = unit(A(-.95, .20))
    for i in range(MANE):
        m = (i + .5) / MANE; t = m * 2 - 1; a = t * 1.9; out = lay(math.sin(a), -math.cos(a)); root = A(PX, PY) + out * 74; lock = math.sin(i * 1.31) * .5 + math.sin(i * .57) * .5; high = 1 - m if S_ > 0 else m      # high: from the side of her head that is up
        tip = A(392 - 366 * high ** .7 + 20 * lock, 680 - 62 * high + 12 * lock) + A(r.uniform(-16, 16), r.uniform(-8, 8)); lead = root + out * (30 + 34 * high) + A(-10, 6); mid = A(lead[0] * .45 + tip[0] * .55 - 40 * high, min(646 - 40 * high, lead[1] * .3 + tip[1] * .7) + 8 * lock)
        rest = [tuple(root), tuple(lead), tuple(mid), (max(12, tip[0]), min(686, tip[1]))]
        f = -t * .62 + r.uniform(-.06, .06); d = A(math.cos(f) * away[0] - math.sin(f) * away[1], math.sin(f) * away[0] + math.cos(f) * away[1]); k = A(-d[1], d[0]) * r.uniform(-26, 26); G = min(r.uniform(270, 380), (root[0] - 12) / max(.2, -d[0] * 1.05), (682 - root[1]) / max(.05, d[1] * 1.05)); blown = [tuple(root), tuple(root + away * G * .22 + d * G * .12), tuple(root + d * G * .66 + k), tuple(root + d * G * 1.05 - k * .8)]
        todo.append((-high + r.uniform(-.06, .06), between(rest, blown, u, ph, i, 16), ICE2 if i % 4 == 0 else ICE, r.uniform(44, 66)))
    for _, p, pal, w in sorted(todo, key=lambda q: q[0]): o += strand(p, w, pal, FLAKE, 'taper', 460, None, 1.1, back=(1000, 60), hairs=.5, r=r, ink=1.6)
    return o
TONES = ('#3f50b4', '#2e3c94', '#212c78', '#171d58'); INK_ = '#0c1038'
def floor():
    """the flagstones of the throne room from as low as an eye can be: they run away to a line behind her, and only the flake lights them"""
    r = random.Random(8); o = fill(f'M0,{HORIZON} H960 V688 H0Z', INK_); rows = [0, .10, .20, .33, .50, .72, 1.0]; y_ = lambda q: HORIZON + 3 + (694 - HORIZON) * q ** 1.25
    for a, b in zip(rows, rows[1:]):
        ya, yb = y_(a), y_(b); far = lambda X, y: 480 + (X - 480) * (.16 + .84 * (y - HORIZON) / (688 - HORIZON)); x = -3300 + r.uniform(-160, 0)
        while x < 4300:
            w = r.uniform(210, 330); g = 6; q = [(far(x + g, ya), ya + 1.2), (far(x + w - g, ya), ya + 1.2), (far(x + w - g, yb), yb - 1.8), (far(x + g, yb), yb - 1.8)]; x += w; cx = (q[0][0] + q[2][0]) / 2
            if q[1][0] < -20 and q[2][0] < -20 or q[0][0] > 980 and q[3][0] > 980: continue
            j = min(3, int(max(0, math.hypot((cx - 430) / 470, ((ya + yb) / 2 - 600) / 230) + r.uniform(-.08, .08)) * 3.2)); o += fill('M' + ' L'.join(f'{X:.1f},{Y:.1f}' for X, Y in q) + 'Z', TONES[j]) + line(f'M{q[0][0]+2:.1f},{q[0][1]+1:.1f} L{q[1][0]-2:.1f},{q[1][1]+1:.1f}', ('#8aa4f0', '#5168c8', '#36459c', '#232e78')[j], 1 + 1.6 * b)
    return o + line(f'M0,{HORIZON} H960', '#4a62c8', 2.4)
def gown():
    """the rest of her: her side, her hip, her knees under the cloak, and its hem on the stones"""
    r = random.Random(5); d = 'M560,404 C640,366 676,392 716,420 C760,446 800,418 856,404 C920,392 980,440 1040,470 V688 H560Z'
    side_of = ((590, 402), (660, 384), (760, 440), (860, 408), (985, 446)); folds = [([(X, Y + (672 - Y) * k + 9 * math.sin(X * .021 + k * 9)) for X, Y in side_of[::1]][:4] , w) for k, w in ((.17, 32), (.36, 40), (.55, 42), (.73, 40), (.90, 34))]; folds = [([p[0], p[1], p[2], (985, p[3][1] + 14)], w) for p, w in folds]
    return fill(d, '#0f0a34', f'stroke="{INKC}" stroke-width="3" stroke-linejoin="round"') + ''.join(strand(p, k, ('#0f0a34', '#231f6c', '#4a62c8', '#3a3f9c'), FLAKE, 'leaf', back=(1000, 100), hairs=0, r=r, ink=0) for p, k in folds) + line('M566,403 C640,368 676,393 716,421 C760,447 800,419 856,405 C920,393 980,441 1040,471', '#7f9cf0', 2.6)
if __name__ == '__main__':
    t = time.time(); want = [int(i) for i in sys.argv[1:]] or range(len(PUSH)); Q.FLAKE = HERS; two_ = {b: Q.still(BURST if b else FACE_, HERS, False) for b in {i > 0 for i in want}}; hd = next(iter(two_.values()))[0]; fr = [Q.fringe(hd, *PUSH[i], True) for i in want]; Q.FLAKE = FLAKE
    hair = [mane_(*PUSH[i]) for i in want]; L = pixels([floor(), gown()] + hair + fr); n = len(hair); H_ = {o: etch(p[0], pixels([p[1]])[0], (.6, .66, .88)) for o in sorted({OPEN[i] for i in want}) for p in [palm(o, WRIST, ELBOW, 64)]}
    y, x = np.mgrid[0:H * K, 0:W * K] / K; down = -(x - PX) * S_ + (y - PY) * C_ + HY; side_ = (x - PX) * C_ + (y - PY) * S_; hem = L[1].copy(); hem[..., 3] *= down > 588 + 9 * np.sin(side_ / 17) + 5 * np.sin(side_ / 7)      # the picture of her stops there: her cloak lies over it
    for q, i in enumerate(want): im = over(over(over(over(over(over(L[0], L[1]), L[2 + q]), laid(two_[i > 0][1])), hem), laid(tilt(L[2 + n + q], hd.x, hd.y, hd.low))), H_[OPEN[i]]); f = f'laid_{NAMES[i]}.png'; s = save(im, f, 40); big(s, f'see_{f}', SEE['desiris']); print(f, os.path.getsize(f) // 1024, 'KB', f'{time.time()-t:.0f}s')
