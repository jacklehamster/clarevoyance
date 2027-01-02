"""make_demo.py FOLDER: the free demo of Solstice, cut out of the whole game.

The demo is the same program with fewer files: chapters 0 to LAST, the places off the road that can be reached from
there, and only the drawings that those need. Nothing of what follows is in it, so nobody can find it by looking at the
files. `demo` at the top of its story is how the program knows (src/solstice/demo.cpp).

It writes FOLDER/art/solstice and FOLDER/src/levels/solstice (links to the real files, but for the two texts): the game
can be started from FOLDER as it is. `make build-demo-solstice`, `make test-demo-solstice`.
"""
import os
import re
import shutil
import sys

LAST = 4
STORY, WORLD, ART = "src/levels/solstice/story.txt", "src/levels/solstice/world.txt", "art/solstice"
SIDE = {"woods", "glade", "camp", "library", "market", "whale", "home"}   # the others open later
MUSIC_LATER = {"army.mp3", "fall.mp3"}                          # the Seamstress, and what follows the bridge
ALWAYS = {"clare", "sheath", "sews", "bare", "scrap", "mercer", "guard", "cat", "man"}   # asked for by the program itself
OTHER = {"font.png", "font.txt"}


CONDITION = r"^(?:[?!]\S+ +)*"
SAID = {"line", "think", "hint", "hintrisk", "hint2", "hintslip", "hinthp", "goal", "chapter", "place", "gate", "onward", "vigil", "bossbar", "catsees", "catchat"}
NO_ART = SAID | {"let", "add", "gone", "when", "near", "end", "seam", "size", "roam", "move", "flash", "music", "sfx"}


def split(line):
    """The command and its words, without the conditions before it and without what is said."""
    return re.sub(CONDITION, "", re.split(r" : | \| ", line)[0]).split()


def names(lines):
    """Everybody and everything that may have to be drawn."""
    return {w for l in lines for w in [split(l)] if w and w[0] not in NO_ART for w in w[1:]}


def alive(kept, removed):
    """Without what only happens after a later chapter: a line that waits for `let NAME`, when NAME is never set here."""
    program = "".join(open(os.path.join("src/solstice", f), encoding="utf-8").read() for f in os.listdir("src/solstice") if f.endswith(".cpp"))
    sets = lambda lines: {w[1] for w in map(split, lines) if len(w) > 1 and w[0] in ("let", "add", "take", "record")}
    while True:
        dead = {v for v in sets(removed) - sets(kept) if f'"{v}"' not in program}
        out, depth = [], 0
        for line in kept:
            op = (split(line) or [""])[0]
            opens = op in ("when", "detail")
            if depth:
                depth += opens - (op == "end")
                continue
            if any(re.split(r"[<>=]", c[1:])[0] in dead for c in re.match(CONDITION, line).group(0).split() if c[0] == "?"):
                depth = 1 if opens else 0
                continue
            out.append(line)
        if len(out) == len(kept):
            return out, dead
        kept = out


def cut_story(lines):
    at = lambda n: next(i for i, l in enumerate(lines) if l.startswith(f"chapter {n} "))
    head, body = lines[:at(0)], lines[at(0):at(LAST + 1)]
    last_use = max(i for i, l in enumerate(body) if l == "use threads")   # what Clare would take there is of no use any more
    assert last_use > len(body) - 12, "the last chapter of the demo no longer ends with the Haberdasher"
    body = body[:last_use] + ["credits"]
    blocks, name = {}, None
    for line in head:
        if line.startswith("block "):
            name, blocks[line.split()[1]], depth = line.split()[1], [], 0
            continue
        if name is None or line.startswith("#"):
            continue
        op = re.sub(r"^([?!]\S+ +)*", "", line).split(" ")[0]
        if op == "end" and depth == 0:
            name = None
            continue
        depth += (op in ("when", "detail")) - (op == "end")
        blocks[name].append(line)
    wanted, todo = set(), body
    while todo:
        used = {m.group(1) for l in todo if (m := re.match(r"^(?:[?!]\S+ +)*use (\S+)", l))} - wanted
        wanted |= used
        todo = [l for b in used for l in blocks[b]]
    out = ["demo"]
    for b in blocks:   # in their own order: one of them may use another
        if b in wanted:
            out += [f"block {b}"] + blocks[b] + ["end"]
    return out + [l for l in body if not l.startswith("#")]


def cut_world(lines):
    out, on = [], False
    for line in lines:
        if re.match(r"(place|block) ", line):
            on = line.startswith("place ") and line.split()[1] in SIDE
        if not on or line.startswith("#"):
            continue
        gate = re.match(r"^(?:[?!]\S+ +)*gate \S+ \S+ \S+ (\S+)", line)
        if gate and gate.group(1) not in SIDE | {"back"}:
            assert line[0] == "?", f"a door of the demo leads nowhere: {line}"   # it only opens later in the story
            continue
        out.append(line)
    return out


def wanted(name, named, speak, pages, spells):
    base = name.rsplit(".", 1)[0]
    if base.startswith("vo_"):
        return False          # nobody speaks aloud before the lake
    if base.startswith("face_"):
        return re.sub(r"_[bh]$", "", base[5:]) in speak | ALWAYS
    if base.startswith("arc_"):
        page = base[4:]
        return page in pages or re.sub(r"(en|fr)$", "", page) in pages or page.split("_")[0] in spells
    return name in OTHER or re.sub(r"_[cn]$", "", base) in named | ALWAYS


def main(folder):
    whole = {p: [l.strip() for l in open(p, encoding="utf-8")] for p in (STORY, WORLD)}
    story, world = cut_story(whole[STORY]), cut_world(whole[WORLD])
    here = set(story + world)
    both, dead = alive(story + ["#"] + world, [l for p in whole for l in whole[p] if l not in here])
    story, world = both[:both.index("#")], both[both.index("#") + 1:]
    print("never true in the demo:", " ".join(sorted(dead)))
    named = names(story + world)
    speak = {w[1] for w in map(split, story + world) if w and w[0].startswith(("say", "bark", "murmur"))}
    speak |= {w[2] for w in map(split, story + world) if len(w) > 2 and w[0] == "actor" and w[1] in speak} | speak & {"mochi"}
    find = lambda op: {w[1] for w in map(split, story + world) if len(w) > 1 and w[0] == op}
    pages = find("page")
    spells = find("arcana") | {n for w in map(split, story) if w and w[0] == "arcanahp" for n in re.split(r"[/:]", w[2] + "/" + w[3])}
    items = find("item") | find("take")
    shutil.rmtree(os.path.join(folder, "art"), ignore_errors=True)
    shutil.rmtree(os.path.join(folder, "src"), ignore_errors=True)
    for d in (ART, os.path.dirname(STORY)):
        os.makedirs(os.path.join(folder, d))
    kept, left = [], []
    for n in sorted(os.listdir(ART)):
        (kept if wanted(n, named, speak, pages | items, spells) else left).append(n)
    for n in kept:
        os.link(os.path.join(ART, n), os.path.join(folder, ART, n))
    levels = os.path.dirname(STORY)
    for n in sorted(os.listdir(levels)):
        if n.endswith((".mid", ".mp3")) and n not in MUSIC_LATER:
            os.link(os.path.join(levels, n), os.path.join(folder, levels, n))
    for path, lines in ((STORY, story), (WORLD, world)):
        open(os.path.join(folder, path), "w", encoding="utf-8").write("\n".join(lines) + "\n")
    size = sum(os.path.getsize(os.path.join(ART, n)) for n in kept)
    print(f"demo: {len(story)} + {len(world)} lines, {len(kept)} pictures of {len(kept) + len(left)}, {size / 1e6:.1f} MB")


if __name__ == "__main__":
    main(sys.argv[1])
