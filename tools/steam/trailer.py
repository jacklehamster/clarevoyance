"""trailer.py en|fr CLIPS OUT.mp4 [SONG.wav] - the trailer of the store: shots of the game (clips/<name>.mp4, or clips/<name>.fr.mp4), on the beat of the
music, which the synth of the game plays itself (sound.cpp), few words, and at the end the man who is not from here.
With SONG.wav (the medieval version of Knights, by the user) the same shots follow that recording instead: BEATS."""
import subprocess, sys, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
LG, CL, OUT = sys.argv[1:4]; SONG = sys.argv[4] if len(sys.argv) > 4 else None; FR = LG == 'fr'; TUBE = os.environ.get('SYNTH', '../aud/t'); GAME = os.environ.get('GAME', '.')
U = 6 * 60 / 172; P0 = float(os.environ.get('P0', .15))        # two bars of the music, and where the first one begins
FONT = os.environ.get('FONT', '/System/Library/Fonts/Supplemental/STIXTwoText.ttf')
# clip, from, how many bars, words
# `square` (teasers/sq_wide.txt): the white city, ONE shot, from far, among the others (the user: "plusieurs scènes du jeu, et elle incluse, parce que vue de loin ça n'a pas l'air de clocher")
BARS = [('road', .0, 1.5, ('She sees every blow\none second before it falls', 'Elle voit chaque coup\nune seconde avant qu’il tombe')), ('road', 5.0, 1.5, ('The sword strikes now.\nThe bomb, where he will be.', 'L’épée frappe maintenant.\nLa bombe, là où il sera.')),
        ('edge', 2.3, 1.25, ('A world sewn stitch by stitch', 'Un monde cousu point par point')), ('tall', .3, .75, None), ('river', 1.0, .5, None), ('square', 2.7, .75, ('Fourteen chapters', 'Quatorze chapitres', .75)), ('whale3', 4.87, .75, None), ('sickle', 7.49 + .25 * U, 1, None),      # he lifts his sickle, and the music strikes with him
        ('dragon', .6, .75, None), ('darius', 1.35, 1.75, None), ('darius', 5.2, .75, None), ('bear', .3, .75, None), ('loom', .8, 1, None), ('twins', .9, 1.5, None), ('rope', 1.6, 1.5, None), ('winter', .7, 2.25, None), ('winter', 5.7, .75, None), ('ice', 2.2, 1.0, None)]
# which bars of Knights: from 136 to 167 as the user wrote them, then 200 to 207, when everybody plays (it was 176 to 215 at first: the same four bars again and again)
SCORE = ['0 from 16 136', '0 hop 16 168 200']
# HEARD: when each of his lines begins in that clip: his lips follow his voice (voice.cpp), so it is laid exactly there
TALK = [('man4', 1.25, 4.45 if FR else 4.05), ('man4', 6.0, 3.35 if FR else 3.6), ('man4', 11.85, 3.2 if FR else 3.1)]; HEARD = {0: 1.417, 2: 12.0}; WAKE = (12.55, 1.15); BLACK, TITLE = .5, 7.0
# the recording: three beats a bar, its parts are four bars each. It calms down at 126.2 s, breaks out at 135.1, falls silent at 144.0 and comes back at 152.9
if SONG:
    U = 60 / 81.435; P0 = 0; FROM = 135.09 - 48 * U; W = [b[3] for b in BARS]
    BARS = [('road', .0, 5, W[0]), ('road', 5.0, 4, W[1]), ('edge', 2.0, 4, W[2]), ('tall', .3, 3, None), ('river', 1.0, 2, None), ('dragon', .3, 4, None), ('darius', 1.35, 5, None), ('darius', 5.2, 2, None), ('bear', .3, 3, None), ('loom', .5, 4, None),
            ('whale3', 2.2, 7, W[5]), ('sickle', 10.106 - 5 * U, 5, None), ('twins', .9, 3, None), ('rope', 1.6, 3, None), ('winter', .7, 6, None)]
    HEARD = {0: 1.63, 2: 9.18}; TALK = [('man1', 1.45, 2.65), ('man1', 4.65, 2.85), ('man1', 9.0, 2.3)]; WAKE = (12.55, 12 * U - 7.8); BLACK, TITLE = 0, 13 * U
# what is said is heard: the man, first and third of TALK, with the recordings of the game itself (tools/voices); and Clare between the two, HERE ONLY
# (the user: "juste pour le trailer, on va donner une voix à Clare sinon ça fait bizarre"): clare_<language>.mp3, made by tools/voices/clare.py, then
# inside.py: it is her inner voice, her mouth is shut in that clip, and the man answers her all the same (the user likes it: nobody explains it)
HIS = {0: ('There you are, both of you. I have been looking for you for a long time.', 'Vous voilà, toutes les deux. Je vous cherche depuis longtemps.'), 2: ('You could not have. I am not from here.', "Vous ne pouviez pas. Je ne suis pas d'ici.")}
def voice(t):
    h = 2166136261
    for b in t.encode('utf-8'): h = ((h ^ b) * 16777619) & 0xffffffff
    return f"{GAME}/art/solstice/vo_{'fr' if FR else 'en'}_{h:08x}.mp3"
HERS = os.path.join(os.path.dirname(os.path.abspath(__file__)), f"clare_{'fr' if FR else 'en'}.mp3")
def words(t, name):
    im = Image.new('RGBA', (1920, 1080)); f = ImageFont.truetype(FONT, 62); m = Image.new('L', im.size); d = ImageDraw.Draw(m); d.multiline_text((960, 205), t, font=f, fill=255, anchor='mm', align='center', spacing=16)
    s = m.filter(ImageFilter.GaussianBlur(14)).point(lambda v: min(255, int(v * 2.6))); im.paste((8, 6, 28), (0, 0), s.point(lambda v: int(v * .8))); im.paste((250, 242, 226), (0, 0), m); im.putalpha(Image.eval(Image.merge('L', [s]), lambda v: int(v * .8)).point(lambda v: v)); q = Image.new('RGBA', im.size); q.paste((8, 6, 28, 255), (0, 0), s.point(lambda v: int(v * .75))); t_ = Image.new('RGBA', im.size, (250, 242, 226, 255)); t_.putalpha(m); q.alpha_composite(t_); q.save(name)
inp, fil, cat, t, over_, cue = [], [], [], P0, [], SCORE + ['0 mood 1 0', '0 music 16']
def add(*a): inp.extend(a); return sum(1 for x in inp if x == '-i') - 1
def clip(n): p = f'{CL}/{n}.fr.mp4'; return p if FR and os.path.exists(p) else f'{CL}/{n}.mp4'
def cut(n, a, l, more=''):
    global t
    k = add('-i', clip(n)); fil.append(f'[{k}:v]trim={a:.4f}:{a+l+.03:.4f},setpts=PTS-STARTPTS,fps=60,tpad=stop_mode=clone:stop_duration=0.2,trim=0:{l:.4f},setsar=1,format=yuv420p{more}[v{len(cat)}]'); cat.append(f'[v{len(cat)}]'); t += l
first = True
for i, (n, a, u, w) in enumerate(BARS):
    l = u * U; b = t
    if first: l += P0; t = 0; b = 0; first = False
    l = round((t + l) * 60) / 60 - t; cut(n, a, l, ',fade=t=in:st=0:d=0.35' if i == 0 else '')
    if w: over_.append((w[FR], b + .25, b + l + (w[2] * U if len(w) > 2 else 0) - .12))      # a third value: how many more bars the words stay
    if n == 'twins': cue += [f'{b+.6:.3f} sfx 29 .5']
    if n == 'winter' and u * U > 4: cue += [f'{b:.3f} sfx 13 .5', f'{b+3.0:.3f} sfx 12 .8']
    if n == 'darius' and u * U > 2: cue += [f'{b+.2:.3f} sfx 32 .5']
    if n == 'sickle': cue += [f'{b+l-.05:.3f} sfx 0 1 0 .7']
    if n == 'dragon': cue += [f'{b+.1:.3f} sfx 31 .6']
def dark(l, c='0x05060c'):
    global t
    fil.append(f'color=c={c}:s=1920x1080:r=60:d={l:.4f},setsar=1,format=yuv420p[v{len(cat)}]'); cat.append(f'[v{len(cat)}]'); t += l
end = t; cue += [f'{t:.3f} music 0'] + ([] if SONG else [f'{t:.3f} dread .55'])
if BLACK: dark(BLACK)
SAID = []
for i, (n, a, l) in enumerate(TALK):
    if i in HIS: SAID.append((voice(HIS[i][FR]), t + HEARD[i] - a))
    elif i == 1: SAID.append((HERS, t + .22 - .30))      # BEFORE of inside.py
    cut(n, a, l)
cue += [f'{t:.3f} din 3 1']; cut('man', *WAKE); b = t; cue += [f'{t:.3f} din 0', f'{t:.3f} dread 0', f'{t+.02:.3f} sfx 22 1', f'{t+.9:.3f} mood .6 0', f'{t+.9:.3f} music 10']
bg = Image.open('f/sky/s00390.png').convert('RGB').resize((2304, 1296), Image.LANCZOS); bg.save(f'{CL}/end.png'); lo = Image.open('logo.png').convert('RGBA'); k = 1330 / lo.width; lo = lo.resize((1330, int(lo.height * k)), Image.LANCZOS); e = Image.new('RGBA', (1920, 1080)); sh = Image.new('L', e.size); sh.paste(lo.split()[3], (295, 540 - lo.height // 2 + 6)); sh = sh.filter(ImageFilter.GaussianBlur(26)).point(lambda v: min(255, int(v * 1.5))); e.paste((14, 6, 40, 255), (0, 0), sh); e.alpha_composite(lo, (295, 540 - lo.height // 2)); e.save(f'{CL}/logo.png')
k = add('-loop', '1', '-framerate', '60', '-t', str(TITLE), '-i', f'{CL}/end.png'); q = add('-loop', '1', '-framerate', '60', '-t', str(TITLE), '-i', f'{CL}/logo.png')
fil.append(f"[{k}:v]zoompan=z='1.18-on*.00022':x='iw/2-iw/zoom/2':y='ih/2-ih/zoom/2':d=1:s=1920x1080:fps=60,setsar=1[bg]"); fil.append(f'[{q}:v]format=rgba,fade=t=in:st=0.7:d=0.9:alpha=1[lg]'); fil.append(f'[bg][lg]overlay=shortest=1,fade=t=in:st=0:d=0.9:color=white,fade=t=out:st={TITLE-.9}:d=0.9,trim=0:{TITLE},setpts=PTS-STARTPTS,setsar=1,format=yuv420p[v{len(cat)}]'); cat.append(f'[v{len(cat)}]'); t += TITLE
fil.append(''.join(cat) + f'concat=n={len(cat)}:v=1:a=0[w0]')
for i, (w, a, b_) in enumerate(over_):
    words(w, f'{CL}/w{LG}{i}.png'); k = add('-loop', '1', '-framerate', '60', '-t', f'{b_-a:.3f}', '-i', f'{CL}/w{LG}{i}.png'); fil.append(f'[{k}:v]format=rgba,fade=t=in:st=0:d=0.3:alpha=1,fade=t=out:st={b_-a-.3:.3f}:d=0.3:alpha=1,setpts=PTS+{a:.3f}/TB[t{i}]'); fil.append(f'[w{i}][t{i}]overlay=eof_action=pass[w{i+1}]')
if SONG: cue = [c for c in cue if c.split()[1] not in ('music', 'dread', 'from', 'hop') and c.split()[1:3] != ['sfx', '22']]
CUES = f'{CL}/cues{LG}.txt'
open(CUES, 'w').write('\n'.join(cue) + '\n'); print('length %.2f, the man at %.2f, the title at %.2f' % (t, end, b)); raw = f'{CL}/sound{LG}.raw'
subprocess.run([os.path.abspath(TUBE), os.path.abspath(CUES), os.path.abspath(raw), str(t)], cwd=GAME, check=True)
k = add('-f', 'f32le', '-ar', '44100', '-ac', '2', '-i', raw)
if SONG: q = add('-ss', f'{FROM:.4f}', '-i', SONG); fil.append(f'[{q}:a]aresample=48000,volume=-5dB,afade=t=in:st=0:d=0.04[m];[{k}:a]aresample=48000,volume=-6dB[s];[m][s]amix=inputs=2:normalize=0:duration=longest,alimiter=limit=0.87:level=0,afade=t=out:st={t-2.2:.2f}:d=2.2[a]')
else:
    for i, (f, at) in enumerate(SAID): q = add('-i', f); fil.append(f'[{q}:a]aresample=48000,aformat=channel_layouts=stereo,volume=6dB,alimiter=limit=0.8:level=0,adelay={at*1000:.0f}:all=1[h{i}]')
    fil.append(f"[{k}:a]aresample=48000[s];[s]{''.join(f'[h{i}]' for i in range(len(SAID)))}amix=inputs={1+len(SAID)}:normalize=0:duration=first,loudnorm=I=-15:TP=-1.2:LRA=13,aresample=48000,afade=t=out:st={t-1.2:.2f}:d=1.2[a]")
if os.environ.get('PICTURES'):           # a film already made, whose pictures are kept: only the sound is made again (a few seconds)
    k = add('-i', os.environ['PICTURES']); subprocess.run(['ffmpeg', '-v', 'error', '-y', *inp, '-filter_complex', ';'.join(f for f in fil if f.split(']')[0].endswith(':a')), '-map', f'{k}:v', '-map', '[a]', '-c:v', 'copy', '-c:a', 'aac', '-b:a', '320k', '-movflags', '+faststart', '-t', f'{t:.3f}', OUT], check=True); sys.exit()
subprocess.run(['ffmpeg', '-v', 'error', '-stats', '-y', *inp, '-filter_complex', ';'.join(fil), '-map', f'[w{len(over_)}]', '-map', '[a]', '-c:v', 'libx264', '-preset', 'fast', '-crf', '16', '-maxrate', '24M', '-bufsize', '40M', '-pix_fmt', 'yuv420p', '-r', '60', '-c:a', 'aac', '-b:a', '320k', '-movflags', '+faststart', '-t', f'{t:.3f}', OUT], check=True)
