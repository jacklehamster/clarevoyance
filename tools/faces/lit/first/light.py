"""light.py - draws with one light. Everything is in deep shadow; the power in the hands is the only lamp.
Three materials: solids (hands.py: bones and flesh, carved, then cut into four flat tones whose edges are stitches),
relief (a face drawn by faces.py twice, in the dark and in the light, and a carved head that says where the light goes),
strands (hair, fur, folds: a dark ribbon, and a sliver on the side of the lamp)."""
import math, os, random, re, shutil, subprocess, tempfile, time
import numpy as np
from PIL import Image, ImageFilter
import faces as F, arcana as Z
from faces import bez, P, B, fill, line, ell, mix, across, outline, E, SHAPE
from hands import *
W, H, K = 960, 688, int(os.environ.get('K', 2)); INKC = '#0b0620'
rgb = lambda h: np.array(F.rgb(h), float)

# ------------------------------------------------------------------ curves -> pixels
def pixels(svgs):
    d = tempfile.mkdtemp(); n = len(svgs)
    html = '<meta charset="utf-8"><body style="margin:0;background:transparent"><svg width="0" height="0" style="position:absolute">' + F.DEFS + '<defs>' + ''.join(f'<linearGradient id="{k}" {b}</linearGradient>' for b, k in F.GRADS.items()) + '</defs></svg>'
    for i, s in enumerate(svgs): html += f'<svg xmlns="http://www.w3.org/2000/svg" width="{W*K}" height="{H*K}" viewBox="0 0 {W} {H}" style="position:absolute;left:0;top:{i*H*K}px;overflow:hidden">' + re.sub(r'(id="|url\(#)(u\d+x|fc|nk)\b', rf'\1c{i}_\2', s) + '</svg>'
    open(d + '/p.html', 'w').write(html)
    c = subprocess.Popen([F.CHROME, '--headless=new', '--disable-gpu', '--hide-scrollbars', '--force-device-scale-factor=1', '--default-background-color=00000000', f'--user-data-dir={d}/u', f'--window-size={W*K},{n*H*K}', f'--screenshot={d}/p.png', f'file://{d}/p.html'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
    for _ in range(500):
        if os.path.exists(d + '/p.png') and open(d + '/p.png', 'rb').read()[-8:-4] == b'IEND': break
        time.sleep(.1)
    try: c.wait(8)
    except subprocess.TimeoutExpired: os.killpg(c.pid, 15); c.wait()
    im = np.array(Image.open(d + '/p.png').convert('RGBA'), np.float32); shutil.rmtree(d, ignore_errors=True); return [im[i * H * K:(i + 1) * H * K] for i in range(n)]
def over(a, b):
    """b on a (straight alpha, 0..255)"""
    A_, B_ = a[..., 3:] / 255, b[..., 3:] / 255; o = B_ + A_ * (1 - B_); return np.concatenate([(b[..., :3] * B_ + a[..., :3] * A_ * (1 - B_)) / np.maximum(o, 1e-6), o * 255], -1)

# ------------------------------------------------------------------ solids -> tones
def noise(i, s=0): x = np.sin(np.floor(i) * 12.9898 + s * 78.233) * 43758.5453; return x - np.floor(x)
def near(z, offs):
    """the nearest thing seen from each pixel at any of these places"""
    o = z.copy(); h, w = z.shape
    for dx, dy in offs:
        if not (dx or dy): continue
        a = z[max(0, dy):h + min(0, dy), max(0, dx):w + min(0, dx)]; b = o[max(0, -dy):h + min(0, -dy), max(0, -dx):w + min(0, -dx)]; np.minimum(b, a, out=b)
    return o
def disc(r, cx=0, cy=0): R = int(r + 2); return [(x + round(cx), y + round(cy)) for x in range(-R, R + 1) for y in range(-R, R + 1) if x * x + y * y <= r * r]
def lit(d, S, lamp, power=1.0, reach=200, wrap=.12, i=0, sew=.10, thread=1.0, amb=0):
    """how much light each point gets from the lamp, cut into threads that run along the bones"""
    z = d[..., 0]; n = d[..., 1:4]; p = np.stack([d[..., 4], d[..., 5], z], -1); l = np.array(lamp) - p; D = np.linalg.norm(l, axis=-1); c = (n * l).sum(-1) / np.maximum(D, 1e-6)
    v = np.clip((c + wrap) / (1 + wrap), 0, 1) * (.10 + .90 * d[..., 9 + i]) * power / (1 + (D / reach) ** 2) + amb; t = np.zeros_like(z); g = d[..., 6].astype(int)
    for q, G_ in enumerate(S.g):
        m = g == q + 1
        if m.any(): X = G_['p'][0][4][:, 0]; r = G_['p'][0][5][0]; t[m] = np.arcsin(np.clip((n[m] * X).sum(-1), -1, 1)) * r * thread * .8 + (p[m] * X).sum(-1) * .35 * thread + q * 17
    return v + (noise(t) - .5) * sew * np.clip(v * 3, 0, 1), t
def glow(d, S, lamps, **k): return np.maximum.reduce([lit(d, S, l, i=i, **{q: (v[i] if isinstance(v, list) else v) for q, v in k.items()})[0] for i, l in enumerate(lamps)])
def tidy(k, least, n=4):
    """k: levels 0..n-1. An island or a hole smaller than `least` pixels of the final picture is given back to what is around it"""
    from scipy import ndimage as N
    for c in range(1, n):
        for up in (True, False):
            m = (k >= c) == up; l, q = N.label(m)
            if q: small = np.bincount(l.ravel()) < least * K * K; small[0] = False; s = small[l]; k = np.where(s, np.minimum(k, c - 1) if up else np.maximum(k, c), k)
    return k
def shade(d, S, v, tones, cuts, rim=None, rimc=None, rimw=.55, ink=(1.3, 1.6), away=(0, 1), fold=.30, jump=5, nail=None):
    """tones[matter] = four colours from the dark to the light; rim: where a second, cold light comes from, behind"""
    z = np.where(d[..., 6] > 0, d[..., 0], 1e5); m = d[..., 6] > 0; mat = d[..., 7].astype(int); o = np.zeros(z.shape + (4,)); n = d[..., 1:4]; v = v * np.clip(.55 + .75 * d[..., 8], 0, 1)
    k = sum((v > c).astype(int) for c in cuts)
    k = np.array(Image.fromarray(k.astype(np.uint8)).filter(ImageFilter.ModeFilter(3 if K == 1 else 7))).astype(int)      # no speck smaller than a stitch
    k = tidy(np.where(m, k, 0), 26, len(cuts) + 1)
    for q, t in tones.items():
        s = m & (mat == q)
        if s.any(): o[s, :3] = np.array([rgb(c) for c in t])[k[s]]
    if rim is not None:
        e = np.clip(1 + n[..., 2], 0, 1); s = m & (k < 2) & (e > rimw) & ((n * unit(np.array(rim, float))).sum(-1) > .35)
        for q, c in rimc.items(): o[s & (mat == q), :3] = rgb(c)
    o[..., 3] = m * 255.; a, b = ink; q = near(z, disc(a * K) + disc(a * K, -away[0] * b * K, -away[1] * b * K)); s = (z - q > jump + (z < 1e5) * z * .012) | (m & (d[..., 8] < fold)); o[s] = [*rgb(INKC), 255]; return o

def blur(a, r):
    r = max(1, int(r)); k = np.ones(2 * r + 1) / (2 * r + 1)
    for _ in range(2):
        for ax in (0, 1): c = np.cumsum(np.pad(a, [(r + 1, r) if i == ax else (0, 0) for i in (0, 1)], mode='edge'), ax); n = 2 * r + 1; a = (np.take(c, range(n, c.shape[ax]), ax) - np.take(c, range(0, c.shape[ax] - n), ax)) / n
    return a
def creases(marks, w, d, Fo, C, colour, wide=1.0, only=('palm', 'soft', 'hard')):
    """the lines of the hand, if they look at us and nothing is in front of them"""
    o = ''
    for kind, p, n in marks:
        if kind not in only: continue
        q = [w(v) for v in p]; m = unit(w(n) - w((0, 0, 0))); t = unit(-sum(q) / 4)
        if m @ t < .25: continue
        s = [(v[0] / v[2] * Fo + C[0], -v[1] / v[2] * Fo + C[1]) for v in q]; x, y = int(np.mean([a for a, _ in s]) * K), int(np.mean([b for _, b in s]) * K); z = np.mean([v[2] for v in q]); k = Fo / z
        if not (0 <= x < W * K and 0 <= y < H * K) or not d[y, x, 6] or d[y, x, 0] < z - 9 * k ** .2 - 5: continue
        o += F.brush(s, dict(palm=2.6, soft=1.9, hard=1.4)[kind] * k * .85 * wide, colour, .45 if kind != 'palm' else .3, .12)
    return o

def etch(im, l, by):
    """a line of the skin is the skin, darker: it is never lighter than what it runs on"""
    im = im.copy(); a = l[..., 3:] / 255; im[..., :3] *= 1 - a * (1 - np.array(by)); return im

# ------------------------------------------------------------------ strands
def strand(p, w, pal, L, kind='spike', reach=300, tf=None, gain=1.0, back=None, hairs=1, r=random, ink=2.2, turn=0):
    """a ribbon in the dark, and a sliver of light on the side of the lamp L. pal: deep, half, light, cold rim. back: where the cold light comes from"""
    if tf: p = [tf(*q) for q in p]
    q = bez(p, 26); N = across(q, lambda t: w / 2 * SHAPE[kind](t)); d = outline(N); dk, md, lt, cold = pal; o = line(d, INKC, ink) + fill(d, dk)
    def sliver(at, c, much, far):
        e = []; f = []; s = 0
        for x, y, a, b in N: l = (at[0] - x, at[1] - y); D = math.hypot(*l) or 1; m = math.hypot(a, b) or 1; s += (a * l[0] + b * l[1]) / m / D * m
        s = 1 if s > 0 else -1
        for x, y, a, b in N: l = (at[0] - x, at[1] - y); D = math.hypot(*l) or 1; m = math.hypot(a, b) or 1; g = max(0, s * (a * l[0] + b * l[1]) / m / D + .25) ** .7 * much / (1 + (D / far) ** 2.2); g = min(1.5, g); e.append((x + s * a, y + s * b)); f.append((x + s * a * (1 - g), y + s * b * (1 - g)))
        return fill(P(e + f[::-1]), c)
    if hairs: o += ''.join(F.brush([(x + dx, y + dy) for (x, y), (dx, dy) in zip(p[:4], [(N[i][2] * u, N[i][3] * u) for i in (0, 9, 17, 26)])], 1.8, md, .4) for u in [r.uniform(-.7, .7) for _ in range(max(1, int(w / 13 * hairs)))]) if len(p) == 4 else ''
    if back: o += sliver(back, cold, .22, 900)
    return o + sliver(L, md, 1.25 * gain, reach) + sliver(L, lt, .72 * gain, reach)

# ------------------------------------------------------------------ a head in relief
def skull3(S, k=1):
    """the volumes under the faces of faces.py, in the same axes (y goes up here, z comes to us)"""
    S.group(1); I = np.eye(3); e = lambda x, y, z, a, b, c, q=8, sub=0, R=I: S.add('E', (x, -y, z), R, (a, b, c), q, sub)
    e(300, 262, 0, 94, 122, 96); e(306, 352, 6, 82, 84, 82, 30); e(312, 398, 40, 46, 40, 46, 24); e(256, 352, 52, 32, 22, 30, 24); e(366, 350, 48, 24, 22, 28, 24); e(264, 298, 74, 40, 13, 18, 14); e(356, 294, 66, 32, 13, 18, 14)
    e(264, 324, 104, 30, 17, 20, 12, 1); e(354, 322, 94, 25, 17, 20, 12, 1); S.bone((325, -306, 84), (338, -358, 112), 7, 8.5, k=9); e(326, 364, 96, 14, 7, 10, 7); e(319, 380, 78, 24, 18, 15, 14); e(319, 393, 84, 24, 12, 12, 12); e(319, 407, 84, 18, 9, 12, 10); e(314, 426, 78, 24, 16, 18, 18)
class Head:
    """a face put somewhere: s its size, a its lean, mirrored or not, seen from below if low > 0"""
    def __init__(h, m, e, x, y, s, a=0, flip=False, low=0): h.m, h.e, h.x, h.y, h.s, h.a, h.flip, h.low = m, e, x, y, s, math.radians(a), flip, low
    def tf(h, x, y): x = (x - 300) * (-1 if h.flip else 1) * h.s; y = (y - 300) * h.s; return h.x + x * math.cos(h.a) - y * math.sin(h.a), h.y + x * math.sin(h.a) + y * math.cos(h.a)
    def svg(h, o): c, s, q = math.cos(h.a) * h.s, math.sin(h.a) * h.s, -1 if h.flip else 1; X, Y = h.tf(0, 0); return f'<g transform="matrix({c*q:.4f} {s*q:.4f} {-s:.4f} {c:.4f} {X:.2f} {Y:.2f})">{o}</g>'
    def draw(h, dark):
        """dark: colours of the same face in the shadow"""
        return h.svg(Z.face(dict(h.m, **dark), h.e))
    def relief(h, lamp, more=None, **k):
        """lamp: x, y in the picture, and how far in front of the face"""
        S = Solid(); skull3(S); q = -1 if h.flip else 1; D = 4000; R = A([1,0,0],[0,1,0],[0,0,-1]) @ rot('z', -math.degrees(h.a)) @ np.diag([q, 1, 1]); at = A(h.x - W / 2, -(h.y - H / 2), D) - R @ A(300, -300, 0) * h.s
        for p in S.g[0]['p']: p[3] = R @ p[3] * h.s + at; p[4] = R @ p[4]; p[5] = [v * h.s for v in p[5]]; p[2] *= h.s
        L = (lamp[0] - W / 2, -(lamp[1] - H / 2), D - lamp[2]); d = carve(S, W, H, D, (W / 2, H / 2), [L], K, 'head'); return lit(d, S, L, **k)[0] * (d[..., 6] > 0) * np.clip(.4 + .8 * d[..., 8], 0, 1)
def two(dark, light, v, cut): return np.where((v > cut)[..., None], light, dark)

# ------------------------------------------------------------------ to a small file
def save(im, path, solid=int(os.environ.get('SOLID', 32)), edge=5):
    im = Image.fromarray(im.clip(0, 255).astype(np.uint8), 'RGBA')
    if K > 1: q = np.array(im, float); q[..., :3] *= q[..., 3:] / 255; q = q.reshape(H, K, W, K, 4).mean((1, 3)); q[..., :3] /= np.maximum(q[..., 3:] / 255, 1e-6); im = Image.fromarray(q.clip(0, 255).astype(np.uint8), 'RGBA')
    a = np.array(im); al = a[..., 3]; full = al > 250; c = a[full][:, :3]; c = c[:len(c) // 1000 * 1000]; p = Image.fromarray(c.reshape(-1, 1000, 3), 'RGB').quantize(solid - 7, method=Image.Quantize.MEDIANCUT, kmeans=3, dither=Image.Dither.NONE); pal = np.array(p.getpalette()[:(solid - 7) * 3], float).reshape(-1, 3)
    u, n = np.unique(a[full][:, :3] // 6, axis=0, return_counts=True); u = u * 6. + 3
    for _ in range(7): e = ((u[:, None] - pal[None]) ** 2).sum(-1).min(1); pal = np.vstack([pal, u[np.argmax(e * np.minimum(n, 60) * (n > 14))]])      # lips, eyes, stones: few pixels, but their own colour
    v = a[..., :3].reshape(-1, 3).astype(np.float32); o = np.empty(len(v), np.uint8); q = pal.astype(np.float32)
    for j in range(0, len(v), 60000): o[j:j + 60000] = ((v[j:j + 60000, None] - q[None]) ** 2).sum(-1).argmin(1)
    o = o.reshape(al.shape); soft = (al >= 12) & ~full; o[soft] = solid + np.minimum(edge - 1, al[soft].astype(int) * edge // 256); o[al < 12] = solid + edge
    out = Image.fromarray(o, 'P'); out.putpalette([int(round(x)) for x in pal.ravel()] + [int(x) for x in rgb(INKC)] * (edge + 1)); out.save(path, optimize=True, transparency=bytes([255] * solid + [int((i + .5) * 256 / edge) for i in range(edge)] + [0])); return Image.open(path).convert('RGBA')
