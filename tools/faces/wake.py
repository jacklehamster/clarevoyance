#!/usr/bin/env python3
"""wake.py OUTDIR [letters] - they struggle to wake up, just before the modern world (chapter 8): arc_wake_a.jpg .. _g.jpg (make arcana).

Their faces of over there (gown, wheel), as near as the screen allows, on a white pillow under a hard lamp; a wire on each temple.
Nobody ever says what it is."""
import sys, random
from faces import *
import faces as base
from PIL import Image, ImageFilter, ImageEnhance, ImageDraw
import numpy as np
PW_, PH_, BIG = 960, 688, 1500
def near(who, e, zoom, extra=''):
    """the portrait of `who`, its face in the middle of a square of BIG pixels"""
    g = base.paint.__globals__; k = {n: g[n] for n in ('W', 'H', 'VX', 'VY', 'ZOOM')}; g.update(W=BIG, H=BIG, VX=306 - BIG / 2 / zoom, VY=335 - BIG / 2 / zoom, ZOOM=zoom); f0 = CAST[who][1]
    CAST['_wake'] = (['shut'], lambda _e, _t: f0(e, False) + extra)
    try: return base.paint('_wake')[1][0]
    finally: g.update(k); del CAST['_wake']
def pillow(seed, light):
    """white cloth, creased, out of focus"""
    r = np.random.RandomState(seed); y, x = np.mgrid[0:PH_, 0:PW_].astype(float); z = np.zeros((PH_, PW_))
    for _ in range(16): a = r.uniform(0, 3.14); u = (x - r.uniform(0, PW_)) * math.cos(a) + (y - r.uniform(0, PH_)) * math.sin(a); v = -(x - PW_ / 2) * math.sin(a) + (y - PH_ / 2) * math.cos(a); z += r.uniform(-.09, .09) * np.exp(-(u / r.uniform(18, 70)) ** 2) * np.exp(-(v / 420) ** 2)
    lit = np.clip(.60 + z + .30 * np.exp(-(((x - light[0]) / 520) ** 2 + ((y - light[1]) / 420) ** 2)), 0, 1.05)[..., None]; return Image.fromarray(np.uint8(np.clip(lit * np.array([222, 232, 236.]), 0, 255))).filter(ImageFilter.GaussianBlur(5)).convert('RGBA')
def wire(side):
    x, y = (398, 282) if side > 0 else (212, 288); return line(f'M{x},{y} C{x+side*40},{y-10} {x+side*60},{y-60} {x+side*110},{y-90}', '#3a4a58', 2.2) + line(f'M{x},{y} C{x+side*40},{y-10} {x+side*60},{y-60} {x+side*110},{y-90}', '#c8d4dc', 1.0) + ell(x, y, 9.5, 9.5, '#a8b4bc') + ell(x, y, 8.4, 8.4, '#f2f6f8') + ell(x, y, 3, 3, '#8a98a4')
def page(who, e, tilt, zoom, at, light, seed, glare=0, blur=0, wires=True):
    im = near(who, dict(E['calm'], **e), zoom, wire(1 if who == 'gown' else -1) if wires else '').rotate(tilt, Image.BICUBIC); p = pillow(seed, light); box = (int(PW_ / 2 + at[0] - BIG / 2), int(PH_ / 2 + at[1] - BIG / 2))
    lay = Image.new('RGBA', (PW_, PH_)); lay.paste(im, box); sh = lay.split()[3].filter(ImageFilter.GaussianBlur(26)); d = Image.new('RGBA', (PW_, PH_), (40, 58, 74, 255)); q = Image.new('L', (PW_, PH_)); q.paste(sh, (-int((light[0] - PW_ / 2) * .06), 26)); p = Image.composite(d, p, q.point(lambda v: int(v * .55))); p.alpha_composite(lay)
    a = np.asarray(p.convert('RGB'), float) / 255; y, x = np.mgrid[0:PH_, 0:PW_].astype(float); l = np.exp(-(((x - light[0]) / 560) ** 2 + ((y - light[1]) / 460) ** 2))[..., None]; a = a * (.46 + .72 * l) * np.array([.94, 1.0, 1.04]); a = a + glare * l ** 3 * np.array([1.0, 1.04, 1.08]); a = np.where(a > .8, .8 + (a - .8) * .55, a)
    g = np.random.RandomState(seed + 9).normal(0, .004, (PH_, PW_, 1)); out = Image.fromarray(np.uint8(np.clip(a + g, 0, 1) * 255)); return out.filter(ImageFilter.GaussianBlur(blur)) if blur else out
o_eye = base.eye
def eye(m, far, e):
    """so near, the lashes of a shut eye are counted: each one is a hair, longer towards the temple"""
    if e['open'] >= .06: return o_eye(m, far, e)
    s = 1 if far else -1; cx = m['fx'] if far else m['nx']; y = m['ey'] - 2 * far; w = m['ew'] * (.80 if far else 1); h = m['eh']; X = lambda u: cx + s * u * w; sl = m['slant'] + e['tilt'] * 7; yi, yo = y + 5 + sl * .5, y - 1 - sl * .5; dark = mix(m['lash'], m['sk3'], .12); c = [(X(-1), yi + h * .10), (X(-.5), yi + h * .52), (X(.45), yo + h * .60), (X(1.06), yo + h * .08)]; q = bez(c); r = random.Random(4 + far); n = len(q) - 1; o = brush([(X(-1.0), yi + h * .02), (X(-.5), yi + h * .40), (X(.45), yo + h * .46), (X(1.06), yo - h * .02)], 7, m['sk3'], .5, .1, 'opacity=".30"')
    for k in range(34): u = (k + r.random()) / 34; x, v = q[int(u * n)]; l = h * (.20 + .34 * u) * r.uniform(.75, 1.15); b = s * (.10 + .75 * u) + r.uniform(-.12, .12); o += brush([(x, v), (x + l * b * .3, v + l * .5), (x + l * b * .7, v + l * .85), (x + l * b * 1.15, v + l * (1.0 - .25 * u))], 1.15, dark, .1)
    return o + brush(c, m['lw'] * .42, dark, .62, .25) + brush([(X(-.7), yi - h * .42), (X(-.25), yi - h * .66), (X(.4), yo - h * .62), (X(.95), yo - h * .28)], 1.4, m['sk3'], .5, .1, 'opacity=".6"') + ''.join(brush([(X(.98 + i * .05), yo + h * (.02 + i * .16)), (X(1.12 + i * .05), yo + h * (.04 + i * .20)), (X(1.24), yo + h * (.10 + i * .26)), (X(1.34 - i * .05), yo + h * (.22 + i * .30))], 1.1, m['sk3'], .2, .1, 'opacity=".7"') for i in range(3))      # and the skin is pinched at the corner
base.eye = eye
TIGHT = dict(open=0, inner=-9, outer=1, arch=.35, drop=7, mouth='grit', mw=1.45, mo=8, crease=1, sweat=1)
PAGES = dict(
    a=('gown', TIGHT, -68, 3.0, (20, 30), (300, 120), 1),
    b=('wheel', dict(TIGHT, mw=1.3, sweat=0), 62, 2.9, (-10, -20), (700, 140), 2),
    c=('gown', dict(E['pain'], open=.30, low=.3, sweat=1), -40, 3.3, (0, -30), (420, 90), 3, .25),
    d=('wheel', dict(E['pain'], open=.34, low=.3), 34, 3.3, (0, -30), (560, 90), 4, .25),
    e=('wheel', dict(E['surprised'], open=.74, lid=-.14, inner=-3), 12, 3.3, (0, -72), (520, 60), 5, .35),
    f=('gown', dict(E['surprised'], open=.80, lid=-.12, inner=-3), -8, 3.4, (0, -76), (460, 60), 6, .45),
    g=('gown', dict(open=0, inner=2, outer=-1, arch=.1, mouth='calm', sweat=0), -58, 2.7, (26, 6), (330, 60), 7))                 # she does not struggle any more (the last game over, src/solstice/late.cpp)
def photo(out):
    """the picture of last summer (chapter 8, the photographer): the two of them, happy, somewhere neither remembers; on the wood of a counter"""
    r = np.random.RandomState(11); W, H = 700, 520; y, x = np.mgrid[0:H, 0:W].astype(float); hz = 250; sky = np.stack([.62 + .22 * y / hz, .76 + .12 * y / hz, .90 + .02 * y / hz], -1); sea = np.stack([.30 + .10 * (y - hz) / 90, .52 + .08 * (y - hz) / 90, .62 + .02 * (y - hz) / 90], -1); sand = np.stack([.86 + 0 * y, .76 + 0 * y, .58 + 0 * y], -1)
    im = np.where((y < hz)[..., None], sky, np.where((y < hz + 90)[..., None], sea, sand)); im = im + r.normal(0, .015, (H, W, 1)); bg = Image.fromarray(np.uint8(np.clip(im, 0, 1) * 255)).filter(ImageFilter.GaussianBlur(9)).convert('RGBA')
    for who, cx, cy, tilt in (('gown', 470, 268, -6), ('wheel', 226, 322, 4)):
        f = near(who, dict(E['smile'], sweat=0), 1.02, '').rotate(tilt, Image.BICUBIC); bg.alpha_composite(f.crop((BIG // 2 - cx, BIG // 2 - cy, BIG // 2 - cx + W, BIG // 2 - cy + H)))
    a = np.asarray(bg.convert('RGB'), float) / 255; l = np.exp(-((x - 620) / 520) ** 2 - ((y + 40) / 460) ** 2)[..., None]; a = a * np.array([1.04, .99, .88]) * (.90 + .16 * l) + .05 + .10 * l * np.array([1, .86, .6]); shot = Image.fromarray(np.uint8(np.clip(a, 0, 1) * 255))     # three summers in a drawer: it has yellowed
    card = Image.new('RGBA', (W + 44, H + 118), (243, 240, 231, 255)); card.paste(shot, (22, 22)); d = ImageDraw.Draw(card); d.rectangle((21, 21, W + 22, H + 22), outline=(196, 190, 176, 255))
    yy, xx = np.mgrid[0:PH_, 0:PW_].astype(float); g = np.zeros((PH_, PW_)); [g.__iadd__(.05 * np.sin(yy / r.uniform(3, 16) + 1.6 * np.sin(xx / r.uniform(90, 260) + r.uniform(0, 6)))) for _ in range(9)]; lit = .62 + .42 * np.exp(-((xx - 700) / 620) ** 2 - ((yy - 60) / 480) ** 2); wood = np.clip((np.array([.40, .27, .17]) * (1 + g[..., None])) * lit[..., None], 0, 1); out_ = Image.fromarray(np.uint8(wood * 255)).convert('RGBA')
    c = card.resize((int(card.width * .92), int(card.height * .92)), Image.LANCZOS).rotate(4, Image.BICUBIC, expand=True); at = ((PW_ - c.width) // 2, (PH_ - c.height) // 2 + 6); m = Image.new('L', (PW_, PH_)); m.paste(c.split()[3], (at[0] - 8, at[1] + 12)); m = m.filter(ImageFilter.GaussianBlur(11)).point(lambda v: int(v * .6)); out_.paste((14, 9, 6, 255), (0, 0), m); out_.alpha_composite(c, (max(0, at[0]), max(0, at[1])), (max(0, -at[0]), max(0, -at[1]))); f = f'{out}/arc_photo.jpg'; out_.convert('RGB').save(f, quality=84, optimize=True); print(f, os.path.getsize(f))
def main(out, only='abcdefgp'):
    if 'p' in only: photo(out)
    for n in only.replace('p', ''): f = f'{out}/arc_wake_{n}.jpg'; page(*PAGES[n]).save(f, quality=84, optimize=True); print(f, os.path.getsize(f))
if __name__ == '__main__': main(sys.argv[1], *(sys.argv[2:3]))
