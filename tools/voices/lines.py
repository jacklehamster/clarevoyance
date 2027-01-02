"""lines.py - what the people of the White City say aloud (chapter 8; the user: "ajouter des voix, mais pas pour tout parler, juste quelques mots… seulement
les NPCs, pas Deborah et Clarisse", in French and in English): the first words of a line, when they stand alone ("Mrs Lambert!", "Perfect."). The rest is read, except in a real conversation (TALKS).
Clarisse, Deborah and THE KIND MAN say theirs WHOLE, with voices that are recorded elsewhere (RECORDED, README.md; the user's idea: "la voix commence avant le monde moderne, dès que Dr. Mad parle pour la première fois"), on the
lake already, where nobody has ever spoken aloud: he is not from there.

lines() gives (name, english, french, said in english, said in french) for each line that has such a beginning, in both languages.
A clip is named after the whole line (`clip()`), as `Director::voice` in src/solstice/voice.cpp does: change both together."""
import os, re
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
MOST = 7                                 # words
RECORDED = {'doctor'}                    # his voice, Clarisse's and Deborah's are not made here (README.md): `make voices` must never write over them
# WHOEVER HAS A REAL CONVERSATION says it WHOLE (the user: "des moments où il y a des longues conversations (comme la caissière), faut donner plus de voix. Les moments où on limite
# les voix, c'est les répliques courtes et uniques"): everybody here has four lines or more, or three long ones. Add whoever gets a long talk.
TALKS = {'cashier', 'han', 'sensei', 'lens', 'broth', 'hosts', 'waitress', 'clerk', 'folds', 'scissors', 'boy', 'dino', 'ballgame', 'torch'}
WHOLE = {'streams'} | TALKS              # and the one who plays on the television (`remark`, relay.cpp): what he says is short
KIDS = {'child', 'castle', 'boy', 'dino', 'wants', 'champ'}   # they grow up (life.txt): from ten years later on, another voice, that of NAME_g in CAST
QUIET = {'line', 'desiris', 'wheel', 'gown', 'her', 'clare'}
def people(): return re.findall(r'\{"(\w+)"', open(ROOT + '/src/solstice/people.h', encoding='utf-8').read())
MORE = ['cashier', 'doctor']             # they are not in people.h
def words(t): return len(re.findall(r"[\w’'-]+", t))
def beginning(t):
    """whole sentences only, one or two of them, as long as they are short; or else a first word that stands alone before a comma"""
    out = ''
    for m in re.finditer(r'[^.!?…]*[.!?…]+[»"]?\s*', t):
        if words(out + m.group(0)) > MOST: break
        out += m.group(0)
        if words(out) >= 2: break
    if words(out): return out.strip()
    m = re.match(r'^([^,.!?…:;]+),', t); return m.group(1).strip() + '.' if m and words(m.group(1)) <= 2 and '«' not in m.group(1) else ''
def fnv(s):
    h = 2166136261
    for b in s.encode('utf-8'): h = ((h ^ b) * 16777619) & 0xffffffff
    return h
def clip(lang, text, who=''):
    """Clarisse and Deborah have names of their own (_c, _d): they sometimes say the very same words"""
    return f'vo_{lang}_{fnv(text):08x}' + {'clare': '_c', 'deborah': '_d'}.get(who, '')
def lines():
    who = (set(people()) | set(MORE)) - RECORDED; out = []; seen = set()
    for f in ('world.txt', 'story.txt', 'life.txt'):
        grown = False
        for l in open(f'{ROOT}/src/levels/solstice/{f}', encoding='utf-8'):
            w = re.match(r'^(.*)when (?:talk|near)', l)
            if w: grown = re.search(r'\?life>=([4-9])', w.group(1)) is not None
            m = re.match(r'^\s*(?:[!?]\S+ )*(?:say|bark|heckle) (\w+) (.*)$', l.rstrip('\n'))
            if not m or m.group(1) not in who: continue
            t = re.sub(r'^\[[^\]]*\]\s*', '', m.group(2)); head, sep, rest = t.partition(' : ')
            if not sep or ' | ' not in rest: continue
            en, fr = [x.strip() for x in rest.split(' | ', 1)]
            if (m.group(1), en) in seen: continue
            seen.add((m.group(1), en)); all_ = m.group(1) in WHOLE or f == 'life.txt'; who_ = m.group(1) + ('_g' if m.group(1) in KIDS and grown else ''); out.append((who_, en, fr, en if all_ else beginning(en), fr if all_ else beginning(fr)))
    for l in open(f'{ROOT}/src/levels/solstice/world.txt', encoding='utf-8'):
        m = re.match(r'^remark \S+ (?:\[[^\]]*\] )?(.*) \| (.*)$', l.rstrip('\n'))
        if m: out.append(('streams', m.group(1).strip(), m.group(2).strip(), m.group(1).strip(), m.group(2).strip()))
    return out
if __name__ == '__main__':
    L = lines(); V = [x for x in L if x[3] and x[4]]; print(len(L), 'lines,', len(V), 'with a voice,', len({x[0] for x in V}), 'people of', len({x[0] for x in L}))
    for x in L: print(f'{x[0]:10} | {x[3]:34} | {x[4]:38} | {x[2][:60]}')
