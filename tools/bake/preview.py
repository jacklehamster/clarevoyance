"""Lit contact sheet of a baked sheet:  preview.py name out.png [folder] [zoom] [poses "0,3,7" or -] [directions "0,1,2,3,4"]
One row per direction, one column per pose. The colours are read from src/solstice/sprite_index.h; the light is about that of a night in the game."""
import re, sys
from PIL import Image
import numpy as np
arg = lambda i, d: sys.argv[i] if len(sys.argv) > i else d
name, out, folder, z = sys.argv[1], sys.argv[2], arg(3, 'art/solstice'), int(arg(4, '1'))
src = open('src/solstice/sprite_index.h').read(); sheets = re.findall(r'\{"(\w+)",(\d+),([\d.]+)f,\d+,\{', src); names = [s[0] for s in sheets]; k = names.index(name); n = int(sheets[k][1])
rows = re.findall(r'^  \{((?:0x[0-9a-f]{6},)+)\},$', src, re.M); pal = np.array([[int(c[i:i + 2], 16) / 255 for i in (2, 4, 6)] for c in rows[k].strip(',').split(',')])
c = np.asarray(Image.open(f'{folder}/{name}_c.png')).astype(int); m = np.asarray(Image.open(f'{folder}/{name}_n.png')).astype(int); m = m.repeat(2, 0).repeat(2, 1)
nx, ny = (m[..., 0] >> 4) / 7.5 - 1, (m[..., 0] & 15) / 7.5 - 1; nz = np.sqrt(np.clip(1 - nx * nx - ny * ny, 0, 1)); em = (m[..., 1] & 15) / 15; v = np.stack([nx, ny, nz], -1)
on = (c > 0) & (c < 128); mat = np.clip((c - 1) // 3, 0, len(pal) - 1); ink = np.where(on, (c - 1) % 3, 0); L = np.array([-.5, .5, .7]); L /= np.linalg.norm(L); d = np.clip((v * L).sum(-1), 0, 1); rim = np.clip((v * np.array([.8, .45, -.2])).sum(-1), 0, 1) ** 2
col = pal[mat]; lit = col * (np.array([.34, .40, .60]) + d[..., None] * np.array([1., .86, .68]) * .85) + rim[..., None] * np.array([.16, .22, .36]) + col * em[..., None] * .9; lit *= np.array([1, .72, .45])[ink][..., None]
bg = np.array([.09, .12, .22]); im = np.where(on[..., None], np.clip(lit, 0, 1), bg)
W, H = 256, 224; poses = range(n) if arg(5, '-') == '-' else [int(q) for q in arg(5, '').split(',')]; dirs = [int(q) for q in arg(6, '0,1,2,3,4').split(',')]; poses = list(poses)
o = np.zeros((len(dirs) * H, len(poses) * W, 3)) + bg
for a, q in enumerate(poses):
    for b, e in enumerate(dirs): i = q * 5 + e; y, x = i // 16 * H, i % 16 * W; o[b * H:(b + 1) * H, a * W:(a + 1) * W] = im[y:y + H, x:x + W]
im = Image.fromarray((o * 255).astype('uint8')); im.resize((im.width * z, im.height * z), 0).save(out)
