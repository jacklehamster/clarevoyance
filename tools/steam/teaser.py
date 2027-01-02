"""teaser.py way|dolls|whale|rhymes|winter|nope|second|door en|fr OUT.mp4 - the three short films beside the trailer (the user asked for several, "sans gameplay ça va"; three advisers, then a choice):
  second  ONE SECOND: only her face. She feels it, and one second later it happens; the third time we are not told what
  door    THE DOOR: something knocks at night, with the voice of her father. It hums Knights, and the last note comes too late
  nope    NOT LIKE THAT: she falls, refuses it, and the same second is played again; it stops when the dragon breathes in
The scenes are tools/steam/teasers/*.txt, filmed by the program (TAKES/<name>.mp4 at 60 a second, <name>.raw what it sounds like). One film for both languages:
(rhymes also wants BURST: the second of flake.mp4 at which her flake bursts). The words are laid over it here. Nothing in them comes from after chapter 4. TUBE is tools/steam/sound.cpp, compiled; LOGO, SKY: the title and the sunset."""
import sys, os, subprocess, tempfile
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from scipy import signal
what, LG, OUT = sys.argv[1:4]; FR = LG == 'fr'; E = os.environ; TAKES, TUBE, GAME, LOGO, SKY = (E[k] for k in ('TAKES', 'TUBE', 'GAME', 'LOGO', 'SKY')); HZ, D = 48000, tempfile.mkdtemp(); rng = np.random.default_rng(4)
FONT = '/System/Library/Fonts/Supplemental/STIXTwoText.ttf'; SLANT = '/System/Library/Fonts/Supplemental/STIXTwoText-Italic.ttf'
run = lambda *a, **k: subprocess.run([str(x) for x in a], check=True, **k)
# ---- what is heard
def raw(p): return signal.resample_poly(np.fromfile(p, np.float32).reshape(-1, 2), 160, 147).astype(np.float32)
def tube(cues, secs):
    open(D + '/c.txt', 'w').write('\n'.join(cues) + '\n'); run(os.path.abspath(TUBE), D + '/c.txt', D + '/o.raw', secs, cwd=GAME, stdout=subprocess.DEVNULL); return raw(D + '/o.raw')
class Track:
    def __init__(s, secs): s.a = np.zeros((int(secs * HZ) + HZ, 2), np.float32)
    def put(s, x, at, gain=1, pan=0):
        x = np.asarray(x, np.float32); x = np.stack([x, x], 1) if x.ndim == 1 else x; i = int(at * HZ); n = min(len(x), len(s.a) - i); s.a[i:i + n] += x[:n] * gain * np.array([min(1, 1 - pan), min(1, 1 + pan)], np.float32)
def fade(x, a=.01, b=.01): x = x.copy(); n, m = int(a * HZ), int(b * HZ); x[:n] *= np.linspace(0, 1, n)[:, None] if x.ndim > 1 else np.linspace(0, 1, n); x[-m:] *= np.linspace(1, 0, m)[:, None] if x.ndim > 1 else np.linspace(1, 0, m); return x
def low(x, f, o=2): return signal.sosfilt(signal.butter(o, f, 'low', fs=HZ, output='sos'), x, axis=0)
def knock(hard=1.):                       # knuckles on thick wood: a few dull modes, and the room behind them
    t = np.arange(int(.9 * HZ)) / HZ; x = sum(g * np.sin(2 * np.pi * f * (1 + rng.uniform(-.01, .01)) * t + rng.uniform(0, 1)) * np.exp(-t * d) for f, d, g in ((92, 16, 1.), (147, 22, .8), (231, 30, .55), (388, 46, .30), (610, 70, .16), (1130, 120, .07)))
    x += low(rng.standard_normal(len(t)), 900 + 900 * hard) * np.exp(-t * 150) * 1.6; e = np.zeros(int(1.6 * HZ)); e[:len(x)] = x
    for dt, g in ((.031, .22), (.047, .17), (.083, .12), (.127, .08), (.190, .05)): k = int(dt * HZ); e[k:k + len(x)] += low(x, 1400) * g
    return e * .55 * hard
def hum(notes, beat):                     # a man who hums, mouth shut, behind a door; notes: (beat, key, beats)
    T = max(a + l for a, k, l in notes) * beat + 1; n = int(T * HZ); f = np.zeros(n); g = np.zeros(n); t = np.arange(n) / HZ
    for a, k, l in notes: i, j = int(a * beat * HZ), int((a + l) * beat * HZ); f[i:] = 440 * 2 ** ((k - 69) / 12); g[i:j] = 1
    k = int(.045 * HZ); f = np.convolve(np.pad(f, (k, k), 'edge'), np.ones(2 * k + 1) / (2 * k + 1), 'valid'); m = signal.windows.hann(int(.16 * HZ)); g = signal.fftconvolve(g, m / m.sum(), 'same')
    slow = low(rng.standard_normal(n), 3) * 60; f = f * (1 + .006 * np.sin(2 * np.pi * 4.9 * t) + .002 * slow); ph = 2 * np.pi * np.cumsum(f) / HZ; x = sum(a * np.sin(q * ph) for q, a in ((1, 1.), (2, .42), (3, .16), (4, .10), (5, .03))) + low(rng.standard_normal(n), 500) * .10
    x = low(x * g, 620, 3); w = np.zeros(n + HZ); w[:n] = x
    for dt, q in ((.043, .25), (.071, .2), (.113, .14), (.171, .1), (.26, .06)): i = int(dt * HZ); w[i:i + n] += x * q
    return w * .30
def wind(secs):
    n = int(secs * HZ); t = np.arange(n) / HZ; o = []
    for c in range(2): a = rng.standard_normal(n); o.append(signal.sosfilt(signal.butter(2, (180, 520), 'band', fs=HZ, output='sos'), a) * (.5 + .5 * np.sin(2 * np.pi * t / 7.3 + c * .6) * np.sin(2 * np.pi * t / 4.1)) + low(a, 90) * 1.2)
    return np.stack(o, 1) * .10
# ---- what is read
def words(t, x, y, size=64, italic=True, align='center', shade=.75):
    im = Image.new('L', (1920, 1080)); f = ImageFont.truetype(SLANT if italic and os.path.exists(SLANT) else FONT, size); ImageDraw.Draw(im).multiline_text((x, y), t, font=f, fill=255, anchor='mm', align=align, spacing=18)
    s = im.filter(ImageFilter.GaussianBlur(16)).point(lambda v: min(255, int(v * 2.6))); o = Image.new('RGBA', im.size, (8, 6, 24, 255)); o.putalpha(s.point(lambda v: int(v * shade))); p = Image.new('RGBA', im.size, (250, 242, 226, 255)); p.putalpha(im); o.alpha_composite(p); return o
def name_in(line, name, y, size, tint=(126, 216, 255), glow=.6):       # one line in which one word is a name: it has the colour of ice, and a cold light round it
    f = ImageFont.truetype(SLANT if os.path.exists(SLANT) else FONT, size); w = [f.getlength(q) for q in (line, line[:line.index(name)])]; o = Image.new('RGBA', (1920, 1080)); x = 960 - w[0] / 2
    for q, a, c in ((line[:line.index(name)], x, (238, 246, 255)), (name, x + w[1], tint), (line[line.index(name) + len(name):], x + f.getlength(line[:line.index(name) + len(name)]), (238, 246, 255))):
        im = Image.new('L', o.size); ImageDraw.Draw(im).text((a, y), q, font=f, fill=255, anchor='lm'); k = im.filter(ImageFilter.GaussianBlur(22)).point(lambda v: min(255, int(v * 1.6))); h = Image.new('RGBA', o.size, (*(tint if q == name else (10, 12, 34)), 255)); h.putalpha(k.point(lambda v: int(v * glow))); o.alpha_composite(h); p = Image.new('RGBA', o.size, (*c, 255)); p.putalpha(im); o.alpha_composite(p)
    return o
inp, fil, seg, laid = [], [], [], []
def add(*a): inp.extend(str(x) for x in a); return sum(1 for x in inp if x == '-i') - 1
def take(n, a, l, more=''): k = add('-ss', f'{a:.4f}', '-t', f'{l + .1:.4f}', '-i', f'{TAKES}/{n}.mp4'); fil.append(f'[{k}:v]setpts=PTS-STARTPTS,fps=60,tpad=stop_mode=clone:stop_duration=0.3,trim=0:{l:.4f},setpts=PTS-STARTPTS{more},setsar=1,format=yuv420p[v{len(seg)}]'); seg.append(l)
def black(l): fil.append(f'color=c=0x04040a:s=1920x1080:r=60:d={l:.4f},setsar=1,format=yuv420p[v{len(seg)}]'); seg.append(l)
def say(t, a, b, *w, i=.35, o=.35, **k): laid.append((words(t[FR], *w, **k), a, b, i, o))
def still(p, l, zoom=.00022): k = add('-loop', 1, '-framerate', 60, '-t', f'{l:.3f}', '-i', p); fil.append(f"[{k}:v]zoompan=z='1.0+on*{zoom}':x='iw/2-iw/zoom/2':y='ih/2-ih/zoom/2':d=1:s=1920x1080:fps=60,trim=0:{l:.4f},setpts=PTS-STARTPTS,setsar=1,format=yuv420p[v{len(seg)}]"); seg.append(l)
def title(at, l, line, wide=1180, gap=.3, mid=500, halo=(26, 1.5, (14, 6, 40))):         # the name, and one line under it
    lo = Image.open(LOGO).convert('RGBA'); a, b, c, d = lo.split()[3].point(lambda v: 255 if v > 90 else 0).getbbox(); k = wide / (c - a); m = min(a, b, lo.width - c, lo.height - d, 90); lo = lo.crop((a - m, b - m, c + m, d + m)); lo = lo.resize((int(lo.width * k), int(lo.height * k)), Image.LANCZOS); m = int(m * k); o = Image.new('RGBA', (1920, 1080)); y = mid - lo.height // 2 + m; sh = Image.new('L', o.size); sh.paste(lo.split()[3], (960 - lo.width // 2, y - m + 6)); sh = sh.filter(ImageFilter.GaussianBlur(halo[0])).point(lambda v: min(255, int(v * halo[1]))); o.paste((*halo[2], 255), (0, 0), sh); o.alpha_composite(lo, (960 - lo.width // 2, y - m)); laid.append((o, at + gap, at + l + .1, .8, .01))
    if line: laid.append((words(line[FR], 960, y + lo.height - 2 * m + 100, 60, False), at + gap + 1.1, at + l + .1, .8, .01))
DEMO = ('Play the free demo', 'Joue à la démo gratuite')

if what == 'second':
    F0, CUT = .9, 21.55                               # the film begins at F0; there it goes black, one second after her tears
    L = CUT - F0; take('second', 0, L, ',fade=t=in:st=0:d=0.8'); black(2.2); q = L + 2.2; black(3.4); r = q + 3.4; black(5.8); T = r + 5.8; at = lambda s: s - F0
    say(('She is\none second\nahead of you.', 'Elle a\nune seconde\nd’avance sur toi.'), at(2.2), at(5.7), 1575, 520, 72)
    say(('She has never been wrong.', 'Elle ne s’est jamais trompée.'), q, q + 3.1, 960, 520, 72); title(r, 5.8, DEMO)
    S = Track(T); g = raw(f'{TAKES}/second.raw'); n = int(at(20.55) * HZ); S.put(fade(g[:n], .8, .12), 0, 1.2); S.put(wind(at(20.55)) * .5, 0, 1); S.a[n:] = 0            # with her tears, everything is silent
    S.put(tube(['0 music 0', '0.05 sfx 23 1'], 2), at(20.75), .9); S.put(tube(['0 music 0', '0.02 sfx 22 1', '.9 mood .6 0', '.9 music 10'], 5.8), r, 1); LOUD = -18
if what == 'door':
    F0 = 2.5; NIGHT = ",eq=brightness=-.015:contrast=1.06:saturation=.86,colorbalance=rs=-.05:bs=.09:rm=-.05:bm=.05"; DARK = NIGHT + ',vignette=PI/4.2'
    c = 2.6; cuts = [(c, 5.0, 1), (c + 5, 2.6, 0), (c + 7.6, 4.4, 1), (c + 12, 4.6, 0), (c + 16.6, 6.4, 1), (c + 23, 2.8, 0), (c + 25.9, 1.3, 0), (c + 27.2, .9, 1)]; black(2.5); t = 2.5; at = []
    for a, l, dark in cuts: at.append(t); take('door', a + .034 - F0, l - .034, DARK if dark else NIGHT); t += l - .034
    end = t; black(2.0); r = t + 2.0; black(5.6); T = r + 5.6
    say(('“Clare?\nIt is cold\nout here.”', '« Clare ?\nIl fait froid,\ndehors. »'), at[0] + 1.5, at[0] + 4.7, 1500, 470); say(('...Papa?', '...Papa ?'), at[1] + .75, at[1] + 2.5, 1575, 540, 76, i=.2, o=.1)
    say(('“Open the door,\nlittle one. I have\nbrought you\nsomething.”', '« Ouvre, petite.\nJe t’ai rapporté\nquelque chose. »'), at[2] + .3, at[2] + 4.2, 1500, 470); say(('Your father\nnever knocked.', 'Ton père\nne frappait\njamais.'), at[3] + .3, at[3] + 2.5, 400, 520, 72, o=.15); say(('He hummed.', 'Il chantonnait.'), at[3] + 2.65, at[3] + 4.5, 400, 520, 72, i=.2, o=.1)
    say(('One note\ntoo late.', 'Avec une note\nde retard.'), at[5] + .35, at[5] + 2.75, 400, 520, 72, o=.1); title(r, 5.6, DEMO)
    S = Track(T); S.put(fade(wind(end), 1.2, .02), 0, 2.4); g = raw(f'{TAKES}/door.raw'); S.put(g[:int((end - 2.5) * HZ)], 2.5, 1.5)
    for q, w in ((1.0, .9), (1.52, .85), (2.04, 1.)): S.put(knock(w), q, 1.25, .25)
    S.put(hum([(0, 52, .8), (1, 52, .8), (2, 50, .5), (2.5, 48, .5), (4.35, 50, 2.0)], .86), at[4] + .7, .36, .2)          # Knights, as it is written (bar 26): the last note should have come at 3
    S.put(tube(['0 music 0', '0.02 sfx 23 1'], 1.2), at[6] + .1, .8); S.put(knock(1.7), end - .02, 1.5, 0); S.a[int((end + 1.2) * HZ):] = 0; S.put(fade(wind(5.6), 1.5, 2) * .8, r, 1); S.put(tube(['0 music 0', '0.02 sfx 22 1'], 5.4), r, .8); LOUD = -22
if what == 'nope':
    # what the program writes in the picture is in one language: <name>f are the French takes
    # the takes: from where in the program, when she dies, when time goes back, when it is over, where the second try is left
    q = 'f' if FR else ''; LAKE, FIVE, DRAG = dict(n='lake' + q, f0=.2, a=.3, die=3.02, back=4.19, on=5.70, z=12.2), dict(n='five' + q, f0=2.2, a=2.4, die=8.0, back=9.17, on=10.90, z=21.6), dict(n='drag', f0=31.0, a=31.05, z=32.7); STOP = 3.0
    A, B = 7.6, 9.7; n = LAKE['n']; run('ffmpeg', '-v', 'error', '-y', '-i', f'{TAKES}/{n}.mp4', '-filter_complex', f'[0:v]split=3[x][y][z];[x]trim=0:{A},setpts=PTS-STARTPTS[a];[y]trim={A}:{B},setpts=(PTS-STARTPTS)/2[b];[z]trim={B},setpts=PTS-STARTPTS[c];[a][b][c]concat=n=3,fps=60', '-c:v', 'h264_videotoolbox', '-b:v', '70M', f'{TAKES}/{n}_r.mp4')       # on her stone she waits for the next one: twice as fast (whoever looks on must not think that nobody plays)
    g = np.fromfile(f'{TAKES}/{n}.raw', np.float32).reshape(-1, 2); np.concatenate([g[:int((A + B) / 2 * 44100)], g[int(B * 44100):]]).tofile(f'{TAKES}/{n}_r.raw'); LAKE['n'] += '_r'; LAKE['z'] -= (B - A) / 2
    m = tube(['0 mood 1 0', '0 music 21'], 40)[int(.4 * HZ):]; p = 0.; T0 = 0; S = Track(60); t = 0.
    for s in (LAKE, FIVE):
        take(s['n'], s['a'] - s['f0'], s['z'] - s['a']); g = raw(f"{TAKES}/{s['n']}.raw"); S.put(fade(g[int((s['a'] - s['f0']) * HZ):int((s['z'] - s['f0']) * HZ)], .01, .03), t, .85); d, b, o = (t + s[k] - s['a'] for k in ('die', 'back', 'on'))
        n = int((d - t) * HZ); S.put(fade(m[int(p * HZ):int(p * HZ) + n], .01, .02), t, 1); p += n / HZ; u = m[int(p * HZ):int((p + .5) * HZ)]; S.put(fade(low(u, 500), .01, .45), d, .9)       # it stops, as under water
        l = o - b; u = m[int(max(0, p - 2 * l) * HZ):int(p * HZ)][::-1][::2]; S.put(fade(u, .25, .02), b, .55); e = t + s['z'] - s['a']; n = int((e - o) * HZ); S.put(fade(m[int(p * HZ):int(p * HZ) + n], .005, .005), o, 1); p += n / HZ; t = e
    l = DRAG['z'] - DRAG['a']; take(DRAG['n'], DRAG['a'] - DRAG['f0'], l); g = raw(f'{TAKES}/{DRAG["n"]}.raw'); S.put(fade(g[int(.35 * HZ):int(2.2 * HZ)], .01, .005), t, .85); n = int(l * HZ); S.put(fade(m[int(p * HZ):int(p * HZ) + n], .005, .005), t, 1); p += l; t += l
    f = D + '/f.png'; run('ffmpeg', '-v', 'error', '-y', '-ss', f"{DRAG['z'] - DRAG['f0'] - .017:.3f}", '-i', f'{TAKES}/{DRAG["n"]}.mp4', '-frames:v', 1, f); im = Image.open(f).convert('RGB'); q = np.asarray(im, float) / 255; y = q @ [.3, .59, .11]; q = (y[..., None] * .55 + q * .45) * [.84, .90, 1.34]; im = Image.fromarray((np.clip(q, 0, 1) * 255).astype(np.uint8)).resize((2880, 1620), Image.LANCZOS); im.save(f); still(f, STOP, .00035)       # the next second is held
    say(('One second.\nWhat do you do?', 'Une seconde.\nTu fais quoi ?'), t + .55, t + STOP - .05, 960, 250, 84, i=.25, o=.05); S.put(tube(['0 music 0', '0.05 sfx 23 1', '1.05 sfx 23 1', '2.05 sfx 23 1'], 3), t + .1, 1.3); t += STOP
    r = t; im = Image.open(SKY).convert('RGB').resize((2304, 1296), Image.LANCZOS); im.save(D + '/s.png'); still(D + '/s.png', 5.4); title(r, 5.4, DEMO, gap=.05); T = r + 5.4; S.put(fade(m[int(p * HZ):int((p + 5.4) * HZ)], .003, 1.8), r, 1); LOUD = -15
if what == 'way':
    # THE WAY: her stride never stops, and at each cut the whole world is another one. Two bars of Knights for each; bars 100 to 143, quiet first, then everybody
    U = 6 * 60 / 172; WORLDS = [('road', .5, 2), ('lines', .15, 1), ('burnt', .1, 1), ('clouds', .3, 1), ('lava', .3, 1), ('zen', .1, 1), ('wilds', .5, 1), ('tarn', .1, 1), ('plain', .3, 1), ('seep', .3, 1), ('maize', .3, 1), ('rime', .3, 1), ('bridge', .05, 1), ('works', .5, 1), ('kings', .3, 1), ('dolls', .1, 1), ('edge', .3, 4)]
    S = Track(60); t = P = .15
    for n, a, u in WORLDS:
        l = U * u + (P if t == P else 0); take('w_' + n, a, l, ',fade=t=in:st=0:d=0.9' if n == 'road' else ''); t = P + sum(x[2] for x in WORLDS[:len(seg)]) * U
        g = raw(f'{TAKES}/w_{n}.raw')[int(a * HZ):int((a + l) * HZ)]; S.put(fade(g, .02, .06), t - l, .55)
    title(t - 2 * U, 2 * U + 3.2, None, 1060, mid=300); e = 3.2; fil[-1] = fil[-1].replace('stop_duration=0.3', 'stop_duration=4').replace(f'trim=0:{seg[-1]:.4f}', f'trim=0:{seg[-1] + e:.4f}'); seg[-1] += e; T = t + e
    m = tube(['0 from 16 100', '0 mood 1 0', '0 music 16'], T + 1); S.put(fade(m[:int(T * HZ)], .003, 2.2), P, 1); LOUD = -15
if what == 'rhymes':
    # RHYMES (the user: with the music of Deborah, many shots, as much as possible of the white city, nothing given away): a picture of the embroidered world, then the same idea in the town, and the town takes the whole film.
    # The piano is not regular, so the cuts are where it really plays: BARS is when each bar begins (the 16th step of `piano` in synth.cpp; half a bar: in between)
    BARS = [.099, 2.087, 4.078, 6.066, 8.054, 10.063, 12.275, 14.260, 16.260, 18.268, 20.262, 22.277, 24.480, 26.482, 28.491, 30.491, 32.493, 34.482, 36.690, 38.702, 40.725, 42.719, 44.725, 46.727, 48.939, 50.942, 52.947, 54.947, 56.959, 58.958, 61.179, 63.184, 65.187, 67.193, 69.207, 71.216, 73.424]; PRE = .35
    bar = lambda b: PRE + BARS[int(b)] + (b % 1) * (BARS[int(b) + 1] - BARS[int(b)])
    SHOTS = [('cliff', 0, 0), ('whalebones', 4, 1), ('fire', 6, 0), ('wheel', 7, 1), ('lines', 8, 0), ('laundry', 9, 1), ('rime', 10, 0), ('birds', 11, 1), ('walkers', 12, 0), ('film', 13, 1), ('cat', 14, 0), ('maneki', 15, 1), ('fair', 16, 0), ('stalls', 17, 1), ('square', 18, 1),
             ('crossing', 20, 1), ('claw', 20.5, 1), ('bakery', 21, 1), ('cinema', 21.5, 1), ('buffet', 22, 1), ('toys', 22.5, 1), ('keys', 23, 1), ('bridge', 24, 0), ('pier', 25, 1), *([('ice', 26, 0), ('plays', 27.5, 1)] if E.get('PLAYS') else [('ice', 27, 0)]), ('her', 29, 0)]      # after a silence her piano begins again at bar 30: that is where her flake bursts; its light becomes the sun, she becomes the other one, who opens her eyes (face.mp4: daylight.py; the two faces are at the same place to the line: MELT, how long it takes), and then only the sea is left. PLAYS=1: Deborah is seen at her piano too, in her chair: that tells too much before the game is out (the user: "il est un peu spoiler, non ?")
    T = bar(35.5) + .9; S = Track(T + 1); BURST, MELT = float(E['BURST']), .7; GONE = .9; cut = [0] + [round((bar(b) - .02) * 60) / 60 for _, b, _ in SHOTS[1:]] + [T]      # on a picture, just before the note
    for (n, b, town), t, e in zip(SHOTS, cut, cut[1:]):
        if n == 'her':
            a = BURST - (bar(30) - .02 - t); q = BURST + 1.05 - a; gone = bar(33) - .02 - t; run('ffmpeg', '-v', 'error', '-y', '-ss', f'{a:.4f}', '-t', f'{q + MELT:.4f}', '-i', f'{TAKES}/flake.mp4', '-t', f'{gone + GONE - q:.4f}', '-i', f'{TAKES}/face.mp4', '-i', f'{TAKES}/last.mp4', '-filter_complex', f'[0:v]settb=1/60,fps=60[a];[1:v]settb=1/60,fps=60[b];[2:v]settb=1/60,fps=60[c];[a][b]xfade=transition=fade:duration={MELT}:offset={q:.4f}[d];[d][c]xfade=transition=fade:duration={GONE}:offset={gone:.4f}', '-c:v', 'libx264', '-crf', 12, '-preset', 'fast', '-pix_fmt', 'yuv420p', f'{TAKES}/her.mp4')
            g = raw(f'{TAKES}/last.raw'); S.put(fade(g[:int((gone + GONE - q) * HZ)], MELT, GONE), t + q, .30); S.put(fade(g[:int((e - t - gone) * HZ)], GONE, .08), t + gone, .30)      # the sea is heard as soon as it is seen
        take(n, 0, e - t, ',fade=t=in:st=0:d=1.4' if not t else '')
        if town: g = raw(f'{TAKES}/{n}.raw')[:int((e - t) * HZ)]; S.put(fade(g, .04, .08), t, .30)        # the town has its own noises, very far under the piano; the cloth has none
    title(bar(33.5), T - bar(33.5), None, 1160, mid=560, halo=(70, 1.25, (96, 40, 74))); S.put(fade(tube(['0 music 0', '0 piano 1'], T)[:int((T - PRE) * HZ)], .003, 3.0), PRE, 1); LOUD = -17
if what == 'winter':
    # THIS WINTER (the line is the user's: "This Winter is one you may not survive"). One reads the season, over white woods where whatever moved was taken as it was; then one sees whose NAME it is. The shots: winter.py, her face: nightface.py.
    # The music waits for her to open her eyes; it stops when Clare is held, and nothing is heard any more but her steps. English only: in French the season is not a name
    # The user, of the first one: "on étend un peu plus la neige, et montre Desiris plus vers la fin. Et on peut choisir une autre musique?" So the wood takes half of the film, and Clare walks through it. TUNE: drama (Drama Queen: a music box over the snow, and the same tune breaks out when she opens her eyes) (the one the user chose) or castle (that is "Sewer Garden", whatever castle.mid is called: the user; then the bare bow of the King's last duel)
    SNOW, FROM, UNIT, SOFT, FIGHT, AT, BAR, GAIN = dict(drama=(22, 0, 60 / 74 * 4, 1.25, 21, 8, 60 / 170 * 4, 1.35), castle=(20, 0, 60 / 112 * 6, .9, 27, 176, 60 / 186 * 4.5, 2.1))[E.get('TUNE', 'drama')]
    S = Track(90); t = P = .3; ICY = ',eq=saturation=.86:contrast=1.05,colorbalance=rs=-.05:bs=.06:rm=-.04:bm=.05'; WOOD = [('w_road', 1), ('birds', 1), ('w_under', 1), ('w_face', 1), ('w_stag2', 1), ('w_rush', 1), ('w_shore', 2)]
    for n, u in WOOD:
        l = u * UNIT + (P if n == 'w_road' else 0); q = t - P if n == 'w_road' else t; take(n, 0, l, ICY + (',fade=t=in:st=0:d=1.8' if n == 'w_road' else f',fade=t=out:st={l - .8:.2f}:d=0.8' if n == 'w_shore' else '')); S.put(fade(raw(f'{TAKES}/{n}.raw')[:int(l * HZ)], .05, .1), q, .7 if n == 'w_rush' else .45); t = q + l
    wood = t; seat = t - 2 * UNIT; black(.7); t += .7; face = t; take('face', 0, FACE := 2.75, ',fade=t=in:st=0:d=0.7'); t += FACE; go = t
    S.put(fade(wind(go), 2., .05), 0, 1.3); S.put(fade(tube([f'0 from {SNOW} {FROM}', '0 mood .6 0', f'0 music {SNOW}'], wood)[:int((wood - P + .4) * HZ)], .003, 1.0), P, SOFT); S.put(tube(['0 music 0', f'{seat + 1.35:.2f} sfx 22 .3', f'{face + .25:.2f} sfx 23 1', f'{face + 1.1:.2f} sfx 23 1', f'{face + 1.95:.2f} sfx 23 1.3'], go + 1), 0, 1.1)
    laid.append((name_in('This Winter', 'Winter', 250, 132, (238, 246, 255)), seat + 1.5, wood - .3, 1.1, .7))
    D0 = dict(la=.3, lb=9, lc=17.3, ld=1.2); G = {n: raw(f'{TAKES}/{n}.raw') for n in D0}; at = lambda n, q: int((q - D0[n]) * HZ); CUTS = eval(E['CUTS'])       # (take, second of that duel, bars); seen from near the ground (SOL_LOW=1)
    for n, a, b in CUTS: l = b * BAR; take(n, a - D0[n], l); S.put(fade(G[n][at(n, a):at(n, a + l)], .01, .03), t, .55); t += l
    page = t; A, BURST, END = (float(x) for x in E['PAGE'].split()); take('lc', A - D0['lc'], END - A); S.put(fade(G['lc'][at('lc', A):at('lc', END)], .02, .03), t, .8); t += END - A; burst = page + BURST - A
    tune = lambda at, l: tube([f'0 from {FIGHT} {at}', '0 mood 1 0', f'0 music {FIGHT}'], l + 1); q = int((page - go) * HZ); m = tune(AT, burst - go); S.put(fade(m[:q], .003, .01), go, GAIN); S.put(fade(low(m[q:int((burst - go) * HZ)], 340), .01, .01), page, GAIN * .9); S.put(fade(tune(AT + 8, t - burst)[:int((t - burst) * HZ)], .003, .02), burst, GAIN)
    s0 = .4; a, hit = (float(x) for x in E['SLAP'].split()); z = hit + .8; take('slap', a - s0, z - a); g = raw(f'{TAKES}/slap.raw'); S.put(fade(g[int((a - s0) * HZ):int((z - s0) * HZ)], .01, .02), t, 1.15); S.put(fade(wind(z - a), .3, .02) * .35, t, 1); S.put(tube(['0 music 0'] + [f'{x:.2f} sfx 23 1' for x in np.arange(.9, hit - a - .5, 1.15)], z - a), t, .9); t += z - a
    S.a[int(t * HZ):] = 0; dark = t; black(4.3); t += 4.3; laid.append((name_in('This Winter', 'Winter', 450, 124), dark + .8, t, .5, .5)); laid.append((words('is one you may not survive.', 960, 606, 92, shade=0), dark + 1.9, t, .6, .5)); S.put(fade(wind(4.3 + 5.6), 1., 2.), dark + .5, 1.5); S.put(tube(['0 music 0', '.75 sfx 22 1'], 4), dark, 1)
    r = t; take('back', 0, 5.6, ',fade=t=in:st=0:d=1.0'); title(r, 5.6, None, 1060, mid=420); t += 5.6; T = t; S.put(fade(tube([f'0 from {SNOW} {FROM}', '0 mood .6 0', f'0 music {SNOW}'], 6)[:int(5.6 * HZ)], .01, 2.), r, SOFT * 1.3); LOUD = -17
if what == 'whale':
    # THE WHALE: they wait, she strokes the cat, and somebody very large goes by. The sound is the one of the game
    T = 38.; take('whale', 0, T, ',fade=t=in:st=0:d=1.2'); S = Track(T); g = raw(f'{TAKES}/whale.raw'); S.put(wind(T) * .30, 0, 1); S.put(fade(g[:int(T * HZ)], .5, 1), 0, 1); title(T - 5.6, 5.6, None, 1060, mid=420); LOUD = -19
if what == 'dolls':
    # THE DOLLS: they are happy to have a visitor. In the end they blow out the lamps, and one only hears them
    F0 = .3; CUTS = [(.3, 12.35), (16.75, 20.3), (24.35, 26.95), (29.3, 36.4)]; t = 0; S = Track(60); g = raw(f'{TAKES}/dolls.raw'); at = []
    for a, b in CUTS: at.append(t); take('dolls', a - F0, b - a, ',fade=t=in:st=0:d=0.8' if not t else ''); S.put(fade(g[int((a - F0) * HZ):int((b - F0) * HZ)], .01, .02), t, 1.1); t += b - a
    m = tube(['0 mood 1 0', '0 music 24'], t + 1); q = int(at[3] * HZ); S.put(fade(m[:q], 1.5, .02), 0, .8); S.put(fade(low(m[q:int(t * HZ)], 420), .02, .01), at[3], .8)      # with the lamps the music goes far away
    end = t; black(1.9); r = t + 1.9; black(5.4); T = r + 5.4; S.a[int(end * HZ):] = 0; S.put(tube(['0 music 0', '0.05 sfx 29 1 -.6 1', '0.55 sfx 29 1 .6 1.12'], 1.8), end + .35, 1.2); title(r, 5.4, None); S.put(fade(tube(['0 mood 1 0', '0 music 24'], 5.6)[:int(5.4 * HZ)], .6, 2), r, .75); LOUD = -18
# ---- put together
fil.append(''.join(f'[v{i}]' for i in range(len(seg))) + f'concat=n={len(seg)}:v=1:a=0[w0]')
for i, (im, a, b, fi, fo) in enumerate(laid):
    x, y, *_ = q = im.getbbox(); im.crop(q).save(f'{D}/w{i}.png'); k = add('-loop', 1, '-framerate', 60, '-t', f'{b - a:.3f}', '-i', f'{D}/w{i}.png'); fil.append(f'[{k}:v]format=rgba,fade=t=in:st=0:d={fi}:alpha=1,fade=t=out:st={b - a - fo:.3f}:d={fo}:alpha=1,setpts=PTS+{a:.3f}/TB[t{i}]'); fil.append(f'[w{i}][t{i}]overlay={x}:{y}:eof_action=pass[w{i + 1}]')
fil.append(f'[w{len(laid)}]fade=t=out:st={T - .8:.3f}:d=0.8[z]')
S.a[:int(T * HZ)].tofile(D + '/a.raw')        # one gain for the whole film: silence must stay silence
e = subprocess.run(['ffmpeg', '-hide_banner', '-f', 'f32le', '-ar', str(HZ), '-ac', '2', '-i', D + '/a.raw', '-af', 'ebur128', '-f', 'null', '-'], capture_output=True, text=True).stderr; I = float(e.rsplit('I:', 1)[1].split()[0]); print('was %.1f LUFS, wanted %d, highest %.2f' % (I, LOUD, abs(S.a).max()))
k = add('-f', 'f32le', '-ar', HZ, '-ac', 2, '-i', D + '/a.raw'); fil.append(f'[{k}:a]volume={LOUD - I:.2f}dB,alimiter=limit=0.85:level=false:attack=2:release=80,afade=t=out:st={T - 1.2:.2f}:d=1.2[a]')
run('ffmpeg', '-v', 'error', '-y', *inp, '-filter_complex', ';'.join(fil), '-map', '[z]', '-map', '[a]', '-c:v', 'libx264', '-preset', 'fast', '-crf', 19, '-maxrate', '13M', '-bufsize', '26M', '-pix_fmt', 'yuv420p', '-r', 60, '-c:a', 'aac', '-b:a', '256k', '-movflags', '+faststart', '-t', f'{T:.3f}', OUT); print(what, LG, 'length %.2f' % T, os.path.getsize(OUT) >> 20, 'MB')
