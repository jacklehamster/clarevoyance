#!/usr/bin/env python3
"""faces.py - embroiders the close-ups of Clarevoyance: Solstice (make faces).

Every face is made of curves, written here. Hair, beards and fur are ribbons of
silk: rib() lays one thread after the other along a curve, each with its own
light. Behind each head hangs a medallion couched in gold. Faces are drawn in
three-quarter view looking right; the people Clare talks to are mirrored, so
that they look at her. An expression only moves lids, irises, brows and mouth.

For each character the sheet art/solstice/face_<name>.png holds one bust and,
beside it, one small patch per expression and state (mouth closed, mouth open,
eyes shut): the game lays the patch over the bust. What a patch does not change
is left empty. Names and sizes go to src/solstice/face_index.h.

The game keeps the portraits alive (FS_BUST in src/stage/shaders.h). For that two
more pictures: face_<name>_b.png, the medallion alone, which turns behind the
head; and face_<name>_h.png, two small maps of the hair (hairmap()).

Needs Python with Pillow and numpy, and Google Chrome (it turns the SVG into pixels).
  relief.py [name ...]       paint, lit (default: all): this is what `make faces` runs. This file only draws
  faces.py --look OUT name [state]   a contact sheet of one character, to look at
"""
import math, os, random, re, shutil, subprocess, sys, tempfile, time
import numpy as np
from PIL import Image, ImageChops

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CHROME = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
W, H = 600, 680                      # one bust, in pixels
BACK, MAP = (300, 340), (150, 170)   # the medallion (it is out of focus, behind) and the map of the hair
LAYER = ['bust']                     # which of the three pictures is being drawn
RIGHT = ('clare', 'gown', 'cla1', 'cla2', 'cla3')            # who looks to the right; the others are mirrored
VX, VY, ZOOM = 60, 88, 1.25          # what of the 600 x 690 drawing is in the picture, and how much larger
PX, PW, PH = 168, 264, 262           # the part of it that moves, in pixels
FACE_TOP = 234                       # where that part starts, in the drawing
HEAD = dict(captain=-20, wick=-36, mercer=-78, man=-46, mad=-34, spirolo=-28, hiri=-24, desiris=-22, seam=-36, king=-20, dollr=-14, dollb=-14, slyr=-14, slyb=-14)   # who needs head room, for a crown or a top-knot
def top(name): return round((FACE_TOP - VY - HEAD.get(name, 0)) * ZOOM)
INK, GOLD, NIGHT = '#120820', '#e2b04e', '#1c1740'

# ------------------------------------------------------------------ colours and curves
def rgb(h): return tuple(int(h[i:i + 2], 16) for i in (1, 3, 5))
def mix(a, b, t): return '#%02x%02x%02x' % tuple(round(x + (y - x) * max(0, min(1, t))) for x, y in zip(rgb(a), rgb(b)))
def bez(p, n=22):
    """points along a poly-bezier given as [p0, c, c, p1, c, c, p2 ...]"""
    o = []
    for s in range(0, len(p) - 1, 3):
        a, b, c, d = p[s:s + 4]
        for i in range(n + 1):
            if s and not i: continue
            t = i / n; u = 1 - t; o.append(tuple(u*u*u*a[k] + 3*u*u*t*b[k] + 3*u*t*t*c[k] + t*t*t*d[k] for k in (0, 1)))
    return o
def P(q, close=True): return 'M' + ' L'.join('%.1f,%.1f' % p for p in q) + ('Z' if close else '')
def B(p, close=False): return 'M%.1f,%.1f' % p[0] + ''.join(' C' + ' '.join('%.1f,%.1f' % x for x in p[i:i + 3]) for i in range(1, len(p), 3)) + ('Z' if close else '')
def fill(d, c, x=''): return f'<path d="{d}" fill="{c}" {x}/>'
def line(d, c, w, x=''): return f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w:.2f}" stroke-linecap="round" stroke-linejoin="round" {x}/>'
def ell(x, y, a, b, c, e=''): return f'<ellipse cx="{x:.1f}" cy="{y:.1f}" rx="{a:.1f}" ry="{b:.1f}" fill="{c}" {e}/>'
def turn(a, x, y, s): return f'<g transform="rotate({a} {x} {y})">{s}</g>'
def soft(k): return f'filter="url(#b{k})"'
def across(q, hw):
    """each point with the vector to the ribbon's edge"""
    n = len(q) - 1; N = []
    for i, (x, y) in enumerate(q):
        a, b = q[max(0, i - 1)], q[min(n, i + 1)]; dx, dy = b[0] - a[0], b[1] - a[1]; m = math.hypot(dx, dy) or 1; h = hw(i / n); N.append((x, y, dy / m * h, -dx / m * h))
    return N
def outline(N): return P([(x + a, y + b) for x, y, a, b in N] + [(x - a, y - b) for x, y, a, b in N][::-1])
def brush(p, w, c, lean=.5, thin=.1, x=''):
    """a stroke thin at both ends, w thick where lean says"""
    return fill(outline(across(bez(p), lambda t: w / 2 * (thin + (1 - thin) * math.sin((t / lean if t < lean else (1 - t) / (1 - lean)) * math.pi / 2)))), c, x)
def lerp(A, C, t): return [tuple(a + (b - a) * t for a, b in zip(p, q)) for p, q in zip(A, C)]
IDS = [0]
def new(): IDS[0] += 1; return 'u%dx' % IDS[0]
GRADS = {}
def grad(attrs, stops):
    """a gradient, written once however many times it is used"""
    body = f'{attrs}>' + ''.join(f'<stop offset="{a:.2f}" stop-color="{c}"/>' for a, c in stops); k = GRADS.setdefault(body, f'g{len(GRADS)}'); return f'url(#{k})'

# ------------------------------------------------------------------ silk
MODERN = ['gown', 'wheel', 'wheelg']               # those of the other world; the people of its streets are added by folk.py
REAL = [0]                                # 1: somebody of the other world (chapter 8). Skin, hair and cotton: no thread, no ink line, no medallion
def strands_(p, w, pal, rnd, kind):
    """a lock of real hair: many fine lines that part and cross a little, over a soft body"""
    q = bez(p); N = across(q, lambda t: w / 2 * SHAPE[kind](t)); dk, md, lt, hi = pal; o = fill(outline(across(q, lambda t: w * .56 * SHAPE[kind](t))), dk, 'opacity=".55" ' + soft(3)) + fill(outline(N), mix(dk, md, .55), 'opacity=".95"'); n = int(w * 1.9)
    (x0, y0), (x1, y1) = q[0], q[-1]; u = [grad(f'gradientUnits="userSpaceOnUse" x1="{x0:.0f}" y1="{y0:.0f}" x2="{x1:.0f}" y2="{y1:.0f}"', [(0, mix(dk, md, .2 + j)), (.14, mix(md, lt, .1 + j)), (.27, mix(lt, hi, .30 + j)), (.40, mix(md, lt, .15 + j)), (.68, mix(dk, md, .6 + j)), (1, mix(dk, md, .35 + j))]) for j in (-.2, 0, .15, .3)]
    for i in range(n):
        t = rnd.uniform(-1.12, 1.12); d = rnd.uniform(-.22, .22); a = rnd.choice((0, 0, 1, 3)); b = len(N) - rnd.choice((0, 0, 1, 3, 5)); o += line(P([(x + dx * (t + d * k / len(N)), y + dy * (t + d * k / len(N))) for k, (x, y, dx, dy) in enumerate(N[a:b])], False), rnd.choice(u), rnd.uniform(.45, 1.15), f'opacity="{rnd.uniform(.45, .95):.2f}"')
    return o
SHAPE = dict(taper=lambda t: min(1, .55 + t * 4) * (1 - t ** 2.6) ** .8, leaf=lambda t: math.sin(math.pi * min(1, max(0, t))) ** .75, band=lambda t: 1, spike=lambda t: min(1, .55 + t * 4) * (1 - t) ** .62)
def hang(N):
    """the same ribbon in the map of the hair: how free it is, and which way it runs"""
    n = len(N) - 1; free = min(1, sum(math.hypot(N[i+1][0] - N[i][0], N[i+1][1] - N[i][1]) for i in range(n)) / 430); o = ''
    for i in range(0, n, 3):
        j = min(n, i + 3); a, b = N[i], N[j]; dx, dy = b[0] - a[0], b[1] - a[1]; m = math.hypot(dx, dy) or 1; c = '#%02x%02x%02x' % (round(40 + 215 * free * (i / n) ** 1.2), round(127 + 127 * dx / m), round(127 + 127 * dy / m))
        k = N[i:j + 1]; o += f'<path d="{outline(k)}" style="fill:{c};stroke:{c};stroke-width:1.5"/>'
    return o
def rib(p, w, pal, rnd, kind='taper'):
    """a ribbon of threads along p; pal goes from the dark of the hair to its light"""
    q = bez(p); N = across(q, lambda t: w / 2 * SHAPE[kind](t))
    if LAYER[0] == 'map': return hang(N)
    if REAL[0]: return strands_(p, w, pal, rnd, kind)
    dk, md, lt, hi = pal; (x0, y0), (x1, y1) = q[0], q[-1]; u = []
    for v in range(5):
        h, j = .30 + .05 * v, (v - 2) * .10; stops = [(0, mix(dk, md, .35 + j)), (h - .17, mix(md, lt, .15 + j)), (h, mix(lt, hi, .55 + j * 2)), (h + .15, mix(md, lt, .35 + j)), (.72, mix(dk, md, .75 + j)), (1, mix(dk, md, .25 + j))]
        u.append(grad(f'gradientUnits="userSpaceOnUse" x1="{x0:.0f}" y1="{y0:.0f}" x2="{x1:.0f}" y2="{y1:.0f}"', stops))
    body = outline(N); o = line(body, mix(dk, INK, .45), 2.6, 'opacity=".55"') + fill(body, dk); n = max(3, int(w * .95))
    for i in range(n):
        t = (i + .5) / n * 2 - 1 + rnd.uniform(-.5, .5) / n; v = rnd.randrange(5) if abs(t) < .75 else rnd.choice((0, 0, 1)); a, b = rnd.choice((0, 0, 0, 1, 2)), len(N) - rnd.choice((0, 0, 0, 1, 2))
        o += line(P([(x + dx * t, y + dy * t) for x, y, dx, dy in N[a:b]], False), u[v], rnd.uniform(1.0, 1.6))
    return o
def fan(A, C, n, w, pal, rnd, kind='taper'): return ''.join(rib(lerp(A, C, i / max(1, n - 1)), w * rnd.uniform(.88, 1.12), pal, rnd, kind) for i in range(n))
def cloth(d, c, c2=None, shade='', lw=2.4):
    """a piece of satin, lit from the left"""
    c2 = c2 or mix(c, INK, .4)
    if REAL[0]: return fill(d, grad('x1="0" y1="0" x2="1" y2=".7"', [(0, mix(c, '#ffffff', .06)), (.45, c), (1, mix(c, c2, .75))])) + (fill(shade, c2, 'opacity=".38" ' + soft(14)) if shade else '')
    g = grad('x1="0" y1="0" x2="1" y2=".7"', [(0, mix(c, '#ffffff', .12)), (.5, c), (1, c2)])
    return fill(d, g) + (fill(shade, c2, 'opacity=".55"') if shade else '') + fill(d, 'url(#satin)', 'opacity=".5"') + line(d, mix(c2, INK, .6), lw)
def braid(d, w=7, c='#e8b04a'): return line(d, mix(c, INK, .6), w + 3) + line(d, c, w) + line(d, mix(c, '#ffffff', .7), w * .3, 'stroke-dasharray="3 6"')
def gem(x, y, a, b, c): return ell(x, y, a + 5, b + 5, '#5e3a12') + ell(x, y, a + 3, b + 3, '#f0c060') + ell(x, y, a, b, c) + ell(x - a * .35, y - b * .4, a * .35, b * .32, '#ffffff', 'opacity=".85"')
def behind(o): return f'<g class="med">{o}</g>'
def medallion(mark, n, ground=NIGHT, thread=GOLD, rings=(204, 193, 150)):
    """the disc behind the head: gold couched on night cloth, and n times the sign of who it is"""
    if REAL[0]: return behind('')
    o = ell(300, 296, 204, 204, ground) + fill('M300,92 a204,204 0 1,0 .1,0Z', 'url(#satin)', 'opacity=".35"')
    for r in rings:
        w = 5 if r > 200 else 1.6; c = f'<circle cx="300" cy="296" r="{r}" fill="none" '; o += c + f'stroke="{mix(thread, INK, .6)}" stroke-width="{w+2}"/>' + c + f'stroke="{thread}" stroke-width="{w}"/>' + c + f'stroke="{mix(thread, "#ffffff", .7)}" stroke-width="{w*.4:.1f}" stroke-dasharray="4 5"/>'
    return behind(o + ''.join(turn(i * 360 / n, 300, 296, mark(i)) for i in range(n)))
DEFS = '<defs>' + ''.join(f'<filter id="b{k}" x="-60%" y="-60%" width="220%" height="220%"><feGaussianBlur stdDeviation="{k*.8}"/></filter>' for k in (3, 5, 9, 14)) + '<pattern id="satin" width="60" height="3" patternUnits="userSpaceOnUse" patternTransform="rotate(-24)"><path d="M0,.7 H60" stroke="#fff" stroke-width=".8" opacity=".35"/><path d="M0,2.2 H60" stroke="#000" stroke-width=".7" opacity=".28"/></pattern><filter id="rim" x="-5%" y="-5%" width="110%" height="110%"><feMorphology in="SourceAlpha" operator="dilate" radius="2" result="a"/><feFlood flood-color="' + INK + '"/><feComposite in2="a" operator="in" result="ink"/><feMerge><feMergeNode in="ink"/><feMergeNode in="SourceGraphic"/></feMerge></filter></defs>'

# ------------------------------------------------------------------ a face that can feel
# open: the upper lid (.82 at rest, 0 shut; only fear and surprise go past 1); low: the lower lid pushes up; lid: which end of the upper lid hangs, inner (-,
# anger) or outer (+, grief); asym: the far eye narrower; tilt: outer corner up; inner/outer: height of the brow's ends;
# arch; drop: brows pressed down; iris size; gx, gy: gaze; mouth: kind, width, curl (corners up +), mo open height, skew; extras.
CALM = dict(open=.82, low=.06, lid=0, asym=0, tilt=0, inner=0, outer=0, arch=1, drop=0, iris=1, gx=0, gy=0, mouth='line', mw=1, curl=.22, mo=0, skew=0, blush=0, tear=0, sweat=0, dark=0, crease=0)
def ex(**k): d = dict(CALM); d.update(k); return d
E = dict(
    calm=ex(),
    free=dict(ex(open=.80, low=.30, inner=8, outer=1, arch=1., gy=.12, mw=.95, curl=.30), free=1),
    smile=ex(open=.80, low=.44, inner=5, outer=3, arch=1.3, mw=1.16, curl=1.05, blush=.8),
    worried=ex(open=.94, lid=.14, inner=11, outer=-7, arch=.5, gx=.5, gy=.15, iris=.95, mw=.80, curl=-.55, crease=.5),
    sad=ex(open=.70, low=.12, lid=.24, tilt=-.6, inner=13, outer=-8, arch=.5, gy=.9, mw=.82, curl=-.75, crease=.3),
    tears=ex(open=.78, low=.36, lid=.22, tilt=-.5, inner=15, outer=-8, arch=.5, gy=.3, mw=.95, curl=-.8, tear=1, blush=.9, crease=.5, mouth='wavy'),
    surprised=ex(open=1.26, inner=11, outer=11, arch=1.6, iris=.86, mouth='o', mw=.7, mo=12),
    angry=ex(open=.84, low=.34, lid=-.30, tilt=.5, inner=-13, outer=8, arch=.5, drop=5, iris=.92, mouth='grit', mw=1.1, mo=8, crease=1),
    determined=ex(open=.80, low=.22, lid=-.20, tilt=.3, inner=-9, outer=5, arch=.8, drop=4, mw=.95, curl=-.12, crease=.3),
    tired=ex(open=.55, low=.08, lid=.12, tilt=-.3, inner=5, outer=-5, arch=.5, gy=.7, mw=.8, curl=-.3, dark=.5),
    doubt=ex(open=.76, low=.22, asym=.28, inner=-3, outer=4, arch=1.1, skew=1, gx=.7, mw=.85, curl=-.05),
    shy=ex(open=.58, low=.26, lid=.06, inner=8, outer=-1, arch=.9, gx=-.95, gy=.55, mw=.64, curl=.12, skew=.5, blush=2.4),      # she has remembered something, and will not say what
    shut=ex(open=0, inner=2, arch=.9, mw=.85, curl=.2),
    cold=ex(open=.68, low=.10, lid=-.08, tilt=.2, inner=-3, outer=3, arch=.8, mw=.9, curl=-.05),
    smirk=ex(open=.78, low=.30, lid=-.10, asym=.2, tilt=.3, inner=-4, outer=6, arch=1.2, gx=.2, mw=1.15, curl=.8, skew=1),
    smug=ex(open=0, inner=4, outer=4, arch=1.4, mw=1.3, curl=1),
    grin=ex(open=.84, low=.45, tilt=.2, inner=0, outer=8, arch=1.4, mouth='teeth', mw=1.5, curl=1.1, mo=9),
    fear=ex(open=1.26, lid=.10, inner=14, outer=-6, arch=.6, iris=.68, gx=.4, mouth='wavy', mw=1.1, curl=-.8, sweat=1, crease=.6),
    pain=ex(open=.45, low=.45, lid=-.2, inner=-7, outer=-2, arch=.4, drop=5, mouth='grit', mw=1.05, mo=7, sweat=1, crease=1),
    mad=ex(open=1.16, low=.22, lid=-.16, tilt=.4, inner=-9, outer=11, arch=1.3, iris=.62, mouth='teeth', mw=1.75, curl=1.15, mo=12),
    laugh=ex(open=.86, low=.70, lid=-.30, tilt=.6, inner=-13, outer=15, arch=1.5, iris=.60, gy=.35, mouth='laugh', mw=3.5, curl=2.3, mo=27, crease=1),      # the twins, when somebody runs for her life
    sly=dict(ex(open=.62, low=.95, lid=-.34, tilt=.7, inner=-9, outer=17, arch=1.5, iris=.72, gx=.55, gy=.35, mw=1.3, curl=1.2, blush=1.5), joy=1),      # the twins again, behind their hand (sly.py)
    still=ex(open=1.06, mw=.62, curl=.1), fast=ex(open=1.24, iris=.70, lid=-.12, inner=-6, outer=6, mw=.62, curl=-.1),
)
FACE = [(212, 250), (206, 300), (210, 340), (224, 364), (240, 392), (276, 420), (302, 431), (313, 435), (326, 434), (335, 427), (357, 411), (379, 386), (387, 352), (392, 334), (390, 322), (387, 308), (386, 292), (394, 276), (392, 250), (390, 180), (350, 140), (300, 140), (240, 140), (216, 190), (212, 250)]
def skull(jaw=0, down=0, tip=0):
    """the common head, with a wider jaw, a longer chin, a broader tip"""
    dx = {3: -.7, 4: -1, 5: -.7, 10: .4, 11: .6, 12: .3}; tp = {5: -.5, 6: -1, 7: -.7, 8: .5, 9: 1, 10: .5}
    return [(x + jaw * dx.get(i, 0) + tip * tp.get(i, 0), y + down * (1 if y > 410 else .55 if y > 360 and i < 13 else 0)) for i, (x, y) in enumerate(FACE)]
WOMAN = dict(face=FACE, ey=322, nx=264, fx=355, ew=31, eh=25, ir=18, slant=2, lw=7.5, wing=.34, bu=15, bw=6, mx=319, my=397, mw=17, lipo=.62, white='#fffaf5')
MAN = dict(WOMAN, face=skull(7, 8, 7), ew=28, eh=17, ir=14, lw=5, wing=0, bu=14, bw=9, my=403, mw=20, lipo=.35, man=1)
UNDER = 'M196,150 H404 V276 C380,296 360,286 342,296 C322,280 304,306 284,296 C262,316 240,304 224,330 L196,350Z'   # what the fringe throws on the brow
NEAR = [(210, 250), (200, 320), (222, 374), (300, 438)]                                                             # the cheek that turns away from the light

def eye_(m, far, e):
    """an eye of the other world: smaller, wetter, and it has a lid"""
    s = 1 if far else -1; cx = m['fx'] if far else m['nx']; y = m['ey'] - 2 * far; w = m['ew'] * (.84 if far else 1); h = m['eh']; X = lambda u: cx + s * u * w; dark = m['lash']; s3 = m['sk3']; sl = m['slant'] + e['tilt'] * 3
    up = h * (.16 + .84 * min(1.12, e['open'])) * (1 - far * e['asym'] * .7) if e['open'] > .06 else 0; ui, uo = up * (1 + e['lid'] * .6), up * (1 - e['lid'] * .6); lo = h * (.46 - .22 * e['low']); yi, yo = y + 2.5 + sl * .4, y - .5 - sl * .5
    o = fill(P(bez([(X(-1.15), yi - 1), (X(-.7), yi - h * 1.75), (X(.5), yo - h * 1.85), (X(1.3), yo - 1)]) + bez([(X(1.3), yo + 2), (X(.5), yo + h * 1.05), (X(-.6), yi + h * 1.0), (X(-1.15), yi + 2)])), s3, 'opacity=".30" ' + soft(5))
    if e['open'] < .06:
        c = [(X(-1), yi + 1), (X(-.5), yi + h * .50), (X(.45), yo + h * .54), (X(1.04), yo + 1)]; return o + brush(c, 3.0, dark, .6, .3) + brush([(X(-.8), yi - h * .5), (X(-.3), yi - h * .72), (X(.4), yo - h * .72), (X(1.0), yo - h * .3)], 1.4, s3, .5, .1, 'opacity=".7"') + ''.join(line(f'M{X(k):.1f},{yo+h*(.44-.30*k*k):.1f} l{s*1.6:.1f},{3.4+k:.1f}', dark, .8) for k in (-.2, .05, .3, .5, .7, .86, .97))
    fold = m.get('fold', 0)      # the lid comes down over the inner corner, and its crease is close to the lashes, or not seen at all
    U = [(X(-1), yi), (X(-.62), yi - ui * 1.15), (X(.30), yo - uo * 1.38), (X(1), yo)] if not fold else [(X(-1.02), yi + 2.6), (X(-.66), yi - ui * .72), (X(.18), yo - uo * 1.30), (X(1), yo - .6)]; D = [(X(1), yo), (X(.60), yo + lo * 1.18), (X(-.45), yi + lo * .95), (X(-1), yi)] if not fold else [(X(1), yo - .6), (X(.62), yo + lo * 1.02), (X(-.45), yi + lo * 1.0), (X(-1.02), yi + 2.6)]; T = bez(U); q = P(T + bez(D)); u = new(); I = m['iris']
    rad = m['ir'] * (.92 if far else 1) * (.94 + .06 * e['iris']); ix = cx + .5 + e['gx'] * 5 - far; iy = y - h * .18 + e['gy'] * 3.5
    o += f'<clipPath id="{u}"><path d="{q}"/></clipPath>' + fill(q, '#ece4de') + f'<g clip-path="url(#{u})">' + ell(X(-.9), yi, 5, 5, '#d8968a', f'opacity="{.7 - .5 * fold}" ' + soft(3)) + ell(X(1), yo, 7, 9, '#a8988e', 'opacity=".6" ' + soft(3)) + ell(ix, iy, rad + .9, rad + .9, I[0]) + ell(ix, iy, rad, rad, grad('x1="0" y1="0" x2="0" y2="1"', [(0, I[0]), (.5, I[1]), (1, I[2])]))
    o += ''.join(line(f'M{ix+rad*.42*math.cos(t):.1f},{iy+rad*.42*math.sin(t):.1f} L{ix+rad*.93*math.cos(t):.1f},{iy+rad*.93*math.sin(t):.1f}', I[2] if i % 3 else I[0], .5, 'opacity=".55"') for i, t in enumerate([k * math.pi / 17 for k in range(34)])) + ell(ix, iy, rad * .40, rad * .40, '#0c0a0c') + fill(P(T + [(x, v + h * .30) for x, v in T][::-1]), '#3a2824', 'opacity=".45" ' + soft(3)) + (ell(ix, yi + lo * .7, w, h * .16, '#ffffff', 'opacity=".8"') if e['tear'] else '') + '</g>'
    o += ell(ix - rad * .34, iy - rad * .38, rad * .20, rad * .17, '#fff', 'opacity=".95"') + ell(ix + rad * .40, iy + rad * .42, rad * .12, rad * .10, '#fff', 'opacity=".5"')
    o += brush([(x, v) for x, v in U], 3.4 + .5 * fold, dark, .68 - .1 * fold, .22 + .2 * fold) + (brush([(X(-.85), yi - ui * .8 - 3), (X(-.4), yi - ui * 1.12 - 4.5), (X(.4), yo - uo * 1.18 - 5), (X(1.1), yo - uo * .3 - 4)], 1.5, mix(s3, dark, .35), .5, .1, 'opacity=".75"') if not fold else brush([(X(-1.10), yi + 3.4), (X(-.80), yi - ui * .62 - 1), (X(.1), yo - uo * 1.18 - 3.4), (X(1.06), yo - uo * .35 - 3)], 1.2, mix(s3, dark, .2), .35, .1, f'opacity="{.62 - .4 * m.get("mono", 0):.2f}"')) + brush([(X(1), yo), (X(.60), yo + lo * .92), (X(-.40), yi + lo * .76), (X(-.95), yi)], 1.1, mix(dark, s3, .6), .3, .1, 'opacity=".7"')
    n = len(T) - 1; o += ''.join(line(f'M{T[i][0]:.1f},{T[i][1]:.1f} q{s*(k-.35)*2.4:.1f},{-2.6-k*1.6:.1f} {s*(k-.15)*5.2:.1f},{-4.2-k*2.6:.1f}', dark, .8, 'opacity=".85"') for i in range(4, n, 1) for k in [i / n])
    if e['tear']: tx, ty = X(.15), y + lo; o += line(f'M{tx},{ty} C{tx-3},{ty+16} {tx-5},{ty+34} {tx-3},{ty+52}', '#ffffff', 2.2, 'opacity=".55"')
    return o
def eye(m, far, e):
    if REAL[0]: return eye_(m, far, e)
    s = 1 if far else -1; cx = m['fx'] if far else m['nx']; y = m['ey'] - 2 * far; w = m['ew'] * (.80 if far else 1); h = m['eh']; X = lambda u: cx + s * u * w; sl = m['slant'] + e['tilt'] * 7; dark = m['lash']
    up = h * e['open'] * (1 - far * e['asym']); ui, uo = up * (1 + e['lid']), up * (1 - e['lid']); lo = h * (.70 - .62 * e['low']); yi, yo = y + 5 + sl * .5, y - 1 - sl * .5
    if e['open'] < .06:                                 # shut: a curve that rests, with its lashes
        c = [(X(-1), yi + h * .10), (X(-.5), yi + h * .52), (X(.45), yo + h * .60), (X(1.06), yo + h * .08)]
        if e.get('joy'): c = [(X(-1.02), yi + h * .46), (X(-.52), yi - h * .16), (X(.42), yo - h * .30), (X(1.10), yo + h * .26)]; return brush(c, m['lw'] * .95, dark, .62, .25) + brush([(X(-.72), yi + h * .52), (X(-.2), yi + h * .30), (X(.4), yo + h * .30), (X(.86), yo + h * .46)], 2, m['sk3'], .5, .1, 'opacity=".6"') + ''.join(brush([(X(k), yo + h * (.02 + (k - .7) * .5)), (X(k + .10), yo - h * .02), (X(k + .20), yo - h * .10), (X(k + .30), yo - h * .22)], 3, dark, .1) for k in (.72, .98))      # shut with laughter
        o = brush(c, m['lw'] * .8, dark, .62, .25) + brush([(X(-.7), yi - h * .42), (X(-.25), yi - h * .66), (X(.4), yo - h * .62), (X(.95), yo - h * .28)], 2, m['sk3'], .5, .1, 'opacity=".7"')
        return o + (''.join(brush([(X(k), yo + h * (.50 - k * .30)), (X(k + .07), yo + h * (.56 - k * .30)), (X(k + .14), yo + h * (.62 - k * .32)), (X(k + .24), yo + h * (.62 - k * .34))], 3, dark, .1) for k in (.5, .78, 1.0)) if m['wing'] else '')
    U = [(X(-1), yi), (X(-.72), yi - ui * 1.18), (X(.28), yo - uo * 1.42), (X(1), yo)]; D = [(X(1), yo), (X(.66), yo + lo * 1.12), (X(-.42), yi + lo * .95), (X(-1), yi)]; T = bez(U); q = P(T + bez(D)); u = new(); g = grad('x1="0" y1="0" x2="0" y2="1"', [(0, m['iris'][0]), (.45, m['iris'][1]), (1, m['iris'][2])]); c = m['iris'][2]
    o = f'<clipPath id="{u}"><path d="{q}"/></clipPath>' + fill(q, m['white']) + f'<g clip-path="url(#{u})">'
    rx, ry = m['ir'] * (.88 if far else 1) * e['iris'], m['ir'] * 1.20 * e['iris']; ix = cx + 2 + e['gx'] * 8 - 2 * far; iy = y - h * .12 + e['gy'] * 6
    o += ell(ix, iy, rx + 1.6, ry + 1.6, dark) + ell(ix, iy, rx, ry, g) + ell(ix, iy + ry * .52, rx * .62, ry * .34, mix(c, '#ffffff', .45), 'opacity=".75"')
    o += ''.join(line(f'M{ix+rx*.45*math.cos(t):.1f},{iy+ry*.48*math.sin(t):.1f} L{ix+rx*.92*math.cos(t):.1f},{iy+ry*.92*math.sin(t):.1f}', mix(c, '#ffffff', .3), .8, 'opacity=".5"') for t in [i * math.pi / 14 for i in range(28)])   # the iris is sewn too
    o += ell(ix, iy + 1, rx * (.16 if m.get('slit') else .40), ry * (.80 if m.get('slit') else .44), mix(dark, '#000000', .4)) + m.get('dial', lambda *k: '')(ix, iy, rx, ry)
    o += fill(P(T + [(x, v + h * .26) for x, v in T][::-1]), dark, 'opacity=".30"') + (ell(ix, yi + lo * .75, w, h * .20, '#e8f7ff', 'opacity=".9"') if e['tear'] else '') + '</g>'
    lid = min(v for x, v in T if abs(x - ix) < w * .4); o += ell(ix - rx * .36, max(iy - ry * .42, lid + h * .30), rx * .30, ry * .25, '#fff') + ell(ix + rx * .42, iy + ry * .42, rx * .14, ry * .12, '#fff', 'opacity=".9"')
    n = len(T) - 1; th = m['lw']; edge = [(x + s * th * .25 * (i / n), v - th * (.22 + .95 * (i / n) ** 1.1)) for i, (x, v) in enumerate(T)]
    o += fill(P(T + ([(X(1.10), yo + 1), (X(1.30), yo - h * m['wing']), (X(1.08), yo - th * 1.15)] if m['wing'] else [(X(1.08), yo - 1)]) + edge[::-1]), dark)
    if m['wing'] > .3: o += brush([(X(.72), yo - uo * .55), (X(.98), yo - uo * .66), (X(1.12), yo - uo * .78), (X(1.20), yo - uo * 1.02)], 4.2, dark, .15)
    o += brush([(X(-.55), yi - ui * .98 - 6), (X(-.2), yi - ui * 1.22 - 6), (X(.45), yo - uo * 1.22 - 7), (X(1.0), yo - uo * .42 - 9)], 1.9, m['sk3'], .5, .1, 'opacity=".9"')
    o += brush([(X(1.0), yo + 1), (X(.80), yo + lo * .72), (X(.45), yo + lo * .92), (X(.05), yo + lo * .93)], 2.2, mix(dark, m['sk3'], .35), .2, .1, 'opacity=".85"')
    if e['tear']:
        tx, ty = X(.30), y + lo * .85; d = f'M{tx-3},{ty} C{tx-6},{ty+22} {tx-9},{ty+42} {tx-4},{ty+54} C{tx+1},{ty+61} {tx+8},{ty+56} {tx+6},{ty+46} C{tx+4},{ty+30} {tx+3},{ty+16} {tx+3},{ty}Z'; o += fill(d, '#d6efff', 'opacity=".85"') + line(d, '#7fb4e0', 1.1, 'opacity=".8"') + ell(tx, ty + 50, 1.8, 3.4, '#fff')
    return o
def brow(m, far, e):
    s = 1 if far else -1; cx = m['fx'] if far else m['nx']; w = m['ew'] * (.80 if far else 1) * 1.05; y = m['ey'] - m['eh'] - m['bu'] + e['drop']; X = lambda u: cx + s * u * w; a, b = y - e['inner'] + 3, y - e['outer'] - m['slant'] * .5 - far * 6 * e['skew']; r = 6 * e['arch']
    if REAL[0]:                             # hair by hair
        q = bez([(X(-.95), a + 1), (X(-.4), a * .7 + b * .3 - r * .6), (X(.4), a * .3 + b * .7 - r), (X(1.22), b + 4)], 30); g = random.Random(5 + far); return line(P(q[2:-3], False), m['brow'], 3.6, 'opacity=".50" ' + soft(3)) + ''.join(line(f'M{x+g.uniform(-1,1):.1f},{v+2.4-k*1.6:.1f} l{s*(1.2+4.2*k):.1f},{-5.4+5.2*k:.1f}', m['brow'], .95, f'opacity="{g.uniform(.5,.9)*min(1,.25+k*4):.2f}"') for i, (x, v) in enumerate(q) for k in [i / len(q)] for _ in (0, 1))
    return brush([(X(-.85), a), (X(-.3), a * .7 + b * .3 - r), (X(.35), a * .3 + b * .7 - r * 1.3), (X(1.08), b + 3)], m['bw'], m['brow'], .32, .15)
def mouth(m, e, talk):
    x, y, w, k, kind, mo = m['mx'], m['my'], m['mw'] * e['mw'], e['curl'], e['mouth'], e['mo']; ink, lp = m['lipi'], m['lip']; L, R = (x - w * 1.1, y - k * 4.2 + e['skew'] * 2), (x + w * .86, y - k * 4.6 - e['skew'] * 3); mid = y + k * 2
    if talk: mo = max(mo * 1.15, 9 if kind != 'o' else 13); kind = {'line': 'open', 'wavy': 'open'}.get(kind, kind)
    chin = brush([(x - w * .32, mid + 13 + k * 2), (x - w * .1, mid + 15 + k * 2), (x + w * .1, mid + 15 + k * 2), (x + w * .3, mid + 13 + k * 2)], 2.2, m['sk3'], .5, .1, 'opacity=".6"')
    upper = [L, (x - w * .55, mid - 6), (x - w * .22, mid - 8), (x - 1, mid - 5), (x + w * .2, mid - 8), (x + w * .5, mid - 6), R]
    fu = m.get('full', 0)
    if kind == 'line':
        c = [L, (x - w * .45, mid + 1.2 + k * 2), (x + w * .35, mid + 1.2 + k * 2), R]; o = fill(P(bez([(a, b - (3.4 * fu if 0 < i < 6 else 0)) for i, (a, b) in enumerate(upper)]) + bez(c)[::-1]), lp, f'opacity="{m["lipo"]}"') + fill(P(bez([L, (x - w * .5, mid + 11 + 4.6 * fu + k * 2), (x + w * .42, mid + 11 + 4.6 * fu + k * 2), R]) + bez(c)[::-1]), mix(lp, '#ffffff', .18), f'opacity="{m["lipo"]*.85:.2f}"')
        return o + (ell(x + 2, mid + 5.2 + k, w * .26, 1.8, '#fff', 'opacity=".5"') if m['lipo'] > .5 else '') + brush(c, 3.0, ink, .5, .25) + chin
    if kind == 'wavy': c = [L, (x - w * .7, mid - 4), (x - w * .35, mid - 4), (x, mid + 1), (x + w * .3, mid + 5), (x + w * .55, mid - 2), R]; return fill(P(bez(c) + bez([R, (x + w * .4, mid + 11), (x - w * .5, mid + 12), L])), lp, f'opacity="{m["lipo"]*.8:.2f}"') + brush(c, 3.2, ink, .5, .25) + chin
    if kind == 'laugh':                     # from ear to ear: the dark of the throat, a row of small teeth above, another below
        mo *= 1.25 if talk else 1; top = [L, (x - w * .55, mid + 1), (x + w * .45, mid + 1), R]; bot = [L, (x - w * .92, mid + mo * 1.30), (x + w * .74, mid + mo * 1.30), R]; q, t, z = bez(top, 40), bez(bot, 40), 13; u = new(); d = P(q + t[::-1]); hq, hb = min(11, mo * .40), min(8, mo * .26)
        o = f'<clipPath id="{u}"><path d="{d}"/></clipPath>' + fill(d, '#2c0612') + f'<g clip-path="url(#{u})">' + ell(x, mid + mo * 1.0, w * .5, mo * .36, '#a8283e') + fill(P([(a, b + hq) for a, b in q] + [(a, b - 20) for a, b in q][::-1]), '#fff6e6') + fill(P([(a, b - hb) for a, b in t] + [(a, b + 20) for a, b in t][::-1]), '#f0e0cc')
        for i in range(1, z): a, b = q[int(i * 39 / z)]; c, g = t[int(i * 39 / z)]; o += line(f'M{a},{b-4} V{b+hq}', '#7a4a58', 1.5) + line(f'M{c},{g+4} V{g-hb}', '#7a4a58', 1.4)
        return o + '</g>' + line(d, lp, 5.5) + line(d, ink, 1.4, 'opacity=".55"') + brush([(L[0] - 9, L[1] - 9), (L[0] - 6, L[1] - 3), (L[0] - 2, L[1] + 3), (L[0], L[1] + 9)], 3, m['sk3'], .4, .1) + brush([(R[0] + 8, R[1] - 9), (R[0] + 6, R[1] - 3), (R[0] + 3, R[1] + 3), (R[0], R[1] + 9)], 3, m['sk3'], .4, .1)
    if kind == 'o': d = f'M{x-w*.62},{y} C{x-w*.62},{y-mo*.95} {x+w*.55},{y-mo*.95} {x+w*.55},{y} C{x+w*.55},{y+mo*1.15} {x-w*.62},{y+mo*1.15} {x-w*.62},{y}Z'; low = y + mo
    elif kind == 'grit': d = B([L, (x - w * .5, mid - mo * .7), (x + w * .4, mid - mo * .7), R, (x + w * .95, y + mo * 1.1), (x + w * .5, mid + mo * 1.2), (x, mid + mo), (x - w * .6, mid + mo * 1.2), (x - w * 1.2, y + mo * 1.1), L], True); low = mid + mo
    else: d = B([L, (x - w * .5, mid - 1.5 + k), (x + w * .4, mid - 1.5 + k), R, (x + w * .70, mid + mo * 1.45), (x - w * .80, mid + mo * 1.45), L], True); low = mid + mo
    u = new(); o = f'<clipPath id="{u}"><path d="{d}"/></clipPath>' + fill(d, '#5c1428') + f'<g clip-path="url(#{u})">'
    if m.get('sharp') and kind != 'o':
        z = [(x - w * 1.2 + i * w * .19, mid - 9 if i % 2 else mid + mo * .42 + 3) for i in range(13)]; o += fill(P(z + [(x + w * 1.3, mid - 20), (x - w * 1.3, mid - 20)]), '#fffdf0') + fill(P([(a, 2 * mid + mo * 1.0 - b + 5) for a, b in z] + [(x + w * 1.3, mid + 40), (x - w * 1.3, mid + 40)]), '#efeedd')
    elif kind in ('teeth', 'grit') and not (talk and kind == 'grit'): o += fill(f'M{x-w*1.4},{mid-30} H{x+w*1.4} V{mid+mo*(.62 if kind=="teeth" else 3)} Q{x},{mid+mo*(1.0 if kind=="teeth" else 3)} {x-w*1.4},{mid+mo*(.62 if kind=="teeth" else 3)}Z', '#fffaf4') + (line(f'M{L[0]},{mid+1} Q{x},{mid+mo*.45} {R[0]},{mid+1}', '#c9a9b0', 1.3) if kind == 'grit' else '')
    else: o += fill(f'M{x-w*1.4},{y-40} H{x+w*1.4} V{mid+mo*.12} Q{x},{mid+mo*.40} {x-w*1.4},{mid+mo*.12}Z' if kind != 'o' else f'M{x-w},{y-40} H{x+w} V{y-mo*.40} H{x-w}Z', '#fffaf4') + ell(x, low + 1, w * .55, mo * .42, '#dd6474')
    return o + '</g>' + line(d, mix(lp, ink, .35 if not REAL[0] else .12), 2.6 + m['lipo'] + 3.2 * fu, 'opacity=".85"' if REAL[0] else '') + (brush([(x - w * .4, low + 5), (x - w * .1, low + 7), (x + w * .1, low + 7), (x + w * .3, low + 5)], 2, m['sk3'], .5, .1, 'opacity=".5"'))
FRECKLES = [(random.Random(i).gauss(300, 44), random.Random(i + 99).gauss(352, 11)) for i in range(70)]
def head(m, e, talk):
    """skin with its light, then what moves"""
    d = B(m['face'], True); s3, bl = m['sk3'], m['blush']; o = '<clipPath id="fc"><path d="' + d + '"/></clipPath>' + fill(d, m['skin']) + '<g clip-path="url(#fc)">'
    o += line(B(m.get('near', NEAR)), s3, 46, f'opacity=".48" {soft(14)}') + fill(m.get('under', UNDER), s3, f'opacity="{m.get("undero", .40)}" {soft(9)}')
    o += ell(264, 364, 28, 15, bl, f'opacity="{.24+.20*e["blush"]:.2f}" {soft(9)}') + ell(365, 360, 17, 13, bl, f'opacity="{.24+.20*e["blush"]:.2f}" {soft(9)}') + ell(322, 363, 9, 6, bl, f'opacity=".26" {soft(5)}')
    o += ell(318, m['face'][7][1] - 7, 26, 9, m['sk2'], f'opacity=".7" {soft(5)}') + ell(330, 340, 5, 18, '#fff', f'opacity=".45" {soft(3)}')
    if e['dark']: o += ''.join(ell(x, m['ey'] + m['eh'] * .78, m['ew'] * .8, 6, s3, f'opacity="{e["dark"]}" {soft(5)}') for x in (m['nx'], m['fx']))
    if REAL[0]:                             # no line round her: only where the light goes
        o += ell(329, 326, 5, 30, '#fff', f'opacity=".17" {soft(5)}') + fill('M318,300 C312,330 310,352 306,366 L322,370 C326,350 322,326 326,300Z', s3, f'opacity=".34" {soft(5)}') + ell(322, 369, 13, 4, s3, f'opacity=".65" {soft(3)}') + ell(316, 368, 3.4, 1.8, '#6a3a34', 'opacity=".75" ' + soft(3)) + ell(331, 367, 2.6, 1.5, '#6a3a34', 'opacity=".6" ' + soft(3)) + ell(330, 358, 5, 4, '#fff', f'opacity=".42" {soft(3)}') + ell(320, m['my'] + 13, 17, 3.5, s3, f'opacity=".55" {soft(3)}') + ell(320, m['my'] - 12, 4, 7, s3, f'opacity=".28" {soft(3)}')
        if m.get('nose'): v = m['nose']; o += ell(330, 361, 8 + 3 * v, 6, m['skin'], f'opacity=".75" {soft(3)}') + ''.join(brush([(a, 356), (a + q * 4 * v, 359), (a + q * 4 * v, 367), (a - q * 2, 369)], 2.2, s3, .5, .1, f'opacity="{z}"') for a, q, z in ((308, -1, .62), (338, 1, .5))) + ell(329, 357, 6, 4, '#fff', f'opacity=".26" {soft(3)}')
        o += ell(262, 352, 26, 12, '#fff', f'opacity=".20" {soft(9)}') + line('M214,360 C232,392 262,418 300,432', s3, 16, f'opacity=".40" {soft(9)}') + ell(300, 262, 60, 22, '#fff', f'opacity=".12" {soft(14)}') + ''.join(ell(g_[0], g_[1], .8, .7, mix(s3, m['skin'], .35), 'opacity=".5"') for g_ in FRECKLES[:m.get('freckles', 0)]) + '</g>'
    else: o += '</g>' + line(d, mix(s3, '#3a1c3a', .55), 2)
    if REAL[0]: pass
    else: o += brush([(326, 340), (331, 352), (339, 366), (321, 371)], 3.2, s3, .7) + brush([(306, 366), (303, 370), (306, 374), (311, 372)], 2, s3, .5) if m.get('man') else brush([(316, 371), (320, 374), (325, 374), (328, 370)], 2.6, s3, .5) if m.get('child') else brush([(324, 352), (331, 360), (331, 367), (319, 368)], 2.8, s3, .6)
    if e['crease'] and REAL[0]: o += ''.join(line(f'M{312+q*6},{m["ey"]-m["eh"]-6} q{q*2},7 {q},12', s3, 2.2, f'opacity="{.55*e["crease"]:.2f}" ' + soft(3)) for q in (-1, 1))
    elif e['crease']: o += ''.join(brush([(312 + q * 6, m['ey'] - m['eh'] - 9), (312 + q * 8, m['ey'] - m['eh'] - 4), (312 + q * 7, m['ey'] - m['eh'] + 2), (312 + q * 5, m['ey'] - m['eh'] + 6)], 1.5 + 1.5 * e['crease'], s3, .5) for q in (-1, 1))
    o += m.get('marks', '') + eye(m, 0, e) + eye(m, 1, e) + m.get('beard', '') + mouth(m, e, talk) + m.get('lip_over', '') + brow(m, 0, e) + brow(m, 1, e)
    if e['sweat'] and not REAL[0]: x, y = 376, 286; q = f'M{x},{y-13} C{x+4},{y-3} {x+8},{y+2} {x+6},{y+9} C{x+4},{y+15} {x-4},{y+15} {x-6},{y+9} C{x-8},{y+2} {x-4},{y-3} {x},{y-13}Z'; o += fill(q, '#d6efff') + line(q, '#4a78b0', 1.6) + ell(x - 2, y + 7, 1.6, 2.6, '#fff')
    return o
PLAIN = dict(ew=29, eh=16.5, ir=13.4, wing=0, bu=13, white='#ece4de', lipo=.80, blush='#d8806c')   # a real face, but HERS: her own features where they are in the other world, only the eyes a little smaller (the user: "faire ressembler leur visage un peu plus a l'originale")
def neck(m, w=0): d = f'M{262-w},388 C{262-w},430 {258-w},456 {236-w},478 L300,560 L{366+w},482 C{346+w},462 {342+w},440 {342+w},404Z'; return (cloth(d, m['skin'], m['sk2']) + f'<clipPath id="nk"><path d="{d}"/></clipPath><g clip-path="url(#nk)">' + fill(f'M{250-w},380 C{280-w},440 320,462 {352+w},440 V380Z', m['sk3'], 'opacity=".62" ' + soft(9)) + line('M292,452 L284,500 M330,456 L322,500', m['sk3'], 5, 'opacity=".25" ' + soft(5)) + '</g>') if REAL[0] else cloth(d, m['skin'], m['sk2'], f'M{262-w},396 C290,430 320,450 {342+w},440 L{342+w},404 L300,380Z')
LIFE = [None]                                    # a whole life in the white city: who they have become (HERS, near the end of the cast)
def hospital(c='#bcd6cf', d='#86aaa6', w=0):
    """the plain gown of the white city, tied at the neck; or their own clothes, later on"""
    if LIFE[0]: return LIFE[0]['wear'](w)
    o = cloth(f'M{236-w},474 C180,506 118,520 88,566 C68,600 62,650 58,700 H542 C538,648 532,600 510,564 C480,518 420,506 {364+w},476 C346,520 256,520 {236-w},474Z', c, d, 'M430,512 C480,530 528,574 542,700 H440Z')
    if REAL[0]:                             # cotton washed a hundred times: a hem, some folds, small faded dots
        col = f'M{236-w},474 C256,520 346,520 {364+w},476'; o += ''.join(ell(x + (y // 26 % 2) * 14, y, 1.5, 1.5, d, 'opacity=".55"') for y in range(530, 700, 26) for x in range(92 + max(0, 575 - y) // 1, 520 - max(0, 575 - y) // 2, 28))
        for q, k in (('M150,560 C190,590 200,640 190,700', 14), ('M246,540 C240,590 252,640 244,700', 11), ('M352,540 C366,590 350,640 360,700', 11), ('M452,556 C420,590 408,640 418,700', 14), ('M286,560 C300,600 292,650 300,700', 8)): o += line(q, d, k, 'opacity=".42" ' + soft(9)) + line(q, '#ffffff', k * .5, f'opacity=".28" transform="translate({-k*.9:.0f},0)" ' + soft(5))
        return o + line(col, d, 13, 'opacity=".5" ' + soft(3)) + line(col, mix(c, '#ffffff', .25), 7) + line(col, mix(c, d, .35), 1, 'transform="translate(0,3)"')
    return o + line(f'M{236-w},474 C256,520 346,520 {364+w},476', '#eef8f4', 9) + line(f'M{236-w},474 C256,520 346,520 {364+w},476', d, 1.6) + ''.join(line(f'M{x},{y} l7,7 M{x+7},{y} l-7,7', d, 1.8) for y in range(548, 700, 34) for x in range(100 + (y // 34 % 2) * 22, 510, 44))
def short(p, cut):
    """a lock of long hair, once it has been cut (1: under the jaw; 2: at the ear, and drawn back)"""
    end = 420 if cut == 1 else 330
    if max(y for _, y in p) <= end + 20: return p
    q = [a for a in p if a[1] <= end]; n = len(p) - len(q); x, y = q[-1]; side = -1 if x < 300 else 1
    return q + [(x + side * ((-10 if cut == 1 else 4) * (i + 1) / n), y + (end - y) * (i + 1) / n + (6 if cut == 1 else 0)) for i in range(n)]
def behindhead(cut, back, r):
    if cut == 1: return fan([(250, 150), (150, 200), (166, 330), (196, 442)], [(330, 170), (250, 260), (256, 360), (252, 446)], 6, 50, back, r) + fan([(380, 180), (440, 240), (424, 340), (410, 440)], [(350, 200), (400, 280), (384, 370), (370, 442)], 4, 42, back, r)
    return fan([(250, 150), (170, 200), (180, 300), (206, 350)], [(330, 170), (250, 240), (240, 320), (240, 356)], 5, 44, back, r) + fan([(380, 180), (430, 230), (420, 300), (408, 350)], [(350, 200), (400, 260), (388, 320), (378, 352)], 3, 38, back, r)
def look_left(o): return f'<g transform="translate(600,0) scale(-1,1)">{o}</g>'

# ------------------------------------------------------------------ the cast
CAST = {}
def cast(name, exprs):
    def add(f): CAST[name] = (exprs, f); return f
    return add

@cast('clare', ['calm', 'smile', 'worried', 'sad', 'tears', 'surprised', 'angry', 'determined', 'tired', 'doubt', 'shut'])
def clare(e, talk, plain=False):
    r = random.Random(7); m = dict(WOMAN, skin='#ffe3cc', sk2='#f6c4a6', sk3='#c9705f', blush='#ff7d6b', lash='#3a1526', iris=('#1f2a78', '#3f74d8', '#9fe0ff'), brow='#a5341a', lip='#e2686a', lipi='#8e2c38',
        marks=brush([(228, 360), (236, 367), (244, 372), (253, 375)], 2.6, '#d98a78', .5) + brush([(237, 375), (240, 370), (243, 366), (245, 361)], 1.9, '#d98a78', .5))
    hair, back = ('#7a1710', '#d23c1a', '#f4702f', '#ffc27a'), ('#4d0f14', '#93220f', '#c23e1c', '#e8763a')
    if plain: m.update(PLAIN, slant=6, ey=320, skin='#f3d0b8', sk2='#e0ae92', sk3='#a8624c', lash='#2e1614', iris=('#1c2c5a', '#3a68b4', '#8cc0e4'), brow='#8c3a1e', lip='#c4625c', lipi='#702c2c', freckles=46, marks=''.join(line(q, '#b0665a', w_, 'opacity=".8" ' + soft(1)) for q, w_ in (('M228,360 Q240,370 253,375', 2.6), ('M237,375 L245,361', 1.9)))); hair, back = ('#561409', '#a02c12', '#d2542a', '#f0a070'), ('#3a0e08', '#74200e', '#9c3a1c', '#c06038')
    long = not LIFE[0] or LIFE[0]['cut'] == 0
    if LIFE[0]: hair, back = LIFE[0]['hair'], LIFE[0]['back']; m.update(LIFE[0]['m']); m['marks'] += folk.age(m, LIFE[0]['age']) if LIFE[0]['age'] else ''
    o = medallion(lambda i: line('M300,146 V112' if i % 2 else 'M300,146 C292,134 292,122 300,107 C308,122 308,134 300,146', GOLD, 2) + ell(300, 101, 2.4, 2.4, '#ffe9a8'), 24)   # the sun that comes back
    o += (fan([(250, 150), (140, 190), (176, 400), (96, 600)], [(330, 170), (250, 260), (262, 450), (214, 640)], 7, 54, back, r) + fan([(380, 180), (446, 260), (404, 400), (462, 590)], [(350, 200), (400, 300), (372, 420), (404, 620)], 4, 44, back, r) if long else behindhead(LIFE[0]['cut'], back, r)) + neck(m)
    if plain: o += hospital()
    else:
        o += cloth('M228,478 C260,520 320,530 372,482 L396,700 H206Z', '#f7ecd6', '#d9c3a8', 'M330,520 L372,482 L396,700 H340Z')
        o += cloth('M244,464 C190,500 118,512 88,556 C66,590 60,640 56,700 H262 C250,620 244,560 222,506Z', '#2f58b4', '#1c3478', 'M88,556 C116,590 124,640 126,700 H56 C60,640 66,590 88,556Z') + cloth('M362,470 C410,500 470,512 504,552 C530,586 536,640 540,700 H346 C356,620 362,560 378,508Z', '#294c9e', '#172a64', 'M430,520 C470,520 520,560 540,700 H440Z')
        o += ''.join(braid(d) for d in ('M222,506 C244,560 250,620 262,700', 'M378,508 C362,560 356,620 346,700'))
        o += cloth('M222,508 C196,484 214,446 250,440 C262,476 282,506 302,530 C268,534 240,526 222,508Z', '#4472d4', '#2c4f9e') + cloth('M382,508 C402,482 384,452 350,446 C342,478 324,506 302,530 C334,532 364,526 382,508Z', '#3560bd', '#213f86') + gem(303, 536, 9, 11, '#2f8fe0')
    h = head(m, e, talk) + fan([(336, 130), (222, 104), (178, 190), (196, 320)], [(336, 138), (280, 140), (226, 196), (222, 300)], 7, 34, hair, r) + fan([(336, 130), (408, 122), (430, 206), (410, 316)], [(336, 138), (372, 156), (392, 206), (402, 292)], 4, 28, hair, r)
    for p, w in (([(338, 140), (346, 186), (366, 226), (392, 268)], 26), ([(334, 140), (290, 172), (256, 222), (236, 296)], 30), ([(338, 140), (340, 190), (348, 234), (336, 282)], 20), ([(334, 138), (306, 182), (292, 232), (264, 288)], 28), ([(336, 138), (322, 186), (318, 236), (300, 282)], 24),
                 ([(326, 130), (226, 120), (184, 200), (192, 300), (198, 372), (218, 400), (180, 500)], 30), ([(328, 134), (250, 136), (214, 210), (210, 300), (208, 360), (230, 396), (212, 452)], 18), ([(344, 132), (396, 136), (414, 210), (410, 300), (408, 360), (398, 396), (424, 470)], 20)): h += rib(p if long else short(p, LIFE[0]['cut']), w, hair, r)
    o += turn(-3, 300, 430, h)
    if not long: return o
    for i in range(9): x, y, w = 228 - i * 2.2 + 6 * math.sin(i * .6), 452 + i * 21, 20 - i * .9; o += rib([(x + w, y - 16), (x + w * .8, y + 4), (x + 2, y + 12), (x - w * .35, y + 22)], w, hair, r, 'leaf') + rib([(x - w, y - 6), (x - w * .8, y + 14), (x - 2, y + 22), (x + w * .35, y + 32)], w, hair, r, 'leaf')
    return o

@cast('desiris', ['cold', 'calm', 'sad', 'smile', 'surprised', 'angry', 'tired', 'shy'])
def desiris(e, talk, plain=False):
    r = random.Random(3); m = dict(WOMAN, face=skull(0, 6, 0), skin='#fbeaf0', sk2='#dcc3e2', sk3='#9474b4', blush='#f08fae', white='#fbfcff', ew=33, eh=22, ir=17, nx=263, fx=356, slant=8, lash='#2a1d52', lw=8, wing=.55, iris=('#23418e', '#35a5cf', '#c8fbff'), bu=17, bw=5, brow='#8d86bb', mx=320, my=401, mw=16, lip='#b83a68', lipi='#6d1c46', lipo=.80, undero=.26, under='M196,150 H404 V214 C330,200 270,240 232,320 L196,350Z', marks=ell(286, 384, 1.8, 1.8, '#6d4a86'))
    hair, back, ice = ('#6c77bd', '#bccdf0', '#e9f3ff', '#ffffff'), ('#3f4a92', '#7f93d2', '#aebfeb', '#dcebff'), '#2a3f86'
    if plain: m.update(PLAIN, ew=30, eh=16, slant=12, skin='#f0dcd6', sk2='#d6bcc0', sk3='#94707c', lash='#2e2430', iris=('#1c3a5c', '#3f8fb8', '#b4e2f0'), brow='#8c8694', lip='#b2505e', lipi='#6a2c3c', marks=ell(286, 384, 1.7, 1.7, '#5a3a40', 'opacity=".85"'), under='M196,150 H404 V214 C330,200 270,240 232,320 L196,350Z', undero=.30); hair, back = ('#7c8094', '#bcc0d0', '#e0e2ec', '#ffffff'), ('#5a5e74', '#8c90a6', '#b2b6c8', '#d4d8e6')
    long = not LIFE[0] or LIFE[0]['cut'] == 0
    if LIFE[0]: hair, back = LIFE[0]['hair'], LIFE[0]['back']; m.update(LIFE[0]['m']); m['marks'] += folk.age(m, LIFE[0]['age']) if LIFE[0]['age'] else ''
    o = medallion(lambda i: line('M300,146 V104 M300,124 l-12,-11 M300,124 l12,-11 M300,135 l-9,-8 M300,135 l9,-8', '#a9dcff', 2) + ell(300, 101, 2.6, 2.6, '#fff'), 12, '#1b1c4e', '#c9d8ee')   # a flake
    o += fan([(260, 150), (120, 200), (200, 400), (92, 560)], [(320, 180), (230, 270), (270, 430), (180, 650)], 7, 56, back, r) + fan([(380, 180), (450, 270), (392, 400), (470, 600)], [(350, 200), (404, 300), (366, 430), (420, 640)], 4, 40, back, r) if long else behindhead(LIFE[0]['cut'], back, r)
    o += cloth('M268,390 C268,440 264,472 222,500 L300,640 L388,500 C348,476 338,446 338,408Z', m['skin'], m['sk2'], 'M268,398 C292,436 320,456 338,444 L338,408 L300,380Z')
    if plain: o += hospital('#c8d2dc', '#8fa0b4', 8)
    else:
        o += cloth('M210,494 C160,520 110,540 84,580 L60,700 H304 C292,620 250,560 210,494Z', '#2b2a6b', '#171240') + cloth('M394,494 C440,520 490,540 516,580 L540,700 H296 C312,620 350,560 394,494Z', '#24235c', '#120e34') + ''.join(braid(d, 5, '#bfe6ff') for d in ('M212,498 C252,560 288,620 300,690', 'M392,498 C350,560 312,620 300,690'))
        for s in (-1, 1):                                   # a collar of white fur, tuft by tuft
            at = lambda t: (300 + s * (70 + t * 136), 462 + t * 92 + 16 * math.sin(t * 3.1)); q = [at(i / 12) for i in range(13)]; o += line(P(q, False), '#8c98cf', 44) + line(P([(x, y - 3) for x, y in q], False), '#c3d0f0', 34)
            for t, v in sorted(((r.uniform(-.09, 1), r.uniform(-1, 1)) for _ in range(250)), key=lambda p: -p[1]):
                x, y = at(t); x -= s * v * 9; y -= v * 20; a = math.radians(r.uniform(-34, 34)) - 1.15 * v + (0 if v > 0 else .9); n = r.uniform(15, 27)
                for k in range(6): b = a + (k - 2.5) * .13; ux, uy = s * math.cos(b) * .9, math.sin(b); o += line(f'M{x:.1f},{y:.1f} q{ux*n*.5-uy*3:.1f},{uy*n*.5-4:.1f} {ux*n:.1f},{uy*n:.1f}', mix('#9aa8da', '#ffffff', .62 + v * .35 + r.uniform(-.25, .25)), 1.5)
    h = head(m, e, talk) + fan([(352, 128), (420, 122), (434, 214), (408, 330)], [(352, 136), (378, 156), (394, 206), (400, 290)], 4, 28, hair, r) + fan([(352, 128), (220, 96), (172, 196), (200, 330)], [(352, 136), (290, 132), (224, 196), (220, 300)], 8, 34, hair, r)
    for p, w in (([(352, 134), (300, 150), (236, 212), (222, 330)], 34), ([(352, 134), (324, 164), (276, 216), (236, 300)], 28), ([(354, 134), (366, 170), (388, 214), (398, 282)], 22), ([(340, 130), (230, 112), (180, 200), (190, 310), (198, 400), (240, 430), (172, 560)], 34), ([(342, 134), (262, 134), (212, 210), (208, 310), (206, 390), (246, 430), (214, 520)], 20), ([(362, 130), (410, 140), (424, 220), (414, 310), (404, 390), (386, 420), (428, 540)], 22)): h += rib(p if long else short(p, LIFE[0]['cut']), w, hair, r)
    if plain: return look_left(o + turn(4, 300, 430, h))
    for x, y, n, a in ((212, 196, 34, -48), (236, 164, 48, -30), (268, 142, 60, -14), (304, 130, 72, 0), (342, 132, 56, 13), (376, 148, 44, 28), (402, 176, 30, 46)): h += turn(a, x, y, fill(f'M{x-7},{y+4} L{x-2},{y-n} L{x},{y+6}Z', '#e9fbff') + fill(f'M{x-2},{y-n} L{x+7},{y+4} L{x},{y+6}Z', '#6fc2ee') + line(f'M{x-7},{y+4} L{x-2},{y-n} L{x+7},{y+4}', ice, 1.8))   # a diadem of ice, thin as thorns
    d = 'M206,206 C236,150 290,130 330,134 C372,138 398,160 410,190'; h += line(d, ice, 7) + line(d, '#d8f4ff', 4) + fill('M352,140 L359,154 L352,174 L345,154Z', '#5fd0f5') + line('M352,140 L359,154 L352,174 L345,154Z', ice, 1.8) + ell(350, 152, 1.6, 3, '#fff')
    return look_left(o + turn(4, 300, 430, h))

@cast('hiri', ['smug', 'grin', 'fear', 'sad'])
def hiri(e, talk):
    r = random.Random(5); f = skull(12, 2, 14); f[:3] = [(194, 280), (192, 316), (200, 344)]; f[17:] = [(398, 276), (400, 250), (402, 184), (360, 142), (298, 141), (232, 140), (186, 196), (194, 280)]
    m = dict(MAN, face=f, skin='#dc9a66', sk2='#b86f42', sk3='#7c3a22', blush='#e2603a', white='#fff8ee', eh=18, ir=14, lash='#2a120e', iris=('#3a1a10', '#8a4a20', '#e0a050'), brow='#2a1512', bw=8, mw=22, lip='#a84a3a', lipi='#5a1e1a', lipo=.45, undero=.30, under='M180,110 H410 V196 C340,176 250,186 200,260Z', near=[(196, 300), (196, 340), (214, 384), (300, 440)], marks=ell(322, 262, 7, 9, '#5e3a12') + ell(322, 262, 5, 7, '#ffd25e') + ell(320, 259, 1.8, 2.6, '#fff'))
    knot, red = ('#140c14', '#33222c', '#5a4250', '#a58a98'), '#a8301c'
    o = medallion(lambda i: line('M300,150 C280,136 284,116 300,102 C316,116 320,136 300,150 M300,146 V118', '#ffc860', 2), 16, '#4a1420')          # a lotus
    o += cloth('M250,380 C250,440 246,466 200,488 L300,600 L404,490 C362,468 356,444 356,400Z', m['skin'], m['sk2'], 'M250,398 C284,436 330,452 356,438 L356,400 L300,380Z') + cloth('M216,484 C150,504 96,528 74,580 L56,700 H544 L528,584 C504,534 452,506 392,486 C350,520 260,520 216,484Z', m['skin'], m['sk2'], 'M400,500 C470,520 520,560 544,700 H430Z')
    o += cloth('M56,700 L74,580 C84,548 110,530 146,512 C230,580 330,640 470,700Z', '#ee8a24', '#b8501a', 'M120,524 C200,600 260,650 330,700 H250 C190,640 140,590 96,546Z') + braid('M146,512 C230,580 330,640 470,700', 6)
    for i in range(17): t = i / 16; x, y = 206 + 200 * t, 486 + 78 * math.sin(math.pi * t); o += ell(x, y, 11.5, 11.5, '#3a0e10') + ell(x, y, 10, 10, red) + ell(x - 3, y - 4, 3, 2.6, '#ff9a7a')
    o += gem(306, 570, 10, 11, '#ffd25e')
    h = ell(190, 324, 17, 27, mix(m['sk3'], INK, .5)) + ell(191, 324, 15, 25, m['skin']) + brush([(196, 308), (182, 306), (180, 332), (194, 342)], 4, m['sk3'], .5) + line('M188,350 a13,15 0 1,0 .1,0', '#5e3a12', 8) + line('M188,350 a13,15 0 1,0 .1,0', '#ffd25e', 5)
    for i in range(9): a = (i - 4) * .22; h += rib([(300 + 30 * math.sin(a), 140), (300 + 56 * math.sin(a * 1.6), 122), (300 + 54 * math.sin(a * 1.5), 92), (300 + 12 * math.sin(a), 76)], 20, knot, r, 'leaf')
    h += head(m, e, talk) + ''.join(rib([(300 + 5 * u, 118), (300 + 62 * u, 122 + 10 * u * u), (300 + 100 * u, 150 + 20 * u * u), (302 + 104 * u, 206 + 52 * u * u)], 22, knot, r) for u in [(i - 8) / 8 for i in range(17)]) + line('M272,126 Q301,138 330,126', '#5e3a12', 10) + line('M272,126 Q301,138 330,126', '#ffd25e', 6.5)
    return look_left(o + turn(2, 300, 430, h))

@cast('spirolo', ['grin', 'mad', 'surprised'])
def spirolo(e, talk):
    r = random.Random(9); m = dict(MAN, face=skull(-6, 16, -7), skin='#e2f4e6', sk2='#a9d6c8', sk3='#3e8a86', blush='#5fc0a8', white='#0d2a30', ew=32, eh=20, ir=14, slant=13, slit=1, sharp=1, lash='#08242c', lw=7, wing=.40, iris=('#c86a10', '#ffb020', '#fff27a'), brow='#0f4a50', bw=7, my=404, mw=21, lip='#2c7a74', lipi='#0c343a', lipo=.4,
        marks=''.join(brush([(228 + i * 9, 352 + i * 11), (242 + i * 9, 356 + i * 11), (254 + i * 6, 360 + i * 10), (268 + i * 4, 362 + i * 9)], 4, '#f0c040', .3) for i in range(2)) + ''.join(brush([(386 - i * 7, 352 + i * 11), (378 - i * 7, 356 + i * 11), (370 - i * 6, 359 + i * 10), (362 - i * 4, 361 + i * 9)], 3.6, '#f0c040', .3) for i in range(2)))
    silk, back = ('#0a4a4e', '#14898a', '#3cc6b4', '#c2fff0'), ('#06282e', '#0c5054', '#1a7a78', '#4ac0b0')
    o = medallion(lambda i: line('M300,150 C330,146 336,118 312,110 C298,108 294,124 304,128', '#7fe6d0', 2), 14, '#0c2434')                              # wind
    o += fan([(330, 120), (230, 80), (140, 110), (64, 92)], [(260, 300), (190, 330), (130, 400), (66, 420)], 9, 48, back, r)
    o += cloth('M232,452 C170,500 110,520 80,574 L58,700 H542 L524,584 C500,530 440,502 376,456Z', '#14807e', '#0a3f48', 'M400,500 C470,520 520,560 542,700 H420Z') + cloth('M222,520 L300,640 L392,516 L420,540 L306,700 H290 L194,546Z', '#f0c040', '#b87818') + cloth('M214,446 C250,500 350,504 394,446 L404,494 C360,552 240,552 204,494Z', '#0f5a60', '#08303a')
    h = head(m, e, talk); ring = 'M196,452 C146,360 146,214 214,152 C262,106 214,74 128,62 C250,34 350,66 386,142 C432,200 432,350 400,452 C380,470 350,474 330,468 C372,430 398,376 398,312 C396,238 358,192 306,192 C250,192 214,244 212,308 C212,374 250,430 290,470 C250,476 214,470 196,452Z'
    u = new(); h += cloth(ring, silk[1], silk[0]) + f'<clipPath id="{u}"><path d="{ring}"/></clipPath><g clip-path="url(#{u})">' + fan([(128, 58), (330, 60), (420, 180), (412, 470)], [(300, 190), (380, 196), (410, 280), (350, 480)], 6, 30, silk, r) + fan([(128, 62), (270, 90), (130, 260), (196, 480)], [(306, 180), (220, 186), (190, 330), (290, 480)], 7, 32, silk, r) + '</g>' + line(ring, '#06282e', 2.6)
    d = 'M330,468 C372,430 398,376 398,312 C396,238 358,192 306,192 C250,192 214,244 212,308 C212,374 250,430 290,470'; h += braid(d, 5, '#f0c040') + fill('M306,188 L322,214 L306,250 L292,214Z', '#f0c040') + line('M306,188 L322,214 L306,250 L292,214Z', '#5e3a12', 2.4)
    return look_left(o + turn(5, 300, 430, h))

CHILD = [(206, 250), (194, 300), (190, 346), (204, 378), (220, 410), (264, 428), (302, 432), (313, 433), (326, 432), (342, 428), (374, 414), (402, 386), (411, 354), (413, 338), (411, 324), (408, 310), (405, 294), (406, 278), (402, 250), (390, 180), (350, 140), (300, 140), (240, 140), (212, 190), (206, 250)]   # cheeks
def doll(e, talk, flower, robe, lapel, sash, seed):
    e = dict(e, open=e['open'] * .53, low=max(e['low'], .42), lid=min(e['lid'], -.20), inner=e['inner'] - 9, outer=e['outer'] + 7, drop=e['drop'] + 7, gx=e['gx'] + .5)   # a child's face, and eyes that have already chosen where to hurt
    r = random.Random(seed); m = dict(WOMAN, face=CHILD, child=1, skin='#fffafa', sk2='#e8d4e2', sk3='#a87a9c', blush='#ff6a80', lash='#160a1c', lw=8.5, wing=.52, ew=38, eh=28, ir=19, nx=254, fx=361, ey=334, slant=15, iris=('#1c0a18', '#7a1a34', '#f06a7a'), brow='#2a1a34', bw=6, bu=10, my=401, mx=316, mw=12, lip='#d81e34', lipi='#7a0a20', lipo=1, under='M196,150 H404 V292 H196Z', undero=.34)
    hair, back = ('#0c0814', '#1e1830', '#453c70', '#a9a4e8'), ('#07050e', '#130f20', '#2a2446', '#4a4478')
    o = behind(ell(300, 296, 204, 204, INK) + ell(300, 296, 200, 200, '#b8182c') + fill('M300,92 a204,204 0 1,0 .1,0Z', 'url(#satin)', 'opacity=".5"') + ''.join(turn(i * 18, 300, 296, line('M284,112 a16,16 0 0,1 32,0 M290,112 a10,10 0 0,1 20,0', '#ffd98a', 1.8)) for i in range(20)) + f'<circle cx="300" cy="296" r="202" fill="none" stroke="{GOLD}" stroke-width="4"/>')      # the red sun, and waves
    o += fan([(240, 160), (170, 260), (186, 420), (150, 620)], [(320, 180), (260, 300), (270, 440), (250, 640)], 5, 56, back, r) + fan([(380, 180), (430, 270), (420, 420), (444, 610)], [(350, 200), (390, 300), (380, 420), (384, 630)], 3, 48, back, r)
    o += neck(m, -4) + cloth('M240,470 C170,506 108,522 80,570 L56,700 H544 L520,576 C490,526 430,506 366,474 L304,590Z', robe, mix(robe, INK, .5), 'M400,500 C470,520 520,560 544,700 H430Z')
    for x, y, k in ((120, 600, 1.1), (180, 650, .8), (462, 610, 1), (410, 660, .8)): o += ''.join(turn(i * 72, x, y, ell(x, y - 11 * k, 7 * k, 10 * k, flower) + ell(x, y - 11 * k, 3 * k, 6 * k, '#ffffff', 'opacity=".35"')) for i in range(5)) + ell(x, y, 4 * k, 4 * k, '#ffd25e')
    o += cloth('M362,474 L386,486 C360,580 300,660 250,700 H214 C280,640 340,560 362,474Z', lapel, mix(lapel, INK, .35)) + cloth('M242,472 L216,486 C240,580 300,660 352,700 H390 C322,640 262,560 242,472Z', sash, mix(sash, INK, .3))
    h = head(m, e, talk) + fan([(326, 124), (224, 104), (184, 180), (194, 300)], [(326, 132), (300, 128), (232, 190), (218, 284)], 6, 34, hair, r) + fan([(326, 124), (404, 118), (426, 196), (410, 300)], [(326, 132), (366, 146), (390, 196), (400, 280)], 3, 28, hair, r)
    h += fan([(312, 126), (232, 150), (218, 220), (222, 282)], [(338, 126), (386, 156), (394, 220), (392, 280)], 11, 25, hair, r, 'band') + fan([(206, 210), (184, 270), (180, 340), (184, 410)], [(222, 220), (204, 280), (198, 340), (200, 408)], 2, 22, hair, r, 'band') + rib([(410, 214), (420, 280), (418, 340), (416, 400)], 18, hair, r, 'band')
    for i in range(7): a = (i - 3) * .3; h += rib([(318 + 46 * math.sin(a), 132), (318 + 92 * math.sin(a), 116), (318 + 84 * math.sin(a), 92), (318 + 20 * math.sin(a), 84)], 26, hair, r, 'leaf')
    h += line('M210,96 L418,128', '#5e3a12', 7) + line('M210,96 L418,128', '#ffd25e', 4)
    for x, y, k in ((226, 128, 1.7), (252, 104, 1.1)): h += ''.join(turn(i * 72, x, y, ell(x, y - 12 * k, 8.6 * k, 11.6 * k, mix(flower, INK, .5)) + ell(x, y - 12 * k, 7.4 * k, 10.4 * k, flower) + ell(x, y - 10 * k, 3 * k, 6 * k, '#ffffff', 'opacity=".4"')) for i in range(5)) + ell(x, y, 5 * k, 5 * k, '#ffd25e')
    h += ''.join(line(f'M{x},150 V{y}', '#ffd25e', 2) + ell(x, y, 4, 5, flower) for x, y in ((210, 196), (222, 212), (234, 200)))
    return o + turn(-2, 300, 430, h)
@cast('dollr', ['smile', 'grin', 'mad', 'laugh'])
def dollr(e, talk): return look_left(doll(e, talk, '#ffe0e8', '#b81a30', '#ffd9c8', '#f0b840', 11))
@cast('dollb', ['smile', 'grin', 'mad', 'laugh'])
def dollb(e, talk): return look_left(doll(e, talk, '#f03a4a', '#221a34', '#f04454', '#b0182c', 12))

@cast('amblico', ['calm', 'smirk', 'sad', 'angry', 'smile'])
def amblico(e, talk):
    r = random.Random(4); m = dict(MAN, face=skull(1, 7, 2), skin='#f6e4ee', sk2='#cfb0d0', sk3='#7d5292', blush='#d86a9a', white='#fdf8ff', ew=31, eh=20, ir=15.5, slant=5, lash='#2a1240', lw=6.5, wing=.18, iris=('#3a1070', '#9a3ad8', '#f4a8ff'), brow='#8a78ac', bw=7, mw=19, lip='#b0607e', lipi='#5a2048', lipo=.45, undero=.32)
    if e.get('fire'): m.update(iris=('#3a0a04', '#c8400c', '#ffb040'))      # after the credits (heir.py)
    hair, back = ('#5c4c88', '#a898d0', '#d8ccf2', '#ffffff'), ('#352a5c', '#6a5a9a', '#9484c0', '#c4b8e6')
    o = medallion(lambda i: line('M282,128 Q300,108 318,128 Q300,146 282,128', '#d88aff', 2) + (ell(300, 128, 5, 5, '#d88aff') if i % 2 else line('M294,122 L306,134 M306,122 L294,134', '#d88aff', 2)), 14, '#241040')   # eyes: one true, one false
    o += fan([(260, 150), (150, 200), (196, 340), (150, 470)], [(320, 180), (240, 270), (250, 380), (228, 480)], 6, 44, back, r) + fan([(380, 180), (440, 260), (410, 360), (436, 460)], [(350, 200), (396, 300), (376, 380), (396, 470)], 3, 36, back, r) + neck(m, 4)
    o += cloth('M250,520 L300,600 L352,520 L380,700 H220Z', '#efe6f6', '#b8a4cc') + cloth('M232,470 C170,510 110,524 84,574 L58,700 H286 C270,620 252,560 232,470Z', '#5a2a94', '#2c1254', 'M84,574 C112,600 122,650 124,700 H58Z') + cloth('M372,474 C430,510 490,524 514,572 L542,700 H312 C336,620 358,560 372,474Z', '#48207c', '#210c42', 'M440,520 C480,530 520,570 542,700 H450Z')
    o += cloth('M244,404 C214,410 196,440 196,486 C220,520 262,548 296,600 C292,540 268,470 244,404Z', '#6e36b0', '#38186a') + cloth('M356,416 C388,420 406,448 406,490 C380,522 340,550 300,600 C310,540 334,476 356,416Z', '#54248e', '#28104e') + braid('M244,404 C268,470 292,540 296,600', 4, '#c79aff') + braid('M356,416 C334,476 310,540 300,600', 4, '#c79aff') + gem(299, 606, 8, 10, '#d050ff')
    h = head(m, e, talk) + fan([(296, 126), (204, 108), (176, 190), (194, 322)], [(296, 134), (264, 142), (222, 200), (216, 296)], 6, 34, hair, r) + fan([(296, 126), (400, 104), (438, 206), (410, 350)], [(296, 134), (370, 150), (398, 200), (402, 300)], 5, 30, hair, r)
    for p, w in (([(294, 132), (262, 172), (238, 222), (232, 296)], 28), ([(296, 132), (278, 180), (270, 230), (252, 284)], 24), ([(298, 132), (296, 180), (300, 230), (286, 280)], 22), ([(300, 130), (372, 166), (404, 260), (352, 398)], 40), ([(300, 130), (350, 170), (384, 250), (340, 356)], 34), ([(300, 132), (326, 178), (352, 232), (330, 312)], 28), ([(286, 126), (206, 124), (184, 210), (194, 300), (200, 360), (220, 392), (196, 446)], 26), ([(306, 126), (404, 122), (426, 220), (414, 310), (408, 370), (392, 400), (420, 450)], 24)): h += rib(p, w, hair, r)
    return look_left(o + turn(4, 300, 430, h))

@cast('king', ['calm', 'smirk', 'smile', 'cold', 'surprised', 'pain'])
def king(e, talk, crowned=True):
    r = random.Random(6); hair, back = ('#3a3440', '#7a7480', '#b4aeb8', '#f4f0f4'), ('#26222e', '#544e5c', '#847e8c', '#b4aeba'); beard = ''
    for i in sorted(range(15), key=lambda i: -abs(i - 7)):
        t = i / 14; x = 212 + 178 * t; b = math.sin(math.pi * t); beard += rib([(x, 336 + 84 * b ** .8), (x + (312 - x) * .02 - 6 * (1 - 2 * t), 400 + 34 * b), (x + (312 - x) * .45, 446 + 26 * b), (314 + (x - 314) * .22, 486 + 44 * b)], 25, hair, r, 'leaf')
    lip = rib([(320, 382), (300, 380), (270, 388), (252, 418)], 15, hair, r) + rib([(322, 382), (340, 380), (358, 388), (370, 414)], 13, hair, r)
    m = dict(MAN, face=skull(8, 6, 10), skin='#e8b48a', sk2='#c4835c', sk3='#7e4230', blush='#d8603c', ew=28, eh=16, ir=13, lash='#2a1614', iris=('#3a2008', '#9a6420', '#f0c060'), brow='#5e5862', bw=11, bu=13, mw=19, my=404, lip='#a8503e', lipi='#4a1a18', lipo=.5, undero=.34, under='M196,150 H404 V244 C340,226 260,230 212,290Z', beard=beard, lip_over=lip,
        marks=''.join(brush(p, 2, '#9a5640', .5) for p in ([(230, 338), (236, 344), (242, 348), (250, 350)], [(228, 330), (232, 334), (236, 336), (240, 337)], [(290, 366), (282, 374), (276, 382), (274, 390)], [(276, 258), (296, 253), (330, 253), (352, 258)])))
    o = medallion(lambda i: fill('M300,150 L291,122 L300,102 L309,122Z', '#e2b04e' if i % 2 else '#c23a2a') + line('M300,150 L291,122 L300,102 L309,122Z', '#5e3a12', 1.6), 20, '#3a0e1e')      # what he wants to be
    o += fan([(230, 180), (160, 260), (196, 380), (150, 520)], [(300, 200), (230, 290), (250, 400), (220, 540)], 6, 46, back, r) + fan([(390, 180), (440, 260), (410, 380), (452, 510)], [(360, 200), (396, 300), (380, 400), (400, 530)], 3, 42, back, r) + neck(m, 10)
    o += cloth('M56,700 L78,590 C110,530 180,506 236,474 L300,560 L366,476 C430,506 494,530 520,588 L544,700Z', '#b01e2e', '#5e0c20', 'M430,520 C480,540 530,600 544,700 H440Z') + cloth('M236,470 C170,492 104,520 78,580 C120,620 190,622 250,596 L300,700 L352,596 C410,622 480,618 522,578 C492,520 430,492 366,472 L300,560Z', '#fbf4ea', '#cdbdb8')
    for x, y in ((130, 566), (164, 590), (176, 540), (212, 574), (220, 520), (256, 562), (276, 612), (326, 612), (346, 562), (384, 522), (392, 574), (428, 542), (438, 590), (474, 566)): o += fill(f'M{x},{y-9} C{x+5},{y} {x+4},{y+7} {x},{y+10} C{x-4},{y+7} {x-5},{y} {x},{y-9}Z', '#241a28')
    h = fan([(270, 186), (200, 200), (184, 270), (196, 340), (204, 400), (222, 430), (186, 480)], [(290, 196), (236, 210), (214, 260), (212, 330), (214, 380), (236, 410), (220, 460)], 4, 26, hair, r) + head(m, e, talk) + fan([(300, 176), (220, 180), (196, 240), (200, 330)], [(300, 184), (258, 192), (226, 226), (216, 310)], 4, 26, hair, r) + fan([(320, 176), (390, 180), (410, 240), (404, 340)], [(320, 184), (366, 190), (390, 226), (396, 310)], 3, 22, hair, r)
    if not crowned:      # it is on the ground: his own head, and what a crown leaves of somebody's hair
        h += fill('M196,300 C176,176 226,124 306,122 C388,124 432,176 410,300 C404,240 384,196 312,186 C240,196 208,240 196,300Z', hair[0]) + fan([(300, 136), (236, 134), (190, 184), (192, 292)], [(312, 150), (268, 160), (226, 196), (210, 280)], 7, 27, hair, r) + fan([(308, 136), (376, 134), (420, 184), (412, 286)], [(306, 150), (346, 160), (386, 196), (398, 274)], 6, 27, hair, r) + rib([(300, 140), (282, 176), (262, 196), (250, 232)], 15, hair, r) + rib([(310, 140), (330, 170), (352, 192), (362, 222)], 14, hair, r)
        return look_left(o + turn(2, 300, 430, h))
    c = 'M204,206 L186,118 L238,158 L262,92 L306,150 L350,88 L372,154 L418,112 L402,200 C352,222 254,226 204,206Z'; h += cloth(c, '#f0bc48', '#a8661c', 'M306,150 L350,88 L372,154 L418,112 L402,200 C370,214 330,219 306,219Z', 3) + braid('M206,198 C256,216 350,212 400,192', 5) + ''.join(gem(x, y, 5, 6, q) for x, y, q in ((238, 196, '#3a8fe0'), (306, 200, '#e02a3a'), (366, 192, '#3a8fe0'))) + ''.join(ell(x, y, 8, 8, '#5e3a12') + ell(x, y, 6, 6, '#e02a3a') + ell(x - 2, y - 2, 2, 2, '#fff') for x, y in ((186, 118), (262, 92), (350, 88), (418, 112)))
    return look_left(o + turn(2, 300, 430, h))
cast('kingbare', ['calm', 'smirk', 'smile', 'cold', 'surprised', 'pain'])(lambda e, talk: king(e, talk, False))      # once his crown has fallen (after.cpp)

@cast('seam', ['still', 'fast'])
def seam(e, talk):
    r = random.Random(8); dial = lambda x, y, a, b: ''.join(line(f'M{x+a*.62*math.sin(i*math.pi/6):.1f},{y-b*.62*math.cos(i*math.pi/6):.1f} L{x+a*.88*math.sin(i*math.pi/6):.1f},{y-b*.88*math.cos(i*math.pi/6):.1f}', '#4a2a08', 1.6) for i in range(12))
    m = dict(WOMAN, face=skull(2, -2, 2), skin='#fdf3ea', sk2='#e0c8c0', sk3='#9a6a70', blush='#f0705e', ir=19, eh=26, lash='#3a1a20', iris=('#8a5008', '#e8a424', '#ffeea0'), dial=dial, brow='#a83a30', bw=4.5, my=394, mw=17, lip='#c8283a', lipi='#6a1024', lipo=.95,
        marks=line('M362,262 L352,274 L360,282 L350,296', '#8a6a70', 1.8) + line('M352,274 L343,277', '#8a6a70', 1.4) + ''.join(line(d, '#8a5a62', 1.8) for d in ('M300,398 C299,410 300,420 302,430', 'M337,396 C339,408 337,418 334,426')) + ''.join(line(f'M{230+i*7},{370+i*4} l5,-7', '#c8283a', 1.8) for i in range(4)))
    hair, plush, brass = ('#5a240c', '#b85a24', '#f0a04c', '#ffe6b0'), ('#5a0818', '#a81830', '#d83a48', '#ff9a94'), '#c8903a'
    def tooth(i): return line('M300,146 V112', '#e8b04a', 1.8) + ell(300, 126, 4, 9, '#c23040') if i % 2 else fill('M292,112 L294,98 H306 L308,112Z', GOLD)
    o = medallion(tooth, 24, '#2c1420') + fan([(240, 200), (180, 260), (190, 360), (190, 440)], [(320, 200), (260, 280), (256, 380), (250, 440)], 5, 44, hair, r) + fan([(390, 200), (424, 270), (410, 360), (412, 430)], [(360, 200), (396, 290), (380, 380), (376, 430)], 3, 36, hair, r)
    for i in range(6): y = 432 + i * 14; w = 40 + abs(i - 2) * 2 + (8 if i > 3 else 0); o += f'<rect x="{302-w}" y="{y}" width="{2*w}" height="13" rx="6.5" fill="{brass}" stroke="#4a2a10" stroke-width="2"/>' + line(f'M{302-w+8},{y+4} H{302}', '#ffe9a8', 2.4)
    o += cloth('M248,510 C180,520 110,536 84,586 L58,700 H542 L520,588 C494,538 430,522 356,510 C330,524 274,524 248,510Z', brass, '#6e4014', 'M400,520 C470,530 520,570 542,700 H430Z', 3) + ''.join(ell(x, 566, 26, 26, '#4a2a10') + ell(x, 566, 23, 23, '#e0ae58') + line(f'M{x-11},566 H{x+11}', '#4a2a10', 5) for x in (112, 490))
    o += ''.join(turn(i * 30, 302, 640, f'<rect x="295" y="574" width="14" height="22" fill="#8a5420" stroke="#4a2a10" stroke-width="2"/>') for i in range(12)) + ell(302, 640, 52, 52, '#4a2a10') + ell(302, 640, 48, 48, '#8a5420') + ell(302, 640, 30, 30, '#ff8a3a') + ell(302, 640, 18, 18, '#ffe6a0')
    h = head(m, e, talk) + fan([(300, 176), (214, 180), (186, 250), (200, 340), (206, 380), (226, 398), (244, 392)], [(300, 184), (250, 192), (222, 240), (216, 310), (212, 350), (222, 376), (234, 380)], 4, 26, hair, r) + fan([(320, 176), (400, 180), (424, 250), (408, 330), (404, 370), (392, 392), (376, 388)], [(320, 184), (366, 192), (392, 236), (400, 300), (400, 340), (394, 366), (384, 372)], 3, 22, hair, r)
    dome = 'M196,222 C180,140 230,102 304,102 C378,102 424,140 412,214 C360,238 250,244 196,222Z'; u = new(); h += cloth(dome, '#d02840', '#6a0c24', '', 3) + f'<clipPath id="{u}"><path d="{dome}"/></clipPath><g clip-path="url(#{u})">' + fan([(306, 96), (180, 100), (170, 190), (190, 240)], [(306, 96), (430, 100), (436, 180), (420, 236)], 9, 46, plush, r, 'leaf') + '</g>' + line(dome, '#3a0818', 2.6) + braid('M194,216 C250,238 360,232 414,208', 8, '#f6ead8')
    for x, y, a, q in ((212, 116, -34, '#7fd0ff'), (254, 84, -14, '#ffffff'), (306, 72, 3, '#ffd25e'), (360, 84, 16, '#7fd0ff'), (402, 118, 36, '#ffffff')): h += turn(a, x, y, line(f'M{x},{y+40} V{y}', '#4a3a50', 4.5) + line(f'M{x},{y+40} V{y}', '#e8e4f0', 2.4) + ell(x, y - 4, 9, 9, '#2a1a34') + ell(x, y - 4, 7, 7, q) + ell(x - 2, y - 6, 2.2, 2.2, '#fff'))   # she wears her pincushion
    return look_left(o + h)

@cast('mad', ['calm', 'grin', 'mad', 'surprised', 'pain'])
def mad(e, talk):
    r = random.Random(12); hair = ('#6a6c86', '#b4b8cc', '#e2e4f0', '#ffffff'); e = dict(e, blush=0); rim = '#b98a42'
    GR = 54; glass = ''.join(ell(x, 318, a, GR, '#8affc8', 'opacity=".13"') + f'<ellipse cx="{x}" cy="318" rx="{a-6}" ry="{GR-6}" fill="none" stroke="#ffffff" stroke-width="3" opacity=".35"/>' + line(f'M{x-a*.62:.0f},{294} C{x-a*.40:.0f},{278} {x-a*.12:.0f},{272} {x+a*.12:.0f},{273}', '#ffffff', 6, 'opacity=".75"') + f'<ellipse cx="{x}" cy="318" rx="{a+2}" ry="{GR+2}" fill="none" stroke="#4a2a10" stroke-width="13"/><ellipse cx="{x}" cy="318" rx="{a+2}" ry="{GR+2}" fill="none" stroke="{rim}" stroke-width="9"/><ellipse cx="{x}" cy="317" rx="{a+2}" ry="{GR+2}" fill="none" stroke="#ffe6a8" stroke-width="1.8"/>' for x, a in ((254, 50), (363, 43))) + line('M306,310 C311,303 314,303 318,310', '#4a2a10', 10) + line('M306,310 C311,303 314,303 318,310', rim, 6) + line('M200,312 L188,302', '#2a2c36', 12) + line('M408,312 L414,306', '#2a2c36', 9)     # magnifying glasses: his eyes are as big as what he looks at
    tash = ''.join(rib([(324 + q * 2, 382 + i * 4), (324 + q * (30 + 4 * i), 372 + i * 9), (324 + q * (60 - 2 * i) * k, 398 + i * 7), (324 + q * (84 - 13 * i) * k, 384 + i * 12)], 20, hair, r) for q, k in ((-1, 1), (1, .74)) for i in (2, 1, 0))
    m = dict(MAN, face=skull(-5, 16, -4), skin='#f0dcc0', sk2='#cfb094', sk3='#8a6456', blush='#e0a080', nx=254, fx=363, ew=40, eh=35, ir=20, iris=('#0e3a2c', '#2aa878', '#b8ffd8'), lash='#241c22', lw=5, brow='#d2d6e4', bw=15, bu=25, my=424, mx=320, mw=22, lip='#a8605a', lipi='#4a1a22', lipo=.25, undero=.20, under='M196,150 H404 V214 C330,196 270,210 232,250 L196,290Z', lip_over=tash + glass,
        marks=''.join(brush(p, 2.2, '#8a6456', .5) for p in ([(276, 236), (298, 230), (330, 230), (352, 236)], [(282, 222), (300, 217), (330, 217), (346, 222)], [(284, 372), (276, 384), (272, 396), (274, 408)], [(366, 372), (371, 384), (372, 394), (369, 404)])))
    def atom(i): return ell(300, 126, 4, 4, '#8affc8') + ''.join(turn(a, 300, 126, f'<ellipse cx="300" cy="126" rx="19" ry="7" fill="none" stroke="#6ad8a8" stroke-width="1.6"/>') for a in (0, 60, 120)) if i % 2 else line('M306,104 L294,124 H305 L294,148', '#e8c060', 2.6)
    o = medallion(atom, 14, '#10302c', '#c8d8d0') + neck(m, 2)
    o += cloth('M246,470 C176,508 112,520 84,574 L58,700 H542 L516,576 C490,524 428,508 356,470 L300,560Z', '#f6f8f4', '#b4c0c6', 'M430,516 C480,530 524,574 542,700 H440Z') + cloth('M262,474 L300,560 L344,474 L356,520 L322,700 H282 L246,520Z', '#dfe6ee', '#a4b0c0') + cloth('M288,520 L312,520 L320,546 L310,700 H290 L280,546Z', '#8a2438', '#4a1020')
    o += cloth('M246,466 C216,492 204,520 214,552 L286,640 C284,580 270,520 246,466Z', '#ffffff', '#c2ccd2') + cloth('M356,466 C386,492 398,520 388,552 L314,640 C318,580 332,520 356,466Z', '#eef2f0', '#aab6be')
    for x, c in ((438, '#58f0a0'), (456, '#f0a050'), (474, '#7ab8ff')): o += f'<rect x="{x-6}" y="556" width="12" height="42" rx="5" fill="{c}" stroke="#23262e" stroke-width="2"/>' + f'<rect x="{x-7}" y="548" width="14" height="10" fill="#23262e"/>'
    o += cloth('M420,582 H492 L488,632 H424Z', '#e8eeec', '#b0bcc4')
    back = ''
    for i in range(15): a = math.radians(-128 + i * 18.3); R = 122 + 34 * (i % 3) - 10 * (i % 2); x0, y0 = 302 + 62 * math.sin(a), 214 - 62 * math.cos(a); x1, y1 = 302 + R * math.sin(a), 222 - R * .92 * math.cos(a); k = 16 * (1 if i % 2 else -1); back += rib([(x0, y0), (x0 * .6 + x1 * .4 + k, y0 * .6 + y1 * .4), (x0 * .25 + x1 * .75 - k, y0 * .25 + y1 * .75), (x1, y1)], 46, hair, r)
    h = back + head(m, e, talk)
    for i in range(9): a = math.radians(-70 + i * 17); x0, y0 = 304 + 84 * math.sin(a), 232 - 56 * math.cos(a); x1, y1 = 304 + 128 * math.sin(a), 210 - 104 * math.cos(a); k = 12 * (1 if i % 2 else -1); h += rib([(x0, y0), (x0 + (x1 - x0) * .3 + k, y0 + (y1 - y0) * .3), (x0 + (x1 - x0) * .7 - k, y0 + (y1 - y0) * .7), (x1, y1)], 30, hair, r)
    for x, s_ in ((210, -1), (396, 1)): h += rib([(x, 262), (x + s_ * 14, 290), (x + s_ * 6, 330), (x + s_ * 30, 366)], 26, hair, r)
    return look_left(o + turn(3, 300, 430, h))

def real(f, e, talk):
    REAL[0] = 1
    try: return f(e, talk, True)
    finally: REAL[0] = 0
@cast('gown', ['calm', 'worried', 'sad', 'surprised', 'determined', 'doubt', 'smile', 'shut'])
def gown(e, talk): return real(clare, e, talk)
@cast('wheel', ['calm', 'sad', 'smile', 'surprised', 'tired', 'cold', 'pain', 'shy'])
def wheel(e, talk): return real(desiris, e, talk)
@cast('wheelg', ['calm', 'sad', 'smile', 'surprised', 'tired', 'cold', 'pain', 'shy'])
def wheelg(e, talk):
    """the same, with what she had ordered at the optician's (the user's idea): thin, dark, turned up a little at the corners; both glasses LEVEL, and the bridge ON HER NOSE, which is not halfway between her eyes: her head is a little turned, so the far glass is the narrow one (the user saw both at once)"""
    o = ''
    for q, x, y, w, h in ((-1, 236, 322, 32, 28), (1, 321, 322, 38, 28.5)):
        a = x + q * w; b = x - q * w; d = f'M{b},{y-8} C{b},{y-h+2} {x-q*w*.4:.0f},{y-h} {x+q*w*.35:.0f},{y-h-2} C{x+q*w*.8:.0f},{y-h-4} {a+q*3},{y-h-3} {a+q*5},{y-h+5} C{a+q*3},{y+4} {x+q*w*.7:.0f},{y+h} {x},{y+h} C{x-q*w*.7:.0f},{y+h} {b},{y+14} {b},{y-8}Z'
        o += fill(d, '#dcecf8', 'opacity=".12"') + fill(f'M{x-w*.5:.0f},{y-h*.7:.0f} L{x-w*.05:.0f},{y-h*.75:.0f} L{x-w*.45:.0f},{y+h*.6:.0f} L{x-w*.78:.0f},{y+h*.2:.0f}Z', '#ffffff', 'opacity=".20"') + line(d, '#000000', 5, 'opacity=".16" transform="translate(1,5)" ' + soft(3)) + line(d, '#25304c', 5.4) + line(d, '#8ca0d0', 1.3, 'opacity=".75" transform="translate(-.6,-1.2)"')
    bridge = 'M267,317 Q275,309 283,317'; return real(desiris, e, talk) + o + line(bridge, '#25304c', 5) + line(bridge, '#8ca0d0', 1.2, 'opacity=".75" transform="translate(0,-1.2)"') + line('M362,297 L368,298', '#25304c', 5)
# A WHOLE LIFE (docs/specs/a-whole-life.md): the same two, in their own clothes, some months later; grown women; very old. Their bodies: `CLA`, `DEB` in tools/bake/bake.cpp (the same colours).
def own_(c, d, inside, edge, scarf=None, buttons=0):
    def f(w): o = ('' if w else fill('M350,462 L384,484 L352,540 L322,556 L316,524Z', '#e8bf9f')) + folk.shirt(inside, edge) + folk.coat('', '', c, d, w) + folk.folds(c) + (folk.muffler(scarf) if scarf else folk.collar(inside, edge)); return o + ''.join(ell(318 - i, 604 + i * 38, 4.4, 4.4, '#b08a4a') for i in range(buttons))
    return f
RED_, PALE_ = (('#561409', '#a02c12', '#d2542a', '#f0a070'), ('#3a0e08', '#6e1c0e', '#a03a1a', '#c86838')), (('#7c8094', '#bcc0d0', '#e0e2ec', '#ffffff'), ('#5a5e74', '#8c90a6', '#b4b8ca', '#dcdfea'))
WHITE_ = (('#a09e9a', '#d4d2ce', '#f0efec', '#ffffff'), ('#6a6764', '#94918c', '#bab7b2', '#dedbd6')); DARKER = (('#4a1008', '#8c2610', '#ba4822', '#e09064'), ('#300b06', '#5c170c', '#8a3216', '#b05a30')); ASH = (('#746e66', '#b0a898', '#d6cebe', '#fbf6ea'), ('#544f48', '#827a6c', '#aca290', '#d2c8b6'))
OLD = dict(sk2='#cfa68e', lip='#a8625c', brow='#a49e96', freckles=60, eh=12.5, ew=28, lash='#6a5a54', lipo=.4)
HERS = dict(cla1=(RED_, 0, 0, {}, own_('#4a6e9c', '#22385a', '#f0ece0', '#bcb6a4')), cla2=(DARKER, 1, .28, {}, own_('#3a4866', '#1a2136', '#c8ccd4', '#8a90a0', '#b03a30')), cla3=(WHITE_, 2, 1.9, dict(OLD), own_('#56708c', '#2c3e54', '#e6dcc8', '#b4a88e', None, 3)),
            deb1=(PALE_, 0, 0, {}, own_('#8f86b8', '#4e4874', '#f2efe6', '#bcb8aa')), deb2=(ASH, 1, .28, {}, own_('#23605e', '#0e302f', '#e8dcc4', '#b4a686')), deb3=(WHITE_, 2, 1.9, dict(sk2='#c8aea6', lip='#9c6260', brow='#aeaaa4', eh=11.5, ew=27, lash='#6a5e62', lipo=.4), own_('#5c5670', '#302c40', '#c9b8a0', '#8e7e68', '#c9b8a0')))
def older(n, f):
    pal, cut, years, m, wear = HERS[n]
    def g(e, talk):
        LIFE[0] = dict(hair=pal[0], back=pal[1], cut=cut, age=years, m=m, wear=wear)
        try: return f(e, talk)
        finally: LIFE[0] = None
    return g
HERS.update({n_.replace('deb', 'debn'): HERS[n_] for n_ in ('deb1', 'deb2', 'deb3')})      # she never went to fetch her glasses
# on the first mornings they still go through the town as they did before: all the faces of `gown` and of `wheel` are needed
LOOKS = dict(cla1=['calm', 'worried', 'sad', 'surprised', 'determined', 'doubt', 'smile', 'shut'], deb1=['calm', 'sad', 'smile', 'surprised', 'tired', 'cold', 'pain', 'shy']); LOOKS['debn1'] = LOOKS['deb1']
for n_ in HERS: cast(n_, LOOKS.get(n_) or (['calm', 'smile', 'sad', 'surprised', 'worried', 'shut'] if n_[0] == 'c' else ['calm', 'smile', 'sad', 'surprised', 'tired', 'shy']))(older(n_, gown if n_[0] == 'c' else wheel if n_[3] == 'n' else wheelg))
MODERN += list(HERS)
@cast('guard', ['calm', 'pain'])
def guard(e, talk):
    hurt = e['crease'] > .5; glow = '#ffb84a' if not hurt else '#ff8a5a'; body = 'M300,150 C392,150 418,230 414,300 C410,376 372,430 300,434 C228,430 190,376 186,300 C182,230 208,150 300,150Z'; u, g = new(), new()
    o = medallion(lambda i: line('M300,146 V108 M292,116 L300,106 L308,116', '#ffb84a', 2), 16, '#241c3c') + cloth('M240,440 C170,500 110,520 82,574 L58,700 H542 L520,578 C492,524 430,500 360,440Z', '#474264', '#211d38', 'M400,500 C470,520 520,560 542,700 H430Z')
    for s in (-1, 1): o += cloth(f'M{300+s*110},506 C{300+s*160},500 {300+s*216},530 {300+s*228},580 C{300+s*190},586 {300+s*140},570 {300+s*110},506Z', '#e0b04a', '#8a5a1c') + ''.join(line(f'M{300+s*(134+i*14)},{572+i*2} v26', '#e0b04a', 5) for i in range(7))
    o += cloth('M246,430 H354 L366,500 C330,520 270,520 234,500Z', '#332e50', '#191430') + line('M300,512 V700', '#191430', 2.4) + ''.join(gem(318, y, 4, 4, '#e0b04a') for y in (550, 590, 630))
    o += f'<defs><radialGradient id="{g}" cx=".5" cy=".55" r=".6"><stop offset="0" stop-color="#fff6c0"/><stop offset=".45" stop-color="{glow}"/><stop offset="1" stop-color="#b8461a"/></radialGradient></defs><clipPath id="{u}"><path d="{body}"/></clipPath>' + fill(body, f'url(#{g})') + f'<g clip-path="url(#{u})">'
    for i in range(12): y = 160 + i * 25; o += line(f'M170,{y} Q300,{y+16} 430,{y}', '#8a3410', 2.2, 'opacity=".75"') + line(f'M170,{y+3} Q300,{y+19} 430,{y+3}', '#fff0b0', 1, 'opacity=".5"')
    o += fill(body, 'url(#satin)', 'opacity=".4"') + '</g>' + line(body, '#4a1a10', 3)
    up = 1 if e['open'] > .06 else .12
    for s, x in ((-1, 262), (1, 352)):                    # cut in the paper
        k = 1 if s < 0 else .85; a, b = (-14, 6) if not hurt else (6, -10); d = f'M{x-s*30*k},{316+a*-s*0+(-a if False else 0)} C{x-s*18*k},{316-24*up+a*.4} {x+s*16*k},{316-30*up-b} {x+s*32*k},{308-b} C{x+s*26*k},{316+20*up} {x-s*14*k},{316+22*up} {x-s*30*k},316Z'; o += fill(d, '#3a0e10') + (ell(x + 6, 316, 5, 6, '#fff2a0') if up == 1 else '')
    mo = 12 if talk else 3; z = [(262 + i * 14, (392 if hurt else 384) + (7 if i % 2 else 0)) for i in range(8)]; o += fill(P(z + [(x, y + mo + 5) for x, y in z][::-1]), '#3a0e10')
    return look_left(o + cloth('M246,168 C250,132 270,122 300,122 C330,122 350,132 354,168 C320,178 280,178 246,168Z', '#332e50', '#191430') + line('M300,122 a11,13 0 1,1 .1,0', '#e0b04a', 4.5) + cloth('M244,424 C280,436 320,436 356,424 L350,444 C320,452 280,452 250,444Z', '#332e50', '#191430'))

@cast('cat', ['calm', 'smug', 'angry', 'surprised', 'sad', 'cold'])
def cat(e, talk):
    r = random.Random(21); fur = ('#a8937c', '#e2d2b8', '#f6ecd8', '#ffffff'); grey = ('#4a3e3a', '#7c6a5c', '#a8947f', '#d8c8b0'); e = dict(e, crease=0, sweat=0, blush=0)
    m = dict(WOMAN, nx=236, fx=368, ey=318, ew=46, eh=30, ir=27, slant=15, lw=8.5, wing=.42, slit=1, iris=('#0c4a44', '#2fbf9a', '#c8ffd8'), lash='#2a1e22', white='#d8f6dc', sk3='#8a7464', brow='#5a4a42', bw=7, bu=20)
    def paw(i): return ell(300, 128, 10, 8, '#f6b26a') + ''.join(ell(300 + x, y, 3.8, 4.8, '#f6b26a') for x, y in ((-12, 117), (-4.5, 111), (4.5, 111), (12, 117))) if i % 2 else line('M300,104 a12,12 0 1,1 -.1,0 M292,108 a12,12 0 0,1 16,16 M290,118 a12,12 0 0,1 20,-6', '#d8604a', 2.4)
    o = medallion(paw, 14, '#2c2348', '#f0a860')
    for i in range(13): t = i / 12; o += rib([(190 + t * 220, 440), (170 + t * 260, 500), (150 + t * 300, 560), (116 + t * 368, 690 + 24 * math.sin(i * 2.1))], 58, fur if 2 < i < 10 else grey, r)
    for i in range(9): t = i / 8 - .5; o += rib([(300 + t * 130, 452), (300 + t * 170, 500), (300 + t * 120, 560), (300 + t * 60 + 8 * (i % 2), 636 - 90 * abs(t))], 40, fur, r)
    o += cloth('M206,424 C240,468 360,468 396,424 L408,456 C360,506 240,506 194,456Z', '#3c4c9c', '#222c62') + braid('M196,456 C240,504 360,504 406,456', 5) + gem(302, 500, 19, 19, '#f0c050') + line('M288,504 H316 M302,504 V516', '#5e3a12', 3)
    flat = 0                                                     # only what lies under FACE_TOP may move: the ears stay up
    for q, x, k in ((-1, 212, 1), (1, 392, .92)):               
        tx, ty = x + q * (10 + 62 * flat), 116 + 84 * flat; a, b = (x - q * 58 * k, 226), (x + q * 26 * k, 288); o += cloth(f'M{a[0]},{a[1]} C{a[0]+q*14},{a[1]-50} {tx-q*22},{ty+30} {tx},{ty} C{tx+q*22},{ty+50} {b[0]+q*12},{b[1]-70} {b[0]},{b[1]}Z', '#8a7868', '#54463e') + fill(f'M{a[0]+q*16},{a[1]+14} C{a[0]+q*24},{a[1]-20} {tx-q*12},{ty+50} {tx},{ty+30} C{tx+q*10},{ty+70} {b[0]-q*4},{b[1]-60} {b[0]-q*10},{b[1]-20}Z', '#e8a8a0') + ''.join(rib([(a[0] + q * (18 + j * 9), a[1] + 22), (a[0] + q * (20 + j * 9), a[1] - 6), (tx - q * (14 - j * 5), ty + 80), (tx - q * (6 - j * 4), ty + 54 + j * 6)], 9, fur, r) for j in range(4))
    d = 'M304,196 C376,196 422,236 436,300 C452,330 464,352 458,378 C436,424 376,442 304,442 C232,442 172,424 150,378 C144,352 156,330 172,300 C186,236 232,196 304,196Z'; u = new(); o += ''.join(rib([(304 + q * 112, 326 + i * 15), (304 + q * 150, 336 + i * 17), (304 + q * 176, 350 + i * 18), (304 + q * (206 - i * 13), 350 + i * 26)], 32, fur, r) for q in (-1, 1) for i in range(5))
    o += fill(d, '#f2e6d2') + f'<clipPath id="{u}"><path d="{d}"/></clipPath><g clip-path="url(#{u})">' + fill(d, 'url(#satin)', 'opacity=".5"') + line('M176,300 C180,390 226,436 304,444', '#a8937c', 44, 'opacity=".45" ' + soft(14))
    for i in range(17): t = i / 16; x = 172 + t * 264; o += rib([(304 + (x - 304) * .35, 190), (304 + (x - 304) * .7, 206), (x, 226 + 30 * abs(t - .5)), (304 + (x - 304) * 1.02, 292 - 74 * (1 - abs(2 * t - 1)) + 10 * (i % 2))], 34, grey, r)
    o += ''.join(brush([(304 + q * 7, 214), (304 + q * 9, 232), (304 + q * 8, 246), (304 + q * 4, 262)], 8, '#3a2e2c', .4) for q in (-2.6, 0, 2.6)) + '</g>' + line(d, '#4a3a3a', 2.6, 'opacity=".8"')
    o += ell(286, 388, 34, 25, '#fffaf0') + ell(330, 388, 31, 24, '#fffaf0') + ell(308, 412, 22, 15, '#fffaf0') + line('M254,396 C262,414 280,416 290,410 M362,394 C354,412 338,416 328,410', '#c8b49a', 2)
    o += ''.join(line(f'M{x+q*18},{y} C{x+q*70},{y-8+j*9} {x+q*104},{y-14+j*17} {x+q*140},{y-6+j*24}', '#fffdf6', 2.4, 'opacity=".9"') for q, x in ((-1, 280), (1, 336)) for j, y in enumerate((380, 388, 396)))
    o += eye(m, 0, e) + eye(m, 1, e); k = e['curl'] if e['mouth'] != 'grit' else -.6; wide = talk or e['mouth'] in ('o', 'grit')
    if wide: h = 26 if talk else 17; o += fill(f'M{284},{396} C{294},{402} {322},{402} {334},{396} C{332},{402+h} {318},{408+h} {308},{408+h} C{298},{408+h} {286},{402+h} {284},{396}Z', '#5c1428') + ell(308, 403 + h, 13, 6, '#e88a92') + ''.join(fill(f'M{x},{399} l8,0 l-4,{12}Z', '#ffffff') for x in (290, 320))
    o += line(f'M308,378 V392 M308,392 C{304},{402+k*3} {284},{404} {270},{396-k*9} M308,392 C{314},{402+k*3} {332},{404} {346},{395-k*9}', '#5a3a3a', 3.4)
    o += fill('M292,366 C298,361 320,361 325,366 C324,376 314,382 308,383 C302,382 293,376 292,366Z', '#e08a88') + line('M292,366 C298,361 320,361 325,366 C324,376 314,382 308,383 C302,382 293,376 292,366Z', '#7a3a40', 2) + ell(302, 367, 5, 2.4, '#ffffff', 'opacity=".7"')
    return look_left(o + ''.join(ell(x + q * j * 9, y + (j % 2) * 7, 1.6, 1.6, '#8a7464') for q, x, y in ((-1, 280, 384), (1, 336, 384)) for j in range(3)))
@cast('man', ['smirk', 'cold', 'surprised', 'doubt', 'smile'])
def man(e, talk):
    """he looks like the villain of the story, and believes it: the only true sign is the clasp of his cape, a cat's paw"""
    r = random.Random(5); hair, back, white = ('#07060f', '#1b1a30', '#3f4274', '#a9b8f4'), ('#04040a', '#100f1e', '#25264a', '#4c5088'), ('#8a8294', '#d8d0d8', '#f6f0f0', '#ffffff')
    m = dict(MAN, face=skull(3, 19, 1), skin='#f8e2d6', sk2='#d2aaac', sk3='#7c465e', blush='#b87a90', white='#fff6f4', ew=32, eh=14.5, ir=12.5, slant=11, lash='#160a18', lw=6.5, wing=.20, iris=('#4a0416', '#d4183a', '#ffa070'), brow='#17131f', bw=10.5, bu=10, my=411, mw=24, lip='#a05a62', lipi='#4a1424', lipo=.26, undero=.40,
        marks=brush([(236, 366), (246, 384), (262, 402), (280, 414)], 7, '#7c465e', .4, .1, 'opacity=".28" ' + soft(5)) + brush([(384, 358), (378, 374), (368, 390), (354, 404)], 7, '#7c465e', .4, .1, 'opacity=".28" ' + soft(5)) + brush([(322, 300), (318, 318), (318, 332), (324, 344)], 2.2, '#7c465e', .5, .1, 'opacity=".45"'))   # hollow cheeks, a straight nose
    o = medallion(lambda i: line('M288,140 C284,122 296,118 300,104 C304,118 318,122 312,140 C308,148 292,148 288,140', '#ff8a5a', 2) + ell(300, 137, 3, 5, '#ffd08a') if i % 2 else fill('M300,146 L296,126 L300,108 L304,126Z', '#c8283a'), 18, '#2a0a18', '#d8864a')      # the fire that he believes is his
    o += fan([(250, 150), (140, 210), (186, 380), (104, 610)], [(330, 170), (250, 270), (262, 440), (214, 650)], 7, 52, back, r) + fan([(380, 180), (450, 260), (408, 400), (476, 600)], [(350, 200), (400, 300), (376, 420), (410, 640)], 4, 44, back, r) + neck(m, 13)
    o += cloth('M226,474 C262,520 326,528 374,480 L404,700 H198Z', '#1d1a2c', '#0b0914', 'M330,520 L374,480 L404,700 H344Z') + line('M301,520 V700', '#c8ccdc', 2) + ''.join(gem(301, y, 4.5, 4.5, '#dfe4f2') for y in (640, 672)) + cloth('M242,440 C256,474 340,480 356,444 L364,484 C340,520 262,518 234,482Z', '#2a2640', '#100d1c')
    o += cloth('M236,486 C176,512 104,524 74,584 L46,700 H232 C250,640 254,560 236,486Z', '#c41c2e', '#5e0818', 'M74,584 C108,606 122,650 124,700 H46Z') + cloth('M366,486 C424,512 496,526 526,584 L554,700 H372 C350,640 346,560 366,486Z', '#aa1426', '#4e0614', 'M440,526 C484,536 530,580 554,700 H452Z')
    for d in ('M150,548 C176,590 186,640 184,700', 'M206,520 C222,580 222,640 212,700', 'M400,520 C388,580 388,640 400,700', 'M456,548 C432,590 424,640 428,700'): o += line(d, '#4e0614', 5, 'opacity=".55"')
    wing = lambda out, lin, edge: cloth(out, '#d42236', '#6a0a1c') + cloth(lin, '#2c0a18', '#12040c') + braid(edge, 4, '#e8a850')          # the collar stands up to his cheeks, and it is black inside
    o += wing('M240,500 C190,486 148,440 138,352 C176,392 226,410 246,430Z', 'M244,496 C206,474 172,436 156,384 C190,408 226,420 244,438Z', 'M138,352 C148,440 190,486 240,500') + wing('M362,500 C414,486 452,440 462,356 C424,394 376,412 354,432Z', 'M358,496 C396,474 428,436 444,388 C410,410 376,422 356,440Z', 'M462,356 C452,440 414,486 362,500')
    o += line('M236,506 C262,548 340,548 364,506', '#5e3a12', 7) + line('M236,506 C262,548 340,548 364,506', '#f0c060', 3.4, 'stroke-dasharray="7 4"') + ell(300, 548, 25, 25, '#5e3a12') + ell(300, 548, 22, 22, '#f0c060') + ell(300, 556, 9.5, 8, '#8a1020') + ''.join(ell(x, y, 4, 5.4, '#8a1020') for x, y in ((286, 546), (294, 536), (306, 536), (314, 546))) + ell(297, 553, 3, 2, '#fff', 'opacity=".6"')
    h = fan([(300, 128), (196, 96), (164, 200), (186, 350)], [(300, 136), (258, 142), (216, 206), (212, 300)], 7, 34, hair, r)
    h = head(m, e, talk) + h + fan([(304, 128), (404, 92), (446, 204), (420, 360)], [(304, 136), (372, 148), (402, 204), (404, 300)], 5, 32, hair, r)
    for p, w in (([(330, 150), (380, 96), (424, 118), (446, 176)], 34), ([(318, 146), (350, 88), (392, 78), (430, 110)], 32), ([(330, 150), (250, 128), (184, 150), (134, 232)], 36), ([(334, 146), (250, 100), (178, 112), (118, 172)], 36), ([(338, 144), (262, 82), (190, 82), (126, 114)], 36), ([(342, 142), (292, 78), (226, 72), (164, 84)], 34), ([(344, 142), (330, 84), (280, 66), (228, 66)], 30)): h += rib(p, w * 1.15, hair, r, 'spike')      # swept back by the wind of his own importance
    for p, w, q in (([(338, 136), (262, 144), (212, 226), (222, 330), (218, 376), (204, 424), (184, 456)], 30, hair), ([(340, 134), (276, 146), (232, 206), (226, 300)], 28, hair), ([(342, 132), (290, 150), (256, 204), (250, 284)], 24, hair), ([(340, 134), (372, 142), (404, 206), (402, 320), (402, 372), (414, 424), (432, 462)], 28, hair), ([(342, 132), (366, 156), (392, 210), (392, 296)], 24, hair), ([(343, 132), (362, 170), (368, 218), (350, 292)], 22, hair), ([(343, 132), (344, 172), (346, 214), (326, 268)], 20, hair), ([(343, 132), (318, 160), (290, 214), (302, 312)], 24, hair), ([(343, 132), (312, 150), (276, 196), (276, 262)], 15, white)): h += rib(p, w, q, r)
    h += line('M208,372 V394', '#f0c060', 2.4) + fill('M208,392 L215,408 L208,428 L201,408Z', '#d4183a') + line('M208,392 L215,408 L208,428 L201,408Z', '#f0c060', 1.8)
    return look_left(o + turn(3, 300, 430, h))

@cast('mercer', ['calm', 'smile', 'free'])
def mercer(e, talk):
    """she who waits between two chapters. Nobody has seen her eyes: a tailor's tape is tied over them, and she measures all the same"""
    r = random.Random(17); hair, back, straw, silk = ('#0d0a18', '#2a2140', '#5a4a80', '#bfb0ee'), ('#070510', '#171226', '#2f2748', '#5c4f86'), '#1d1930', '#9c2444'
    m = dict(WOMAN, face=skull(0, 8, -1), skin='#f6e4ee', sk2='#d6bccb', sk3='#8a6488', blush='#e08a9c', iris=('#c89a30', '#f3d269', '#fbe9a8'), lash='#2a1830', brow='#2a2140', mx=320, my=403, mw=16.5, lip='#a81838', lipi='#4e0a1e', lipo=.95, undero=.30, marks=ell(345, 416, 1.9, 1.9, '#5a2a44'))
    def reel(i): return line('M300,148 V104', '#e6dcc8', 1.6) + (ell(300, 126, 3.6, 8, silk) if i % 2 else line('M292,104 H308 M294,112 H306', '#e6dcc8', 1.6))
    o = medallion(reel, 26, '#1a1428', '#cbbfa6') + fan([(240, 190), (160, 280), (178, 440), (120, 640)], [(330, 180), (250, 280), (262, 440), (222, 660)], 7, 54, back, r) + fan([(380, 190), (440, 280), (412, 440), (470, 640)], [(350, 200), (400, 300), (372, 430), (404, 660)], 4, 44, back, r) + neck(m, -4)
    o += cloth('M240,486 C196,506 132,520 106,560 C86,592 80,650 76,700 H308 C300,620 280,550 240,486Z', '#ece2d0', '#b5a48e') + cloth('M362,486 C408,506 470,520 494,560 C514,592 520,650 524,700 H296 C304,620 324,550 362,486Z', '#e2d6c2', '#a4937e') + cloth('M250,440 C268,462 336,466 350,444 L364,492 C336,524 266,522 238,490Z', '#f2eadc', '#c0b09a')
    o += cloth('M250,494 C276,514 328,514 352,494 L332,700 H272Z', '#efe6d6', '#b9a993')
    for d in ('M136,556 C176,590 190,640 192,700', 'M464,556 C428,590 412,640 408,700', 'M240,500 C262,560 290,630 300,700', 'M362,500 C342,560 312,630 303,700'): o += line(d, '#4a5a9a', 1.8, 'stroke-dasharray="11 7" opacity=".8"')      # basted, never sewn: a dress that is only tried on
    o += line('M241,488 C268,516 334,518 362,490', mix(silk, INK, .5), 13) + line('M241,488 C268,516 334,518 362,490', silk, 9) + fill('M300,512 C284,540 276,570 280,604 L292,592 L300,606 C304,570 306,540 304,512Z', silk) + fill('M304,512 C320,536 330,560 328,590 L317,581 L309,594 C304,566 302,540 302,512Z', mix(silk, INK, .25)) + ell(302, 511, 10, 9, mix(silk, '#ffffff', .15))
    free = e.get('free')      # once, at the very end: whose eyes they are, and whose scar
    if free: m.update(iris=('#1f2a78', '#3f74d8', '#9fe0ff'))
    m['marks'] += brush([(352, 368), (359, 373), (366, 376), (374, 378)], 2.4, '#b06a78', .6) + brush([(360, 379), (363, 374), (365, 370), (367, 365)], 1.8, '#b06a78', .6)
    h = head(m, e, talk)
    up, lo = [(204, 288), (244, 292), (338, 296), (396, 280)], [(206, 340), (250, 350), (340, 352), (393, 332)]; edge = bez(up, 60), bez(lo, 60); tape = P(edge[0] + edge[1][::-1]); tie = fill(tape, '#f3d269') + line(P(edge[0], False), '#6a4a14', 2.2) + line(P(edge[1], False), '#6a4a14', 2.2) + line(P([(x, y + 4) for x, y in edge[0]], False), '#fdf0b8', 1.6)
    for k in range(2, 60): (x0, y0), (x1, y1) = edge[1][k * len(edge[1]) // 61], edge[0][k * len(edge[0]) // 61]; t = .62 if k % 10 == 0 else .44 if k % 5 == 0 else .27; tie += line(f'M{x0:.1f},{y0-1:.1f} L{x0+(x1-x0)*t:.1f},{y0+(y1-y0)*t:.1f}', '#3a2410', 1.9 if k % 5 == 0 else 1.2)
    if not free: h += tie
    h += fan([(330, 160), (250, 150), (196, 220), (204, 330)], [(334, 164), (290, 170), (236, 220), (226, 290)], 5, 30, hair, r) + fan([(352, 160), (404, 160), (420, 230), (404, 330)], [(350, 164), (374, 176), (390, 220), (398, 290)], 3, 26, hair, r)
    if free:
        for x0, x1 in ((214, 214), (384, 392)): o += line(f'M{x0},446 C{x0},540 {x1},600 {x1},700', '#6a4a14', 27) + line(f'M{x0},446 C{x0},540 {x1},600 {x1},700', '#f3d269', 23) + ''.join(line(f'M{x0+(x1-x0)*(y-478)/222-11:.0f},{y} h{12 if (y//9) % 5 else 19}', '#3a2410', 1.4) for y in range(486, 700, 9))
    for p, w in (([(338, 158), (236, 146), (184, 230), (196, 340), (202, 430), (180, 520), (196, 640)], 38), ([(336, 160), (260, 160), (210, 230), (214, 330), (218, 430), (208, 520), (222, 620)], 24), ([(352, 158), (420, 160), (432, 240), (416, 340), (408, 430), (424, 520), (410, 640)], 32), ([(338, 160), (322, 190), (300, 230), (262, 286)], 20), ([(342, 160), (356, 196), (372, 240), (392, 282)], 18), ([(340, 160), (336, 200), (326, 240), (304, 276)], 15)): h += rib(p, w, hair, r)
    for i, (x, y, n) in enumerate(((78, 206, 96), (102, 214, 132), (128, 221, 84), (154, 227, 118), (448, 226, 92), (472, 220, 128), (498, 212, 78), (521, 203, 108))): h += line(f'M{x},{y} q{(-1)**i*3},{n*.5:.0f} 0,{n}', '#e6dcc8', 1.8) + ell(x, y + n + 7, 4.2, 8, silk) + ell(x - 1, y + n + 3, 1.4, 2.4, '#ffffff', 'opacity=".5"')
    h += cloth('M40,176 C96,120 210,150 300,150 C400,150 506,116 560,172 C548,226 420,236 300,236 C176,236 54,230 40,176Z', '#2a1a30', '#120a18') + cloth('M36,170 C70,96 200,116 300,116 C404,116 528,92 564,166 C520,160 430,204 300,206 C172,204 84,166 36,170Z', straw, '#0a0814')
    h += cloth('M196,150 C188,96 206,40 244,30 C282,42 324,42 356,30 C396,42 414,96 406,150 C350,168 252,168 196,150Z', straw, '#0a0814') + cloth('M195,146 C192,130 192,118 194,104 C254,122 348,122 408,104 C410,118 410,130 407,146 C350,166 252,166 195,146Z', silk, '#4e0a1e')
    h += line('M392,140 L474,14', '#4a5068', 6) + line('M392,140 L474,14', '#dfe6f6', 3.4) + f'<ellipse cx="478" cy="8" rx="5" ry="11" fill="none" stroke="#dfe6f6" stroke-width="3" transform="rotate(33 478 8)"/>' + line('M481,12 C520,40 470,70 512,104 C540,128 520,160 536,196', '#e6dcc8', 2)      # a needle in the band, and its thread
    return look_left(o + turn(3, 300, 430, h))

@cast('captain', ['calm', 'smirk', 'angry', 'surprised', 'pain'])
def captain(e, talk):
    """the captain of the King's patrols: fifty years old, cropped, burnt more than once by his own beast"""
    r = random.Random(23); hair, side, stub = ('#4c5264', '#8c92a4', '#c4c9d6', '#ffffff'), ('#343948', '#5e6476', '#868c9e', '#b4bac8'), '#6a5a62'
    f = skull(13, 15, 13); f[2:6] = [(205, 350), (210, 380), (222, 408), (264, 440)]; f[11:14] = [(363, 428), (386, 402), (391, 356)]; m = dict(MAN, face=f, skin='#e6b795', sk2='#bd8468', sk3='#74402f', blush='#b8604a', white='#f6efe6', ew=30, eh=14, ir=12, slant=9, lash='#1c1216', lw=6, wing=.10, iris=('#4a2204', '#c07a18', '#ffd66a'), brow='#4a4e5c', bw=11, bu=9, mx=318, my=409, mw=23, lip='#94544a', lipi='#3e1618', lipo=.28, undero=.34,
        marks=''.join(brush(q, w, '#7c4636', .45, .1, 'opacity="%s" ' % a + soft(3)) for q, w, a in (([(232, 362), (240, 384), (256, 404), (276, 418)], 8, .34), ([(386, 356), (380, 374), (370, 392), (356, 406)], 7, .34))) +
              ''.join(brush(q, w, '#8a5040', .5, .1, 'opacity=".75"') for q, w in (([(292, 368), (283, 378), (278, 390), (280, 402)], 2.6), ([(347, 370), (353, 380), (355, 390), (351, 400)], 2.2), ([(238, 340), (246, 346), (258, 349), (272, 348)], 1.8), ([(226, 322), (222, 326), (217, 329), (212, 330)], 1.6), ([(227, 328), (224, 334), (220, 338), (215, 341)], 1.6), ([(262, 246), (290, 240), (330, 240), (362, 247)], 1.8), ([(272, 230), (296, 225), (330, 225), (354, 231)], 1.6))) +
              brush([(272, 262), (258, 296), (244, 346), (246, 394)], 7, '#b0604e', .55, .15, 'opacity=".85"') + brush([(271, 266), (258, 298), (245, 346), (247, 390)], 2.4, '#f8dccb', .55, .15))      # one long scar, across the near eye
    def link(i): return f'<rect x="293" y="100" width="14" height="26" rx="7" fill="none" stroke="#5e3a12" stroke-width="6"/><rect x="293" y="100" width="14" height="26" rx="7" fill="none" stroke="#c9a25a" stroke-width="3"/>' if i % 2 else line('M300,96 V130', '#5e3a12', 7) + line('M300,96 V130', '#8f98ac', 4)      # a chain, all round
    o = medallion(link, 26, '#1a1f3a', '#c9a25a') + neck(m, 17)
    coat, dark, red, gold = '#2c3a66', '#121830', '#b42034', '#d8ac58'
    o0, o = o, ''
    o += cloth('M232,476 C164,498 92,512 66,572 L44,700 H556 L534,572 C508,512 440,498 370,478 L302,600Z', coat, dark)
    for row in range(7):      # scales, stitched one over the other
        for k in range(17):
            x, y = 40 + k * 33 + (row % 2) * 16, 536 + row * 26
            if abs(x - 302) < 34 + (y - 500) * .30 or y < 512 + abs(x - 302) * .17 or x < 66 or x > 540: continue
            c = mix(coat, '#6c82bc', r.uniform(.05, .38)); o += fill(f'M{x-16},{y-8} C{x-16},{y+8} {x-6},{y+15} {x},{y+18} C{x+6},{y+15} {x+16},{y+8} {x+16},{y-8}Z', c) + line(f'M{x-16},{y-8} C{x-16},{y+8} {x-6},{y+15} {x},{y+18} C{x+6},{y+15} {x+16},{y+8} {x+16},{y-8}', '#0e1428', 1.8) + line(f'M{x-11},{y+3} C{x-8},{y+9} {x-4},{y+12} {x},{y+13}', mix(c, '#ffffff', .4), 1.2)
    o += cloth('M254,500 C276,524 326,524 350,500 L378,700 H226Z', '#1c2342', '#0c1022') + ''.join(gem(302, y, 5, 5, '#e8c878') for y in (580, 624, 668))
    o += cloth('M238,508 L254,494 C250,560 240,630 226,700 H204 C222,630 234,570 238,508Z', red, '#5e0c1c') + cloth('M366,508 L350,494 C354,560 364,630 378,700 H400 C382,630 370,570 366,508Z', red, '#5e0c1c') + braid('M238,508 C234,570 222,630 204,700', 4, gold) + braid('M366,508 C370,570 382,630 400,700', 4, gold)
    iron = lambda d: cloth(d, '#9aa6c0', '#4a546e')      # iron on the shoulder that carries the chain, and on the other a smaller plate
    o += iron('M40,640 C36,570 74,512 150,506 C176,520 186,548 180,580 C130,578 84,600 40,640Z') + braid('M40,640 C84,600 130,578 180,580', 5, gold) + line('M62,582 C96,556 134,544 178,548', '#39425c', 3) + ''.join(ell(x, y, 4, 4, '#39425c') + ell(x - 1, y - 1, 2.6, 2.6, '#dfe6f4') for x, y in ((84, 560), (116, 542), (150, 532)))
    o += iron('M560,632 C560,574 526,520 456,508 C436,524 430,546 434,572 C480,574 524,594 560,632Z') + braid('M560,632 C524,594 480,574 434,572', 5, gold) + line('M540,580 C508,556 472,544 434,546', '#39425c', 3)
    o = o0 + f'<g transform="translate(33,0) scale(.89,1)">{o}</g>'
    # the collar stands, red inside, its edge burnt in places
    o += cloth('M250,516 C204,498 178,458 180,404 C202,430 232,446 258,452Z', coat, dark) + cloth('M254,500 C222,482 202,452 198,420 C218,436 238,446 258,450Z', red, '#5e0c1c') + braid('M180,404 C178,458 204,498 250,516', 4, gold) + cloth('M354,516 C402,498 426,458 424,408 C402,432 374,448 350,454Z', coat, dark) + cloth('M350,502 C382,484 402,454 406,424 C388,438 368,448 350,454Z', red, '#5e0c1c') + braid('M424,408 C426,458 402,498 354,516', 4, gold)
    h = fan([(300, 128), (212, 118), (178, 190), (188, 300)], [(300, 134), (250, 140), (214, 200), (206, 330)], 7, 26, side, r)
    h += ell(194, 326, 16, 27, mix(m['sk3'], INK, .5)) + ell(195, 326, 14, 25, m['skin']) + brush([(200, 310), (186, 308), (184, 334), (198, 344)], 4, m['sk3'], .5)
    h += head(m, e, talk)
    for i in range(8): t = i / 7; h += rib([(232 - 14 * t, 196 + 6 * t), (222 - 10 * t, 222 + 12 * t), (213 - 6 * t, 246 + 16 * t), (211 - 6 * t, 266 + 34 * t)], 8, side, r)                 # the temples, almost shaved
    for i in range(3): h += rib([(394 + i * 2, 200), (400, 220), (400, 238), (397 - i, 252 + i * 8)], 7, side, r)
    for row in range(8):      # cropped, brushed back: short tufts, row after row, from the crown to the brow
        n = 17
        for k in range(n):
            u = (k - (n - 1) / 2 + (row % 2) * .5) / (n / 2) + r.uniform(-.05, .05); v = row / 7; x0 = 306 + u * (70 + 20 * v); y0 = 134 + 62 * v + (30 + 4 * v) * abs(u) ** 2.4 + (9 * math.exp(-(u / .16) ** 2) - 9 * math.exp(-((abs(u) - .55) / .2) ** 2)) * v ** 3 + r.uniform(-3, 3); q = r.uniform(.85, 1.2)
            h += rib([(x0, y0), (x0 + (u * 4 - 1) * q, y0 - 13 * q), (x0 + (u * 9 - 5) * q, y0 - 27 * q), (x0 + (u * 15 - 14) * q, y0 - (37 - 18 * abs(u)) * q)], 12, side if abs(u) > .86 or r.random() < .22 else hair, r, 'spike')
    h += ''.join(line(f'M{x:.1f},{y:.1f} l{r.uniform(-.6,.8):.1f},{r.uniform(2,4):.1f}', stub, 1.1, 'opacity=".5"') for x, y in ((r.uniform(236, 380), r.uniform(392, 446)) for _ in range(260)) if (x - 312) ** 2 / 70 ** 2 + (y - 392) ** 2 / 52 ** 2 < 1 and (x - 318) ** 2 / 34 ** 2 + (y - 409) ** 2 / 13 ** 2 > 1 and y > 396 + abs(x - 312) * -.1)      # he has not shaved today
    return look_left(o + turn(2, 300, 430, h))

@cast('wick', ['calm', 'smile', 'worried', 'sad', 'tears', 'surprised'])
def wick(e, talk):
    """the Lanternman's wife: she has kept a lamp lit for a long time"""
    r = random.Random(41); hair, back, wool = ('#8a7a68', '#c2b49c', '#e6dcc6', '#fffaf0'), ('#6a5c50', '#a09078', '#c8baa0', '#ece0c8'), ('#8a5a1c', '#c89444', '#e6bc74', '#fff0cc')
    m = dict(WOMAN, face=skull(5, 1, 3), skin='#f2cdb0', sk2='#cf9c80', sk3='#8c5446', blush='#e0705a', white='#fbf4ea', ew=28, eh=15.5, ir=12.8, slant=-2, lash='#3e2420', lw=5, wing=0, iris=('#2e3a34', '#6a8470', '#c6dcb8'), bu=15, bw=5.5, brow='#8c7864', mx=319, my=401, mw=17.5, lip='#b8665a', lipi='#5e2624', lipo=.42, undero=.30,
        marks=''.join(brush(q, w, '#a4685a', .5, .1, f'opacity="{a}"') for q, w, a in (([(294, 366), (285, 375), (280, 386), (281, 396)], 2.6, .75), ([(345, 368), (351, 377), (353, 386), (350, 394)], 2.2, .7), ([(240, 344), (250, 351), (264, 354), (280, 350)], 2.2, .7), ([(338, 350), (350, 353), (362, 351), (372, 344)], 2, .65), ([(228, 318), (223, 321), (218, 322), (213, 321)], 1.7, .75), ([(228, 324), (223, 329), (218, 332), (213, 333)], 1.7, .75), ([(230, 330), (226, 337), (222, 341), (217, 344)], 1.5, .65), ([(383, 318), (387, 320), (390, 321), (393, 321)], 1.4, .6), ([(264, 256), (290, 250), (326, 250), (352, 256)], 1.7, .55), ([(274, 242), (296, 237), (324, 237), (344, 242)], 1.5, .45), ([(294, 408), (292, 413), (292, 418), (294, 422)], 1.5, .45), ([(346, 406), (348, 411), (348, 415), (346, 419)], 1.4, .45))))
    def flame(i): return fill('M300,146 C288,134 292,122 300,102 C308,122 312,134 300,146Z', '#ffca62') + fill('M300,143 C295,136 297,128 300,120 C303,128 305,136 300,143Z', '#fff6d0') if i % 2 else line('M300,146 V116', '#e2b04e', 1.8) + ell(300, 112, 2.6, 2.6, '#ffe9a8')
    o = medallion(flame, 20, '#3a1e10') + fan([(286, 150), (214, 150), (180, 220), (206, 310)], [(300, 160), (252, 190), (222, 240), (236, 330)], 6, 32, back, r) + fan([(330, 150), (396, 156), (412, 220), (396, 290)], [(320, 160), (372, 190), (390, 240), (384, 300)], 4, 26, back, r) + neck(m, 0)
    o += cloth('M236,480 C176,506 116,524 86,574 L60,700 H540 L518,574 C488,524 430,506 368,482 L302,494Z', '#b8702a', '#6e3a14') + cloth('M250,452 C268,478 336,480 352,456 L362,500 C336,530 268,528 242,498Z', '#f6ead2', '#c8b08c') + line('M250,454 C268,480 336,482 352,458', '#fffaf0', 3, 'stroke-dasharray="5 4"') + ''.join(ell(303, y, 5, 5, '#6e3a14') + ell(302, y - 1, 3.6, 3.6, '#f0d090') for y in (552, 584))
    # a knitted shawl, crossed on her breast
    o += cloth('M362,474 C420,494 470,512 498,552 C526,596 536,650 540,700 H300 C262,640 246,600 236,560 C300,566 346,540 362,474Z', '#cc9646', '#80501c') + line('M238,564 C300,568 350,540 366,478', '#a83a34', 5) + line('M238,564 C300,568 350,540 366,478', '#f0c8a8', 1.4, 'stroke-dasharray="4 5"')
    o += cloth('M244,472 C190,492 134,506 104,548 C74,594 62,650 58,700 H330 C372,650 388,600 392,548 C330,560 266,536 244,472Z', '#d8a454', '#8e5c22') + line('M394,552 C330,562 264,538 242,476', '#a83a34', 5) + line('M394,552 C330,562 264,538 242,476', '#f0c8a8', 1.4, 'stroke-dasharray="4 5"')
    for i in range(9):      # knitted: rows of small stitches that follow her shoulder
        t = i / 8; q = bez([(226 - 116 * t, 494 + 62 * t), (240 - 110 * t, 560 + 60 * t), (276 - 90 * t, 610 + 50 * t), (330 - 70 * t, 640 + 60 * t)], 16); o += ''.join(line(f'M{x-4:.1f},{y-3:.1f} L{x:.1f},{y+3:.1f} L{x+4:.1f},{y-3:.1f}', '#9a6628', 1.9, 'opacity=".7"') for x, y in q[::1])
        q = bez([(384 + 118 * t, 500 + 62 * t), (392 + 110 * t, 540 + 60 * t), (398 + 104 * t, 580 + 50 * t), (396 + 110 * t, 640 + 50 * t)], 12); o += ''.join(line(f'M{x-4:.1f},{y-3:.1f} L{x:.1f},{y+3:.1f} L{x+4:.1f},{y-3:.1f}', '#8a5a20', 1.9, 'opacity=".7"') for x, y in q)
    o += ''.join(line(f'M{148+k*6},{552-k*1.7:.1f} l4,24', '#34599f', 2.6) for k in range(7)) + ''.join(line(f'M{146+k*.8},{556+k*5} l42,-12', '#6f98e2', 2.4, f'stroke-dasharray="6 6" stroke-dashoffset="{k%2*6}"') for k in range(5))      # somebody has mended it, in blue
    for i in range(7): a = (i - 3) * .42; o += rib([(300 + 34 * math.sin(a), 134), (300 + 62 * math.sin(a * 1.3), 112), (302 + 52 * math.sin(a * 1.2), 74), (306 + 10 * math.sin(a), 62)], 24, hair, r, 'leaf')      # the bun
    o += brush([(258, 104), (280, 90), (320, 88), (346, 100)], 5, '#6a5c50', .5, .2, 'opacity=".6"')
    h = ell(203, 330, 13, 23, mix(m['sk3'], INK, .4)) + ell(204, 330, 11, 21, m['skin']) + brush([(208, 316), (197, 315), (195, 336), (207, 344)], 3, m['sk3'], .5)
    h += head(m, e, talk) + fan([(204, 296), (176, 220), (206, 116), (312, 104)], [(312, 176), (290, 172), (292, 130), (312, 98)], 15, 27, hair, r, 'leaf') + fan([(402, 288), (424, 220), (398, 122), (310, 104)], [(304, 176), (330, 172), (326, 130), (310, 98)], 12, 25, hair, r, 'leaf')
    for p, w in (([(318, 176), (292, 204), (234, 242), (198, 322)], 34), ([(314, 184), (296, 214), (250, 246), (214, 306)], 19), ([(300, 178), (324, 204), (382, 232), (404, 316)], 31), ([(304, 186), (326, 216), (372, 236), (394, 300)], 16)): h += rib(p, w, hair, r, 'leaf')      # two soft wings, that hide where the hair begins
    for p, w in (([(226, 236), (202, 280), (200, 336), (216, 384)], 8), ([(236, 226), (212, 266), (208, 310), (204, 352)], 6), ([(390, 236), (412, 288), (406, 334), (412, 376)], 7)): h += rib(p, w, hair, r, 'leaf')      # what never stays in a bun
    return look_left(o + turn(4, 300, 430, h))

# the same two, who laugh behind one hand (sly.py): last, so that nobody else changes place
def slyr(e, talk): return dollr(e, talk)
def slyb(e, talk): return dollb(e, talk)

import folk                             # everybody one can talk to in the white city
folk.enrol(globals()); MODERN += list(folk.WHO); import kings; kings.enrol(globals()); HEAD.update({n: -16 for n, w in folk.WHO.items() if w['b'] in 'efgh'}); cast('slyr', ['sly'])(slyr); cast('slyb', ['sly'])(slyb)

# ------------------------------------------------------------------ SVG -> pixels -> sheet
CSS = dict(bust='.med{display:none}', back='svg *{visibility:hidden} .med,.med *{visibility:visible}', map='.med,[opacity],image{display:none} path[fill]:not([fill="none"]),ellipse[fill]:not([fill="none"]),circle[fill]:not([fill="none"]),rect{fill:#000} [stroke]{stroke:#000}')
def paint(name, layer='bust'):
    """every expression, three states each: closed, talking, eyes shut"""
    exprs, f = CAST[name]; cells, LAYER[0] = [], layer
    for x in exprs if layer == 'bust' else exprs[:1]:
        for st in range(3 if layer == 'bust' else 1): e = dict(E[x]); e.update(open=0) if st == 2 else 0; IDS[0] = 0; cells.append(f(e, st == 1))
    cols, d = 6, tempfile.mkdtemp(); rows = -(-len(cells) // cols)
    html = '<meta charset="utf-8"><style>' + CSS[layer] + '</style><body style="margin:0;background:transparent"><svg width="0" height="0" style="position:absolute">' + DEFS + '<defs>' + ''.join(f'<linearGradient id="{k}" {b}</linearGradient>' for b, k in list(GRADS.items())) + '</defs></svg>'
    rim = 'filter="url(#rim)"' if layer != 'map' and name not in MODERN else ''
    for i, s in enumerate(cells):
        s = re.sub(r'(id="|url\(#)(u\d+x|fc|nk)\b', rf'\1c{i}_\2', s)
        html += f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="{VX} {VY+HEAD.get(name,0)} {W/ZOOM} {H/ZOOM}" style="position:absolute;left:{i%cols*W}px;top:{i//cols*H}px;overflow:hidden"><g {rim}>{s}</g></svg>'
    open(d + '/p.html', 'w').write(html)
    chrome = subprocess.Popen([CHROME, '--headless=new', '--disable-gpu', '--hide-scrollbars', '--force-device-scale-factor=1', '--default-background-color=00000000', f'--user-data-dir={d}/u', f'--window-size={cols*W},{rows*H}', f'--screenshot={d}/p.png', f'file://{d}/p.html'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    for _ in range(600):                    # Chrome sometimes writes the picture and then never leaves: do not wait for it
        if os.path.exists(d + '/p.png') and open(d + '/p.png', 'rb').read()[-8:-4] == b'IEND': break
        time.sleep(.1)
    chrome.terminate(); chrome.wait()
    im = Image.open(d + '/p.png').convert('RGBA'); shutil.rmtree(d, ignore_errors=True); return exprs, [im.crop((i % cols * W, i // cols * H, (i % cols + 1) * W, (i // cols + 1) * H)) for i in range(len(cells))]
def size(n, name=''): cols = 3 if name in folk.WHO and n <= 6 else min(5, n); return cols, W + cols * (PW + 2), max(H, -(-n // cols) * (PH + 2))   # under 2048 each way: every browser takes that
EDGE = 15                                # shades of the soft ink edge; the other colours of the palette are for what is solid
def save(im, path):
    """256 colours, chosen on the solid pixels only: an empty pixel must stay perfectly empty, or patches would show"""
    a = im.getchannel('A'); solid = a.point(lambda v: 255 if v > 250 else 0); n = 255 - EDGE; rgb_ = im.convert('RGB')
    data = [p for p, k in zip(rgb_.getdata(), solid.getdata()) if k]; w = 1000; data += data[:(-len(data)) % w]; only = Image.new('RGB', (w, len(data) // w)); only.putdata(data)
    pal = only.quantize(n, method=Image.Quantize.MEDIANCUT, kmeans=2, dither=Image.Dither.NONE); out = rgb_.quantize(palette=pal, dither=Image.Dither.NONE)
    soft_ = a.point(lambda v: 0 if v < 9 or v > 250 else n + min(EDGE - 1, v * EDGE // 256)); out.paste(255, (0, 0), a.point(lambda v: 255 if v < 9 else 0)); out.paste(soft_, (0, 0), soft_.point(lambda v: 255 if v else 0))
    out.putpalette((pal.getpalette()[:n * 3] + [0] * (n * 3))[:n * 3] + list(rgb(INK)) * (EDGE + 1)); out.save(path, optimize=True, transparency=bytes([255] * n + [int((i + .5) * 256 / EDGE) for i in range(EDGE)] + [0]))
def sheet(name):
    exprs, ims = paint(name); cols, w, h = size(len(ims), name); out = Image.new('RGBA', (w, h)); box = (PX - 1, top(name) - 1, PX + PW + 1, top(name) + PH + 1); base = ims[0].crop(box)
    for i, im in enumerate(ims):
        p = im.crop(box); r, g, b, _ = ImageChops.difference(p, base).split(); d = ImageChops.lighter(ImageChops.lighter(r, g), b).point(lambda v: 255 if v > 3 else 0); q = Image.new('RGBA', p.size); q.paste(p, (0, 0), d); out.paste(q, (W + i % cols * (PW + 2), i // cols * (PH + 2)))
        side = max(sum(1 for v in d.crop(k).getdata() if v) / (18 * d.height) for k in ((0, 0, 18, d.height), (d.width - 18, 0, d.width, d.height)))
        if side > .25 and name != 'guard': raise RuntimeError(f'{name}: the hair changed in picture {i}')   # the guard is a lantern: all of it glows
    out.paste(ims[0], (0, 0)); p = f'{ROOT}/art/solstice/face_{name}.png'; save(out, p); q = p[:-4]; save(paint(name, 'back')[1][0].resize(BACK, Image.LANCZOS), q + '_b.png'); hairmap(paint(name, 'map')[1][0], ims[0], name).save(q + '_h.png', optimize=True); print(name, len(exprs), 'expressions', out.size, os.path.getsize(p) // 1024, 'KB')
def hairmap(im, bust, name):
    """Two small maps side by side. Left, very soft, so that nothing tears where hair meets skin: how freely it hangs, and which way
    it falls. Right: where there is hair, and how far down the lock."""
    a = np.asarray(im.convert('RGB').resize(MAP, Image.BOX), float); own = np.clip((a[..., 0] - 18) / 20, 0, 1)
    if name not in RIGHT: a[..., 1] = np.where(own > 0, 254 - a[..., 1], 0)
    def blur(v, r):
        k = np.exp(-np.arange(-int(3 * r) - 1, int(3 * r) + 2) ** 2 / (2 * r * r)); k /= k.sum()
        for x in (0, 1): v = np.apply_along_axis(lambda q: np.convolve(np.pad(q, len(k) // 2, 'edge'), k, 'valid'), x, v)
        return v
    def spread(r): w = blur(own, r); return np.stack([blur(a[..., k] * own, r) / np.maximum(w, 1e-3) for k in range(3)], -1), w
    near, w1 = spread(1.0); wide, w3 = spread(3.0); hair = np.clip(w1 * 2.2 - .6, 0, 1)      # the ink between two locks is hair too
    sway = np.clip(wide[..., 0] - 40, 0, 255) * np.clip(w3 * 1.6, 0, 1); left = np.dstack([sway, np.where(w3 > .01, wide[..., 1], 127), np.where(w3 > .01, wide[..., 2], 127)]); right = np.dstack([hair * 255, near[..., 0], np.zeros_like(sway)])
    return Image.fromarray(np.clip(np.concatenate([left, right], 1) + .5, 0, 255).astype('uint8') // 2 * 2)
def index():
    o = ['// face_index.h - GENERATED by tools/faces/faces.py. Do not edit.', '#pragma once', 'namespace sol {', 'struct FaceDef { const char* name; int w, h, cols, n, py; const char* expr[12]; };', f'static const int FACE_W={W}, FACE_H={H}, FACE_PX={PX}, FACE_PW={PW}, FACE_PH={PH};', 'static const FaceDef FACES[] = {']
    for n, (x, _) in CAST.items(): cols, w, h = size(len(x) * 3, n); o.append('  {"%s",%d,%d,%d,%d,%d,{%s}},' % (n, w, h, cols, len(x), top(n), ','.join(f'"{q}"' for q in x)))
    open(f'{ROOT}/src/solstice/face_index.h', 'w').write('\n'.join(o + ['};', f'static const int FACE_COUNT={len(CAST)};', '}', '']))
# Amblico's younger sister: his hair, his brow, and eyes that have waited behind a well for eleven years. At the end too, so that nobody else changes place
@cast('skiv', ['calm', 'smile', 'smirk', 'sad', 'surprised'])
def skiv(e, talk):
    r = random.Random(23); hair, back = ('#5e4e80', '#ab9acb', '#dccff0', '#ffffff'), ('#362a54', '#6c5b92', '#9686ba', '#c6bae2')
    m = dict(WOMAN, face=skull(-3, 2, -3), skin='#f8e6ec', sk2='#d6b8cc', sk3='#8a5c88', blush='#e0789a', white='#fdf8fb', ew=32, eh=23, ir=16.5, slant=8, lash='#2e1030', lw=7.5, wing=.42, iris=('#4a0c34', '#b4246c', '#ffa4cc'), brow='#8f7aac', bw=5, bu=16, mx=319, my=399, mw=15, lip='#a82c54', lipi='#521230', lipo=.74, undero=.28)
    o = medallion(lambda i: line('M282,146 V112 A18,18 0 0 1 318,112 V146', '#e8a0c0', 2) + (line('M290,146 V116 A10,10 0 0 1 310,116 V146', '#e8a0c0', 1.6) if i % 2 else ell(300, 128, 4, 4, '#e8a0c0')), 14, '#2c0c24', '#d8c4dc')      # a well, seen from behind it
    o += fan([(250, 150), (146, 210), (172, 380), (150, 500)], [(320, 180), (240, 270), (246, 400), (226, 520)], 7, 48, back, r) + fan([(380, 180), (450, 260), (420, 390), (446, 500)], [(350, 200), (400, 300), (380, 400), (396, 516)], 4, 42, back, r) + neck(m, -4)
    o += cloth('M240,480 H360 L352,700 H250Z', '#4a1438', '#200818')
    o += cloth('M236,486 C186,508 134,528 110,566 L82,700 H306 C296,620 276,550 236,486Z', '#8e2458', '#460e30', 'M110,566 C140,600 150,650 150,700 H82Z') + cloth('M364,486 C414,508 466,528 490,566 L518,700 H296 C304,620 326,550 364,486Z', '#7a1c4a', '#380a26', 'M440,520 C474,534 500,580 518,700 H450Z')
    o += cloth('M250,446 C268,464 334,468 350,448 L368,496 C340,530 264,528 234,494Z', '#4a1438', '#260a20') + braid('M236,494 C266,526 338,528 366,496', 5, '#e8dcf0') + braid('M300,520 V700', 4, '#e8dcf0') + gem(300, 522, 9, 11, '#ff5a9a')
    h = head(m, e, talk) + fan([(296, 132), (206, 116), (176, 200), (190, 380)], [(296, 140), (262, 148), (218, 206), (206, 330)], 6, 34, hair, r) + fan([(300, 132), (398, 112), (434, 206), (416, 380)], [(300, 140), (364, 152), (396, 206), (402, 330)], 6, 32, hair, r)
    for p, w in (([(296, 138), (262, 170), (236, 206), (222, 262)], 26), ([(298, 138), (276, 176), (262, 214), (250, 262)], 24), ([(299, 138), (292, 180), (288, 220), (280, 268)], 22), ([(301, 138), (312, 180), (318, 220), (316, 266)], 22), ([(302, 138), (334, 176), (350, 214), (352, 262)], 24), ([(304, 138), (360, 166), (382, 210), (386, 268)], 26), ([(284, 134), (204, 128), (176, 230), (188, 320), (194, 380), (206, 420), (232, 440)], 28), ([(316, 134), (402, 128), (430, 230), (416, 320), (410, 380), (398, 420), (372, 440)], 26)): h += rib(p, w, hair, r)      # a fringe cut straight, as for a child
    for s_ in (-1, 1): h += rib([(300 + s_ * 108, 176), (300 + s_ * 150, 150), (300 + s_ * 176, 196), (300 + s_ * 150, 246)], 20, hair, r) + ell(300 + s_ * 112, 178, 9, 9, '#460e30') + ell(300 + s_ * 112, 178, 6, 6, '#d8407c')
    return look_left(o + turn(-3, 300, 430, h))

if __name__ == '__main__':
    a = sys.argv[1:]
    if a and a[0] == '--look':
        x, ims = paint(a[2]); st = int(a[3]) if len(a) > 3 else 0; pick = ims[st::3]; k = min(5, len(pick)); o = Image.new('RGB', (k * 400, -(-len(pick) // k) * 453), (74, 80, 120))
        for i, im in enumerate(pick): im = im.resize((400, 453), Image.LANCZOS); o.paste(im, (i % k * 400, i // k * 453), im)
        o.save(a[1])
    else:
        from concurrent.futures import ProcessPoolExecutor   # processes, not threads: each needs its own count of names
        with ProcessPoolExecutor(3) as pool: list(pool.map(sheet, a or list(CAST)))
        index()
