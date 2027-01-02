"""nightface.py FACES LAKE.png OUT.mp4 SECONDS - Desiris Winter opens her eyes, for the film THIS WINTER: her portrait of the dialogues, drawn large, in the dark of her lake.
FACES: `big.py desiris cold FACES/<i>.png open=…` for 0, .18, .36, .5, and as she is (0 to 4). LAKE.png: her lake with nobody on it. STILL=second writes one picture instead."""
import sys, os, subprocess, numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage as N
FACES, LAKE, OUT, SECS = sys.argv[1], sys.argv[2], sys.argv[3], float(sys.argv[4]); W, H = 1920, 1080; rng = np.random.default_rng(7)
MID, AT, K = (1115, 1395), (940, 615), .58         # between her eyes, in her portrait; where that is in the picture; how large
OPENS, LONG, NEARER = float(os.environ.get('OPENS', 1.1)), .42, .10
w, h = int(2400 * K), int(2720 * K); X, Y = int(AT[0] - MID[0] * K), int(AT[1] - MID[1] * K); n = 5
def load(i):
    a = np.asarray(Image.open(f'{FACES}/{i}.png').convert('RGBA'), np.float32) / 255; a = np.dstack([a[..., :3] * a[..., 3:], a[..., 3]]); im = np.dstack([np.asarray(Image.fromarray(a[..., c]).resize((w, h), Image.LANCZOS)) for c in range(4)])
    o = np.zeros((H, W, 4), np.float32); x0, y0 = max(0, X), max(0, Y); x1, y1 = min(W, X + w), min(H, Y + h); o[y0:y1, x0:x1] = im[y0 - Y:y1 - Y, x0 - X:x1 - X]; return o.clip(0, 1)
P = [load(i) for i in range(n)]; yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
back = np.asarray(Image.open(LAKE).convert('RGB').resize((W, H), Image.LANCZOS).filter(ImageFilter.GaussianBlur(20)), np.float32) / 255 * .75
# the cold light comes from one side; the other goes into the night
side = np.clip((xx - 520) / 1000, 0, 1); dark = (1.02 - .62 * side ** 1.2)[..., None] * np.array([.74, .84, 1.08]); edge = np.clip(1 - np.hypot((xx - AT[0]) / 1250, (yy - AT[1]) / 820) ** 3 * .75, 0, 1)[..., None]
P = [np.dstack([p[..., :3] * dark, p[..., 3]]).astype(np.float32) for p in P]
fx = np.abs(xx - AT[0]) / 240; loose = N.gaussian_filter(np.clip((fx - .85) * 1.1, 0, 1) * np.clip((yy - 260) / 500, 0, 1), 16)       # her hair, not her face
clear = np.clip(1.5 - np.hypot((xx - AT[0]) / 300, (yy - AT[1] + 40) / 400), 0, 1)      # no flake on her face: two of them under an eye look like tears
snow = [(rng.uniform(0, W), rng.uniform(0, H), rng.uniform(.5, 1.) ** 2) for _ in range(60)]
ease = lambda u: (lambda q: q * q * (3 - 2 * q))(min(1., max(0., u)))
def frame(t):
    p = P[min(n - 1, int(ease((t - OPENS) / LONG) * n))];      # one drawing after the other: melted into one another, the lid is seen twice
    z = 1 + NEARER * (t / SECS)
    sx, sy = AT[0] + (xx - AT[0]) / z, AT[1] + (yy - AT[1]) / z + 1.2 * np.sin(t * 1.4); ph = sy * .010 - t * 2.0; L = N.map_coordinates(loose, [sy, sx], order=1, mode='nearest'); sx2 = sx - L * (11 * np.sin(ph) + 5 * np.sin(ph * 1.9 + sx * .012) + 7)
    q = np.dstack([N.map_coordinates(p[..., c], [sy, sx2], order=1, mode='constant') for c in range(4)]); o = back * (1 - q[..., 3:]) + q[..., :3]
    fl = np.zeros((H, W), np.float32)
    for x, y, r in snow:
        cx, cy, R = (x + 60 * np.sin(t * .6 + y) - 50 * r * t) % W, (y + 95 * r * t) % H, 2 + 7 * r; a, b, c, d = int(max(0, cy - 3 * R)), int(min(H, cy + 3 * R + 1)), int(max(0, cx - 3 * R)), int(min(W, cx + 3 * R + 1)); fl[a:b, c:d] += np.exp(-((xx[a:b, c:d] - cx) ** 2 + (yy[a:b, c:d] - cy) ** 2) / (R * R * .6)) * (.35 + .4 * r)
    fl *= 1 - .96 * clear; o = o * edge + fl[..., None] * np.array([.75, .88, 1.]); return (o.clip(0, 1) * 255 + .5).astype(np.uint8)
if os.environ.get('STILL'): Image.fromarray(frame(float(os.environ['STILL']))).save(OUT); sys.exit()
c = subprocess.Popen(['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', f'{W}x{H}', '-r', '60', '-i', '-', '-c:v', 'libx264', '-crf', '13', '-preset', 'fast', '-pix_fmt', 'yuv420p', OUT], stdin=subprocess.PIPE)
for k in range(int(SECS * 60)): c.stdin.write(frame(k / 60).tobytes())
c.stdin.close(); c.wait()
