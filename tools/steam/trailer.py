"""trailer.py en|fr CLIPS OUT.mp4 - the trailer of the store: shots of the game (clips/<name>.mp4, or clips/<name>.fr.mp4), on the beat of the
music, which the synth of the game plays itself (sound.cpp), few words, and at the end the man who is not from here."""
import subprocess, sys, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
LG, CL, OUT = sys.argv[1:4]; FR = LG == 'fr'; TUBE = os.environ.get('SYNTH', '../aud/t'); GAME = os.environ.get('GAME', '.')
U = 6 * 60 / 172; P0 = float(os.environ.get('P0', .026))        # a bar of the music, and where the first one begins
FONT = os.environ.get('FONT', '/System/Library/Fonts/Supplemental/STIXTwoText.ttf')
# clip, from, how many bars, words
BARS = [('road', .0, 1.5, ('She sees every blow\none second before it falls', 'Elle voit chaque coup\nune seconde avant qu’il tombe')), ('road', 5.0, 1.5, ('The sword strikes now.\nThe bomb, where he will be.', 'L’épée frappe maintenant.\nLa bombe, là où il sera.')),
        ('edge', 2.3, 1.25, ('A world sewn stitch by stitch', 'Un monde cousu point par point')), ('tall', .3, 1.0, None), ('river', 1.0, .75, None), ('whale3', 3.3, 1.75, ('Fourteen chapters. Two endings.', 'Quatorze chapitres. Deux fins.')), ('sickle', 7.49, 1.25, None),      # he lifts his sickle, and the music strikes with him
        ('dragon', .6, 1, None), ('darius', 1.35, 1.75, None), ('darius', 5.2, .75, None), ('bear', .3, 1, None), ('loom', .8, 1, None), ('twins', .9, 1.5, None), ('rope', 1.6, 1.5, None), ('winter', .7, 2.25, None), ('winter', 5.7, .75, None), ('ice', 2.2, 1.0, None)]
TALK = [('man1', 1.05, 3.1), ('man1', 4.45, 3.3), ('man1', 8.85, 2.7)]; WAKE = (12.55, 1.15); BLACK, TITLE = .5, 7.0
def words(t, name):
    im = Image.new('RGBA', (1920, 1080)); f = ImageFont.truetype(FONT, 62); m = Image.new('L', im.size); d = ImageDraw.Draw(m); d.multiline_text((960, 205), t, font=f, fill=255, anchor='mm', align='center', spacing=16)
    s = m.filter(ImageFilter.GaussianBlur(14)).point(lambda v: min(255, int(v * 2.6))); im.paste((8, 6, 28), (0, 0), s.point(lambda v: int(v * .8))); im.paste((250, 242, 226), (0, 0), m); im.putalpha(Image.eval(Image.merge('L', [s]), lambda v: int(v * .8)).point(lambda v: v)); q = Image.new('RGBA', im.size); q.paste((8, 6, 28, 255), (0, 0), s.point(lambda v: int(v * .75))); t_ = Image.new('RGBA', im.size, (250, 242, 226, 255)); t_.putalpha(m); q.alpha_composite(t_); q.save(name)
inp, fil, cat, t, over_, cue = [], [], [], P0, [], ['0 mood 1 0', '0 music 16']
def add(*a): inp.extend(a); return sum(1 for x in inp if x == '-i') - 1
def clip(n): p = f'{CL}/{n}.fr.mp4'; return p if FR and os.path.exists(p) else f'{CL}/{n}.mp4'
def cut(n, a, l, more=''):
    global t
    k = add('-i', clip(n)); fil.append(f'[{k}:v]trim={a:.4f}:{a+l+.03:.4f},setpts=PTS-STARTPTS,fps=60,tpad=stop_mode=clone:stop_duration=0.2,trim=0:{l:.4f},setsar=1,format=yuv420p{more}[v{len(cat)}]'); cat.append(f'[v{len(cat)}]'); t += l
first = True
for i, (n, a, u, w) in enumerate(BARS):
    l = u * U; b = t
    if first: l += P0; t = 0; b = 0; first = False
    l = round(l * 60) / 60; cut(n, a, l, ',fade=t=in:st=0:d=0.35' if i == 0 else '')
    if w: over_.append((w[FR], b + .25, b + l - .12))
    if n == 'twins': cue += [f'{b+.6:.3f} sfx 29 .5']
    if n == 'winter' and u > 2: cue += [f'{b:.3f} sfx 13 .5', f'{b+3.0:.3f} sfx 12 .8']
    if n == 'darius' and u > 1: cue += [f'{b+.2:.3f} sfx 32 .5']
    if n == 'sickle': cue += [f'{b+l-.05:.3f} sfx 0 1 0 .7']
    if n == 'dragon': cue += [f'{b+.1:.3f} sfx 31 .6']
def dark(l, c='0x05060c'):
    global t
    fil.append(f'color=c={c}:s=1920x1080:r=60:d={l:.4f},setsar=1,format=yuv420p[v{len(cat)}]'); cat.append(f'[v{len(cat)}]'); t += l
end = t; cue += [f'{t:.3f} music 0', f'{t:.3f} dread .55']; dark(BLACK)
for n, a, l in TALK: cut(n, a, l)
cue += [f'{t:.3f} din 3 1']; cut('man', *WAKE); b = t; cue += [f'{t:.3f} din 0', f'{t:.3f} dread 0', f'{t+.02:.3f} sfx 22 1', f'{t+.9:.3f} mood .6 0', f'{t+.9:.3f} music 10']
bg = Image.open('f/sky/s00390.png').convert('RGB').resize((2304, 1296), Image.LANCZOS); bg.save(f'{CL}/end.png'); lo = Image.open('logo.png').convert('RGBA'); k = 1330 / lo.width; lo = lo.resize((1330, int(lo.height * k)), Image.LANCZOS); e = Image.new('RGBA', (1920, 1080)); sh = Image.new('L', e.size); sh.paste(lo.split()[3], (295, 540 - lo.height // 2 + 6)); sh = sh.filter(ImageFilter.GaussianBlur(26)).point(lambda v: min(255, int(v * 1.5))); e.paste((14, 6, 40, 255), (0, 0), sh); e.alpha_composite(lo, (295, 540 - lo.height // 2)); e.save(f'{CL}/logo.png')
k = add('-loop', '1', '-framerate', '60', '-t', str(TITLE), '-i', f'{CL}/end.png'); q = add('-loop', '1', '-framerate', '60', '-t', str(TITLE), '-i', f'{CL}/logo.png')
fil.append(f"[{k}:v]zoompan=z='1.18-on*.00022':x='iw/2-iw/zoom/2':y='ih/2-ih/zoom/2':d=1:s=1920x1080:fps=60,setsar=1[bg]"); fil.append(f'[{q}:v]format=rgba,fade=t=in:st=0.7:d=0.9:alpha=1[lg]'); fil.append(f'[bg][lg]overlay=shortest=1,fade=t=in:st=0:d=0.9:color=white,fade=t=out:st={TITLE-.9}:d=0.9,trim=0:{TITLE},setpts=PTS-STARTPTS,setsar=1,format=yuv420p[v{len(cat)}]'); cat.append(f'[v{len(cat)}]'); t += TITLE
fil.append(''.join(cat) + f'concat=n={len(cat)}:v=1:a=0[w0]')
for i, (w, a, b_) in enumerate(over_):
    words(w, f'{CL}/w{LG}{i}.png'); k = add('-loop', '1', '-framerate', '60', '-t', f'{b_-a:.3f}', '-i', f'{CL}/w{LG}{i}.png'); fil.append(f'[{k}:v]format=rgba,fade=t=in:st=0:d=0.3:alpha=1,fade=t=out:st={b_-a-.3:.3f}:d=0.3:alpha=1,setpts=PTS+{a:.3f}/TB[t{i}]'); fil.append(f'[w{i}][t{i}]overlay=eof_action=pass[w{i+1}]')
open(f'{CL}/cues.txt', 'w').write('\n'.join(cue) + '\n'); print('length %.2f, the man at %.2f, the title at %.2f' % (t, end, b)); raw = f'{CL}/sound{LG}.raw'
subprocess.run([os.path.abspath(TUBE), os.path.abspath(f'{CL}/cues.txt'), os.path.abspath(raw), str(t)], cwd=GAME, check=True)
k = add('-f', 'f32le', '-ar', '44100', '-ac', '2', '-i', raw); fil.append(f'[{k}:a]loudnorm=I=-15:TP=-1.2:LRA=13,aresample=48000,afade=t=out:st={t-1.2:.2f}:d=1.2[a]')
subprocess.run(['ffmpeg', '-v', 'error', '-stats', '-y', *inp, '-filter_complex', ';'.join(fil), '-map', f'[w{len(over_)}]', '-map', '[a]', '-c:v', 'libx264', '-preset', 'fast', '-crf', '16', '-maxrate', '24M', '-bufsize', '40M', '-pix_fmt', 'yuv420p', '-r', '60', '-c:a', 'aac', '-b:a', '320k', '-movflags', '+faststart', '-t', f'{t:.3f}', OUT], check=True)
