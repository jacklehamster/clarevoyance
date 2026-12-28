"""mad.py mad_a mad_b - Dr. Mad, and his big red button (the user's idea): his fist goes up, a vicious smile; then it comes down on it, with joy."""
from poses import *
from hands import frame
from grip import thumb_on
import faces as FF
# ------------------------------------------------------------------ who he is in the dark: everything on him is lit green, from below
DM = dict(skin=('#10262e', '#3c6a62', '#bfe0a8', '#fbffe6'), coat=('#12303a', '#3a6c70', '#c4ece0', '#ffffff'), nails=('#3c6a62', '#8cc0a0', '#e0ffd8', '#ffffff'), rim={1: '#4aa890', 2: '#a0f0d0', 5: '#58b0a8', 6: '#58b0a8'})
DM['tones'] = {1: DM['skin'], 2: DM['nails'], 5: DM['coat'], 6: DM['coat']}; DE = ('#0a5a34', '#30e088', '#eafff0'); DC = DM['rim']; 
DM['looks'] = (dict(skin='#18343a', sk2='#132a32', sk3='#0e2129', blush='#18343a', white='#7ab8a0', lash='#050f12', brow='#0c1c22', lip='#4a3040', lipi='#120a14', iris=DE), dict(skin='#4c7c6c', sk2='#3c665e', sk3='#2c4e4c', blush='#4c7c6c', white='#d8f4e0', lash='#050f12', brow='#16343a', lip='#7a4a4c', lipi='#1c0c18', iris=DE), dict(skin='#cce8b4', sk2='#a4ca9c', sk3='#6c9880', blush='#cce8b4', white='#ffffff', lash='#0a1a1c', brow='#4c7c78', lip='#a8605a', lipi='#2c1018', iris=DE))
WHITE, WHITE2 = ('#24404c', '#8aa6b0', '#f2fbf8', '#c8e8e0'), ('#1c3440', '#5c7c8a', '#c4d8dc', '#8cc0bc')
MODEL = dict(MAN_ := FF.MAN, face=FF.skull(5, 20, 8), nx=254, fx=363, ew=40, eh=35, ir=20, lw=5, bw=13, bu=25, my=424, mx=320, mw=22, lipo=.25, undero=.20, under='M196,100 H404 V166 C330,158 270,160 196,170Z')
def tash(hd, L, r):
    """a moustache in six locks, longer on our side"""
    return ''.join(strand([(324 + q * 2, 382 + i * 4), (324 + q * (30 + 4 * i), 370 + i * 9), (324 + q * (62 - 2 * i) * k, 396 + i * 7), (324 + q * (92 - 13 * i) * k, 374 + i * 12)], 35, WHITE, L, 'leaf', 420, hd.tf, 1.2, back=(1000, 60), hairs=.5, r=r) for q, k in ((-1, 1), (1, .76)) for i in (2, 1, 0))
def goggles(hd, shine):
    """shine: how much of his eyes the light hides (0: two huge eyes; 1: two discs of light)"""
    o = ''; GR = 55
    for x, a in ((254, 51), (363, 44)):
        o += f'<ellipse cx="{x}" cy="318" rx="{a}" ry="{GR}" fill="{"#d8ffe8" if shine > .5 else "#8affc8"}" opacity="{.10 + .84 * shine:.2f}"/>'
        if shine > .5: o += f'<ellipse cx="{x}" cy="332" rx="{a * .72:.0f}" ry="{GR * .62:.0f}" fill="#ffffff"/>' + line(f'M{x-a*.8:.0f},292 L{x+a*.1:.0f},270', '#46c890', 5) + line(f'M{x-a*.86:.0f},306 L{x+a*.4:.0f},272', '#46c890', 3)
        else: o += line(f'M{x-a*.66:.0f},298 C{x-a*.44:.0f},280 {x-a*.14:.0f},272 {x+a*.12:.0f},273', '#ffffff', 7) + line(f'M{x+a*.2:.0f},362 C{x+a*.5:.0f},354 {x+a*.7:.0f},340 {x+a*.78:.0f},326', '#a8ffd8', 5)
        o += f'<ellipse cx="{x}" cy="318" rx="{a+3}" ry="{GR+3}" fill="none" stroke="{INKC}" stroke-width="17"/><ellipse cx="{x}" cy="318" rx="{a+3}" ry="{GR+3}" fill="none" stroke="#8a5a24" stroke-width="11"/>' + line(f'M{x-a*.9:.0f},346 C{x-a*.5:.0f},384 {x+a*.5:.0f},384 {x+a*.9:.0f},346', '#ffe49a', 8) + line(f'M{x-a*.6:.0f},266 C{x-a*.2:.0f},256 {x+a*.2:.0f},256 {x+a*.6:.0f},266', '#c8923c', 5)
    return hd.svg(line('M200,312 L186,300', INKC, 17) + line('M200,312 L186,300', '#40707c', 10) + line('M410,312 L418,304', INKC, 14) + line('M306,312 C311,303 314,303 318,312', INKC, 14) + line('M306,312 C311,303 314,303 318,312', '#e0a848', 7) + o)
def brows(hd, L, r, low):
    """two bushy brows over the glasses, down in the middle: that is where the malice is"""
    return ''.join(strand([(308 + q * 8, 276 + low), (308 + q * 34 * k, 262 + low * .6), (308 + q * 72 * k, 236), (308 + q * 106 * k, 226 - low * .4)], 30, WHITE, L, 'leaf', 420, hd.tf, 1.2, back=(1000, 60), hairs=.6, r=r) for q, k in ((-1, 1), (1, .84)))
def behind(hd): return hd.svg(''.join(f'<ellipse cx="{x}" cy="318" rx="{a+4}" ry="58" fill="#2c5a54"/>' for x, a in ((254, 51), (363, 44))))      # the glass stands out from his face: something must be behind it
def shock(hd, L, r, stand=1.0):
    """his hair stands on end: he is part of the circuit. -> behind the face, before it"""
    lock = lambda a, r0, r1, w, k, pal, y=0: strand([(302 + r0 * math.sin(a), 232 - r0 * .80 * math.cos(a) + y), (302 + (r0 + (r1 - r0) * .35) * math.sin(a) + k, 226 - (r0 + (r1 - r0) * .35) * .92 * math.cos(a) + y), (302 + (r0 + (r1 - r0) * .7) * math.sin(a) - k, 222 - (r0 + (r1 - r0) * .7) * math.cos(a) + y), (302 + r1 * math.sin(a), 216 - r1 * math.cos(a) + y)], w, pal, L, 'spike', 420, hd.tf, 1.2, back=(1000, 40), hairs=.7, r=r)
    b = ''.join(lock(math.radians(-128 + i * 16), 66, (176 + 40 * (i % 3) - 14 * (i % 2)) * stand, 56, 15 * (1 if i % 2 else -1), WHITE2) for i in sorted(range(17), key=lambda i: -abs(i - 8)))
    f = ''.join(lock(math.radians(-80 + i * 17.8), 64, (148 + 24 * (i % 2)) * stand, 50, 10 * (1 if i % 2 else -1), WHITE, 22) for i in sorted(range(10), key=lambda i: -abs(i - 4.5)))
    return b, f + ''.join(strand([(x, 256), (x + s * 20, 290), (x + s * 8, 330), (x + s * 44, 372)], 30, WHITE, L, 'taper', 420, hd.tf, 1.2, back=(1000, 40), hairs=.5, r=r) for x, s in ((206, -1), (400, 1)))
def labcoat(x, y, lamp, tones, elbow, wrist):
    """elbow, wrist: of the arm that strikes (x, y, how near). It is one piece with his shoulder (the user: an arm belongs to somebody)"""
    B_ = Solid(); bust(B_, x, y, 1.02, 168, False, 36); B_.group(5)
    B_.bone(A(*flatcam(x - 60, y + 18, 0)), A(*flatcam(x - 142, y + 58, 6)), 34, 60, (0, 0, -1), 1, 0); B_.bone(A(*flatcam(x - 142, y + 58, 6)), A(*flatcam(*elbow)), 60, 62, (0, 0, -1), 1, 34); B_.bone(A(*flatcam(*elbow)), A(*flatcam(*wrist)), 62, 72, (0, 0, -1), 1, 16)
    for q in (1,): B_.bone(A(*flatcam(x + q * 60, y + 10, 0)), A(*flatcam(x + q * 226, y + 84, -10)), 32, 62, (0, 0, -1), 1, 0); B_.bone(A(*flatcam(x + q * 226, y + 84, -10)), A(*flatcam(x + q * 262, y + 320, 0)), 62, 86, (0, 0, -1), 1, 40)
    return body_of(B_, lamp, 1.6, 320, tones, (.14, .40, 1.05), DC, more=lambda b: region(b, f'M{x-400},{y-20} L{x-58},{y-30} L{x-58},{y+30} L{x},{y+120} L{x+58},{y+30} L{x+58},{y-30} L{x+400},{y-20} V760 H{x-400}Z', 1, 5))
def lapels(x, y):
    """the shirt, the tie, two lapels, and what he keeps in his pocket"""
    o = fill(f'M{x-56},{y+22} L{x},{y+236} L{x+56},{y+22} L{x},{y+66}Z', '#7aa8a8') + fill(f'M{x-12},{y+62} H{x+12} L{x+19},{y+88} L{x+9},{y+250} H{x-9} L{x-19},{y+88}Z', '#7a2038', f'stroke="{INKC}" stroke-width="2.4"') + fill(f'M{x-12},{y+62} H{x+2} L{x},{y+250} H{x-9} L{x-19},{y+88}Z', '#d0445a')
    for q in (-1, 1):
        g = lambda pts: B([(x + q * a, y + b) for a, b in pts], True); w = g([(50, -26), (74, 6), (92, 40), (100, 72), (76, 140), (40, 200), (4, 262), (10, 190), (22, 120), (40, 60), (54, 20), (54, 0), (50, -26)]); o += line(w, INKC, 5) + fill(w, '#e8fff6' if q < 0 else '#a8d4cc') + line(B([(x + q * a, y + b) for a, b in [(100, 72), (76, 140), (40, 200), (4, 262)]]), '#3a6c70', 3)
    for i, c in enumerate(('#58ffb0', '#ffb050', '#7ac8ff')): X = x + 128 + i * 20; o += f'<rect x="{X-7}" y="{y+92}" width="14" height="50" rx="6" fill="{c}" stroke="{INKC}" stroke-width="3"/><rect x="{X-8}" y="{y+82}" width="16" height="12" fill="{INKC}"/>'
    return o + fill(f'M{x+108},{y+126} H{x+190} L{x+186},{y+190} H{x+112}Z', '#8cc4bc', f'stroke="{INKC}" stroke-width="3"')
def button(x, y, down, r):
    """a big red button on his desk, seen a little from above. down: 0 it waits, 1 it is pushed in and its light gets out all round"""
    RX, RY, up = 138, 44, 62 * (1 - .74 * down); o = fill(f'M0,{y+34} C{x-220},{y+4} {x+220},{y+4} 960,{y+34} V760 H0Z', '#0e2a30') + line(f'M0,{y+34} C{x-220},{y+4} {x+220},{y+4} 960,{y+34}', '#3f8c80', 5)
    ring = lambda k, c, dy=0, w=0: f'<ellipse cx="{x}" cy="{y+dy}" rx="{RX*k:.1f}" ry="{RY*k:.1f}" fill="{c}"' + (f' stroke="{INKC}" stroke-width="{w}"' if w else '') + '/>'
    o += ring(1.62, INKC, 26) + ring(1.60, '#c8901c', 18, 4); q = lambda a, k: (x + RX * k * math.cos(a), y + 18 + RY * k * math.sin(a))
    o += ''.join(fill('M' + ' L'.join('%.1f,%.1f' % q(a, k) for a, k in ((t, 1.58), (t + .16, 1.58), (t + .30, 1.22), (t + .14, 1.22))) + 'Z', '#141018') for t in [i * math.pi / 10 for i in range(20)])
    o += ring(1.24, '#5a6c74', 12, 5) + ring(1.18, '#a8c0c0', 7) + ring(1.10, '#ff5a30' if down else '#30151c', 5, 3)
    if down: o += ring(1.04, '#ffe0a0', 4)
    o += f'<path d="M{x-RX},{y} C{x-RX},{y-up*1.45} {x+RX},{y-up*1.45} {x+RX},{y} C{x+RX},{y+RY*1.3} {x-RX},{y+RY*1.3} {x-RX},{y}Z" fill="#d81828" stroke="{INKC}" stroke-width="5"/>'
    o += fill(f'M{x-RX+4},{y+4} C{x-RX*.7},{y+RY*1.1} {x+RX*.7},{y+RY*1.1} {x+RX-4},{y+4} C{x+RX*.6},{y+RY*.62} {x-RX*.6},{y+RY*.62} {x-RX+4},{y+4}Z', '#84102a')
    return o + fill(f'M{x-RX*.72},{y-up*.42} C{x-RX*.5},{y-up*.95} {x-RX*.1},{y-up*1.02} {x+RX*.16},{y-up*1.0} C{x-RX*.1},{y-up*.86} {x-RX*.42},{y-up*.66} {x-RX*.72},{y-up*.42}Z', '#ffb098')
# what the button lights is red, and what it does not light is as green as his room
RED = dict(skin=('#10262e', '#8a3a40', '#f4b080', '#fff4d0'), coat=('#1c3a48', '#7c8c9c', '#eef0ea', '#ffffff'), nails=('#5a3038', '#c87a60', '#ffe0b0', '#ffffff')); RT = {1: RED['skin'], 2: RED['nails'], 5: RED['coat'], 6: RED['coat']}
RL = (dict(DM['looks'][0]), dict(DM['looks'][1], skin='#a04c48', sk2='#84383e', sk3='#642c38', blush='#a04c48', white='#ffd8b8', brow='#2c1a24'), dict(DM['looks'][2], skin='#ffcc98', sk2='#f0a478', sk3='#c46c58', blush='#ffcc98', brow='#8a4a40', lip='#c03c38'))
def one(S, f, th, M, at, el, F_, C, name, **k):
    """his right hand and its cuff. -> where the arm of the coat must end, in the picture"""
    n = len(S.g); u = unit((EYE @ M).T @ (el - at)); h = hand(S, f, th, arm=u * 24, **k); w = place(S, n, M, at); cuff(S, w(u * 26), w(u * 90) - w(u * 26), 41, 34); side(name, w, h, F_, C, False); return w, h, seen(w(u * 62), F_)
FIST = [(2, 80, 98, 52), (0, 82, 98, 52), (-2, 82, 98, 52), (-5, 80, 96, 50)]; FOLDED = thumb_on((3, 80, 60), (0, .15, -1), 1.06)      # a whole fist, the thumb over the fingers
def mad_a():
    """his fist goes up, over a big red button. He has waited for this"""
    r = random.Random(31); F_, C = 760, (480, 344); S = Solid(); hx, hy, bx, by = 566, 236, 330, 606
    M = frame(A(.20, .60, .77), A(.86, -.38, .10)); w, h, end = one(S, FIST, FOLDED, M, spot(160, 262, 430, F_), spot(150, 640, 470, F_), F_, C, 'mad a', slim=1.04, long=1.06, nail=1.0)
    lamps = [spot(bx, by - 40, 330, F_), spot(420, 60, 240, F_)]; d = render(S, lamps, F_, C); v = glow(d, S, lamps, power=[2.1, .8], reach=[250, 260], wrap=.12, sew=.12, thread=.5, amb=.06); front = shade(d, S, v, RT, (.13, .42, 1.05), rim=(-.6, .6, .4), rimc=DC, away=(0, .9), ink=(1.6, 2.0))
    hd = Head(MODEL, dict(E['grin'], open=.62, blush=0, mw=1.7, curl=1.7, mo=11), hx, hy, 1.02, 6, False, .0009); L2 = (bx, by - 40); rel = blur(hd.relief((bx + 60, by - 60, 280), power=2.6, reach=340, sew=0, wrap=.14), 3 * K); X, Y = 566, 458; bh, bf = shock(hd, L2, r, .94)
    P_ = Page(); P_.draw(bh + behind(hd)).put(labcoat(X, Y, flatcam(bx, by - 80, 300), RT, (146, 556, 30), (*end, 60))).draw(lapels(X, Y)).face(hd, RL, rel).over_face(hd, bf + tash(hd, L2, r) + goggles(hd, 1) + brows(hd, L2, r, 6)); finish(P_, front, [(w, h)], d, F_, C, '#7a3c40'); P_.draw(button(bx, by, 0, r)); return P_.finish(), (bx, by - 40)
def mad_b():
    """down it comes, with joy"""
    r = random.Random(37); F_, C = 760, (480, 344); S = Solid(); hx, hy, bx, by = 556, 262, 330, 606
    z_ = A(.72, -.05, -.62); y_ = A(.58, -.30, .75); M = frame(y_, z_); w, h, end = one(S, FIST, FOLDED, M, spot(226, 508, 440, F_), spot(196, 250, 520, F_), F_, C, 'mad b', slim=1.06, long=1.06, nail=1.0)
    lamps = [spot(bx, by + 10, 330, F_), spot(bx + 160, by - 60, 400, F_), spot(420, 60, 260, F_)]; d = render(S, lamps, F_, C); v = glow(d, S, lamps, power=[2.0, 1.2, .8], reach=[170, 200, 330], wrap=.12, sew=.12, thread=.5, amb=.06); front = shade(d, S, v, RT, (.13, .40, 1.0), rim=(-.6, .6, .4), rimc=DC, away=(0, .9), ink=(1.6, 2.0))
    hd = Head(MODEL, dict(E['laugh'], open=.9, iris=.6, blush=0, mw=2.35, mo=24, curl=2.0), hx, hy, 1.10, 9, False, .0009); L2 = (bx, by - 20); rel = blur(hd.relief((bx + 70, by - 40, 300), power=3.0, reach=350, sew=0, wrap=.14), 2 * K); X, Y = 552, 492; bh, bf = shock(hd, L2, r, 1.04)
    jolt = ''.join(line(f'M{bx + math.cos(a) * 250:.0f},{by + 14 + math.sin(a) * 96:.0f} L{bx + math.cos(a) * q:.0f},{by + 14 + math.sin(a) * q * .40:.0f}', c, k) for a, q in [(math.radians(t), 300 + 46 * (i % 2)) for i, t in enumerate((-172, -156, 170, 8))] for c, k in ((INKC, 13), ('#ffd070', 7)))
    P_ = Page(); P_.draw(bh + behind(hd)).put(labcoat(X, Y, flatcam(bx, by - 60, 320), RT, (196, 316, 20), (*end, 60))).draw(lapels(X, Y)).face(hd, RL, rel).over_face(hd, bf + tash(hd, L2, r) + goggles(hd, 0) + brows(hd, L2, r, 10)).draw(button(bx, by, 1, r) + jolt); finish(P_, front, [(w, h)], d, F_, C, '#7a3c40'); return P_.finish(), (bx, by)
def finish(P_, front, hs, d, F_, C, ink_): return P_.draw(''.join(creases(h['marks'], w, d, F_, C, ink_, .8) for w, h in hs), lambda l: etch(front, l, (.62, .48, .50)))
if __name__ == '__main__':
    for n in sys.argv[1:]: t = time.time(); im, L = globals()[n](); f = f'{n}.png'; s = save(im, f, 40); big(s, f'see_{n}.png', (20, 90, 70)); print(f, os.path.getsize(f) // 1024, 'KB, power at', (round(L[0]), round(L[1])), f'{time.time()-t:.0f}s')
