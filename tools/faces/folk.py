"""folk.py - the people of the white city (chapter 8): everybody whom one can talk to there has a face.

Each is made of one of the bodies seen in the street (tools/bake: citya .. citye, busker, fiddle), so that the portrait has the
skin, the hair and the coat of whoever stands there, and of what is only theirs: age, glasses, a moustache, a flower. A face is called like
the actor who speaks (`say NAME`). faces.py enrols them; `python3 tools/faces/relief.py NAME` draws one again."""
import math, random
BODY = dict(
    a=dict(skin='#dcac8a', sk2='#c08a68', sk3='#84503c', hair=('#1e130c', '#46301e', '#6e5034', '#a88a68'), brow='#3a2818', lip='#b4746a', iris=('#22303a', '#4f7484', '#a8c8d0')),
    b=dict(skin='#b47c56', sk2='#96603f', sk3='#54281c', hair=('#0e0807', '#241613', '#46302a', '#8c6a5c'), brow='#24150f', lip='#a04a42', iris=('#1a0d08', '#4c2a18', '#94603a')),
    c=dict(skin='#ecc8ac', sk2='#d4a286', sk3='#96604c', hair=('#3a180a', '#7c4220', '#b0683a', '#e8b080'), brow='#6a3a1c', lip='#bc625a', iris=('#1e3420', '#4e7a4c', '#b0d098')),
    d=dict(skin='#e0ba9e', sk2='#c4967c', sk3='#8a5c50', hair=('#8c8880', '#c4c0b8', '#e6e3dc', '#ffffff'), brow='#c0bab0', lip='#ac7468', iris=('#26384c', '#56809c', '#b8d4e0')),
    e=dict(skin='#94623e', sk2='#784a2c', sk3='#40200f', hair=('#060404', '#17100e', '#2e221e', '#5c4a42'), brow='#130c09', lip='#84483c', iris=('#120906', '#38200f', '#7c5030')),
    f=dict(skin='#a4704a', sk2='#865636', sk3='#4c2818', hair=('#0a0605', '#1c1410', '#362822', '#6c564a'), brow='#1a100c', lip='#8e4c40', iris=('#160c08', '#42281a', '#865c3c')),
    h=dict(skin='#e6c6a8', sk2='#c8a284', sk3='#8a5c48', hair=('#565a68', '#9298a6', '#c6cad4', '#f6f8fc'), brow='#6e727e', lip='#a86c60', iris=('#173a30', '#3c8468', '#a8d8c0')),
    g=dict(skin='#eec8ac', sk2='#d6a488', sk3='#9a6450', hair=('#5a3c12', '#a87c34', '#d4ac5c', '#f8e0a4'), brow='#7c5a26', lip='#c06464', iris=('#1c3448', '#4c84a4', '#b4dcec')))
BODY['i'] = dict(BODY['a'], skin='#d8a880', sk2='#bc8862', sk3='#7c4c34')                      # the coat folded over (tools/bake: sensei, pupil)
BODY['j'] = dict(BODY['c'], skin='#e6c4a8', sk2='#caa084', sk3='#8e6250', hair=BODY['d']['hair'], brow='#b8b0a8', iris=BODY['d']['iris'])      # the old lady (granny)
BODY['l'] = dict(BODY['j'], skin='#dcae86', sk2='#be8a64', sk3='#7a4a34', hair=BODY['d']['hair'], brow='#8a837c', iris=BODY['b']['iris'], lip='#a85a50')                       # the lady of the museum
BODY['k'] = dict(BODY['a'], skin='#dcae88', hair=BODY['b']['hair'], brow='#1a1210', iris=BODY['b']['iris'])                                       # the same coat in indigo (chef)
MEN = 'adefhik'
import re, pathlib
# whose colours are not those of the sheet: src/solstice/people.h, read by the game too
PEOPLE = {n: [('#%06x' % int(v, 16)) if v != '0' else None for v in q.split(', ')] for n, q in re.findall(r'\{"(\w+)", (0x\w+, \w+, \w+, \w+)\}', (pathlib.Path(__file__).resolve().parents[2] / 'src/solstice/people.h').read_text())}
ASIAN = dict(fold=1, nose=.35); BLACK = dict(full=1, nose=1.0); MIXED = dict(full=.5, nose=.5)
# what is theirs in a face, besides colours: features; cut: another way to wear their hair than the body they share
TRAITS = dict(
    han=(ASIAN, None), sensei=(dict(ASIAN, mono=1), 'crop'), pupil=(dict(ASIAN, mono=1), 'fringe'), parent=(ASIAN, None), broth=(dict(ASIAN, mono=.6), 'crop'), waitress=(ASIAN, 'bang'), folds=(dict(ASIAN, mono=.5), None), steeps=(dict(ASIAN, mono=.4), 'bang'), lens=(ASIAN, 'swept'), token=(dict(ASIAN, mono=1), 'swept'), writes=(dict(ASIAN, mono=.3), 'bob'), eater=(dict(ASIAN, mono=.6), 'crop'), eater3=(dict(ASIAN, mono=1), None), icekid=(dict(ASIAN, mono=1), 'fringe'), draws=(ASIAN, 'bob'),
    guide=(dict(nose=.3), None), glacier=(dict(nose=.4), None), fruit=(dict(nose=.4), 'swept'), ducks=(dict(nose=.4), None), lovers=(dict(nose=.3), 'swept'), dino=(dict(nose=.2), 'bob'), cashier=(MIXED, None), flowers=(MIXED, None),
    child=(BLACK, None), champ=(BLACK, None), clerk=(BLACK, None), waiting2=(BLACK, 'curls'), slurp=(BLACK, 'close'), ballgame=(BLACK, 'curls'), mum=(BLACK, 'puff'), wants=(BLACK, 'puffs'), hosts=(BLACK, 'close'), early=(BLACK, None), torch=(BLACK, 'puff'), scissors=(BLACK, 'locs'), fiddler=(BLACK, None),
    phones=(dict(ASIAN, mono=.4), 'bob'), leash=(BLACK, 'close'), offduty=(BLACK, 'puff'), tourist=(dict(ASIAN, mono=.7), 'fringe'), crossword=(dict(nose=.4), None), sponge=({}, 'curls'),
    streams=(dict(ASIAN, mono=.3), 'curls'), lou=(MIXED, 'curls'), loug=(MIXED, 'curls'), tom=({}, 'fringe'),
    squint=(MIXED, 'curls'), popcorn=(MIXED, None), wheelman=(dict(nose=.3), None), boy=({}, 'fringe'), castle=({}, 'bob'))
def hues(n, B0):
    """the body they share, in their own colours"""
    p = PEOPLE.get(n)
    if not p: return dict(B0)
    s, h = p[0], p[1]; B0 = dict(B0, skin=mix(s, '#fff0e0', .06), sk2=mix(s, '#7a3a20', .24), sk3=mix(s, '#2c0e08', .58), lip=mix(mix(s, '#7a3a20', .20), '#b03c44', .42)); dark = sum(int(s[i:i + 2], 16) for i in (1, 3, 5)) < 480
    if h: B0.update(hair=(mix(h, '#000000', .45), h, mix(h, '#b0a098', .20), mix(h, '#d8ccc4', .46)), brow=mix(h, '#0a0808', .3))
    if TRAITS.get(n, ({},))[0].get('fold') or dark or n in ('squint', 'popcorn', 'cook', 'wheelman', 'owner'): B0['iris'] = ('#120a08', '#3a2216', '#7c5236')
    return B0
INSIDE = dict(a='#e8ecf0', b='#efe6cf', c='#f2f0ea', d='#d8d4c4', e='#e0ddd4', f='#e6e2da', g='#dcd4c0', h='#eef1f5', i='#e4e2da', j='#f0e8dc', l='#f4f0e6', k='#1c2848')      # the inside of a collar
# body; old 0..1; jaw, down, tip: the skull; what is theirs
WHO = dict(
    waiting=dict(b='a', old=.75, jaw=6, tip=5, glasses='square', tie=0, grey=.4), guest2=dict(b='a', jaw=0, down=4, tie=0, stubble=.5, tilt=-1), photographer=dict(b='a', old=.35, jaw=2, down=8, glasses='round', tache=1, tie=0, scarf='#b8863c'), porter=dict(b='a', old=.6, jaw=12, down=4, tip=8, tache=1.4, grey=.3),
    buyer3=dict(b='a', old=.3, jaw=-3, down=6, glasses='round', tie=0), eater=dict(b='a', old=.45, jaw=17, down=5, tip=12), lovers=dict(b='a', jaw=-2, down=2, tie=0, tilt=1),
    cashier=dict(b='b', badge=1, jaw=5, down=1, tip=5), guide=dict(b='b', jaw=0, down=3, glasses='square', scarf='#2f6a8a', badge=1), flowers=dict(b='b', jaw=8, tip=5, flower='#f0b8c8', old=.2), waits=dict(b='b', jaw=-2, down=5, old=.35, mouth=.9), eater2=dict(b='b', jaw=16, down=3, tip=10, old=.4, pearls=1), owner=dict(b='b', jaw=3, down=-1, scarf='#d0a628'),
    waitress=dict(b='c', jaw=-1, freckles=54), baker=dict(b='c', jaw=13, tip=8, old=.35, flour=1), neighbour=dict(b='c', jaw=5, down=2, old=.75, glasses='round', grey=.35), cook=dict(b='c', jaw=7, tip=5, old=.2, band='#c8453c'), mum=dict(b='c', jaw=2, down=1, loose=1, old=.15, apron=0),
    guest=dict(b='d', old=.8, jaw=4), sitter=dict(b='d', old=1, jaw=-4, down=5, beard=1), books=dict(b='d', old=.8, jaw=2, down=3, glasses='round', scarf='#7a2c34'), eater3=dict(b='d', old=1, jaw=9, tip=6), smoker=dict(b='d', old=.7, jaw=8, down=6, tip=6, beard=.6), ducks=dict(b='d', old=.85, jaw=0, glasses='square', beard=1.2), angler=dict(b='d', old=.95, jaw=5, down=3, beard=.9, scarf='#c8923a'), wheelman=dict(b='a', old=.45, jaw=6, tache=1.2, scarf='#a83a2c'),
    waiting2=dict(b='e', jaw=-4, down=0), clerk=dict(b='e', jaw=3, down=5, goatee=1), fruit=dict(b='e', jaw=9, down=4, tip=6, beard=.8, old=.3),
    child=dict(b='e', kid=1), boy=dict(b='e', kid=1, gap=1, jaw=4), ballgame=dict(b='e', kid=1, plaster=1), castle=dict(b='e', kid=1, freckles=26), icekid=dict(b='e', kid=1, gap=1, freckles=18, jaw=-3), glacier=dict(b='a', old=.25, jaw=5, tache=.8, scarf='#e88ca6'),
    fiddler=dict(b='f', old=.5, jaw=-2, down=8, goatee=1.3), guitarist=dict(b='g', jaw=-2, down=2, freckles=30),
    seller=dict(b='c', jaw=9, down=3, tip=7, old=.25, band='#3c86b4'), elder=dict(b='d', old=1, jaw=1, down=6, glasses='round', beard=.7), lady=dict(b='b', jaw=3, down=2, scarf='#e0b83c', pearls=1), hurried=dict(b='a', jaw=5, down=6, stubble=.8, tilt=2), man2=dict(b='a', jaw=8, down=3, old=.3, tache=.8, tie=0), lady2=dict(b='b', jaw=-1, down=0, glasses='square'), sleeper=dict(b='d', jaw=6, down=2, old=.6, grey=.2))
# the shops (shops.cpp)
WHO.update(
    crumb=dict(b='c', jaw=9, down=1, tip=5, old=.3, flour=1, band='#e8e2d2', apron=0), early=dict(b='d', old=1, jaw=3, down=8), lens=dict(b='a', old=.4, jaw=-1, down=7, glasses='square', tache=.6), squint=dict(b='e', jaw=-3, down=2, glasses='round'),
    whistle=dict(b='d', old=.9, jaw=12, down=1, tip=9, beard=1, glasses='round'), wants=dict(b='e', kid=1, freckles=30, jaw=5), sensei=dict(b='i', old=.6, jaw=4, down=3, tip=4, grey=.35, tache=.4), pupil=dict(b='i', kid=1, plaster=1), parent=dict(b='b', jaw=1, down=3, old=.1),
    sock=dict(b='a', old=.2, jaw=8, down=0, tip=8, tie=0, stubble=.6, tilt=2), folds=dict(b='c', jaw=11, down=0, tip=6, old=.55, grey=.2, apron=0), broth=dict(b='k', old=.35, jaw=10, down=2, tip=6, band='#f0eee8', stubble=.5), slurp=dict(b='e', jaw=6, down=1, tip=4), alone=dict(b='d', old=.8, jaw=-3, down=9, glasses='square'),
    scissors=dict(b='b', jaw=-3, down=4, scarf='#d8507a'), curls=dict(b='c', jaw=3, down=0, loose=1, old=.15), steeps=dict(b='c', jaw=-2, down=5, glasses='round', freckles=20), rose=dict(b='j', old=.95, jaw=4, down=1, pearls=1), writes=dict(b='b', jaw=2, down=6, glasses='round', old=.15),
    token=dict(b='a', old=.3, jaw=2, down=6, goatee=1, tie=0, scarf='#4a2c6a'), champ=dict(b='e', jaw=-5, down=3, band='#c84a30'), torch=dict(b='b', jaw=4, down=0, badge=1, flower='#e04a4a'))
# those who go by in the street
WHO.update(
    postie=dict(b='b', jaw=4, down=1, freckles=46, badge=1, scarf='#e0b83c'), phones=dict(b='e', jaw=-3, down=1, pads='#e8e4dc'), leash=dict(b='a', old=.3, jaw=5, down=5, tie=0, beard=1), offduty=dict(b='c', jaw=2, down=2, apron=0, flower='#f0d868'),
    crossword=dict(b='d', old=.85, jaw=3, down=4, glasses='round', beard=.4), sponge=dict(b='e', jaw=3, down=0, freckles=40, scarf='#4a7a9a'), tourist=dict(b='a', old=.15, jaw=0, down=3, tie=0, glasses='square'), brolly=dict(b='a', old=.65, jaw=-3, down=9, tache=1.1, grey=.5, glasses='round'))
# the museum, and the party on the seventh floor
WHO.update(
    han=dict(b='l', old=.35, jaw=5, down=0, tip=2, glasses='round', scarf='#3f7a6c', grey=.15), draws=dict(b='e', kid=1, glasses='round', jaw=-2), hosts=dict(b='a', old=.3, jaw=13, down=2, tip=8, beard=1, tie=0, scarf='#e0743c'), dino=dict(b='e', kid=1, freckles=34, jaw=5, band='#5a9a4c'),
    popcorn=dict(b='b', jaw=7, down=1, flower='#f0d048', loose=1), knows=dict(b='d', old=.9, jaw=2, down=5, glasses='square', beard=.5), quiet=dict(b='a', jaw=-4, down=6, tie=0, freckles=18, scarf='#5c7a9c'))
# a whole life in the white city (life.txt)
WHO.update(lou=dict(b='e', kid=1, jaw=-3, freckles=14), loug=dict(b='b', jaw=0, down=3, scarf='#4a6e9c', freckles=14), tom=dict(b='i', jaw=5, down=4, freckles=30))
# the one who plays on the television of the hifi shop, in his room (relay.cpp)
WHO.update(streams=dict(b='e', jaw=1, down=4, pads='#f0603c', stubble=.5))
# Dr. Mad as he wants to be seen (end of chapter 7, chapter 8): the same man, the same tie, the same gold and the same green eyes, but combed, trimmed, grave
WHO['doctor'] = dict(b='h', old=.55, jaw=-2, down=9, tip=-2, glasses='round', tache=.75)
ASK = dict(streams=['calm', 'smile', 'worried', 'surprised', 'sad'], lou=['calm', 'smile', 'worried', 'surprised'], loug=['calm', 'smile', 'sad'], doctor=['calm', 'worried', 'sad', 'smile', 'surprised'], cashier=['calm', 'smile', 'worried', 'sad', 'surprised'])      # the others: calm, smile
def enrol(g):
    """add them to the cast of faces.py, whose tools (g) they are drawn with"""
    globals().update({k: v for k, v in g.items() if not k.startswith('__')})
    twice = set(WHO) & set(CAST); assert not twice, f'two people have one name, and one face: {twice}'      # it happened: a passer-by took the face of Darius
    for n, w in WHO.items(): CAST[n] = (ASK.get(n, ['calm', 'smile']), lambda e, talk, w=w, n=n: REAL_(n, w, e, talk))
def REAL_(n, w, e, talk):
    REAL[0] = 1
    try: return somebody(n, w, e, talk)
    finally: REAL[0] = 0
def grey(pal, k): return tuple(mix(c, h, k) for c, h in zip(pal, ('#6a6864', '#a4a29c', '#cac8c2', '#f0efea')))
def coat(l, r_, c, d, w=0):
    """two halves of something with sleeves"""
    return cloth(f'M{208-w},494 C{160-w},512 {108-w},526 {82-w},566 C62,600 58,650 54,700 H300 C284,640 256,560 {208-w},494Z' if not l else l, c, d, f'M{82-w},566 C108,590 116,650 116,700 H54 C58,650 62,600 {82-w},566Z') + cloth(f'M{400+w},494 C{444+w},510 {494+w},526 {516+w},566 C536,600 540,650 544,700 H326 C346,640 366,560 {400+w},494Z' if not r_ else r_, mix(c, d, .15), d, 'M440,520 C486,536 530,580 544,700 H450Z')
def folds(c): return ''.join(line(q, mix(c, '#000000', .55), k, 'opacity=".30" ' + soft(9)) + line(q, '#ffffff', k * .4, f'opacity=".16" transform="translate({-k*.9:.0f},0)" ' + soft(5)) for q, k in (('M150,560 C176,600 178,650 170,700', 13), ('M470,556 C444,600 440,650 446,700', 13), ('M106,600 C120,640 118,670 116,700', 9)))
def lapels(c, d): return cloth('M208,494 C196,520 190,548 196,572 L226,570 L214,590 C240,630 268,664 292,700 H296 C288,630 258,556 208,494Z', mix(c, '#ffffff', .09), d) + cloth('M400,494 C414,520 420,548 412,572 L384,570 L394,590 C372,630 350,664 334,700 H330 C340,630 360,556 400,494Z', mix(c, '#ffffff', .03), d)
def shirt(c, d): return cloth('M226,462 C246,512 300,540 324,548 C348,530 366,506 380,466 L410,700 H208Z', c, d, 'M330,548 L374,474 L404,700 H336Z')
def collar(c, d): return cloth('M238,466 C216,470 206,486 204,500 C236,540 274,566 312,574 L322,548 C284,528 254,502 238,466Z', mix(c, '#ffffff', .35), d) + cloth('M370,470 C392,476 402,488 404,500 C384,540 360,562 334,574 L322,548 C346,530 362,504 370,470Z', c, d)
def badge(): return turn(-3, 452, 612, '<rect x="418" y="596" width="72" height="34" rx="4" fill="#f4f5f6" stroke="#9aa4ac" stroke-width="1.2"/><rect x="418" y="596" width="72" height="9" rx="3" fill="#24406c"/>' + line('M427,615 H468', '#5a646c', 2.4) + line('M427,622 H452', '#a4aeb6', 1.8))      # who can read a badge?
def muffler(c):
    d = mix(c, '#101018', .45); o = cloth('M214,462 C240,510 350,518 392,460 L408,488 C392,556 226,560 198,496Z', c, d, 'M320,500 C360,500 390,480 392,460 L408,488 C400,530 350,548 320,546Z') + cloth('M344,520 C372,524 384,536 388,552 L404,668 L344,680 L330,556Z', mix(c, d, .2), d)
    return o + ''.join(line(q, d, 5, 'opacity=".45" ' + soft(3)) for q in ('M216,482 C250,528 340,536 398,480', 'M212,500 C250,546 340,550 400,500', 'M352,560 L366,670')) + ''.join(line(f'M{346+i*8},{679-i*1.6} v16', c, 3) for i in range(8))
def clothes(n, w, r):
    b = w['b']; tie = w.get('tie', 1); o = ''
    if b == 'a':
        c, d = ('#3c4452', '#181c26') if not w['wear'] else (w['wear'], mix(w['wear'], '#0a0c14', .45))
        o = shirt('#e8ecf0', '#aab4c0') + (cloth('M306,556 L342,556 L336,584 L352,680 L326,700 L298,680 L312,584Z', '#7a2c38', '#3c1018') + cloth('M302,548 L346,548 L338,582 L310,582Z', '#8a3442', '#3c1018') if tie else fill('M268,512 C290,540 312,556 324,566 C340,552 356,530 366,504 L326,596Z', w['m']['sk2'])) + coat('', '', c, d, 10) + folds(c) + lapels(c, d)
        return (o + collar('#e8ecf0', '#aab4c0') if not w.get('scarf') else o + muffler(w['scarf']))
    if b == 'b': c, d = ('#a34e3a', '#6c2c20') if not w['wear'] else (w['wear'], mix(w['wear'], '#0a0c14', .45)); o = shirt('#efe6cf', '#c8b894') + collar('#efe6cf', '#c4b592') + coat('', '', c, d) + folds(c) + lapels(c, d)
    if b == 'c':
        o = shirt('#f2f0ea', '#c4c2ba') + coat('', '', '#eeece6', '#aeaca6') + folds('#c8c6c0') + line('M322,560 L318,700', '#aeaca6', 2.4) + ''.join(ell(324 - i, 600 + i * 40, 3.6, 3.6, '#c0beb6') for i in range(3)) + collar('#f2f0ea', '#b8b6ae')
        if w.get('apron', 1): o += cloth('M196,640 C260,628 380,628 420,640 L432,700 H186Z', '#26282e', '#101114') + line('M214,640 C206,590 214,530 236,490', '#26282e', 15) + line('M404,640 C414,590 408,530 392,490', '#1e2026', 15)
        else: o += coat('M200,490 C160,512 108,526 82,566 C62,600 58,650 54,700 H262 C250,640 236,560 200,490Z', 'M406,490 C444,510 494,526 516,566 C536,600 540,650 544,700 H366 C380,640 392,560 406,490Z', '#6e8a9c', '#3a4e5c')
    if b == 'd': c, d = ('#a08c68', '#62543a') if not w['wear'] else (w['wear'], mix(w['wear'], '#0a0c14', .45)); o = shirt('#d8d4c4', '#a09a86') + coat('', '', c, d, 6) + folds(c) + collar('#d8d4c4', '#a09a86') + lapels(c, d)
    if b == 'e':
        c, d = ('#527460', '#2a4034') if not w['wear'] else (w['wear'], mix(w['wear'], '#0a0c14', .52)); o = shirt('#e0ddd4', '#a8a498') + coat('', '', c, d) + folds(c) + cloth('M214,456 C180,470 172,500 184,524 C220,572 276,600 322,604 L324,566 C284,548 244,510 214,456Z', mix(c, '#ffffff', .10), d) + cloth('M384,456 C420,470 430,498 420,522 C396,566 360,594 322,604 L324,566 C352,548 372,510 384,456Z', c, d) + line('M286,586 C284,620 288,640 284,668', '#e4e1d8', 4) + line('M352,584 C356,618 350,640 354,660', '#e4e1d8', 4)
    if b in 'ik':      # folded over, the left side on the right one
        c, d, l = ('#f2f0e8', '#a8a498', '#dcd9ce') if b == 'i' else ('#33446e', '#161e38', '#e6e2d6'); o = coat('', '', c, d) + folds(mix(c, '#000000', .12)) + cloth('M392,470 C420,476 436,494 432,520 C392,590 330,650 268,700 H212 C290,630 350,560 392,470Z', l, mix(l, '#000000', .35)) + cloth('M230,464 C200,472 178,494 180,522 C226,590 300,650 372,700 H430 C340,630 270,560 230,464Z', l, mix(l, '#000000', .35))
    if b in 'jl': o = shirt('#f0e8dc', '#c0b4a4') + collar('#f0e8dc', '#b8ac9c') + coat('', '', '#9a7aa8', '#5c4468') + folds('#9a7aa8') + ''.join(ell(322 + (i - 4) * 17, 556 - abs(i - 4) ** 2 * 2.6, 8, 8, '#cfc6ba') + ell(320 + (i - 4) * 17, 553 - abs(i - 4) ** 2 * 2.6, 3, 3, '#ffffff') for i in range(9))
    if b == 'f': o = shirt('#e6e2da', '#b0aca2') + coat('', '', '#343842', '#15171d', 6) + folds('#343842') + collar('#e6e2da', '#b0aca2') + lapels('#343842', '#15171d')
    if b == 'h':
        c, d = '#262c3c', '#0e111a'; o = cloth('M240,480 C256,516 300,540 324,548 C346,532 362,512 370,482 L410,700 H208Z', '#eef1f5', '#aeb8c6', 'M330,548 L374,474 L404,700 H336Z') + cloth('M308,556 L340,556 L334,584 L348,680 L325,700 L302,680 L314,584Z', '#8a2438', '#4a1020') + cloth('M303,548 L345,548 L337,582 L311,582Z', '#9a3044', '#4a1020') + coat('', '', c, d, 8) + folds(c) + lapels(c, d) + cloth('M240,462 C222,466 208,482 204,502 C236,542 274,566 312,574 L322,548 C284,528 256,500 240,462Z', '#fafbfd', '#b4bcca') + cloth('M368,466 C388,470 402,484 405,502 C384,542 360,562 334,574 L322,548 C346,530 360,504 368,466Z', '#eef1f6', '#a8b2c2') + cloth('M432,600 L478,592 L474,612 L436,618Z', '#eef1f5', '#b0bac8')
    if b == 'g': o = shirt('#dcd4c0', '#aaa088') + coat('', '', '#92602e', '#4c2e12') + folds('#92602e') + lapels('#92602e', '#4c2e12') + line('M104,540 C190,560 330,630 420,700', '#3a2414', 20) + line('M104,536 C190,556 330,626 420,696', '#6a4426', 14)      # the strap of the guitar
    return o + (muffler(w['scarf']) if w.get('scarf') else '')
def age(m, k):
    """what the years write: at the corner of the eyes, from the nose to the mouth, on the brow"""
    s = m['sk3']; o = ''.join(line(q, s, v, f'opacity="{z*k:.2f}" ' + soft(3)) for q, v, z in (('M290,370 C276,380 270,394 272,408', 3.0, .62), ('M350,370 C360,380 362,392 358,404', 2.6, .55), ('M240,342 C252,352 272,354 288,346', 2.4, .50), ('M340,346 C352,352 366,350 374,342', 2.2, .45), ('M256,252 C290,244 340,244 372,254', 2.4, .34), ('M262,234 C296,226 336,226 366,236', 2.2, .28)))
    return o + ''.join(line(f'M{x},{y} l{q*13},{d}', s, 1.5, f'opacity="{.22*k:.2f}" ' + soft(1)) for q, x in ((-1, 230), (1, 382)) for y, d in ((314, -5), (322, 1), (330, 6)))
def glasses(kind, c='#2c2a2c'):
    o = ''
    for x, w, h in ((263, 37, 27), (356, 31, 27)):
        d = f'M{x-w},{322-h*.7} Q{x-w},{322-h} {x-w*.7},{322-h} H{x+w*.7} Q{x+w},{322-h} {x+w},{322-h*.7} L{x+w*.88},{322+h*.6} Q{x+w*.8},{322+h} {x+w*.5},{322+h} H{x-w*.5} Q{x-w*.8},{322+h} {x-w*.88},{322+h*.6}Z' if kind == 'square' else f'M{x-w},{322} a{w},{w*.92} 0 1,0 {w*2},0 a{w},{w*.92} 0 1,0 {-w*2},0Z'
        o += fill(d, '#dcecf4', 'opacity=".13"') + fill(f'M{x-w*.5},{322-h*.7} L{x-w*.1},{322-h*.7} L{x-w*.5},{322+h*.5} L{x-w*.78},{322+h*.2}Z', '#ffffff', 'opacity=".16"') + line(d, '#000000', 5, 'opacity=".16" transform="translate(1,5)" ' + soft(3)) + line(d, c if kind == 'square' else '#a08040', 4.6 if kind == 'square' else 3.0) + line(d, '#ffffff', 1, 'opacity=".35"')
    k = c if kind == 'square' else '#a08040'; return o + line('M300,318 Q312,309 325,318', k, 3.6) + line('M226,314 L206,308', k, 3.6)
def whiskers(m, pal, w, r):
    """moustache, goatee, beard: (what is drawn under the mouth, what falls over it)"""
    under = over = ''; T, B_, G = w.get('tache', 0) or (1 if w['b'] == 'd' else 0) or (.7 if w.get('goatee') else 0) or (.8 if w.get('beard') else 0), w.get('beard', 0), w.get('goatee', 0); x0 = m['mx'] - 4
    if w.get('stubble'): under += ''.join(ell(a, b, .9, .9, pal[0], 'opacity=".30"') for _ in range(420) for a, b in [(r.uniform(222, 386), r.uniform(372, 432))] if (a - 308) ** 2 / 6400 + (b - 392) ** 2 / 1500 < 1 and (a - 308) ** 2 / 6400 + (b - 372) ** 2 / 1500 > .30 and b > 372)
    if B_:
        jaw = [(214, 352), (222, 376), (238, 398), (268, 420), (300, 434), (326, 436), (348, 420), (370, 398), (384, 372), (389, 348)]
        for i in range(34):
            t = i / 33 * (len(jaw) - 1); a = int(min(t, len(jaw) - 2)); f = t - a; x = jaw[a][0] + (jaw[a + 1][0] - jaw[a][0]) * f; y = jaw[a][1] + (jaw[a + 1][1] - jaw[a][1]) * f; u = (x - 305) / 90; q = 1 - u * u; up = 12 + 17 * q; under += rib([(x - u * 8, y - up), (x - u * 2, y - up * .3), (x + u * 5, y + 8 * B_ * q), (x + u * 2 + r.uniform(-3, 3), y + (8 + 30 * q) * B_)], 17, pal, r, 'leaf')
    if G: under += ''.join(rib([(x0 + (i - 3) * 7, 416), (x0 + (i - 3) * 7.5, 424), (x0 + (i - 3) * 6, 436), (x0 + (i - 3) * 2.4, 438 + 18 * G)], 12, pal, r, 'leaf') for i in range(7))
    if T:
        for q in (-1, 1):
            for i in range(9): t = i / 8; over += rib([(x0 + q * 2, m['my'] - 19 + t * 5), (x0 + q * (10 + 5 * t), m['my'] - 21 + t * 7), (x0 + q * (20 + 7 * T), m['my'] - 15 + t * 7), (x0 + q * (25 + 11 * T) * (1 - .22 * t), m['my'] - 3 + t * 5 + 3 * T)], 7 + 3 * T, pal, r, 'leaf')
    return under, over
def cut_(A, C, n, w, pal, r, slack=7):
    """a fringe: close together, none quite as long as the next"""
    o = ''
    for q in range(2):
        for i in range(n):
            t = min(1, max(0, (i + .5 * q + r.uniform(-.25, .25)) / (n - 1))); p = [(a[0] + (c[0] - a[0]) * t, a[1] + (c[1] - a[1]) * t) for a, c in zip(A, C)]; p[-1] = (p[-1][0] + r.uniform(-4, 4), p[-1][1] + r.uniform(-slack, slack) - 5 * (1 - q)); o += rib(p, w * r.uniform(.9, 1.15), pal, r)
    return o
def locks(n, w, m, pal, r):
    """(what is behind the head, what is over it)"""
    b = w.get('cut') or dict(i='a', j='c', l='c', k='a').get(w['b'], w['b']); back = mixed = tuple(mix(c, '#000000', .28) for c in pal); o = h = ''; band = w.get('band')
    if b == 'a':
        h += fan([(238, 152), (190, 184), (188, 246), (204, 316)], [(262, 158), (222, 204), (214, 256), (217, 306)], 6, 24, pal, r) + fan([(388, 140), (412, 176), (412, 230), (398, 288)], [(372, 156), (394, 192), (397, 230), (395, 268)], 4, 20, pal, r)
        h += fan([(236, 178), (244, 86), (384, 84), (416, 212)], [(240, 200), (276, 158), (356, 158), (398, 226)], 12, 27, pal, r)
        return o, h
    if b == 'h':      # a parting on one side, every hair in its place, white at the temples
        t = tuple(mix(c, '#ffffff', .30) for c in pal)
        h += fan([(214, 196), (190, 226), (190, 272), (208, 312)], [(234, 196), (212, 226), (211, 262), (217, 300)], 6, 17, t, r) + fan([(394, 190), (410, 218), (409, 250), (398, 286)], [(382, 190), (397, 216), (398, 242), (394, 268)], 4, 14, t, r)
        h += fan([(350, 112), (392, 106), (418, 154), (404, 236)], [(350, 172), (374, 172), (391, 196), (396, 232)], 7, 20, pal, r) + fan([(352, 112), (280, 78), (196, 112), (194, 226)], [(350, 174), (306, 160), (246, 178), (218, 232)], 13, 21, pal, r)
        for q, k in (([(352, 124), (290, 100), (218, 134), (206, 214)], 9), ([(352, 138), (300, 122), (236, 148), (212, 212)], 8)): h += rib(q, k, pal, r)
        h += line('M351,110 C349,124 349,140 350,154', mix(pal[0], '#101018', .4), 2.6, 'opacity=".55" ' + soft(1))
        return o, h
    if b == 'b':
        o = fan([(214, 236), (166, 250), (150, 330), (176, 420)], [(226, 260), (196, 290), (186, 350), (214, 420)], 5, 40, back, r)
        for i in range(6): o += rib([(176 + i * 7, 392), (150 + i * 8, 450), (138 + i * 11, 530), (150 + i * 10, 640)], 30, back, r)      # tied, it falls behind her shoulder
        h += fan([(352, 124), (392, 118), (424, 180), (404, 300)], [(352, 146), (380, 152), (398, 200), (397, 276)], 5, 30, pal, r) + fan([(352, 122), (236, 84), (162, 180), (184, 316)], [(350, 150), (276, 156), (222, 212), (206, 300)], 12, 32, pal, r)
        for p, k in (([(350, 150), (300, 152), (242, 190), (214, 268)], 15), ([(352, 148), (290, 140), (224, 186), (200, 290)], 18), ([(354, 148), (376, 158), (394, 200), (400, 262)], 13)): h += rib(p, k, pal, r)
    if b == 'c':
        for i in range(13): a = i / 13 * 2 * math.pi; o += rib([(196, 150), (196 + 42 * math.cos(a), 150 + 40 * math.sin(a)), (196 + 58 * math.cos(a + .9), 150 + 54 * math.sin(a + .9)), (196 + 34 * math.cos(a + 1.9), 150 + 32 * math.sin(a + 1.9))], 28, pal, r, 'leaf')      # a bun
        h += fan([(300, 118), (392, 104), (426, 184), (402, 290)], [(300, 148), (356, 146), (396, 196), (398, 262)], 6, 30, pal, r) + fan([(300, 120), (222, 96), (170, 180), (190, 306)], [(300, 148), (252, 158), (218, 212), (208, 288)], 8, 30, pal, r)
        if w.get('loose'): h += rib([(300, 140), (236, 170), (208, 250), (216, 372)], 12, pal, r) + rib([(306, 140), (376, 160), (404, 240), (392, 360)], 11, pal, r)
    if b == 'd':
        h += fan([(214, 216), (186, 240), (184, 290), (204, 330)], [(232, 214), (212, 240), (210, 276), (216, 312)], 5, 22, pal, r) + fan([(396, 214), (408, 240), (406, 264), (396, 292)], [(388, 214), (398, 236), (399, 258), (394, 280)], 2, 16, pal, r)
        c, d = '#665a44', '#352d20'; h += cloth('M190,226 C160,176 190,112 270,96 C350,82 424,112 430,176 C432,200 424,214 414,222 C340,196 260,200 190,226Z', c, d, 'M340,100 C420,110 440,170 414,222 C390,212 370,150 340,100Z') + ''.join(line(q, d, 3, 'opacity=".5" ' + soft(3)) for q in ('M296,98 C250,130 220,180 212,216', 'M300,98 C312,130 320,170 320,202', 'M304,98 C356,120 390,160 404,214')) + ell(300, 97, 8, 5, c)
        h += cloth('M236,214 C286,188 380,186 420,214 C434,226 436,240 424,246 C370,216 290,218 240,240 C230,232 230,222 236,214Z', mix(c, '#000000', .12), d) + line('M236,214 C286,188 380,186 420,214', mix(c, '#ffffff', .3), 1.4, 'opacity=".6"')      # a flat cap
    if b == 'crop':      # cut short, close to the head
        h += fan([(212, 214), (190, 236), (190, 280), (207, 318)], [(230, 200), (212, 230), (211, 268), (217, 304)], 7, 13, pal, r) + fan([(396, 206), (409, 226), (409, 256), (399, 290)], [(384, 200), (397, 220), (398, 248), (394, 272)], 5, 12, pal, r)
        for k in range(3): h += fan([(206 + k * 8, 226 - k * 14), (208, 122 + k * 14), (398, 116 + k * 14), (404 - k * 6, 222 - k * 12)], [(214 + k * 8, 232 - k * 8), (240, 178 + k * 6), (368, 174 + k * 6), (398 - k * 4, 232 - k * 8)], 6, 17, pal, r)
        h += cut_([(222, 176), (216, 190), (212, 204), (214, 222)], [(388, 168), (392, 184), (395, 202), (394, 216)], 34, 11, pal, r, 5)
    if b == 'swept':      # to one side, over the brow
        h += fan([(214, 206), (188, 232), (187, 276), (206, 316)], [(236, 196), (212, 226), (211, 264), (217, 304)], 6, 18, pal, r) + fan([(390, 190), (412, 216), (411, 254), (399, 290)], [(380, 188), (397, 214), (398, 244), (394, 272)], 4, 15, pal, r)
        h += fan([(372, 116), (420, 132), (420, 186), (404, 232)], [(362, 150), (386, 160), (398, 192), (398, 226)], 5, 20, pal, r) + fan([(374, 118), (296, 70), (190, 112), (196, 236)], [(370, 176), (324, 178), (270, 204), (238, 254)], 15, 24, pal, r)
    if b == 'fringe':      # a boy's: straight, and always too long in front
        h += fan([(222, 190), (184, 220), (182, 276), (200, 330)], [(244, 180), (214, 220), (210, 262), (218, 312)], 6, 24, pal, r) + fan([(388, 180), (416, 210), (416, 260), (404, 308)], [(376, 180), (396, 216), (400, 250), (394, 290)], 4, 20, pal, r)
        h += fan([(318, 104), (216, 92), (188, 176), (206, 262)], [(330, 104), (384, 92), (416, 150), (404, 254)], 15, 28, pal, r) + cut_([(306, 122), (240, 130), (214, 196), (222, 272)], [(330, 122), (380, 132), (394, 188), (392, 262)], 24, 17, pal, r, 11)
    if b in ('bob', 'bang'):      # a straight fringe; and cut at the chin, or tied behind
        if b == 'bob': o = fan([(216, 220), (168, 260), (172, 360), (190, 446)], [(250, 220), (214, 280), (214, 370), (240, 448)], 6, 36, back, r) + fan([(384, 220), (424, 260), (422, 360), (404, 440)], [(368, 220), (398, 280), (396, 360), (376, 440)], 4, 30, back, r)
        else:
            for i in range(13): a = i / 13 * 2 * math.pi; o += rib([(200, 158), (200 + 38 * math.cos(a), 158 + 36 * math.sin(a)), (200 + 52 * math.cos(a + .9), 158 + 48 * math.sin(a + .9)), (200 + 30 * math.cos(a + 1.9), 158 + 28 * math.sin(a + 1.9))], 25, pal, r, 'leaf')
        low = 414 if b == 'bob' else 330
        h += fan([(300, 112), (204, 92), (166, 200), (192, low)], [(300, 132), (236, 136), (206, 216), (214, low - 6)], 8, 27, pal, r) + fan([(306, 112), (398, 92), (430, 196), (408, low - 8)], [(306, 132), (376, 136), (400, 210), (399, low - 22)], 5, 24, pal, r)
        h += cut_([(296, 118), (230, 126), (210, 200), (220, 282)], [(316, 118), (380, 126), (402, 196), (393, 272)], 30, 15, pal, r, 4)
    if b == 'locs':      # twisted, long, gathered behind
        def twist(p, k): q = bez(p, 26); return line(P(q, False), pal[0], k + 2.5) + line(P(q, False), pal[1], k) + ''.join(line(f'M{x-k*.42:.1f},{y+k*.20:.1f} L{x+k*.42:.1f},{y-k*.28:.1f}', pal[2] if i % 2 else pal[3], 1.6, 'opacity=".75"') for i, (x, y) in enumerate(q[1:-1]))
        for i in range(7): o += twist([(214 + i * 6, 236), (156 + i * 8, 300), (150 + i * 9, 440), (132 + i * 15 + r.uniform(-5, 5), 610 - i * 6)], 15)
        h += fan([(214, 206), (192, 232), (192, 270), (207, 310)], [(230, 198), (212, 226), (211, 262), (217, 300)], 5, 15, pal, r)
        h += fill('M216,226 C200,150 240,106 304,104 C368,106 404,150 396,222 C360,196 262,196 216,226Z', pal[0])
        for i in range(12): t = i / 11; h += twist([(222 + 172 * t, 232 - 20 * math.sin(t * 3.1)), (228 + 158 * t, 178 - 36 * math.sin(t * 3.1)), (226 + 90 * t, 142 - 26 * math.sin(t * 3.1)), (206 + 8 * t, 176 - 8 * t)], 14)
        o += ell(196, 178, 26, 30, pal[0]) + twist([(214, 160), (170, 150), (160, 210), (206, 206)], 15)
        h += twist([(398, 214), (412, 250), (410, 330), (402, 420)], 13)
    if b in ('curls', 'puff', 'puffs', 'close'):
        def cloud(cx, cy, a_, b_, k, keep=lambda x, y: True, front=False):
            q = [(cx + a_ * math.sqrt(r.random()) * math.cos(t), cy + b_ * math.sqrt(r.random()) * math.sin(t)) for _ in range(k) for t in [r.uniform(0, 6.3)]]; q = [p for p in q if keep(*p)]; z = ''.join(ell(x, y, 12, 11, pal[0]) for x, y in q)
            for x, y in q: t = r.uniform(0, 6.3); j = r.uniform(5, 10); z += line(f'M{x+j*math.cos(t):.1f},{y+j*math.sin(t):.1f} A{j:.1f},{j:.1f} 0 1,1 {x+j*math.cos(t+4.2):.1f},{y+j*math.sin(t+4.2):.1f}', r.choice(pal[1:3]), 2.1, 'opacity=".9"') + line(f'M{x+j*math.cos(3.6):.1f},{y+j*math.sin(3.6):.1f} A{j:.1f},{j:.1f} 0 0,1 {x+j*math.cos(5.2):.1f},{y+j*math.sin(5.2):.1f}', pal[3], 1.0, 'opacity=".55"')
            return z
        over = lambda x, y: y < 200 + 24 * abs((x - 304) / 100) ** 2 or (x < 217 and y < 300) or (x > 394 and y < 262)
        if b == 'curls': h += cloud(303, 200, 116, 112, 1300, over)
        elif b == 'close': h += cloud(303, 212, 103, 92, 900, over)
        else:      # drawn back smooth, and then it does as it likes
            for x, y, a_ in (((190, 150, 74),) if b == 'puff' else ((186, 158, 58), (412, 146, 54))): o += cloud(x, y, a_, a_ * .94, 420)
            h += fan([(230, 226), (206, 206), (190, 190), (190, 176)], [(398, 232), (384, 160), (290, 126), (216, 146)], 15, 20, pal, r) + fan([(208, 312), (196, 270), (196, 230), (204, 190)], [(222, 262), (216, 236), (212, 210), (214, 186)], 5, 16, pal, r) + fan([(400, 282), (408, 250), (404, 210), (384, 172)], [(394, 250), (398, 226), (388, 196), (370, 170)], 4, 14, pal, r)
            if b == 'puffs': h += ell(214, 178, 13, 13, '#e06a8a') + ell(210, 174, 5, 5, '#ffc0d0') + ell(390, 164, 12, 12, '#e06a8a') + ell(387, 160, 4, 4, '#ffc0d0')
    if b == 'e':
        spots = [(r.uniform(186, 418), r.uniform(92, 300)) for _ in range(900)]; pts = [(x, y) for x, y in spots if ((x - 302) / 112) ** 2 + ((y - 204) / 112) ** 2 < 1 and (y < 196 + 26 * abs((x - 302) / 100) ** 2 or x < 216 + 6 * (y < 290) or x > 392) and not (x < 216 and y > 296) and not (x > 392 and y > 262)]
        h += ''.join(ell(x, y, 13, 12, pal[0]) for x, y in pts)
        for x, y in sorted(pts, key=lambda p: r.random()): a = r.uniform(0, 6.3); k = r.uniform(6, 11); h += line(f'M{x+k*math.cos(a):.1f},{y+k*math.sin(a):.1f} A{k:.1f},{k:.1f} 0 1,1 {x+k*math.cos(a+4.2):.1f},{y+k*math.sin(a+4.2):.1f}', r.choice(pal[1:3]), 2.2, 'opacity=".9"') + line(f'M{x+k*math.cos(3.6):.1f},{y+k*math.sin(3.6):.1f} A{k:.1f},{k:.1f} 0 0,1 {x+k*math.cos(5.2):.1f},{y+k*math.sin(5.2):.1f}', pal[3], 1.1, 'opacity=".6"')
        h += line('M200,320 C166,190 220,86 304,84 C390,84 430,170 412,300', '#0c0d10', 17) + line('M200,320 C166,190 220,86 304,84 C390,84 430,170 412,300', '#2a2c32', 11) + line('M196,300 C172,190 224,92 304,89', '#8a8e98', 2, 'opacity=".7"') + ell(203, 336, 22, 38, '#16171a') + ell(199, 336, 18, 33, '#d8602c') + ell(195, 328, 8, 17, '#f49a68', 'opacity=".55" ' + soft(3)) + ell(408, 316, 8, 28, '#a84420')
    if b == 'f':
        h += fan([(214, 220), (188, 240), (186, 290), (204, 336)], [(232, 218), (212, 240), (210, 276), (216, 318)], 5, 22, pal, r) + fan([(396, 214), (410, 240), (408, 270), (398, 300)], [(388, 214), (398, 236), (399, 258), (394, 284)], 2, 16, pal, r)
        c, d = '#444a56', '#1c2028'; h += cloth('M212,206 C202,150 214,92 250,78 C284,96 336,94 366,76 C402,92 412,150 404,200 C350,184 262,188 212,206Z', c, d, 'M340,84 C400,90 414,150 404,200 L360,190Z') + cloth('M211,204 C208,190 208,180 209,170 C264,154 350,152 405,166 C407,178 406,190 404,200 C350,184 262,188 211,204Z', '#15171c', '#08090b') + cloth('M150,232 C170,196 240,180 310,180 C380,180 446,190 462,218 C440,236 400,214 316,214 C238,214 190,244 150,232Z', mix(c, '#ffffff', .06), d) + line('M156,226 C190,198 250,184 312,184 C376,184 430,194 456,214', mix(c, '#ffffff', .4), 1.6, 'opacity=".6"')
    if b == 'g':
        o = fan([(214, 220), (150, 260), (176, 420), (120, 600)], [(250, 220), (200, 300), (232, 440), (190, 640)], 7, 40, back, r) + fan([(390, 220), (436, 280), (404, 420), (460, 590)], [(370, 220), (410, 300), (380, 430), (410, 640)], 4, 36, back, r)
        h += fan([(250, 190), (190, 240), (184, 380), (150, 560)], [(268, 194), (222, 236), (222, 360), (206, 520)], 6, 24, pal, r) + fan([(380, 190), (412, 230), (414, 360), (440, 520)], [(368, 194), (396, 230), (398, 340), (408, 470)], 3, 20, pal, r)
        c, d = '#466a54', '#1e3428'; h += cloth('M192,226 C178,140 226,72 306,70 C388,72 432,136 420,216 C350,186 262,190 192,226Z', c, d, 'M340,76 C420,90 436,160 420,216 C392,206 372,140 340,76Z') + ''.join(line(f'M{206+i*17},{218-14*math.sin(i/12*3.1):.0f} C{212+i*15},{160-20*math.sin(i/12*3.1):.0f} {248+i*9},{104} {292+i*2.4:.0f},{74}', d, 2.6, 'opacity=".55"') for i in range(13)) + cloth('M186,240 C180,222 182,208 190,196 C260,164 350,160 424,188 C430,200 430,214 424,228 C350,200 262,204 186,240Z', mix(c, '#ffffff', .10), d) + ''.join(line(f'M{196+i*15.6:.0f},{197-30*math.sin(i/14*3.1)+4:.0f} l{-2+i*.4:.1f},30', d, 2.4, 'opacity=".5"') for i in range(15))
    if band: h += cloth('M190,250 C196,160 260,120 316,122 C376,126 410,170 412,236 L402,214 C388,172 356,152 314,152 C262,152 222,192 208,262Z', band, mix(band, '#200808', .5)) + ''.join(ell(x, y, 3, 3, '#ffffff', 'opacity=".85"') for x, y in ((206, 214), (222, 184), (246, 158), (276, 142), (310, 137), (344, 142), (374, 158), (394, 182)))
    return o, h
def somebody(n, w, e, talk):
    b, k, kid = w['b'], w.get('old', 0), w.get('kid', 0); r = random.Random(sum(map(ord, n))); B0 = hues(n, BODY[b]); trait, cut = TRAITS.get(n, ({}, None)); man = b in MEN and not kid; w = dict(w, cut=w.get('cut') or cut, wear=(PEOPLE.get(n) or [None] * 4)[2])
    m = dict(MAN if man else WOMAN, face=CHILD if kid else skull(w.get('jaw', 0) + (5 if man else 0), w.get('down', 0) + (5 if man else 0), w.get('tip', 0) + (4 if man else 0))); m.update(PLAIN); m.pop('man', 0)
    m.update(skin=B0['skin'], sk2=B0['sk2'], sk3=B0['sk3'], lip=B0['lip'], lipi=mix(B0['lip'], '#200808', .6), iris=B0['iris'], brow=B0['brow'], lash=mix(B0['sk3'], '#0a0606', .8), blush=mix(B0['skin'], '#d04838', .55), white=mix('#ece6e0', B0['skin'], .10), slant=w.get('slant', 3 - 4 * k), freckles=w.get('freckles', 0), under='M196,150 H404 V206 C350,196 270,206 226,262 L196,330Z', undero=.30)
    if man: m.update(ew=27, eh=14.5, ir=12, bw=9, bu=12, lipo=.45, mw=21, my=402)
    if b == 'h': m.update(bw=13)
    if kid: m.update(ew=33, eh=22, ir=17, nx=254, fx=361, ey=336, bu=15, bw=5, my=402, mx=316, mw=14, lipo=.6)
    elif not man: m.update(ew=29, eh=17, lipo=.86 - .2 * k, mw=19, my=399)
    m.update(trait)
    if trait.get('fold'): m.update(eh=m['eh'] * .90, freckles=w.get('freckles', 0) * 0)
    pal = grey(B0['hair'], w.get('grey', 0)); m['brow'] = mix(m['brow'], '#b0aca4', w.get('grey', 0)); m['eh'] *= 1 - .16 * k; e = dict(e, lid=e['lid'] + .10 * k, dark=max(e['dark'], .28 * k), mw=e['mw'] * w.get('mouth', 1)); w['m'] = m
    beard, tache = whiskers(m, pal, w, r) if not kid else ('', ''); m['marks'] = (age(m, k) if k else '') + beard; m['lip_over'] = tache
    if w.get('flour'): m['marks'] += ell(252, 372, 20, 9, '#ffffff', 'opacity=".55" ' + soft(5)) + ell(262, 366, 9, 4, '#ffffff', 'opacity=".5" ' + soft(3))
    if w.get('plaster'): m['marks'] += turn(-24, 246, 376, '<rect x="224" y="369" width="44" height="15" rx="7" fill="#f0c8a0"/><rect x="238" y="370" width="16" height="13" fill="#d8a880"/>')
    o, h1 = locks(n, w, m, pal, r); body = fill('M210,474 L404,474 L410,520 L322,590 L200,520Z' if b != 'h' else 'M236,480 L376,480 L392,520 L322,590 L216,520Z', mix(INSIDE[b], '#000000', .30)) + neck(m, 9 if man else -6 if kid else 0) + clothes(n, w, r); ear = ell(207, 336, 15, 26, m['sk2']) + ell(209, 336, 9, 18, m['sk3'], 'opacity=".45" ' + soft(3)) + ell(204, 334, 6, 15, m['skin'], 'opacity=".55" ' + soft(3))
    if kid: body = f'<g transform="translate(300,470) scale(.80) translate(-300,-466)">{body}</g>'
    ring = '<ellipse cx="203" cy="374" rx="8" ry="11" fill="none" stroke="#7a5a1e" stroke-width="3.4"/><ellipse cx="203" cy="374" rx="8" ry="11" fill="none" stroke="#e8c470" stroke-width="1.9"/>' if b == 'b' and not w.get('pearls') else ell(203, 368, 6, 6, '#d8ccc0') + ell(201, 366, 2.4, 2.4, '#ffffff') if w.get('pearls') else ''
    h = ear + head(m, e, talk) + ring + (glasses(w['glasses']) if w.get('glasses') else '') + h1
    if w.get('flower'): h += ''.join(turn(i * 72, 214, 262, ell(214, 246, 11, 15, mix(w['flower'], '#801830', .25)) + ell(214, 246, 9, 13, w['flower'])) for i in range(5)) + ell(214, 262, 7, 7, '#f0c040')
    if w.get('pads'):      # music, for herself alone
        c = w['pads']; h += line('M207,316 C178,200 216,96 312,93 C390,93 424,160 415,230', mix(c, '#000000', .45), 15) + line('M205,314 C177,200 215,93 311,90 C389,90 423,158 414,228', c, 9) + ell(206, 338, 25, 37, mix(c, '#000000', .62)) + ell(202, 337, 21, 33, c) + ell(199, 335, 12, 21, mix(c, '#000000', .22)) + ell(196, 326, 5, 9, '#ffffff', 'opacity=".5" ' + soft(3))
    return look_left(o + body + (badge() if w.get('badge') else '') + turn(3 + 2 * w.get('tilt', 0), 300, 430, h))
