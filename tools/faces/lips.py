#!/usr/bin/env python3
"""lips.py - where the mouth of everybody is, for each expression: what differs between the picture with the mouth shut and the one with the mouth open.
Written to src/solstice/lips_index.h (by `make faces`); voice.cpp and FS_BUST make these mouths follow what is said aloud."""
import re, os
import numpy as np
from PIL import Image
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'); src = open(f'{R}/src/solstice/face_index.h').read()
W, H, PX, PW, PH = (int(re.search(rf'{n}=(\d+)', src).group(1)) for n in ('FACE_W', 'FACE_H', 'FACE_PX', 'FACE_PW', 'FACE_PH')); out = []
for name, w, h, cols, n, py in re.findall(r'\{"(\w+)",(\d+),(\d+),(\d+),(\d+),(\d+),', src):
    a = np.asarray(Image.open(f'{R}/art/solstice/face_{name}.png').convert('RGBA')).astype(np.int32); cols, n, py = int(cols), int(n), int(py); base = a[py:py + PH, PX:PX + PW]; row = []
    def cell(k):
        x, y = W + (k % cols) * (PW + 2) + 1, (k // cols) * (PH + 2) + 1; p = a[y:y + PH, x:x + PW]; q = p[..., 3:] / 255; return p[..., :3] * q + base[..., :3] * (1 - q)
    for e in range(n):
        d = np.abs(cell(e * 3) - cell(e * 3 + 1)).sum(2) > 60; d[:150] = False; d[:, :300 - PX - 85] = False; d[:, 300 - PX + 85:] = False; ys, xs = np.where(d)   # the mouth, and not a rim of glasses that was drawn again
        if len(ys) < 12: row.append('{0,0,0,0}'); continue
        near = (np.abs(xs - np.median(xs)) < 50) & (np.abs(ys - np.median(ys)) < 34); xs, ys = xs[near], ys[near]; x0, x1 = np.percentile(xs, (1, 99)); y0, y1 = np.percentile(ys, (1, 99)); row.append('{%d,%d,%d,%d}' % (PX + (x0 + x1) / 2, py + y0, (x1 - x0) / 2 + 1, y1 - y0 + 1))
    out.append(f'  {{{",".join(row)}}},   // {name}')
open(f'{R}/src/solstice/lips_index.h', 'w').write('// made by tools/faces/lips.py, in the order of FACES: for each expression, the middle of the mouth, its top, half its width, how high it is when it is open\n#pragma once\nstruct Lips { short x, y, w, h; };\nstatic const Lips LIPS[][12] = {\n' + '\n'.join(out) + '\n};\n')
