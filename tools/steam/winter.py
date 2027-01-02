"""winter.py FOLDER - the shots of the film THIS WINTER (tools/steam/teaser.py winter). The line is the user's: "This Winter is one you may not survive".
Everybody reads the season: white woods where whatever moved was taken as it was. Then one sees whose name it is: DESIRIS WINTER. Prints NAME CHAPTER."""
import sys, os, subprocess
OUT = sys.argv[1]; os.makedirs(OUT, exist_ok=True); L = open('src/levels/solstice/story.txt').read().split('\n')
def write(n, ch, lines): open(f'{OUT}/{n}.txt', 'w').write('\n'.join([f'chapter {ch} A | A'] + lines) + '\n'); print(n, ch)
def shot(cam, glide, more=(), first=2): return ['bars 0', 'music none', 'sew 1 .01', 'fade 0 0 0 0 .01', 'camera ' + cam, f'wait {first}', 'glide ' + glide, *more, 'wait 40']
# the still wood: nobody, and nothing that moves
i = next(k for k, l in enumerate(L) if l.startswith('place stillwood')); j = L.index('music none', i); k = next(k for k in range(j, len(L)) if L[k].startswith('clare '))
wood = ['set plaza', 'place stillwood rime'] + [l for l in L[i + 1:j] if not l.startswith('catchat')] + L[j + 1:k]; gone = lambda x, z: [f'clare {x} {z} 180', 'stance away']      # the ground bends away from where she is
for n, at, cam, gl in (('birds', (.8, -36), '5.6 .03 .6 -36 1.5', '.10 0 -.05 -.10 20 1'), ('stag', (-1.5, -105), '6.0 .05 -2.4 -105 .75 1.1', '.12 0 0 -.10 14 1'), ('seat', (1.6, -163.6), '5.2 .10 1.6 -163.6 .5 .9', '-.10 0 -.10 0 -10 1')): write(n, 7, wood + gone(*at) + shot(cam, gl))
# and Clare, small, who walks through it; what hangs in the air; something that goes by, too fast to be seen
for n, at, to, cam, gl, more in (
    ('road', (0, 1.5), (0, -17), '9.5 .05 0 -4 1.9', '0 0 -.45 0', ()), ('under', (.2, -29), (1.6, -43), '7.0 .03 1.0 -35 1.7', '0 0 -.30 0', ()), ('face', (5.1, -52), (5.1, -66), '6.5 .05 5.1 -65 .9', '0 0 -.2 0', ('turn 2',)),
    ('stag2', (3.0, -98), (.4, -112), '8.0 .05 -1.0 -104 1.2', '0 0 -.25 0', ()), ('rush', (4.6, -75), None, '9.5 .06 5 -73 1.4', '0 0 -.3 0', ('wait .8', 'rush 6.6 -46 6.0 -132')), ('shore', (2.0, -158), (.6, -167), '8.5 .06 1.0 -161 1.3', '0 0 -.2 0', ())):
    a = at or (float(cam.split()[2]), float(cam.split()[3])); first = [l for l in more if l.startswith('turn')]; rest = [l for l in more if not l.startswith('turn')]
    write('w_' + n, 7, wood + [f'clare {a[0]} {a[1]} 180'] + ([] if at else ['stance away']) + first + shot(cam, gl, ([f'walk {to[0]} {to[1]}'] if to else []) + rest, 1.4))
# her lake
LAKE = ['set lake', 'clare 0 9 180', 'stance away', 'actor desiris desiris 0 -2 %d']
her = lambda yaw: LAKE[:-1] + [LAKE[-1] % yaw]
write('back', 7, her(180) + shot('11 .05 0 -2 2.2', '.10 0 0 -.14'))
write('front', 7, her(0) + shot('6.2 .03 0 -2 .55', '0 0 0 -.35'))
write('flake', 7, her(0) + ['bars 0', 'music none', 'sew 1 .01', 'fade 0 0 0 0 .01', 'camera 8 .05 0 -2 1', 'wait 2', 'arcana desiris  | ', 'wait 40'])
# the duel, as it is in the game
i = L.index('boss desiris -2.4 -1.9 36'); j = L.index('fight', i); READ = ('catsees', 'hint', 'hint2', 'hinthp', 'barkhp', 'bossbar', 'unsay')
duel = ['music none' if l.startswith('music') else l.replace('THE FIRST WINTER | LE PREMIER HIVER', ' | ') for l in L[i:j + 1] if l.split(' ')[0] not in READ]
write('duel', 7, ['set lake', 'clare 2.5 1.5 -135', 'sew 1 .01', 'fade 0 0 0 0 .01'] + duel + ['wait 40'])
# and the end of it: she is held, somebody comes, slowly (seen only from the moment she is held)
for n, x, z, bx, bz in (('slap1', 1.6, 0, -6, -4), ('slap2', -1.6, .6, 6, -3.4), ('slap3', 1.2, -1.5, -7, -1.5)):
    write(n, 7, ['set lake', f'clare {x} {z} {-90 if bx < x else 90}', 'sew 1 .01', 'fade 0 0 0 0 .01', f'boss desiris {bx} {bz} 36'] + [l.replace('arcanahp 31', 'arcanahp 36') for l in duel[1:]] + ['wait 40'])
