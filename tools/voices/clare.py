#!/usr/bin/env python3
"""clare.py MODELS OUT fr|en [HOW MANY] - the voice of Clare, for the trailer ONLY (the user: in the game she is never heard).
Women of the models, young and clear, say her one line of the trailer; the ones who say it best (see make_voices.py) are kept: OUT/clare_<language>_<speaker>.wav. The user chose speaker 72 (fr) and 88 (en)."""
import json, re, subprocess, sys
import numpy as np
from piper_tts import PiperVoice
from make_voices import MODEL, best_of, say
LINE = dict(fr="Je ne l'ai pas vu venir. Je vois tout venir.", en="I didn't see him coming. I see everything coming.")
PITCH, SPEED, UP, GAP = (205, 250), 1.04, 1.03, .34
models, out, lang = sys.argv[1:4]; keep = int(sys.argv[4]) if len(sys.argv) > 4 else 3
v = PiperVoice.load(f'{models}/{MODEL[lang]}.onnx'); hz = v.config.sample_rate; heard = np.array(json.load(open(f'{models}/heard_{lang}.json')))
who = [int(k) for k in np.argsort(heard) if PITCH[0] < heard[k] < PITCH[1]]; who = who[::max(1, len(who) // 14)]; got = []
for k in who:
    p = [best_of(v, s.strip(), k, UP / SPEED, lang, models) for s in re.findall(r'[^.]+\.', LINE[lang])]
    if any(x is None for _, x in p): continue
    a = np.concatenate([p[0][1], np.zeros(int(GAP * hz * UP), np.float32), p[1][1]]); got.append((max(d for d, _ in p), k, a)); print('%s %d %.0f Hz: %.2f, %.2f s' % (lang, k, heard[k], got[-1][0], len(a) / hz / UP), flush=True)
for d, k, a in sorted(got, key=lambda g: g[0])[:keep]:
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(int(hz * UP)), '-ac', '1', '-i', '-', '-ar', '48000', f'{out}/clare_{lang}_{k}.wav'], input=a.astype(np.float32).tobytes(), check=True); print('kept', lang, k, '%.2f' % d)
