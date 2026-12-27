"""grip.py - fingers that really close on something round. The bar goes through the fist: point c, direction u (towards the thumb), in the axes of the hand."""
import functools
from hands import *
from scipy.optimize import minimize
def segd(p, c, u): v = p - c; return np.linalg.norm(v - np.outer(v @ u, u), axis=1)
def bend(sp, a, b, c, i, long=1.0):
    k, L, r = FINGERS[i]; R = rot('z', -sp) @ rot('x', a); p = A(*k); o = [p]
    for j, m in enumerate((0, b, c)): R = R @ rot('x', m); p = p + R[:, 1] * L[j] * long; o.append(p)
    return o, r
def curl(i, c, u, rad, long=1.0, slim=1.0, sp=0):
    """the bends of finger i round the bar"""
    def f(t):
        a, b, d = t; o, r = bend(sp, a, b, d, i, long); e = 0
        for j in range(3):
            q = np.linspace(o[j], o[j + 1], 7)[1:]; w = np.linspace(r[j], r[j + 1], 7)[1:] * slim + rad + 1.4; g = segd(q, c, u) - w; e += 6 * np.sum(np.minimum(g, 0) ** 2) + (.0, .35, .5)[j] * np.sum(np.maximum(g[2:], 0) ** 2)
        return e + .02 * (d - .62 * b) ** 2 + .3 * sum(max(0, l - v) ** 2 + max(0, v - h) ** 2 for v, l, h in ((a, 10, 92), (b, 5, 108), (d, 5, 72)))
    best = min((minimize(f, s, method='Nelder-Mead', options=dict(maxiter=1500, xatol=.05, fatol=.01)) for s in ((60, 80, 45), (40, 70, 40), (80, 60, 30))), key=lambda q: q.fun); return (sp, *best.x)
def bone3(t):
    az, el, ro, m1, m2 = t; ca, sa, ce, se = (g(math.radians(v)) for v in (az, el) for g in (math.cos, math.sin)); d0 = A(sa * ce, ca * ce, se); q = A(-ca, sa, 0); p0 = unit(q * math.cos(math.radians(ro)) + np.cross(d0, q) * math.sin(math.radians(ro))); d = [d0]; P_ = p0
    for m in (m1, m2): y = d[-1]; c, s = math.cos(math.radians(m)), math.sin(math.radians(m)); d.append(y * c + P_ * s); P_ = P_ * c - y * s
    return d, P_
def thumb_on(goal, look, long=1.0, avoid=(), start=(30, 40, 30, 25, 30)):
    """thumb = directions for hands.hand(): its tip at goal, its pulp looking along look; avoid: (point, distance) it must not enter"""
    look = unit(A(*look)); goal = A(*goal); k = long ** .6
    def pts(t): d, p = bone3(t); a = A(19, 15, 6); b = a + d[0] * 45; c = b + d[1] * 34 * k; return (a, b, c, c + d[2] * 24 * k), p
    def f(t):
        (a, b, c, e), p = pts(t); s = np.sum((e - goal) ** 2) + 90 * np.sum((p - look) ** 2) + .01 * np.sum((np.array(t) - start) ** 2); z = np.concatenate([np.linspace(b, c, 5), np.linspace(c, e, 5)])
        for q, D in avoid: g = np.linalg.norm(z - q, axis=1) - D; s += 3 * np.sum(np.minimum(g, 0) ** 2)
        return s + sum(max(0, l - v) ** 2 + max(0, v - h) ** 2 for v, l, h in zip(t, (-15, -10, -30, -12, -8), (75, 75, 110, 60, 75)))
    r = min((minimize(f, s, method='Nelder-Mead', options=dict(maxiter=4000, maxfev=4000, xatol=.02, fatol=.01)) for s in (start, (10, 55, 60, 20, 30), (50, 30, 20, 10, 20))), key=lambda q: q.fun); d, p = bone3(r.x); return [tuple(v) for v in d] + [tuple(p)]
@functools.lru_cache(None)
def grasp(rad=11.5, long=1.1, slim=.95, tilt=.24, y=74, z=26, over=1):
    """a whole fist round a bar -> fingers, thumb, c, u"""
    u = unit(A(1, tilt, 0)); c = A(0, y, z); f = [curl(i, c, u, rad, long, slim, s) for i, s in enumerate((1, 0, -1, -3))]
    o, r = bend(*f[over], over, long); o0, r0 = bend(*f[0], 0, long); m = (o[1] + o[2]) / 2 * .4 + o[2] * .6; w = m - c; out = unit(w - u * (w @ u)); goal = m + out * (r[1] * slim + 8) + u * 6
    av = [(v, (rr + 9.5) * slim) for O, R in ((o0, r0), (o, r)) for a, b, rr in ((O[1], O[2], R[1]), (O[2], O[3], R[2])) for v in np.linspace(a, b, 4)] + [(c + u * v, rad + 9) for v in (0, 10, 20, 30, 40, 50)]
    return tuple(f), thumb_on(goal, -out, long, av), c, u
def hold(S, point, dirv, palm, flip=False, s=1, arm=None, g=None, along=0, **k):
    """puts a fist on a bar we see: point, dirv (towards the blade), palm: where the palm looks. arm: the elbow, as we see it"""
    f, th, c, u = g or grasp(); q = np.diag([-1., 1, 1]) if flip else np.eye(3); a = q @ u; dirv = unit(A(*dirv)); fr = lambda y, z: frame(y, z); Z_ = A([1,0,0],[0,1,0],[0,0,-1])
    if palm is None: h_ = unit(Z_ @ (A(*point) - A(*arm))); palm = np.cross(dirv, h_) * (-1 if flip else 1)      # the hand goes on in the line of the forearm
    M = fr(dirv, A(*palm)) @ fr(a, A(0, 0, 1)).T; at = A(*point) - Z_ @ M @ (q @ (c + u * along)) * s
    e = None if arm is None else q @ M.T @ Z_ @ (A(*arm) - at) / s; n = len(S.g); h = hand(S, f, th, arm=e, **k); return place(S, n, M, at, s, flip), h
def clay(S, F, C, name, W=960, H=688, k=.5):
    from PIL import Image
    d = carve(S, W, H, F, C, [(-200, 300, 0)], k); m = d[..., 6] > 0; l = np.clip((d[..., 1:4] * unit(A(-.5, .6, -.7))).sum(-1), 0, 1) * .7 + .3 * d[..., 8]; l = np.where(d[..., 8] < .3, .1, l); Image.fromarray((np.where(m, l, .1) * 255).clip(0, 255).astype(np.uint8)).save(name)
if __name__ == '__main__':
    g = grasp(); print([[round(x) for x in f] for f in g[0]]); print([[round(x, 2) for x in t] for t in g[1]])
    S = Solid()
    for i, (dv, pl, fl) in enumerate((((0, 1, 0), (.9, 0, -.45), 0), ((0, 1, 0), (.7, 0, .7), 0), ((0, 1, 0), (0, 0, -1), 0), ((0, 1, 0), (0, 0, 1), 0), ((0, 1, 0), (1, 0, 0), 0), ((0, 1, 0), (-.9, 0, -.45), 1))):
        p = A(-230 + 230 * (i % 3), 110 - 230 * (i // 3), 900); hold(S, p, dv, pl, fl, arm=p + A(-60 if not fl else 60, -200, 100), slim=.95, long=1.1); S.group(4); S.bone(p + A(0, 70, 0), p - A(0, 70, 0), 11.5, 11.5)
    clay(S, 1200, (480, 344), 'clay.png', k=1)
