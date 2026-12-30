#!/usr/bin/env python3
"""inside.py IN.wav OUT.mp3 - a voice that is only thought (the user, for Clare in the trailer: "indiquer que ça vient de sa voix intérieure").
Very near and soft, a second voice breathing just beside it on each side, and round it a cloud that belongs to no room: it rises before the word and dies after it.
What is written begins BEFORE seconds before the first word."""
import subprocess, sys
import numpy as np
HZ, BEFORE, AFTER, LOUD = 48000, .30, .95, .38; NEAR, BESIDE, RISES, CLOUD = .92, .20, .22, .34      # how loud (LOUD: all of it, no louder than the man): the voice, its doubles, the cloud before, the cloud after
src, out = sys.argv[1:3]; r = np.random.default_rng(7)
x = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', src, '-f', 'f32le', '-ac', '1', '-ar', str(HZ), '-'], capture_output=True, check=True).stdout, np.float32)
b, n = int(BEFORE * HZ), len(x); N = b + n + int(AFTER * HZ); f = np.fft.rfftfreq(2 * N, 1 / HZ)
def band(y, g): return np.fft.irfft(np.fft.rfft(y, 2 * N) * g, 2 * N)[:N]
v = np.zeros(N); v[b:b + n] = x; near = band(v, (1 + .45 * np.exp(-(f / 260) ** 2)) / (1 + (f / 7500) ** 4) ** .5 * np.minimum(1, (f / 90) ** 2))      # warm, no edge: nothing between her and us
def double(cents, late): t = np.arange(N); return np.interp(t - late * HZ - (2 ** (cents / 1200) - 1) * .35 * HZ * np.sin(2 * np.pi * .7 * t / HZ), t, v)
air = np.minimum(1, (f / 420) ** 2) / (1 + (f / 5200) ** 4) ** .5
def cloud(secs, back):
    m = int(secs * HZ); h = r.standard_normal(m) * np.exp(-5.5 * np.arange(m) / m) * np.minimum(1, np.arange(m) / (.02 * HZ)); h /= np.sqrt((h ** 2).sum())
    y = np.fft.irfft(np.fft.rfft(v[::-1] if back else v, 2 * N) * np.fft.rfft(h, 2 * N) * air, 2 * N)[:N]; return y[::-1] if back else y
ch = [NEAR * near + BESIDE * band(double(c, d), air) + RISES * cloud(.45, True) + CLOUD * cloud(1.5, False) for c, d in ((9, .017), (-11, .024))]
o = np.stack(ch, 1); o *= LOUD / np.abs(o).max(); k = int(.3 * HZ); o[-k:] *= np.linspace(1, 0, k)[:, None] ** 2; o[:480] *= np.linspace(0, 1, 480)[:, None]
subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(HZ), '-ac', '2', '-i', '-', '-b:a', '160k', '-map_metadata', '-1', out], input=o.astype(np.float32).tobytes(), check=True); print(out, '%.2f s' % (N / HZ))
