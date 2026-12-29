"""kings.py - those who wore the crown before Donovan (the long gallery, chapter 12): seven portraits, in silk like everybody of the embroidered world.

A king who ate, a queen who danced, a king who was afraid, two who quarrelled, one who was seven years old, a queen who never lost. The bodies are in tools/bake (`crowned`): the same skin, hair and coat.
faces.py enrols them; `python3 tools/faces/relief.py glut` draws one again."""
import math, random
import folk
# what is theirs: skin (3), hair (4), coat (2), what is behind them (sign, ground, thread)
P7 = dict(
    glut=dict(skin=('#fad6c0', '#e0a690', '#a05e52'), hair=('#7a5418', '#c4943c', '#ecc870', '#fff0b8'), coat=('#6a3480', '#30143e'), ground='#2a0f36', jaw=33, down=2, tip=22, iris=('#1c3448', '#5a94b8', '#c4e4f4'), old=.2, cut='h', tache=2.1, blush='#e8604c'),
    waltz=dict(skin=('#f2d2ba', '#d4a48c', '#94605a'), hair=('#120a0a', '#2e1a16', '#54342a', '#9a7058'), coat=('#2460a0', '#0e2c56'), ground='#0c2444', jaw=-6, down=5, tip=-3, iris=('#142a4c', '#3c7cc0', '#b0dcf8'), old=0, cut='b', woman=1),
    coward=dict(skin=('#f2dccc', '#d2b09c', '#8e6a60'), hair=('#605c50', '#9a9484', '#c8c2b0', '#f4f0e2'), coat=('#b8902e', '#5e4616'), ground='#332608', jaw=-8, down=15, tip=-5, iris=('#28342c', '#6c8a70', '#c8dcc4'), old=.6, cut='h', tache=.5),
    spouse=dict(skin=('#e2a680', '#bc7a56', '#783c26'), hair=('#5a1c08', '#a8481c', '#d8743a', '#f8b880'), coat=('#5c4426', '#2a1c0e'), ground='#0c2c1e', jaw=13, down=8, tip=10, iris=('#142c14', '#4c8838', '#b8e090'), old=.3, cut='a', beard=1.5, tache=1.3, blush='#d8503c'),
    consort=dict(skin=('#f0c8aa', '#d49c7c', '#925440'), hair=('#381404', '#7c3a16', '#b4642e', '#eca868'), coat=('#c05628', '#64220c'), ground='#3a1408', jaw=9, down=1, tip=8, iris=('#2c1604', '#85501c', '#e0ac60'), old=.25, cut='c', woman=1, freckles=26),
    pip=dict(skin=('#c08a62', '#985e3e', '#5a2c1c'), hair=('#0e0806', '#2c1a10', '#54361f', '#94704c'), coat=('#5a8ed0', '#26467c'), ground='#101e3c', iris=('#1c1008', '#5c3818', '#c09058'), old=0, cut='curls', kid=1, full=.5, nose=.4),
    iron=dict(skin=('#83553a', '#623a28', '#32170f'), hair=('#605c66', '#a09ca6', '#d0ccd4', '#ffffff'), coat=('#7c1622', '#3a0810'), ground='#1c222e', jaw=3, down=7, tip=1, iris=('#1c0c06', '#6a3c1c', '#d09858'), old=.35, full=1, nose=.8, cut='locs', woman=1, steel=1),
    lampman=dict(skin=('#f0c4a4', '#cc9474', '#84503e'), hair=('#8c8478', '#cac2b4', '#eee8dc', '#ffffff'), coat=('#474264', '#211d38'), ground='#241c3c', jaw=4, down=9, tip=6, iris=('#26343c', '#5c8494', '#c0dce4'), old=1.9, cut='crop', beard=.75, tache=2.2, blush='#dc6450'))      # no king: the Lanternman, the day his lantern went out
ASK = dict(glut=['calm', 'smile', 'sad', 'angry'], waltz=['calm', 'smile', 'sad', 'cold'], coward=['worried', 'surprised', 'calm', 'sad'], spouse=['angry', 'calm', 'sad'], consort=['angry', 'calm', 'smile'], pip=['calm', 'sad', 'smile'], iron=['cold', 'calm', 'angry', 'sad'], lampman=['calm', 'smile', 'worried', 'sad', 'tears', 'surprised'])
def enrol(g):
    globals().update({k: v for k, v in g.items() if not k.startswith('__')}); assert not set(P7) & set(CAST)
    for n in P7: CAST[n] = (ASK[n], lambda e, talk, n=n: sovereign(n, e, talk)); HEAD[n] = dict(pip=-40, coward=-26, iron=-44, waltz=-44, lampman=-14).get(n, -34)
def sign(n):
    """what is couched in gold behind each of them: what they are remembered for"""
    def f(i):
        o = i % 2
        if n == 'glut': return line('M300,150 V118 M291,104 V116 C291,122 309,122 309,116 V104 M300,104 V118', '#e2b04e', 2.2) if o else ell(300, 128, 12, 6, '#c8a0d8') + ell(300, 128, 7, 3.4, '#7a4a90')
        if n == 'waltz': return line('M296,146 V112 L312,107 V140', '#e2b04e', 2.2) + ell(292, 146, 5, 3.8, '#e2b04e') + ell(308, 140, 5, 3.8, '#e2b04e') if o else ell(300, 126, 3.4, 3.4, '#a8d4f0')
        if n == 'coward': return line('M289,126 C294,117 306,117 311,126 C306,135 294,135 289,126Z', '#e2b04e', 2) + ell(300, 126, 4, 4, '#e2b04e') if o else line('M300,108 V146', '#8a7030', 2)
        if n in ('spouse', 'consort'): return line('M300,144 C284,132 286,114 300,122 C314,114 316,132 300,144Z M300,120 L295,129 L304,134 L299,143', '#e2b04e', 2) if o else line('M294,112 L306,140 M306,112 L294,140', '#d0583a', 2.4)
        if n == 'lampman': return line('M300,146 V108 M292,116 L300,106 L308,116', '#ffb84a', 2)      # as on his lantern
        if n == 'pip': return turn(12 * (i % 3 - 1), 300, 126, '<rect x="291" y="117" width="18" height="18" fill="none" stroke="#e2b04e" stroke-width="2"/>') if o else ell(300, 126, 6, 6, '#d85a50')
        return line('M300,150 V106 M292,138 H308', '#dfe6f0', 2.4) if o else gem(300, 126, 3, 3, '#b03040')
    return f
def crown(n, c):
    """each has another one: none of them fitted"""
    gold, dark = '#f0bc48', '#a8661c'
    if n == 'pip': d = 'M176,226 L158,122 L214,162 L246,86 L304,154 L356,82 L386,160 L444,118 L426,220 C360,246 240,250 176,226Z'; q = [(238, 216, '#3a8fe0'), (306, 220, '#e02a3a'), (374, 212, '#3a8fe0')]; tips = []
    elif n == 'waltz': d = 'M212,196 C222,164 246,150 262,148 L272,112 L288,136 L306,70 L324,134 L342,110 L350,148 C372,152 390,166 398,190 C350,170 262,172 212,196Z'; q = [(306, 146, '#7fd0ff'), (260, 166, '#d8f0ff'), (352, 164, '#d8f0ff')]; tips = [(306, 70), (272, 112), (342, 110)]
    elif n == 'iron': d = 'M200,208 L192,120 L222,160 L240,92 L272,150 L304,62 L334,148 L366,88 L380,154 L410,114 L404,202 C350,224 254,228 200,208Z'; gold, dark = '#c4ccd8', '#5c6678'; q = [(304, 196, '#b02838')]; tips = []
    elif n == 'coward': d = 'M182,250 L170,152 L222,192 L250,116 L304,180 L354,112 L382,186 L432,146 L420,242 C356,266 244,270 182,250Z'; q = [(306, 240, '#7ac088')]; tips = [(170, 152), (250, 116), (354, 112), (432, 146)]
    elif n == 'consort': d = 'M214,190 L210,130 L244,158 L268,106 L304,150 L340,104 L364,156 L396,126 L392,184 C350,202 258,206 214,190Z'; q = [(304, 178, '#f07a3a'), (252, 176, '#f8e0a0'), (356, 174, '#f8e0a0')]; tips = [(268, 106), (340, 104)]
    elif n == 'glut': d = 'M222,172 L220,142 C214,120 236,112 242,134 L262,136 C246,104 282,92 284,130 L296,130 C276,82 340,82 320,130 L332,130 C334,92 370,104 354,136 L374,134 C380,112 402,120 396,142 L394,170 C350,190 266,192 222,172Z'; q = [(308, 164, '#9a58c0'), (262, 160, '#e8d0f4'), (354, 160, '#e8d0f4')]; tips = []      # three rolls of gold: one would say pastry
    elif n == 'spouse':      # oak leaves, and the horns of a stag
        horn = ''.join(rib([(304 + s * 62, 176), (304 + s * 96, 130), (304 + s * 116, 90), (304 + s * 108, 34)], 17, ('#4a3420', '#8a6a48', '#c4a47c', '#f0dcb8'), random.Random(3), 'spike') + rib([(304 + s * 92, 136), (304 + s * 122, 124), (304 + s * 142, 100), (304 + s * 148, 72)], 13, ('#4a3420', '#8a6a48', '#c4a47c', '#f0dcb8'), random.Random(4), 'spike') + rib([(304 + s * 110, 98), (304 + s * 98, 84), (304 + s * 86, 66), (304 + s * 82, 48)], 11, ('#4a3420', '#8a6a48', '#c4a47c', '#f0dcb8'), random.Random(5), 'spike') for s in (-1, 1))
        leaf = ''.join(turn(a, x, y, cloth(f'M{x},{y+26} C{x-20},{y+16} {x-8},{y+8} {x-18},{y} C{x-22},{y-10} {x-6},{y-10} {x-10},{y-20} C{x-8},{y-32} {x+8},{y-32} {x+10},{y-20} C{x+6},{y-10} {x+22},{y-10} {x+18},{y} C{x+8},{y+8} {x+20},{y+16} {x},{y+26}Z', '#e0a840', '#8a5418', '', 2) + line(f'M{x},{y+22} V{y-20}', '#7a4a14', 2)) for x, y, a in ((212, 178, -50), (244, 188, -28), (274, 194, -10), (306, 196, 2), (338, 194, 14), (368, 188, 32), (396, 176, 52)))
        return f'<g transform="translate(0,22)">' + turn(2, 304, 180, horn + leaf) + '</g>'
    else: d = 'M202,206 L190,118 L240,158 L266,92 L306,150 L348,88 L372,154 L416,112 L404,200 C352,222 254,226 202,206Z'; q = [(240, 196, '#58c080'), (306, 200, '#e02a3a'), (366, 192, '#58c080')]; tips = [(190, 118), (266, 92), (348, 88), (416, 112)]
    o = cloth(d, gold, dark, 'M306,150 L350,88 L372,154 L418,112 L402,200 C370,214 330,219 306,219Z' if n == 'spouse' else '', 3) + ''.join(gem(x, y, 5, 6, k) for x, y, k in q) + ''.join(ell(x, y, 8, 8, '#5e3a12') + ell(x, y, 6, 6, '#e02a3a' if n != 'waltz' else '#7fd0ff') + ell(x - 2, y - 2, 2, 2, '#fff') for x, y in tips)
    low = dict(glut=26, waltz=20, spouse=22, consort=30, iron=22, pip=8).get(n, 0); return f'<g transform="translate(0,{low})">' + turn(dict(pip=9, glut=13, coward=-3).get(n, 0), 304, 180, o) + '</g>'
def robe(n, c, r):
    a, b = c['coat']; o = cloth('M56,700 L78,590 C110,530 180,506 236,474 L300,560 L366,476 C430,506 494,530 520,588 L544,700Z', a, b, 'M430,520 C480,540 530,600 544,700 H440Z')
    fur = lambda: cloth('M236,470 C170,492 104,520 78,580 C120,620 190,622 250,596 L300,700 L352,596 C410,622 480,618 522,578 C492,520 430,492 366,472 L300,560Z', '#fbf4ea', '#cdbdb8') + ''.join(fill(f'M{x},{y-9} C{x+5},{y} {x+4},{y+7} {x},{y+10} C{x-4},{y+7} {x-5},{y} {x},{y-9}Z', '#241a28') for x, y in ((130, 566), (164, 590), (176, 540), (212, 574), (220, 520), (256, 562), (276, 612), (326, 612), (346, 562), (384, 522), (392, 574), (428, 542), (438, 590), (474, 566)))
    if n == 'spouse':      # a hunter: the skin of a bear, and leaves
        for k in range(3):
            for i in range(17 - 2 * k): t = i / (16 - 2 * k) * 2 - 1; x = 302 + t * (222 - 34 * k); y = 566 - 82 * (1 - abs(t) ** 1.7) + 26 * k * .2 - 18 * k * .4; o += rib([(x, y - 14), (x + t * 12, y + 8), (x + t * 20, y + 34), (x + t * 24 + r.uniform(-6, 6), y + 62)], 40, ('#1e120a', '#4a3220', '#7a5838', '#b08c60'), r, 'leaf')
        o += gem(302, 566, 13, 15, '#4ab070')
    if n == 'pip': o += cloth('M206,498 C240,560 364,560 398,498 L424,518 C400,612 204,612 180,518Z', '#f4f0e4', '#b8b4c4') + ''.join(ell(x, y, 6, 6, '#e8c050') for x, y in ((302, 622), (302, 662)))      # his nightshirt: it was the middle of the night
    if n == 'glut': o += cloth('M246,478 C270,520 340,520 362,478 L384,520 L352,690 L304,700 L254,690 L224,524Z', '#fdfaf2', '#c8bcae') + ell(284, 590, 13, 9, '#a83a4a', 'opacity=".7" ' + soft(2)) + ell(318, 640, 7, 5, '#a83a4a', 'opacity=".6" ' + soft(1))      # a napkin, and what was for dinner
    if n == 'waltz':
        o += cloth('M212,506 C240,560 366,562 396,506 L430,520 C420,600 196,604 176,520Z', '#a8d4f0', '#4c88b8') + ''.join(ell(302 + (i - 5) * 15, 530 - abs(i - 5) ** 2 * 1.7, 7, 7, '#c8c0d0') + ell(300 + (i - 5) * 15, 527 - abs(i - 5) ** 2 * 1.7, 2.6, 2.6, '#ffffff') for i in range(11)) + gem(302, 556, 9, 12, '#5ab4f4')
    if n == 'coward':      # a ruff to hide in
        for k in range(17): t = (k - 8) / 8.5; x, y = 302 + 158 * math.sin(t * 1.35), 494 + 26 * math.cos(t * 1.35); o += cloth(f'M{302+t*46:.0f},{470} C{x-24:.0f},{y-34:.0f} {x-30:.0f},{y+20:.0f} {x:.0f},{y+24:.0f} C{x+30:.0f},{y+20:.0f} {x+24:.0f},{y-34:.0f} {302+t*46:.0f},470Z', '#fbf8f0' if k % 2 else '#ddd6c8', '#a89c8c')
    if n == 'consort': o += cloth('M226,494 C250,560 354,560 380,494 L398,508 L384,700 H222 L206,508Z', '#f6ead2', '#c0a888') + braid('M210,508 C246,580 360,580 394,508', 5) + line('M264,600 h16 M330,640 h14 M288,664 h12', '#c86a3a', 3)
    if n == 'lampman':      # the coat of the King's soldiers, too large and unbuttoned, and under it what he had on when they came for him
        o = cloth('M206,480 C250,520 350,520 396,480 L420,700 H180Z', '#c08a44', '#74501e') + ''.join(line(f'M{x-5},{y-4} L{x},{y+3} L{x+5},{y-4}', '#7e5420', 2, 'opacity=".7"') for j, y in enumerate(range(560, 700, 17)) for x in range(236 + j % 2 * 8, 372, 16)) + cloth('M244,452 C266,484 338,484 358,452 L374,500 C340,532 262,532 230,500Z', '#d8a45c', '#8c6024') + ''.join(line(f'M{252+i*12},{486+(4-abs(i-4))*2} l{(i-4)*1.2:.1f},28', '#8c6024', 2, 'opacity=".6"') for i in range(9))
        o += cloth('M232,470 C176,500 112,520 82,574 L56,700 H250 C238,640 228,560 232,470Z', a, b) + cloth('M372,470 C428,500 492,524 520,578 L544,700 H356 C368,640 380,560 372,470Z', a, b) + cloth('M232,470 C204,486 190,500 184,520 L222,560 L214,584 L246,640 C236,580 230,530 232,470Z', '#5a5480', b) + cloth('M372,470 C398,486 414,500 420,520 L384,560 L392,584 L360,640 C368,580 374,530 372,470Z', '#5a5480', b)
        for s in (-1, 1): o += cloth(f'M{300+s*110},506 C{300+s*160},500 {300+s*216},530 {300+s*228},580 C{300+s*190},586 {300+s*140},570 {300+s*110},506Z', '#e0b04a', '#8a5a1c') + ''.join(line(f'M{300+s*(134+i*14)},{572+i*2} v26', '#e0b04a', 5) for i in range(7))
    if n == 'iron':
        o += cloth('M206,498 C250,548 356,548 398,498 L440,540 L420,700 H186 L164,540Z', '#b8c2d0', '#586274', 'M330,540 L398,500 L440,540 L420,700 H340Z') + line('M302,540 V700', '#e2b04e', 5) + ''.join(cloth(f'M{300+s*112},500 C{300+s*170},490 {300+s*226},530 {300+s*232},592 C{300+s*190},606 {300+s*140},584 {300+s*104},548Z', '#ccd4e0', '#5c6678') + line(f'M{300+s*120},528 C{300+s*170},530 {300+s*204},556 {300+s*216},590', '#ffffff', 2, 'opacity=".6"') for s in (-1, 1)) + ''.join(ell(x, 566, 5, 5, '#e2b04e') for x in (206, 238, 368, 398))
    return o
def tufts(pal, r):
    """a winter under a lantern: nobody has combed it"""
    top = ((206, 214, -14), (216, 184, -18), (238, 160, -16), (264, 146, -10), (290, 140, -4), (316, 140, 8), (342, 146, 14), (366, 158, 18), (386, 180, 18), (396, 208, 14))
    return ''.join(rib([(x - dx, y + 34), (x - dx * .2, y + 4), (x + dx * .5, y - 14), (x + dx * 1.5, y - 22 + 7 * (k % 3))], 34, pal, r, 'taper') for k, (x, y, dx) in enumerate(top)) + ''.join(rib([(300 + (x - 300) * .8, 146), (x - dx * .4, 160), (x + dx * .3, 182), (x + dx, 206 + 9 * (k % 3))], 24, pal, r, 'taper') for k, (x, dx) in enumerate(((228, -8), (250, -12), (274, 8), (298, -10), (322, 14), (346, -6), (370, 14))))
def sovereign(n, e, talk):
    c = P7[n]; r = random.Random(sum(map(ord, n))); woman, kid, k = c.get('woman'), c.get('kid'), c['old']; s1, s2, s3 = c['skin']; pal = c['hair']
    m = dict(WOMAN if woman or kid else MAN, face=CHILD if kid else skull(c['jaw'], c['down'], c['tip'])); m.update(skin=s1, sk2=s2, sk3=s3, blush=c.get('blush', mix(s1, '#d04838', .5)), iris=c['iris'], lash=mix(s3, '#0a0606', .75), brow=mix(pal[1], '#101018', .1), lip=mix(s2, '#b02c38', .55), lipi=mix(s3, '#200808', .6), freckles=c.get('freckles', 0), undero=.32, full=c.get('full', 0), slant=dict(glut=-3, coward=-7, waltz=8, iron=6, pip=0).get(n, 3))
    if kid: m.update(ew=33, eh=24, ir=18, nx=254, fx=361, ey=336, bu=15, bw=5, my=402, mx=316, mw=14)
    if n == 'glut': m.update(ew=24, eh=14, ir=12)
    if n == 'iron': m.update(eh=19, ir=15, bw=8)
    w = dict(b=c['cut'], m=m, beard=c.get('beard', 0), tache=c.get('tache', 0)); under, over = folk.whiskers(m, pal, w, r) if not (woman or kid) else ('', ''); m['marks'] = (folk.age(m, k) if k else '') + under; m['lip_over'] = over
    if n == 'iron': m['marks'] += line('M348,262 L362,300 M366,342 L374,382', mix(s3, '#a02c30', .4), 3.4) + line('M349,262 L363,300 M367,342 L375,382', '#ffe8dc', 1.2, 'opacity=".8"')      # where somebody touched her, once
    if n in ('glut', 'spouse'): m['marks'] += ell(238, 366, 22, 14, '#d8402c', 'opacity=".34" ' + soft(9)) + ell(368, 366, 16, 12, '#d8402c', 'opacity=".30" ' + soft(5))
    if n == 'lampman': m.update(bw=11, brow='#d8d0c2', eh=15, ew=27, slant=-6)
    o, h1 = folk.locks(n, w, m, pal, r); h1 += tufts(pal, r) if n == 'lampman' else ''; o = medallion(sign(n), 16, c['ground'], '#e2b04e' if n != 'iron' else '#c4ccd8') + o
    if n == 'consort': o = medallion(sign(n), 16, c['ground'])
    if n == 'consort':      # one bun on each side
        for x, y in ((186, 300), (418, 292)):
            for i in range(13): a = i / 13 * 2 * math.pi; o += rib([(x, y), (x + 40 * math.cos(a), y + 42 * math.sin(a)), (x + 54 * math.cos(a + .9), y + 56 * math.sin(a + .9)), (x + 32 * math.cos(a + 1.9), y + 34 * math.sin(a + 1.9))], 28, pal, r, 'leaf')
    body = neck(m, 14 if n in ('glut', 'spouse') else -6 if kid else 0) + robe(n, c, r)
    if kid: body = f'<g transform="translate(300,470) scale(.80) translate(-300,-466)">{body}</g>'
    ear = ell(207, 336, 15, 26, s2) + ell(209, 336, 9, 18, s3, 'opacity=".45" ' + soft(3)) + ell(204, 334, 6, 15, s1, 'opacity=".55" ' + soft(3))
    return look_left(o + body + turn(dict(glut=4, coward=-3, pip=5, waltz=5).get(n, 2), 300, 430, ear + head(m, e, talk) + h1 + (crown(n, c) if n != 'lampman' else '')))
