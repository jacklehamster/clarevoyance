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
name, x, out = sys.argv[1:4]; MOD = name in b.MODERN
if MOD: draw(name, dict(b.E[x])).save(out); print(out); sys.exit()
R.GLOW[name] = R.build(name); R.NOW[0] = name; e = R.stare(name, x, dict(b.E[x]))
if len(sys.argv) > 4: e.update(eval('dict(' + sys.argv[4] + ')'))
im = draw(name, e); s, Z, parts, plain = R.GLOW[name]; z = lambda a: np.clip(N.zoom(a.astype(float), F, order=1, grid_mode=True, mode='nearest'), 0, None)
R.GLOW[name] = (N.gaussian_filter(z(s), F * .5), None, {k: N.gaussian_filter(z(v), F * .35) for k, v in parts.items()}, None)
H, W = b.H * F, b.W * F; R.YY, R.XX = [g / F for g in np.mgrid[0:H, 0:W].astype(np.float32)]
if name == 'desiris': R.FROST = np.array(Image.fromarray((R.FROST * 255).clip(0, 255).astype(np.uint8)).resize((W, H), Image.BICUBIC), float) / 255
q = R.rim; R.rim = lambda al, dx, dy, r=2.: q(al, dx * F, dy * F, r * F)
src = inspect.getsource(R.light).replace('(-8, 78)', f'({-8*F}, {78*F})').replace('iterations=4', f'iterations={4*F}').replace(', .8), 0, 1); dark', f', {.8*F}), 0, 1); dark')
if os.environ.get('ALONE'): src = src.replace("if name == 'clare':", "if False:")
exec(src, R.__dict__); R.light(name, im).save(out); print(out)
