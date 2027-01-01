"""big.py NAME EXPRESSION OUT [state]: the silk portrait of the dialogues, four times as large, under the same computed light"""
import sys, os, re, inspect, tempfile, subprocess, time, shutil
sys.path.insert(0, os.environ.get('FACES', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'faces')))
import relief as R, numpy as np
from PIL import Image, ImageFilter, ImageDraw
from scipy import ndimage as N
b = R.base; F = int(os.environ.get('F', 4)); Image.MAX_IMAGE_PIXELS = None
def draw(name, e, talk=False):
    RIM_ = '' if name in b.MODERN else 'filter="url(#rim)"'
    b.LAYER[0] = 'bust'; b.IDS[0] = 0; s = b.CAST[name][1](e, talk); s = re.sub(r'(id="|url\(#)(u\d+x|fc|nk)\b', r'\1c0_\2', s); d = tempfile.mkdtemp()
    html = '<meta charset="utf-8"><style>' + b.CSS['bust'] + '</style><body style="margin:0;background:transparent"><svg width="0" height="0" style="position:absolute">' + b.DEFS + '<defs>' + ''.join(f'<linearGradient id="{k}" {q}</linearGradient>' for q, k in list(b.GRADS.items())) + '</defs></svg>'
    html += f'<svg xmlns="http://www.w3.org/2000/svg" width="{b.W}" height="{b.H}" viewBox="{b.VX} {b.VY+b.HEAD.get(name,0)} {b.W/b.ZOOM} {b.H/b.ZOOM}" style="position:absolute;left:0;top:0;overflow:hidden"><g {RIM_}>{s}</g></svg>'; open(d + '/p.html', 'w').write(html)
    c = subprocess.Popen([b.CHROME, '--headless=new', '--disable-gpu', '--hide-scrollbars', f'--force-device-scale-factor={F}', '--default-background-color=00000000', f'--user-data-dir={d}/u', f'--window-size={b.W},{b.H}', f'--screenshot={d}/p.png', f'file://{d}/p.html'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    for _ in range(900):
        if os.path.exists(d + '/p.png') and open(d + '/p.png', 'rb').read()[-8:-4] == b'IEND': break
        time.sleep(.1)
    c.terminate(); c.wait(); im = Image.open(d + '/p.png').convert('RGBA'); im.load(); shutil.rmtree(d, ignore_errors=True); return im
b.HEAD['desiris'] = -44
if os.environ.get('COVER'):      # on the cover only (the user: with a braid, pale hair and a snowflake, "they look a little like Frozen"): no braid, and the witch darker
    c = inspect.getsource(b.clare).split('\n'); c = [l for l in c if not l.startswith('@cast') and 'for i in range(9): x, y, w = 228' not in l]; exec('\n'.join(c), b.__dict__)
    q = inspect.getsource(b.desiris); q = q[q.index('def desiris'):]
    for u, v in (("('#6c77bd', '#bccdf0', '#e9f3ff', '#ffffff')", "('#1d2147', '#66719f', '#b9c4e2', '#f4f8ff')"), ("('#3f4a92', '#7f93d2', '#aebfeb', '#dcebff')", "('#0e1130', '#2e3666', '#6673a6', '#b4c2e6')"), ("lip='#b83a68', lipi='#6d1c46'", "lip='#5c1a44', lipi='#2c0a26'"), ("brow='#8d86bb'", "brow='#2c2856'"), ("bw=5", "bw=6.5"),
                 ("'#2b2a6b', '#171240'", "'#1a1838', '#0a081c'"), ("'#24235c', '#120e34'", "'#151330', '#080618'"), ("'#8c98cf', 44", "'#14142c', 44"), ("'#c3d0f0', 34", "'#26284c', 34"), ("mix('#9aa8da', '#ffffff', .62", "mix('#15162e', '#8d9ac8', .40"),
                 ("(212, 196, 34, -48), (236, 164, 48, -30), (268, 142, 60, -14), (304, 130, 72, 0), (342, 132, 56, 13), (376, 148, 44, 28), (402, 176, 30, 46)", "(208, 200, 62, -62), (232, 166, 84, -40), (266, 142, 70, -18), (304, 130, 112, 0), (342, 132, 70, 17), (376, 148, 84, 38), (404, 180, 60, 60)"),
                 ("'#e9fbff') + fill(f'M{x-2},{y-n} L{x+7}", "'#5a78b8') + fill(f'M{x-2},{y-n} L{x+7}"), ("'#6fc2ee') + line(f'M{x-7}", "'#141a40') + line(f'M{x-7}"), ("ice, 1.8))   #", "'#bfeaff', 1.5))   #"), ("line(d, '#d8f4ff', 4)", "line(d, '#1a2048', 5) + line(d, '#9fdcff', 1.4)")): assert u in q, u; q = q.replace(u, v)
    exec(q, b.__dict__); b.CAST['clare'] = (b.CAST['clare'][0], b.__dict__['clare']); b.CAST['desiris'] = (b.CAST['desiris'][0], b.__dict__['desiris']); b.HEAD['desiris'] = -76
name, x, out = sys.argv[1:4]; MOD = name in b.MODERN
if MOD: draw(name, {**b.E[x], **(eval('dict(' + sys.argv[4] + ')') if len(sys.argv) > 4 else {})}).save(out); print(out); sys.exit()
R.GLOW[name] = R.build(name); R.NOW[0] = name; e = R.stare(name, x, dict(b.E[x]))
if len(sys.argv) > 4: e.update(eval('dict(' + sys.argv[4] + ')'))
im = draw(name, e, bool(os.environ.get('TALK'))); s, Z, parts, plain = R.GLOW[name]; z = lambda a: np.clip(N.zoom(a.astype(float), F, order=1, grid_mode=True, mode='nearest'), 0, None)
R.GLOW[name] = (N.gaussian_filter(z(s), F * .5), None, {k: N.gaussian_filter(z(v), F * .35) for k, v in parts.items()}, None)
H, W = b.H * F, b.W * F; R.YY, R.XX = [g / F for g in np.mgrid[0:H, 0:W].astype(np.float32)]
if name == 'cat': R.STARS = np.array(Image.fromarray((R.STARS * 255).clip(0, 255).astype(np.uint8)).resize((W, H), Image.BICUBIC), float) / 255
if name == 'desiris': R.FROST = np.array(Image.fromarray((R.FROST * 255).clip(0, 255).astype(np.uint8)).resize((W, H), Image.BICUBIC), float) / 255
q = R.rim; R.rim = lambda al, dx, dy, r=2.: q(al, dx * F, dy * F, r * F)
src = inspect.getsource(R.light).replace('(-8, 78)', f'({-8*F}, {78*F})').replace('iterations=4', f'iterations={4*F}').replace(', .8), 0, 1); dark', f', {.8*F}), 0, 1); dark')
src = src.replace('float) > 127) * 1.; g = (h', f'float) > 127) * 1.; h = (N.zoom(h, {F}, order=1, grid_mode=True, mode="nearest") > .5) * 1.; g = (h')      # the hat of the cat
if os.environ.get('ALONE'): src = src.replace("if name == 'clare':", "if False:")
exec(src, R.__dict__); R.light(name, im).save(out); print(out)
