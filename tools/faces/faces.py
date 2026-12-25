#!/usr/bin/env python3
"""faces.py - draws the close-ups of Clarevoyance: Solstice (make faces).

Every face is a drawing made of curves, written here: skull, eyes, brows, mouth,
hair, clothes. An expression only moves the curves. For each character the sheet
art/solstice/face_<name>.png holds one bust and, beside it, one small patch per
expression and state (mouth closed, mouth open, eyes shut): the game lays the
patch over the bust. Names and sizes go to src/solstice/face_index.h.

Needs Python with Pillow, and Google Chrome (it turns the SVG into pixels).
  faces.py [name ...]        paint (default: all)
  faces.py --look OUT name   a contact sheet of one character, to look at
"""
import math, os, shutil, subprocess, sys, tempfile, time
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CHROME = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
W, H = 600, 680                      # one bust
VX, VY, ZOOM = 60, 100, 1.25          # what of the 600 x 680 drawing is in the picture, and how much larger
PX, PY, PW, PH = 168, 168, 264, 262  # the part of it that moves, in pixels
HEAD = dict(spirolo=-60, hiri=-60, desiris=-44, seam=-54, king=-34, dollr=-24, dollb=-24)   # who needs head room, for a crown or a top-knot
def top(name): return round(PY - HEAD.get(name, 0) * ZOOM)
INK, GOLD = '#1a1230', '#d9a441'

# ------------------------------------------------------------------ curves
def bez(p, n=26):
    """points along a poly-bezier given as [p0, c, c, p1, c, c, p2 ...]"""
    out = []
    for s in range(0, len(p) - 1, 3):
        a, b, c, d = p[s:s + 4]
        for i in range(n + 1):
            if s and not i: continue
            t = i / n; u = 1 - t
            out.append(tuple(u*u*u*a[k] + 3*u*u*t*b[k] + 3*u*t*t*c[k] + t*t*t*d[k] for k in (0, 1)))
    return out
def P(pts, close=True): return 'M' + ' L'.join('%.1f,%.1f' % p for p in pts) + ('Z' if close else '')
def fill(d, col, extra=''): return f'<path d="{d}" fill="{col}" {extra}/>'
def line(d, col=INK, w=3, extra=''): return f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round" {extra}/>'
def ell(x, y, rx, ry, col, extra=''): return f'<ellipse cx="{x:.1f}" cy="{y:.1f}" rx="{rx:.1f}" ry="{ry:.1f}" fill="{col}" {extra}/>'
def brush(p, w, col=INK, lean=.5, thin=.12, extra=''):
    """a brush stroke along a bezier: thin at both ends, w thick where lean says"""
    q = bez(p); n = len(q) - 1; L, R = [], []
    for i, (x, y) in enumerate(q):
        a, b = q[max(0, i - 1)], q[min(n, i + 1)]; dx, dy = b[0] - a[0], b[1] - a[1]; m = math.hypot(dx, dy) or 1
        t = i / n; k = t / lean if t < lean else (1 - t) / (1 - lean); k = thin + (1 - thin) * math.sin(k * math.pi / 2)
        L.append((x - dy / m * w * k / 2, y + dx / m * w * k / 2)); R.append((x + dy / m * w * k / 2, y - dx / m * w * k / 2))
    return fill(P(L + R[::-1]), col, extra)
def lock(a, c1, tip, c2, b, col, ink=2.6, shade=None):
    """a lock of hair: from a to the tip, back to b; shade darkens its second half"""
    d = f'M{a[0]},{a[1]} Q{c1[0]},{c1[1]} {tip[0]},{tip[1]} Q{c2[0]},{c2[1]} {b[0]},{b[1]}'
    s = fill(d + 'Z', col)
    if shade:
        m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2); k = ((c1[0] + c2[0]) / 2, (c1[1] + c2[1]) / 2)
        s += fill(f'M{m[0]},{m[1]} Q{k[0]},{k[1]} {tip[0]},{tip[1]} Q{c2[0]},{c2[1]} {b[0]},{b[1]}Z', shade)
    return s + line(d, INK, ink)

# ------------------------------------------------------------------ a face that can feel
# up: how far the upper lid is raised (.65 at rest: only fear and surprise show the whole iris); lid: which end of
# it hangs, inner (-, anger) or outer (+, grief); asym: one eye narrower than the other; drop: brows pressed down;
# low: how far the lower lid pushes up; tilt: outer
# corner up (cat) or down (sad); inner/outer: height of the brow's ends; arch; iris size;
# gaze x, y; mouth: kind, width, curl (corners up +), open height; extras.
CALM = dict(up=.61, low=.12, lid=.04, asym=0, drop=0, tilt=0, inner=0, outer=0, arch=1, iris=1, gx=0, gy=0, mouth='line', mw=1, curl=.22, skew=0, mo=0, blush=0, tear=0, sweat=0, dark=0, crease=0)
def ex(**k): d = dict(CALM); d.update(k); return d
E = dict(
    calm=ex(),
    smile=ex(up=.62, low=.58, inner=3, outer=3, arch=1.6, mw=1.4, curl=1.15, blush=.6),
    worried=ex(up=.78, low=.06, lid=.24, inner=17, outer=-9, arch=.3, gx=.75, gy=.2, iris=.92, mw=.72, curl=-.75, skew=.25, crease=.6),
    sad=ex(up=.50, low=.14, lid=.36, tilt=-.6, inner=19, outer=-12, arch=.3, gy=.8, mw=.8, curl=-.95, crease=.4),
    tears=ex(up=.50, low=.48, lid=.34, tilt=-.5, inner=21, outer=-11, arch=.3, gy=.25, mw=.95, curl=-1, tear=1, blush=.7, crease=.6, mouth='wavy'),
    surprised=ex(up=1.26, low=-.06, inner=15, outer=15, arch=1.7, iris=.70, mouth='o', mw=.6, mo=18),
    angry=ex(up=.58, low=.36, lid=-.46, tilt=.4, inner=-20, outer=11, arch=.5, drop=5, iris=.86, mouth='grit', mw=1.15, mo=10, crease=1),
    determined=ex(up=.60, low=.26, lid=-.30, tilt=.25, inner=-14, outer=6, arch=.8, drop=4, mw=.95, curl=-.25, crease=.4),
    tired=ex(up=.36, low=.10, lid=.18, tilt=-.2, inner=6, outer=-7, arch=.4, gy=.6, mw=.75, curl=-.4, dark=.6),
    doubt=ex(up=.58, low=.30, lid=-.10, asym=.45, inner=-7, outer=3, arch=1, skew=-1, gx=.9, gy=.05, mw=.85, curl=-.2),
    shut=ex(up=0, inner=3, outer=-1, arch=.8, mw=.8, curl=.15),
    cold=ex(up=.44, low=.10, lid=-.08, tilt=.1, inner=-3, outer=3, arch=.7, gy=.12, mw=.75, curl=-.15),
    smirk=ex(up=.50, low=.38, lid=-.12, asym=.3, tilt=.2, inner=-7, outer=6, arch=1.2, gx=.35, mw=1.2, curl=.9, skew=.9),
    grin=ex(up=.60, low=.62, lid=-.10, tilt=.2, inner=-5, outer=11, arch=1.5, iris=.9, mouth='teeth', mw=1.7, curl=1, mo=17),
    fear=ex(up=1.28, low=-.1, lid=.12, inner=20, outer=-9, arch=.5, iris=.52, gx=.4, mouth='wavy', mw=1.15, curl=-.9, sweat=1, crease=.7),
    pain=ex(up=.26, low=.52, lid=-.2, tilt=-.1, inner=-9, outer=-3, arch=.2, drop=5, mouth='grit', mw=1.05, mo=9, sweat=1, crease=1),
    mad=ex(up=1.05, low=.34, lid=-.26, tilt=.4, inner=-13, outer=15, arch=1.3, iris=.55, mouth='teeth', mw=1.9, curl=1, mo=22),
)

def eye(c, s, e, uid):
    """s = -1 left on the page, +1 right. c is the character's measures."""
    cx, y, w, h = 300 + s * c['ex'], c['ey'], c['ew'], c['eh']; X = lambda u: cx + s * u * w
    slant = (c.get('slant', 0) + e['tilt']) * h * .55; yi, yo = y + slant * .5 + h * .16, y - slant * .5; up = h * e['up'] * (1 - max(0, s * e['asym'])); low = h * (.72 - .75 * e['low']); ui, uo = up * (1 + e['lid']), up * (1 - e['lid'])
    A, B = (X(-1), yi), (X(1), yo); U = [A, (X(-.66), yi - ui * 1.36), (X(.42), yo - uo * 1.40), B]; D = [B, (X(.62), yo + low * 1.02), (X(-.45), yi + low * .98), A]
    lash = c.get('lash', 7); out = ''
    if e['up'] < .06:                                   # shut: one soft curve
        out += brush([A, (X(-.5), yi + h * .52), (X(.5), yo + h * .60), (X(1.08), yo + h * .06)], lash * .95, INK, .6)
        for k in (.55, .82): out += brush([(X(k), yo + h * (.44 - k * .1)), (X(k + .06), yo + h * .52), (X(k + .14), yo + h * .55), (X(k + .22), yo + h * .56)], 3.2, INK, .1) if c.get('fem') else ''
        return out + brush([(X(-.6), yi - h * .45), (X(-.2), yi - h * .72), (X(.4), yo - h * .72), (X(.8), yo - h * .4)], 2.2, c['skin2'], .5)
    shape = P(bez(U) + bez(D)); out += f'<clipPath id="{uid}"><path d="{shape}"/></clipPath>' + fill(shape, c.get('white', '#fffaf6'))
    ir = h * .80 * c.get('irisk', 1) * (.55 + .45 * e['iris']); ix = cx + (c.get('look', 0) + e['gx']) * w * .30 - s * w * .03; iy = y - h * .20 + e['gy'] * h * .5; g = f'<g clip-path="url(#{uid})">'
    g += ell(ix, iy, ir * .86, ir, c['iris'][0]) + ell(ix, iy + ir * .30, ir * .72, ir * .66, c['iris'][1]) + ell(ix, iy + ir * .62, ir * .46, ir * .30, c['iris'][2]) + ell(ix, iy, ir * .40 * (.6 + .4 * e['iris']), ir * .47 * (.6 + .4 * e['iris']), c.get('pupil', '#120a22')) + f'<ellipse cx="{ix:.1f}" cy="{iy:.1f}" rx="{ir*.86:.1f}" ry="{ir:.1f}" fill="none" stroke="{INK}" stroke-width="3"/>'
    sh = [(x, yy + h * .30) for x, yy in bez(U)]; g += fill(P(bez(U) + sh[::-1]), '#3a2a66', 'opacity=".30"')
    lidy = min(y_ for x_, y_ in bez(U) if abs(x_ - ix) < w * .3); g += ell(ix - ir * .32, max(iy - ir * .42, lidy + h * .30), ir * .25, ir * .28, '#fff') + ell(ix + ir * .36, iy + ir * .40, ir * .13, ir * .15, '#fff', 'opacity=".9"')
    if e['tear']: g += ell(ix, iy + ir * .95, w * .8, h * .20, '#dff3ff', 'opacity=".95"')
    out += g + '</g>'
    k = h * (.20 + .42 * max(0, 1 - e['up'])); fold = [(X(-.86), yi - ui * .45 - k * .45), (X(-.45), yi - ui * 1.16 - k * .9), (X(.45), yo - uo * 1.18 - k * .95), (X(1.06), yo - uo * .30 - k * .55)]   # the lid itself: the lower it hangs, the more of it shows
    if e['up'] < 1: out += fill(P(bez(U) + bez(fold)[::-1]), c['skin2'], 'opacity=".9"')
    out += brush(fold, 2.8, c['skin3'], .5)
    out += brush([(X(-1.02), yi + 1), (X(-.66), yi - ui * 1.38), (X(.42), yo - uo * 1.44), (X(1.12), yo - 1)], lash, INK, .62, .25)
    if c.get('fem'):
        lx = max(uo, h * .45); out += brush([(X(.80), yo - uo * .50), (X(1.0), yo - lx * .5), (X(1.18), yo - lx * .55), (X(1.30), yo - lx * .85)], lash * .75, INK, .2) + brush([(X(.95), yo - uo * .1), (X(1.1), yo - 2), (X(1.24), yo - lx * .12), (X(1.36), yo - lx * .38)], lash * .7, INK, .2)
    out += brush([(X(.92), yo + low * .32), (X(.5), yo + low * .92), (X(-.1), yi + low * .86), (X(-.45), yi + low * .62)], 2.6, c.get('lower', c['skin3']), .3)
    if e['low'] > .4: out += brush([(X(-.30), y + h * .74), (X(.05), y + h * .84), (X(.45), y + h * .80), (X(.75), y + h * .60)], 2, c['skin3'], .5, .12, 'opacity=".7"')   # the cheek pushes up
    if e['tear']:
        tx, ty = X(.12), y + low * .75; out += fill(f'M{tx-5},{ty} C{tx-7},{ty+30} {tx-9},{ty+46} {tx-2},{ty+58} C{tx+8},{ty+58} {tx+9},{ty+44} {tx+5},{ty} Z', '#cfeaff', 'opacity=".92"') + line(f'M{tx-5},{ty+2} C{tx-7},{ty+30} {tx-9},{ty+46} {tx-2},{ty+58}', '#6fa8dc', 1.8)
    return out
def brow(c, s, e):
    cx, y, w = 300 + s * c['ex'], c['ey'] - c['eh'] - c.get('browup', 21), c['ew'] * 1.12; X = lambda u: cx + s * u * w; a, b = y - e['inner'] + e['drop'], y - e['outer'] + e['drop'] * .5; ar = 8 * e['arch']
    if s * e['skew'] > 0: b -= 12 * abs(e['skew']); a -= 8 * abs(e['skew'])
    return brush([(X(-.92), a + 2), (X(-.3), (a * 2 + b) / 3 - ar), (X(.4), (a + b * 2) / 3 - ar * 1.25), (X(1.05), b + 4)], c.get('browt', 8), c['brow'], .34, .2)
def mouth(c, e, talk):
    y, w = c['my'], c['mw'] * e['mw']; k = e['curl']; sk = e['skew'] * 5; L, R = (300 - w, y - k * 6 + sk), (300 + w, y - k * 6 - sk); kind, mo = e['mouth'], e['mo']; lip = c.get('lip', INK); out = ''
    if talk: mo = max(mo * 1.15, 13 if kind != 'o' else 22); kind = {'line': 'open', 'wavy': 'open'}.get(kind, kind)
    if kind == 'line':
        out += brush([L, (300 - w * .4, y + k * 7 + 1), (300 + w * .4, y + k * 7 + 1), R], c.get('lipw', 4.6), lip, .5, .2) + brush([(300 - w * .35, y + 13 + k * 4), (300 - w * .1, y + 15 + k * 4), (300 + w * .1, y + 15 + k * 4), (300 + w * .35, y + 13 + k * 4)], 2.4, c['skin3'], .5)
        for p, s in ((L, -1), (R, 1)):
            if k > .5: out += brush([(p[0] - s * 1, p[1] + 3), (p[0] + s * 4, p[1] - 1), (p[0] + s * 5, p[1] - 4), (p[0] + s * 5, p[1] - 6)], 2.6, lip, .5)
        return out
    if kind == 'wavy': return brush([L, (300 - w * .6, y - 9), (300 - w * .3, y - 7), (300, y), (300 + w * .3, y + 7), (300 + w * .6, y - 4), R], 4.6, lip, .5, .3)
    if kind == 'o': d = f'M{300-w*.8},{y+3} C{300-w*.8},{y-mo*.75} {300+w*.8},{y-mo*.75} {300+w*.8},{y+3} C{300+w*.85},{y+mo*1.25} {300-w*.85},{y+mo*1.25} {300-w*.8},{y+3}Z'; tt = ''
    elif kind in ('grit', 'teeth'):
        d = f'M{L[0]},{L[1]} C{300-w*.5},{y-2+k*5} {300+w*.5},{y-2+k*5} {R[0]},{R[1]} C{300+w*.72},{y+mo*1.5+k*3} {300-w*.72},{y+mo*1.5+k*3} {L[0]},{L[1]}Z'
        if kind == 'grit' and not talk: d = f'M{300-w},{y-mo*.5} C{300-w*.5},{y-mo*.95} {300+w*.5},{y-mo*.95} {300+w},{y-mo*.5} C{300+w*1.08},{y+mo*.8} {300+w*.8},{y+mo*1.1} {300},{y+mo} C{300-w*.8},{y+mo*1.1} {300-w*1.08},{y+mo*.8} {300-w},{y-mo*.5}Z'
    else: d = f'M{L[0]},{L[1]} C{300-w*.5},{y-3+k*6} {300+w*.5},{y-3+k*6} {R[0]},{R[1]} C{300+w*.7},{y+mo*1.55} {300-w*.7},{y+mo*1.55} {L[0]},{L[1]}Z'
    uid = 'm%d' % (hash((kind, talk, w, k, mo)) % 10**8); out += f'<clipPath id="{uid}"><path d="{d}"/></clipPath>' + fill(d, '#5a1426') + f'<g clip-path="url(#{uid})">'
    if kind in ('grit', 'teeth') and not (kind == 'grit' and talk):
        out += fill(f'M{300-w*1.2},{y-30} H{300+w*1.2} V{y+(mo*.62 if kind=="teeth" and talk else 60)} H{300-w*1.2}Z', '#fffaf2')
        for i in range(-5, 6): out += line(f'M{300+i*w*.22:.1f},{y-30} V{y+60}', '#b9a9b4', 1.5)
        if kind == 'grit': out += line(f'M{300-w},{y+mo*.1} H{300+w}', '#7a5a6a', 2)
    else: out += fill(f'M{300-w},{y-40} H{300+w} V{y+(1 if kind=="open" else -mo*.36)+k*2} Q300,{y+5+k*3} {300-w},{y+k*2}Z', '#fffaf2') + ell(300, y + mo * 1.25, w * .62, mo * .55, '#d8586a')
    return out + '</g>' + line(d, lip, 3.4)

def head_path(c):
    """half: the temples; cheek: the cheekbones; jaw: its corners, jy above the chin; tip: how broad the chin is"""
    w, ch = c.get('half', 100), c['chin']; ck, jw, jy, t = c.get('cheek', w), c.get('jaw', w * .62), c.get('jy', 38), c.get('tip', 16)
    def side(q, back):
        a = [(w, 280), (ck + (ck - w) * .3, 318), (ck + (ck - jw) * .12, ch - jy - 44), (jw, ch - jy), (jw - (jw - t) * .34, ch - jy * .42), (t + (jw - t) * .30, ch), (t * .6, ch + 2)]
        a = a[::-1] if back else a; f = lambda p: f'{300+q*p[0]:.1f},{p[1]:.1f}'; return (f'M{f(a[0])}' if not back else f' Q300,{ch+5} {f(a[0])}') + f' C{f(a[1])} {f(a[2])} {f(a[3])} C{f(a[4])} {f(a[5])} {f(a[6])}'
    return side(-1, False) + side(1, True) + f' C{300+w},196 {300+w*.62},150 300,150 C{300-w*.62},150 {300-w},196 {300-w},280Z'
def face(c, e, talk, under=''):
    """the moving part, on its head: shadows, nose, cheeks, eyes, brows, mouth; under: what the hair throws on it"""
    hd = head_path(c); s = f'<clipPath id="hd"><path d="{hd}"/></clipPath>' + fill(hd, c['skin']) + '<g clip-path="url(#hd)">'
    s += fill(f'M{300+c["half"]*.62},200 C{300+c["half"]*.80},300 {300+c["half"]*.70},370 {300+c["half"]*.22},{c["chin"]+4} L420,{c["chin"]+10} L430,200Z', c['skin2']) + under
    if e['dark']: s += ''.join(ell(300 + q * c['ex'], c['ey'] + c['eh'] * .72, c['ew'] * .85, 10, c['skin3'], f'opacity="{e["dark"]}"') for q in (-1, 1))
    if e['blush']: s += ''.join(ell(300 + q * (c['ex'] + 14), c['ey'] + c['eh'] + 20, 24, 11, c.get('blushc', '#ff7a6a'), f'opacity="{e["blush"]*.42}"') + ''.join(line(f'M{300+q*(c["ex"]+14)+i*9-3},{c["ey"]+c["eh"]+25} l6,-10', c.get('blushc', '#ff7a6a'), 2, f'opacity="{e["blush"]*.7}"') for i in (-1, 0, 1)) for q in (-1, 1))
    s += '</g>' + line(hd, INK, 4)
    ny = c.get('ny', c['ey'] + 47); s += c.get('nose', lambda y: brush([(303, y - 13), (309, y - 4), (311, y + 1), (301, y + 3)], 3.4, c['skin3'], .7) + ell(304, y - 24, 2.6, 7, '#fff', 'opacity=".45"'))(ny)
    if e['crease']: s += ''.join(brush([(300 + q * 6, c['ey'] - c['eh'] - 16), (300 + q * 8, c['ey'] - c['eh'] - 9), (300 + q * 7, c['ey'] - c['eh'] - 4), (300 + q * 5, c['ey'] - c['eh'] + 1)], 3 * e['crease'] + 1, c['skin3'], .5) for q in (-1, 1))
    s += c.get('marks', '') + ''.join(eye(c, q, e, f'e{q+1}') for q in (-1, 1)) + mouth(c, e, talk)
    if e['sweat']: x, y = 300 + c['half'] * .80, c['ey'] - 26; s += fill(f'M{x},{y-16} C{x+4},{y-4} {x+10},{y+3} {x+8},{y+11} C{x+6},{y+19} {x-6},{y+19} {x-8},{y+11} C{x-10},{y+3} {x-4},{y-4} {x},{y-16}Z', '#cfeaff') + line(f'M{x},{y-16} C{x+4},{y-4} {x+10},{y+3} {x+8},{y+11} C{x+6},{y+19} {x-6},{y+19} {x-8},{y+11} C{x-10},{y+3} {x-4},{y-4} {x},{y-16}Z', '#4a78b0', 2.2)
    return s
def neck(c, w=38, top=400, bot=520): return fill(f'M{300-w},{top} C{300-w+3},{bot-60} {300-w-6},{bot-30} {300-w-34},{bot} H{300+w+34} C{300+w+6},{bot-30} {300+w-3},{bot-60} {300+w},{top}Z', c['skin']) + fill(f'M{300-w},{top} V{c["chin"]+16} Q{300+6},{c["chin"]+52} {300+w},{c["chin"]+10} V{top}Z', c['skin3'], 'opacity=".75"') + line(f'M{300-w},{top} C{300-w+3},{bot-60} {300-w-6},{bot-30} {300-w-34},{bot} M{300+w},{top} C{300+w-3},{bot-60} {300+w+6},{bot-30} {300+w+34},{bot}', INK, 3.4)

# ------------------------------------------------------------------ the cast
CAST = {}
def cast(name, exprs):
    def add(f): CAST[name] = (exprs, f); return f
    return add

@cast('clare', ['calm', 'smile', 'worried', 'sad', 'tears', 'surprised', 'angry', 'determined', 'tired', 'doubt', 'shut'])
def clare(e, talk):
    c = dict(jy=40, tip=15, jaw=68, cheek=99, skin='#fbdcc0', skin2='#efbd9f', skin3='#c97f6c', half=98, chin=431, ex=45, ey=322, ew=27, eh=25, slant=.12, fem=1, lash=7.5, iris=('#2b2f7a', '#4c62c8', '#9cc4ff'), brow='#8e2412', my=397, mw=25, lip='#7a2430', look=.25)
    H1, H2, H3, HL = '#d8401f', '#a92a16', '#7d1c14', '#ff8a4a'; s = ''
    # hair behind
    s += fill('M196,250 C150,330 158,470 128,590 C190,640 250,600 300,600 C350,600 412,640 470,590 C444,470 450,330 404,250 C380,160 220,160 196,250Z', H3) + line('M196,250 C150,330 158,470 128,590 M404,250 C450,330 444,470 470,590', INK, 4)
    s += ''.join(brush([(x, 420), (x + d, 480), (x + d * 1.5, 540), (x + d * 2.2, 600)], 5, '#5e1210', .5) for x, d in ((190, -9), (214, -5), (386, 5), (410, 9)))
    s += neck(c)
    # coat, dress, brooch
    s += fill('M240,470 H360 L390,540 H210Z', c['skin']) + fill('M210,500 Q300,560 390,500 L398,690 H202Z', '#f6ecd8') + fill('M300,540 L330,690 H376 L376,506 Q340,536 300,540Z', '#ddcdb8')
    s += fill('M246,478 C190,506 120,520 88,560 C66,590 58,640 54,690 H262 C252,610 246,560 226,512Z', '#2c4f9e') + fill('M354,478 C410,506 480,520 512,560 C534,590 542,640 546,690 H338 C348,610 354,560 374,512Z', '#203a7a')
    s += fill('M88,560 C120,590 128,640 130,690 H54 C58,640 66,590 88,560Z', '#203a7a')
    for d in ('M246,478 C236,500 232,506 226,512 C246,560 252,610 262,690', 'M354,478 C364,500 368,506 374,512 C354,560 348,610 338,690'): s += line(d, INK, 13) + line(d, '#e8b04a', 8) + line(d, '#fff0b8', 2, 'stroke-dasharray="3 9"')
    s += line('M246,478 C190,506 120,520 88,560 C66,590 58,640 54,690 M354,478 C410,506 480,520 512,560 C534,590 542,640 546,690 M130,690 C128,640 120,596 104,572 M470,690 C472,640 480,596 496,572', INK, 4)
    s += fill('M236,486 C214,470 224,446 256,446 C268,476 284,500 300,520 C270,520 250,508 236,486Z', '#3d66c4') + fill('M364,486 C386,470 376,446 344,446 C332,476 316,500 300,520 C330,520 350,508 364,486Z', '#2c4f9e') + line('M236,486 C214,470 224,446 256,446 C268,476 284,500 300,520 C270,520 250,508 236,486Z M364,486 C386,470 376,446 344,446 C332,476 316,500 300,520 C330,520 350,508 364,486Z', INK, 4) + line('M243,484 C228,470 234,456 254,454 M357,484 C372,470 366,456 346,454', '#e8b04a', 4)
    s += ell(300, 528, 17, 19, INK) + ell(300, 528, 13.5, 15.5, '#e8b04a') + ell(300, 528, 8, 10, '#3a8fd8') + ell(297, 523, 3, 4, '#e6f6ff')
    s += face(dict(c, marks=brush([(222, 356), (230, 364), (238, 370), (248, 374)], 3.6, '#d98a78', .5) + brush([(231, 372), (234, 368), (237, 364), (239, 360)], 2.4, '#d98a78', .5)), e, talk, fill('M196,150 H404 V268 C380,300 360,268 340,292 C322,262 300,300 280,276 C262,302 240,270 222,302 L200,330Z', '#dfa189', 'opacity=".75"'))
    # crown and fringe
    s += fill('M190,318 C172,206 212,118 304,116 C396,118 430,206 410,318 C404,290 398,262 386,240 C340,204 262,204 214,240 C202,262 196,290 190,318Z', H1)
    s += fill('M304,116 C396,118 430,206 410,318 C404,290 398,262 386,240 C372,190 344,150 304,116Z', H2)
    s += line('M190,318 C172,206 212,118 304,116 C396,118 430,206 410,318', INK, 4.4)
    s += lock((222, 214), (196, 262), (212, 306), (236, 270), (262, 196), H1, shade=H2) + lock((388, 214), (406, 262), (394, 304), (370, 268), (344, 194), H2, shade=H3)
    s += lock((246, 188), (226, 252), (244, 296), (268, 258), (292, 176), H1, shade=H2) + lock((364, 186), (384, 240), (366, 294), (344, 258), (318, 172), H1, shade=H2)
    s += lock((276, 172), (264, 238), (284, 284), (306, 240), (316, 166), H1, shade=H2) + lock((340, 172), (350, 232), (330, 282), (310, 236), (300, 164), H1, shade=H2)
    s += brush([(216, 214), (236, 180), (266, 164), (296, 160)], 13, HL, .55) + brush([(312, 160), (340, 162), (362, 174), (380, 196)], 9, HL, .4)
    # side locks and the braid
    s += lock((196, 268), (168, 360), (196, 452), (216, 380), (214, 286), H1, 3.4, H2) + lock((404, 268), (432, 360), (406, 450), (386, 380), (388, 286), H2, 3.4, H3)
    b = [(404, 446), (418, 478), (424, 512), (420, 546), (410, 578), (398, 606)]
    for i, (x, y) in enumerate(b): w = 25 - i * 1.6; s += fill(f'M{x-w},{y-14} Q{x-w*.9},{y+22} {x},{y+25} Q{x+w*.9},{y+22} {x+w},{y-14} Q{x},{y+4} {x-w},{y-14}Z', H1) + fill(f'M{x},{y-4} Q{x+2},{y+20} {x},{y+25} Q{x+w*.9},{y+22} {x+w},{y-14} Q{x+w*.5},{y-2} {x},{y-4}Z', H2) + line(f'M{x-w},{y-14} Q{x-w*.9},{y+22} {x},{y+25} Q{x+w*.9},{y+22} {x+w},{y-14}', INK, 3.2) + brush([(x - w * .7, y - 2), (x - w * .5, y + 8), (x - w * .3, y + 13), (x - 3, y + 16)], 3.4, HL, .5)
    s += fill('M380,622 H414 L416,642 H378Z', '#e8b04a') + line('M380,622 H414 L416,642 H378Z', INK, 3.4) + lock((382, 642), (366, 670), (390, 700), (420, 674), (412, 642), H1, 3.2, H2)
    return s + brows(c, e)
def brows(c, e): return ''.join(brow(c, q, e) for q in (-1, 1))
def both(d, col, w=4): return line(d, col, w) + f'<g transform="translate(600,0) scale(-1,1)">{line(d, col, w)}</g>'
def mirror(s): return s + f'<g transform="translate(600,0) scale(-1,1)">{s}</g>'
def coat(col, col2, y=480, wide=212):
    """shoulders and chest, lit from the left"""
    x = 300 - wide; return fill(f'M250,{y} C196,{y+26} {x+44},{y+38} {x+16},{y+76} C{x-4},{y+110} {x-8},{y+160} {x-10},700 H{610-x} C{608-x},{y+160} {604-x},{y+110} {584-x},{y+76} C{556-x},{y+38} 404,{y+26} 350,{y}Z', col) + fill(f'M330,{y+10} C404,{y+26} {556-x},{y+38} {584-x},{y+76} C{604-x},{y+110} {608-x},{y+160} {610-x},700 H360 C372,620 366,540 330,{y+10}Z', col2) + both(f'M250,{y} C196,{y+26} {x+44},{y+38} {x+16},{y+76} C{x-4},{y+110} {x-8},{y+160} {x-10},700', INK)

@cast('desiris', ['cold', 'calm', 'sad', 'smile', 'surprised'])
def desiris(e, talk):
    c = dict(tip=11, jy=50, jaw=57, cheek=89, skin='#eceaf8', skin2='#c9cdec', skin3='#8f97c8', half=89, chin=450, ex=42, ey=320, ew=28, eh=22, slant=.5, fem=1, lash=7.5, iris=('#1f4d94', '#58a6e4', '#d4f6ff'), brow='#8fb4dc', browt=6.5, my=405, mw=20, lip='#4a5aa0', look=-.25, blushc='#7a9be0')
    A, B, C, L = '#eaf4ff', '#b9d6f4', '#83a8dc', '#ffffff'
    s = fill('M200,230 C140,320 168,460 112,690 H488 C432,460 460,320 400,230 C380,150 220,150 200,230Z', C) + both('M200,230 C140,320 168,460 112,690', INK)
    s += ''.join(brush([(x, 400), (x + d, 480), (x + d * 2, 580), (x + d * 3, 680)], 6, '#6a8fc8', .5) for x, d in ((186, -9), (208, -6), (392, 6), (414, 9))) + neck(c, 34)
    s += coat('#2c56a0', '#1f3f7e', 486, 178) + fill('M262,474 L300,600 L338,474 Q300,500 262,474Z', c['skin']) + both('M262,474 L300,600', INK) + both('M256,474 L292,612', '#cfeaff', 5)
    for x, y, r in ((150, 566, 34), (184, 536, 32), (218, 512, 28), (246, 490, 22), (124, 604, 36), (106, 648, 36)): s += mirror(ell(x, y, r + 4, r * .86 + 4, INK))
    for x, y, r in ((150, 566, 34), (184, 536, 32), (218, 512, 28), (246, 490, 22), (124, 604, 36), (106, 648, 36)): s += mirror(ell(x, y, r, r * .86, '#dcebfb') + ell(x - 7, y - 7, r * .55, r * .45, '#fff'))
    s += fill('M288,606 L300,588 L312,606 L300,634Z', '#9fe6ff') + line('M288,606 L300,588 L312,606 L300,634Z M288,606 H312', INK, 3)
    s += face(c, e, talk, fill('M196,150 H404 V252 C350,216 318,190 300,170 C282,190 250,216 196,252Z', '#aab4e0', 'opacity=".8"'))
    s += fill('M196,330 C178,200 222,120 300,118 C378,120 422,200 404,330 C402,276 380,212 300,164 C220,212 198,276 196,330Z', A) + fill('M300,118 C378,120 422,200 404,330 C402,276 380,212 300,164Z', B) + both('M196,330 C178,200 222,120 300,118 M196,330 C198,276 220,212 300,164', INK, 4)
    s += lock((200, 280), (166, 420), (190, 610), (216, 420), (214, 262), A, 3.6, B) + lock((400, 280), (434, 420), (410, 610), (384, 420), (386, 262), B, 3.6, C)
    s += lock((300, 166), (232, 208), (208, 288), (246, 236), (300, 176), A, 3, B) + lock((300, 166), (368, 208), (392, 288), (354, 236), (300, 176), B, 3, C) + brush([(222, 214), (238, 176), (264, 152), (290, 146)], 11, L, .5)
    for x, y, h, w in ((226, 168, 46, 12), (262, 142, 66, 14), (300, 134, 92, 17), (338, 142, 66, 14), (374, 168, 46, 12)): t = (x - 300) * .22; d = f'M{x-w},{y} L{x-w*.7+t},{y-h*.55} L{x+t},{y-h} L{x+w*.7+t},{y-h*.5} L{x+w},{y}Z'; s += fill(d, '#bff0ff') + fill(f'M{x},{y} L{x+t},{y-h} L{x+w*.7+t},{y-h*.5} L{x+w},{y}Z', '#6fc0ee') + line(d, INK, 3.4) + line(f'M{x-w*.4},{y-6} L{x-w*.3+t*.6},{y-h*.55}', '#fff', 2.6)
    s += line('M214,182 C244,146 356,146 386,182', INK, 13) + line('M214,182 C244,146 356,146 386,182', '#8fd0f4', 7)
    return s + brows(c, e)

@cast('hiri', ['smug', 'grin', 'fear', 'sad'])
def hiri(e, talk):
    c = dict(tip=46, jy=36, cheek=113, skin='#f6e6c6', skin2='#dfc49a', skin3='#a8744a', half=101, jaw=88, chin=438, ex=48, ey=318, ew=26, eh=17, slant=.05, lash=6.5, iris=('#4a2414', '#8a4a20', '#d89048'), brow='#2a1410', browt=9, my=394, mw=30, lip='#7a2a20', look=-.2, ny=370, blushc='#e0703a')
    T, T2, T3 = '#d49a6c', '#b0744a', '#8a5434'
    s = fill('M240,158 C232,96 262,78 300,78 C338,78 368,96 360,158Z', '#24120e') + fill('M282,92 C270,40 286,14 312,20 C330,26 326,60 318,92Z', '#2a1612') + line('M282,92 C270,40 286,14 312,20 C330,26 326,60 318,92', INK, 4) + brush([(292, 80), (288, 54), (294, 38), (304, 32)], 5, '#6a4030', .5)
    s += fill('M196,300 C172,288 168,340 188,360 L204,364Z', T) + fill('M404,300 C428,288 432,340 412,360 L396,364Z', T2) + both('M196,300 C172,288 168,340 188,360 L204,364 M184,318 C180,330 186,342 194,346', INK, 3.6)
    s += both('M186,360 V392', '#e8b04a', 6) + mirror(ell(186, 398, 9, 9, '#e8b04a', f'stroke="{INK}" stroke-width="3"')) + neck(dict(c, skin=T, skin3=T3), 48)
    s += coat(T, T2, 486, 206) + fill('M94,560 C180,520 330,520 420,690 H84Z', '#e87820') + fill('M94,560 C130,600 150,650 150,690 H84Z', '#b8501a') + line('M94,556 C190,516 330,522 424,690 M150,690 C150,650 140,610 118,580 M230,560 C270,600 290,640 296,690 M180,556 C216,600 232,650 234,690', INK, 4) + line('M100,570 C190,532 316,536 404,690', '#ffcf5a', 5)
    for i in range(15):
        a = math.pi * (.06 + .88 * i / 14); x, y = 300 + 104 * math.cos(a), 482 + 84 * math.sin(a); s += ell(x, y, 15, 15, INK) + ell(x, y, 12, 12, '#a8321c' if i != 7 else '#ffcf5a') + ell(x - 4, y - 4, 4, 3.4, '#f08a60' if i != 7 else '#fff4c0')
    s += face(c, e, talk) + fill('M200,300 C196,190 240,148 300,148 C360,148 404,190 400,300 C392,250 360,214 300,214 C240,214 208,250 200,300Z', T) + fill('M300,148 C360,148 404,190 400,300 C392,250 360,214 316,214 C350,200 340,160 300,148Z', T2) + line('M201,292 C198,190 240,148 300,148 C360,148 402,190 399,292', INK, 4) + brush([(222, 232), (232, 196), (258, 174), (284, 168)], 10, '#f0c498', .5)
    s += fill('M240,150 C262,136 338,136 360,150 C340,166 260,166 240,150Z', '#24120e') + ell(300, 252, 12, 14, INK) + ell(300, 252, 9, 11, '#ffc83c') + ell(297, 248, 3, 4, '#fff6cc')
    return s + brows(c, e)
E['smug'] = ex(up=0, low=.12, inner=3, outer=8, arch=1.6, mouth='line', mw=1.3, curl=1)

@cast('spirolo', ['grin', 'mad', 'surprised'])
def spirolo(e, talk):
    c = dict(tip=6, jy=56, cheek=89, skin='#eef8f0', skin2='#b9d8d2', skin3='#5f9a98', half=92, jaw=52, chin=456, ex=46, ey=314, ew=32, eh=21, slant=1.1, lash=9, white='#17262e', iris=('#ffb81e', '#ffe650', '#fffbd0'), pupil='#5a2600', irisk=.92, brow='#0c3a48', browt=9, my=396, mw=24, lip='#0c3a48', ny=364, nose=lambda y: line(f'M296,{y-6} l-3,8 M305,{y-6} l3,8', '#5f9a98', 3), look=-.3)
    A, B, C, Y = '#1a9698', '#10666e', '#0a3c48', '#f8e060'
    s = fill('M226,180 C262,150 250,70 334,18 C326,80 352,140 374,180Z', B) + line('M226,180 C262,150 250,70 334,18 C326,80 352,140 374,180', INK, 4) + fill('M270,170 C284,130 280,80 326,34 C316,90 322,130 330,170Z', A) + neck(dict(c, skin=C, skin3='#062630'), 40)
    s += coat(A, B, 478, 200) + fill('M226,490 L300,600 L374,490 L396,510 L300,652 L204,510Z', Y) + fill('M300,600 L374,490 L396,510 L300,652Z', '#d8a828') + line('M226,490 L300,600 L374,490 L396,510 L300,652 L204,510Z', INK, 4) + mirror(line('M120,560 C160,590 180,640 184,690', INK, 4) + line('M96,610 L150,600 M92,640 L158,630', Y, 7))
    s += fill('M196,440 C230,500 370,500 404,440 L410,486 C360,530 240,530 190,486Z', C) + line('M196,440 C230,500 370,500 404,440 L410,486 C360,530 240,530 190,486Z', INK, 4)
    s += face(c, e, talk, fill('M190,140 H410 V300 L300,232 L190,300Z', '#6fb0ae', 'opacity=".8"'))
    s += fill('M190,440 C158,320 178,128 300,122 C422,128 442,320 410,440 C404,420 408,380 404,330 C396,262 350,232 300,216 C250,232 204,262 196,330 C192,380 196,420 190,440Z', A) + fill('M300,122 C422,128 442,320 410,440 C404,420 408,380 404,330 C396,262 350,232 300,216Z', B) + both('M190,440 C158,320 178,128 300,122 M190,440 C196,420 192,380 196,330 C204,262 250,232 300,216', INK, 4.4)
    s += mirror(fill('M206,248 L276,196 L262,222 L212,276Z', Y) + line('M206,248 L276,196 L262,222 L212,276Z', INK, 3)) + brush([(188, 250), (196, 200), (222, 164), (256, 146)], 9, '#7ae0d8', .5) + mirror(fill('M222,372 L206,398 L236,388Z', B) + fill('M216,350 L200,366 L228,366Z', B))
    return s

def twin(e, talk, K, K2, K3, F, side):
    c = dict(tip=30, jy=42, cheek=106, skin='#fffaf6', skin2='#e6dbe6', skin3='#b89ab0', half=100, jaw=77, chin=414, ex=49, ey=328, ew=27, eh=26, slant=.1, fem=1, lash=8, iris=('#1c1026', '#3c2038', '#a02840'), pupil='#08040c', brow='#2a1a2a', browt=6, browup=16, my=384, mw=13, lip='#d01830', lipw=9, ny=368, look=-.2 * side, blushc='#ff6a78')
    c['nose'] = lambda y: brush([(300, y - 4), (303, y), (304, y + 2), (298, y + 3)], 3, c['skin3'], .7); e = dict(e, blush=max(e['blush'], .8)); A, B, HL = '#1d1826', '#0f0b16', '#5a4e78'
    s = fill('M186,220 C160,320 168,420 172,506 H428 C432,420 440,320 414,220Z', B) + both('M186,220 C160,320 168,420 172,506', INK) + neck(c, 32) + coat(K, K2, 480, 214)
    s += fill('M350,470 L262,690 H180 L320,500Z', K) + fill('M256,470 L236,512 L330,690 H372 L262,486Z', F) + fill('M352,466 L372,506 L276,690 H232 L336,480Z', K3) + line('M256,470 L236,512 L326,690 M262,484 L372,690 M352,466 L372,506 L276,690 M340,478 L232,690', INK, 4)
    for x, y, r in ((130, 600, 22), (188, 640, 17), (456, 590, 20), (490, 650, 24), (420, 654, 15)): s += ''.join(ell(x + r * .62 * math.cos(a * 1.2566 + x), y + r * .62 * math.sin(a * 1.2566 + x), r * .5, r * .5, F) for a in range(5)) + ell(x, y, r * .28, r * .28, '#f0b848')
    s += fill('M206,146 C196,70 404,70 394,146Z', A) + line('M206,146 C196,70 404,70 394,146', INK, 4) + brush([(236, 108), (262, 90), (300, 86), (330, 92)], 7, HL, .5) + line('M150,120 L262,132 M450,120 L338,132', INK, 13) + line('M150,120 L262,132 M450,120 L338,132', '#f0b848', 7)
    fx = 176 if side < 0 else 424; s += ''.join(ell(fx + 22 * math.cos(a * 1.2566 - 1.57), 128 + 22 * math.sin(a * 1.2566 - 1.57), 19, 19, INK) for a in range(5)) + ''.join(ell(fx + 22 * math.cos(a * 1.2566 - 1.57), 128 + 22 * math.sin(a * 1.2566 - 1.57), 16, 16, '#e01830' if K != '#b8203a' else '#ffe6ea') for a in range(5)) + ell(fx, 128, 9, 9, '#f0b848')
    s += line(f'M{fx-6},154 V214 M{fx+8},154 V200', INK, 5) + line(f'M{fx-6},154 V214 M{fx+8},154 V200', '#f0b848', 2.4, 'stroke-dasharray="6 4"') + face(c, e, talk, fill('M190,150 H410 V292 H190Z', '#c8b4cc', 'opacity=".8"'))
    s += fill('M190,440 C176,300 180,140 300,130 C420,140 424,300 410,440 L388,440 C392,380 394,320 390,276 H210 C206,320 208,380 212,440Z', A) + fill('M300,130 C420,140 424,300 410,440 L388,440 C392,380 394,320 390,276 H330 C340,220 330,160 300,130Z', B) + line('M190,440 C176,300 180,140 300,130 C420,140 424,300 410,440 L388,440 C392,380 394,320 390,276 H210 C206,320 208,380 212,440Z', INK, 4)
    s += ''.join(line(f'M{x},{272} Q{300+(x-300)*.8},{200} {300+(x-300)*.35},{146}', '#07050c', 2.4) for x in range(228, 380, 18)) + brush([(206, 222), (244, 204), (300, 200), (352, 206)], 10, HL, .45)
    return s
@cast('dollr', ['smile', 'grin', 'mad'])
def dollr(e, talk): return twin(e, talk, '#b8203a', '#86142a', '#f0b848', '#ffd9c4', -1)
@cast('dollb', ['smile', 'grin', 'mad'])
def dollb(e, talk): return twin(e, talk, '#2c2636', '#1c1824', '#c02038', '#e8364a', 1)

@cast('amblico', ['calm', 'smirk', 'sad', 'angry', 'smile'])
def amblico(e, talk):
    c = dict(tip=11, jy=52, cheek=90, skin='#ecdadd', skin2='#c8aebc', skin3='#8a6684', half=93, jaw=60, chin=450, ex=44, ey=322, ew=27, eh=20, slant=.35, lash=7, iris=('#5a1c8c', '#b04ae8', '#f4b8ff'), brow='#7a7098', browt=7.5, my=406, mw=22, lip='#5a2a4a', look=-.25)
    A, B, C, L = '#c9c2e2', '#9a90c0', '#6a6094', '#f0edff'
    s = fill('M190,250 C170,330 176,410 196,470 H404 C424,410 430,330 410,250Z', C) + both('M190,250 C170,330 176,410 196,470', INK) + neck(c, 36) + coat('#54307e', '#3a1e5c', 486, 202)
    s += fill('M262,486 L300,560 L338,486 V690 H262Z', '#dfe2f4') + fill('M300,560 L338,486 V690 H300Z', '#b4b8d8') + ''.join(ell(300, y, 6.5, 6.5, INK) + ell(299, y - 1, 4, 4, '#b04ae8') for y in (590, 626, 662))
    s += mirror(fill('M262,486 C250,450 220,430 184,420 C170,470 190,520 232,556 L262,690 H286 C290,610 280,540 262,486Z', '#2a1546') + line('M262,486 C250,450 220,430 184,420 C170,470 190,520 232,556 L262,690 M262,486 C280,540 290,610 286,690', INK, 4) + line('M250,480 C238,456 220,444 194,436', '#8a5ac8', 4))
    s += face(c, e, talk, fill('M196,150 H404 V276 C340,300 300,240 270,280 L230,330 L196,300Z', '#a890b4', 'opacity=".75"'))
    s += fill('M192,340 C164,200 214,112 306,112 C400,114 436,206 408,340 C406,290 396,250 372,224 C330,200 250,206 222,240 C206,270 198,300 192,340Z', A) + fill('M306,112 C400,114 436,206 408,340 C406,290 396,250 372,224 C364,180 340,140 306,112Z', B) + line('M192,340 C164,200 214,112 306,112 C400,114 436,206 408,340', INK, 4.4)
    s += lock((200, 250), (172, 330), (196, 410), (214, 340), (228, 236), A, 3.2, B) + lock((400, 250), (430, 330), (404, 404), (388, 340), (374, 236), B, 3.2, C)
    s += brows(c, e)
    s += lock((262, 168), (212, 230), (214, 300), (250, 262), (300, 160), A, 3, B) + lock((286, 158), (262, 232), (276, 292), (306, 250), (322, 156), A, 3, B)
    s += fill('M296,150 C300,240 320,330 366,398 C402,350 414,260 384,190 C362,160 330,146 296,150Z', A) + fill('M340,152 C352,240 360,320 366,398 C402,350 414,260 384,190 C372,170 356,158 340,152Z', B) + line('M296,150 C300,240 320,330 366,398 C402,350 414,260 384,190', INK, 3.6) + ''.join(brush([(312 + i * 18, 172), (318 + i * 17, 240), (334 + i * 12, 310), (356 + i * 5, 372)], 3.4, C, .5) for i in range(1, 4))
    return s + brush([(214, 222), (232, 182), (262, 158), (292, 150)], 12, L, .5) + brush([(322, 176), (326, 206), (334, 236), (342, 256)], 8, L, .4)

@cast('king', ['calm', 'smirk', 'smile', 'cold', 'surprised', 'pain'])
def king(e, talk):
    c = dict(tip=52, jy=30, cheek=101, skin='#dcae8c', skin2='#b98566', skin3='#7a4a3a', half=100, jaw=86, chin=444, ex=44, ey=320, ew=25, eh=16, slant=.25, lash=7, iris=('#2a2018', '#6a5030', '#d0a060'), brow='#4a4240', browt=11, browup=17, my=406, mw=27, lip='#1e0a0c', lipw=6, ny=368, look=-.25)
    c['nose'] = lambda y: brush([(308, y - 48), (318, y - 20), (322, y - 4), (306, y + 6)], 5, c['skin3'], .8) + brush([(290, y + 2), (286, y - 2), (284, y - 6), (288, y - 11)], 3, c['skin3'], .5) + ell(302, y - 18, 3.4, 11, '#fff', 'opacity=".35"')
    G, G2, G3 = '#7c736e', '#574f4e', '#3a3434'
    s = fill('M196,250 C176,320 184,400 204,450 H396 C416,400 424,320 404,250Z', G2) + both('M196,250 C176,320 184,400 204,450', INK) + neck(c, 50) + coat('#a01c30', '#741222', 484, 222)
    s += fill('M236,520 L300,560 L364,520 V690 H236Z', '#2e2438') + fill('M300,560 L364,520 V690 H300Z', '#1e1828') + line('M300,560 V690', '#f4bc48', 7) + mirror(line('M262,600 C280,590 290,600 296,612 M258,640 C278,628 290,640 296,652', '#f4bc48', 5))
    d = 'M232,452 C176,470 120,500 92,548 C120,580 170,590 214,566 L246,690 H284 C286,620 270,540 300,500 C262,496 244,480 232,452Z'; s += mirror(fill(d, '#f6efe2') + line(d, INK, 4) + ''.join(fill(f'M{x},{y} q-7,10 -3,24 q4,6 8,0 q4,-14 -5,-24Z', '#2a2020') for x, y in ((150, 520), (196, 500), (182, 545), (232, 540), (236, 490), (252, 590), (268, 636), (120, 545))))
    s += ell(300, 512, 23, 25, INK) + ell(300, 512, 19, 21, '#f4bc48') + ell(300, 512, 12, 14, '#c01c34') + ell(296, 506, 4, 5, '#ffb0b8')
    s += face(c, e, talk, fill('M196,150 H404 V262 Q300,232 196,262Z', '#a87258', 'opacity=".7"') + fill('M196,330 C206,400 230,396 256,384 C280,372 320,372 344,384 C370,396 394,400 404,330 V460 H196Z', G) + fill('M344,384 C370,396 394,400 404,330 V460 H316 C340,440 350,410 344,384Z', G2))
    s += ''.join(brush([(300 + q * (c['ex'] + 20), 340), (300 + q * (c['ex'] + 28), 344), (300 + q * (c['ex'] + 34), 350), (300 + q * (c['ex'] + 37), 357)], 3, c['skin3'], .5) + brush([(300 + q * 33, 372), (300 + q * 41, 380), (300 + q * 44, 386), (300 + q * 44, 392)], 3, c['skin3'], .5) for q in (-1, 1))
    s += fill('M250,390 C268,376 288,378 300,386 C312,378 332,376 350,390 C334,390 318,396 300,394 C282,396 266,390 250,390Z', G2) + fill('M262,428 C240,470 268,506 300,524 C332,506 360,470 338,428 C320,424 280,424 262,428Z', G) + fill('M300,524 C332,506 360,470 338,428 C330,470 316,500 300,524Z', G2) + line('M250,440 C240,474 268,508 300,524 C332,508 360,474 350,440', INK, 4) + ''.join(brush([(x, 438), (x * .9 + 30, 462), (x * .7 + 90, 484), (x * .5 + 150, 504)], 3, G3, .5) for x in (274, 292, 310, 328))
    s += fill('M196,310 C180,230 216,170 300,168 C384,170 420,230 404,310 C396,270 380,246 356,236 C320,226 280,226 244,236 C220,246 204,270 196,310Z', G) + fill('M340,172 C400,190 418,240 404,310 C396,270 380,246 356,236Z', G2) + both('M196,310 C180,230 216,170 300,168', INK) + lock((204, 262), (184, 320), (204, 372), (212, 320), (222, 254), G, 3, G2) + lock((396, 262), (416, 320), (396, 372), (388, 320), (378, 254), G2, 3, G3)
    d = 'M204,214 L188,96 L238,150 L264,72 L300,138 L336,72 L362,150 L412,96 L396,214 Q300,178 204,214Z'; s += fill(d, '#f4bc48') + fill('M300,138 L336,72 L362,150 L412,96 L396,214 Q350,196 300,195Z', '#c88a28') + line(d, INK, 4.6) + line('M207,202 Q300,166 393,202', '#fff0b0', 4) + ''.join(ell(x, y, 9, 9, INK) + ell(x, y, 6, 6, '#e8384a') for x, y in ((188, 94), (264, 70), (336, 70), (412, 94))) + ''.join(ell(x, y, 8, 9, INK) + ell(x, y, 5.4, 6.4, q) for x, y, q in ((248, 180, '#3a8fd8'), (300, 172, '#e8384a'), (352, 180, '#3a8fd8')))
    return s + brows(c, e)

@cast('seam', ['still', 'fast'])
def seam(e, talk):
    c = dict(tip=28, jy=46, cheek=97, skin='#fbf4ea', skin2='#dccfc4', skin3='#a08878', half=92, jaw=74, chin=430, ex=45, ey=322, ew=27, eh=25, slant=0, fem=1, lash=7, white='#f4fbff', iris=('#7a5a28', '#d8a040', '#fff0b0'), pupil='#1a1008', brow='#7a4c2a', browt=4.5, my=394, mw=12, lip='#c01c30', lipw=9, look=0, ny=366, blushc='#ff8a7a')
    R, R2, BR, BR2 = '#d02c3c', '#961a2a', '#d8a04a', '#8a5a28'
    s = ''.join(ell(300, y, w, 13, INK) + ell(300, y, w - 4, 9.5, BR) + ell(300 + w * .4, y, w * .5, 8, BR2, 'opacity=".7"') + ell(300 - w * .4, y - 3, w * .3, 3, '#fff0c0') for y, w in ((436, 38), (456, 42), (476, 48)))
    s += coat('#c08a3a', '#8a5a28', 486, 196) + ''.join(line(f'M{x},{y} C{x+40},{y+20} {560-x},{y+20} {600-x},{y}', '#5a3818', 4) for x, y in ((170, 540), (150, 600), (140, 660))) + ell(300, 600, 62, 66, INK) + ell(300, 600, 56, 60, '#3a2414') + ell(300, 600, 40, 42, '#7a2a18') + ell(300, 600, 24, 26, '#ff7a3a') + ell(296, 594, 10, 11, '#fff0a0') + ''.join(line(f'M{300+52*math.cos(a*.785):.0f},{600+56*math.sin(a*.785):.0f} L{300+40*math.cos(a*.785):.0f},{600+44*math.sin(a*.785):.0f}', '#d8a04a', 5) for a in range(8))
    s += mirror(ell(112, 566, 42, 40, INK) + ell(112, 566, 37, 35, BR) + ell(104, 556, 14, 10, '#fff0c0') + ell(112, 566, 9, 9, BR2) + line('M104,566 h16', INK, 3))
    s += face(c, dict(e, blush=.9), talk, line('M330,150 L322,196 L340,226 L330,262 L348,284 M340,226 L366,240', '#8a7468', 3.4)) + line('M252,412 L250,446 M348,412 L350,446', '#6a5448', 3) + mirror(ell(208, 330, 7, 7, INK) + ell(208, 330, 4.4, 4.4, BR))
    s += ''.join(brush([(300 + q * (45 - 14), 350), (300 + q * 45, 356), (300 + q * 56, 354), (300 + q * 66, 346)], 3, '#a08878', .5) for q in (-1, 1))
    s += fill('M190,268 C170,150 226,92 300,90 C374,92 430,150 410,268 Q300,214 190,268Z', R) + fill('M300,90 C374,92 430,150 410,268 Q370,246 330,238 C352,180 340,120 300,90Z', R2) + line('M190,268 C170,150 226,92 300,90 C374,92 430,150 410,268 Q300,214 190,268Z', INK, 4.6) + ''.join(line(f'M300,92 C{300+x*.8},130 {300+x*1.05},190 {300+x},{248-abs(x)*-.12}', '#7a1424', 3) for x in (-70, -30, 34, 74)) + brush([(210, 200), (218, 158), (244, 128), (274, 116)], 11, '#ff8a86', .5)
    s += line('M190,268 Q300,214 410,268', INK, 15) + line('M190,268 Q300,214 410,268', '#f6efe4', 9) + line('M194,268 Q300,216 406,268', '#d0b89a', 2.4, 'stroke-dasharray="8 7"')
    for x, y, a, q in ((236, 130, -.5, '#8fd0ff'), (272, 108, -.2, '#fff'), (318, 104, .1, '#ffd070'), (352, 122, .4, '#8fd0ff'), (384, 160, .7, '#fff')): X, Y = x + 62 * math.sin(a), y - 62 * math.cos(a); s += line(f'M{x},{y} L{X:.0f},{Y:.0f}', INK, 7) + line(f'M{x},{y} L{X:.0f},{Y:.0f}', '#e6eefc', 3) + ell(X, Y, 10, 10, INK) + ell(X, Y, 7, 7, q)
    return s
E['still'] = ex(up=.98, low=0, lid=0, iris=.8, inner=6, outer=4, arch=1.4, mouth='line', mw=1, curl=.1); E['fast'] = ex(up=1.3, low=0, lid=0, iris=.45, inner=10, outer=10, arch=1.6, mouth='o', mw=.8, mo=9)

@cast('guard', ['calm', 'pain'])
def guard(e, talk):
    s = coat('#4a4568', '#2f2a48', 480, 214) + mirror(fill('M84,560 C110,520 170,506 214,520 C210,560 160,590 96,596Z', '#c8a464') + line('M84,560 C110,520 170,506 214,520 C210,560 160,590 96,596Z', INK, 4) + ''.join(line(f'M{x},{590-i*2} v34', '#c8a464', 6) for i, x in enumerate((104, 124, 144, 164, 184)))) + fill('M236,470 H364 L350,520 H250Z', '#221e30') + line('M236,470 H364 L350,520 H250Z', INK, 4) + line('M300,520 V690', INK, 4) + ''.join(ell(318, y, 9, 9, INK) + ell(317, y - 1, 6, 6, '#c8a464') for y in (560, 610, 660))
    d = 'M236,160 C164,210 164,410 236,462 H364 C436,410 436,210 364,160Z'; dim = e['mouth'] == 'grit'; A, B, C = ('#ffb04a', '#e8741e', '#fff0a8') if not dim else ('#c8783a', '#8a4620', '#ffc870')
    s += fill(d, A) + f'<clipPath id="hd"><path d="{d}"/></clipPath><g clip-path="url(#hd)">' + ell(300, 330, 96, 118, C, 'opacity=".55"') + ell(300, 340, 58, 78, '#fffbe0', 'opacity=".6"' if not dim else 'opacity=".25"') + fill('M352,150 C420,230 420,400 340,470 H450 V150Z', B, 'opacity=".75"') + ''.join(line(f'M150,{y} Q300,{y+22+(y-310)*.10:.0f} 450,{y}', '#a84a14', 4) for y in range(180, 450, 34)) + (line('M392,190 L366,232 L382,262 L352,300', INK, 5) + line('M366,232 L340,226', INK, 4) if dim else '') + '</g>' + line(d, INK, 5)
    o = 0 if e['up'] < .06 else .62 if dim else 1
    for q in (-1, 1): X = lambda u: 300 + q * u; s += fill(f'M{X(22)},{318+8*(1-o)} C{X(40)},{300-20*o+(10 if dim else 0)} {X(70)},{282-14*o+(26 if dim else 0)} {X(82)},{284+(24 if dim else 0)} C{X(80)},{314+18*o} {X(50)},{322+16*o} {X(22)},{318+8*(1-o)}Z', '#2a0e08') + (ell(X(54), 312 + (8 if dim else 0), 7 * o, 8 * o, '#ff5a1e') + ell(X(54), 311 + (8 if dim else 0), 3 * o, 4 * o, '#fff2a0') if o else '')
    m = 20 if talk else 7; k = -1 if dim else 1; top = [(236 + i * 16, 388 + k * (-10 * abs(i - 4) / 4 + (7 if i % 2 else -3))) for i in range(9)]; s += fill(P(top + [(x, y + m + (5 if i % 2 else 0)) for i, (x, y) in enumerate(top)][::-1]), '#2a0e08') + line(P(top + [(x, y + m + (5 if i % 2 else 0)) for i, (x, y) in enumerate(top)][::-1]), '#2a0e08', 3)
    s += fill('M232,170 C240,120 360,120 368,170Z', '#2a2438') + line('M232,170 C240,120 360,120 368,170Z', INK, 4.6) + line('M300,130 C276,96 324,96 300,130', INK, 11) + line('M300,130 C276,96 324,96 300,130', '#c8a464', 5) + fill('M240,454 H360 V476 H240Z', '#2a2438') + line('M240,454 H360 V476 H240Z', INK, 4.6) + brush([(206, 250), (196, 290), (196, 330), (204, 370)], 9, '#fff6d0', .5)
    return s

# ------------------------------------------------------------------ SVG -> pixels -> sheet
RIM = '<filter id="rim" x="-5%" y="-5%" width="110%" height="110%"><feMorphology in="SourceAlpha" operator="dilate" radius="3" result="a"/><feFlood flood-color="' + INK + '"/><feComposite in2="a" operator="in" result="ink"/><feMorphology in="SourceAlpha" operator="dilate" radius="6.5" result="b"/><feFlood flood-color="' + GOLD + '"/><feComposite in2="b" operator="in" result="gold"/><feMerge><feMergeNode in="gold"/><feMergeNode in="ink"/><feMergeNode in="SourceGraphic"/></feMerge></filter>'
def paint(name):
    """every expression, three states each: closed, talking, eyes shut"""
    exprs, f = CAST[name]; cells = []   # head room: crowns and top-knots are tall
    dy = HEAD.get(name, 0)
    for x in exprs:
        for st in range(3): e = dict(E[x]) if isinstance(x, str) else x; e.update(up=0) if st == 2 else 0; cells.append(f(e, st == 1))
    cols, d = 6, tempfile.mkdtemp(); rows = -(-len(cells) // cols)
    html = '<body style="margin:0;background:transparent">' + ''.join(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="{VX} {VY+dy} {W/ZOOM} {H/ZOOM}" style="position:absolute;left:{i%cols*W}px;top:{i//cols*H}px;overflow:hidden">{RIM}<g filter="url(#rim)">{uniq(s, i)}</g></svg>' for i, s in enumerate(cells))
    open(d + '/p.html', 'w').write(html)
    chrome = subprocess.Popen([CHROME, '--headless=new', '--disable-gpu', '--hide-scrollbars', '--force-device-scale-factor=1', '--default-background-color=00000000', f'--user-data-dir={d}/u', f'--window-size={cols*W},{rows*H}', f'--screenshot={d}/p.png', f'file://{d}/p.html'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    for _ in range(600):                    # Chrome sometimes writes the picture and then never leaves: do not wait for it
        if os.path.exists(d + '/p.png') and open(d + '/p.png', 'rb').read()[-8:-4] == b'IEND': break
        time.sleep(.1)
    chrome.terminate(); chrome.wait()
    im = Image.open(d + '/p.png').convert('RGBA'); shutil.rmtree(d, ignore_errors=True); return exprs, [im.crop((i % cols * W, i // cols * H, (i % cols + 1) * W, (i // cols + 1) * H)) for i in range(len(cells))]
def uniq(s, i):
    for k in ('hd', 'e0', 'e2'): s = s.replace(f'id="{k}"', f'id="{k}_{i}"').replace(f'url(#{k})', f'url(#{k}_{i})')
    return s
def size(n): cols = min(5, n); return cols, W + cols * (PW + 2), max(H, -(-n // cols) * (PH + 2))   # under 2048 each way: every browser takes that
def sheet(name):
    exprs, ims = paint(name); cols, w, h = size(len(ims)); out = Image.new('RGBA', (w, h)); out.paste(ims[0], (0, 0))
    for i, im in enumerate(ims): out.paste(im.crop((PX - 1, top(name) - 1, PX + PW + 1, top(name) + PH + 1)), (W + i % cols * (PW + 2), i // cols * (PH + 2)))
    p = f'{ROOT}/art/solstice/face_{name}.png'; out.quantize(256, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE).save(p, optimize=True); print(name, len(exprs), 'expressions', out.size, os.path.getsize(p) // 1024, 'KB')
def index():
    o = ['// face_index.h - GENERATED by tools/faces/faces.py. Do not edit.', '#pragma once', 'namespace sol {', 'struct FaceDef { const char* name; int w, h, cols, n, py; const char* expr[12]; };', f'static const int FACE_W={W}, FACE_H={H}, FACE_PX={PX}, FACE_PW={PW}, FACE_PH={PH};', 'static const FaceDef FACES[] = {']
    for n, (x, _) in CAST.items(): cols, w, h = size(len(x) * 3); o.append('  {"%s",%d,%d,%d,%d,%d,{%s}},' % (n, w, h, cols, len(x), top(n), ','.join(f'"{q}"' for q in x)))
    open(f'{ROOT}/src/solstice/face_index.h', 'w').write('\n'.join(o + ['};', f'static const int FACE_COUNT={len(CAST)};', '}', '']))
if __name__ == '__main__':
    a = sys.argv[1:]
    if a and a[0] == '--look':
        x, ims = paint(a[2]); st = int(a[3]) if len(a) > 3 else 0; pick = ims[st::3]; k = min(5, len(pick)); o = Image.new('RGB', (k * 400, -(-len(pick) // k) * 453), (40, 44, 78))
        for i, im in enumerate(pick): im = im.resize((400, 453), Image.LANCZOS); o.paste(im, (i % k * 400, i // k * 453), im)
        o.save(a[1])
    else:
        from concurrent.futures import ThreadPoolExecutor
        list(ThreadPoolExecutor(3).map(sheet, a or list(CAST))); index()
