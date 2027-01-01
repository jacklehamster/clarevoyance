"""daylight.py FACES SEA.png OUT.mp4 SECONDS - Deborah opens her eyes, for the film RHYMES: the same face at the same place as Desiris on the page just before it (her eyes at EYES), in front of the sea, and
the sun where the flake was. FACES is a folder with the portrait as big.py draws it, one file for each opening of her eyes: `big.py wheel shut FACES/<i>.png open=…,curl=…,mw=…` for u = 0, .25, .5, .75, 1: open=.78*u, low=.36*u, curl=.2+.62*u, mw=.85+.23*u, inner=2+3*u, blush=.5*u.
SEA.png is the first picture of the shot `last`. Nothing of it is in the game. STILL=second writes one picture instead."""
import sys, os, subprocess, numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage as N
FACES, SEA, OUT, SECS = sys.argv[1], sys.argv[2], sys.argv[3], float(sys.argv[4]); W, H = 1920, 1080
EYES, MID, APART, AS_HER = (1227, 546), (1116, 1172), 472, 173       # where the eyes of Desiris are on her page; where hers are in her portrait; how far apart, there and here
SUN = (.411, .297); OPENS, TAKES_, NEARER = 1.35, 1.1, .075            # the sun in SEA; when her eyes open, in how long; how much nearer at the end
K = AS_HER / APART; w, h = int(2400 * K), int(2720 * K); X, Y = EYES[0] - MID[0] * K, EYES[1] - MID[1] * K
n = len([f for f in os.listdir(FACES) if f.endswith('.png') and f[:-4].isdigit()])
def load(i):                                                            # premultiplied, or her hair gets a dark edge
    a = np.asarray(Image.open(f'{FACES}/{i}.png').convert('RGBA'), np.float32) / 255; a = np.dstack([a[..., :3] * a[..., 3:], a[..., 3]]); im = np.dstack([np.asarray(Image.fromarray(a[..., c]).resize((w, h), Image.LANCZOS)) for c in range(4)])
    o = np.zeros((H + 160, W, 4), np.float32); y, x = int(Y), int(X); m = min(h, H + 160 - y); o[y:y + m, x:x + w] = im[:m]; return o.clip(0, 1)
P = [load(i) for i in range(n)]; lab, _ = N.label(P[0][..., 3] > .03); body = N.gaussian_filter((lab == np.bincount(lab[lab > 0]).argmax()).astype(np.float32), .8)[..., None]; P = [p * body for p in P]      # the dots of her gown go on a little outside it
HH = H + 160; yy, xx = np.mgrid[0:HH, 0:W].astype(np.float32)
sea = np.asarray(Image.open(SEA).convert('RGB').resize((W, H), Image.LANCZOS).filter(ImageFilter.GaussianBlur(13)), np.float32) / 255; sea = np.concatenate([sea, np.repeat(sea[-1:], 160, 0)])
# the light: the sun is behind her, on our left. She is in its shade, warm on that side; a bright edge where it comes round her, and some of the sky over the edges
A = P[0][..., 3]; soft = N.gaussian_filter(A, 9); edge = np.clip(A - N.shift(N.gaussian_filter(A, 5), (3, 11), order=1, mode='nearest'), 0, 1) * A; wrap = np.clip(1 - N.gaussian_filter(A, 26), 0, 1) * A
side = np.clip((xx - X) / w, 0, 1)[..., None]; tint = np.array([1.10, .93, .79]) * (1 - side) + np.array([.80, .68, .74]) * side; RIM = np.array([1.0, .80, .52]); far = np.hypot(xx - SUN[0] * W, yy - SUN[1] * H); glow = np.exp(-far / 300)[..., None] * np.array([1., .86, .62])
def light(p): c = p[..., :3] * tint; c = c + (edge * 1.15)[..., None] * RIM * (1.1 - side * .9) + sea * (wrap * .42)[..., None]; return np.dstack([c, p[..., 3]]).astype(np.float32)
P = [light(p) for p in P]
# the wind from the sea: her hair, more the farther it is from her face and the lower it hangs. Her face and her shoulders do not move
fx, fy = (xx - EYES[0] + 4) / (150 * 1.02), (yy - EYES[1] - 20) / 260; loose = np.clip((np.abs(fx) - .62) * 1.3, 0, 1) * np.clip((yy - EYES[1] + 170) / 420, 0, 1) * np.clip(1.25 - (np.maximum(0, yy - 860)) / 130, 0, 1); loose = N.gaussian_filter(loose, 14)
ease = lambda u: (lambda q: q * q * (3 - 2 * q))(min(1., max(0., u)))
def frame(t):
    u = ease((t - OPENS) / TAKES_) * (n - 1); i = min(int(u), n - 2); p = P[i] if u == i else P[i] * (1 - (u - i)) + P[i + 1] * (u - i)
    z = 1 + NEARER * (t / SECS); cx, cy = EYES; br = 1.2 * np.sin(t * 1.5); sx = cx + (xx[:H] - cx) / z; sy = cy + (yy[:H] - cy) / z + br * .8
    ph = sy * .011 - t * 2.1; L = N.map_coordinates(loose, [sy, sx], order=1, mode='nearest'); sx2 = sx - L * (13 * np.sin(ph) + 6 * np.sin(ph * 1.9 + sx * .012) + 9); q = np.dstack([N.map_coordinates(p[..., c], [sy, sx2], order=1, mode='constant') for c in range(4)])
    b = np.dstack([N.map_coordinates(sea[..., c], [sy * .35 + yy[:H] * .65, sx * .35 + xx[:H] * .65], order=1, mode='nearest') for c in range(3)]); o = b * (1 - q[..., 3:]) + q[..., :3]; o = o + glow[:H] * (.34 + .03 * np.sin(t * 2.3)) * (1 - o * .6); return (o.clip(0, 1) * 255 + .5).astype(np.uint8)
if os.environ.get('STILL'): Image.fromarray(frame(float(os.environ['STILL']))).save(OUT); sys.exit()
c = subprocess.Popen(['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', f'{W}x{H}', '-r', '60', '-i', '-', '-c:v', 'libx264', '-crf', '12', '-preset', 'fast', '-pix_fmt', 'yuv420p', OUT], stdin=subprocess.PIPE)
for k in range(int(SECS * 60)): c.stdin.write(frame(k / 60).tobytes())
c.stdin.close(); c.wait()
