from hands import *
W, H = 960, 688
def spot(px, py, z, F, C): return A((px - C[0]) / F * z, -(py - C[1]) / F * z, z)
def desiris():
    """-> the hand at us, the arm behind, F, C, and how each goes from the hand to the eye"""
    S = Solid(); F, C = 640, (480, 344); M = rot('z', 12) @ rot('y', 16) @ rot('x', -9)
    at = spot(292, 590, 268, F, C); inv = lambda v: (A([1,0,0],[0,1,0],[0,0,-1]) @ M).T @ (A(*v) - at)
    elbow = inv((14, -254, 516)); ha = hand(S, [(15, -2, 13, 10), (3, 8, 8, 6), (-8, 0, 16, 12), (-26, -2, 18, 13)], [(.86, .42, .42), (.80, .60, .05), (.66, .75, -.05), (-.50, .1, .85)], slim=.90, long=1.20, nail=1.5, arm=elbow)
    w = place(S, 0, M, at); a = w(unit(elbow) * 40); b = A(60, -330, 640); S.group(5); S.add('S', a, frame(b - a, A(0, 1, 0)), (52, 66, np.linalg.norm(b - a), 2.5, 6, 5, .8, 1.0))
    S.group(6); S.add('S', w(unit(elbow) * 24), frame(w(elbow) - at, A(0, 1, 0)), (48, 51, 30, 3.5, .6, 4, 0, 0))
    S2 = Solid(); M2 = rot('z', -36) @ rot('y', 32) @ rot('x', 8)
    hb = hand(S2, [(15, 2, 12, 8), (3, -8, 10, 6), (-8, 8, 22, 12), (-24, 0, 16, 10)], [(.85, .5, .3), (.75, .7, 0), (.6, .8, 0), (-.5, .1, .8)], slim=.90, long=1.16, nail=1.4, arm=(0, -120, 0)); w2 = place(S2, 0, M2, spot(836, 436, 860, F, C), flip=True)
    a = w2((0, -34, 0)); b = spot(716, 566, 960, F, C); S2.group(5); S2.add('S', a, frame(b - a, A(0, 1, 0)), (46, 86, np.linalg.norm(b - a), 2.5, 8, 5, .8, 2.0)); S2.group(6); S2.add('S', w2((0, -20, 0)), frame(b - a, A(0, 1, 0)), (43, 46, 26, 3, .6, 4, 0, 0))
    return (S, w, ha), (S2, w2, hb), F, C
def hiri():
    """palms joined; seen from below, from her right side. The thumbs are towards her, the little fingers towards us"""
    S = Solid(); F, C = 1000, (480, 344); T = rot('x', 14) @ rot('y', -42); at = spot(410, 652, 560, F, C); D = A([1,0,0],[0,1,0],[0,0,-1]); out = []
    f = [(-1, 3, 4, 2), (0, 2, 4, 2), (1, 3, 5, 3), (3, 6, 6, 4)]; th = [(.62, .74, .22), (.30, .95, .05), (.10, .99, -.04), (-.35, 0, .93)]
    for q in (1, -1):
        n = len(S.g); M = T @ rot('y', 90 * q) @ rot('x', 3); arm = A(-40, -230, -210); h = hand(S, f, th, slim=.96, long=1.14, nail=1.15, arm=arm)
        w = place(S, n, M, at + D @ T @ A(-19 * q, 0, 0), flip=q < 0); out.append((w, h)); a, b = w(arm * .30), w(arm * .42); S.group(4); S.add('S', a, frame(b - a, A(0, 1, 0)), (33, 36, np.linalg.norm(b - a), 3, .3, 3, 0, 0))
    inside = lambda x, y, z: at + D @ T @ A(x, y, z)
    return S, out, inside, F, C
def king():
    """two fingers up, the blade between them, the thumb over the two others"""
    S = Solid(); F, C = 720, (480, 344); M = rot('z', 6) @ rot('x', 6) @ rot('y', -30); at = spot(410, 604, 330, F, C)
    arm = A(20, -200, -70); r = hand(S, [(4, 4, 6, 4), (-3, 0, 5, 4), (-4, 74, 96, 48), (-8, 72, 92, 46)], [(.55, .62, .60), (-.42, .80, .42), (-.72, .60, .30), (-.40, -.50, -.75)], slim=1.10, long=1.10, nail=1.0, arm=arm); w = place(S, 0, M, at)
    j = r['joints']; m = (j[0] + j[3]) / 2 * .45 + (j[1] + j[4]) / 2 * .55; ax = unit(A(0, .26, -1)); tip = m + ax * 105; back = tip - ax * 700
    S.group(7); a, b = w(back), w(tip); X = w((1, 0, 0)) - w((0, 0, 0)); S.add('W', a, frame(b - a, X), (22, 2.8, np.linalg.norm(b - a), 50))
    a, b = w(arm * .24), w(arm * 1.4); S.group(5); S.add('S', a, frame(b - a, A(0, 1, 0)), (46, 70, np.linalg.norm(b - a), 3, 6, 5, .8, 1.0)); a = w(arm * .16); S.group(4); S.add('S', a, frame(b - a, A(0, 1, 0)), (43, 48, 34, 4, .4, 4, 0, 0))
    return S, w, r, m, F, C, (w(tip - ax * 420 + A(3, 0, 0)), w(tip - ax * 48 + A(3, 0, 0)))
if __name__ == '__main__':
    import sys
    from PIL import Image
    for n in sys.argv[1:]:
        r = globals()[n](); S, F, C = (r[0] if isinstance(r[0], Solid) else r[0][0]), r[-2], r[-1]; d = carve(S, W, H, F, C, [(-200, 300, 0)], 1, n); m = d[..., 6] > 0; l = np.clip((d[..., 1:4] * unit(A(-.5, .6, -.7))).sum(-1), 0, 1) * .6 + .4 * d[..., 8]
        Image.fromarray((np.where(m, l, .1) * 255).clip(0, 255).astype(np.uint8)).save(f'clay_{n}.png')
