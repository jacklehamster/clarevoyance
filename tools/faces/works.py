#!/usr/bin/env python3
"""works.py OUTDIR HEADER - three works of the museum of the White City (chapter 7), all of them drawn here, in the manner of old Korean ones:
a tiger and a magpie (minhwa), a wrapping cloth made of scraps (jogakbo), whales pecked into a rock (as at Bangudae).
arc_tiger.jpg, arc_scraps.jpg, arc_rock.jpg are what one sees when one comes near (`page tiger`); HEADER (src/solstice/works.h) holds the same
three, small, as they hang in the hall."""
import sys, random, math
from things import *
from things import svg as curves
W, H = PW_, PH_
def paper(c0, c1, seed, w=W, h=H):
    r = np.random.RandomState(seed); y, x = np.mgrid[0:h, 0:w].astype(float); n = sum(np.asarray(Image.fromarray(np.uint8(r.uniform(0, 255, (h // k + 2, w // k + 2)))).resize((w, h), Image.BICUBIC), float) / 255 - .5 for k in (2, 9, 60)) / 3
    t = np.clip(.5 + n * 1.5, 0, 1)[..., None]; a = np.array(rgb(c0), float) * (1 - t) + np.array(rgb(c1), float) * t; return Image.fromarray(np.uint8(np.clip(a, 0, 255))).convert('RGBA')
def over(bg, body): bg = bg.copy(); bg.alpha_composite(curves(body)); return bg
# ------------------------------------------------------------------ the tiger who would like to be feared
def tiger():
    r = random.Random(8); INKY, OCH, PALE = '#241a14', '#d89a3c', '#f2e2bc'; o = ''
    # the pine: a trunk that leans, scales on its bark, fans of needles
    o += fill('M650,700 C668,560 706,470 692,360 C680,270 620,220 640,110 L664,20 L716,20 C690,110 690,190 742,262 C792,340 770,470 742,560 L744,700Z', '#8a5a3a') + brush([(690, 690), (712, 560), (742, 470), (724, 360)], 40, '#5c3822', .5, .2, 'opacity=".55" ' + soft(6))
    for k in range(46): y = 40 + k * 14.4; x = float(np.interp(y, [20, 110, 190, 262, 360, 470, 560, 700], [690, 668, 676, 706, 728, 722, 706, 698])) + r.uniform(-20, 20); o += line(f'M{x-9:.0f},{y:.0f} q9,9 18,0', '#4a2c18', 2.2, 'opacity=".75"')
    for d in ('M700,250 C640,230 560,190 470,180', 'M730,280 C790,250 830,220 900,214', 'M668,70 C600,60 560,40 500,38', 'M690,80 C750,66 800,60 860,70'): o += line(d, '#8a5a3a', 15) + line(d, '#5c3822', 3, 'opacity=".5"')
    for x, y, k in ((452, 170, 1.05), (540, 150, .95), (610, 196, .8), (880, 196, 1), (800, 214, .85), (500, 26, 1), (590, 38, .8), (830, 48, 1), (752, 40, .8)):
        o += ell(x, y - 10 * k, 66 * k, 40 * k, '#3f6a4c', 'opacity=".55" ' + soft(5))
        for i in range(46): a = math.pi * (.02 + .96 * i / 45) + math.pi; o += line(f'M{x:.0f},{y+14*k:.0f} L{x+math.cos(a)*74*k:.0f},{y+14*k+math.sin(a)*58*k:.0f}', '#1f4a34' if i % 2 else '#4f8058', 1.8)
    # his tail, up like a question
    tail = [(196, 520), (110, 470), (84, 380), (128, 320), (160, 276), (214, 290), (206, 336)]; o += line(B(tail), INKY, 45) + line(B(tail), OCH, 39)
    q = bez(tail); 
    for i in range(3, len(q) - 2, 5): (x, y), (x2, y2) = q[i], q[i + 1]; a = math.atan2(y2 - y, x2 - x) + math.pi / 2; o += line(f'M{x-math.cos(a)*16:.0f},{y-math.sin(a)*16:.0f} L{x+math.cos(a)*16:.0f},{y+math.sin(a)*16:.0f}', INKY, 7)
    # sitting, three quarters: the back, the haunch, two front legs far too thin for him
    body = 'M196,610 C150,540 160,420 240,350 C290,306 380,300 440,340 C500,390 506,470 498,560 L500,616 C440,640 250,640 196,610Z'; o += fill(body, OCH) + fill('M392,380 C440,400 470,470 462,600 H372 C356,520 356,430 392,380Z', PALE) + line(body, INKY, 4)
    for k in range(9): x = 206 + k * 24; y = 430 - 82 * math.sin((k + 1) / 10 * math.pi) ** .8; o += brush([(x, y), (x + 10, y + 30), (x - 4, y + 60), (x + 12, y + 104 - 5 * k)], 15, INKY, .35, .08)
    for k in range(5): o += brush([(176 + k * 6, 470 + k * 26), (214, 462 + k * 28), (246, 476 + k * 26), (274 - k * 5, 500 + k * 22)], 13, INKY, .3, .06)
    o += fill('M184,640 C176,560 240,500 316,524 C366,544 370,610 340,646 L222,660Z', OCH) + line('M184,640 C176,560 240,500 316,524 C366,544 370,610 340,646', INKY, 4) + ''.join(brush([(226 + k * 34, 534 - 8 * math.sin(k)), (236 + k * 34, 560), (228 + k * 34, 580), (240 + k * 34, 604)], 12, INKY, .35, .1) for k in range(4))
    for x in (396, 470): o += fill(f'M{x-28},470 C{x-34},540 {x-28},600 {x-30},640 H{x+34} C{x+26},590 {x+30},530 {x+30},470Z', OCH) + line(f'M{x-28},480 C{x-34},540 {x-28},600 {x-30},640 M{x+30},480 C{x+30},530 {x+26},590 {x+34},640', INKY, 4) + ''.join(line(f'M{x-22},{510+k*28} q22,12 44,0', INKY, 7) for k in range(4))
    for x, y in ((284, 652), (396, 652), (474, 654)): o += ell(x + 2, y, 52, 22, OCH) + f'<ellipse cx="{x+2}" cy="{y}" rx="52" ry="22" fill="none" stroke="{INKY}" stroke-width="4"/>' + ''.join(line(f'M{x-22+i*24},{y+4} v15', INKY, 3.4) + fill(f'M{x-38+i*24},{y+15} l7,14 l7,-13Z', '#f6efdc') for i in range(4 if x < 300 else 4))
    # his head: too large, turned to us; his eyes do not look at the same thing
    for q_ in (-1, 1): o += ell(424 + q_ * 88, 208, 32, 34, OCH) + f'<ellipse cx="{424+q_*88}" cy="208" rx="32" ry="34" fill="none" stroke="{INKY}" stroke-width="4"/>' + ell(424 + q_ * 88, 212, 17, 20, '#e8b8a0')
    hd = 'M424,190 C510,184 566,240 560,306 C556,370 500,418 424,418 C348,418 292,370 288,306 C282,240 338,184 424,190Z'; o += fill(hd, OCH) + fill('M424,330 C480,318 530,340 520,372 C500,408 466,418 424,418 C382,418 348,408 328,372 C318,340 368,318 424,330Z', PALE) + ell(370, 274, 46, 42, PALE) + ell(478, 274, 46, 42, PALE) + line(hd, INKY, 4.5)
    for q_ in (-1, 1):
        x = 424 + q_ * 54; o += ell(x, 278, 33, 33, INKY) + ell(x, 278, 29, 29, '#f0d04a') + f'<circle cx="{x}" cy="278" r="21" fill="none" stroke="#c87a24" stroke-width="3"/>' + ell(x + (13 if q_ < 0 else -3), 278 + (-5 if q_ < 0 else 9), 9, 9, INKY) + ell(x + (10 if q_ < 0 else -6), 274 + (-5 if q_ < 0 else 9), 3, 3, '#ffffff') + brush([(x - 34, 236), (x - 12, 214 + 6 * q_), (x + 14, 216), (x + 36, 238 - 6 * q_)], 13, INKY, .5, .1)
        for k in range(4): o += brush([(424 + q_ * (128 - k * 4), 262 + k * 32), (424 + q_ * (112 - k * 3), 262 + k * 34), (424 + q_ * (100 - k * 2), 270 + k * 33), (424 + q_ * (90 - k * 2), 280 + k * 30)], 11, INKY, .2, .1)
        o += ''.join(line(f'M{424+q_*44},{360+k*9} q{q_*50},{-14+k*9} {q_*104},{-10+k*15}', '#f8f0dc', 3) + line(f'M{424+q_*44},{361+k*9} q{q_*50},{-14+k*9} {q_*104},{-10+k*15}', INKY, 1) for k in range(4))
    o += ''.join(brush([(424 - 26 + abs(k - 1) * 4, 212 + k * 15), (418, 206 + k * 15), (430, 206 + k * 15), (450 - abs(k - 1) * 4, 212 + k * 15)], 8, INKY, .5, .2) for k in range(3)) + line('M412,290 C404,316 402,326 398,336 M436,290 C444,316 446,326 450,336', INKY, 3) + fill('M398,336 C408,326 440,326 450,336 C446,352 432,358 424,358 C416,358 402,352 398,336Z', '#b8543c') + line('M398,336 C408,326 440,326 450,336 C446,352 432,358 424,358 C416,358 402,352 398,336Z', INKY, 3)
    o += fill('M352,374 C380,392 470,392 498,374 C486,404 456,410 424,410 C392,410 364,404 352,374Z', '#a83a30') + line('M424,358 V376 M344,368 C372,394 476,394 504,368 C490,406 458,412 424,412 C390,412 358,406 344,368', INKY, 4) + ''.join(fill(f'M{x-8},{y} l8,18 l8,-17Z', '#fbf6e6') for x, y in ((374, 385), (474, 385))) + ''.join(fill(f'M{390+i*12},388 h10 v7 h-10Z', '#fbf6e6') for i in range(6))
    # the magpie, on her branch, who has something to say
    o += fill('M602,112 L494,132 L500,146 L612,142Z', '#17233a') + fill('M590,150 C584,108 624,82 664,92 C688,98 700,116 694,134 C676,166 616,178 590,150Z', '#141820') + fill('M612,158 C608,134 640,124 668,132 C664,160 636,170 612,158Z', '#f6f2e6') + brush([(596, 122), (622, 112), (644, 128), (650, 150)], 28, '#2c5078', .3, .1) + ell(692, 92, 24, 22, '#141820') + fill('M712,84 L748,98 L712,102Z', '#2a2a2c') + fill('M712,96 L744,106 L710,104Z', '#2a2a2c') + ell(698, 87, 5, 5, '#f8f4e4') + ell(699, 87, 2.6, 2.6, '#000000') + line('M630,166 L624,192 M650,166 L650,196', '#2a2018', 4)
    o += ''.join(line(f'M{x},{676+r.uniform(-6,8):.0f} q{r.uniform(-8,8):.0f},-18 {r.uniform(-14,14):.0f},-{r.uniform(20,40):.0f}', '#5a7a4c', 3, 'opacity=".8"') for x in range(20, 950, 13)) + '<rect x="42" y="60" width="38" height="38" rx="4" fill="#a8302a" opacity=".85"/>' + line('M52,70 H70 V88 H52 V70 M61,70 V88 M52,79 H70', '#f4e6c8', 3)
    return over(paper('#e8d6ac', '#d4bc88', 3), o)
# ------------------------------------------------------------------ what was left of all the clothes of a house
SILK = ['#c8443c', '#e88c9a', '#f0c8b8', '#e8b83c', '#f4e4a4', '#7c9c5c', '#b8ccA0'.lower(), '#3c6c8c', '#9cbccc', '#5c4a80', '#b8a4cc', '#f0ece0', '#d8d0bc', '#a86838', '#2c3a58']
def pieces():
    """rectangles cut again and again, never twice alike; (x0, y0, x1, y1, colour) from 0 to 1"""
    r = random.Random(21); out = []
    def cut(x0, y0, x1, y1, d, last):
        w, h = x1 - x0, y1 - y0
        if d == 0 or (w < .16 and h < .16) or (d < 4 and r.random() < .16):
            c = r.choice([i for i in range(len(SILK)) if i != last]); out.append((x0, y0, x1, y1, c)); return c
        t = r.uniform(.30, .70)
        if (w > h) == (r.random() < .85): m = x0 + w * t; a = cut(x0, y0, m, y1, d - 1, last); return cut(m, y0, x1, y1, d - 1, a)
        m = y0 + h * t; a = cut(x0, y0, x1, m, d - 1, last); return cut(x0, m, x1, y1, d - 1, a)
    cut(0, 0, 1, 1, 7, -1); m = min(range(len(out)), key=lambda i: abs((out[i][0] + out[i][2]) / 2 - .66) + abs((out[i][1] + out[i][3]) / 2 - .56) + (0 if (out[i][2] - out[i][0]) * (out[i][3] - out[i][1]) > .02 else 1)); out.append(out.pop(m)); return out
# the last piece is the one that has been mended: its seam is not white
def scraps():
    r = random.Random(5); S, X, Y = 620, 170, 34; o = ''; q = pieces()
    for i, (a, b, c, d, k) in enumerate(q):
        x0, y0, x1, y1 = X + a * S, Y + b * S, X + c * S, Y + d * S; o += f'<rect x="{x0:.1f}" y="{y0:.1f}" width="{x1-x0:.1f}" height="{y1-y0:.1f}" fill="{SILK[k]}"/>' + f'<rect x="{x0:.1f}" y="{y0:.1f}" width="{x1-x0:.1f}" height="{y1-y0:.1f}" fill="{mix(SILK[k], "#ffffff", .5)}" opacity="{r.uniform(0, .34):.2f}"/>'
        o += ''.join(line(f'M{x0:.0f},{y0+j*3.2:.1f} H{x1:.0f}', '#000000', .7, 'opacity=".07"') for j in range(int((y1 - y0) / 3.2))) + ''.join(line(f'M{x0+j*3.2:.1f},{y0:.0f} V{y1:.0f}', '#ffffff', .7, 'opacity=".10"') for j in range(int((x1 - x0) / 3.2)))
    for i, (a, b, c, d, k) in enumerate(q):      # flat seams, seen against the light: a darker band, and small stitches over it
        x0, y0, x1, y1 = X + a * S, Y + b * S, X + c * S, Y + d * S; blue = i == len(q) - 1; o += f'<rect x="{x0:.1f}" y="{y0:.1f}" width="{x1-x0:.1f}" height="{y1-y0:.1f}" fill="none" stroke="#3a2418" stroke-width="7" opacity=".32"/>'
    for i, (a, b, c, d, k) in enumerate(q):
        x0, y0, x1, y1 = X + a * S, Y + b * S, X + c * S, Y + d * S; blue = i == len(q) - 1; th, w = ('#1c48b8', 3.4) if blue else ('#fbf6ea', 1.7)
        for j in range(int((x1 - x0) / 7)): o += line(f'M{x0+j*7+2:.1f},{y0-3:.1f} l3,6', th, w)
        for j in range(int((y1 - y0) / 7)): o += line(f'M{x0-3:.1f},{y0+j*7+2:.1f} l6,3', th, w) + (line(f'M{x1-3:.1f},{y0+j*7+2:.1f} l6,3', th, w) if blue else '')
        if blue: o += ''.join(line(f'M{x0+j*7+2:.1f},{y1-3:.1f} l3,6', th, w) for j in range(int((x1 - x0) / 7)))
    o += f'<rect x="{X}" y="{Y}" width="{S}" height="{S}" fill="none" stroke="#8a2c30" stroke-width="13"/>' + line(f'M{X},{Y} L{X-52},{Y-26} M{X+S},{Y} L{X+S+52},{Y-26}', '#8a2c30', 12)
    bg = paper('#fff2d4', '#f6e2b8', 9); return over(bg, ell(480, 344, 470, 350, '#fffaf0', 'opacity=".6" ' + soft(16)) + o)
# ------------------------------------------------------------------ whales, with a stone, on a stone
def whale(x, y, L, a, calf=False, kind=0):
    """seen from above, as they saw them from their boats; pecked, so that the edge is not clean"""
    q = lambda u, v: (x + math.cos(a) * u * L - math.sin(a) * v * L, y + math.sin(a) * u * L + math.cos(a) * v * L); hw = lambda t: .135 * math.sin(math.pi * min(1, t * 1.06) ** .60) * (1 - .45 * t) + .020; n = 26
    out = [q(t / n, hw(t / n)) for t in range(n + 1)] + [q(1.10, .17), q(1.05, .02), q(1.05, -.02), q(1.10, -.17)] + [q(t / n, -hw(t / n)) for t in range(n, -1, -1)]
    fins = [[q(.27, s * .10), q(.42, s * .27), q(.45, s * .25), q(.37, s * .09)] for s in (-1, 1)]; return [out] + fins
def rock():
    r = random.Random(4); bg = paper('#7c6a58', '#978470', 12); lay_ = Image.new('L', (W, H)); d = ImageDraw.Draw(lay_); keep = Image.new('L', (W, H)); dk = ImageDraw.Draw(keep)
    herd = [(500, 214, 400, 1.42, 0), (300, 330, 300, 1.70, 1), (742, 300, 280, 1.24, 2), (110, 200, 220, 1.95, 1), (870, 190, 170, 1.42, 0), (292, 120, 170, 1.62, 2), (690, 120, 120, 1.5, 1)]
    for x, y, L, a, k in herd:
        for p in whale(x, y, L, a): d.polygon([(int(u), int(v)) for u, v in p], fill=255)
        if k == 1:
            for i in range(5):
                u = .18 + i * .13; c = (x + math.cos(a) * u * L, y + math.sin(a) * u * L); n = (-math.sin(a) * .11 * L, math.cos(a) * .11 * L); dk.line((c[0] - n[0], c[1] - n[1], c[0] + n[0], c[1] + n[1]), fill=255, width=8)
        if k == 2: dk.line((x + math.cos(a) * .10 * L, y + math.sin(a) * .10 * L, x + math.cos(a) * .92 * L, y + math.sin(a) * .92 * L), fill=255, width=8)
    x, y, L, a, _ = herd[0]; cx, cy = x + math.cos(a) * .16 * L - math.sin(a) * .01 * L, y + math.sin(a) * .16 * L; young = whale(cx, cy, L * .42, a + .05)      # she carries her young one on her back
    for p in young: dk.polygon([(int(u), int(v)) for u, v in p], fill=255)
    inner = Image.new('L', (W, H)); di = ImageDraw.Draw(inner)
    for p in whale(cx + math.cos(a) * 11, cy + math.sin(a) * 11, L * .34, a + .05): di.polygon([(int(u), int(v)) for u, v in p], fill=255)
    bx, by = 470, 96; d.polygon([(bx - 110, by - 6), (bx - 84, by + 18), (bx + 84, by + 18), (bx + 112, by - 8), (bx + 78, by + 6), (bx - 78, by + 6)], fill=255)      # a boat, and all who are in it
    for i in range(9): u = bx - 72 + i * 18; d.line((u, by + 6, u, by - 12), fill=255, width=6); d.ellipse((u - 5, by - 22, u + 5, by - 12), fill=255)
    d.line((bx + 100, by - 2, 684, 136), fill=255, width=6)
    m = np.asarray(lay_, float) / 255; m = np.clip(m - np.asarray(keep, float) / 255, 0, 1) + np.asarray(inner, float) / 255; m = np.clip(m, 0, 1); rs = np.random.RandomState(2); peck = np.asarray(Image.fromarray(np.uint8(rs.uniform(0, 255, (H // 4, W // 4)))).resize((W, H), Image.BICUBIC), float) / 255; soft_ = np.asarray(Image.fromarray(np.uint8(m * 255)).filter(ImageFilter.GaussianBlur(2.4)), float) / 255; cut = np.clip((soft_ - .5 + (peck - .5) * .9) * 5 + .5, 0, 1) * (.55 + .45 * peck)
    gy, gx = np.gradient(np.asarray(Image.fromarray(np.uint8(cut * 255)).filter(ImageFilter.GaussianBlur(1.6)), float) / 255); a_ = np.asarray(bg.convert('RGB'), float); y_, x_ = np.mgrid[0:H, 0:W].astype(float); lit = 1.18 - .42 * (y_ / H) - .20 * np.abs(x_ / W - .4); a_ = a_ * (1 + .34 * cut[..., None]) + np.array([30, 24, 16.]) * cut[..., None] + (gx + gy)[..., None] * 230; a_ = a_ * lit[..., None]
    im = Image.fromarray(np.uint8(np.clip(a_, 0, 255))).convert('RGBA'); return over(im, ''.join(line(p, '#2c2018', w, 'opacity=".5"') + line(p, '#d8c8b0', w * .4, 'opacity=".35" transform="translate(2,3)"') for p, w in (('M0,330 L120,316 L210,352 L330,330 L420,352', 4), ('M960,430 L880,414 L820,450 L740,436', 3.4), ('M600,0 L618,60 L596,120', 3), ('M0,60 L90,84 L170,70', 3))))
def small(im, box, w, h):
    """the same thing, w x h points of at most 60 colours, for the hall"""
    s = im.convert('RGB').crop(box).resize((w, h), Image.LANCZOS).quantize(60, method=Image.MEDIANCUT, dither=Image.NONE); p = s.getpalette()[:180]; p += [0] * (180 - len(p)); return [tuple(p[i * 3:i * 3 + 3]) for i in range(60)], ''.join(chr(48 + v) for v in s.tobytes())
def header(path, T, R):
    def one(n, im, box, w, h):
        p, s = small(im, box, w, h); rows = ['"' + s[k * w:(k + 1) * w].replace('\\', '\\\\') + '"' for k in range(h)]; return f'const int {n}_W = {w}, {n}_H = {h}; const unsigned {n}_COL[60] = {{{", ".join("0x%02x%02x%02x" % c for c in p)}}};\nconst char* const {n}_ROW[{h}] = {{\n' + ',\n'.join(rows) + '};\n'
    q = pieces(); o = '// works.h - made by tools/faces/works.py: the works of the museum, small, as they hang in the hall. Do not edit.\n#pragma once\nnamespace sol { namespace town {\n' + one('TIGER', T, (20, 0, 940, 688), 92, 69) + one('ROCK', R, (0, 0, 960, 688), 92, 66)
    o += f'struct Scrap {{ float x0, y0, x1, y1; unsigned col; }};\nconst int SCRAPS = {len(q)};\nconst Scrap SCRAP[SCRAPS] = {{' + ', '.join('{%.4ff, %.4ff, %.4ff, %.4ff, 0x%s}' % (a, b, c, d, SILK[k][1:]) for a, b, c, d, k in q) + '};\n} }\n'; open(path, 'w').write(o); print(path, len(o))
if __name__ == '__main__': T, C, R = tiger(), scraps(), rock(); finish(T, 'tiger', sys.argv[1]); finish(C, 'scraps', sys.argv[1]); finish(R, 'rock', sys.argv[1]); header(sys.argv[2], T, R)
