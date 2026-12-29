"""cast.py - who they are in the dark: colours, heads, hair, clothes. The poses are in poses.py."""
from stage import *
def looks(base, dark, half, full): return [dict(base, **d) for d in (dark, half, full)]

# ------------------------------------------------------------------ Desiris
D = dict(skin=('#221c66', '#5a5fc0', '#b4d4fb', '#f6fcff'), gown=('#120d3c', '#262a7c', '#4c6ad0', '#a8d8ff'), white=('#3a3f94', '#7f92dc', '#d4e8ff', '#ffffff'), nails=('#4f9be4', '#7fd0f8', '#c8f8ff', '#ffffff'), rim={1: '#8f9cf0', 5: '#3a409c', 6: '#b8c4ff', 2: '#9ff0ff'})
D['tones'] = {1: D['skin'], 2: D['nails'], 5: D['gown'], 6: D['white']}; EYES = ('#1f6ad0', '#5fd4ff', '#e8ffff')
D['looks'] = (dict(skin='#2e2878', sk2='#241d62', sk3='#1d1754', blush='#2e2878', white='#8fa4ea', lash='#0b0620', brow='#120c3a', lip='#7a1f6a', lipi='#1c0a30', iris=EYES), dict(skin='#6468c6', sk2='#4a4aa6', sk3='#3f3c96', blush='#6468c6', white='#dce8ff', lash='#0b0620', brow='#1a1450', lip='#b02c74', lipi='#2c0c3c', iris=EYES), dict(skin='#cfe2ff', sk2='#a9bdf2', sk3='#7f8ed8', blush='#cfe2ff', white='#ffffff', lash='#0b0620', brow='#3a3a8c', lip='#e23c80', lipi='#4a1048', iris=EYES))
ICE, ICE2 = ('#1b1a5c', '#3b4db0', '#a9d6ff', '#6a7be0'), ('#141048', '#2a3288', '#6f9ee8', '#4a55b8')
def desiris_locks(hd, L, r, wind=0, back=(1000, 0)):
    o = ''
    for p, w, k in (([(352, 130), (420, 118), (446, 190), (470 + wind, 262)], 36, 'taper'), ([(350, 130), (404, 140), (420, 210), (446 + wind, 340)], 28, 'taper'), ([(340, 128), (222, 96), (176, 190), (126 - wind, 300)], 44, 'taper'), ([(340, 130), (236, 118), (196, 220), (176 - wind, 390)], 36, 'taper'), ([(352, 134), (300, 150), (236, 212), (214, 330)], 40, 'spike'), ([(352, 134), (324, 164), (276, 216), (240, 296)], 28, 'spike'), ([(354, 134), (366, 170), (392, 214), (404, 288)], 27, 'spike')): o += strand(p, w * 1.12, ('#262878', '#5468cc', '#d6eeff', '#8b9cf4'), L, k, 460, hd.tf, 1.25, back=back, hairs=.6, r=r)
    c = ''
    for x, y, n, a in ((212, 196, 48, -48), (236, 164, 70, -30), (268, 142, 92, -14), (304, 130, 120, 0), (342, 132, 88, 13), (376, 148, 62, 28), (402, 176, 40, 46)): c += F.turn(a, x, y, fill(f'M{x-10},{y+4} L{x},{y-n} L{x+10},{y+4}Z', INKC) + fill(f'M{x-7},{y+2} L{x},{y-n+10} L{x+7},{y+2}Z', '#2c6ac0') + fill(f'M{x+7},{y+2} L{x},{y-n+10} L{x+1},{y+2}Z', '#b8f4ff'))
    d = 'M206,206 C236,150 290,130 330,134 C372,138 398,160 410,190'; return o + hd.svg(c + line(d, INKC, 11) + line(d, '#4fa8e8', 6) + line(d, '#d8fbff', 2.4) + fill('M352,134 L363,155 L352,184 L341,155Z', INKC) + fill('M352,140 L359,155 L352,177 L345,155Z', '#9ff0ff'))
def fur(sides, L, r, w=46, n=44):
    """a collar of white fox: long tufts that all lie the same way, dark under, light where the lamp finds them"""
    out = ''; T = []
    for q, s in sides:
        A_ = bez(q, 60)
        for i in range(n):
            u = (i + .5) / n; j = min(len(A_) - 2, int(u * (len(A_) - 1))); x, y = A_[j]; X, Y = A_[j + 1]; an = math.atan2(Y - y, X - x)
            for lane, tilt_ in ((1, .62), (.1, .30), (-.8, -.25)): T.append((lane, x - math.sin(an) * s * lane * w * .30, y + math.cos(an) * s * lane * w * .30, an + s * tilt_ + r.uniform(-.16, .16), r.uniform(.8, 1.25) * w * .74, r.uniform(-.3, .3)))
    leaf = lambda x, y, b, Q, c, k: outline(across(bez([(x, y), (x + math.cos(b) * Q * .4, y + math.sin(b) * Q * .4), (x + math.cos(b) * Q * .8, y + math.sin(b) * Q * .8), (x + math.cos(b + c) * Q, y + math.sin(b + c) * Q)], 7), lambda t: k / 2 * SHAPE['spike'](t)))
    out += ''.join(line(leaf(x, y, b, Q, c, 17), INKC, 5) for _, x, y, b, Q, c in T)
    for lane in (1, .1, -.8):
        for l, x, y, b, Q, c in T:
            if l != lane: continue
            far = math.hypot(L[0] - x, L[1] - y); near_ = far < 330 + r.uniform(-70, 70); out += fill(leaf(x, y, b, Q, c, 17), '#4652b0' if lane == 1 else '#7486da') + (fill(leaf(x + (L[0] - x) / far * 3, y + (L[1] - y) / far * 3, b, Q * .86, c, 9), '#f0f8ff' if near_ else '#a9bdf6') if lane < 1 or near_ else '')
    return out

# ------------------------------------------------------------------ Hiri
S_ = dict(skin=('#2c1030', '#83323a', '#f0a050', '#fff0b8'), gold=('#5a2418', '#c07018', '#ffcf4a', '#fffbe0'), nails=('#6a2a3c', '#c8685a', '#ffd0a0', '#fffbe8'), sun=('#36102c', '#8c2a10', '#e8680c', '#ffb428'), red=('#2c0618', '#86182a', '#ee4a28', '#ffd0a0'), rim={1: '#9a5cb4', 2: '#d8a0e0', 4: '#f0b060', 5: '#b0507c', 3: '#c060a0'})
S_['tones'] = {1: S_['skin'], 2: S_['nails'], 4: S_['gold'], 5: S_['sun'], 3: S_['red']}; HE = ('#6a2a08', '#ff9a18', '#fff2a0')
def mark(c): return ell(322, 262, 9, 11, INKC) + ell(322, 262, 6.5, 8.5, c) + ell(321, 266, 3, 3, '#fff8d0')
S_['looks'] = (dict(skin='#3c1838', sk2='#30122f', sk3='#28102c', blush='#3c1838', lash='#0f0414', brow='#12061a', lip='#7a2434', lipi='#1c0814', white='#d8a890', iris=HE, marks=mark('#c07018')), dict(skin='#9a4640', sk2='#843640', sk3='#6e2a3a', blush='#9a4640', lash='#0f0414', brow='#1c0a1c', lip='#b03a3a', lipi='#3a0c1c', white='#ffe8c8', iris=HE, marks=mark('#ffcf4a')), dict(skin='#f2a458', sk2='#e08a48', sk3='#b85c3c', blush='#f2a458', lash='#1c0814', brow='#2c1018', lip='#d8483c', lipi='#5a1420', white='#fffaf0', iris=HE, marks=mark('#ffe890')))
JET = ('#160818', '#4a2038', '#f0a860', '#8a58a8')
def hiri_knot(hd, L, r, back=(100, 0), high=1.0):
    o = ''
    for i in sorted(range(9), key=lambda i: -abs(i - 4)): a = (i - 4) * .30; o += strand([(300 + 26 * math.sin(a), 146), (300 + 90 * math.sin(a), 146 - 42 * high), (300 + 110 * math.sin(a), 146 - 106 * high), (300 + 150 * math.sin(a), 146 - (186 - 50 * abs(math.sin(a))) * high)], 42, JET, L, 'spike', 330, hd.tf, 1.1, back=back, hairs=.8, r=r)
    return o + hd.svg(ell(190, 324, 19, 30, INKC) + ell(191, 324, 15, 26, '#5a2234') + F.brush([(182, 306), (196, 310), (198, 334), (188, 346)], 6, '#f0a050') + line('M188,350 a13,15 0 1,0 .1,0', INKC, 11) + line('M188,350 a13,15 0 1,0 .1,0', '#c07018', 6) + line('M180,376 a13,15 0 0,0 16,0', '#fff0b8', 5))
def hiri_cap(hd):
    c = 'M196,262 C184,190 226,122 304,118 C384,120 416,190 402,262 C392,206 360,178 304,174 C250,178 212,206 196,262Z'; q = lambda i: math.sin((i + .6) / 8 * math.pi)
    return hd.svg(fill(c, INKC, f'stroke="{INKC}" stroke-width="3"') + fill(c, JET[0]) + ''.join(F.brush([(210 + 24 * i, 232 - 46 * q(i)), (222 + 21 * i, 200 - 44 * q(i)), (246 + 15 * i, 156 - 16 * q(i)), (270 + 8 * i, 128)], 5, '#6a3048' if i % 2 else '#4a2038', .3) for i in range(8)) + F.brush([(400, 246), (398, 200), (376, 150), (330, 124)], 7, '#8a58a8', .4) + line('M268,122 Q301,136 334,122', INKC, 12) + line('M268,122 Q301,136 334,122', '#ffcf4a', 7) + line('M280,128 Q301,134 322,128', '#fff8d0', 2.4))
def beads(S, x, y, w=92, deep=122, n=15):
    S.group(3)
    for i in range(n): t = i / (n - 1); S.add('E', A(*flatcam(x - w * math.cos(math.pi * t), y + deep * math.sin(math.pi * t) ** .85, 26 + 62 * math.sin(math.pi * t) ** .7)), np.eye(3), (15, 15, 15), 0)

# ------------------------------------------------------------------ the King
# (his skin is brown, as in the dialogues: a face is the same everywhere)
KG = dict(skin=('#220e26', '#642c30', '#bf7a4e', '#f8cf9c'), gold=('#4a2020', '#b06a1c', '#ffd050', '#fffbe0'), nails=('#48243a', '#955850', '#e6b088', '#fff0dc'), crim=('#2a0820', '#7a1028', '#dc2c38', '#ff9a80'), steel=('#28244c', '#6a78b0', '#cfe0ff', '#ffffff'), erm=('#3a2c54', '#8a78a0', '#fff0dc', '#ffffff'), rim={1: '#8a5cb0', 2: '#c8a0e0', 4: '#e0a060', 5: '#8a3478', 7: '#8fa4ff', 6: '#9a88d0'})
KG['tones'] = {1: KG['skin'], 2: KG['nails'], 4: KG['gold'], 5: KG['crim'], 6: KG['erm'], 7: KG['steel']}; KE = ('#8a4a10', '#ffb020', '#fff0a0')
KG['looks'] = (dict(skin='#3a1a3a', sk2='#301432', sk3='#28102c', blush='#3a1a3a', white='#a89ac0', lash='#0f0414', brow='#1c1430', lip='#6a2434', lipi='#1c0814', iris=KE), dict(skin='#74403a', sk2='#623236', sk3='#502630', blush='#74403a', white='#f0dcd0', lash='#0f0414', brow='#2c2440', lip='#8a3a3a', lipi='#3a0c1c', iris=KE), dict(skin='#c4835a', sk2='#ad6c4a', sk3='#87503c', blush='#c4835a', white='#fffaf0', lash='#1c0814', brow='#4a3c58', lip='#9c4638', lipi='#5a1420', iris=KE))
GREY = ('#241c3c', '#5c5478', '#ffe8cc', '#8a80c0')
def king_hair(hd, L, r, back=(1000, 100)):
    """-> behind the face, before it"""
    f = lambda a, b, n, w: ''.join(strand(Z.lerp(a, b, i / (n - 1)), w * r.uniform(.8, 1.2), GREY, L, 'taper', 380, hd.tf, back=back, hairs=.7, r=r) for i in range(n))
    o = f([(250, 186), (180, 210), (160, 320), (120, 470)], [(280, 196), (226, 216), (212, 300), (204, 440)], 4, 44); q = ''
    for i in sorted(range(11), key=lambda i: -abs(i - 5)): t = i / 10; x = 212 + 178 * t; b = math.sin(math.pi * t); q += strand([(x, 336 + 84 * b ** .8), (x + (312 - x) * .02 - 8 * (1 - 2 * t), 404 + 34 * b), (x + (312 - x) * .45, 452 + 28 * b), (314 + (x - 314) * .24, 500 + 62 * b)], 40, GREY, L, 'leaf', 380, hd.tf, 1.1, back=back, r=r, hairs=.6)
    q += ''.join(strand(p, w, GREY, L, 'taper', 460, hd.tf, 1.3, r=r, hairs=0) for p, w in (([(322, 380), (300, 376), (268, 386), (240, 426)], 22), ([(320, 380), (342, 376), (360, 386), (382, 420)], 20)))
    return o, q + f([(390, 180), (424, 220), (420, 300), (452, 440)], [(360, 190), (398, 226), (404, 290), (416, 400)], 3, 34)
def crown(hd, right=True):
    """five plates of beaten gold; the light comes from the side of the lamp. right: in the axes of the face"""
    pts = [(204, 206), (172, 84), (238, 148), (258, 48), (306, 140), (354, 44), (374, 144), (434, 76), (402, 200)]; base = lambda x: 206 + 18 * math.sin((x - 204) / 198 * math.pi) - 6 * (x - 204) / 198; o = ''; tones = ['#4a2020', '#7a3c1a', '#b06a1c', '#e8a02c', '#ffd860']
    d = P(pts) ; o += line(d, INKC, 7) + fill(d + ' M204,206 C254,226 352,222 402,200Z', tones[0]); n = 0
    for (x0, y0), (x1, y1), (x2, y2), k in ((pts[0], pts[1], pts[2], 0), (pts[2], pts[3], pts[4], 1), (pts[4], pts[5], pts[6], 2), (pts[6], pts[7], pts[8], 3)):
        q = k if right else 3 - k; o += fill(P([(x1, y1), (x0, y0), (x0 if k else 204, base(x0)), ((x0 + x2) / 2, base((x0 + x2) / 2))]), tones[q + 1 if right else q]) + fill(P([(x1, y1), (x2, y2), (x2, base(x2)), ((x0 + x2) / 2, base((x0 + x2) / 2))]), tones[q if right else q + 1])
    band = 'M205,196 C254,216 352,212 403,190'; o += line(band, INKC, 17) + line(band, '#8a4c1a', 13) + line('M300,209 C340,209 372,203 403,190' if right else 'M205,196 C232,206 262,210 300,209', '#ffd050', 13) + line('M206,190 C254,209 352,205 401,184', '#fff0a8', 2.4)
    return hd.svg(o + ''.join(ell(x, y, 11, 11, INKC) + ell(x, y, 8, 8, '#8a1028') + ell(x + (2 if right else -2), y + 1, 5, 5, '#ff5a48') + ell(x + (3 if right else -3), y - 1, 2, 2, '#ffe0d0') for x, y in (pts[1], pts[3], pts[5], pts[7])) + ''.join(ell(x, y, 8, 9, INKC) + ell(x, y, 5.5, 6.5, c) + ell(x + (2 if right else -2), y - 2, 2, 2, '#fff') for x, y, c in ((246, 206, '#2c60d0'), (304, 210, '#e8283c'), (362, 203, '#4a90ff'))))
def robe(x, y, s=1.0):
    """the ermine on his shoulders, in heavy folds"""
    B_ = Solid(); bust(B_, x, y, 1.05 * s, 200, False, 46); B_.group(6); k = lambda dx, dy, z, a, b, c, m, q=0: B_.add('E', A(*flatcam(x + dx * s, y + dy * s, z)), EYE @ rot('z', q), (a * s, b * s, c), m)
    k(0, 160, 0, 236, 178, 104, 0)
    for q in (-1, 1): k(q * 190, 150, 0, 96, 122, 92, 80, 14 * q); [B_.bone(A(*flatcam(x + q * a * s, y + 26 * s + b, 76)), A(*flatcam(x + q * c * s, y + 330 * s, 118)), 7 * s, 26 * s, (0, 0, -1), 1, 24) for a, b, c in ((64, 0, 70), (112, 20, 142), (164, 44, 226), (212, 86, 300))]
    return B_
def ermine(x, y, s=1.0): return ''.join((lambda X, Y: fill(f'M{X},{Y-13} C{X+8},{Y} {X+6},{Y+10} {X},{Y+15} C{X-6},{Y+10} {X-8},{Y} {X},{Y-13}Z', INKC))(x + a * s, y + b * s) for a, b in ((-152, 78), (-112, 134), (-84, 62), (98, 58), (146, 122), (166, 60), (216, 110), (-52, 152), (64, 150), (208, 172), (-172, 156), (-216, 112), (-232, 176)))

# ------------------------------------------------------------------ Amblico
AM = dict(skin=('#241248', '#6e4a9c', '#ecc0f2', '#fff2ff'), cloth=('#150930', '#35166e', '#7a3cd8', '#dcb0ff'), white=('#33245c', '#8a74bc', '#f0dcff', '#ffffff'), nails=('#5a2ca0', '#9a50e0', '#e8a8ff', '#ffffff'), rim={1: '#8a78e8', 2: '#c090ff', 5: '#5840c0', 6: '#a898f0'})
AM['tones'] = {1: AM['skin'], 2: AM['nails'], 5: AM['cloth'], 6: AM['white']}; AE = ('#5a10b0', '#e050ff', '#ffe0ff')
AM['looks'] = (dict(skin='#321a5c', sk2='#28144e', sk3='#200f42', blush='#321a5c', white='#a088d8', lash='#0c0420', brow='#160a34', lip='#5c2468', lipi='#180828', iris=AE), dict(skin='#7e56a8', sk2='#684494', sk3='#543480', blush='#7e56a8', white='#e8d0ff', lash='#0c0420', brow='#2c1a5c', lip='#8a3a80', lipi='#2c0c40', iris=AE), dict(skin='#f0c8f4', sk2='#d4a0e0', sk3='#a06cbc', blush='#f0c8f4', white='#ffffff', lash='#160830', brow='#5a4494', lip='#c4508c', lipi='#4a1040', iris=AE))
LIL, LIL2 = ('#30206a', '#7460bc', '#f0d4ff', '#8f80e8'), ('#1e1248', '#443090', '#a87ce0', '#5a4cc0')
def amblico_locks(hd, L, r, wind=0, back=(1000, 40)): return ''.join(strand(p, w * 1.08, LIL, L, 'taper', 400, hd.tf, 1.2, back=back, hairs=.25, r=r) for p, w in (([(300, 124), (206, 104), (176, 200), (130 - wind, 330)], 48), ([(300, 126), (230, 120), (196, 220), (176 - wind, 380)], 40), ([(306, 124), (410, 104), (436, 200), (470 + wind, 300)], 46), ([(294, 130), (262, 172), (238, 222), (228, 300)], 38), ([(296, 130), (278, 180), (270, 230), (250, 286)], 29), ([(300, 128), (374, 166), (414, 260), (396 + wind * .3, 396)], 42), ([(300, 130), (330, 178), (362, 226), (356, 292)], 32)))
def collar(x, y, L, r):
    """two high wings of cloth, open round the neck, and the stone that shuts them. -> behind the head, before the chest"""
    g = lambda q, pts: B([(x + q * a, y + b) for a, b in pts], True); o = b = ''
    for q in (-1, 1):
        near_ = (L[0] - x) * q > 0; wing = g(q, [(12, 158), (40, 90), (70, 0), (104, -104), (150, -60), (166, 10), (140, 96), (100, 130), (50, 160), (12, 158)]); inner = g(q, [(12, 158), (40, 90), (70, 0), (104, -104), (96, -10), (74, 70), (24, 156), (22, 158), (14, 158), (12, 158)])
        o += line(wing, INKC, 5) + fill(wing, '#35166e' if near_ else '#1c0c40') + fill(inner, '#dcb0ff' if near_ else '#7a3cd8') + line(B([(x + q * a, y + b) for a, b in [(104, -104), (150, -60), (166, 10), (140, 96)]]), '#8f80e8', 2.6)
    return o + ell(x, y + 160, 16, 19, INKC) + ell(x, y + 160, 12, 15, '#a020d0') + ell(x - 3, y + 156, 6, 7, '#ff90ff') + ell(x - 4, y + 153, 2.4, 2.4, '#fff')
