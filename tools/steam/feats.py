#!/usr/bin/env python3
"""feats.py [GAME_FOLDER]: the achievements of the Steam version: their words, their pictures, the files that Steam reads.

    make feats        draws the pictures (docs/steam/feats/ID_ACHIEVED.png, and ID_UNACHIEVED.png for whoever has not earned it yet),
                      writes the two files 6027620-achievements-*.csv (Steamworks, Achievements, Bulk Import), and checks that src/solstice/feats.h has the same list.
The pictures are the silk portraits of the dialogues, drawn by the game itself (SOL_FACES), or a piece of a picture of the store page.
H: hidden. WHAT IS SECRET STAYS SECRET: such words say nothing of how it is earned: anybody may choose to read them on Steam.
"""
import csv, os, re, subprocess, sys, tempfile
from PIL import Image, ImageDraw, ImageEnhance
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); GAME = sys.argv[1] if len(sys.argv) > 1 else ROOT
OUT = os.path.join(ROOT, 'docs/steam/feats'); SHOTS = os.path.join(ROOT, 'docs/steam/screenshots'); APP = 6027620; SIZE = 256
FEATS = [  # id, hidden, picture (face:expression, or file x y side), name, words, nom, mots
    ('EVE', 0, 'clare:surprised', 'One Second Ahead', 'Finish "The Eve".', "Une seconde d'avance", 'Termine « La veille ».'),
    ('ROAD', 0, 'boar', 'Straight On', 'Finish "The Road".', 'Tout droit', 'Termine « La route ».'),
    ('CAPTAIN', 0, 'captain:determined', 'The Chain', 'Finish "The Lanternman\'s Village".', 'La chaîne', 'Termine « Le village du Lanternier ».'),
    ('SORCERER', 0, 'man:smirk', 'The Finger and the Eyes', 'Finish "The Man with the Cat".', 'Le doigt et les yeux', "Termine « L'homme au chat »."),
    ('WAY_HOME', 0, '01_whale.jpg 660 540 440', 'Nobody Says a Word', 'Finish "The Way Home".', 'Personne ne dit rien', 'Termine « Le chemin de la maison ».'),
    ('HANDS', 0, 'hiri:calm', 'Look at the Snow', 'Finish "The Hands of God".', 'Regarde la neige', 'Termine « Les mains de Dieu ».'),
    ('GARDEN', 0, '09_bear.jpg 930 240 420', 'Sleep, Both of You', 'Finish "The Garden under the City".', 'Dormez, toutes les deux', 'Termine « Le jardin sous la ville ».'),
    ('LAKE', 0, 'spirolo:calm', 'The First Snowflake', 'Finish "The Lake".', 'Le premier flocon', 'Termine « Le lac ».'),
    ('CITY', 1, 'doctor:calm', 'The Way Out', 'The road went on a little longer.', 'La sortie', 'La route continuait encore un peu.'),
    ('BRIDGE', 0, 'dollr:laugh', 'Little Doll, Little Doll', 'Finish "The Bridge".', 'Petite poupée, petite poupée', 'Termine « Le pont ».'),
    ('LIAR', 0, 'amblico:smirk', 'Two Chairs', 'Finish "The One Who Lies".', 'Deux chaises', 'Termine « Celui qui ment ».'),
    ('CLOCKWORK', 0, 'seam:calm', 'No Next Second', 'Finish "The One Who Cannot Lie".', "Pas de seconde d'après", 'Termine « Celle qui ne peut pas mentir ».'),
    ('SOLSTICE', 0, 'clare:determined', 'The Longest Night', 'Finish "Solstice".', 'La nuit la plus longue', 'Termine « Solstice ».'),
    ('NORTH', 0, 'desiris:smile', 'North', 'Finish the story.', 'Le Nord', "Termine l'histoire."),
    ('IN_TIME', 0, 'wick:smile', 'In Time', 'You saw a house on fire. You ran.', 'À temps', 'Tu as vu une maison en feu. Tu as couru.'),
    ('UNHURT', 0, 'clare:calm', 'One Second Is Enough', 'Win a great duel without losing a life.', 'Une seconde suffit', 'Gagne un grand duel sans perdre une seule vie.'),
    ('BALCONY', 0, '07_field.jpg 1010 0 330', 'From Up There', 'See the great field from the mill.', "Vu d'en haut", 'Regarde le grand champ depuis le moulin.'),
    ('H_LANTERN', 1, 'lampman:sad', 'The Lantern', 'It went out by itself.', 'La lanterne', "Elle s'est éteinte toute seule."),
    ('H_CAT', 1, 'cat:calm', 'He Noticed', 'Cats notice everything.', "Il l'a remarqué", 'Les chats remarquent tout.'),
    ('H_NOBODY', 1, 'cat:smug', 'Nobody Saw Anything', 'She is very good with a sword.', "Personne n'a rien vu", "Elle est très forte à l'épée."),
    ('H_DOOR', 1, 'mercer:smile', 'No, Thank You', 'Nothing was missing.', 'Non merci', 'Il ne manquait rien.'),
    ('H_LIFE', 1, 'deb3:smile', 'A Little Longer', 'There was no hurry.', 'Encore un peu', "Rien ne pressait."),
    ('H_SNOW', 1, 'desiris:shy', 'Neither Had I', 'It was snowing.', 'Moi non plus', 'Il neigeait.'),
    ('H_SEA', 1, 'wheel:smile', 'Happy Holidays', 'The water was good.', 'Bonnes vacances', 'Elle était bonne.'),
    ('H_GUARD', 1, 'king:smirk', 'Stubborn', 'They kept getting up.', 'Têtue', "Ils n'arrêtaient pas de se lever.")]

def render(env, second, width=1600):
    with tempfile.TemporaryDirectory() as d:
        subprocess.run([os.path.join(GAME, 'build/solstice')], cwd=GAME, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=dict(os.environ, SOL_MUTE='1', SOL_SHOTS=d, SOL_CHAPTER='1', SOL_FROM=str(second - .1), SOL_EVERY=str(second), SOL_TIME=str(second), SOL_W=str(width), **env))
        return Image.open(os.path.join(d, sorted(os.listdir(d))[-1])).convert('RGB')
def picture(p):
    if p == 'boar': return render({'SOL_BOT': '1'}, 79.2).crop((620, 70, 980, 430))
    if '.jpg' in p: f, x, y, s = p.split(); x, y, s = int(x), int(y), int(s); return Image.open(os.path.join(SHOTS, f)).convert('RGB').crop((x, y, x + s, y + s))
    left = p.split(':')[0] in ('desiris', 'cat', 'king', 'mercer')          # those who usually stand on the right look better from there
    im = render({'SOL_BOT': '4', 'SOL_FACES': f'nobody,{p}' if left else p}, 9.0); return im.crop((1000, 84, 1560, 644) if left else (40, 84, 600, 644))
def frame(im):
    im = im.resize((SIZE, SIZE), Image.LANCZOS); d = ImageDraw.Draw(im); d.rectangle((0, 0, SIZE - 1, SIZE - 1), outline=(14, 16, 40), width=7)
    for k in range(9, SIZE - 12, 15):          # sewn round with gold thread
        for box in ((k, 7, k + 9, 9), (k, SIZE - 10, k + 9, SIZE - 8), (7, k, 9, k + 9), (SIZE - 10, k, SIZE - 8, k + 9)): d.rectangle(box, fill=(226, 178, 84))
    return im
def main():
    ids = re.findall(r'\{"([A-Z_]+)",', open(os.path.join(ROOT, 'src/solstice/feats.h')).read())
    if ids != [f[0] for f in FEATS]: sys.exit(f'*** feats.h and feats.py have not the same list: {set(ids) ^ {f[0] for f in FEATS}}')
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, f'{APP}-achievements-localization.csv'), 'w', newline='', encoding='utf-8') as f:
        w = csv.writer(f); w.writerow(['api_name', 'field', 'english', 'french'])
        for i, _, _, n, t, nf, tf in FEATS: w.writerow([i, 'name', n, nf]); w.writerow([i, 'description', t, tf])
    with open(os.path.join(OUT, f'{APP}-achievements-definitions.csv'), 'w', newline='', encoding='utf-8') as f:
        w = csv.writer(f); w.writerow(['api_name (required, unique; the name your game passes to the API)', 'setid (optional; the id of a set that already exists)', 'permission (one of Client, GameServer, OfficialGameServer)', 'spoiler (true or false)', 'archived (true or false)',
            'progress_stat_name (optional; the name of a stat that already exists, blank for no progress bar)', "progress_stat_min (number, no lower than the stat's own min)", "progress_stat_max (number, above min and no higher than the stat's own max)"])   # their own words
        for i, h, *_ in FEATS: w.writerow([i, '', 'Client', 'true' if h else 'false', 'false', '', 0, 0])
    if os.environ.get('WORDS'): return
    for i, _, p, *_ in FEATS:
        im = frame(picture(p)); im.save(os.path.join(OUT, i + '_ACHIEVED.png'), optimize=True); ImageEnhance.Brightness(im.convert('L')).enhance(.62).convert('RGB').save(os.path.join(OUT, i + '_UNACHIEVED.png'), optimize=True); print(i, end=' ', flush=True)
    print()
main()
