"""rhymes.py FOLDER - the shots of the film RHYMES (tools/steam/teaser.py rhymes): a picture of the embroidered world, then the same idea in the white city
(linen on a rope, linen behind a round window), and little by little the town takes the whole film. The user asked for it: "on prend plein de shots du jeu,
mais le plus possible de white city, sans révélation". So nobody of the story is seen in the town before the very end, no shop shows the game, nothing is torn, and no word is said.
Each file is a place cut out of story.txt or world.txt, seen by a camera that glides (`glide`). SOL_CLEAN=1. Prints NAME CHAPTER."""
import sys, os, re
OUT = sys.argv[1]; os.makedirs(OUT, exist_ok=True); STORY, WORLD = (open(f'src/levels/solstice/{f}.txt').read().split('\n') for f in ('story', 'world'))
KEEP = ('path', 'prop', 'build', 'lamps', 'bloom', 'stroll', 'dolls', 'firewheel', 'snowfall', 'actor', 'size', 'fly', 'lift', 'pose', 'roam', 'room', 'noshadow', 'unseen')
OURS = ('desiris', 'clare', 'mochi', 'doctor', 'bag')          # nobody of the story in the town
def body(L, first):
    i = next(k for k, l in enumerate(L) if l == first or l.startswith(first + ' ')); out, hid = [], set(); k = i + 1
    while not L[k].startswith(('when', 'explore', 'say', 'line', 'camera')) and not re.match(r'(!\S+ |\?\S+ )+(when|say|line|camera)', L[k]):
        w = L[k].split()
        if w and w[0] in KEEP and not (len(w) > 1 and w[1] in OURS) and not (w[0] == 'actor' and w[2] == 'gown') and not w[0] == 'unseen': out.append(L[k])
        k += 1
    return out
# name: (where it is, camera "DIST PITCH X Z [UP] [HEIGHT]", glide, what is added)
TOWN = dict(
    laundry=('laundry', '4.2 .10 -1.9 -4.2 .2', '.16 0 0 -.10', ()), whalebones=('museum', '12 .03 .5 -5 3.9', '0 0 -.25 -.35', ()), sea=('beach', '12 .05 0 -6 1.9', '.22 0 0 -.2', ()),
    wheel=('pier', '24 .02 0 -60 9.0', '0 0 -.5 0', ()), stalls=('stalls', '9.5 .09 0 -12 1.0', '0 0 -.5 0', ()), toys=('toys', '4.6 .12 -1.4 -4.0 .3', '.16 0 0 -.1', ()),
    cafe=('cafe', '5.2 .12 -1.6 -3.2 .2', '.14 0 0 -.1', ()), bakery=('bakery', '4.6 .12 -1.2 -3.8 .2', '.15 0 0 -.1', ()), maneki=('ramen', '1.7 .07 1.42 -3.0 .22', '0 0 0 -.07', ()), ramen=('ramen', '5.0 .12 .6 -2.8 .3', '-.15 0 0 -.1', ()),
    claw=('arcade', '3.6 .06 1.95 -4.3 .45', '0 0 0 -.16', ()), arcade=('arcade', '6.0 .12 -1.4 -3.6 .3', '-.16 0 0 -.1', ()), cinema=('cinema', '5.6 .10 -1.6 -4.4 .6', '.14 0 0 -.12', ()),
    square=('square', '15.5 .055 0 -5 4.2', '0 0 -.2 -.2', ()), birds=('square', '7 .03 5.1 -3 .9', '0 0 0 0', ('wait 1.4', 'clare 5.1 -3 180', 'glide -.25 0 0 0')), park=('park', '11 .05 0 -9 1.6', '.3 0 0 0', ()),
    roof=('roof', '12 .10 0 -8 1.2', '.25 0 0 0', ()), pier=('pier', '11 .05 0 -14 1.9', '0 0 -.5 0', ()), corridor=('corridor', '8 .04 0 -8 .5', '0 0 -.5 0', ()), flat=('flat', '4.2 .14 4.9 -4.0 .1', '.12 0 0 -.1', ()), keys=('flat', '3.7 .12 -2.9 .2 .15', '.12 0 0 -.1', ()), last=('beach', '14 .04 5 -22 1.2', '.12 0 0 0 -24.5 1.0', ()),
    film=('party', '6.4 .08 -1.4 -4 .6', '0 0 -.12 -.1', ()), road=('outskirts', '12 .05 0 -12 1.6', '0 0 -.6 0', ()), lobby=('lobby', '8 .06 0 -5 1.0', '.2 0 0 -.1', ()), buffet=('buffet', '7 .10 0 -4 .5', '.2 0 0 -.1', ()))
CITY = dict(crossing=('12 .07 2 -14 1.4', '.0 0 -.3 0', ()), splash=('5.5 .07 2.0 -12 .6', '0 0 0 0', ()))
WHALE = ('actor w1 whale 0 -320 0', 'size w1 17', 'fly w1 -50 -120 30 -60 22 24 once 34 -130 6')
WOOL = dict(
    lines=(2, 'place lines', '9 .07 1 -19.5 1.5', '.3 0 0 0', ('clare 0 -19 180',)), tarn=(5, 'place tarn', '13 .07 0 -24 1.6', '.3 0 0 0', ()), market=(1, None, '11 .12 0 -6 1.0', '0 0 -.3 0', ()), hamlet=(2, 'place hamlet', '12 .10 0 6 1.3', '0 0 -.4 0', ('lamps 1',)),
    walkers=(4, 'place wayplain', '16 .03 0 -16 4.6', '.3 0 0 0', ('clare 0 -24 180', 'trap stride 34 -49 -34 -51 900 0', 'trap stride 60 -64 -34 -68 900 0')), fair=(10, 'place feastway', '11 .09 0 -60 1.1', '0 0 -.5 0', ('clare 0 -58 180',)), fire=(10, 'place feastway', '9 .03 0 8.2 .8', '0 0 0 -.3', ('firewheel 0 9.2 90', 'firewheel lit')), rime=(7, 'place stillwood', '8 .06 0 -24 1.2', '0 0 -.4 0', ('clare 0 -24 180',)),
    wilds=(4, 'place wilds', '10 .06 0 -24 1.8', '0 0 -.4 0', ()), cliff=(0, 'place edge', '14.5 .04 0 -5.6 3.0', '0 0 -.15 0', WHALE), maize=(9, 'place fields', '12 .10 0 -24 2.0', '0 0 -.4 0', ()))
def write(n, ch, lines): open(f'{OUT}/{n}.txt', 'w').write('\n'.join([f'chapter {ch} A | A'] + lines) + '\n'); print(n, ch)
def end(cam, glide, more, first=2): return ['bars 0', 'music none', 'sew 1 .01', 'fade 0 0 0 0 .01', 'camera ' + cam, f'wait {first}', 'glide ' + glide, *more, 'wait 40']
for n, (p, cam, gl, more) in TOWN.items(): write(n, 8, ['set plaza', f'place {p} {p}'] + [l for l in body(WORLD, f'place {p}') if n != 'maneki' or 'broth' not in l] + ['wear gown', 'clare 12 7 180', 'stance away'] + end(cam, gl, more))
people = [l for l in STORY[STORY.index('set city'):] if l.startswith(('actor', 'fly'))]; people = [re.sub(r' turn 3 (\d)', lambda m: f' turn 1 0', l) for l in people[1:25] if 'turn' in l or l.startswith('actor')]
ok = {l.split()[1] for l in STORY[STORY.index('set city'):] if l.startswith('fly') and l.endswith('turn 3 0')}
for n, (cam, gl, more) in CITY.items(): write(n, 8, ['set city', 'wear gown', 'clare -12 9 180', 'stance away'] + [l for l in people if l.split()[1] in ok] + end(cam, gl, more))
write('cat', 4, ['set orchard', 'actor mochi cat 0 -2 0', 'clare 3 -1 180', 'stance away'] + end('2.0 .07 0 -2 -.62', '0 0 0 -.07', ()))
write('bridge', 9, ['set bridge', 'clare 0 -30 180', 'stance away'] + end('11 .05 0 -34 1.9', '0 0 -.5 0', ()))
for n, (ch, first, cam, gl, more) in WOOL.items():
    L, f = (STORY, first) if first else (WORLD, 'place market'); w = f.split(); t = next(l for l in L if l.startswith(f + ' ')).split()[2]; x = 0
    write(n, ch, ['set plaza', f'{f} {t}'] + [l for l in body(L, f) if not l.startswith(('firewheel', 'prop bales'))] + ['clare 0 %s 180' % ('-5.2' if n == 'cliff' else '30')] + ([] if n == 'cliff' else ['stance away']) + end(cam, gl, more))
# She who made the music, at the end (the user: "j'aurais aimé voir Desiris dedans", then "on peut montrer both Desiris et Deborah"): one of them alone on her lake, from behind, as Clare was
# in the first picture, and the other at her piano; then the same face twice (the second one is daylight.py)
HER = ['set lake', 'clare 0 9 180', 'stance away']
write('ice', 7, HER + ['actor desiris desiris 0 1.5 0'] + end('12 .06 0 1.5 2.0', '.10 0 0 -.14 180', ()))
write('flake', 7, HER + ['actor desiris desiris 0 -2 0', 'bars 0', 'music none', 'sew 1 .01', 'fade 0 0 0 0 .01', 'camera 8 .05 0 -2 1', 'wait 2', 'arcana desiris  | ', 'wait 40'])
write('plays', 8, ['set plaza', 'place flat flat'] + body(WORLD, 'place flat') + ['wear gown', 'clare 12 7 180', 'stance away', 'actor desiris wheel -3.15 .75 90', 'pose desiris play'] + end('3.7 .23 -2.7 .6 0', '.08 0 0 -.12 -50 1.2', ()))
