"""cast.py [name_pose ...] - clare, the twins, the man and his cat: the gesture held (a), then let go (b). Same light, tones and ink as draw.py"""
import sys
from draw import *
from grip import hold, grasp, thumb_on, curl
from scenes import spot
from pack import pack
FOC = {}                                                                 # where the power is, in pixels
def say(name, w, h, Fo, C, left, fold=False):
    """handedness from the row of knuckles (good for a fist too): from the little finger to the forefinger is the side of the thumb"""
    q = lambda v: A(*seen(w(v), Fo, C)); a, b = q((0, 0, 0)), q((-4, 95, -3)); k = q(h['knuckles'][0]) - q(h['knuckles'][3]); f = b - a; n = unit(w((0, 60, 1)) - w((0, 60, 0))); e = n @ unit(w((0, 60, 0))); palm = e < 0
    s = f[0] * k[1] - f[1] * k[0]; want = 1 if palm != left else -1; way = lambda v: ' '.join(filter(None, ('right' if v[0] > .38 else 'left' if v[0] < -.38 else '', 'down' if v[1] > .38 else 'up' if v[1] < -.38 else '')))
    print(f"  {name}: {'left' if left else 'right'} hand, {'palm' if palm else 'back'} to us ({abs(e):.2f}), fingers leave the wrist to the {way(unit(f))}, thumb side: {way(unit(k))}:", 'ok' if (s > 0) == (want > 0) else 'WRONG' if abs(e) > .25 else 'edge on')
def sleeve(S, a, b, ra, rb, mat=5, cuff=None, wall=2.5, folds=6, n=5, tw=.8, hem=1.0, hemw=26):
    """from the wrist a to the elbow b"""
    a, b = A(*a), A(*b); S.group(mat); S.add('S', a, frame(b - a, A(0, 1, 0)), (ra, rb, np.linalg.norm(b - a), wall, folds, n, tw, hem))
    if cuff: u = unit(b - a); S.group(cuff); S.add('S', a - u * 4, frame(b - a, A(0, 1, 0)), (ra * 1.03, ra * 1.06, hemw, wall + 1, .5, 4, 0, 0))
def body(B_, lamp, name, power, reach, **k):
    d = render(B_, lamp, name); ls = lamp if isinstance(lamp, list) else [lamp]; return d, glow(d, B_, ls, power=power, reach=reach, wrap=.04, sew=.10, thread=.5, amb=.03, **k)
def face_of(rel, dark, half, full, a=.13, b=.35): return np.where((rel > b)[..., None], full, np.where((rel > a)[..., None], half, dark))
def locks_(ps, pal, L, r, tf=None, kind='taper', reach=420, gain=1.2, back=None, hairs=1, k=1.0): return ''.join(strand(p, w * k, pal, L, kind, reach, tf, gain, back=back, hairs=hairs, r=r) for p, w in ps)
def stack(*q):
    im = q[0]
    for l in q[1:]: im = over(im, l)
    return im

# ------------------------------------------------------------------ Clare
RED = ('#4c0c22', '#b4241c', '#ff8c4c', '#8f7cff'); RED2 = ('#34081e', '#7e1420', '#e0502c', '#5a4cc8')
C_SKIN = ('#33184c', '#a3586c', '#ffd8c4', '#fbfdff'); C_NAIL = ('#5a3066', '#d08a94', '#ffe8e0', '#ffffff'); CLOTH = ('#0c1140', '#1f3f9e', '#5c98f4', '#d4ecff'); CREAM = ('#3a2f66', '#8f84b4', '#f4ecdc', '#ffffff'); GOLD_ = ('#4a2430', '#b0702a', '#ffd25e', '#fffbe0'); STEEL = ('#24306c', '#5f8fe0', '#c4e6ff', '#ffffff'); GRIP = ('#200a20', '#5c2424', '#b05a34', '#ffc890')
C_COLD = {1: '#7f7ce0', 2: '#b0b8ff', 5: '#4a6ce0', 6: '#8f98e8', 4: '#ffb060', 7: '#8fb8ff', 8: '#7a5cb0'}
C_DARK = dict(skin='#43244f', sk2='#371c48', sk3='#2c1540', blush='#5c2c54', white='#a8b4e8', lash='#12061c', brow='#4a1424', lip='#8a2c48', lipi='#260a1c', iris=('#16307c', '#3f86e8', '#b8ecff'))
C_HALF = dict(skin='#b06c7c', sk2='#955468', sk3='#7a4060', blush='#c86a70', white='#e4e8ff', lash='#1c0a1c', brow='#7a2420', lip='#c04450', lipi='#4a1024', iris=('#16307c', '#3f86e8', '#b8ecff'))
C_FULL = dict(skin='#ffe2d0', sk2='#f0bca8', sk3='#cc8a84', blush='#ffb09c', white='#ffffff', lash='#2a0f1e', brow='#a83a1c', lip='#e0525c', lipi='#7e2430', iris=('#16307c', '#3f86e8', '#b8ecff'))
def sword3(S, G, u, flat, L, hw=15, hilt=178, guard=58, rh=11.5):
    """G: the middle of the guard, u: towards the point, in the space of the eye. flat: where the flat of the blade looks"""
    u = unit(u); X = np.cross(u, unit(flat)); S.group(7); S.add('W', G + u * 4, frame(u, A(*flat)), (hw, 3.4, L, 58)); S.group(8); S.bone(G, G - u * hilt, rh, rh * .92)
    S.group(4); S.bone(G - X * 4, G + X * guard + u * 7, 8, 5.5, k=4); S.bone(G + X * 4, G - X * guard + u * 7, 8, 5.5, k=4); S.add('E', G, frame(u, A(*flat)), (14, 13, 11), 6); S.add('E', G + X * guard + u * 7, np.eye(3), (7.5, 7.5, 7.5), 2); S.add('E', G - X * guard + u * 7, np.eye(3), (7.5, 7.5, 7.5), 2)
    S.add('E', G - u * (hilt + 6), np.eye(3), (15, 15, 15), 3)
    for i in range(1, 4): S.bone(G - u * (hilt - 12 * i) - X * .1, G - u * (hilt - 12 * i) + X * .1, rh * 1.12, rh * 1.12)
def coat(x, y, s=1):
    """where her cloak and her tunic are, round the hollow of the throat; and the gold edge with the blue stone"""
    t = lambda d: re.sub(r'(-?[\d.]+),(-?[\d.]+)', lambda q: f'{x + float(q[1]) * s:.1f},{y + float(q[2]) * s:.1f}', d)
    e = t('M-58,-20 C-44,8 -20,36 0,48 C-22,110 -52,170 -62,260') + ' ' + t('M58,-20 C44,8 20,36 0,48 C22,110 52,170 62,260')
    return fill(t('M-240,-90 L-58,-20 C-44,8 -20,36 0,48 C20,36 44,8 58,-20 L240,-90 L300,320 L-300,320Z'), '#fff'), fill(t('M0,48 C-22,110 -52,170 -62,260 L-62,320 L62,320 L62,260 C52,170 22,110 0,48Z'), '#fff'), line(e, INKC, 8.5) + line(e, '#8a4c28', 5.5) + line(e, '#ffd25e', 2.4) + ell(x, y + 50 * s, 14.5, 17, INKC) + ell(x, y + 50 * s, 12, 14.5, '#e0a040') + ell(x, y + 50 * s, 8.5, 11, '#1f4fc0') + ell(x - 2, y + 46 * s, 4, 5, '#c4e6ff')
CAP = fill('M204,318 C176,190 214,112 306,108 C400,108 436,190 402,322 C400,250 392,196 352,168 C300,176 226,220 204,318Z', RED[0], f'stroke="{INKC}" stroke-width="2.4"')
def clare_a():
    r = random.Random(12); S = Solid(); Fo, C = 900, (480, 344); CX = 452; G = spot(500, 384, 590, Fo, C); u = A(0, .968, .25); V_ = A(1, 1, -1); d = u * V_
    sword3(S, G, u, A(.10, .25, -1), 560, 12.5, 178); hs = []; g = grasp()
    for q, al, el in ((False, 50, spot(150, 720, 760, Fo, C)), (True, 131, spot(830, 760, 760, Fo, C))):
        n = len(S.g); w, h = hold(S, G - u * al, d, (-.86 if q else .86, 0, -.50 if not q else -.42), q, 1, el, g, slim=.90, long=1.10, nail=1.2); hs.append((w, h, q)); a = w((0, -30, 0)); sleeve(S, a, a + unit(el - a) * (np.linalg.norm(el - a) + 90), 37, 80, 5, 4, folds=7)
    lamps = [G + A(0, 42, -95), G + u * 170 + A(0, 0, -80)]; L2 = (510, 240); FOC['clare_a'] = seen(G + u * 70, Fo, C)
    dd = render(S, lamps, 'ca', Fo, C); v = glow(dd, S, lamps, power=[1.15, 1.35], reach=[125, 150], wrap=.05, sew=.10, thread=.5, amb=.05); st = dd[..., 7] == 7; v[st] = .62 + .5 * np.clip(dd[..., 1][st] * 6, -1, 1)
    front = shade(dd, S, v, {1: C_SKIN, 2: C_NAIL, 4: GOLD_, 5: CLOTH, 7: STEEL, 8: GRIP}, (.16, .40, .92), rim=(.8, .4, .5), rimc=C_COLD, away=(.5, .8), ink=(1.4, 1.9))
    for w, h, q in hs: say('clare a', w, h, Fo, C, q)
    hd = Head(Z.CLARE, dict(E['calm'], open=0, curl=.12), 444, 208, 1.10, -3); tf = hd.tf; LB = (520, 330, 250); rel = blur(hd.relief(LB, power=1.9, reach=280, sew=0, wrap=.10), 2 * K)
    B_ = Solid(); bust(B_, CX, 452, 1.02, 158, True, 36); lb = [flatcam(500, 420, 220)]; bd, vb = body(B_, lb, 'cb', 1.2, 200)
    long_ = ''
    for pal, n, w, k in ((RED2, 13, 96, 1.12), (RED, 13, 78, .92)):
        for i in sorted(range(n), key=lambda i: -abs(i - (n - 1) / 2) + r.uniform(-1.5, 1.5)):
            t = (i + .5) / n * 2 - 1; s = 1 if t > 0 else -1; m = abs(t); x, y = 448 + t * 94, 150 - 40 * (1 - m); X = 456 + s * (150 + 330 * m) * k * r.uniform(.85, 1.1); Y = 560 - 330 * m + r.uniform(-60, 60)
            long_ += strand([(x, y), (x + s * (60 + 90 * m), y - 60 * m + 40), (x + s * (90 + 120 * m), 330 + 170 * (1 - m)), (X, Y)], w * r.uniform(.75, 1.2), pal, L2, 'taper', 330, back=(480 + s * 700, -100), hairs=.35, r=r)
    ed = lambda d_: line(d_, INKC, 11) + line(d_, '#7a4a2c', 7.5) + line(d_, '#ffd25e', 3.4); blue = ('#0b0f38', '#1c3488', '#4f86ea', '#3350b8'); cl = ''
    for s in (-1, 1):
        q = lambda p: [(478 + s * a, b) for a, b in p]; edge = q([(110, 466), (220, 470), (330, 440), (462, 340), (430, 440), (424, 560), (470, 720)]); cl += fill(B(edge) + ' L%d,700 Z' % (478 + s * 60), blue[0]) + locks_([(q([(110, 490), (240, 480), (340, 470), (430, 400)]), 46), (q([(130, 540), (240, 560), (330, 580), (400, 690)]), 60), (q([(110, 600), (180, 630), (240, 660), (280, 720)]), 50)], blue, L2, r, None, 'leaf', 420, 1, (478 + s * 700, 0), 0) + ed(B(edge[3:]))
    fr = locks_([([(326, 126), (214, 104), (176, 210), (140, 360)], 48), ([(330, 128), (232, 114), (190, 230), (186, 430)], 38), ([(344, 128), (424, 112), (446, 210), (470, 330)], 40), ([(344, 130), (408, 134), (426, 230), (436, 400)], 30), ([(338, 134), (290, 166), (244, 216), (212, 306)], 40), ([(342, 134), (352, 186), (380, 226), (410, 270)], 33), ([(338, 134), (346, 186), (350, 230), (336, 276)], 26), ([(336, 134), (306, 182), (282, 226), (250, 284)], 32), ([(338, 134), (322, 186), (314, 230), (296, 276)], 28)], RED, L2, r, tf, 'taper', 420, 1.25, (1000, 0), .4, 1.06)
    lay = pixels([long_ + cl, hd.draw(C_DARK), hd.draw(C_HALF), hd.draw(C_FULL), *coat(CX, 452)[:2], hd.svg(CAP) + fr, coat(CX, 452)[2]])
    m = bd[..., 6] > 0; bd[..., 7][mask(lay[4]) & m] = 5; bd[..., 7][mask(lay[5]) & m] = 6; bt = shade(bd, B_, vb, {1: C_SKIN, 5: CLOTH, 6: CREAM}, (.14, .38, .95), rim=(.8, .4, .5), rimc=C_COLD, away=(.5, .8))
    cr = pixels([''.join(creases(h['marks'], w, dd, Fo, C, '#6a3458', 1.0, ('soft', 'hard')) for w, h, _ in hs)])[0]
    return stack(lay[0], bt, lay[-1], face_of(rel, lay[1], lay[2], lay[3]), lay[6], etch(front, cr, (.62, .46, .56)))
def clare_b():
    r = random.Random(7); S = Solid(); Fo, C = 640, (480, 344); CX = 566; G = spot(414, 420, 372, Fo, C); d = unit(A(-.60, .74, .30)); V_ = A(1, 1, -1); u = d * V_
    sword3(S, G, u, unit(A(-.10, -.25, -1)), 420, 21, 178); hs = []; g = grasp()
    for q, al, el in ((False, 50, spot(250, 720, 720, Fo, C)), (True, 131, spot(900, 650, 780, Fo, C))):
        w, h = hold(S, G - u * al, d, None, q, 1, el, g, slim=.90, long=1.10, nail=1.2); hs.append((w, h, q)); a = w((0, -6, 0)); a = a + unit(el - a) * 52; sleeve(S, a, a + unit(el - a) * (np.linalg.norm(el - a) + 90), 46, 80, 5, 4, folds=7)
    lamps = [G + u * 40 + A(40, 50, -75), G + u * 170 + A(20, 30, -90)]; L2 = seen(G + u * 90, Fo, C); FOC['clare_b'] = L2
    dd = render(S, lamps, 'ca', Fo, C); v = glow(dd, S, lamps, power=[1.5, 1.5], reach=[130, 130], wrap=.05, sew=.10, thread=.5, amb=.05); st = dd[..., 7] == 7; pz = np.linalg.norm(np.stack([dd[..., 4], dd[..., 5], dd[..., 0]], -1) - (G + u * 150), axis=-1); v[st] = (1.25 - pz[st] / 210) * np.where(dd[..., 1:4][st] @ np.cross(u, unit(A(-.10, -.25, -1))) > 0, 1.0, .42)
    front = shade(dd, S, v, {1: C_SKIN, 2: C_NAIL, 4: GOLD_, 5: CLOTH, 7: STEEL, 8: GRIP}, (.16, .40, .92), rim=(.8, .4, .5), rimc=C_COLD, away=(.5, .8), ink=(1.5, 2.1))
    for w, h, q in hs: say('clare b', w, h, Fo, C, q)
    hd = Head(Z.CLARE, dict(E['angry'], mouth='line', mw=.86, curl=-.75, low=.22, iris=.80, crease=.6, open=.66), 588, 222, 1.06, 5); tf = hd.tf; LB = (420, 330, 270); rel = blur(hd.relief(LB, power=2.0, reach=360, sew=0, wrap=.10), 2 * K)
    B_ = Solid(); bust(B_, CX, 456, 1.02, 150, True, 36); bd, vb = body(B_, [flatcam(400, 440, 230)], 'cb', 1.3, 260)
    hair = ''
    for pal, n, w, k in ((RED2, 13, 104, 1.1), (RED, 13, 84, .92)):
        for i in sorted(range(n), key=lambda i: -abs(i - (n - 1) / 2) + r.uniform(-1.5, 1.5)):
            t = (i + .5) / n; a = math.radians(-118 + 176 * t); x, y = 592 + 84 * math.cos(a), 172 + 84 * math.sin(a); Q = (330 + 120 * math.sin(t * 3)) * k * r.uniform(.82, 1.12); dy = -200 + 460 * t
            hair += strand([(x, y), (x + math.cos(a) * Q * .35 + 40, y + math.sin(a) * Q * .30), (x + Q * .72, y + dy * .55 - 60 + r.uniform(-30, 30)), (x + Q * 1.12, y + dy + r.uniform(-50, 50))], w * r.uniform(.75, 1.25), pal, L2, 'taper', 460, None, 1.1, back=(1100, -100), hairs=.35, r=r)
    ed = lambda d_: line(d_, INKC, 11) + line(d_, '#7a4a2c', 7.5) + line(d_, '#ffd25e', 3.4); blue = ('#0b0f38', '#1c3488', '#4f86ea', '#3350b8')
    e1 = [(680, 480), (760, 470), (860, 440), (945, 330), (900, 440), (930, 560), (900, 720)]; e2 = [(450, 480), (330, 480), (200, 500), (60, 420), (110, 500), (60, 600), (120, 720)]
    cl = fill(B(e1) + ' L560,720 Z', blue[0]) + locks_([([(690, 490), (770, 490), (850, 460), (925, 380)], 44), ([(690, 540), (780, 550), (850, 530), (900, 490)], 50), ([(690, 600), (780, 620), (850, 630), (900, 670)], 50)], blue, L2, r, None, 'leaf', 620, 1, (1100, 0), 0) + ed(B(e1[3:]))
    cl += fill(B(e2) + ' L560,720 Z', blue[0]) + locks_([([(440, 500), (330, 510), (210, 520), (100, 450)], 44), ([(420, 550), (320, 560), (200, 560), (110, 540)], 50), ([(400, 620), (300, 640), (190, 640), (90, 620)], 50)], blue, L2, r, None, 'leaf', 520, 1, (1100, 0), 0) + ed(B(e2[3:]))
    fr = locks_([([(330, 126), (232, 100), (188, 180), (196, 330)], 42), ([(344, 128), (430, 96), (490, 170), (590, 200)], 46), ([(344, 130), (424, 130), (470, 220), (560, 300)], 40), ([(344, 132), (410, 150), (430, 250), (500, 380)], 32), ([(336, 134), (280, 170), (246, 222), (232, 300)], 36), ([(342, 134), (352, 176), (392, 214), (440, 246)], 33), ([(338, 134), (344, 186), (362, 226), (384, 266)], 26), ([(336, 134), (306, 182), (288, 226), (270, 284)], 31), ([(338, 134), (322, 186), (320, 230), (322, 276)], 27)], RED, L2, r, tf, 'taper', 520, 1.25, (1100, -100), .8, 1.06)
    lay = pixels([hair + cl, hd.draw(C_DARK), hd.draw(C_HALF), hd.draw(C_FULL), *coat(CX, 456)[:2], hd.svg(CAP) + fr, ''.join(creases(h['marks'], w, dd, Fo, C, '#6a3458', 1.0, ('soft', 'hard')) for w, h, _ in hs), coat(CX, 456)[2]])
    m = bd[..., 6] > 0; bd[..., 7][mask(lay[4]) & m] = 5; bd[..., 7][mask(lay[5]) & m] = 6; bt = shade(bd, B_, vb, {1: C_SKIN, 5: CLOTH, 6: CREAM}, (.14, .38, .95), rim=(.8, .4, .5), rimc=C_COLD, away=(.5, .8))
    return stack(lay[0], bt, lay[8], face_of(rel, lay[1], lay[2], lay[3]), lay[6], etch(front, lay[7], (.62, .46, .56)))
# ------------------------------------------------------------------ the twins
JET = ('#0d0716', '#3a1838', '#c8506c', '#6a4cb0'); T_SKIN = ('#3e1848', '#a85584', '#ffe6ea', '#ffffff'); T_NAIL = ('#5a0a24', '#b01832', '#ff4a50', '#ffd8d0')
ROBES = [dict(cloth=('#2c0620', '#7a1030', '#e4303c', '#ffb0a0'), trim=('#5a2a50', '#b87888', '#ffe8d8', '#ffffff'), flower=('#8a4a78', '#ffc4d0', '#fff2f2'), cold='#a03a7c'),
         dict(cloth=('#0c0820', '#241a48', '#5a3c84', '#ff9ca0'), trim=('#4a0c28', '#a01c34', '#ff4a52', '#ffc8b8'), flower=('#6a1030', '#ee2c3c', '#ff9088'), cold='#4c48b0')]
OBI = ('#4a2028', '#a8621c', '#ffc83c', '#fff4c0'); T_COLD = {1: '#8a68cc', 2: '#ff80a0', 4: '#ffb050', 7: '#c0a0e0'}
T_DARK = dict(skin='#4e2058', sk2='#401a4c', sk3='#341442', blush='#6a2450', white='#c8a0d0', lash='#0c0410', brow='#160a20', lip='#a01030', lipi='#2a0418', iris=('#2a0414', '#c01c38', '#ff8a80'))
T_HALF = dict(skin='#b46490', sk2='#9a4e7e', sk3='#7e3a6a', blush='#c44c78', white='#f0dcec', lash='#0c0410', brow='#1c0c24', lip='#c81430', lipi='#4a0818', iris=('#2a0414', '#d01c38', '#ff8a80'))
T_FULL = dict(skin='#fff0f0', sk2='#f0c4d4', sk3='#c890b0', blush='#ff9aa8', white='#ffffff', lash='#120614', brow='#2a1430', lip='#e81c34', lipi='#7a0a20', iris=('#2a0414', '#e02440', '#ff9a88'))
def doll(x, y, s, a, right, e, L2, LB, robe, r, thr, wide=112):
    """a doll of porcelain. right: the one on our right, who is the other one in a mirror -> layers from the back to the front"""
    hd = Head(Z.DOLL, e, x, y, s, a, right); tf = hd.tf; bk = (-300 if right else 1260, 0); q = -1 if right else 1; R = robe
    S_ = lambda ps, kind='band', pal=JET, h=.5, g=1.2, reach=420: ''.join(strand(p, w * s, pal, L2, kind, reach, tf, g, back=bk, hairs=h, r=r) for p, w in ps)
    back = S_([([(300 + u * 90, 170), (300 + u * 150, 250), (300 + u * 130, 420), (300 + u * (150 + 8 * abs(u)), 640 + 30 * abs(u))], 58) for u in (-1, 1, -.72, .72, -.4, .4, 0)], 'leaf')
    rel = blur(hd.relief(LB, power=1.9, reach=300, sew=0, wrap=.10), 2 * K); F_ = R['flower']
    dome = 'M202,284 C186,170 228,108 312,106 C398,108 424,180 408,284 L392,280 C390,276 388,274 386,274 L222,274 C218,276 216,280 214,284Z'; top = hd.svg(fill(dome, INKC, f'stroke="{INKC}" stroke-width="4"') + fill(dome, JET[0]))
    bang = S_([([(306 + u * 60, 116), (306 + u * 96, 150), (306 + u * 100, 210), (304 + u * 90, 278 + (3 if i % 2 else 0))], 33) for i, u in enumerate((-.92, -.62, -.3, 0, .3, .62, .92))], 'band', h=.4)
    side_ = S_([([(218, 170), (186, 230), (190, 330), (186, 432)], 34), ([(394, 170), (424, 230), (418, 330), (424, 426)], 32)], 'band', h=.6)
    bun = S_([([(312, 116), (312 - 60, 104), (312 - 104, 66), (312 - 40, 44)], 46), ([(312, 116), (312 + 60, 104), (312 + 104, 66), (312 + 40, 44)], 46), ([(270, 100), (290, 60), (330, 60), (352, 100)], 50)], 'leaf', h=.8)
    pin = line('M196,64 L432,116', INKC, 12) + line('M196,64 L432,116', OBI[1], 7) + line('M200,62 L424,112', OBI[2], 3); ribbon = 'M208,190 C250,160 360,160 404,190'
    pin = line(ribbon, INKC, 13) + line(ribbon, R['trim'][1], 9) + line(ribbon, R['trim'][2], 4) + pin
    for X, Y, k in ((206, 122, 2.5), (250, 84, 1.7)): pin += ''.join(F.turn(i * 72, X, Y, ell(X, Y - 12 * k, 9.6 * k, 12.6 * k, INKC) + ell(X, Y - 12 * k, 8.2 * k, 11.2 * k, F_[0]) + ell(X + 1 * k, Y - 11 * k, 6.6 * k, 9.4 * k, F_[1]) + ell(X + 2 * k, Y - 10 * k, 3 * k, 5.4 * k, F_[2])) for i in range(5)) + ell(X, Y, 5.4 * k, 5.4 * k, INKC) + ell(X, Y, 4 * k, 4 * k, OBI[2])
    pin += ''.join(line(f'M{X},150 V{Y}', INKC, 5) + line(f'M{X},150 V{Y}', OBI[2], 2.4) + ell(X, Y, 7, 8.4, INKC) + ell(X, Y, 5, 6.4, F_[1]) for X, Y in ((188, 214), (204, 240), (220, 218)))
    lay = [back, hd.draw(T_DARK), hd.draw(T_HALF), hd.draw(T_FULL), top + bang + side_ + bun + hd.svg(pin)]
    B_ = Solid(); X, Y = thr; bust(B_, X, Y, 1.0, wide - 14, True, 31); I = A([1,0,0],[0,1,0],[0,0,-1]); B_.add('E', A(*flatcam(X, Y + 190, 0)), I, (106, 190, 74), 40)
    for g in (-1, 1): B_.bone(A(*flatcam(X + g * 92, Y + 66, -16)), A(*flatcam(X + g * 128, Y + 330, -6)), 44, 62, (0, 0, -1), 1, 40)
    t = lambda d: re.sub(r'(-?[\d.]+),(-?[\d.]+)', lambda m: f'{X + q * float(m[1]):.1f},{Y + float(m[2]):.1f}', d)
    masks = [fill(t('M-260,-100 L-46,-26 C-40,20 -10,60 10,84 C24,50 40,10 46,-26 L260,-100 L260,400 L-260,400Z'), '#fff'), fill(t('M-66,-34 C-60,40 -30,90 6,140 L50,200 L76,176 C40,110 -14,70 -38,-30Z') + ' ' + t('M66,-34 C62,20 40,70 14,110 L-6,82 C20,50 36,10 38,-30Z'), '#fff'), fill(t('M-260,205 C-100,190 100,190 260,205 L260,420 L-260,420Z'), '#fff')]
    ink = line(t('M-66,-34 C-60,40 -30,90 6,140 L50,200'), INKC, 2.6) + line(t('M-38,-30 C-14,70 40,110 76,176'), INKC, 2.6) + line(t('M66,-34 C62,20 40,70 14,110'), INKC, 2.6) + line(t('M38,-30 C36,10 20,50 -2,82'), INKC, 2.6) + line(t('M-120,197 C-60,190 60,190 120,197'), INKC, 2.6)
    return lay + masks + [ink], rel, B_, R
def doll_done(l, rel, B_, R, lamp, power, reach):
    d, v = body(B_, lamp, 'tb', power, reach); m = d[..., 6] > 0
    for k, q in zip((5, 6, 4), l[5:8]): d[..., 7][mask(q) & m] = k
    bt = shade(d, B_, v, {1: T_SKIN, 5: R['cloth'], 6: R['trim'], 4: OBI}, (.13, .36, .95), rim=(.8, .4, .5), rimc={**T_COLD, 5: R['cold'], 6: '#a080d0'}, away=(.5, .8))
    return stack(l[0], bt, l[8], face_of(rel, l[1], l[2], l[3]), l[4])
def twins(b):
    r = random.Random(5); S = Solid(); hs = []; name = 'twins_b' if b else 'twins_a'
    if b:
        Fo, C = 640, (480, 344); f = [(15, -2, 8, 6), (4, 0, 6, 4), (-7, 3, 9, 6), (-19, 2, 12, 9)]; th = [(.80, .50, .42), (.70, .70, .05), (.56, .83, -.05), (-.55, .1, .82)]
        for q, X, z in ((1, 372, 470), (-1, 588, 505)):                       # q=1: the doll on our left, her left hand: each arm stays on its own side, and its elbow is under its own shoulder
            w0 = spot(X - 10 * q, 500, z, Fo, C); el = spot(480 - 158 * q, 800, z + 110, Fo, C); n = len(S.g); M = rot('z', -9 * q) @ rot('y', 8 * q) @ rot('x', -10); Q = np.diag([-1., 1, 1]) if q > 0 else np.eye(3); D = A([1,0,0],[0,1,0],[0,0,-1]) @ M @ Q
            h = hand(S, f, th, slim=.86, long=1.22, nail=1.6, arm=D.T @ (el - w0)); w = place(S, n, M, w0, 1, q > 0); hs.append((w, h, q > 0)); u = unit(el - w0); sleeve(S, w0 + u * 62, el + u * 60, 58, 96, 5 if q > 0 else 15, 6 if q > 0 else 16, folds=9, n=5, hem=3, hemw=20)
        lamps = [spot(480, 330, 430, Fo, C) + A(0, 0, -20), spot(480, 380, 380, Fo, C)]; FOC[name] = (480, 330); pw = dict(power=[1.75, .62], reach=[82, 130]); e = dict(E['smile'], open=.86, low=.40, iris=.78, inner=-3, outer=7); P1, P2 = (160, 256, .96, 6), (800, 256, .96, -6); T1, T2 = (150, 462), (810, 462)
    else:
        Fo, C = 900, (480, 344); T = rot('x', 9) @ rot('y', -20); at = spot(480, 628, 560, Fo, C); D0 = A([1,0,0],[0,1,0],[0,0,-1]); f = [(-1, 2, 3, 2), (0, 0, 3, 2), (1, 2, 4, 3), (3, 4, 5, 4)]; th = [(.62, .70, .30), (.34, .94, .06), (.16, .98, -.04), (-.35, 0, .93)]
        for q in (1, -1):
            n = len(S.g); M = T @ rot('y', 90 * q) @ rot('z', 0) @ rot('x', 4); w0 = at + D0 @ T @ A(-21 * q, 0, 0); Q = np.diag([-1., 1, 1]) if q > 0 else np.eye(3); D = D0 @ M @ Q; el = spot(480 - 138 * q, 800, 660, Fo, C)
            h = hand(S, f, th, slim=.86, long=1.22, nail=1.6, arm=D.T @ (el - w0)); w = place(S, n, M, w0, 1, q > 0); hs.append((w, h, q > 0)); u = unit(el - w0); sleeve(S, w0 + u * 44, el + u * 60, 50, 74, 5 if q > 0 else 15, 6 if q > 0 else 16, folds=8, n=5, hem=3, hemw=18)
        inside = lambda x, y, z: at + D0 @ T @ A(x, y, z); lamps = [inside(0, 120, 30), inside(0, 150, 120)]; FOC[name] = seen(inside(0, 130, 20), Fo, C); pw = dict(power=[2.2, 1.15], reach=[70, 150]); e = dict(E['calm'], open=0, curl=.55); P1, P2 = (226, 262, .96, 7), (734, 262, .96, -7); T1, T2 = (212, 468), (748, 468)
    d = render(S, lamps, 'th', Fo, C); v = glow(d, S, lamps, wrap=.05, sew=.10, thread=.5, amb=.04, **pw); L2 = FOC[name]; A1, A2 = ROBES
    front = shade(d, S, v, {1: T_SKIN, 2: T_NAIL, 5: A1['cloth'], 6: A1['trim'], 15: A2['cloth'], 16: A2['trim']}, (.15, .40, .95), rim=(0, .5, .6), rimc={**T_COLD, 5: A1['cold'], 15: A2['cold'], 6: '#a080d0', 16: '#ff7088'}, away=(0, .9), ink=(1.4, 1.9))
    for w, h, q in hs: say(name + (' (crimson doll)' if q else ' (black doll)'), w, h, Fo, C, q)
    z = 320; one = doll(*P1[:3], P1[3], False, e, L2, (L2[0] - 60, L2[1] + 40, z), A1, r, T1); two_ = doll(*P2[:3], P2[3], True, e, L2, (L2[0] + 60, L2[1] + 40, z), A2, random.Random(5), T2)
    lay = pixels(one[0] + two_[0] + [''.join(creases(h['marks'], w, d, Fo, C, '#7a3464', 1.0) for w, h, _ in hs)]); n = len(one[0]); lb = [flatcam(L2[0], L2[1] + 90, 220)]
    return stack(doll_done(lay[:n], *one[1:], lb, 1.35, 260), doll_done(lay[n:2 * n], *two_[1:], lb, 1.35, 260), etch(front, lay[-1], (.70, .48, .62)))
def twins_a(): return twins(False)
def twins_b(): return twins(True)
# ------------------------------------------------------------------ the man, who believes that he does it; and the cat, who does
RAVEN = ('#0a0712', '#2a1a3e', '#a85a58', '#5c6cd8'); M_SKIN = ('#3c1434', '#a04e50', '#ffd8b4', '#fff8e4'); M_NAIL = ('#5a2440', '#c87868', '#ffe8cc', '#ffffff'); CAPE = ('#2c0618', '#8c1026', '#f03c2e', '#ffb478'); COAT = ('#0c0814', '#241a36', '#5c4260', '#d09884'); GOLD2 = ('#4a2028', '#b06a20', '#ffcc48', '#fff8cc')
FUR = ('#33263c', '#86706c', '#f0dcb8', '#fffbe8'); FUR2 = ('#1c1424', '#4c3a40', '#8c7262', '#e0c8a0'); PINK = ('#4a1c34', '#b05a60', '#ffa8a0', '#ffe0d0'); BLUE = ('#10123c', '#26409c', '#5c8cf0', '#d0e8ff')
M_COLD = {1: '#8a5cc0', 2: '#d0a0e0', 4: '#ffb060', 5: '#4a4a90', 9: '#c22a50', 10: '#8c80c0', 11: '#5a5494', 12: '#c070a0', 13: '#5a78e8', 14: '#6a4a80'}
MANS = {1: M_SKIN, 2: M_NAIL, 4: GOLD2, 5: COAT, 9: CAPE, 10: FUR, 11: FUR2, 12: PINK, 13: BLUE, 14: ('#1c0612', '#5c0c20', '#a81c2c', '#f06a4a')}
M_DARK = dict(skin='#4a1c40', sk2='#3c1536', sk3='#30102e', blush='#5c2040', white='#b8a0c0', lash='#0c0410', brow='#0c0614', lip='#702838', lipi='#1c0814', iris=('#3a0410', '#e01c30', '#ff9a68'))
M_HALF = dict(skin='#ac5a58', sk2='#92464c', sk3='#783648', blush='#b85854', white='#f0dcd8', lash='#0c0410', brow='#120818', lip='#a04040', lipi='#38101c', iris=('#4a0416', '#f01c34', '#ffa070'))
M_FULL = dict(skin='#ffdcbc', sk2='#f0b498', sk3='#c88078', blush='#ffb898', white='#fffaf0', lash='#160a18', brow='#160c1c', lip='#c06058', lipi='#4a1424', iris=('#4a0416', '#f82038', '#ffb078'))
def feline(S, x, y, s=1.0, lean=0):
    """he sits upright and his paws stay down, whatever happens. x, y: where his front paws are"""
    R = rot('z', lean); p = lambda a, b, c=0: A(*flatcam(x, y)) + A([1,0,0],[0,1,0],[0,0,-1]) @ (R @ A(a, b, c)) * s; I = A([1,0,0],[0,1,0],[0,0,-1]) @ R; e = lambda a, b, c, r, k=10, sub=0, T=np.eye(3): S.add('E', p(a, b, c), I @ T, tuple(v * s for v in r), k * s, sub); b_ = lambda a, b, ra, rb, k=8, flat=1: S.bone(p(*a), p(*b), ra * s, rb * s, (0, 0, -1), flat, k * s)
    S.group(11, k=0); t = bez([(54, 12), (150, -6), (150, 90), (112, 128)], 9)                                                                                # the tail, round his side
    for i in range(9): b_((*t[i], -20), (*t[i + 1], -20), 14 + 4 * math.sin(i / 8 * 3), 14 + 4 * math.sin((i + 1) / 9 * 3), 4)
    S.group(11); e(0, 62, -14, (60, 70, 46)); e(-34, 30, 0, (34, 36, 40), 16); e(34, 30, 0, (34, 36, 40), 16)                                                   # back and haunches
    S.group(10); e(0, 88, 22, (34, 56, 34)); 
    for q in (-1, 1): S.group(10); b_((q * 17, 86, 34), (q * 19, 14, 48), 15, 13, 8); e(q * 20, 6, 58, (18, 12, 22), 8)                                          # the two front legs, straight; the paws, flat
    S.group(10); e(0, 180, 20, (60, 49, 48)); e(-40, 166, 26, (36, 25, 28), 14); e(40, 166, 26, (36, 25, 28), 14); e(-11, 160, 64, (15, 11, 13), 7); e(11, 160, 64, (15, 11, 13), 7); e(0, 150, 58, (13, 9, 12), 8)      # a head wide in the cheeks
    for q in (-1, 1):
        S.group(11); b_((q * 36, 206, 10), (q * 52, 268, 4), 23, 3, 6, .42); S.group(12); b_((q * 38, 210, 20), (q * 50, 252, 11), 12, 2, 4, .4)
    S.group(13); 
    for i in range(17): a = math.radians(200 + 140 * i / 16); e(50 * math.cos(a), 146 + 24 * math.sin(a), 30 + 34 * -math.sin(a) - 8, (9, 8, 8), 3)
    S.group(4); e(0, 112, 62, (13, 13, 11), 0)
    return lambda a, b: (x + (a * math.cos(math.radians(lean)) - b * math.sin(math.radians(lean))) * s, y - (a * math.sin(math.radians(lean)) + b * math.cos(math.radians(lean))) * s)
def star(x, y, R, r, c, a=0): return fill('M' + ' L'.join(f'{x + (R if i % 2 == 0 else r) * math.sin(math.radians(a + 45 * i)):.1f},{y - (R if i % 2 == 0 else r) * math.cos(math.radians(a + 45 * i)):.1f}' for i in range(8)) + 'Z', c)
def cat_face(t, s, awake, r):
    """eyes, nose, mouth, whiskers. awake: his pupils are stars"""
    o = ''; P2_ = lambda *v: ' '.join(f'{a:.1f},{b:.1f}' for a, b in (t(*q) for q in v)); br = lambda pts, w, c, l=.4: F.brush([t(*q) for q in pts], w * s, c, l)
    for q in (-1, 0, 1): o += br([(q * 13, 226), (q * 14, 216), (q * 13, 208), (q * 9, 198)], 8, '#2a1c30')
    for q in (-1, 1):
        for j in (0, 1): o += br([(q * (66 - 4 * j), 176 - 13 * j), (q * 60, 175 - 13 * j), (q * 54, 173 - 12 * j), (q * 46, 172 - 11 * j)], 6, '#4c3a40')
        a, b, up, lo = q * 11, q * 46, (19 if awake else 8), (15 if awake else 14); X, Y = q * 28, 180
        eye = f'M{P2_((a, 175))} C{P2_((q * 17, 177 + up), (q * 36, 181 + up), (b, 185))} C{P2_((q * 43, 178 - lo), (q * 22, 175 - lo), (a, 175))}Z'; cx, cy = t(X, Y); id_ = f'ce{int(awake)}{q + 1}'
        o += line(eye, INKC, 5 * s) + f'<clipPath id="{id_}"><path d="{eye}"/></clipPath><g clip-path="url(#{id_})">' + fill(eye, '#0c5a50') + ell(cx, cy + 4 * s, 19 * s, 17 * s, '#1fae84') + ell(cx, cy + 8 * s, 14 * s, 11 * s, '#7affc0')
        o += (star(cx, cy, 19 * s, 6.4 * s, INKC) + star(cx, cy, 15 * s, 3.6 * s, '#ffffff') if awake else ell(cx, cy, 3.4 * s, 15 * s, INKC) + ell(cx - 7 * s, cy + 1 * s, 2.6 * s, 2.6 * s, '#f0fff4')) + '</g>'
        o += br([(q * 9, 173), (q * 17, 177 + up + 1), (q * 36, 182 + up + 1), (q * 51, 189)], 6.4, INKC, .6)
        o += ''.join(line(f'M{P2_((q * 26, 163 - 5 * j))} Q{P2_((q * 60, 168 - 9 * j))} {P2_((q * 100, 160 - 17 * j))}', '#fff4e0', 1.5) for j in (0, 1, 2))
    o += fill(f'M{P2_((-8, 171))} Q{P2_((0, 175))} {P2_((8, 171))} Q{P2_((5, 163))} {P2_((0, 162))} Q{P2_((-5, 163))} {P2_((-8, 171))}Z', '#e87880', f'stroke="{INKC}" stroke-width="2"')
    return o + line(f'M{P2_((0, 162))} Q{P2_((-3, 152))} {P2_((-15, 155))} M{P2_((0, 162))} Q{P2_((3, 152))} {P2_((15, 155))}', INKC, 2.4) + line(f'M{P2_((-9, 111))} L{P2_((9, 111))} M{P2_((0, 111))} L{P2_((0, 102))}', INKC, 2)
def paw_disc(x, y, r): return ell(x, y, r, r, INKC) + ell(x, y, r - 2.5, r - 2.5, GOLD2[1]) + ell(x - 1.5, y - 1.5, r - 5, r - 5, GOLD2[2]) + ell(x, y + r * .22, r * .38, r * .30, '#8c1026') + ''.join(ell(x + a * r, y + b * r, r * .14, r * .18, '#8c1026') for a, b in ((-.46, -.10), (-.18, -.40), (.18, -.40), (.46, -.10)))
def man(big_):
    r = random.Random(23 + big_); S = Solid(); hs = []; name = 'man_b' if big_ else 'man_a'; CX, TY = (452, 470) if big_ else (452, 452); kx, ky, ks, kl = (694, 570, 1.03, -3) if big_ else (728, 520, 1.14, -5)
    if big_:
        # he shuts his eyes and lifts one finger, that is all (the user asked for it): his right hand, palm to us, the others folded under the thumb
        Fo, C = 640, (480, 344); X, Y, z = 176, 424, 430; w0 = spot(X, Y, z, Fo, C); el = spot(120, 830, z + 120, Fo, C); M = rot('z', 5) @ rot('y', 16) @ rot('x', -6); D = A([1,0,0],[0,1,0],[0,0,-1]) @ M
        h = hand(S, [(5, 1, 6, 4), (-2, 74, 96, 48), (-4, 77, 97, 48), (-8, 75, 94, 46)], [(.60, .62, .50), (-.30, .80, .52), (-.66, .62, .42), (-.40, -.50, -.75)], slim=1.0, long=1.12, nail=1.05, arm=D.T @ (el - w0)); w = place(S, 0, M, w0); hs.append((w, h, False)); u = unit(el - w0); sleeve(S, w0 + u * 40, el + u * 80, 45, 70, 5, 9, folds=7, hemw=34)
        tip = w(h['tips'][0]); FOC[name] = seen(tip, Fo, C); lamps = [tip + A(26, 10, -46), w((10, 88, 110))]; pw = dict(power=[2.0, .95], reach=[95, 120]); L2 = FOC[name]; LB = (FOC[name][0] + 90, FOC[name][1] + 60, 250); lb = [flatcam(FOC[name][0] + 60, 380, 230)]; e = dict(E['smirk'], open=0, low=0, mw=1.1, curl=.7); hx, hy, ha = 470, 226, -4
    else:
        import pose; Fo, C = 760, (480, 344); el = spot(20, 800, 640, Fo, C); w, h, c, R_ = pose.clasp_hand(S, spot(276, 632, 540, Fo, C), el, Fo, C); hs.append((w, h, False)); cc = w(c); w0 = w((0, 0, 0)); u = unit(el - w0); sleeve(S, w0 + u * 34, el + u * 80, 44, 72, 5, 9, folds=7, hemw=34); disc_ = (*seen(cc, Fo, C), R_ * Fo / cc[2])
        lamps = [cc + A(14, 26, -58), cc + A(120, 60, -160)]; pw = dict(power=[1.7, .55], reach=[95, 220]); FOC[name] = disc_[:2]; L2 = (disc_[0] + 30, disc_[1] - 20); LB = (520, 500, 300); lb = [flatcam(disc_[0] + 40, disc_[1] - 10, 200)]; e = dict(E['smirk'], open=.62, low=.34, iris=.86, gy=.2); hx, hy, ha = 446, 208, 3; print('  clasp at', [round(v) for v in disc_])
    d = render(S, lamps, 'mh', Fo, C); v = glow(d, S, lamps, wrap=.06, sew=.10, thread=.5, amb=.05, **pw); front = shade(d, S, v, MANS, (.15, .40, .95), rim=(-.6 if big_ else .4, .6, .5), rimc=M_COLD, away=(-.4 if big_ else -.3, .9), ink=(1.5, 2.1))
    for w, h, q in hs: say(name, w, h, Fo, C, q)
    hd = Head(Z.MANM, e, hx, hy, 1.04, ha); tf = hd.tf; rel = blur(hd.relief(LB, power=2.0, reach=330, sew=0, wrap=.10), 2 * K); bk = (-200, -100)
    B_ = Solid(); bust(B_, CX, TY, 1.04, 196, False, 44); bd, vb = body(B_, lb, 'mb', 1.35, 280)
    CS = Solid(); t = feline(CS, kx, ky, ks, kl); lc = [flatcam(kx - (90 if not big_ else 30), ky - 230 * ks if big_ else ky - 60, 260)]; cd, vc = body(CS, lc, 'mc', 1.7, 300); ct = shade(cd, CS, vc, MANS, (.15, .40, .97), rim=(.8, .4, .5), rimc=M_COLD, away=(.5, .8), ink=(1.3, 1.7))
    hair = ''
    for pal, n, Q0, W0 in ((('#07050d', '#1c1230', '#5c3450', '#3c48a0'), 13, 400 if big_ else 330, 84), (RAVEN, 12, 320 if big_ else 262, 68)):
        for i in sorted(range(n), key=lambda i: -abs(i - (n - 1) / 2) + r.uniform(-1.5, 1.5)):
            k = (i + .5) / n * 2 - 1; a = math.radians(k * 112); x, y = hx + 90 * math.sin(a), hy - 34 - 92 * math.cos(a); Q = Q0 * r.uniform(.8, 1.15); g = 60 * k
            sn = math.sin(a); P4 = [(x, y), (x + sn * Q * .55, y - math.cos(a) * Q * .30 - 20), (x + sn * Q * .80 + g, y - Q * .30), (x + sn * Q * .72 + g * 2.0, y - Q * (.62 + .3 * abs(k)))] if big_ else [(x, y), (x + sn * Q * .42 + g * .5, y - math.cos(a) * Q * .20 - 10), (x + sn * Q * .62 + g, y + 90 + 80 * (1 - abs(k))), (x + sn * Q * .80 + g * 1.9, y + 230 + 150 * (1 - abs(k)) + r.uniform(-30, 30))]
            hair += strand(P4, W0 * r.uniform(.75, 1.2), pal, L2, 'taper', 460, None, 1.0, back=bk, hairs=.35, r=r)
    for s in (-1, 1): hair += locks_([([(hx + s * 80, hy - 60), (hx + s * 130, hy + 40), (hx + s * 112, hy + 190), (hx + s * (150 + 30 * j), hy + 330 + 20 * j)], 54 - 8 * j) for j in (1, 0)], RAVEN, L2, r, None, 'taper', 420, 1.0, bk, .4)
    ed = lambda d_: line(d_, INKC, 10) + line(d_, GOLD2[1], 6.5) + line(d_, GOLD2[2], 2.8); cape = ''
    for s in (-1, 1):
        q = lambda p: [(CX + s * a, b) for a, b in p]
        if big_: g = q([(150, TY + 10), (280, TY - 10), (400, TY - 50), (505, TY - 170), (430, TY - 40), (452, TY + 90), (500, TY + 250)]); fo = [(q([(170, TY + 30), (290, TY + 20), (400, TY - 20), (480, TY - 120)]), 46), (q([(180, TY + 90), (300, TY + 90), (400, TY + 60), (440, TY + 10)]), 56), (q([(190, TY + 160), (310, TY + 180), (400, TY + 180), (460, TY + 200)]), 52)]
        else: g = q([(120, TY + 4), (190, TY + 4), (250, TY + 30), (300, TY + 90), (330, TY + 150), (350, TY + 200), (370, TY + 270)]); fo = [(q([(140, TY + 20), (200, TY + 40), (250, TY + 110), (300, TY + 240)]), 50), (q([(120, TY + 40), (160, TY + 90), (190, TY + 160), (210, TY + 250)]), 46)]
        cape += fill(B(g) + f' L{CX + s * 60},720 Z', CAPE[0], f'stroke="{INKC}" stroke-width="4"') + locks_(fo, (CAPE[0], CAPE[1], CAPE[2], '#7a2a80'), L2, r, None, 'leaf', 380, 1.1, bk, 0) + (ed(B(g[3:])) if big_ else '')
    col = ''; T2 = TY - 52
    for s in (-1, 1):
        q = lambda a, b: f'{CX + s * a},{T2 + b}'; col += fill(f'M{q(40, 60)} C{q(56, 20)} {q(96, -10)} {q(136, -72)} C{q(150, -10)} {q(140, 50)} {q(96, 96)} C{q(70, 100)} {q(40, 96)} {q(20, 108)}Z', '#1c0612' if s < 0 else '#5c0c20', f'stroke="{INKC}" stroke-width="4"') + fill(f'M{q(136, -72)} C{q(150, -10)} {q(140, 50)} {q(96, 96)} L{q(80, 92)} C{q(118, 44)} {q(130, 0)} {q(136, -72)}Z', '#8c1026' if s < 0 else '#f03c2e') + ed(f'M{q(136, -72)} C{q(150, -10)} {q(140, 50)} {q(96, 96)} C{q(70, 104)} {q(40, 104)} {q(16, 122)}')
    X0, Y0, R0 = disc_ if not big_ else (CX, TY + 84, 34)
    chain = ''.join(line(d_, INKC, 7) + line(d_, GOLD2[1], 4.4) + line(d_, GOLD2[2], 2.2, 'stroke-dasharray="5 4"') for d_ in (f'M{CX - 96},{T2 + 96} Q{(CX - 96 + X0) / 2},{Y0 - 4} {X0 - R0 + 4},{Y0 - 6}', f'M{CX + 96},{T2 + 96} Q{(CX + 96 + X0) / 2},{Y0 - 4} {X0 + R0 - 4},{Y0 - 6}')) + paw_disc(X0, Y0, R0)
    cap_ = fill('M204,318 C176,190 214,112 306,108 C400,108 436,190 402,322 C400,250 392,196 352,168 C300,176 226,220 204,318Z', RAVEN[0], f'stroke="{INKC}" stroke-width="2.4"')
    fr = locks_([([(320, 126), (212, 98), (170, 210), (136, 420)], 48), ([(324, 130), (236, 116), (196, 230), (176, 400)], 38), ([(334, 126), (424, 100), (452, 220), (470, 420)], 44), ([(338, 130), (396, 130), (424, 230), (430, 410)], 34), ([(338, 134), (262, 142), (214, 226), (208, 356)], 38), ([(340, 134), (286, 156), (240, 212), (236, 312)], 30), ([(340, 134), (378, 146), (408, 206), (402, 330)], 34), ([(343, 132), (330, 170), (306, 226), (308, 318)], 28)], RAVEN, L2, r, tf, 'taper', 520, 1.2, bk, .4, 1.04) + strand([(344, 130), (366, 166), (376, 214), (360, 288)], 24, ('#5a5478', '#a8a0c0', '#fff4e4', '#d0d8ff'), L2, 'taper', 600, tf, 1.2, back=bk, hairs=.6, r=r)
    ear = line('M%.0f,%.0f v22' % tf(404, 372), INKC, 5) + line('M%.0f,%.0f v22' % tf(404, 372), GOLD2[2], 2.4); ex, ey = tf(404, 372); ear += fill(f'M{ex},{ey + 18} l9,17 l-9,19 l-9,-19Z', INKC) + fill(f'M{ex},{ey + 23} l6,12 l-6,13 l-6,-13Z', '#f03c2e')
    ruff = ''
    for s in (-1, 1):
        for a, b, L, ang, wd in ((52, 172, 46, 8, 15), (56, 160, 50, 28, 17), (50, 148, 44, 48, 16)):
            x, y = t(s * a, b); c_, s_ = math.cos(math.radians(ang + s * kl)) * L * ks, math.sin(math.radians(ang + s * kl)) * L * ks; ruff += strand([(x, y), (x + s * c_ * .4, y + s_ * .2), (x + s * c_ * .8, y + s_ * .6), (x + s * c_, y + s_ * 1.1)], wd * ks, ('#9c8478', '#c8b098', '#fff0d0', '#c0b0e0'), L2, 'spike', 300, None, 1.1, back=bk, hairs=0, r=r)
    tw = ''
    if big_: tw = star(FOC[name][0], FOC[name][1] - 6, 44, 5, '#ffcf4a') + star(FOC[name][0], FOC[name][1] - 6, 30, 3.4, '#fffbe0') + ''.join(star(*t(q * 28 + dx, 180 + dy), a, a * .10, '#ffffff', ang) for q in (-1, 1) for dx, dy, a, ang in ((0, 0, 27, 0), (q * 17, 17, 13, 0))) 
    dark_neck = fill(f'M{CX - 60},{TY - 96} H{CX + 60} V{TY - 8} H{CX + 300} V720 H{CX - 300} V{TY - 8} H{CX - 60}Z', '#fff'); zip_ = line(f'M{CX},{TY + 20} V700', INKC, 5) + line(f'M{CX},{TY + 20} V700', '#a8a0c0', 2) + line(f'M{CX - 50},{TY - 58} Q{CX},{TY - 34} {CX + 50},{TY - 58}', INKC, 2.6)
    lay = pixels([hair + cape, hd.draw(M_DARK), hd.draw(M_HALF), hd.draw(M_FULL), dark_neck, col + zip_ + chain, hd.svg(cap_) + fr + ear, ruff, cat_face(t, ks, big_, r), '', tw, ''.join(creases(h['marks'], w, d, Fo, C, '#5c2038', 1.0) for w, h, _ in hs)])
    bd[..., 7][mask(lay[4]) & (bd[..., 6] > 0)] = 5; bt = shade(bd, B_, vb, MANS, (.14, .38, .95), rim=(-.8, .4, .5), rimc=M_COLD, away=(-.5, .8)); fr_ = etch(front, lay[11], (.68, .46, .50)); im = stack(lay[0], bt, lay[5], face_of(rel, lay[1], lay[2], lay[3]), lay[6], *([fr_] if big_ else []), ct)
    bell = np.isin(cd[..., 7], (4, 13)); ct2 = ct.copy(); ct2[~bell] = 0; return stack(im, lay[7], ct2, lay[8], *([] if big_ else [fr_]), lay[10])
def man_a(): return man(False)
def man_b(): return man(True)
# ------------------------------------------------------------------ after the fight: what he sees when he looks at his own hands
ASH = ('#1c1636', '#5a4c7c', '#c8b6cc', '#f2ecfa'); A_NAIL = ('#2c2248', '#7c6c98', '#e0d2e2', '#ffffff')
OPEN_ = ([(10, 10, 20, 12), (2, 15, 24, 15), (-7, 20, 28, 17), (-17, 24, 30, 18)], [(.82, .46, .34), (.70, .66, .28), (.60, .78, .20), (-.45, .1, .88)])
LIMP = ([(7, 26, 40, 22), (1, 33, 45, 24), (-5, 39, 48, 26), (-12, 43, 48, 27)], [(.76, .50, .42), (.50, .78, .38), (.32, .90, .28), (-.48, 0, .87)])
def palms(limp):
    """his two hands as he sees them himself: the palms at us, the thumbs to the outside. No ember in them, only the night. Between them, far away, the cat"""
    name = 'man_d' if limp else 'man_c'; Fo, C = 700, (480, 344); S = Solid(); hs = []; f, th = LIMP if limp else OPEN_
    for q in (1, -1):
        n = len(S.g); w0 = spot(480 + q * 236, 584 + (10 if limp else 0), 345, Fo, C); M = rot('z', 17 * q) @ rot('y', -14 * q) @ rot('x', -30); D = A([1,0,0],[0,1,0],[0,0,-1]) @ M @ (np.diag([-1., 1, 1]) if q < 0 else np.eye(3)); el = spot(480 + q * 440, 1010, 290, Fo, C)
        h = hand(S, [(a, b + 4 * (i % 2) * (q < 0), c + 3 * (q < 0), d) for i, (a, b, c, d) in enumerate(f)], th, slim=.98, long=1.13, nail=1.05, arm=D.T @ (el - w0)); w = place(S, n, M, w0, flip=q < 0); hs.append((w, h, q < 0)); u = unit(el - w0); sleeve(S, w0 + u * 44, el + u * 60, 44, 62, 5, 9, folds=6, hemw=30)
    lamps = [A(-150, 330, 120), A(60, 420, 330)]; FOC[name] = (480, 170)
    d = render(S, lamps, 'mp', Fo, C); v = glow(d, S, lamps, power=[1.5, .8], reach=[330, 300], wrap=.10, sew=.10, thread=.5, amb=.06)
    front = shade(d, S, v, {1: ASH, 2: A_NAIL, 5: COAT, 9: ('#1c0616', '#4c0c24', '#9a2434', '#e08a80')}, (.17, .40, .86), away=(.2, .9), ink=(1.7, 2.4))
    for w, h, q in hs: say(name, w, h, Fo, C, q)
    CS = Solid(); t = feline(CS, 480, 262, .50, 0); cd, vc = body(CS, [flatcam(400, 60, 200)], 'mq', 1.5, 300); ct = shade(cd, CS, vc, {**MANS, 10: ('#2c2a50', '#6c6890', '#ccc6dc', '#ffffff'), 11: ('#16122c', '#383252', '#74688c', '#c8c0e0')}, (.15, .40, .97), rim=(.8, .4, .5), rimc=M_COLD, away=(.5, .8), ink=(1.0, 1.2))
    r = random.Random(4); wave = lambda y, a, c: fill(f'M0,{y} ' + ' '.join(f'Q{x + 30},{y + r.uniform(-a, a):.0f} {x + 60},{y + r.uniform(-a, a) * .5:.0f}' for x in range(0, W, 60)) + f' V{H} H0Z', c)      # flat tones, their edges sewn by hand: no gradient
    sky = f'<rect width="{W}" height="{H}" fill="#0a0a1c"/>' + wave(66, 9, '#101230') + wave(122, 8, '#191c44') + wave(168, 7, '#262a5a') + wave(204, 5, '#363c70')
    sky += ''.join(ell(r.uniform(0, W), r.uniform(0, 150), a, a, '#cfd8ff') for a in [r.uniform(.6, 1.6) for _ in range(60)])
    for x in [i * 78 + r.uniform(-16, 16) for i in range(13)]:                                                                  # the orchard, all round, with all its fruit
        k = .72 + .55 * abs(x - 480) / 480; top = 232 - 92 * k; br = [(x + a * k, top + b * k) for a, b in ((-46, 14), (-28, -10), (-4, -22), (24, -12), (44, 12), (-14, 6), (16, 8))]
        sky += fill(f'M{x - 7 * k},238 Q{x + 3 * k},{232 - 30 * k} {x - 5 * k},{232 - 52 * k} H{x + 5 * k} Q{x + 9 * k},{232 - 26 * k} {x + 9 * k},238Z', '#0c0a1e') + ''.join(line(f'M{x},{232 - 46 * k} Q{(x + u) / 2 + 4},{v + 26 * k} {u},{v}', '#0c0a1e', 4.4 * k) for u, v in br)
        for u, v in br:
            for _ in range(4): sky += ell(u + r.gauss(0, 10) * k, v + r.gauss(0, 7) * k, 3.1 * k, 3.1 * k, r.choice(('#a83c1c', '#e8682c', '#7c2818')))
    sky += wave(232, 5, '#5a68a4') + wave(262, 7, '#414c86') + wave(316, 10, '#2f3668') + wave(392, 12, '#20244c') + wave(486, 14, '#131534') + ''.join(line(f'M{x:.0f},{y:.0f} q{l / 2:.0f},-3 {l:.0f},0', '#8c9ad0' if y < 330 else '#5a669c', 1.5) for x, y, l in [(r.uniform(0, W), 240 + r.random() ** 2 * 300, r.uniform(16, 60)) for _ in range(120)])      # snow, in long stitches
    sky += ''.join(ell(480, 186, a, b, '#58d8a8', f'opacity="{o}"') for a, b, o in ((118, 100, .10), (88, 80, .12), (62, 62, .14))) + ell(480, 263, 60, 8, '#0c0e2a')
    tw = ''.join(star(*t(q * 28, 181), 17, 1.7, '#ffffff') for q in (-1, 1)) if not limp else ''
    lay = pixels([sky, cat_face(t, .50, not limp, r), tw, ''.join(creases(h['marks'], w, d, Fo, C, '#2c1c48', 1.0) for w, h, _ in hs)])
    return stack(lay[0], ct, lay[1], lay[2], etch(front, lay[3], (.60, .50, .62)))
def man_c(): return palms(False)
def man_d(): return palms(True)
# ------------------------------------------------------------------ the last night: what Clare sees over her own hands
def vow(mirror):
    """her two fists on the sword as she sees them herself. Held: the point at the King's collar. Then the blade comes up, and there is a hood in it: hers"""
    name = 'clare_d' if mirror else 'clare_c'; r = random.Random(5); S = Solid(); Fo, C = 700, (480, 344); hs = []; g = grasp()
    if mirror: G = spot(486, 512, 215, Fo, C); u = unit(A(-.07, 1, .10)); hw, L, flat = 25, 330, A(.04, .06, -1)
    else: G = spot(500, 420, 400, Fo, C); u = unit(A(-.03, .80, .60)); hw, L, flat = 17, 172, A(.04, .60, -.80)
    d = u * A(1, 1, -1); sword3(S, G, u, flat, L, hw, 178)
    for q, al, el in ((False, 50, spot(1000, 1000, 330, Fo, C)), (True, 131, spot(40, 1020, 330, Fo, C))):      # the right hand above, near the guard
        w, h = hold(S, G - u * al, d, None, q, 1, el, g, slim=.90, long=1.10, nail=1.2); hs.append((w, h, q)); a = w((0, -6, 0)); a = a + unit(el - a) * 60; sleeve(S, a, a + unit(el - a) * (np.linalg.norm(el - a) + 90), 40, 66, 5, 4, folds=7)
    lamps = [G + A(-60, 150, -110), G + u * 190 + A(50, 30, -80)]; FOC[name] = seen(G + u * 150, Fo, C)
    dd = render(S, lamps, 'cv', Fo, C); v = glow(dd, S, lamps, power=[1.15, 1.1] if mirror else [1.6, 1.3], reach=[190, 170], wrap=.05, sew=.10, thread=.5, amb=.06); st = dd[..., 7] == 7; v[st] = (.30 if mirror else .62) + .5 * np.clip(dd[..., 1][st] * 6, -1, 1) * (0 if mirror else 1)
    front = shade(dd, S, v, {1: C_SKIN, 2: C_NAIL, 4: GOLD_, 5: CLOTH, 7: STEEL, 8: GRIP}, (.16, .40, .92), rim=(-.8, .4, .5), rimc=C_COLD, away=(-.5, .8), ink=(1.7, 2.3))
    for w, h, q in hs: say(name, w, h, Fo, C, q)
    wave = lambda y, a, c: fill(f'M0,{y} ' + ' '.join(f'Q{x + 30},{y + r.uniform(-a, a):.0f} {x + 60},{y + r.uniform(-a, a) * .5:.0f}' for x in range(0, W, 60)) + f' V{H} H0Z', c)
    sky = f'<rect width="{W}" height="{H}" fill="#0a0818"/>' + wave(80, 9, '#130f2c') + wave(160, 8, '#1e1742') + wave(236, 7, '#2c2058') + wave(300, 6, '#40296a') + ''.join(ell(r.uniform(0, W), r.uniform(0, 250), a, a, '#d8d4ff') for a in [r.uniform(.6, 1.7) for _ in range(80)])
    sky += wave(352, 5, '#4c5088') + wave(392, 7, '#383c74') + wave(452, 10, '#282b5a') + wave(540, 12, '#1a1c42') + ''.join(line(f'M{x:.0f},{y:.0f} q{l / 2:.0f},-3 {l:.0f},0', '#8088c4' if y < 450 else '#4c5490', 1.5) for x, y, l in [(r.uniform(0, W), 362 + r.random() ** 2 * 260, r.uniform(16, 60)) for _ in range(110)])
    from PIL import Image
    kg = Image.open('king_c.png').convert('RGBA'); k = .50; kg = kg.resize((int(W * k * K), int(H * k * K)), Image.LANCZOS); far = Image.new('RGBA', (W * K, H * K)); far.paste(kg, (int((486 - 432 * k) * K), int((-8 if not mirror else 10) * K))); far = np.asarray(far, float) / (1 if front.max() > 1.5 else 255)
    if mirror: far = far * A(.42, .42, .58, 1)                                                                   # he is no longer what she looks at
    robe = fill(f'M{486 - 146},{H * k - 14} L{486 - 250},720 H{486 + 250} L{486 + 146},{H * k - 14}Z', '#2c0618' if mirror else '#5c0a20')
    robe += ''.join(fill(f'M{486 + a * .52},{H * k - 14} Q{486 + a * .7},{H * k + 120} {486 + a},720 H{486 + a + b} Q{486 + a * .72 + b * .4},{H * k + 130} {486 + a * .52 + 5},{H * k - 14}Z', c) for a, b, c in ((-214, 40, 1), (-140, 26, 0), (-70, 34, 1), (24, 26, 0), (84, 40, 1), (164, 30, 0)) for c in [('#1c0412', '#40081c')[c] if mirror else ('#38061a', '#8c1a2c')[c]])      # the folds of his robe
    out = [sky + robe]; hd = Head(Z.CLARE, dict(E['calm'], open=.80, iris=.86, mouth='open', mo=4, low=.16), 476, 262, .62, -4)
    hood = fill('M476,96 C386,104 366,210 372,330 C376,420 398,520 392,600 H560 C554,520 576,420 580,330 C586,210 566,104 476,96Z', CLOTH[0]) + fill('M476,112 C398,122 384,214 388,318 L402,300 C404,206 424,150 476,144 C528,150 548,206 550,300 L564,318 C568,214 554,122 476,112Z', CLOTH[1])
    hair = locks_([([(470, 150), (424, 160), (410, 240), (412, 380)], 30), ([(482, 150), (530, 160), (544, 240), (540, 380)], 30), ([(474, 150), (446, 170), (430, 200), (424, 262)], 22), ([(480, 150), (506, 170), (520, 200), (528, 258)], 22), ([(476, 150), (474, 176), (482, 200), (478, 222)], 16)], RED, (476, 200), r)
    out += [hood + hd.draw(dict(C_HALF, blush=C_HALF['skin'])), hair, ''.join(creases(h['marks'], w, dd, Fo, C, '#6a3458', 1.0, ('soft', 'hard')) for w, h, _ in hs)]; lay = pixels(out); im = stack(lay[0], far, etch(front, lay[3], (.62, .46, .56)))
    if mirror:
        for l in lay[1:3]: l = l.copy(); l[~st] = 0; im = stack(im, l)
    return im
def clare_c(): return vow(False)
def clare_d(): return vow(True)
def small(im, n):
    q = im.clip(0, 255).astype(np.uint8).astype(float); q[..., :3] *= q[..., 3:] / 255; q = q.reshape(H, K, W, K, 4).mean((1, 3)); q[..., :3] /= np.maximum(q[..., 3:] / 255, 1e-6); im = Image.fromarray(q.clip(0, 255).astype(np.uint8)); im.save(f'raw_{n}.png'); return pack(im, n + '.png')
GLOW = dict(clare=(40, 70, 170), twins=(150, 26, 50), man=(150, 50, 24))
if __name__ == '__main__':
    for n in sys.argv[1:]: im = small(globals()[n](), n); big(im, f'see_{n}.png', GLOW[n[:-2]]); print(n, os.path.getsize(n + '.png') // 1024, 'KB', [round(q) for q in FOC.get(n) or (0, 0)])
