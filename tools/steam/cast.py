"""cast.py STORY CHAPTER [seconds before she falls: FROM TO] [seeds] - many robots play the same scene, and the best takes are named.
The user, about a first film where she stood still so as to lose: "faut donner l'impression que tu joues au jeu, assez bien, et reproduire le scénario voulu...
balance plein de robots". So they all do their best, with one life only (SOL_LIVES=1), each with other luck; whoever lost late, after many blows and leaps, is kept;
after that defeat the same robot plays perfectly (SOL_LEARN=1). Prints: score, robot, seed, when she falls, blows, leaps, bombs, slips; and when the second try is won."""
import sys, os, re, subprocess, tempfile
from concurrent.futures import ThreadPoolExecutor
st, ch = sys.argv[1:3]; A, B = (float(x) for x in (sys.argv[3:5] or (4.5, 9))); N = int(sys.argv[5]) if len(sys.argv) > 5 else 24; GAME = os.environ.get('GAME', 'build/solstice'); LIVES = os.environ.get('LIVES', '1')
def play(j):
    bot, seed = j
    with tempfile.TemporaryDirectory() as d:
        o = subprocess.run([GAME], env=dict(os.environ, SOL_MUTE='1', SOL_READ='1', SOL_STORY=st, SOL_CHAPTER=ch, SOL_BOT=str(bot), SOL_SEED=str(seed), SOL_LEARN='1', SOL_LIVES=LIVES, SOL_SHOTS=d, SOL_FROM='99999', SOL_EVERY='9999', SOL_TIME='45'), capture_output=True, text=True).stdout
    m = re.search(r'^NOTE defeat.* secs=(\d+) .*cuts=(\d+) refused=(\d+) leaps=(\d+) slips=(\d+) bombs=(\d+)', o, re.M); w = re.search(r'^NOTE won.* secs=(\d+) .*hurts=(\d+)', o, re.M)
    if not m: return None
    t, cuts, ref, leaps, slips, bombs = map(int, m.groups()); return (min(cuts, 9) + 2 * min(leaps, 4) + 2 * min(slips, 3) + 2 * min(bombs, 2) - 8 * max(0, A - t) - 3 * max(0, t - B) - (0 if w else 6), bot, seed, t, cuts, leaps, bombs, slips, w and w.groups())
with ThreadPoolExecutor(int(os.environ.get('JOBS', 3))) as p: got = [r for r in p.map(play, [(b, s) for s in range(1, N + 1) for b in (5, 3)]) if r]
print(len(got), 'takes where she falls'); [print(*r) for r in sorted(got, key=lambda r: -r[0])[:10]]
