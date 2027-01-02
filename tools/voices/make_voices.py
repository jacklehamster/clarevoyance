#!/usr/bin/env python3
"""[LANGS=fr] make_voices.py MODELS OUT [name...] - the voices of the White City (see lines.py), in French and in English: OUT/vo_fr_*.mp3 and OUT/vo_en_*.mp3.

They are made on this computer by Piper (`pip install piper-tts numpy`, a virtual environment is enough), with two models of many speakers that were
trained on recordings under CC BY 4.0 (they are named in the credits, credits.cpp): put in MODELS
    fr_FR-mls-medium.onnx + .onnx.json      https://huggingface.co/rhasspy/piper-voices  (fr/fr_FR/mls/medium)
    en_GB-vctk-medium.onnx + .onnx.json     (en/en_GB/vctk/medium)
Everybody has a speaker of their own (CAST: woman or man, how old). The models do not say who is who, so each speaker is heard once and measured (how
high the voice is), and the cast takes them in order: the same people have the same voices every time. ffmpeg must be on PATH.

The French model has only heard long sentences, and stammers when it is given two words: so it says them at the head of a long one (TAIL), and the head is
cut off at a pause. Which pause? Each cut is compared with the same words said by the voice of the Mac (`say`, a ruler only: none of it is kept), and the
nearest one of TRIES is taken. WORST is printed at the end: whatever is above .75 there has probably said something else.
PART=2/4 makes one quarter of them, to run four side by side."""
import io, json, os, re, subprocess, sys, tempfile, wave
import numpy as np
from piper_tts import PiperVoice, SynthesisConfig
from lines import lines, clip, WHOLE
MODEL = dict(fr='fr_FR-mls-medium', en='en_GB-vctk-medium')
SAMPLE = dict(fr='Bonjour, je vous attendais depuis ce matin.', en='Good morning, I have been waiting for you.')
# who: (f woman, m man, c child, from the lowest voice 0 to the highest 1, how fast, how much higher than the speaker really is)
CAST = dict(waitress=('f', .60, 1.05, 1), clerk=('m', .55, 1.05, 1), early=('m', .20, .86, .97), lens=('m', .70, 1.02, 1), squint=('c', .30, 1.0, 1.16), wants=('c', .75, 1.0, 1.24),
    sensei=('m', .08, .90, .98), pupil=('c', .20, 1.0, 1.14), parent=('f', .45, 1.0, 1), folds=('f', .15, .95, .98), broth=('m', .30, 1.08, 1), slurp=('m', .62, 1.12, 1), scissors=('f', .72, 1.10, 1.02),
    steeps=('f', .35, .92, 1), writes=('f', .55, .95, 1), token=('m', .42, 1.05, 1), champ=('c', .10, 1.08, 1.12), torch=('f', .30, 1.0, 1), guide=('f', .65, 1.05, 1), child=('c', .60, .95, 1.22), han=('f', .22, .90, .98),
    draws=('c', .85, .98, 1.22), fruit=('m', .48, 1.12, 1), boy=('c', .45, 1.10, 1.20), dino=('c', .95, 1.02, 1.27), hosts=('m', .36, 1.05, 1), popcorn=('f', .85, 1.08, 1.03), cook=('f', .10, 1.05, 1), eater=('m', .25, .98, 1),
    eater3=('m', .04, .80, .95), lovers=('f', .78, 1.0, 1), icekid=('c', .70, 1.14, 1.24), owner=('m', .15, .90, .97), mum=('f', .50, .98, 1), ballgame=('c', .50, 1.12, 1.18), ducks=('f', .05, .88, .96), castle=('c', .90, .95, 1.27),
    glacier=('m', .80, 1.05, 1), wheelman=('m', .12, .95, .99), doctor=('m', .33, .92, 1), cashier=('f', .42, 1.02, 1), waiting2=('m', .50, .95, 1),
    seller=('m', .66, 1.08, 1), elder=('m', .06, .82, .96), lady=('f', .28, 1.02, 1), lady2=('f', .48, 1.05, 1), hurried=('m', .58, 1.18, 1), man2=('m', .22, 1.0, 1), postie=('f', .68, 1.08, 1), phones=('c', .15, 1.1, 1.08), leash=('m', .38, .98, 1),
    offduty=('f', .38, 1.0, 1), crossword=('m', .09, .88, .97), sponge=('f', .80, 1.12, 1.02), tourist=('m', .46, 1.06, 1), brolly=('m', .17, .92, .98), streams=('m', .778, 1.14, 1.03),
    lou=('c', .40, .92, 1.20), loug=('f', .62, 1.0, 1), tom=('m', .72, 1.06, 1.02), child_g=('f', .58, .98, 1), castle_g=('m', .52, 1.0, 1), boy_g=('m', .74, 1.12, 1), dino_g=('f', .33, 1.0, 1), wants_g=('f', .82, 1.0, 1), champ_g=('m', .40, 1.0, 1))      # a new one always last: those before keep their voices
RATE, LOUD = 24000, .085
def pitch(a, hz):
    """the middle of how high the voice is, in Hz"""
    n = int(.04 * hz); out = []
    for i in range(0, len(a) - n, n // 2):
        w = a[i:i + n]; w = w - w.mean(); e = np.sqrt((w * w).mean())
        if e < .02: continue
        c = np.correlate(w, w, 'full')[n - 1:]; lo, hi = int(hz / 400), int(hz / 65); k = lo + int(np.argmax(c[lo:hi])); 
        if c[k] > .45 * c[0]: out.append(hz / k)
    return float(np.median(out)) if out else 0
def say(v, text, who, slow=1.0):
    b = io.BytesIO()
    with wave.open(b, 'wb') as w: v.synthesize_wav(text, w, syn_config=SynthesisConfig(speaker_id=who, length_scale=slow, noise_scale=.6, noise_w_scale=.7))
    b.seek(0)
    with wave.open(b) as w: return np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(np.float32) / 32768, w.getframerate()
SHORT = 60                                # letters: a longer sentence needs no tail
TAIL = 'je vous attendais depuis ce matin, et je suis bien content de vous revoir ici.'
RULER, TRIES, MORE, NEAR, WRONG = dict(fr='Thomas', en='Daniel'), 4, 16, .70, .90      # still farther than NEAR after TRIES: go on, up to MORE; farther than WRONG: rather silent
def within(v, text, who, slow):
    """the words at the head of a long sentence: every cut that may be the right one"""
    s = []
    for p in v.phonemize(text): s += list(p) + [' ']
    s = s[:-2] + ['.', ' '] if s[-2] in '.!,' else s
    r = v.phoneme_ids_to_audio(v.phonemes_to_ids(s + list(v.phonemize(TAIL)[0])), SynthesisConfig(speaker_id=who, length_scale=slow, noise_scale=.333, noise_w_scale=.333))
    a = np.asarray(r[0] if isinstance(r, tuple) else r, np.float32); hz = v.config.sample_rate; h = hz // 100; e = np.array([np.sqrt((a[i:i + h] ** 2).mean()) for i in range(0, len(a) - h, h)])
    quiet = e < max(.008, .06 * np.percentile(e, 95)); want = (.35 + .065 * len(text)) * slow * 100; out = []; i = 0
    while i < len(quiet):
        j = i
        while j < len(quiet) and quiet[j]: j += 1
        if j - i >= 7 and .4 * want < i < 2.2 * want: out.append(a[:(i + 5) * h])
        i = max(j, i + 1)
    return out
LEAST = 22                               # letters: whoever says "Bon." before a sentence says both at one go, or the French model swallows it
def pieces(words, least):
    out = []
    for p in re.findall(r'[^.!?]+[.!?]+', words):
        if out and (len(out[-1]) < least or len(p.strip()) < least): out[-1] += ' ' + p.strip()
        else: out.append(p.strip())
    return out
PAUSE = .42                              # seconds, between two sentences of somebody who says all of his line
def best_of(v, words, who, slow, lang, models):
    r = kept(words, lang, models); hz = v.config.sample_rate; best = (9, None)
    for t in range(MORE):
        if t >= TRIES and best[0] < NEAR: break
        for x in within(v, words, who, slow) if lang == 'fr' and len(words) < SHORT else [say(v, words, who, slow)[0]]:
            x = trim(x, hz); d = far(shape(x), r)
            if d < best[0]: best = (d, x)
    return best
def ruler(text, lang):
    with tempfile.TemporaryDirectory() as d:
        subprocess.run(['say', '-v', RULER[lang], '-o', d + '/r.wav', '--data-format=LEI16@22050', text], check=True)
        with wave.open(d + '/r.wav') as w: return shape(trim(np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(np.float32) / 32768, 22050))
def kept(text, lang, models):
    """the ruler of these words, made once"""
    f = f'{models}/ruler_{clip(lang, text)}.npy'
    if not os.path.exists(f): np.save(f, ruler(text, lang))
    return np.load(f)
def shape(a, hz=22050, n=26, N=551, H=220):
    """what is said, without who says it: cepstrum, one line every hundredth of a second"""
    a = np.append(a[0], a[1:] - .97 * a[:-1]); a = np.pad(a, (0, max(0, N + 2 * H - len(a)))); P = np.abs(np.fft.rfft(np.stack([a[i:i + N] * np.hamming(N) for i in range(0, len(a) - N, H)]), 1024)) ** 2
    lo, hi = (2595 * np.log10(1 + f / 700) for f in (80, 7600)); at = 1025 * 700 * (10 ** (np.linspace(lo, hi, n + 2) / 2595) - 1) / hz; k = np.arange(513)
    B = np.stack([np.clip(np.minimum((k - at[i]) / (at[i + 1] - at[i]), (at[i + 2] - k) / (at[i + 2] - at[i + 1])), 0, 1) for i in range(n)])
    C = np.log(P @ B.T + 1e-8) @ np.cos(np.pi * np.outer(np.arange(1, 14), np.arange(n) + .5) / n).T; return (C - C.mean(0)) / (C.std(0) + 1e-6)
def far(x, y):
    """how far apart they are, however fast each is said (dynamic time warping)"""
    d = np.sqrt(((x[:, None] - y[None]) ** 2).mean(2)); n, m = d.shape; one = np.full(n + 1, 1e9); two = one.copy(); two[0] = 0      # by diagonals: two is i+j-2, one is i+j-1
    for k in range(2, n + m + 1):
        i = np.arange(max(1, k - m), min(n, k - 1) + 1); now = np.full(n + 1, 1e9); now[i] = d[i - 1, k - i - 1] + np.minimum(two[i - 1], np.minimum(one[i - 1], one[i]) + .15); two, one = one, now
    return float(one[n]) / (n + m)
def trim(a, hz):
    e = np.convolve(np.abs(a), np.ones(hz // 100) / (hz // 100), 'same'); on = np.where(e > .012)[0]
    if not len(on): return a
    a = a[max(0, on[0] - hz // 50):on[-1] + hz // 12].copy(); n = hz // 200; a[:n] *= np.linspace(0, 1, n); a[-n * 4:] *= np.linspace(1, 0, n * 4); loud = a[np.abs(a) > .02]; return np.clip(a * LOUD / max(1e-4, np.sqrt((loud * loud).mean())) , -.95, .95) if len(loud) else a
def cast(v, lang, models):
    """who plays whom: {name: speaker}"""
    f = f'{models}/heard_{lang}.json'
    if os.path.exists(f): heard = json.load(open(f))
    else: heard = [pitch(*say(v, SAMPLE[lang], k)) for k in range(v.config.num_speakers)]; json.dump(heard, open(f, 'w'))
    p = np.array(heard); women = [int(k) for k in np.argsort(p) if p[k] > 168]; men = [int(k) for k in np.argsort(p) if 70 < p[k] < 150]; print(lang, len(women), 'women,', len(men), 'men'); got = {}; used = set()
    for n, (kind, at, _, _) in CAST.items():
        L = men if kind == 'm' else women; want = at if kind != 'c' else .45 + .55 * at; i = int(round(want * (len(L) - 1))); k = min((abs(j - i), j) for j in range(len(L)) if L[j] not in used)[1]; used.add(L[k]); got[n] = L[k]
    return got
if __name__ == '__main__':
    models, out, only = sys.argv[1], sys.argv[2], set(sys.argv[3:]); total = 0; os.makedirs(out, exist_ok=True); part, parts = (int(x) for x in os.environ.get('PART', '1/1').split('/')); worst = []
    for lang in os.environ.get('LANGS', 'fr en').split():
        v = PiperVoice.load(f'{models}/{MODEL[lang]}.onnx'); who = cast(v, lang, models)
        for q, (n, en, fr, a, b) in enumerate(lines()):
            text, words = (fr, b) if lang == 'fr' else (en, a)
            if not words or (only and n not in only) or q % parts != part - 1: continue
            if os.environ.get('NEW') and (os.path.exists(f'{out}/{clip(lang, text)}.mp3') or (n not in WHOLE and os.path.exists(f'art/solstice/{clip(lang, text)}.mp3'))): continue   # NEW=1: only what is not there yet
            words = re.sub(r'\bShh+\b', 'Shush', words).lstrip('. ')          # it would spell the letters
            _, _, speed, up = CAST[n]; hz = v.config.sample_rate
            if n in WHOLE:                               # sentence by sentence: the best try of each
                got = [best_of(v, p, who[n], up / speed, lang, models) for p in pieces(words, 0 if n == 'doctor' else LEAST)]; gap = np.zeros(int(PAUSE * hz * up), np.float32)
                best = (max(d for d, _ in got), None if any(x is None for _, x in got) else np.concatenate([y for _, x in got for y in (x, gap)][:-1]))
            else: best = best_of(v, words, who[n], up / speed, lang, models)
            d, x = best; worst.append((d, lang, n, words))
            f = f'{out}/{clip(lang, text)}.mp3'
            if x is None or d > WRONG:
                if os.path.exists(f): os.remove(f)
                continue
            p = subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-f', 'f32le', '-ar', str(int(hz * up)), '-ac', '1', '-i', '-', '-ar', str(RATE), '-b:a', '32k', '-map_metadata', '-1', '-write_xing', '0', f], input=x.astype(np.float32).tobytes()); total += os.path.getsize(f); assert p.returncode == 0
    print(total, 'bytes'); [print('WORST %.2f %s %s: %s' % w) for w in sorted(worst, reverse=True)[:8]]
