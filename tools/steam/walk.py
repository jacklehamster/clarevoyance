"""walk.py FOLDER - the story files of the film THE WAY (tools/steam/teaser.py way): the same stride through one place of the game after the other.
Each file is a place cut out of story.txt, with nobody who speaks and nothing to read; Clare runs north in the middle of the picture, seen by the same
camera in all of them, so that a cut changes the whole world and not her. SOL_CLEAN=1. Prints NAME CHAPTER for whoever films them."""
import sys, os, re
OUT = sys.argv[1]; os.makedirs(OUT, exist_ok=True); L = open('src/levels/solstice/story.txt').read().split('\n')
CAMERA = 'camera 9.6 .165 follow 1.1'
# name: (first line, where she starts x z, where she goes x z (0: as in the story), what is added)
G = 'glut -3.05 -11.4 38|waltz 3.05 -29.4 -38|coward -3.05 -47.4 38|spouse -3.05 -65.4 38|consort 3.05 -65.4 -38|iron -3.05 -84.4 38'.split('|')
WAYS = dict(road=('set road', 0, -6, 0, ()), lines=('place lines', 23, -30, (23, -43.4), ()), burnt=('place burnt', 0, -40, 0, ()), lava=('place crater', 8.0, -71.6, 0, ()), plain=('place wayplain', None, -60, 0, ()), wilds=('place wilds', None, -30, 0, ()), clouds=('place waypass', None, -40, 0, ()),
            zen=('place zengarden', None, -36, 0, ()), tarn=('place tarn', None, -44, 0, ()), seep=('place wayunder', 6, -58, (6, -83), ()), rime=('place stillwood', None, -60, 0, ()), maize=('place fields', 0, -34, 0, ()), bridge=('set bridge', 0, -50, 0, ('giants 1',)),
            feast=('place feastway', 0, -39.5, (0, -60), ()), works=('place emptyworks', None, -30, 0, ()), dolls=('place emptyworks', None, -139, 0, ()), kings=('place longgallery', 0, -55, 0, [w for i, g in enumerate(G) for w in (f'actor q{i} {g}', f'lift q{i} .36')]), edge=('place edge', 0, 5, (0, -8.2), ()))
KEEP = ('set', 'place', 'path', 'prop', 'build', 'trap', 'lamps', 'bloom', 'leap', 'stroll', 'dolls', 'queen', 'firewheel', 'snowfall', 'stone', 'dragon')
def cut(first):
    i = [k for k, l in enumerate(L) if l.startswith(first)][0]; out = [L[i]]; k = i + 1
    while not L[k].startswith('clare') and not L[k].startswith('sew '):
        if L[k].split(' ')[0].lstrip('!?') in KEEP and not L[k].startswith(('!', '?')): out.append(L[k])
        k += 1
    return i, out
def across(lines, z):
    for l in lines:
        w = l.split()
        if w and w[0] == 'path':
            x0, z0, x1, z1 = map(float, w[1:5])
            if min(z0, z1) <= z <= max(z0, z1) and z0 != z1: return x0 + (x1 - x0) * (z - z0) / (z1 - z0)
    return 0
for n, (first, x, z, to, more) in WAYS.items():
    i, body = cut(first)
    ch = max(int(re.match(r'chapter (\d+)', l).group(1)) for l in L[:i + 1] if l.startswith('chapter ')); go = f'explore {to[1]} {to[0]}' if to else next((l for l in L[i:] if l.startswith('explore -')), 'explore -60')
    body[0] = re.sub(r'\s+[A-Z][A-Z,\' ]+\|.*', '', body[0]) if body[0].startswith('place') else body[0]
    open(f'{OUT}/{n}.txt', 'w').write('\n'.join([f'chapter {ch} A | A'] + (['set plaza'] if first.startswith('place') else []) + body + ['sew 1 .01', 'music none', f'clare {across(body, z) if x is None else x:.2f} {z} 180', CAMERA, 'fade 0 0 0 0 .01', *more, 'allow move dash', go, 'wait 30']) + '\n'); print(n, ch)
