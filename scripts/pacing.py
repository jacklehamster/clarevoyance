#!/usr/bin/env python3
"""The rhythm of Solstice: what happens to her, and for how long, from the first scene to the last. The user: "je cherche surtout à avoir un bon pacing…
des fois 2 boss arrivent immédiatement l'un après l'autre. C'est pas toujours un problème, mais faut un bon pacing."

    make pacing                 the whole game; --out FILE.png: the same, drawn        scripts/pacing.py 5 6 7   these chapters only

Two robots play each chapter (one that reads, one that hammers); a duel counts for LONGEST at most, a robot may stay for ever in one. A robot walks straight and reads nothing, so its time is put back to that of a
person: WALK for the walking, the length of the text for what is said, AGAIN as it is. Then, for each great fight: how long it lasts, and what lies between
the one before and it (calm walking, dangers, soldiers, talk). The White City is much longer for whoever visits it: the robots go straight through.
"""
import os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); GAME = os.path.join(ROOT, 'build', 'solstice'); JOBS = int(os.environ.get('JOBS', 5))
BOTS, WALK, LETTERS, LINE, LONGEST = (1, 5), 1.35, 17.0, .5, 180       # letters read in a second; seconds lost at each line
def play(job):
    chapter, bot = job
    with tempfile.TemporaryDirectory() as shots:
        env = dict(os.environ, SOL_PACE='1', SOL_FR='1', SOL_MUTE='1', SOL_ONE='1', SOL_CHAPTER=str(chapter), SOL_BOT=str(bot), SOL_SHOTS=shots, SOL_EVERY='99999', SOL_TIME='700')
        out = subprocess.run([GAME], cwd=ROOT, env=env, capture_output=True, text=True).stdout
    rows = []
    for m in re.finditer(r'^PACE (\d+) (\S+) (\S+) (\S+) (\d+) (\d+) (.*)$', out, re.M):
        if int(m[1]) != chapter: break
        d, kind = float(m[4]), m[7]
        if kind in ('walk', 'danger'): d *= WALK
        if kind == 'talk': d = max(d, int(m[5]) / LETTERS + int(m[6]) * LINE)
        rows.append([m[2], kind, d])
    return job, rows, 'finished=1' in out
def simple(rows):
    """a fight and its defeats are one thing; what lasts no time goes to its neighbour"""
    out = []
    for place, kind, d in rows:
        if kind == 'off': continue
        if kind == 'again': kind = next((k for _, k, _ in reversed(out) if k.startswith('boss') or k in ('fight', 'danger')), 'danger')
        if out and out[-1][1] == kind and out[-1][0] == place: out[-1][2] += d
        elif kind.startswith('boss'):
            i = next((i for i in range(len(out) - 1, -1, -1) if out[i][1] == kind and sum(o[2] for o in out[i + 1:] if o[1] in ('walk', 'danger', 'fight')) < 5), None)
            if i is None: out.append([place, kind, d])
            else: out[i][2] += d + sum(o[2] for o in out[i + 1:]); del out[i + 1:]          # his words in the middle belong to the duel
        else: out.append([place, kind, d])
    return [[p, k, min(d, LONGEST) if k.startswith('boss') else d] for p, k, d in out]
COLOUR = dict(walk=(96, 170, 120), danger=(226, 150, 60), fight=(200, 90, 90), talk=(110, 140, 200), scene=(80, 90, 130), boss=(232, 40, 60))
NAME = dict(walk='marche calme', danger='dangers', fight='soldats', talk='dialogue', scene='scène', boss='BOSS')
def picture(tour, path):
    from PIL import Image, ImageDraw, ImageFont
    font = lambda n: ImageFont.truetype('/System/Library/Fonts/Supplemental/Arial.ttf', n); rows = sorted({t[0] for t in tour}); wide = max(sum(t[3] for t in tour if t[0] == c) for c in rows); W, H, L = 1600, 62, 60; k = (W - L - 20) / wide
    im = Image.new('RGB', (W, H * len(rows) + 70), (18, 20, 34)); g = ImageDraw.Draw(im); x = L
    for n, c in COLOUR.items(): g.rectangle((x, 18, x + 22, 40), fill=c); g.text((x + 30, 19), NAME[n], font=font(18), fill=(230, 230, 240)); x += 60 + 11 * len(NAME[n])
    for i, c in enumerate(rows):
        x, y = L, 60 + i * H; g.text((16, y + 20), str(c), font=font(22), fill=(230, 230, 240)); free = -1
        for _, _, kind, d in (t for t in tour if t[0] == c):
            s = kind.split()[0]; g.rectangle((x, y + (18 if s != 'boss' else 14), x + max(1, d * k - 1), y + 48), fill=COLOUR[s])
            if s == 'boss': g.text((max(x, free), y - 4), kind[5:].split(',')[0], font=font(14), fill=(255, 190, 190)); free = max(x, free) + 9.6 * len(kind[5:].split(',')[0]) + 8
            x += d * k
    im.save(path)
def main():
    a = sys.argv[1:]; chapters = [int(x) for x in a if x.isdigit()] or list(range(14)); got = {}
    with ThreadPoolExecutor(JOBS) as pool:
        for (c, b), rows, ok in pool.map(play, [(c, b) for c in chapters for b in BOTS]):
            got[c, b] = simple(rows)
            if not ok: print(f'chapter {c}, robot {b}: NOT FINISHED')
    for b in BOTS:
        print(f"\n=== robot {b} ({'reads' if b == 1 else 'hammers'})"); since = dict.fromkeys(('walk', 'danger', 'fight', 'talk', 'scene'), 0.); total = 0; tour = []
        for c in chapters:
            R = got[c, b]; s = {}
            for p, k, d in R: s[k.split()[0]] = s.get(k.split()[0], 0) + d; tour.append((c, p, k, d))
            print(f'chapter {c:2}: {sum(s.values()) / 60:4.1f} min   ' + '  '.join(f'{k} {s.get(k, 0):4.0f}' for k in ('walk', 'danger', 'fight', 'talk', 'scene', 'boss')))
        if '--out' in a and b == BOTS[0]: picture(tour, a[a.index('--out') + 1])
        for c, p, k, d in tour:
            total += d
            if k.startswith('boss'):
                roam = since['walk'] + since['danger'] + since['fight']; print(f"  ch {c:2} {k[5:]:22} lasts {d:4.0f} s   before it: {roam:4.0f} s on the way (calm {since['walk']:3.0f}, dangers {since['danger']:3.0f}, soldiers {since['fight']:3.0f}), {since['talk'] + since['scene']:3.0f} s of talk" + ('   <-- CLOSE' if roam < 60 else '')); since = dict.fromkeys(since, 0.)
            else: since[k] += d
        print(f'  whole game: {total / 60:.0f} min')
        if '--places' in a:
            for c in chapters:
                q = {}
                for p, k, d in got[c, b]: q.setdefault(p, {}); q[p][k.split()[0]] = q[p].get(k.split()[0], 0) + d
                for p, s in q.items(): print(f'  ch {c:2} {p:12} {sum(s.values()):4.0f} s  ' + '  '.join(f'{k} {v:.0f}' for k, v in s.items()))
main()
