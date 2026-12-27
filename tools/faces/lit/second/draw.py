"""draw.py [desiris hiri king] - the three drawings of the bench. BIG=1: the picture as it is seen in the game, on a dark ground."""
import sys
from light import *
import scenes
D3 = 4000
def flatcam(x, y, z=0): return (x - W / 2, -(y - H / 2), D3 - z)      # the body is seen from far away: a pixel is a unit
def bust(S, x, y, s=1, wide=150, woman=True, neck=40, lean=0):
    """neck, shoulders, chest. x, y: the hollow of the throat"""
    p = lambda a, b, c=0: A(*flatcam(x + a * s, y + b * s, c * s)); I = A([1,0,0],[0,1,0],[0,0,-1]); f = lambda a, b, ra, rb, k=10, flat=1: S.bone(p(*a), p(*b), ra * s, rb * s, (0, 0, -1), flat, k * s); e = lambda c, r, k=16, a=0: S.add('E', p(*c), I @ rot('z', a), tuple(v * s for v in r), k * s)
    S.group(1); f((0, 10, -20), (-lean, -120, -10), neck * 1.02, neck * .95)
    for q in (-1, 1):
        f((q * neck * .5, -40, -24), (q * wide * .80, 24, -30), neck * .5, 26, 26); e((q * wide * .93, 52, -20), (34 if woman else 46, 46, 42), 24); f((q * 9, 6, 26), (q * wide * .8, 6, 6), 6, 7, 12); f((q * neck * .82, -90, 0), (q * 8, 0, 24), 9, 6, 10)
        if woman: e((q * 46, 150, 20), (46, 56, 42), 34)
        else: e((q * 60, 120, 14), (74, 60, 44), 30)
    e((0, 120, -30), (wide * .80, 150, 62), 40)
    return S
def render(S, lamp, name, F_=D3, C=(W / 2, H / 2)): return carve(S, W, H, F_, C, lamp if isinstance(lamp, list) else [lamp], K, name)
def seen(v, F_, C): return v[0] / v[2] * F_ + C[0], -v[1] / v[2] * F_ + C[1]
def mask(svgmask): return svgmask[..., 3] > 127

def desiris():
    r = random.Random(4); (S, w1, ha), (S2, w2, hb), Fo, C = scenes.desiris(); L2 = (250, 372)                       # the lamp: before the palm
    lamp = w1((22, 70, 39)); star = (lamp[0] / lamp[2] * Fo + C[0], -lamp[1] / lamp[2] * Fo + C[1]); L2 = star; hand_ = render(S, lamp, 'dh', Fo, C); arm2 = render(S2, lamp, 'da', Fo, C); v2, _ = lit(arm2, S2, lamp, .85, 420, .1, sew=.12, thread=.55, amb=.03)
    v, _ = lit(hand_, S, lamp, 1.6, 86, .05, sew=.12, thread=.5, amb=.05)
    skin = ('#221c66', '#5a5fc0', '#b4d4fb', '#f6fcff'); gown = ('#120d3c', '#262a7c', '#4c6ad0', '#a8d8ff'); white = ('#3a3f94', '#7f92dc', '#d4e8ff', '#ffffff'); nails = ('#4f9be4', '#7fd0f8', '#c8f8ff', '#ffffff')
    front = shade(hand_, S, v, {1: skin, 2: nails, 5: gown, 6: white}, (.16, .42, .95), rim=(.7, .5, .5), rimw=.68, rimc={1: '#8f9cf0', 5: '#3a409c', 6: '#b8c4ff', 2: '#9ff0ff'}, away=(.6, .8), ink=(1.6, 2.2)); k2 = dict(rim=(.7, .5, .5), rimc={1: '#8f9cf0', 5: '#4a52b8', 6: '#b8c4ff', 2: '#9ff0ff'}); back = shade(arm2, S2, v2, {1: skin, 2: nails, 5: gown, 6: white}, (.10, .30, .9), away=(.7, .7), **k2)
    side('desiris, thrown at us', w1, ha, Fo, C, False); side('desiris, swept back', w2, hb, Fo, C, True)
    # the woman behind it
    hx, hy = 632, 262; hd = Head(Z.DESIRIS, dict(E['angry'], mouth='open', mo=9, low=.2, iris=.86, crease=.6, open=.92), hx, hy, 1.06, -6, True); LB = (330, 520, 260)
    rel = blur(hd.relief(LB, power=2.1, reach=400, sew=0, wrap=.08), 2 * K)
    B_ = Solid(); bust(B_, 636, 492, 1.06, 146, True, 36); lb = flatcam(330, 470, 240); body = render(B_, lb, 'db'); vb, _ = lit(body, B_, lb, 1.5, 300, .04, sew=.10, thread=.5)
    ice = ('#1b1a5c', '#3b4db0', '#a9d6ff', '#6a7be0'); ice2 = ('#141048', '#2a3288', '#6f9ee8', '#4a55b8')
    hair = ''; order = sorted(range(17), key=lambda i: -abs(i - 8) + r.uniform(-1.5, 1.5))
    for pal, n, sp, hi, w, bk in ((ice2, 12, 1.62, 470, 112, 40), (ice, 10, 1.35, 340, 92, 0)):
        for i in sorted(range(n), key=lambda i: -abs(i - (n - 1) / 2) + r.uniform(-1.5, 1.5)):
            t = (i + .5) / n * 2 - 1; a = t * sp; sx, sy = math.sin(a), -math.cos(a); x, y = hx + sx * 86, hy - 20 + sy * 96; Q = hi * r.uniform(.8, 1.15); c = 70 * r.uniform(.4, 1) * r.choice((-1, 1)); X = Q * (.30 + .28 * abs(t))
            hair += strand([(x, y), (x + sx * Q * .34, y + sy * Q * .2), (x + sx * X * 1.5 + c, y - Q * .38), (x + sx * X * 1.2 + 60 - c * .4, y - Q * (.95 - .25 * abs(t)))], w * r.uniform(.7, 1.25), pal, L2, reach=330, back=(1100, 60), hairs=.55, r=r)
    cloak = fill('M560,470 C430,470 250,520 40,420 C120,560 150,620 140,690 H960 V380 C850,470 760,476 690,470Z', '#0f0a34') + ''.join(strand(p, w, ('#0f0a34', '#231f6c', '#4a62c8', '#3a3f9c'), L2, 'leaf', back=(1000, 100), hairs=0, r=r, ink=0) for p, w in (([(520, 500), (400, 500), (220, 520), (60, 432)], 40), ([(560, 520), (420, 560), (260, 600), (160, 560)], 50), ([(700, 480), (800, 500), (900, 460), (980, 390)], 44), ([(730, 520), (820, 580), (920, 600), (980, 560)], 60)))
    front_hair = ''; tf = hd.tf
    for p, w, k in (([(352, 130), (420, 118), (446, 190), (470, 262)], 36, 'taper'), ([(350, 130), (404, 140), (420, 210), (446, 340)], 28, 'taper'), ([(340, 128), (222, 96), (176, 190), (126, 300)], 44, 'taper'), ([(340, 130), (236, 118), (196, 220), (176, 390)], 36, 'taper'), ([(352, 134), (300, 150), (236, 212), (214, 330)], 40, 'spike'), ([(352, 134), (324, 164), (276, 216), (240, 296)], 28, 'spike'), ([(354, 134), (366, 170), (392, 214), (404, 288)], 27, 'spike')): front_hair += strand(p, w * 1.12, ('#262878', '#5468cc', '#d6eeff', '#8b9cf4'), L2, k, 460, tf, 1.25, back=(1000, 0), r=r)
    crown = ''
    for x, y, n, a in ((212, 196, 48, -48), (236, 164, 70, -30), (268, 142, 92, -14), (304, 130, 120, 0), (342, 132, 88, 13), (376, 148, 62, 28), (402, 176, 40, 46)): crown += F.turn(a, x, y, fill(f'M{x-10},{y+4} L{x},{y-n} L{x+10},{y+4}Z', INKC) + fill(f'M{x-7},{y+2} L{x},{y-n+10} L{x+7},{y+2}Z', '#2c6ac0') + fill(f'M{x+7},{y+2} L{x},{y-n+10} L{x+1},{y+2}Z', '#b8f4ff'))
    d = 'M206,206 C236,150 290,130 330,134 C372,138 398,160 410,190'; crown += line(d, INKC, 11) + line(d, '#4fa8e8', 6) + line(d, '#d8fbff', 2.4) + fill('M352,134 L363,155 L352,184 L341,155Z', INKC) + fill('M352,140 L359,155 L352,177 L345,155Z', '#9ff0ff')
    fur = ''
    fur += ''.join(line(B(q), INKC, 36) + line(B(q), '#4a55b4', 32) + line(B([(x - 5, y - 2) for x, y in q]), '#8fa4ea', 16) for q in ([(574, 440), (520, 480), (560, 570), (634, 612)], [(704, 440), (758, 480), (712, 570), (642, 612)]))
    tufts = []
    for A_, sd in ((bez([(574, 440), (520, 480), (560, 570), (634, 612)], 40), 1), (bez([(704, 440), (758, 480), (712, 570), (642, 612)], 40), -1)):
        for i in range(100):
            u = r.randrange(39); x, y = A_[u]; X, Y = A_[u + 1]; an = math.atan2(Y - y, X - x); b = an + sd * r.choice((.95, .75, 1.15, -.75, -1.0, .3)) + r.uniform(-.2, .2); tufts.append((r.uniform(20, 38), x + r.uniform(-13, 13), y + r.uniform(-11, 11), b, r.uniform(-.5, .5)))
    leaf = lambda Q, x, y, b, c, w: outline(across(bez([(x, y), (x + math.cos(b) * Q * .4, y + math.sin(b) * Q * .4), (x + math.cos(b) * Q * .8, y + math.sin(b) * Q * .8), (x + math.cos(b + c) * Q, y + math.sin(b + c) * Q)], 8), lambda t: w / 2 * SHAPE['spike'](t)))
    fur += ''.join(line(leaf(*t, 15), INKC, 4) for t in tufts) + ''.join(fill(leaf(*t, 15), '#5a68c0') for t in tufts) + ''.join(fill(leaf(t[0] * .86, t[1] - 4, t[2] - 1, t[3], t[4], 9), '#a9bdf6') for t in tufts[::2]) + ''.join(fill(leaf(t[0] * .8, t[1] - 6, t[2] - 2, t[3], t[4], 7), '#f2f9ff') for t in tufts if t[1] < 636 and r.random() < .6) + ''.join(line(leaf(t[0] * .7, t[1] + 3, t[2] + 2, t[3], t[4], 3), '#2a2f86', 1) for t in tufts[::5])
    dark = dict(skin='#2e2878', sk2='#241d62', sk3='#1d1754', blush='#4a3494', white='#8fa4ea', lash='#0b0620', brow='#120c3a', lip='#7a1f6a', lipi='#1c0a30', iris=('#1f6ad0', '#5fd4ff', '#e8ffff'))
    half = dict(skin='#6468c6', sk2='#4a4aa6', sk3='#3f3c96', blush='#7a5cc4', white='#dce8ff', lash='#0b0620', brow='#1a1450', lip='#b02c74', lipi='#2c0c3c', iris=('#1f6ad0', '#5fd4ff', '#e8ffff'))
    full = dict(skin='#cfe2ff', sk2='#a9bdf2', sk3='#7f8ed8', blush='#c9d4fb', white='#ffffff', lash='#0b0620', brow='#3a3a8c', lip='#e23c80', lipi='#4a1048', iris=('#1f6ad0', '#5fd4ff', '#e8ffff'))
    gmask = fill('M400,480 L584,456 C592,530 612,576 638,604 C662,576 690,530 698,456 L860,480 V700 H400Z', '#fff')
    seam = line('M638,606 V690', '#9fe0ff', 4)
    lay = pixels([hair + cloak, hd.draw(dark), hd.draw(half), hd.draw(full), gmask, seam + fur, front_hair + hd.svg(crown), creases(ha['marks'], w1, hand_, Fo, C, '#8496e2', .8)])
    g = mask(lay[4]) & (body[..., 6] > 0); body[..., 7][g] = 5
    bt = shade(body, B_, vb, {1: ('#2a2474', '#5c60c0', '#bcd6ff', '#f0f8ff'), 5: gown}, (.17, .44, 1.1), rim=(.8, .4, .5), rimc={1: '#5a5cc0', 5: '#4a52b8'}, away=(.7, .7))
    face = np.where((rel > .34)[..., None], lay[3], np.where((rel > .13)[..., None], lay[2], lay[1])); im = lay[0]
    for q in (back, bt, face, lay[5], lay[6], etch(front, lay[7], (.52, .60, .86))): im = over(im, q)
    return im
def hiri():
    r = random.Random(3); S, hands_, inside, Fo, C = scenes.hiri(); lamps = [inside(0, 95, 6), inside(-4, 125, 88), inside(190, 260, 200)]; L2 = seen(inside(0, 100, 30), Fo, C)
    d = render(S, lamps, 'hh', Fo, C); v = glow(d, S, lamps, power=[3.0, 1.7, .285], reach=[60, 115, 900], wrap=.05, sew=.10, thread=.5, amb=.04)
    skin = ('#2c1030', '#83323a', '#f0a050', '#fff0b8'); gold = ('#5a2418', '#c07018', '#ffcf4a', '#fffbe0'); nails = ('#6a2a3c', '#c8685a', '#ffd0a0', '#fffbe8'); sun = ('#36102c', '#a03c14', '#f08a20', '#ffd860'); red = ('#2c0618', '#86182a', '#ee4a28', '#ffd0a0'); cold = {1: '#9a5cb4', 2: '#d8a0e0', 4: '#f0b060', 5: '#b0507c', 3: '#c060a0'}
    front = shade(d, S, v, {1: skin, 2: nails, 4: gold}, (.15, .40, .95), rim=(-.8, .35, .5), rimc=cold, away=(-.5, .8), ink=(1.4, 1.8))
    for (w, h), l in zip(hands_, (False, True)): side('hiri', w, h, Fo, C, l)
    hd = Head(Z.HIRI, dict(E['smug'], curl=.35, mw=1), 548, 190, .98, 3, True); LB = (430, 440, 270); rel = blur(hd.relief(LB, power=1.75, reach=270, sew=0, wrap=.08), 2 * K)
    B_ = Solid(); bust(B_, 552, 418, 1.0, 176, False, 42, -4)
    for q, X in ((-1, 372), (1, 740)): B_.bone(A(*flatcam(X, 452, -10)), A(*flatcam(X + q * 46, 760, 10)), 50, 40, (0, 0, -1), 1, 30)
    B_.group(3)
    for i in range(15): t = i / 14; B_.add('E', A(*flatcam(552 - 92 * math.cos(math.pi * t), 388 + 122 * math.sin(math.pi * t) ** .85, 26 + 62 * math.sin(math.pi * t) ** .7)), np.eye(3), (15, 15, 15), 0)
    lb = flatcam(440, 470, 230); body = render(B_, lb, 'hb'); vb, _ = lit(body, B_, lb, 1.15, 250, .04, sew=.10, thread=.5, amb=.03)
    jet = ('#160818', '#4a2038', '#f0a860', '#8a58a8'); hair = ''; tf = hd.tf
    for i in sorted(range(9), key=lambda i: -abs(i - 4)): a = (i - 4) * .30; hair += strand([(300 + 26 * math.sin(a), 146), (300 + 90 * math.sin(a), 104), (300 + 110 * math.sin(a), 40), (300 + 150 * math.sin(a), -40 + 50 * abs(math.sin(a)))], 42, jet, L2, 'spike', 330, tf, 1.1, back=(100, 0), hairs=.8, r=r)
    ear = ell(190, 324, 19, 30, INKC) + ell(191, 324, 15, 26, '#5a2234') + F.brush([(182, 306), (196, 310), (198, 334), (188, 346)], 6, '#f0a050') + line('M188,350 a13,15 0 1,0 .1,0', INKC, 11) + line('M188,350 a13,15 0 1,0 .1,0', '#c07018', 6) + line('M180,376 a13,15 0 0,0 16,0', '#fff0b8', 5)
    cap = 'M196,262 C184,190 226,122 304,118 C384,120 416,190 402,262 C392,206 360,178 304,174 C250,178 212,206 196,262Z'; cap = fill(cap, INKC, f'stroke="{INKC}" stroke-width="3"') + fill(cap, jet[0]) + ''.join(F.brush([(210 + 24 * i, 232 - 46 * math.sin((i + .6) / 8 * math.pi)), (222 + 21 * i, 200 - 44 * math.sin((i + .6) / 8 * math.pi)), (246 + 15 * i, 156 - 16 * math.sin((i + .6) / 8 * math.pi)), (270 + 8 * i, 128)], 5, '#6a3048' if i % 2 else '#4a2038', .3) for i in range(8)) + F.brush([(400, 246), (398, 200), (376, 150), (330, 124)], 7, '#8a58a8', .4) + line('M268,122 Q301,136 334,122', INKC, 12) + line('M268,122 Q301,136 334,122', '#ffcf4a', 7) + line('M280,128 Q301,134 322,128', '#fff8d0', 2.4)
    mk = lambda c: ell(322, 262, 9, 11, INKC) + ell(322, 262, 6.5, 8.5, c) + ell(321, 266, 3, 3, '#fff8d0')
    dark = dict(skin='#3c1838', sk2='#30122f', sk3='#28102c', blush='#4a1c3a', lash='#0f0414', brow='#12061a', lip='#7a2434', lipi='#1c0814', marks=mk('#c07018')); half = dict(skin='#9a4640', sk2='#843640', sk3='#6e2a3a', blush='#a84a40', lash='#0f0414', brow='#1c0a1c', lip='#b03a3a', lipi='#3a0c1c', marks=mk('#ffcf4a')); full = dict(skin='#f2a458', sk2='#e08a48', sk3='#b85c3c', blush='#f49850', lash='#1c0814', brow='#2c1018', lip='#d8483c', lipi='#5a1420', marks=mk('#ffe890'))
    wrap = fill('M340,470 C430,570 580,660 800,690 H300Z', '#fff'); lay = pixels([hair + hd.svg(ear), hd.draw(dark), hd.draw(half), hd.draw(full), wrap, hd.svg(cap), ''.join(creases(h['marks'], w, d, Fo, C, '#4a1830', 1.1, ('hard',)) for w, h in hands_), fill('M%.0f,%.0f L%.0f,%.0f L%.0f,%.0f Z' % (*seen(inside(-4, 30, 20), Fo, C), *seen(inside(0, 215, -6), Fo, C), *seen(inside(8, 30, -20), Fo, C)), '#fff0b8')])
    g = mask(lay[4]) & (body[..., 7] == 1); body[..., 7][g] = 5
    bt = shade(body, B_, vb, {1: skin, 5: sun, 3: red}, (.13, .36, .92), rim=(.8, .35, .5), rimc=cold, away=(.4, .8)); face = np.where((rel > .36)[..., None], lay[3], np.where((rel > .13)[..., None], lay[2], lay[1])); im = lay[0]
    for q in (bt, face, lay[5], lay[7], etch(front, lay[6], (.62, .48, .52))): im = over(im, q)
    return im
def king():
    r = random.Random(8); S, w, h, m, Fo, C, ridge = scenes.king(); lamps = [w(m + A(24, -14, 26)), w(m + A(-30, 0, 40))]; L2 = seen(w(m), Fo, C)
    d = render(S, lamps, 'kh', Fo, C); v = glow(d, S, lamps, power=[1.7, 1.5], reach=[70, 70], wrap=.05, sew=.12, thread=.45, amb=.05)
    skin = ('#2c1230', '#80383c', '#f0b078', '#fff4d8'); gold = ('#4a2020', '#b06a1c', '#ffd050', '#fffbe0'); nails = ('#5a2c44', '#b8706a', '#ffdcb8', '#ffffff'); crim = ('#2a0820', '#7a1028', '#dc2c38', '#ff9a80'); steel = ('#28244c', '#6a78b0', '#cfe0ff', '#ffffff'); erm = ('#3a2c54', '#8a78a0', '#fff0dc', '#ffffff'); cold = {1: '#8a5cb0', 2: '#c8a0e0', 4: '#e0a060', 5: '#8a3478', 7: '#8fa4ff', 6: '#9a88d0'}
    st = d[..., 7] == 7; v[st] = glow(d, S, lamps, power=[1.7, 1.5], reach=[80, 80], wrap=.05, sew=0, amb=.10)[st]
    front = shade(d, S, v, {1: skin, 2: nails, 4: gold, 5: crim, 7: steel}, (.15, .40, .92), rim=(.8, .4, .5), rimc=cold, away=(.6, .8), ink=(1.6, 2.2))
    side('king', w, h, Fo, C, False)
    hd = Head(Z.KING, dict(E['smirk'], open=.86, iris=.86, low=.25), 662, 262, 1.02, -3, True); LB = (470, 380, 240); rel = blur(hd.relief(LB, power=1.9, reach=290, sew=0, wrap=.08), 2 * K); tf = hd.tf
    B_ = Solid(); bust(B_, 672, 492, 1.05, 200, False, 46); kb = lambda x, y, z, a, b, c, k, q=0: B_.add('E', A(*flatcam(x, y, z)), rot('z', q), (a, b, c), k); B_.group(6); kb(672, 640, 0, 250, 176, 120, 0); kb(480, 640, 0, 96, 120, 96, 90, 10); kb(864, 640, 0, 96, 120, 96, 90, -10);  lb = flatcam(470, 380, 260); body = render(B_, lb, 'kb'); vb, _ = lit(body, B_, lb, 1.6, 300, .04, sew=.10, thread=.5, amb=.03)
    grey = ('#241c3c', '#5c5478', '#ffe8cc', '#8a80c0'); fall = lambda A_, B__, n, wd: ''.join(strand(Z.lerp(A_, B__, i / (n - 1)), wd * r.uniform(.8, 1.2), grey, L2, 'taper', 380, tf, back=(1000, 100), r=r) for i in range(n))
    hback = fall([(250, 186), (180, 210), (160, 320), (120, 470)], [(280, 196), (226, 216), (212, 300), (204, 440)], 4, 44); hfront = fall([(390, 180), (424, 220), (420, 300), (452, 440)], [(360, 190), (398, 226), (404, 290), (416, 400)], 3, 34); beard = ''
    for i in sorted(range(11), key=lambda i: -abs(i - 5)): t = i / 10; x = 212 + 178 * t; b = math.sin(math.pi * t); beard += strand([(x, 336 + 84 * b ** .8), (x + (312 - x) * .02 - 8 * (1 - 2 * t), 404 + 34 * b), (x + (312 - x) * .45, 452 + 28 * b), (314 + (x - 314) * .24, 500 + 62 * b)], 40, grey, L2, 'leaf', 380, tf, 1.1, back=(1000, 100), r=r, hairs=.6)
    lip = ''.join(strand(p, q, grey, L2, 'taper', 460, tf, 1.3, r=r, hairs=0) for p, q in (([(322, 380), (300, 376), (268, 386), (240, 426)], 22), ([(320, 380), (342, 376), (360, 386), (382, 420)], 20)))
    cr = 'M204,206 L172,84 L238,148 L258,48 L306,140 L354,44 L374,144 L434,76 L402,200 C352,222 254,226 204,206Z'; crown = line(cr, INKC, 6) + fill(cr, '#4a2020') + fill('M354,44 L374,144 L434,76 L402,200 C390,206 376,210 362,213Z', '#b06a1c') + fill('M434,76 L402,200 C398,202 394,204 390,205 L396,140Z', '#ffd050') + fill('M354,44 L374,144 L360,150Z M258,48 L306,140 L284,146Z M172,84 L238,148 L222,160Z', '#ffd050') + line('M208,198 C254,216 352,212 400,192', '#ffd050', 4) + ''.join(ell(x, y, 11, 11, INKC) + ell(x, y, 8, 8, '#7a1028') + ell(x + 2, y + 2, 5, 5, '#ff5a48') for x, y in ((172, 84), (258, 48), (354, 44), (434, 76))) + ''.join(ell(x, y, 8, 9, INKC) + ell(x, y, 5.5, 6.5, c) for x, y, c in ((248, 190, '#2c50b0'), (308, 194, '#e8283c'), (364, 186, '#5aa0ff')))
    dark = dict(skin='#3a1a3a', sk2='#301432', sk3='#28102c', blush='#441c3a', white='#a89ac0', lash='#0f0414', brow='#1c1430', lip='#6a2434', lipi='#1c0814', iris=('#8a4a10', '#ffb020', '#fff0a0')); half = dict(skin='#94504c', sk2='#7e3e44', sk3='#6a303c', blush='#a0544a', white='#f0dcd0', lash='#0f0414', brow='#2c2440', lip='#8a3a3a', lipi='#3a0c1c', iris=('#8a4a10', '#ffb020', '#fff0a0')); full = dict(skin='#f4bc88', sk2='#e09c70', sk3='#b06c54', blush='#f0a878', white='#fffaf0', lash='#1c0814', brow='#4a3c58', lip='#c05a48', lipi='#5a1420', iris=('#8a4a10', '#ffb020', '#fff0a0'))
    cape = fill('M300,640 C420,690 560,660 640,610 L672,690 L704,610 C780,660 900,690 990,640 V700 H300Z', '#fff'); spots = ''.join(fill(f'M{x},{y-13} C{x+8},{y} {x+6},{y+10} {x},{y+15} C{x-6},{y+10} {x-8},{y} {x},{y-13}Z', INKC) for x, y in ((520, 560), (560, 620), (590, 550), (770, 545), (820, 610), (840, 550), (890, 600), (630, 640), (740, 640), (880, 660), (500, 640)))
    lay = pixels([hback, hd.draw(dark), hd.draw(half), hd.draw(full), cape, spots, beard + lip + hfront + hd.svg(crown), creases(h['marks'], w, d, Fo, C, '#6a2c3c', 1.0), line('M%.1f,%.1f L%.1f,%.1f' % (*seen(ridge[0], Fo, C), *seen(ridge[1], Fo, C)), '#4a5490', 2.6)]); lay[8][..., 3] *= d[..., 7] == 7
    b = (body[..., 6] > 0) & (body[..., 7] == 6); yy, xx = np.mgrid[0:H * K, 0:W * K] / K; body[..., 7][(body[..., 7] == 1) & ((yy > 470) | (np.abs(xx - 672) > 62 + np.maximum(0, yy - 440) * .5))] = 6; b = body[..., 7] == 6; body[..., 7][mask(lay[4]) & b] = 5; bt = shade(body, B_, vb, {1: skin, 5: crim, 6: erm}, (.13, .38, .95), rim=(.8, .4, .5), rimc=cold, away=(.6, .8))
    face = np.where((rel > .36)[..., None], lay[3], np.where((rel > .13)[..., None], lay[2], lay[1])); im = lay[0]
    for q in (bt, lay[5], face, lay[6], etch(over(front, lay[8]), lay[7], (.62, .46, .46))): im = over(im, q)
    return im
def big(im, name, col=(30, 40, 110)):
    y, x = np.mgrid[0:H, 0:W]; g = np.array(col) * (1.5 - np.hypot((x - 480) / 480, (y - 300) / 344)[..., None] * .7).clip(.2); b = Image.fromarray(np.concatenate([g, g[..., :1] * 0 + 255], -1).clip(0, 255).astype(np.uint8)); b.alpha_composite(im); b.convert('RGB').save(name)
if __name__ == '__main__':
    for n in sys.argv[1:]:
        f = {'desiris': 'desiris_b.png', 'hiri': 'hiri_a.png', 'king': 'king_b.png'}[n]; im = save(globals()[n](), f); big(im, f'see_{n}.png', dict(desiris=(40, 60, 170), hiri=(120, 50, 20), king=(120, 30, 40))[n]); print(n, os.path.getsize(f) // 1024, 'KB')
