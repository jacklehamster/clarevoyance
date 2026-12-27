"""pack.py name... : raw_<name>.png -> <name>.png, 60 KB at the most. A pixel takes the colour that is already there (left, above) when nobody would see it."""
import warnings; warnings.simplefilter("ignore")
import sys, os, zlib, struct
import numpy as np
from PIL import Image
import arcana as Z
def write(path, ix, pal, al):
    h, w = ix.shape; raw = b''.join(b'\0' + r.tobytes() for r in ix.astype(np.uint8)); best = None
    for lv in (9, 8):
        for ml in (9, 8):
            for st in (0, 1):
                c = zlib.compressobj(lv, 8, 15, ml, st); d = c.compress(raw) + c.flush(); best = d if best is None or len(d) < len(best) else best
    ch = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d)); n = ix.max() + 1
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 3, 0, 0, 0)) + ch(b'PLTE', np.array(pal[:n], np.uint8).tobytes()) + ch(b'tRNS', bytes(al[:n])) + ch(b'IDAT', best) + ch(b'IEND', b''))
KEEP = [(255, 255, 255), (196, 230, 255), (31, 174, 132), (122, 255, 192), (12, 90, 80)]      # the eyes of the cat
def few(im, path, solid, edge):
    """arcana.save, but a small spot of a rare colour (the green of an eye) keeps its place in the palette"""
    a = np.array(im.getchannel('A')); rgb = np.array(im.convert('RGB')); u, n = np.unique(rgb[a > 250].reshape(-1, 3), axis=0, return_counts=True); k = n > 5; d = np.repeat(u[k], np.ceil(n[k] ** .55).astype(int), 0); w = 500; d = d[:len(d) // w * w].reshape(-1, w, 3)
    keep = [c for c in KEEP if (u[k] == c).all(1).any()]; s2 = solid - len(keep); p = Image.fromarray(d.astype(np.uint8)).quantize(s2, method=Image.Quantize.MEDIANCUT, kmeans=4, dither=Image.Dither.NONE); pp = (p.getpalette() + [0] * 768)[:s2 * 3] + [v for c in keep for v in c]; p = Image.new('P', (1, 1)); p.putpalette(pp + pp[:3] * (256 - solid)); ix = np.array(im.convert('RGB').quantize(palette=p, dither=Image.Dither.NONE)); pal = (p.getpalette() + [0] * 768)[:solid * 3]
    soft = (a >= 12) & (a <= 250); ix[soft] = solid + np.minimum(edge - 1, a[soft].astype(int) * edge // 256); ix[a < 12] = solid + edge
    return ix, np.array(pal + list(Z.F.rgb(Z.LINE)) * (edge + 1) + [0] * 768)[:768].reshape(256, 3), [255] * solid + [int((i + .5) * 256 / edge) for i in range(edge)] + [0]
def pack(im, path, most=58.5):
    src = np.array(im.convert('RGB'), int); S = src.tolist(); code = src[..., 0] * 65536 + src[..., 1] * 256 + src[..., 2]; flat = (sum((np.abs(np.roll(src, (dy, dx), (0, 1)) - src).max(-1) < 4).astype(int) for dy in (-1, 0, 1) for dx in (-1, 0, 1)) >= 6).tolist()      # a plain colour stays what it is; only the edges give way
    for solid, near in ((64, 12), (62, 20), (60, 28), (58, 34), (56, 40), (54, 47), (52, 54), (50, 62), (48, 70), (44, 80), (40, 90)):
        ix, pl, al = few(im, path, solid, 5); P = pl.tolist(); I = ix.tolist(); n2 = near * near
        for y in range(len(I)):
            row, up, s, fl = I[y], I[y - 1] if y else I[y], S[y], flat[y]; l = row[0]
            for x in range(1, len(row)):
                k = row[x]
                if k < solid and not fl[x] and (k != l or k != up[x]):
                    a, b, c = s[x]; best = k; e = n2
                    for q in (l, up[x], up[x - 1]):
                        if q < solid and q != k:
                            p = P[q]; d = (p[0] - a) ** 2 * .8 + (p[1] - b) ** 2 * 1.3 + (p[2] - c) ** 2 * .6
                            if d < e: e = d; best = q; break
                    row[x] = best
                l = row[x]
        write(path, np.array(I), P, al); kb = os.path.getsize(path) / 1024
        if kb <= most: break
    print(f'  {path}: {kb:.1f} KB, {solid} colours, near {near}'); return Image.open(path).convert('RGBA')
if __name__ == '__main__':
    from draw import big
    for n in sys.argv[1:]: big(pack(Image.open(f'raw_{n}.png'), n + '.png'), f'see_{n}.png', dict(clare=(40, 70, 170), twins=(150, 26, 50), man=(150, 50, 24))[n[:-2]])
