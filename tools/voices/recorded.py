"""recorded.py TAKE.json TAKE.mp3 [OUT] - cuts one recording of several people into the clips of the game (Clarisse, Deborah, the kind man: see README.md).

TAKE.json: {"lang": "fr", "turns": [{"who": "clare" | "deborah" | "doctor", "text": the whole line as it is in the story, "start": seconds}, ...]}; a turn
whose text is empty is thrown away. The starts that come with a recording are only near the truth: each one is put in a real silence, the whole take at once,
so that no piece is shorter or longer than its words allow. Then every clip is trimmed and brought to the same loudness as the other voices.
It prints what to listen to again: a cut with hardly any silence, words that are said too fast or too slowly, a clip that does not end in silence."""
import json, os, re, subprocess, sys
import numpy as np
from lines import clip
HZ, LOUD, FRAME = 44100, .085, 441          # 100 frames a second exactly
def load(path): return np.frombuffer(subprocess.run(['ffmpeg', '-loglevel', 'error', '-i', path, '-f', 'f32le', '-ac', '1', '-ar', str(HZ), '-'], capture_output=True, check=True).stdout, np.float32)
def pauses(a, quiet=.008, least=4):
    q = np.append(np.array([np.sqrt((a[i:i + FRAME] ** 2).mean()) for i in range(0, len(a) - FRAME, FRAME)]) < quiet, False); out = []; i = 0
    while i < len(q):
        if q[i]:
            j = i
            while q[j]: j += 1
            if j - i >= least: out.append((i / 100, j / 100))
            i = j
        i += 1
    return out
def away(p, s): return max(0, p[0] - .1 - s, s - p[1] - .1)
def cuts(a, turns):
    end = len(a) / HZ; P = [(0, 0)] + pauses(a) + [(end, end)]; N = len(turns); best = {0: (0, None)}; track = []
    def fits(t, p, q):                          # the words of t, said from the end of one silence to the start of another
        d = P[q][0] - P[p][1]; m = len(re.sub(r'[^\w]', '', t['text'])); low, high = m / 27, m / 6.5 + 1
        return 9 if d <= .1 else 0 if not m else 6 * max(0, low - d) / max(.3, low) + 2 * max(0, d - high)
    for k in range(1, N + 1):
        new = {}
        for q in [len(P) - 1] if k == N else [i for i in range(1, len(P) - 1) if away(P[i], turns[k]['start']) < 1.2]:
            long = P[q][1] - P[q][0]; c = 0 if k == N else away(P[q], turns[k]['start']) * 1.5 - 1.2 * min(.5, long) + (long < .1)
            o = [(v + fits(turns[k - 1], p, q) + c, p) for p, (v, _) in best.items() if p < q]
            if o: new[q] = min(o)
        assert new, f'no silence near turn {k}: {turns[min(k, N - 1)]}'; track.append(new); best = new
    q = len(P) - 1; C = []
    for new in reversed(track): C.append(q); q = new[q][1]
    C = C[::-1][:-1]
    for k, q in enumerate(C):
        if P[q][1] - P[q][0] < .1 or away(P[q], turns[k + 1]['start']) > .3: print('  ? the cut before:', turns[k + 1]['text'] or '(nothing)')
    return [0] + [int((P[q][0] + P[q][1]) / 2 * HZ) for q in C] + [len(a)]
def trim(x):
    n = HZ // 100; e = np.sqrt(np.convolve(x * x, np.ones(n) / n, 'same')); on = np.where(e > max(.004, .03 * e.max()))[0]; x = x[max(0, on[0] - HZ // 40):on[-1] + HZ // 9].copy()
    n = HZ // 150; x[:n] *= np.linspace(0, 1, n); x[-n * 6:] *= np.linspace(1, 0, n * 6); loud = x[np.abs(x) > .02]; x *= LOUD / max(1e-4, np.sqrt((loud * loud).mean()))
    return np.tanh(x / .93) * .93 if np.abs(x).max() > .93 else x
if __name__ == '__main__':
    J = json.load(open(sys.argv[1], encoding='utf-8')); a = load(sys.argv[2]); out = sys.argv[3] if len(sys.argv) > 3 else 'art/solstice'; B = cuts(a, J['turns'])
    for k, t in enumerate(J['turns']):
        if not t['text']: continue
        x = trim(a[B[k]:B[k + 1]]); rate = len(t['text']) / (len(x) / HZ)
        subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-f', 'f32le', '-ar', str(HZ), '-ac', '1', '-i', '-', '-ar', '24000', '-b:a', '40k', '-map_metadata', '-1', '-write_xing', '0', f"{out}/{clip(J['lang'], t['text'], t['who'])}.mp3"], input=x.astype(np.float32).tobytes(), check=True)
        if not 6 < rate < 24: print(f'  ? {rate:.0f} letters a second: {t["text"]}')
