"""heir.py - after the credits: Amblico, the King's crown on his head, and the flame in his eyes (arc_heir_a.jpg .. _e, `make arcana`; the user's idea).

a: his eyes are shut. b: they open. c, d, e: something is alight in them; the three are played one after the other, for a flame does not keep still.
The face is the one of the dialogues, drawn larger, under the shadow that relief.py computes for it (mirror.py). No hands.

  heir.py OUT [letters]
"""
import sys
import mirror as M
from mirror import *
FAR, NEAR, TIP = (1.08, (300, 252)), (3.3, (292, 300)), 4      # how large, what is in the middle of the picture: his whole head, then his eyes; how far his head leans (faces.py)
GOLDS = ('#f0bc48', '#a8661c')
def crown():
    """the King's (faces.py), a little large for him"""
    c = 'M190,206 L170,104 L230,152 L258,74 L304,142 L350,70 L376,148 L430,98 L412,200 C356,226 248,230 190,206Z'
    h = cloth(c, *GOLDS, 'M304,142 L350,70 L376,148 L430,98 L412,200 C376,216 332,222 304,222Z', 3) + fill('M190,206 C248,230 356,226 412,200 L409,183 C356,206 248,210 187,189Z', '#8a5216') + braid('M192,199 C248,221 356,217 410,193', 5)
    h += ''.join(gem(x, y, 6, 7, q) for x, y, q in ((228, 192, '#3a8fe0'), (304, 199, '#e02a3a'), (374, 189, '#3a8fe0'))) + ''.join(ell(x, y, 9, 9, '#5e3a12') + ell(x, y, 7, 7, '#e02a3a') + ell(x - 2, y - 2, 2, 2, '#fff') for x, y in ((170, 104), (258, 74), (350, 70), (430, 98)))
    return look_left(turn(TIP, 300, 430, h))
def flame(X, Y, cx, cy, r, step):
    """how hot it is at each place of an iris: tongues that rise from its lower edge, and lean another way at every step"""
    v = (cy + r * 1.02 - Y) / (2.0 * r); u = (X - cx) / r; hot = np.zeros_like(X)
    for i, (at_, wide, tall) in enumerate(((0, .62, 1.0), (-.46, .40, .66), (.46, .42, .72))):
        a = step * 2.1 + i * 1.7; t = tall * (1 + .12 * math.sin(a * 1.3)); k = np.clip(v / t, 0, 1.2); bend = at_ * (1 - .5 * k) + .16 * np.sin(5 * k + a) * k; w = wide * np.clip(1 - k, 0, 1) ** .75 * (1 + .5 * np.sin(np.clip(k, 0, 1) * math.pi)) + 1e-3
        hot = np.maximum(hot, np.clip(1 - np.abs(u - bend) / w, 0, 1) * (k < 1) * (1 - .35 * k))
    return hot
def page(name):
    W_, H_ = PW_ * K, PH_ * K; lit = name in 'cde'; zoom, MID = NEAR if lit else FAR; z = zoom * K; y, x = np.mgrid[0:H_, 0:W_].astype(float)
    e = dict(E['shut'], curl=.12) if name == 'a' else dict(E['calm'], open=.96, low=.06, iris=1.0, gx=0, gy=0, curl=.5, inner=-6, outer=6)
    draw = lambda e_: portrait('amblico', e_, z, W_, H_, mid=MID)
    p, X, Y = draw(e); out = room(W_, H_, 60 * K, .55) * np.array([.9, .7, 1.05])
    if lit:
        q, _, _ = draw(dict(e, fire=1)); iris = np.clip(np.abs(q[..., :3] - p[..., :3]).sum(-1) * 6, 0, 1) * (p[..., 3] > .5); iris = N.gaussian_filter(N.binary_closing(iris > .3, iterations=5 * K).astype(float), .7 * K)
        lab, n = N.label(iris > .4); hot = np.zeros((H_, W_)); 
        for i in range(1, n + 1):
            on = lab == i
            if on.sum() < 60 * K * K: continue
            ys, xs = np.nonzero(on); r = 16.5; cx, cy = CENTRES[int(X[0, int(xs.mean())] > 300)]; hot = np.maximum(hot, flame(X, Y, cx, cy, r, 'cde'.index(name)) * N.binary_dilation(on, iterations=K))
        c = q[..., :3] * (1 - iris[..., None]) + iris[..., None] * np.array([.20, .035, .02]); h = N.gaussian_filter(hot, .8 * K)[..., None]; fire = np.clip(h * 3.4, 0, 1) * np.array([1.0, .30, .04]) + np.clip(h * 3 - .9, 0, 1) * np.array([.05, .52, .10]) + np.clip(h * 3 - 1.9, 0, 1) * np.array([0, .16, .66])
        c = c * (1 - np.clip(h * 3, 0, 1)) + fire; near = N.gaussian_filter(iris, 13 * K)[..., None] * 1.5 + N.gaussian_filter(iris, 46 * K)[..., None] * 4.2; flick = (1.0, .82, .93)['cde'.index(name)]
        lum = (c @ np.array([.3, .59, .11]))[..., None]; c = c + near * flick * (.25 + lum) * np.array([.85, .30, .05]) * (1 - iris[..., None]); p = np.dstack([c, p[..., 3]])
    # the crown has its own light, from the left as his: it is round, and gold; its shadow falls on his hair
    g, _, _ = portrait('amblico', e, z, W_, H_, crown(), True, MID); ga = g[..., 3]; n = np.clip((X - 300) / 128, -1, 1); round_ = np.clip(.30 + .95 * np.clip(-.72 * n + .55 * np.sqrt(1 - n * n), 0, 1), 0, 1.1); shine = np.exp(-((n + .50) / .10) ** 2) * .38 + np.exp(-((n - .16) / .05) ** 2) * .10
    grain = N.gaussian_filter1d(np.random.RandomState(8).normal(0, 1, (H_, W_)), 26 * K, axis=0); grain = N.gaussian_filter1d(grain, 1.1 * K, axis=1); grain /= grain.std(); gold = g[..., :3] * (round_ * (1 + .05 * grain))[..., None] + (shine * (g[..., 0] > .5))[..., None] * np.array([1, .86, .5])
    if lit: gold = gold + near * flick * .9 * np.array([.9, .34, .06]) * (.2 + g[..., :1])
    fall = N.gaussian_filter(np.roll(ga, (int(16 * z), int(5 * z)), (0, 1)), 5 * z)[..., None] * (1 - ga[..., None]); a = p[..., 3:]; c = p[..., :3] * (1 - .55 * fall)
    out = out * (1 - a) + c * (.76 if lit else .92) * a; out = out * (1 - ga[..., None]) + gold * (.80 if lit else .88) * ga[..., None]
    if lit: out = out + (hot > .1)[..., None] * 0 + N.gaussian_filter(hot, 3 * K)[..., None] * np.array([.55, .22, .04])
    vig = np.clip(1.12 - 1.05 * np.hypot((x / W_ - .5) * 1.15, (y / H_ - .52) * 1.15) ** 2 * 1.9, 0, 1.05)[..., None]; out = np.clip(out * vig, 0, 1)
    return Image.fromarray((out * 255).astype(np.uint8)).resize((PW_, PH_), Image.LANCZOS)
CENTRES = ((236, 313), (325, 317))                     # of his irises, in the drawing
if __name__ == '__main__':
    for n in (sys.argv[2] if len(sys.argv) > 2 else 'abcde'): f = f'{sys.argv[1]}/arc_heir_{n}.jpg'; page(n).save(f, quality=88, optimize=True); print(f, os.path.getsize(f) // 1024, 'KB')
