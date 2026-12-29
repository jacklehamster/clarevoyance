"""poses.py name_a|name_b ... - the eight drawings. K=1: a quick look; K=2: the real one."""
import sys, time
from cast import *
def lights(face_at, sun): return face_at, sun
def body_of(B_, lamp, power, reach, tones, cuts, rimc, rim=(.8, .4, .5), away=(.6, .8), more=None, amb=.04):
    b = render(B_, lamp); v, _ = lit(b, B_, lamp, power, reach, .04, sew=.10, thread=.5, amb=amb)
    if more: more(b)
    return shade(b, B_, v, tones, cuts, rim=rim, rimc=rimc, away=away)
def region(b, svg, was, to):
    g = pixels([fill(svg, '#fff')])[0][..., 3] > 127; b[..., 7][g & (b[..., 7] == was)] = to
def star4(x, y, s, a='#9ff0ff', b='#ffffff'): f = lambda s, k=.13: P([(x + math.cos(i * math.pi / 4) * (s if i % 2 == 0 else s * k), y + math.sin(i * math.pi / 4) * (s if i % 2 == 0 else s * k)) for i in range(8)]); return fill(f(s, .2), a) + fill(f(s * .72, .2), b)
RIM = dict(rim=(.7, .5, .5), rimw=.62)
TAKE = {'two': [(4, 4, 6, 4), (-3, 0, 5, 4), (-4, 74, 96, 48), (-8, 72, 92, 46)]}      # two fingers up, two folded

HC = S_['rim']
def hiri_a():
    """palms joined on a light that leaks out between the fingers; seen from below"""
    r = random.Random(3); S = Solid(); F_, C = 900, (480, 344); T = rot('x', 16) @ rot('y', -40); at = spot(396, 672, 440, F_); hs = []
    f = [(-1, 3, 4, 2), (0, 2, 4, 2), (1, 3, 5, 3), (3, 6, 6, 4)]; th = [(.62, .74, .22), (.30, .95, .05), (.10, .99, -.04), (-.35, 0, .93)]
    for q in (1, -1):
        n = len(S.g); M = T @ rot('y', 90 * q) @ rot('x', 3); me = at + EYE @ T @ A(-19 * q, 0, 0); arm = (EYE @ M @ np.diag([q, 1, 1])).T @ (spot(*((262, 770, 500) if q > 0 else (742, 744, 600)), F_) - me); arm = arm * 330 / np.linalg.norm(arm); h = hand(S, f, th, slim=.96, long=1.14, nail=1.15, arm=arm); w = place(S, n, M, at + EYE @ T @ A(-19 * q, 0, 0), flip=q < 0); hs.append((w, h)); a, b = w(arm * .24), w(arm * .36); S.group(4); S.add('S', a, frame(b - a, A(0, 1, 0)), (33, 36, np.linalg.norm(b - a), 3, .3, 3, 0, 0))
    inside = lambda *p: at + EYE @ T @ A(*p); lamps = [inside(0, 95, 6), inside(-4, 125, 88), inside(210, 235, 130)]; L2 = seen(inside(0, 120, 30), F_)
    d = render(S, lamps, F_, C); v = glow(d, S, lamps, power=[3.0, 1.9, .42], reach=[60, 105, 900], wrap=.05, sew=.10, thread=.5, amb=.04)
    front = shade(d, S, v, S_['tones'], (.15, .335, .95), rim=(-.8, .35, .5), rimc=HC, away=(-.5, .8), ink=(1.6, 2.0))
    for (w, h), l in zip(hs, (False, True)): side('hiri a', w, h, F_, C, l)
    hd = Head(Z.HIRI, dict(E['smug'], curl=.35, mw=1), 566, 186, 1.0, 5, True, .0007); rel = blur(hd.relief((400, 430, 330), power=2.1, reach=330, sew=0, wrap=.16), 3 * K); B_ = Solid(); bust(B_, 568, 420, 1.02, 172, False, 42, -4)
    for q, X in ((-1, 388), (1, 752)): B_.bone(A(*flatcam(X, 456, -10)), A(*flatcam(X + q * 62, 700, 40)), 48, 42, (0, 0, -1), 1, 34); B_.bone(A(*flatcam(X + q * 62, 700, 40)), A(*flatcam(X - q * 120, 748, 90)), 42, 34, (0, 0, -1), 1, 34); B_.add('E', A(*flatcam(X + q * 8, 530, 8)), EYE @ rot('z', 6 * q), (50, 78, 48), 26)
    beads(B_, 568, 388); lb = flatcam(430, 480, 230)
    def dress(b): region(b, 'M352,470 C446,574 596,664 816,694 H300Z', 1, 5)
    bt = body_of(B_, lb, 1.2, 270, S_['tones'], (.13, .36, .92), HC, rim=(.8, .35, .5), away=(.4, .8), more=dress, amb=.03)
    P_ = Page(); P_.draw(hiri_knot(hd, L2, r)).put(bt).face(hd, S_['looks'], rel).over_face(hd, hiri_cap(hd))
    P_.draw(fill('M%.0f,%.0f L%.0f,%.0f L%.0f,%.0f Z' % (*seen(inside(-6, 26, 24), F_), *seen(inside(0, 226, -4), F_), *seen(inside(12, 26, -22), F_)), '#fff0b8')).draw(''.join(creases(h['marks'], w, d, F_, C, '#4a1830', 1.0, ('hard',)) for w, h in hs), lambda l: etch(front, l, (.62, .48, .52))); P_.draw(star4(*seen(inside(0, 222, 2), F_), 40, '#ffcf4a', '#fffbe0')); return P_.finish(), L2
def hiri_b():
    """palms thrown open at us; behind her, ten arms made of light"""
    r = random.Random(5); F_, C = 680, (480, 344); S = Solid(); hs = []; lamps = []; hx, hy = 480, 250
    for q in (1, -1):                       # 1: her right hand, on the left of the picture
        n = len(S.g); M = rot('z', 13 * q) @ rot('y', 20 * q) @ rot('x', -10); at = spot(480 - 278 * q, 540, 405, F_); el = spot(480 - 176 * q, 790, 590, F_); arm = (EYE @ M @ np.diag([q, 1, 1])).T @ (el - at)
        h = hand(S, [(16, -4, 8, 6), (4, 2, 8, 6), (-8, 0, 10, 8), (-25, 0, 13, 10)], [(.88, .42, .34), (.82, .56, .02), (.72, .69, -.08), (-.48, .1, .86)], slim=1.0, long=1.10, nail=1.1, arm=arm); w = place(S, n, M, at, flip=q < 0); hs.append((w, h)); lamps.append(w((2, 74, 42))); a, b = w(unit(arm) * 34), w(unit(arm) * 62); S.group(4); S.add('S', a, frame(b - a, A(0, 1, 0)), (33, 35, np.linalg.norm(b - a), 3.5, .3, 3, 0, 0))
    for (w, h), l in zip(hs, (False, True)): side('hiri b', w, h, F_, C, l)
    d = render(S, lamps, F_, C); v = glow(d, S, lamps, power=1.6, reach=86, wrap=.06, sew=.12, thread=.5, amb=.05); front = shade(d, S, v, S_['tones'], (.14, .38, .95), rim=(0, .5, .5), rimc=HC, away=(0, .9), ink=(1.6, 2.0))
    # the arms of light: the same hands, in gold, with no flesh and no ink of their own
    G = Solid(); gs = []; FG = 1500
    for i in range(10):
        t = (i - 4.5) / 4.5; q = 1 if t < 0 else -1; a = -t * 100 + 8 * q; n = len(G.g); M = rot('z', a); y = math.radians(a); R = 268 + 74 * abs(math.sin(y)); X, Y = hx - math.sin(y) * R, 372 - math.cos(y) * R * .80; at = spot(X, Y, FG / .80 + 6 * abs(i - 4.5), FG); el = spot(hx - math.sin(y) * 60, 400 - math.cos(y) * 60, FG / .80 + 60, FG); arm = (EYE @ M @ np.diag([q, 1, 1])).T @ (el - at)
        h = hand(G, [(9, 0, 6, 5), (2, 0, 6, 5), (-5, 2, 7, 5), (-14, 4, 9, 6)], [(.80, .55, .30), (.72, .69, .02), (.62, .78, -.05), (-.48, .1, .86)], slim=.96, long=1.16, nail=0, arm=arm); w = place(G, n, M, at, flip=q < 0); gs.append((w, h)); side(f'hiri b, gold {i}', w, h, FG, C, q < 0)
    lg = [A(*spot(480, 330, 1500, FG))]; dg = render(G, lg, FG, C); vg = glow(dg, G, lg, power=1.5, reach=520, wrap=.25, sew=.10, thread=.8, amb=.12); gold = shade(dg, G, vg, {1: ('#7a3010', '#c8741c', '#ffb838', '#fff0a8')}, (.30, .56, .98), away=(0, .5), ink=(1.0, .8)); ink_ = (np.abs(gold[..., :3] - rgb(INKC)).sum(-1) < 3) & (gold[..., 3] > 0); gold[ink_, :3] = rgb('#5a1c10')
    hd = Head(Z.HIRI, dict(E['grin'], open=.86, iris=.84, low=.15), hx, hy, 1.0, 0, False, .0008); rel = blur(hd.relief((470, 520, 270), power=2.0, reach=290, sew=0, wrap=.10), 2 * K); B_ = Solid(); bust(B_, 480, 484, 1.02, 178, False, 42)
    for q in (-1, 1): B_.bone(A(*flatcam(480 + q * 176, 530, -10)), A(*flatcam(480 + q * 190, 720, 60)), 48, 44, (0, 0, -1), 1, 34)
    B_.add('E', A(*flatcam(480, 690, -20)), EYE, (196, 130, 60), 40); beads(B_, 480, 452); bt = body_of(B_, flatcam(480, 600, 330), 1.45, 330, S_['tones'], (.13, .36, 1.2), HC, rim=(0, .5, .5), away=(0, .9), more=lambda b: region(b, 'M260,470 C380,470 560,640 760,664 V760 H250Z', 1, 5), amb=.03)
    P_ = Page(); P_.put(gold).draw(hiri_knot(hd, (480, 560), r, high=.62)).put(bt).face(hd, S_['looks'], rel).over_face(hd, hiri_cap(hd)).draw(''.join(creases(h['marks'], w, d, F_, C, '#b0602c', .75) for w, h in hs), lambda l: etch(front, l, (.74, .52, .46))); return P_.finish(), (480, 420)

# ================================================================== THE KING
KC = KG['rim']; jag = lambda p, n, r: ' '.join(f'L{x + r.uniform(-3, 3):.1f},{y + (9 if i % 2 else -5) * r.uniform(.6, 1.3):.1f}' for i, (x, y) in enumerate(bez(p, n)))
def CAPE(x, y):
    """what is not ermine: the red robe under it, down the middle and below"""
    r = random.Random(2); return f'M{x},{y+66} L{x+20},{y+104} L{x+26},{y+100} L{x+48},{y+152} L{x+55},{y+148} L{x+74},{y+186} ' + jag([(x + 80, y + 190), (x + 170, y + 206), (x + 260, y + 176), (x + 330, y + 90)], 36, r) + f' L{x+420},{y+90} V760 H{x-420} V{y+90} ' + jag([(x - 330, y + 90), (x - 260, y + 176), (x - 170, y + 206), (x - 80, y + 190)], 36, r) + f' L{x-74},{y+186} L{x-55},{y+148} L{x-48},{y+152} L{x-26},{y+100} L{x-20},{y+104}Z'
def king_body(x, y, lamp, s=1.0, arm=None):
    """arm: from his shoulder to his elbow, on the page, when a hand is lifted: it must be seen to be his"""
    B_ = robe(x, y, s)
    if arm: B_.group(5); B_.bone(A(*flatcam(*arm[0], -60)), A(*flatcam(*arm[1], -20)), 74, 78, (0, 0, -1), 1, 0)
    return body_of(B_, lamp, 1.7, 330, KG['tones'], (.13, .38, 1.0), KC, away=(.6, .8), amb=.03, more=lambda b: (region(b, f'M0,{y+40} H{x-80} C{x-70},{y-10} {x-64},{y-30} {x-60},{y-60} V{y-200} H0Z M960,{y+40} H{x+80} C{x+70},{y-10} {x+64},{y-30} {x+60},{y-60} V{y-200} H960Z M{x-80},{y+30} L{x},{y+130} L{x+80},{y+30} L960,{y} V760 H0 V{y}Z', 1, 6), region(b, CAPE(x, y), 6, 5)))
def king_a(eyes=0, sly=0):
    """he already knows: eyes shut, one finger at the temple"""
    r = random.Random(8); hx, hy = 420, 290; hd = Head(Z.KING, dict(E['smirk'], open=eyes, low=sly), hx, hy, 1.06, -4, False, .0006); T_ = hd.tf(404, 250); F_, C = 900, (480, 344); S = Solid(); M = rot('z', 44) @ rot('y', -26) @ rot('x', 4); at = spot(816, 418, 500, F_); el = spot(832, 800, 530, F_); arm = (EYE @ M @ np.diag([-1, 1, 1])).T @ (el - at)
    h = hand(S, [(6, 6, 12, 8), (-2, 74, 94, 46), (-4, 78, 95, 48), (-8, 76, 92, 46)], [(.60, .62, .50), (-.30, .80, .52), (-.66, .62, .42), (-.40, -.50, -.75)], slim=1.10, long=1.03, nail=1.0, arm=arm); w = place(S, 0, M, at, flip=True); tip = h['tips'][0]; side('king a', w, h, F_, C, True); L2 = seen(w(tip), F_); print('temple', T_, 'finger tip', L2)
    u = unit(arm); a, b = w(u * 50), w(u * 330); sleeve(S, a, b, 46, 82, folds=1.6); S.group(4); a = w(u * 36); S.add('S', a, frame(b - a, A(0, 1, 0)), (42, 47, 30, 4, .4, 4, 0, 0))
    lamps = [w(tip + A(14, 2, 34)), w((10, 88, 92))]; d = render(S, lamps, F_, C); v = glow(d, S, lamps, power=[1.7, .85], reach=[90, 105], wrap=.08, sew=.12, thread=.45, amb=.05); front = shade(d, S, v, KG['tones'], (.13, .36, .92), rim=(.8, .4, .5), rimc=KC, away=(.7, .7), ink=(1.6, 2.2))
    rel = blur(hd.relief((L2[0] + 40, L2[1] + 60, 230), power=2.2, reach=300, sew=0, wrap=.14), 3 * K); bh, bf = king_hair(hd, L2, r)
    body = king_body(432, 512, flatcam(610, 330, 280), arm=((646, 580), (822, 742))); P_ = Page(); P_.draw(bh).put(body).draw(line(CAPE(432, 512), INKC, 4) + ermine(432, 512), lambda l: np.concatenate([l[..., :3], np.minimum(l[..., 3:], body[..., 3:])], -1)).face(hd, KG['looks'], rel).over_face(hd, bf + crown(hd)).draw(creases(h['marks'], w, d, F_, C, '#6a2c3c', .9), lambda l: etch(front, l, (.62, .46, .46))).draw(star4(L2[0], L2[1] - 4, 30, '#ffcf4a', '#fffbe0')); return P_.finish(), L2
def king_d():
    """and he opens them: he has read all her steps (EACH OF YOUR STEPS). The same picture as king_a, to the stitch"""
    return king_a(.74, .22)
def king_c():
    """he waits for the blow, and he looks at it. No hands: Clare's are in front of him (second/cast.py, clare_c)"""
    r = random.Random(8); L2 = (432, 560); hd = Head(Z.KING, dict(E['calm'], open=.80, low=.1), 420, 290, 1.06, -2, False, .0006); rel = blur(hd.relief((470, 420, 230), power=2.2, reach=300, sew=0, wrap=.14), 3 * K); bh, bf = king_hair(hd, L2, r)
    body = king_body(432, 512, flatcam(480, 430, 280)); P_ = Page(); P_.draw(bh).put(body).draw(line(CAPE(432, 512), INKC, 4) + ermine(432, 512), lambda l: np.concatenate([l[..., :3], np.minimum(l[..., 3:], body[..., 3:])], -1)).face(hd, KG['looks'], rel).over_face(hd, bf + crown(hd)); return P_.finish(), L2
def king_b():
    """he stops the blade between two fingers"""
    r = random.Random(8); S = Solid(); F_, C = 720, (480, 344); M = rot('z', 6) @ rot('x', 6) @ rot('y', -30); at = spot(410, 604, 330, F_); arm = A(20, -200, -70)
    h = hand(S, [(4, 4, 6, 4), (-3, 0, 5, 4), (-4, 74, 96, 48), (-8, 72, 92, 46)], [(.55, .62, .60), (-.42, .80, .42), (-.72, .60, .30), (-.40, -.50, -.75)], slim=1.10, long=1.10, nail=1.0, arm=arm); w = place(S, 0, M, at); j = h['joints']; m = (j[0] + j[3]) / 2 * .45 + (j[1] + j[4]) / 2 * .55; ax = unit(A(0, .26, -1)); tip = m + ax * 105; back = tip - ax * 700
    S.group(7); a, b = w(back), w(tip); X = w((1, 0, 0)) - w((0, 0, 0)); S.add('W', a, frame(b - a, X), (22, 2.8, np.linalg.norm(b - a), 50)); a, b = w(arm * .24), w(arm * 1.4); sleeve(S, a, b, 46, 70, folds=1.0); a = w(arm * .16); S.group(4); S.add('S', a, frame(b - a, A(0, 1, 0)), (43, 48, 34, 4, .4, 4, 0, 0)); ridge = (w(tip - ax * 420 + A(3, 0, 0)), w(tip - ax * 48 + A(3, 0, 0))); side('king b', w, h, F_, C, False)
    lamps = [w(m + A(24, -14, 26)), w(m + A(-30, 0, 40)), w((-70, 50, 96))]; L2 = seen(w(m), F_); d = render(S, lamps, F_, C); v = glow(d, S, lamps, power=[1.7, 1.5, .62], reach=[70, 70, 90], wrap=.05, sew=.12, thread=.45, amb=.05); st = d[..., 7] == 7; v[st] = glow(d, S, lamps[:2], power=[1.7, 1.5], reach=80, wrap=.05, sew=0, amb=.10)[st]
    front = shade(d, S, v, KG['tones'], (.15, .40, .92), rim=(.8, .4, .5), rimc=KC, away=(.6, .8), ink=(1.6, 2.2))
    hd = Head(Z.KING, dict(E['smirk'], open=.86, iris=.86, low=.25), 662, 268, 1.02, -3, True, .0007); rel = blur(hd.relief((470, 380, 260), power=2.0, reach=300, sew=0, wrap=.12), 3 * K); bh, bf = king_hair(hd, L2, r)
    body = king_body(674, 500, flatcam(470, 390, 270)); P_ = Page(); P_.draw(bh).put(body).draw(line(CAPE(674, 500), INKC, 4) + ermine(674, 500), lambda l: np.concatenate([l[..., :3], np.minimum(l[..., 3:], body[..., 3:])], -1)).face(hd, KG['looks'], rel).over_face(hd, bf + crown(hd)).draw([creases(h['marks'], w, d, F_, C, '#6a2c3c', 1.0), line('M%.1f,%.1f L%.1f,%.1f' % (*seen(ridge[0], F_), *seen(ridge[1], F_)), '#4a5490', 2.6)], lambda l, e: etch(over(front, np.where(st[..., None], e, 0)), l, (.62, .46, .46))); return P_.finish(), L2

# ================================================================== AMBLICO
AC = AM['rim']; SHIRT = lambda x, y: f'M{x-62},{y+44} L{x},{y+170} L{x+62},{y+44} L{x+90},{y+80} V760 H{x-90} V{y+80}Z'
def amblico_body(x, y, lamp): B_ = Solid(); bust(B_, x, y, 1.02, 164, False, 38); B_.group(5); [B_.bone(A(*flatcam(x + q * 60, y + 10, 0)), A(*flatcam(x + q * 236, y + 92, -10)), 34, 66, (0, 0, -1), 1, 0) for q in (-1, 1)]; [B_.bone(A(*flatcam(x + q * 236, y + 92, -10)), A(*flatcam(x + q * 270, y + 330, 0)), 66, 90, (0, 0, -1), 1, 40) for q in (-1, 1)]; return body_of(B_, lamp, 1.5, 300, AM['tones'], (.15, .42, 1.05), AC, more=lambda b: (region(b, f'M{x-400},{y-20} L{x-60},{y-30} L{x-62},{y+44} L{x},{y+170} L{x+62},{y+44} L{x+60},{y-30} L{x+400},{y-20} V760 H{x-400}Z', 1, 5), region(b, SHIRT(x, y), 5, 6)))
def wings(x, y, L, r): return fill(f'M{x-60},{y+30} C{x-200},{y+40} {x-330},{y-40} {x-460},{y-60} C{x-400},{y+60} {x-400},{y+120} {x-440},{y+220} H{x+440} C{x+400},{y+120} {x+400},{y+60} {x+460},{y-60} C{x+330},{y-40} {x+200},{y+40} {x+60},{y+30}Z', '#120828') + ''.join(strand([(x + q * a, y + b) for a, b in p], k, ('#120828', '#35166e', '#7a3cd8', '#5840c0'), L, 'leaf', back=(480, 0), hairs=0, r=r, ink=0) for q in (-1, 1) for p, k in (([(70, 40), (200, 50), (330, -10), (452, -56)], 40), ([(90, 80), (220, 110), (320, 90), (410, 70)], 54), ([(100, 130), (220, 180), (320, 190), (420, 200)], 50)))
def amblico_a():
    """his own hand over his face; one eye, between two fingers"""
    r = random.Random(19); hx, hy = 540, 262; hd = Head(Z.AMBLICO, dict(E['calm'], open=1.12, iris=1.0, curl=.2), hx, hy, 1.06, 4, False, .0006); F_, C = 1000, (480, 344); S = Solid(); M = rot('z', -10) @ rot('x', 10) @ rot('y', 176); at = spot(520, 566, 560, F_); el = spot(330, 860, 520, F_); arm = (EYE @ M).T @ (el - at)
    h = hand(S, [(17, 8, 10, 6), (8, 4, 8, 6), (-22, 5, 10, 8), (-35, 10, 16, 10)], [(.86, .48, .12), (.66, .72, .16), (.42, .86, .26), (-.50, .2, .84)], slim=.96, long=1.16, nail=1.3, arm=arm); w = place(S, 0, M, at); side('amblico a', w, h, F_, C, False); u = unit(arm); a, b = w(u * 40), w(u * 330); sleeve(S, a, b, 45, 84, folds=1.8); cuff(S, w(u * 28), b - a, 43, 30)
    ey = hd.tf(354, 322); L2 = ey; lamps = [w((-4, 100, 46)), A(*spot(190, 300, 455, F_))]; d = render(S, lamps, F_, C); v = glow(d, S, lamps, power=[1.6, 1.25], reach=[80, 210], wrap=.06, sew=.12, thread=.5, amb=.05); front = shade(d, S, v, AM['tones'], (.14, .40, .92), rim=(.8, .3, .4), rimc=AC, away=(.6, .7), ink=(1.7, 2.1), rimw=.6)
    rel = blur(hd.relief((ey[0] - 30, ey[1] + 60, 190), power=2.2, reach=260, sew=0, wrap=.16), 3 * K); X, Y = 548, 484
    P_ = Page(); P_.draw(wings(X, Y, ey, r) + flame(hx, hy - 10, ey, (LIL2, LIL), r, n=(15, 13), high=(250, 185), wide=(52, 46), lean=(-.5, -1), curl=.24, blow=.72, spread=1.45)).put(amblico_body(X, Y, flatcam(500, 330, 260))).draw(collar(X, Y - 6, ey, r)).face(hd, AM['looks'], rel).over_face(hd, strand([(302, 126), (252, 170), (252, 262), (276, 376)], 74, LIL, ey, 'taper', 400, hd.tf, 1.2, back=(1000, 40), hairs=.6, r=r) + amblico_locks(hd, ey, r)).draw(creases(h['marks'], w, d, F_, C, '#5a2c80', .9, ('hard',)), lambda l: etch(front, l, (.62, .50, .74))); return P_.finish(), L2
def amblico_b():
    """the user's idea: his right arm goes straight out, and his finger points at whoever looks; ten threads start from its tip"""
    r = random.Random(20); F_, C = 760, (480, 344); S = Solid(); hx, hy = 566, 236; wr, tp = spot(296, 498, 400, F_), spot(352, 452, 196, F_); y = unit((tp - wr) * A(1, 1, -1)); z = A(.62, -.78, .0); z = unit(z - y * (z @ y)); M = frame(y, z); el = spot(170, 700, 640, F_); arm = (EYE @ M).T @ (el - wr)
    h = hand(S, [(4, -2, 5, 3), (-2, 78, 98, 50), (-4, 80, 98, 50), (-8, 80, 96, 48)], [(.47, .62, .63), (-.15, .80, .58), (-.92, .30, .12), (-.1, -.35, -.93)], slim=.96, long=1.20, nail=1.25, arm=arm); w = place(S, 0, M, wr, 1.12); side('amblico b', w, h, F_, C, False)
    u = unit(arm); a, b = w(u * 40), w(u * 330); sleeve(S, a, b, 45, 84, folds=1.8); cuff(S, w(u * 30), b - a, 39, 30); tip = w(h['tips'][0]); K2 = seen(tip, F_)
    lamps = [tip + A(24, 34, -44), spot(300, 170, 215, F_)]; d = render(S, lamps, F_, C); v = glow(d, S, lamps, power=[1.5, 1.5], reach=[100, 260], wrap=.06, sew=.12, thread=.5, amb=.05); front = shade(d, S, v, AM['tones'], (.15, .40, .98), rim=(.8, .3, .4), rimc=AC, away=(.6, .7), ink=(1.7, 2.2), rimw=.6)
    hd = Head(Z.AMBLICO, dict(E['smirk'], open=1.02, iris=.94), hx, hy, 1.04, 5, False, .0009); rel = blur(hd.relief((K2[0], K2[1], 240), power=2.2, reach=300, sew=0, wrap=.14), 3 * K); X, Y = 572, 456; th = ''
    for i in range(10):
        q = i * math.tau / 10 + .22 + .10 * math.sin(i * 2.1); x, y_ = K2; f = A(math.cos(q), math.sin(q)); m = A(-f[1], f[0]) * 26 * math.sin(i * 1.7); th += f'M{x:.1f},{y_:.1f} Q{x+f[0]*300+m[0]:.0f},{y_+f[1]*300+m[1]:.0f} {x+f[0]*980:.0f},{y_+f[1]*980:.0f} '
    P_ = Page(); P_.draw(wings(X, Y, K2, r) + flame(hx, hy - 10, K2, (LIL2, LIL), r, n=(11, 10), hairs=0, high=(235, 175), wide=(52, 46), lean=(.5, -1), curl=.26, blow=.62, spread=1.4, reach=460)).put(amblico_body(X, Y, flatcam(K2[0], K2[1] + 40, 240))).draw(collar(X, Y - 6, K2, r)).face(hd, AM['looks'], rel).over_face(hd, amblico_locks(hd, K2, r, -10)).draw(line(th, '#2a0c60', 5.2) + line(th, '#f09cff', 2.6)).draw(creases(h['marks'], w, d, F_, C, '#5a2c80', .9, ('hard',)), lambda l: etch(front, l, (.62, .50, .74)))
    P_.draw(ell(*K2, 30, 30, 'none', 'stroke="#ffd8ff" stroke-width="2.4"') + star4(*K2, 34, '#e070ff', '#fff4ff')); return P_.finish(), K2
COLOURS = dict(hiri_a=46, hiri_b=32, king_a=46, king_b=46, king_c=64, king_d=46, amblico_a=46, amblico_b=40)      # as many as 60 KB allow
SEE = dict(desiris=(40, 60, 170), hiri=(120, 50, 20), king=(120, 30, 40), amblico=(70, 30, 130))
if __name__ == '__main__':
    for n in sys.argv[1:]:
        t = time.time(); im, L = globals()[n](); f = f'{n}.png'; s = save(im, f, COLOURS[n]); big(s, f'see_{n}.png', SEE[n[:-2]]); print(f, os.path.getsize(f) // 1024, 'KB, power at', (round(L[0]), round(L[1])), f'{time.time()-t:.0f}s')
