"""silent.py dolls|whale OUT.txt - a scene of story.txt with everything that one READS taken out (tools/steam/teaser.py dolls, whale).
The user, about the first short films: "montrer de l'histoire avec des actions c'est mieux... si c'est mystérieux et c'est du texte à lire, c'est meh"."""
import sys, re
what, out = sys.argv[1:3]; L = open('src/levels/solstice/story.txt').read().split('\n'); at = lambda s, k=0: next(i for i in range(k, len(L)) if L[i].startswith(s))
READ = ('say', 'line', 'think', 'bark', 'barkfall', 'barkdoll', 'hint', 'hint2', 'hintrisk', 'hintslip', 'goal', 'detail', 'unsay', 'tag'); b = lambda x: [l for l in x if l.split(' ')[0] not in READ]
if what == 'dolls':
    i = at('set bridge'); j = at('giants 1', i); k = at('giants 0', j); top = b(L[i:at('allow', i)])
    body = ['chapter 9 A | A'] + [('music none' if l.startswith('music') else l) for l in top if l != 'flake 1'] + ['sew 1 .01', 'fade 0 0 0 0 .01', 'camera 9.5 .15 follow 1.3', 'allow move', 'reach -9.6', 'camera 9.5 .12 follow 2.6'] + b(L[j:k])
    body = [l for l in body if l not in ('bars 0', 'wait .8')] + ['wait 20']
if what == 'whale':
    e = at('pose bench pet'); i = max(k for k in range(e) if L[k].startswith('place ')); top = [l for l in L[i:e] if l.split(' ')[0] in ('path', 'prop', 'build', 'lamps', 'snowfall', 'actor')]
    head = re.sub(r"\s+[A-Z][A-Z,' ]+\|.*", '', L[i]); body = ['chapter 4 A | A', 'set plaza', head] + top + ['clare -3.4 -91.4 180', 'sew 1 .01', 'bars 0'] + b(L[at('stance away', i):at('sew 0', e)])
    k = body.index('music none'); body = body[:k + 1] + '''wait 5.4
actor w1 whale 0 -320 0
size w1 17
fly w1 -46 -236 -12 -60 22 33 once 34 -236 -3
pose bench calm
turn 0
camera 7 .06 -3 -93.4 .75
sfx bell
music dream
wait 7
pose bench see
wait 5
camera 10.5 .05 -3 -93.8 2.0
wait 9
camera 11 .035 -3 -93.8 2.7
wait 60'''.split('\n')          # as in the game, but she does not keep us waiting as long
open(out, 'w').write('\n'.join(body) + '\n')
