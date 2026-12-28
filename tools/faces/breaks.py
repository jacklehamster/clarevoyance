#!/usr/bin/env python3
"""breaks.py OUTDIR [scale] - the Seamstress goes wrong: four pages, arc_seam_a.png .. _d.png (make arcana).

a: she has stopped, her head on one side; there is a crack. b, c, d: the crack is open, the works turn in it, the jaw hangs, one eye
is out on its spring, and the head is each time at another angle: the game snaps from one to the next, faster and faster.
She is taken from her own portrait (faces.py, lit by relief.py), so that she is the same person. No hands: a machine makes no gesture."""
import math, random, sys
import relief as R
from relief import base, o_paint
from faces import *
from PIL import Image, ImageFilter
PW_, PH_ = 960, 688; BRASS = ('#3a1e0a', '#8a5420', '#d89c40', '#ffe6a0')
def gear(x, y, r, n, a, hole=.34, c=BRASS):
    p = []
    for i in range(n):
        for u, k in ((-.30, .80), (-.20, 1), (.20, 1), (.30, .80)): t = a + (i + u) * 2 * math.pi / n; p.append((x + r * k * math.sin(t), y - r * k * math.cos(t)))
    s = line(P(p), INK, r * .14 + 2) + fill(P(p), c[1]) + ell(x, y, r * .72, r * .72, c[2]) + ell(x, y, r * .62, r * .62, c[1]) + ell(x - r * .1, y - r * .12, r * .5, r * .48, c[2], 'opacity=".55"')
    for i in range(5): t = a + i * 2 * math.pi / 5; s += ell(x + r * .46 * math.sin(t), y - r * .46 * math.cos(t), r * .11, r * .11, INK)
    return s + ell(x, y, r * hole * .7, r * hole * .7, INK) + ell(x, y, r * hole * .5, r * hole * .5, c[3])
def spring(p, turns, w, lw=5):
    """a coil along a curve"""
    q = bez(p, 60); o = []
    for i in range(turns * 16 + 1):
        u = i / (turns * 16); j = min(len(q) - 2, int(u * (len(q) - 1))); (x, y), (X, Y) = q[j], q[j + 1]; k = math.atan2(Y - y, X - x); t = u * turns * 2 * math.pi; o.append((x - math.sin(k) * w * math.sin(t) + math.cos(k) * w * .35 * math.cos(t), y + math.cos(k) * w * math.sin(t) + math.sin(k) * w * .35 * math.cos(t)))
    d = P(o, False); return line(d, INK, lw + 4) + line(d, '#b8b4d0', lw) + line(d, '#ffffff', lw * .3)
def pin(x, y, a, q, n=58): return turn(a, x, y, line(f'M{x},{y+n} V{y}', INK, 7) + line(f'M{x},{y+n} V{y}', '#e8e4f0', 3.4) + ell(x, y - 4, 12, 12, INK) + ell(x, y - 4, 9, 9, q) + ell(x - 3, y - 7, 3, 3, '#fff'))
def clock(x, y, r, a, b):
    """an eye that is nothing but a dial"""
    s = ell(x, y, r + 4, r + 4, INK) + ell(x, y, r, r, '#fff4d8') + ell(x, y, r * .92, r * .92, '#ffd878', 'opacity=".55"') + ''.join(line(f'M{x+r*.72*math.sin(i*math.pi/6):.1f},{y-r*.72*math.cos(i*math.pi/6):.1f} L{x+r*.9*math.sin(i*math.pi/6):.1f},{y-r*.9*math.cos(i*math.pi/6):.1f}', INK, 2.2) for i in range(12))
    for t, n, w in ((a, .80, 3), (b, .50, 4.4)): s += line(f'M{x},{y} L{x+r*n*math.sin(t):.1f},{y-r*n*math.cos(t):.1f}', '#a01020', w)
    return s + ell(x, y, 3.6, 3.6, INK)
CRACK = [(368, 204), (350, 236), (372, 262), (338, 284), (352, 312), (326, 338), (344, 362), (328, 392), (350, 420)]     # from the hat to the chin, in the axes of the face before it is mirrored
def over(k, wide):
    """what the crack shows. k: which of the pages; wide: how far it is open"""
    if not wide: return line(P(CRACK[:5], False), '#4a2030', 2.6) + line('M372,262 L392,258 M338,284 L322,280 M352,312 L366,318', '#4a2030', 1.8)
    r = random.Random(3); rt = [(x + wide * math.sin((i + .6) / 9 * math.pi) * (1.25 if i % 2 else .9), y) for i, (x, y) in enumerate(CRACK)]; lf = [(x - wide * .55 * math.sin((i + .6) / 9 * math.pi), y) for i, (x, y) in enumerate(CRACK)]; d = P(lf + rt[::-1])
    o = f'<clipPath id="crk"><path d="{d}"/></clipPath>' + fill(d, '#16060c') + '<g clip-path="url(#crk)">' + ell(350, 300, 60, 110, '#ff8a3a', 'opacity=".30"') + gear(346, 252, 34, 12, k * .5) + gear(374, 306, 30, 10, -k * .6 + .3) + gear(332, 330, 24, 9, k * .7) + gear(346, 384, 28, 10, -k * .6) + '</g>' + line(d, INK, 5) + line(P(rt, False), '#fff6ea', 1.8)
    # the jaw of a puppet: two slits, and what is between them falls
    j = 24 + 8 * (k % 2); o += fill(f'M282,394 H340 L336,{428+j} H288Z', '#16060c') + fill(f'M282,394 H340 L339,402 H283Z', '#fff6e6') + ''.join(line(f'M{288+i*8},394 V402', '#7a4a58', 1.4) for i in range(7))
    c = f'M283,{398+j} C298,{404+j} 324,{404+j} 339,{398+j} L334,{430+j} C322,{440+j} 302,{440+j} 290,{431+j}Z'; o += fill(c, '#e8cfc8') + line(c, INK, 3) + fill(f'M290,{400+j} C300,{396+j} 322,{396+j} 332,{400+j} C324,{412+j} 300,{412+j} 290,{400+j}Z', '#c8283a')
    o += clock(258, 322, 27, k * 2.1, k * .9 + 1); ex, ey = 424 + 10 * math.sin(k * 2), 352 + 22 * math.cos(k * 1.7); return o + spring([(364, 322), (384, 300), (410, 312), (ex, ey)], 6, 11, 4) + clock(ex, ey + 14, 25, -k * 1.7, k * 2.4)
def seam_parts(e):
    s = CAST['seam'][1](e, False); s = s[s.index('>') + 1:s.rindex('</g>')]; i = s.index('<clipPath id="fc">'); return s[:i], s[i:]      # the head begins with the outline of the face
def layer(f, state='still'): CAST['_brk'] = ([state], f); HEAD['_brk'] = HEAD['seam']; return o_paint('_brk')[1][0]
def main(out, only='abcd'):
    lit = R.paint('seam')[1]; e = dict(E['still']); parts = seam_parts(e); hair = parts[0][:parts[0].index('<rect')]; neck_ = parts[0][len(hair):]
    mask = layer(lambda e, t: look_left(hair + parts[1])).split()[3]; under = layer(lambda e, t: look_left(neck_))
    under = Image.merge('RGBA', [c.point(lambda v, k=k: int(v * k)) for c, k in zip(under.split()[:3], (.86, .78, .80))] + [under.split()[3]])
    head = lit[0].copy(); head.putalpha(Image.composite(head.split()[3], Image.new('L', head.size), mask)); cx, cy = (600 - 302 - VX) * ZOOM, (440 - VY - HEAD['seam']) * ZOOM
    for n, k, tilt, wide in (('a', 0, 9, 0), ('b', 1, -13, 26), ('c', 2, 17, 32), ('d', 3, -4, 40)):
        if n not in only: continue
        page = Image.new('RGBA', (PW_, PH_)); at = ((PW_ - W) // 2, PH_ - H); ov = layer(lambda e, t, k=k, wide=wide: look_left(over(k, wide))); h = Image.new('RGBA', (PW_, PH_)); h.alpha_composite(head, at); h.alpha_composite(ov, at); h = h.rotate(tilt, Image.BICUBIC, center=(at[0] + cx, at[1] + cy))
        r = random.Random(k); far = near = ''
        if k:
            far = ''.join(gear(480 + math.sin(a) * d * 1.25, 300 - math.cos(a) * d, q, 10 + i % 3, k + i) for i, (a, d, q) in enumerate(((-1.25 - .08 * k, 300 + 26 * k, 46), (1.1 + .06 * k, 310 + 24 * k, 58), (-.62 + .05 * k, 270 + 20 * k, 32), (1.62, 290 + 20 * k, 30)))) + spring([(400, 180), (330, 120), (250, 130), (190 - 12 * k, 60 + 14 * k)], 9, 17) + spring([(590, 190), (680, 140), (720, 200), (800 + 10 * k, 150 - 12 * k)], 9, 17)
            near = ''.join(pin(480 + math.sin(a) * d * 1.3, 290 - math.cos(a) * d, math.degrees(a) + 40 * k, q) for a, d, q in ((-.9, 250 + 40 * k, '#7fd0ff'), (-.25, 240 + 22 * k, '#ffffff'), (.35, 236 + 24 * k, '#ffd25e'), (.85, 250 + 44 * k, '#7fd0ff'), (1.9, 300 + 20 * k, '#ffffff'), (-1.8, 300 + 18 * k, '#ffd25e'))) + gear(170 - 14 * k, 590, 74, 14, k * .4) + gear(806 + 12 * k, 610, 60, 12, -k * .5)
        page.alpha_composite(wide_(far)); page.alpha_composite(under, at); page.alpha_composite(h); page.alpha_composite(wide_(near)); f = f'{out}/seam_{n}.png'; page.quantize(160, method=Image.Quantize.FASTOCTREE).save(f, optimize=True); print(f)
def wide_(s):
    """a drawing as wide as the page"""
    if not s: return Image.new('RGBA', (PW_, PH_))
    k = base.W, base.H, base.VX, base.VY, base.ZOOM; g = o_paint.__globals__; g.update(W=PW_, H=PH_, VX=0, VY=0, ZOOM=1); CAST['_wide'] = (['still'], lambda e, t: s)
    try: return o_paint('_wide')[1][0]
    finally: g.update(W=k[0], H=k[1], VX=k[2], VY=k[3], ZOOM=k[4])
if __name__ == '__main__': main(sys.argv[1], *(sys.argv[2:3]))
