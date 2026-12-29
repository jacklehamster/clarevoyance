#!/usr/bin/env python3
"""How hard is each fight of Solstice? The real game plays it, without a window, for several kinds of players.

    make balance                     every fight, nothing taken (the way the author of the game plays)
    scripts/balance.py --gifts       the great duels only: nothing taken / what makes her stronger / what helps her
    scripts/balance.py --walk 12 longgallery   the fights that begin while she walks through a place
    scripts/balance.py 7 12          these chapters only          --seeds 8    more tries

Players: reads (perfect), slow (decides three times a second), hasty (hammers, and leaps at the last moment), mash (only hammers).
A cell: defeats before the fight is won, on average, and the lives lost in the winning try; "*": some tries, "-": every try not won within LIMIT seconds.
Fights off the last place of a chapter have the name of that place.
"""
import os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); GAME = os.path.join(ROOT, 'build', 'solstice'); LIMIT = 240; JOBS = int(os.environ.get('JOBS', 5))
PLAYERS = {'reads': 1, 'slow': 3, 'hasty': 5, 'mash': 2}
# one thing from each room: how many of them she can hold when a chapter begins (enum Gift in sim.h gives the numbers)
HELD = [0, 0, 1, 2, 2, 3, 4, 5, 5, 6, 7, 8, 9, 9]; STRONG = [4, 14, 3, 7, 0, 6, 2, 15, 8]; KIND = [8, 9, 13, 12, 11, 10, 5, 1, 14]
def bits(order, chapter): return sum(1 << g for g in order[:HELD[chapter]])
def play(job):
    chapter, n, who, seed, gifts = job
    with tempfile.TemporaryDirectory() as shots:
        env = dict(os.environ, SOL_MUTE='1', SOL_CHAPTER=str(chapter), SOL_MARK=f'{chapter} fight {n} 0 0 0 0 0', SOL_BOT=str(PLAYERS[who]), SOL_SEED=str(seed), SOL_NEXT='1', SOL_SHOTS=shots, SOL_EVERY='9999', SOL_TIME=str(LIMIT))
        if gifts: env['SOL_VARS'] = f'gifts={gifts};'
        out = subprocess.run([GAME], cwd=ROOT, env=env, capture_output=True, text=True).stdout
    won = re.search(r"^NOTE won ch=\d+ at=(\S+?):.* who='([^']*)' secs=(\d+) deaths=(\d+) hurts=(\d+)", out, re.M); lost = len(re.findall(r'^NOTE defeat', out, re.M))
    place = re.search(r"^NOTE \w+ ch=\d+ at=(\S+?):.* who='([^']*)'", out, re.M)
    return job, (won and (int(won[4]), int(won[5]), int(won[3]))), lost, place and (place[2] or place[1])
def marks(chapter):
    text = open(os.path.join(ROOT, 'src/levels/solstice/story.txt')).read(); part = re.split(r'^chapter (\d+)', text, flags=re.M); body = dict(zip(part[1::2], part[2::2])).get(str(chapter), '')
    found, n, deep = [], 0, False        # a fight that begins while she walks (inside a rule) cannot be begun from its mark: see --walk
    for l in body.split('\n'):
        if re.match(r'(\S+ )?when\b', l): deep = True
        elif l.strip() == 'end': deep = False
        elif re.match(r'fight\b', l): n += 1; found += [] if deep else [n]
    return found
def walk(chapter, place, seconds=260):
    """the fights that begin while she walks: the bot goes through the whole place, from the beginning of the chapter"""
    def go(j):
        with tempfile.TemporaryDirectory() as shots:
            env = dict(os.environ, SOL_MUTE='1', SOL_CHAPTER=str(chapter), SOL_BOT=str(PLAYERS[j[0]]), SOL_SEED=str(j[1]), SOL_SHOTS=shots, SOL_EVERY='1000', SOL_FROM='99999', SOL_TIME=str(seconds)); out = subprocess.run([GAME], cwd=ROOT, env=env, capture_output=True, text=True).stdout
        return [m.groups() for m in re.finditer(rf'^NOTE won ch=\d+ at={place}:.* secs=(\d+) deaths=(\d+) hurts=(\d+)', out, re.M)]
    jobs = [(p, s) for p in PLAYERS for s in (1, 2, 3)]; print(f'{place}: seconds/defeats/lives lost, fight after fight, until {seconds} seconds have gone by')
    with ThreadPoolExecutor(JOBS) as pool:
        for (p, s), won in zip(jobs, pool.map(go, jobs)): print(f'{p:6}{s}  ' + '  '.join('/'.join(x) for x in won))
def cell(rs):
    won = [w for w, _ in rs if w]
    if not won: return '   -      '
    d = sum(w[0] if w else lost for w, lost in rs) / len(rs); return f"{d:4.1f} {sum(w[1] for w in won) / len(won):4.1f}{'*' if len(won) < len(rs) else ' '}"
def main():
    a = sys.argv[1:]
    if '--walk' in a: return walk(int(a[a.index('--walk') + 1]), a[a.index('--walk') + 2])
    seeds = int(a[a.index('--seeds') + 1]) if '--seeds' in a else 3; gifts = '--gifts' in a
    if '--seeds' in a: i = a.index('--seeds'); del a[i:i + 2]
    chapters = [int(x) for x in a if x.isdigit()] or range(14); fights = [(c, n) for c in chapters for n in marks(c)]
    loads = {'none': lambda c: 0, 'strong': lambda c: bits(STRONG, c), 'kind': lambda c: bits(KIND, c)} if gifts else {'none': lambda c: 0}; who = ['slow', 'hasty', 'mash'] if gifts else list(PLAYERS)
    jobs = [(c, n, p, s, l(c)) for c, n in fights for p in who for s in range(1, seeds + 1) for l in loads.values()]; got, name = {}, {}
    with ThreadPoolExecutor(JOBS) as pool:
        for (c, n, p, s, g), won, lost, where in pool.map(play, dict.fromkeys(jobs)): got.setdefault((c, n, p, g), []).append((won, lost)); name[c, n] = where or name.get((c, n), '?')
    print(f"{'':34}" + ''.join(f'{p + (" " + l if gifts else ""):>13}' for p in who for l in loads) + '     (defeats, lives lost when won)')
    for c, n in fights:
        if gifts and not name[c, n].isupper(): continue
        print(f'{c:2} fight {n:<2} {name[c, n][:22]:22}' + ''.join(f'{cell(got[c, n, p, l(c)]):>13}' for p in who for l in loads.values()))
main()
