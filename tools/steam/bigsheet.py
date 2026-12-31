"""bigsheet.py NAME OUT.png expression ... - the sheet of a face (faces.py: one bust, then one patch for each expression and state), F times as large, to
film it from near: the program reads it like the small one. Only the expressions that are asked for are drawn (big.py); the others stay empty."""
import sys, os, subprocess, tempfile
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from PIL import Image, ImageChops
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, '..', 'faces')); import relief as R
b = R.base; F = int(os.environ.get('F', 2)); name, out, want = sys.argv[1], sys.argv[2], sys.argv[3:]; ex = b.CAST[name][0]; cols, w, h = b.size(len(ex) * 3, name); d = tempfile.mkdtemp()
JOBS = [(ex[0], 0)] + [(x, s) for x in want for s in range(3) if (x, s) != (ex[0], 0)]
def one(j): p = f'{d}/{j[0]}{j[1]}.png'; subprocess.run([sys.executable, HERE + '/big.py', name, j[0], p] + ([['open=0'], ['open=0'], []][0] if j[1] == 2 else []), check=True, env={**os.environ, 'F': str(F), 'TALK': '1' if j[1] == 1 else ''}, stdout=subprocess.DEVNULL); return Image.open(p).convert('RGBA')
with ThreadPoolExecutor(3) as pool: im = dict(zip(JOBS, pool.map(one, JOBS)))
box = tuple(F * v for v in (b.PX - 1, b.top(name) - 1, b.PX + b.PW + 1, b.top(name) + b.PH + 1)); base = im[(ex[0], 0)]; o = Image.new('RGBA', (w * F, h * F)); o.paste(base, (0, 0)); base = base.crop(box)
for (x, s), p in im.items():
    p = p.crop(box); i = ex.index(x) * 3 + s; r, g, bl, _ = ImageChops.difference(p, base).split(); k = ImageChops.lighter(ImageChops.lighter(r, g), bl).point(lambda v: 255 if v > 3 else 0); q = Image.new('RGBA', p.size); q.paste(p, (0, 0), k); o.paste(q, (F * (b.W + i % cols * (b.PW + 2)), F * (i // cols * (b.PH + 2))))
o.save(out); print(out, o.size)
