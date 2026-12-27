"""hands.py - a hand made of its bones and its flesh, posed by the angles of its joints.
Right hand, in millimetres: 0,0,0 is the wrist, x goes to the thumb, y to the fingers, z comes out of the palm. flip=True: the left hand."""
import math, os, subprocess
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); A = lambda *a: np.array(a, float)
def unit(v): return v / max(1e-9, np.linalg.norm(v))
def rot(ax, deg):
    t = math.radians(deg); c, s = math.cos(t), math.sin(t)
    return dict(x=A([1, 0, 0], [0, c, -s], [0, s, c]), y=A([c, 0, s], [0, 1, 0], [-s, 0, c]), z=A([c, -s, 0], [s, c, 0], [0, 0, 1]))[ax]
def frame(y, z):
    """columns x, y, z: y kept, z as near to the one asked as it can be"""
    y = unit(y); z = unit(z - y * np.dot(z, y)); return np.stack([np.cross(y, z), y, z], 1)

class Solid:
    """groups of prims, in the space of the hand, later moved to the space of the camera"""
    def __init__(s): s.g = []
    def group(s, mat, root=-1, k=0): s.g.append(dict(mat=mat, root=root, k=k, p=[])); return len(s.g) - 1
    def add(s, kind, c, R, par, k=0, sub=0): s.g[-1]['p'].append([kind, sub, k, np.array(c, float), np.array(R, float), list(par) + [0] * (8 - len(par))])
    def bone(s, a, b, ra, rb, z=(0, 0, 1), flat=1, k=0): a, b = np.array(a, float), np.array(b, float); s.add('C', a, frame(b - a, np.array(z, float)), (ra, rb, np.linalg.norm(b - a), flat), k)

#            where the knuckle is    the three bones   half widths at the joints and the tip
FINGERS = (((26, 92, -2), (44, 27, 21), (10.2, 9.1, 8.2, 6.1)), ((5, 96, -5), (48, 31, 22), (10.5, 9.4, 8.4, 6.2)), ((-15, 90, -3.5), (45, 29, 21.5), (10.0, 8.8, 7.9, 5.9)), ((-32, 79, 1), (37, 22.5, 19.5), (8.8, 7.6, 6.9, 5.1)))
def hand(S, fingers, thumb, slim=1.0, long=1.0, nail=1.0, arm=(0, -150, 0), cup=0, mat=1):
    """fingers: index to little, (spread, bend at the knuckle, middle joint, last joint) in degrees, spread is towards the thumb.
    thumb: (direction of its first bone, of the second, of the third, where the pulp looks)"""
    J = []; marks = [('palm', [(33, 66, 6), (16, 62, 13), (2, 42, 9), (5, 12, 14)], (0, 0, 1)), ('palm', [(32, 69, 8), (14, 67, 13), (-6, 58, 9), (-22, 42, 18)], (0, 0, 1)), ('palm', [(-29, 61, 12), (-18, 64, 14), (0, 72, 14), (11, 92, 14)], (0, 0, 1)), ('palm', [(-20, 3, 17), (-8, 0, 19), (8, 0, 19), (20, 3, 17)], (0, 0, 1))]; root = S.group(mat); f0 = len(S.g) - 1; K = [A(*k) for k, _, _ in FINGERS]
    if cup: K = [k + A(0, 0, cup * (abs(k[0] + 3) / 30) ** 2 * 6) for k in K]
    for i, (k, base) in enumerate(zip(K, ((11, 24, -2), (3, 25, -3), (-6, 23, -2), (-13, 20, 0)))): S.bone(base, k, 11 * slim, (11.2, 11.4, 11, 10.2)[i] * slim, flat=1.0, k=9)
    S.bone((0, -12, -1), (0, 20, -1), 26 * slim, 27 * slim, flat=.70, k=12)                                       # the wrist
    S.add('E', (-3, 88, 6), rot('z', 9), (34 * slim, 14, 8), 8)                                                  # the row of pads under the fingers
    t0 = A(19, 15, 6); d = [unit(A(*v)) for v in thumb[:3]]; pulp = A(*thumb[3]); t1 = t0 + d[0] * 45; t2 = t1 + d[1] * 34 * long ** .6; t3 = t2 + d[2] * 24 * long ** .6
    mid = (t0 + t1) / 2 + unit(pulp) * 2; S.add('E', mid * .8 + A(14, 40, 9) * .2, frame(d[0], pulp), (16 * slim, 33, 15), 9)      # the mound of the thumb
    S.add('E', (-23 * slim, 38, 8), rot('z', 4), (13.5 * slim, 34, 12), 9)                                         # and the one across from it
    S.bone(t0 + d[0] * 30, K[0] * A(.95, .72, 1), 7, 9, k=16)                                                       # the skin between thumb and forefinger
    S.add('E', (1, 56, 24), rot('z', -20), (13, 27, 13), 12, 1)                                                    # the hollow
    way = [rot('z', -f[0]) @ rot('x', f[1] * .8) @ A(0, 1, 0) for f in fingers]
    for i in range(3): S.bone(K[i] + way[i] * 14 + A(0, 0, 2), K[i + 1] + way[i + 1] * 14 + A(0, 0, 2), 7.5 * slim, 7.5 * slim, k=7)   # the skin between the fingers
    if arm is not None: S.bone((0, -8, -1), A(*arm), 25 * slim, 36 * slim, flat=.80, k=16)
    tips = []
    for i, ((k, L, r), (sp, a, b, c)) in enumerate(zip(FINGERS, fingers)):
        S.group(mat, root, 11); r = [q * slim for q in r]; R = rot('z', -sp) @ rot('x', a); p = K[i]; L = [q * long for q in L]; nails = []
        for j, more in enumerate((0, b, c)):
            R = R @ rot('x', more); y, z = R[:, 1], R[:, 2]; q = p + y * L[j]; S.bone(p, q, r[j] * (1.0 if j else 1.02), r[j + 1] * (.97 if j < 2 else 1), z, .96, k=0 if j == 0 else 5)
            if j == 0: S.add('E', p + y * L[0] * .52 + z * 2.6, R, (r[0] * .96, L[0] * .46, r[0] * .84), 8)
            elif j == 1: S.add('E', p + y * L[1] * .5 + z * 2.0, R, (r[1] * .97, L[1] * .52, r[1] * .84), 8); S.add('E', p - z * 1.0, R, (r[1] * .93, r[1] * 1.5, r[1] * .97), 7)
            else: S.add('E', p + y * L[2] * .55 + z * 1.8, R, (r[2] * .95, L[2] * .55, r[2] * .84), 4); nails.append((p, y, z, R, r[2], L[2]))
            if j < 2:                               # where it folds: one line on the soft side, two on the hard one
                X = R[:, 0]; w = r[j + 1]; marks.append(('soft', [q + X * w * u + z * w * v for u, v in ((-.86, .62), (-.35, 1.0), (.35, 1.0), (.86, .62))], z)); f = math.degrees(math.radians(b if j == 0 else c)); bent = max(0, 1 - f / 45)
                if bent > .1:
                    for o, l in ((-2.4, .62), (1.2, .74), (4.2, .5)) if j == 0 else ((0, .5),): marks.append(('hard', [q + y * o * bent + X * w * u * l - z * w * v for u, v in ((-1, .80), (-.35, 1.0), (.35, 1.0), (1, .80))], -z))
            p = q
            J.append(p)
        tips.append(p)
        if nail:
            p, y, z, R, w, l = nails[0]; S.group(mat + 1); S.add('E', p + y * l * (.66 + .16 * (nail - 1)) - z * (w * .66), R @ rot('x', 5), (w * .74, l * .40 * nail, w * .34))
    S.group(mat, root, 13); r = [q * slim for q in (13.2, 11.4, 10.4, 7.0)]; R = [frame(v, pulp) for v in d]
    S.bone(t0, t1, r[0], r[1], pulp, .95); S.add('E', (t0 + t1) / 2, R[0], (r[0], 20, r[0]), 5); S.bone(t1, t2, r[1] * .98, r[2] * .92, pulp, .92, k=5); S.add('E', t1 - R[1][:, 2] * 1.5, R[1], (r[1] * 1.0, r[1], r[1] * .95), 4)
    S.bone(t2, t3, r[2] * .95, r[3], pulp, .86, k=4); S.add('E', t2 + d[2] * 12 + R[2][:, 2] * 1.6, R[2], (r[2] * .96, 15, r[2] * .80), 4)
    if nail: S.group(mat + 1); S.add('E', t2 + d[2] * 17 * (1 + .1 * (nail - 1)) - R[2][:, 2] * r[2] * .56, R[2] @ rot('x', 4), (r[2] * .78, 10.5 * nail, r[2] * .32))
    return dict(tips=tips, knuckles=K, thumb=(t0, t1, t2, t3), joints=J, marks=marks)

def place(S, start, M, at, s=1, flip=False):
    """from the hand to the eye. M: a rotation as we see it (x right, y up, z towards us); at: where 0,0,0 goes, z being how far"""
    D = A([1, 0, 0], [0, 1, 0], [0, 0, -1]) @ M @ (np.diag([-1, 1, 1]) if flip else np.eye(3)); at = np.array(at, float)
    for g in S.g[start:]:
        for p in g['p']: p[3] = D @ p[3] * s + at; p[4] = D @ p[4]; n = dict(C=(0, 1, 2), E=(0, 1, 2), B=(0, 1, 2, 3), W=(0, 1, 2, 3), S=(0, 1, 2, 3, 4, 7))[p[0]]; p[5] = [v * s if i in n else v for i, v in enumerate(p[5])]; p[2] *= s
        g['k'] *= s
    return lambda v: D @ np.array(v, float) * s + at
def size(p):
    k, _, _, c, R, q = p
    if k in 'CS': return [(c, max(q[0], q[1]) * 1.25), (c + R[:, 1] * q[2], max(q[0], q[1]) * 1.25)]
    if k == 'W': return [(c + R[:, 1] * q[2] * i / 8, q[0] * 1.3) for i in range(9)]
    return [(c, max(q[:3]))]
def carve(S, W, H, F, C, lights, k=1, tmp='scene'):
    """-> an array H x W x (z, normal 3, x, y, group+1, matter, fold, light 0, light 1 ...)"""
    o = [f'cam {round(W*k)} {round(H*k)} {F*k} {C[0]*k} {C[1]*k}'] + ['light %f %f %f' % tuple(l) for l in lights]
    for g in S.g:
        q = [x for p in g['p'] if not p[1] for x in size(p)]; c = sum(np.array(a) for a, _ in q) / len(q); r = max(np.linalg.norm(a - c) + b for a, b in q) + g['k'] * .3 + 2
        o.append('group %d %d %f %f %f %f %f' % (g['mat'], g['root'], g['k'], *c, r)); o += [f"{p[0]} {p[1]} {p[2]:.4f} " + ' '.join('%.5f' % v for v in list(p[3]) + list(p[4].T.ravel()) + p[5]) for p in g['p']]
    r = subprocess.run([os.environ.get('CARVE', HERE + '/../../../build/carve'), '/dev/stdin', '/dev/stdout'], input='\n'.join(o).encode(), stdout=subprocess.PIPE, check=True).stdout      # through pipes: 100 MB that never touch the disk
    w, h, n = np.frombuffer(r, np.int32, 3); return np.frombuffer(r, np.float32, offset=12).reshape(h, w, n).copy()

def side(name, w, h, F, C, left):
    """handedness, worked out from the bones: says which side of the hand the thumb is on in the picture"""
    q = lambda v: (lambda p: A(p[0] / p[2] * F + C[0], -p[1] / p[2] * F + C[1]))(w(v)); a, b, t = q((0, 0, 0)), q((-4, 95, -3)), q(h['thumb'][1]); u = unit(b - a); s = u[0] * (t - a)[1] - u[1] * (t - a)[0]
    n = unit(w((0, 60, 1)) - w((0, 60, 0))); palm = n @ unit(w((0, 60, 0))) < 0; want = 1 if palm != left else -1      # the knuckle of the thumb, not its tip, which may be folded over the palm. Fingers up, palm to us: the thumb of a right hand is on the right of the picture, of a left hand on the left; the back turns it round
    print(f"{name}: {'left' if left else 'right'} hand, {'palm' if palm else 'back'} to us ({abs(n @ unit(w((0, 60, 0)))):.2f}), fingers go {math.degrees(math.atan2(-u[1], u[0])):.0f} deg, thumb on the {'right' if s > 0 else 'left'} of them (its knuckle; its tip is at {q(h['thumb'][3]).round()}):", 'right' if (s > 0) == (want > 0) else 'WRONG')
