#!/usr/bin/env python3
"""gen_zodiac_rooms.py — generates art/zodiac_rooms.png, the ZODIAC room atlas.

Thirteen arenas (the twelve zodiac animals + Mochi) and the hub hall, each with
its own floor, wall and decor, plus the hub's thirteen door panels in three
states. Same conventions as art/terrain.png: 64x64 cells, opaque ground/wall
tiles, transparent decor billboards standing on the cell's bottom edge with a
dark ink outline. Drawn by code (PIL), every cell seeded: re-running produces
the identical file.

Layout: 16 cols x 10 rows of 64x64 cells (1024x640), flat index = row*16 + col.

  Rooms (rows 0..6, two rooms per row, 8 cells each):
    room r starts at  r * 8   (r: 0 Rat .. 11 Pig, 12 Mochi, 13 Hub)
      +0 floor   +1 floor variant   +2 wall side   +3 wall top
      +4 decor A +5 decor B         +6 decor C     +7 accent floor (flat detail)
  Doors (rows 7..9), one column per animal (0..11 zodiac, 12 Mochi):
    112 + state * 16 + animal     state: 0 open, 1 sealed, 2 cleared
  Cols 13..15 of rows 7..9 are left empty.

src/game/zodiac_rooms.h mirrors this layout as a constexpr table.

Run from the repo root:  python3 scripts/gen_zodiac_rooms.py
Optional preview:        python3 scripts/gen_zodiac_rooms.py --preview DIR
"""
import math
import random
import sys

from PIL import Image, ImageDraw

CELL = 64
COLS = 16
ROWS = 10
W, H = COLS * CELL, ROWS * CELL
INK = (24, 28, 22, 255)          # same outline as art/terrain.png
BOTTOM = CELL - 2                # decor foot row (one row left for the outline)

sheet = Image.new("RGBA", (W, H), (0, 0, 0, 0))

ROOM_NAMES = ["Rat", "Ox", "Tiger", "Rabbit", "Dragon", "Snake", "Horse", "Goat",
              "Monkey", "Rooster", "Dog", "Pig", "Mochi", "Hub"]
FLOOR, FLOOR2, WALL, TOP, DECOR_A, DECOR_B, DECOR_C, ACCENT = range(8)
DOOR_BASE = 112


def room_cell(room, slot):
    return room * 8 + slot


def door_cell(animal, state):
    return DOOR_BASE + state * 16 + animal


# --- tiny drawing kit ---------------------------------------------------------

def rgba(c):
    return tuple(c) + (255,) if len(c) == 3 else tuple(c)


def shade(c, d):
    return tuple(max(0, min(255, v + d)) for v in c[:3]) + (255,)


def mix(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3)) + (255,)


class Cell:
    """One 64x64 cell, drawn on its own image and pasted into the sheet."""

    def __init__(self, index):
        self.index = index
        self.im = Image.new("RGBA", (CELL, CELL), (0, 0, 0, 0))
        self.px = self.im.load()
        self.d = ImageDraw.Draw(self.im)
        self.rng = random.Random(7000 + index)

    def done(self):
        ox = (self.index % COLS) * CELL
        oy = (self.index // COLS) * CELL
        sheet.paste(self.im, (ox, oy))

    # pixels
    def put(self, x, y, c):
        x, y = int(x), int(y)
        if 0 <= x < CELL and 0 <= y < CELL:
            self.px[x, y] = rgba(c)

    def get(self, x, y):
        if 0 <= x < CELL and 0 <= y < CELL:
            return self.px[x, y]
        return (0, 0, 0, 0)

    def fill(self, c, jitter=0, block=2):
        for by in range(0, CELL, block):
            for bx in range(0, CELL, block):
                cc = shade(c, self.rng.randint(-jitter, jitter))
                self.d.rectangle([bx, by, bx + block - 1, by + block - 1], fill=cc)

    def patches(self, n, rmin, rmax, deltas):
        for _ in range(n):
            x, y = self.rng.randrange(CELL), self.rng.randrange(CELL)
            r = self.rng.randint(rmin, rmax)
            d = self.rng.choice(deltas)
            for yy in range(y - r, y + r + 1):
                for xx in range(x - r, x + r + 1):
                    if (xx - x) ** 2 + (yy - y) ** 2 <= r * r:
                        # wrap so the tile stays seamless
                        wx, wy = xx % CELL, yy % CELL
                        self.px[wx, wy] = shade(self.px[wx, wy], d)

    def speckle(self, n, colors, size=1):
        for _ in range(n):
            x, y = self.rng.randrange(CELL), self.rng.randrange(CELL)
            self.rect(x, y, x + size - 1, y + size - 1, self.rng.choice(colors))

    def rect(self, x0, y0, x1, y1, c):
        self.d.rectangle([x0, y0, x1, y1], fill=rgba(c))

    def disc(self, cx, cy, rx, ry, c):
        self.d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=rgba(c))

    def ring(self, cx, cy, rx, ry, c, width=1):
        self.d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], outline=rgba(c), width=width)

    def line(self, x0, y0, x1, y1, c, width=1):
        self.d.line([x0, y0, x1, y1], fill=rgba(c), width=width)

    def poly(self, pts, c):
        self.d.polygon(pts, fill=rgba(c))

    def strokes(self, n, colors, lmin, lmax, angle=None, spread=math.tau):
        for _ in range(n):
            x, y = self.rng.randrange(CELL), self.rng.randrange(CELL)
            a = (angle if angle is not None else 0) + self.rng.uniform(-spread / 2, spread / 2)
            ln = self.rng.uniform(lmin, lmax)
            self.line(x, y, x + math.cos(a) * ln, y + math.sin(a) * ln, self.rng.choice(colors))

    def outline(self, c=INK):
        edge = []
        for y in range(CELL):
            for x in range(CELL):
                if self.px[x, y][3] == 0 and any(
                        self.get(x + dx, y + dy)[3] != 0
                        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                    edge.append((x, y))
        for x, y in edge:
            self.px[x, y] = c

    def multiply(self, c):
        """Tint the whole cell (used for door states)."""
        for y in range(CELL):
            for x in range(CELL):
                p = self.px[x, y]
                if p[3]:
                    self.px[x, y] = (p[0] * c[0] // 255, p[1] * c[1] // 255,
                                     p[2] * c[2] // 255, p[3])


# --- reusable tile recipes ----------------------------------------------------

def bricks(c, base, mortar, bw=32, bh=16, jitter=12, bevel=14, offset=None):
    c.fill(mortar, jitter=3)
    for row in range(CELL // bh):
        off = (row % 2) * (bw // 2) if offset is None else offset(row)
        for col in range(-1, CELL // bw + 1):
            x0 = col * bw + off
            d = c.rng.randint(-jitter, jitter)
            b = shade(base, d)
            y0 = row * bh
            c.rect(x0 + 1, y0 + 1, x0 + bw - 2, y0 + bh - 2, b)
            c.line(x0 + 1, y0 + 1, x0 + bw - 2, y0 + 1, shade(b, bevel))
            c.line(x0 + 1, y0 + bh - 2, x0 + bw - 2, y0 + bh - 2, shade(b, -bevel))
            for _ in range(6):
                c.put(c.rng.randint(x0 + 2, x0 + bw - 3), c.rng.randint(y0 + 2, y0 + bh - 3),
                      shade(b, c.rng.choice((-10, 8))))


def slabs(c, base, seam, n=2, jitter=10, bevel=14):
    c.fill(base, jitter=4)
    s = CELL // n
    for sy in range(n):
        for sx in range(n):
            d = c.rng.randint(-jitter, jitter)
            b = shade(base, d)
            c.rect(sx * s + 1, sy * s + 1, (sx + 1) * s - 2, (sy + 1) * s - 2, b)
            c.line(sx * s + 1, sy * s + 1, (sx + 1) * s - 2, sy * s + 1, shade(b, bevel))
            c.line(sx * s + 1, (sy + 1) * s - 2, (sx + 1) * s - 2, (sy + 1) * s - 2, shade(b, -bevel))
            for _ in range(10):
                c.put(c.rng.randint(sx * s + 2, (sx + 1) * s - 3),
                      c.rng.randint(sy * s + 2, (sy + 1) * s - 3), shade(b, c.rng.choice((-12, 10))))
    for i in range(CELL):
        for k in range(0, CELL, s):
            c.put(i, k, seam)
            c.put(k, i, seam)
            c.put(i, k + s - 1, seam)
            c.put(k + s - 1, i, seam)


def planks_v(c, base, gap, width=16, nails=True):
    c.fill(base, jitter=3)
    for i, x0 in enumerate(range(0, CELL, width)):
        d = c.rng.randint(-14, 14)
        b = shade(base, d)
        c.rect(x0 + 1, 0, x0 + width - 2, CELL - 1, b)
        for _ in range(4):   # grain
            gx = c.rng.randint(x0 + 2, x0 + width - 3)
            gy = c.rng.randint(0, CELL - 12)
            c.line(gx, gy, gx, gy + c.rng.randint(6, 18), shade(b, -12))
        c.line(x0, 0, x0, CELL - 1, gap)
        c.line(x0 + 1, 0, x0 + 1, CELL - 1, shade(b, 12))
        if nails:
            c.put(x0 + width // 2, 4, (40, 34, 30))
            c.put(x0 + width // 2, CELL - 5, (40, 34, 30))


def ground(c, base, jitter, patch_deltas, strokes=None, specks=None):
    c.fill(base, jitter=jitter)
    c.patches(9, 4, 9, patch_deltas)
    if strokes:
        c.strokes(*strokes)
    if specks:
        c.speckle(*specks)


def top_of(c, base, rim):
    """Wall top: flat cap with a rim, like terrain's wall top."""
    c.fill(base, jitter=5)
    c.speckle(30, [shade(base, -14), shade(base, 12)])
    for k in (0, 1, CELL - 2, CELL - 1):
        c.line(0, k, CELL - 1, k, rim)
        c.line(k, 0, k, CELL - 1, rim)


# --- decor helpers -------------------------------------------------------------

def flame(c, cx, by, h, w):
    c.poly([(cx - w, by), (cx, by - h), (cx + w, by)], (236, 120, 40))
    c.poly([(cx - w + 2, by), (cx + 1, by - h * 0.7), (cx + w - 2, by)], (252, 196, 72))
    c.poly([(cx - 2, by), (cx, by - h * 0.35), (cx + 2, by)], (255, 246, 200))


def pine_tree(c, cx, snow=False, dark=(40, 98, 70)):
    c.rect(cx - 2, BOTTOM - 10, cx + 2, BOTTOM, (96, 68, 46))
    for top, bot, half in ((4, 22, 11), (14, 36, 16), (26, 52, 21)):
        c.poly([(cx, top), (cx - half, bot), (cx + half, bot)], dark)
        c.poly([(cx, top), (cx - half, bot), (cx, bot)], shade(dark, 18))
        if snow:
            c.poly([(cx, top), (cx - half * 0.35, top + (bot - top) * 0.35),
                    (cx + half * 0.35, top + (bot - top) * 0.35)], (236, 240, 248))
            c.line(cx - half + 1, bot, cx + half - 1, bot, (220, 228, 240))


def rock(c, cx, w, h, base, moss=None):
    c.disc(cx, BOTTOM - h, w, h, base)
    c.rect(cx - w, BOTTOM - h, cx + w, BOTTOM, base)
    c.disc(cx - w * 0.3, BOTTOM - h * 1.3, w * 0.45, h * 0.35, shade(base, 22))
    c.rect(cx - w, BOTTOM - 3, cx + w, BOTTOM, shade(base, -24))
    if moss:
        c.disc(cx + w * 0.2, BOTTOM - h * 1.6, w * 0.5, h * 0.25, moss)


def lantern_paper(c, cx, cy, r, color, glow=(255, 236, 170)):
    c.disc(cx, cy, r, r * 1.15, color)
    c.disc(cx - r * 0.25, cy - r * 0.3, r * 0.45, r * 0.5, mix(color, glow, 0.6))
    for k in (-1, 0, 1):
        c.line(cx + k * r * 0.55, cy - r * 1.05, cx + k * r * 0.55, cy + r * 1.05, shade(color, -40))
    c.rect(cx - r * 0.5, cy - r * 1.15 - 2, cx + r * 0.5, cy - r * 1.15, (50, 40, 36))
    c.rect(cx - r * 0.5, cy + r * 1.15, cx + r * 0.5, cy + r * 1.15 + 2, (50, 40, 36))


# =============================================================================
# ROOMS
# =============================================================================

def room_rat(r):   # cellar granary
    c = Cell(room_cell(r, FLOOR))
    slabs(c, (92, 78, 64), (50, 40, 34), n=2)
    c.speckle(30, [(196, 168, 96), (170, 140, 80)])      # spilled grain
    c.done()
    c = Cell(room_cell(r, FLOOR2))
    ground(c, (86, 70, 54), 5, (-8, 6), specks=(60, [(70, 56, 44), (104, 88, 68)], 2))
    for _ in range(4):   # grain drifts
        x, y = c.rng.randrange(8, 56), c.rng.randrange(8, 56)
        c.disc(x, y, 7, 4, (184, 154, 88))
        c.speckle(0, [])
        for _ in range(20):
            c.put(x + c.rng.randint(-7, 7), y + c.rng.randint(-4, 4), (214, 186, 110))
    c.strokes(30, [(200, 170, 90), (160, 132, 70)], 2, 5)  # straw bits
    c.done()
    c = Cell(room_cell(r, WALL))
    bricks(c, (106, 80, 62), (44, 34, 30), bw=21, bh=11, jitter=14)
    for _ in range(3):   # damp streaks
        x = c.rng.randrange(4, 60)
        c.line(x, 0, x + c.rng.randint(-2, 2), c.rng.randint(20, 50), (70, 64, 58))
    c.done()
    c = Cell(room_cell(r, TOP)); top_of(c, (70, 56, 46), (40, 32, 28)); c.done()
    # sack
    c = Cell(room_cell(r, DECOR_A))
    c.disc(32, 44, 18, 17, (196, 170, 120))
    c.poly([(22, 30), (32, 18), (42, 30)], (196, 170, 120))
    c.disc(26, 40, 7, 8, (214, 192, 146))
    c.line(26, 22, 38, 22, (120, 82, 48), 2)                     # tie
    c.poly([(28, 18), (32, 12), (36, 18)], (220, 196, 120))       # grain spilling out
    c.line(20, 50, 44, 50, (166, 140, 96))
    c.rect(28, 36, 36, 44, (156, 46, 40)); c.rect(30, 38, 34, 42, (220, 196, 120))  # granary stamp
    c.outline(); c.done()
    # stacked sacks + barrel
    c = Cell(room_cell(r, DECOR_B))
    c.rect(16, 22, 48, BOTTOM, (120, 82, 52))
    for y in (26, 40, 54):
        c.line(16, y, 48, y, (70, 50, 34), 2)
    c.disc(32, 22, 16, 4, (150, 106, 70)); c.disc(32, 22, 12, 3, (198, 166, 96))
    c.line(20, 24, 20, BOTTOM, shade((120, 82, 52), 20))
    c.outline(); c.done()
    # grain heap with a scoop
    c = Cell(room_cell(r, DECOR_C))
    c.poly([(6, BOTTOM), (32, 34), (58, BOTTOM)], (200, 168, 92))
    c.poly([(6, BOTTOM), (32, 34), (24, BOTTOM)], (222, 192, 112))
    for _ in range(40):
        x = c.rng.randint(12, 52); y = c.rng.randint(44, BOTTOM - 1)
        if c.get(x, y)[3]:
            c.put(x, y, (170, 138, 72))
    c.line(40, 30, 50, 50, (110, 80, 52), 2); c.disc(52, 52, 4, 3, (140, 104, 66))
    c.outline(); c.done()
    # trapdoor
    c = Cell(room_cell(r, ACCENT))
    slabs(c, (92, 78, 64), (50, 40, 34), n=2)
    c.rect(10, 10, 53, 53, (40, 30, 26))
    for x0 in range(12, 52, 10):
        c.rect(x0, 12, x0 + 8, 51, shade((112, 80, 52), c.rng.randint(-10, 10)))
    c.rect(12, 20, 51, 22, (60, 56, 60)); c.rect(12, 42, 51, 44, (60, 56, 60))
    c.ring(32, 32, 4, 4, (150, 150, 160))
    c.done()


def room_ox(r):    # paddy field barn
    c = Cell(room_cell(r, FLOOR))
    ground(c, (124, 98, 64), 5, (-8, 7),
           strokes=(70, [(206, 178, 96), (180, 150, 76), (226, 200, 120)], 3, 7))
    c.done()
    c = Cell(room_cell(r, FLOOR2))   # paddy: shallow water with rice shoots
    c.fill((84, 112, 98), jitter=3)
    c.patches(6, 5, 10, (-6, 6))
    for y in range(4, CELL, 10):
        for x in range(4 + (y // 10 % 2) * 5, CELL, 10):
            c.line(x, y + 4, x - 1, y, (110, 170, 74)); c.line(x, y + 4, x + 2, y + 1, (140, 196, 92))
    c.line(0, 0, CELL - 1, 0, (100, 82, 56)); c.line(0, CELL - 1, CELL - 1, CELL - 1, (100, 82, 56))
    for _ in range(5):
        x, y = c.rng.randrange(CELL), c.rng.randrange(CELL)
        c.line(x, y, x + 5, y, (150, 186, 190))
    c.done()
    c = Cell(room_cell(r, WALL))
    planks_v(c, (146, 64, 44), (70, 30, 24), width=13)
    c.rect(0, 26, CELL - 1, 31, (96, 62, 40)); c.line(0, 26, CELL - 1, 26, (130, 90, 60))
    c.line(0, 28, CELL - 1, 60, (110, 72, 48), 3)       # barn brace
    c.done()
    c = Cell(room_cell(r, TOP)); top_of(c, (120, 56, 40), (70, 30, 24)); c.done()
    # hay bale
    c = Cell(room_cell(r, DECOR_A))
    c.rect(8, 30, 56, BOTTOM, (214, 184, 92))
    for _ in range(60):   # straw texture, kept inside the bale
        x, y = c.rng.randint(9, 50), c.rng.randint(35, BOTTOM - 1)
        c.line(x, y, x + c.rng.randint(3, 6), y + c.rng.randint(-1, 1),
               c.rng.choice([(180, 150, 70), (236, 210, 120)]))
    c.rect(8, 30, 56, 34, (234, 208, 120))
    for x in (20, 44):
        c.line(x, 30, x, BOTTOM, (140, 96, 50), 2)
    c.outline(); c.done()
    # yoke on a post
    c = Cell(room_cell(r, DECOR_B))
    c.rect(29, 30, 34, BOTTOM, (110, 76, 46))
    c.d.arc([6, 12, 58, 50], 200, 340, fill=(150, 104, 60), width=6)
    for x in (16, 48):
        c.d.arc([x - 8, 24, x + 8, 44], 0, 180, fill=(120, 84, 50), width=3)
    c.disc(32, 18, 4, 4, (90, 60, 40))
    c.outline(); c.done()
    # rice sheaf
    c = Cell(room_cell(r, DECOR_C))
    for i in range(9):
        a = -math.pi / 2 + (i - 4) * 0.12
        c.line(32, BOTTOM, 32 + math.cos(a) * 40, BOTTOM + math.sin(a) * 40, (196, 164, 76), 2)
        tx, ty = 32 + math.cos(a) * 40, BOTTOM + math.sin(a) * 40
        c.disc(tx + (i - 4) * 1.5, ty + 3, 2, 5, (230, 196, 96))
    c.rect(26, 44, 38, 48, (150, 100, 50))
    c.outline(); c.done()
    c = Cell(room_cell(r, ACCENT))   # ox hoofprints in straw
    ground(c, (124, 98, 64), 5, (-8, 7),
           strokes=(40, [(206, 178, 96), (180, 150, 76)], 3, 7))
    for (x, y) in ((18, 14), (40, 26), (22, 40), (44, 52)):
        c.disc(x - 3, y, 3, 4, (84, 64, 42)); c.disc(x + 3, y, 3, 4, (84, 64, 42))
    c.done()


def room_tiger(r):  # bamboo forest
    c = Cell(room_cell(r, FLOOR))
    ground(c, (60, 92, 56), 5, (-8, 7),
           strokes=(60, [(150, 160, 80), (120, 140, 64), (90, 120, 60)], 3, 6))
    c.done()
    c = Cell(room_cell(r, FLOOR2))
    ground(c, (60, 92, 56), 5, (-8, 7), strokes=(30, [(150, 160, 80), (90, 120, 60)], 3, 6))
    for (x, y, rx, ry) in ((16, 18, 11, 8), (44, 40, 12, 9), (14, 50, 8, 6)):
        c.disc(x, y, rx, ry, (126, 130, 120)); c.disc(x - 2, y - 2, rx - 3, ry - 3, (150, 152, 142))
        c.ring(x, y, rx, ry, (80, 84, 78))
    c.done()
    c = Cell(room_cell(r, WALL))   # dense bamboo
    c.fill((28, 52, 34), jitter=3)
    for x0 in (2, 14, 25, 38, 50, 60):
        w = c.rng.randint(7, 9)
        g = shade((96, 156, 70), c.rng.randint(-20, 10))
        c.rect(x0, 0, x0 + w, CELL - 1, g)
        c.line(x0 + 1, 0, x0 + 1, CELL - 1, shade(g, 26))
        c.line(x0 + w, 0, x0 + w, CELL - 1, shade(g, -30))
        for y in range(c.rng.randint(4, 14), CELL, 18):
            c.rect(x0, y, x0 + w, y + 1, shade(g, -40)); c.line(x0, y + 2, x0 + w, y + 2, shade(g, 30))
    c.done()
    c = Cell(room_cell(r, TOP))
    c.fill((44, 84, 46), jitter=6)
    c.strokes(80, [(96, 156, 70), (70, 130, 60), (120, 176, 84)], 4, 8)
    c.done()
    # bamboo cluster
    c = Cell(room_cell(r, DECOR_A))
    for x0, top in ((18, 2), (28, 0), (38, 6), (46, 14)):
        g = shade((104, 164, 74), c.rng.randint(-16, 8))
        c.rect(x0, top, x0 + 5, BOTTOM, g)
        c.line(x0 + 1, top, x0 + 1, BOTTOM, shade(g, 28))
        for y in range(top + 8, BOTTOM - 2, 12):
            c.line(x0, y, x0 + 5, y, shade(g, -46))
            c.line(x0 + 5, y, x0 + 13, y - 6, (90, 150, 70), 2)
    c.outline(); c.done()
    # mossy stone
    c = Cell(room_cell(r, DECOR_B))
    rock(c, 32, 22, 14, (120, 124, 118), moss=(84, 130, 64))
    c.outline(); c.done()
    # bamboo shoots + stone lantern-ish cairn
    c = Cell(room_cell(r, DECOR_C))
    for x, h in ((20, 22), (32, 30), (44, 18)):
        c.poly([(x - 5, BOTTOM), (x, BOTTOM - h), (x + 5, BOTTOM)], (150, 130, 70))
        c.poly([(x - 5, BOTTOM), (x, BOTTOM - h), (x, BOTTOM)], (176, 156, 88))
        c.line(x - 4, BOTTOM - h * 0.4, x + 4, BOTTOM - h * 0.55, (110, 94, 50))
    c.outline(); c.done()
    c = Cell(room_cell(r, ACCENT))   # claw marks in the earth
    ground(c, (60, 92, 56), 5, (-8, 7), strokes=(30, [(150, 160, 80), (90, 120, 60)], 3, 6))
    for k in range(4):
        c.line(14 + k * 9, 12, 26 + k * 9, 52, (40, 52, 34), 2)
        c.line(15 + k * 9, 12, 27 + k * 9, 52, (100, 120, 80))
    c.done()


def room_rabbit(r):  # moonlit garden
    c = Cell(room_cell(r, FLOOR))
    ground(c, (52, 78, 92), 4, (-6, 6),
           strokes=(70, [(70, 102, 112), (44, 66, 82), (88, 120, 130)], 2, 4.5))
    c.done()
    c = Cell(room_cell(r, FLOOR2))
    ground(c, (52, 78, 92), 4, (-6, 6),
           strokes=(60, [(70, 102, 112), (44, 66, 82)], 2, 4.5))
    for _ in range(10):
        x, y = c.rng.randrange(3, 60), c.rng.randrange(3, 60)
        c.rect(x, y, x + 1, y + 1, (236, 240, 255)); c.put(x + 2, y, (190, 200, 240))
    c.done()
    c = Cell(room_cell(r, WALL))   # white plaster garden wall, tile coping
    c.fill((206, 210, 222), jitter=3)
    c.patches(4, 5, 9, (-8, -5))
    c.rect(0, 0, CELL - 1, 9, (52, 60, 84))
    for x in range(0, CELL, 8):
        c.rect(x + 1, 2, x + 6, 9, (70, 80, 110)); c.line(x + 1, 2, x + 6, 2, (110, 120, 150))
    c.rect(0, 10, CELL - 1, 11, (40, 44, 60))
    c.rect(0, CELL - 8, CELL - 1, CELL - 1, (120, 124, 140))
    c.ring(32, 34, 11, 11, (150, 156, 176), 3)                  # round lattice window
    c.line(21, 34, 43, 34, (150, 156, 176), 2); c.line(32, 23, 32, 45, (150, 156, 176), 2)
    c.done()
    c = Cell(room_cell(r, TOP)); top_of(c, (64, 74, 102), (40, 44, 60)); c.done()
    # moon lantern on a post
    c = Cell(room_cell(r, DECOR_A))
    c.rect(30, 26, 33, BOTTOM, (66, 52, 44))
    c.line(24, BOTTOM, 39, BOTTOM, (66, 52, 44), 2)
    lantern_paper(c, 32, 18, 11, (250, 236, 180))
    c.outline(); c.done()
    # pampas grass
    c = Cell(room_cell(r, DECOR_B))
    for i in range(7):
        a = -math.pi / 2 + (i - 3) * 0.22
        ex, ey = 32 + math.cos(a) * 44, BOTTOM + math.sin(a) * 44
        c.line(32, BOTTOM, ex, ey, (110, 140, 120), 2)
        c.disc(ex, ey + 4, 3, 6, (226, 230, 240))
    c.outline(); c.done()
    # mochi mortar and mallet
    c = Cell(room_cell(r, DECOR_C))
    c.poly([(16, 34), (48, 34), (44, BOTTOM), (20, BOTTOM)], (128, 96, 66))
    c.disc(32, 34, 16, 4, (96, 70, 48)); c.disc(32, 34, 11, 3, (246, 246, 240))
    c.line(42, 30, 54, 8, (140, 104, 70), 3); c.rect(48, 2, 60, 10, (110, 80, 54))
    c.outline(); c.done()
    c = Cell(room_cell(r, ACCENT))   # pond with the moon's reflection
    c.fill((30, 44, 78), jitter=3)
    c.disc(32, 32, 11, 11, (236, 232, 200)); c.disc(36, 29, 9, 9, (30, 44, 78))
    for _ in range(6):
        x, y = c.rng.randrange(4, 56), c.rng.randrange(4, 60)
        c.line(x, y, x + 6, y, (70, 90, 140))
    c.done()


def room_dragon(r):  # red-gold temple
    RED, GOLD = (168, 40, 36), (226, 176, 64)
    c = Cell(room_cell(r, FLOOR))
    slabs(c, (150, 44, 40), (90, 22, 22), n=2, jitter=8)
    c.done()
    c = Cell(room_cell(r, FLOOR2))
    slabs(c, (146, 42, 38), (90, 22, 22), n=2, jitter=8)
    for (x, y) in ((0, 0), (32, 0), (0, 32), (32, 32)):   # gold studs at the seams
        c.disc(x, y, 2.5, 2.5, GOLD)
    c.patches(3, 3, 6, (-10,))
    c.done()
    c = Cell(room_cell(r, WALL))
    c.fill(RED, jitter=4)
    c.rect(0, 0, CELL - 1, 7, (110, 26, 24)); c.rect(0, 8, CELL - 1, 10, GOLD)
    c.rect(0, CELL - 11, CELL - 1, CELL - 9, GOLD); c.rect(0, CELL - 8, CELL - 1, CELL - 1, (110, 26, 24))
    for row, y in enumerate(range(14, CELL - 14, 6)):     # dragon-scale frieze
        for x in range((row % 2) * 4, CELL, 8):
            c.d.arc([x - 4, y - 4, x + 4, y + 4], 0, 180, fill=(214, 150, 56))
    for x in range(4, CELL, 16):
        c.rect(x, 1, x + 3, 6, GOLD)
    c.done()
    c = Cell(room_cell(r, TOP))
    c.fill((86, 28, 26), jitter=3)
    for y in range(0, CELL, 8):
        c.line(0, y, CELL - 1, y, (60, 18, 18)); c.line(0, y + 1, CELL - 1, y + 1, (120, 44, 40))
    c.done()
    # red pillar with gold bands
    c = Cell(room_cell(r, DECOR_A))
    c.rect(22, 0, 41, BOTTOM, RED)
    c.rect(24, 0, 27, BOTTOM, (200, 72, 60)); c.rect(38, 0, 41, BOTTOM, (120, 26, 24))
    for y in (2, 40):
        c.rect(20, y, 43, y + 5, GOLD); c.line(20, y, 43, y, (252, 222, 120))
    c.rect(18, BOTTOM - 6, 45, BOTTOM, (120, 110, 100)); c.line(18, BOTTOM - 6, 45, BOTTOM - 6, (160, 150, 140))
    c.poly([(28, 20), (32, 14), (36, 20), (32, 26)], GOLD)
    c.outline(); c.done()
    # brazier
    c = Cell(room_cell(r, DECOR_B))
    c.line(22, BOTTOM, 28, 40, (110, 80, 30), 3); c.line(42, BOTTOM, 36, 40, (110, 80, 30), 3)
    c.line(32, BOTTOM, 32, 40, (110, 80, 30), 3)
    c.poly([(14, 30), (50, 30), (44, 42), (20, 42)], GOLD)
    c.line(14, 30, 50, 30, (252, 222, 120), 2); c.line(20, 41, 44, 41, (150, 104, 30), 2)
    flame(c, 32, 30, 26, 13)
    c.outline(); c.done()
    # gold incense burner
    c = Cell(room_cell(r, DECOR_C))
    c.disc(32, 44, 15, 10, GOLD); c.disc(28, 41, 6, 4, (252, 222, 120))
    c.rect(22, 50, 25, BOTTOM, (150, 104, 30)); c.rect(39, 50, 42, BOTTOM, (150, 104, 30))
    c.d.arc([14, 34, 22, 46], 90, 270, fill=(150, 104, 30), width=2)
    c.d.arc([42, 34, 50, 46], 270, 90, fill=(150, 104, 30), width=2)
    for x in (28, 32, 36):
        c.line(x, 34, x, 22, (120, 90, 60)); c.put(x, 21, (255, 120, 60))
    for y in range(4, 20, 3):
        c.put(32 + int(3 * math.sin(y * 0.6)), y, (200, 200, 210, 200))
    c.outline(); c.done()
    c = Cell(room_cell(r, ACCENT))   # pearl medallion
    slabs(c, (150, 44, 40), (90, 22, 22), n=1, jitter=4)
    c.disc(32, 32, 22, 22, GOLD); c.disc(32, 32, 19, 19, (120, 30, 28))
    c.disc(32, 32, 9, 9, (240, 236, 226)); c.disc(29, 29, 3, 3, (255, 255, 255))
    for k in range(12):
        a = k * math.tau / 12
        c.line(32 + math.cos(a) * 11, 32 + math.sin(a) * 11,
               32 + math.cos(a) * 18, 32 + math.sin(a) * 18, (252, 200, 90))
    c.done()


def room_snake(r):  # misty marsh
    c = Cell(room_cell(r, FLOOR))
    ground(c, (64, 72, 52), 5, (-8, 6),
           strokes=(30, [(84, 98, 62), (52, 60, 42)], 2, 5))
    for _ in range(4):   # puddles
        x, y = c.rng.randrange(6, 58), c.rng.randrange(6, 58)
        c.disc(x, y, c.rng.randint(5, 9), c.rng.randint(3, 5), (60, 84, 80))
        c.line(x - 3, y - 1, x + 2, y - 1, (110, 136, 124))
    c.done()
    c = Cell(room_cell(r, FLOOR2))   # murky water
    c.fill((46, 70, 66), jitter=3)
    c.patches(6, 6, 12, (-6, 5, 9))
    for _ in range(12):
        x, y = c.rng.randrange(CELL), c.rng.randrange(CELL)
        c.line(x, y, x + c.rng.randint(4, 8), y, (90, 120, 110))
    c.done()
    c = Cell(room_cell(r, WALL))   # tangled reed and dead-wood wall
    c.fill((40, 48, 40), jitter=4)
    for _ in range(28):
        x = c.rng.randrange(-4, 68)
        g = c.rng.choice([(96, 110, 64), (120, 126, 70), (74, 90, 54)])
        c.line(x, CELL - 1, x + c.rng.randint(-8, 8), c.rng.randint(0, 20), g, 2)
    for _ in range(3):
        y = c.rng.randrange(10, 50)
        c.line(-2, y, 66, y + c.rng.randint(-10, 10), (86, 70, 56), 4)
    c.rect(0, CELL - 6, CELL - 1, CELL - 1, (46, 66, 60))
    c.done()
    c = Cell(room_cell(r, TOP))
    c.fill((58, 70, 48), jitter=6); c.strokes(70, [(96, 110, 64), (74, 90, 54)], 3, 6)
    c.done()
    # reeds / cattails
    c = Cell(room_cell(r, DECOR_A))
    for i, (x, h) in enumerate(((18, 40), (26, 54), (34, 46), (42, 58), (48, 36))):
        c.line(x, BOTTOM, x + (i - 2), BOTTOM - h, (110, 130, 70), 2)
        if i % 2 == 1:
            c.disc(x + (i - 2), BOTTOM - h + 8, 2, 6, (110, 70, 44))
    for i in range(4):
        c.line(20 + i * 8, BOTTOM, 10 + i * 12, BOTTOM - 26, (86, 112, 60), 2)
    c.outline(); c.done()
    # water lily
    c = Cell(room_cell(r, DECOR_B))
    c.disc(32, 54, 24, 6, (60, 120, 66)); c.poly([(32, 54), (52, 48), (56, 54)], (0, 0, 0, 0))
    c.disc(30, 52, 18, 3, (80, 146, 80))
    for k in range(6):
        a = math.pi + k * math.pi / 5
        c.poly([(32, 48), (32 + math.cos(a) * 13, 48 + math.sin(a) * 15 - 2),
                (32 + math.cos(a + 0.3) * 8, 48 + math.sin(a + 0.3) * 8)], (236, 190, 214))
    c.disc(32, 44, 5, 5, (250, 226, 240)); c.disc(32, 44, 2, 2, (250, 220, 90))
    c.outline(); c.done()
    # dead stump with a coiled snake skin
    c = Cell(room_cell(r, DECOR_C))
    c.poly([(18, BOTTOM), (22, 24), (42, 24), (46, BOTTOM)], (92, 76, 60))
    c.disc(32, 24, 10, 3, (140, 120, 90)); c.ring(32, 24, 6, 2, (110, 92, 70))
    c.line(26, 30, 26, BOTTOM - 2, (70, 58, 46)); c.line(38, 34, 38, BOTTOM - 2, (70, 58, 46))
    c.line(22, 26, 12, 14, (92, 76, 60), 3)
    c.disc(32, 50, 14, 4, (96, 150, 84)); c.disc(32, 50, 9, 2, (64, 72, 52))
    c.outline(); c.done()
    c = Cell(room_cell(r, ACCENT))   # snake trail in mud
    ground(c, (64, 72, 52), 5, (-8, 6), strokes=(20, [(84, 98, 62)], 2, 5))
    pts = [(int(32 + 16 * math.sin(y * 0.18)), y) for y in range(0, CELL, 2)]
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        c.line(x0, y0, x1, y1, (44, 50, 36), 4)
        c.line(x0 + 2, y0, x1 + 2, y1, (92, 100, 72))
    c.done()


def room_horse(r):  # steppe
    c = Cell(room_cell(r, FLOOR))
    ground(c, (176, 156, 86), 5, (-9, 7),
           strokes=(90, [(200, 182, 104), (150, 132, 70), (214, 196, 120)], 3, 6, -0.4, 0.5))
    c.done()
    c = Cell(room_cell(r, FLOOR2))
    ground(c, (150, 150, 84), 5, (-9, 7),
           strokes=(90, [(170, 172, 98), (120, 128, 66), (190, 190, 116)], 3, 7, -0.4, 0.5))
    c.speckle(8, [(226, 120, 160), (240, 230, 120)], 2)
    c.done()
    c = Cell(room_cell(r, WALL))   # felt-covered palisade
    c.fill((210, 196, 168), jitter=3)
    for x in range(0, CELL, 16):
        c.line(x, 0, x, CELL - 1, (150, 120, 80), 2)
    for y in (14, 44):
        c.rect(0, y, CELL - 1, y + 5, (52, 90, 150))
        for x in range(0, CELL, 8):    # meander band
            c.rect(x + 2, y + 1, x + 4, y + 4, (220, 200, 120))
    c.line(0, 0, CELL - 1, 0, (120, 96, 66), 2)
    c.done()
    c = Cell(room_cell(r, TOP)); top_of(c, (180, 164, 134), (120, 96, 66)); c.done()
    # wind grass
    c = Cell(room_cell(r, DECOR_A))
    for i in range(9):
        x = 14 + i * 4
        c.line(x, BOTTOM, x + 14 + i % 3 * 3, BOTTOM - 22 - (i * 7) % 16,
               (196, 180, 100) if i % 2 else (166, 150, 80), 2)
    c.outline(); c.done()
    # banner on a pole
    c = Cell(room_cell(r, DECOR_B))
    c.rect(18, 2, 21, BOTTOM, (110, 80, 50))
    c.disc(19, 3, 3, 3, (220, 190, 80))
    c.poly([(22, 6), (54, 10), (48, 20), (56, 30), (22, 30)], (196, 52, 44))
    c.poly([(22, 6), (54, 10), (52, 13), (22, 10)], (226, 88, 70))
    c.disc(34, 19, 4, 4, (240, 210, 110))
    c.line(19, BOTTOM, 12, BOTTOM, (110, 80, 50), 2); c.line(21, BOTTOM, 28, BOTTOM, (110, 80, 50), 2)
    c.outline(); c.done()
    # stone cairn with blue scarf (ovoo)
    c = Cell(room_cell(r, DECOR_C))
    for (cx, cy, rx, ry) in ((32, 52, 18, 8), (30, 40, 13, 7), (33, 30, 9, 6), (32, 22, 6, 4)):
        c.disc(cx, cy, rx, ry, (136, 132, 124)); c.disc(cx - 2, cy - 2, rx - 4, ry - 3, (162, 158, 150))
    c.line(32, 18, 32, 4, (110, 80, 50), 2)
    c.line(32, 8, 46, 14, (70, 130, 210), 3)
    c.outline(); c.done()
    c = Cell(room_cell(r, ACCENT))   # bare earth with hoofprints
    ground(c, (150, 120, 80), 5, (-9, 7), strokes=(20, [(200, 182, 104)], 3, 6))
    for (x, y) in ((16, 14), (30, 28), (18, 44), (34, 58), (44, 10)):
        c.d.arc([x - 4, y - 4, x + 4, y + 4], 200, 340, fill=(96, 72, 48), width=2)
    c.done()


def room_goat(r):  # mountain ledge
    c = Cell(room_cell(r, FLOOR))
    ground(c, (122, 120, 116), 5, (-10, 8), specks=(70, [(96, 94, 92), (150, 148, 144)], 2))
    for _ in range(4):
        x, y = c.rng.randrange(CELL), c.rng.randrange(CELL)
        c.line(x, y, x + c.rng.randint(-12, 12), y + c.rng.randint(4, 12), (80, 78, 76))
    c.done()
    c = Cell(room_cell(r, FLOOR2))
    ground(c, (122, 120, 116), 5, (-10, 8), specks=(50, [(96, 94, 92), (150, 148, 144)], 2))
    for _ in range(4):
        x, y = c.rng.randrange(CELL), c.rng.randrange(CELL)
        c.disc(x, y, c.rng.randint(6, 11), c.rng.randint(4, 7), (228, 234, 242))
        c.disc(x - 1, y - 1, 4, 2, (248, 250, 255))
    c.done()
    c = Cell(room_cell(r, WALL))   # cliff face
    c.fill((106, 102, 98), jitter=6)
    for _ in range(7):
        y0 = c.rng.randrange(-4, CELL)
        pts = [(x, y0 + int(4 * math.sin(x * 0.2 + y0))) for x in range(0, CELL + 8, 8)]
        for (a, b), (cc, dd) in zip(pts, pts[1:]):
            c.line(a, b, cc, dd, (70, 66, 64), 2); c.line(a, b + 2, cc, dd + 2, (140, 136, 130))
    for _ in range(4):
        x = c.rng.randrange(CELL)
        c.line(x, c.rng.randrange(CELL), x + c.rng.randint(-4, 4), c.rng.randrange(CELL), (78, 74, 72))
    c.rect(0, 0, CELL - 1, 3, (230, 236, 244))
    c.done()
    c = Cell(room_cell(r, TOP))
    c.fill((214, 222, 232), jitter=4); c.speckle(30, [(190, 198, 212), (244, 248, 255)], 2)
    c.done()
    c = Cell(room_cell(r, DECOR_A)); rock(c, 32, 24, 16, (128, 124, 120)); c.disc(26, 30, 12, 4, (236, 240, 248)); c.outline(); c.done()
    c = Cell(room_cell(r, DECOR_B)); pine_tree(c, 32, snow=True); c.outline(); c.done()
    # prayer-stone cairn with horn
    c = Cell(room_cell(r, DECOR_C))
    for (cx, cy, rx, ry) in ((32, 54, 14, 6), (32, 44, 11, 5), (32, 35, 8, 4)):
        c.disc(cx, cy, rx, ry, (150, 146, 140)); c.disc(cx - 2, cy - 1, rx - 4, ry - 2, (176, 172, 166))
    c.d.arc([22, 12, 42, 32], 180, 360, fill=(220, 206, 170), width=4)
    c.d.arc([26, 18, 36, 28], 0, 180, fill=(220, 206, 170), width=3)
    c.outline(); c.done()
    c = Cell(room_cell(r, ACCENT))   # ledge edge: rock with a crack to the drop
    ground(c, (122, 120, 116), 5, (-10, 8), specks=(40, [(96, 94, 92)], 2))
    c.rect(0, 46, CELL - 1, CELL - 1, (40, 46, 60))
    for x in range(0, CELL, 4):
        c.line(x, 44 + (x * 7) % 5, x + 4, 44 + ((x + 4) * 7) % 5, (70, 66, 64), 2)
    c.speckle(10, [(200, 210, 230)])
    c.done()


def room_monkey(r):  # jungle ruins
    c = Cell(room_cell(r, FLOOR))
    slabs(c, (112, 118, 96), (56, 64, 48), n=2)
    c.patches(5, 4, 8, (-14,))
    c.speckle(30, [(84, 130, 64), (70, 112, 56)], 2)
    c.done()
    c = Cell(room_cell(r, FLOOR2))
    slabs(c, (112, 118, 96), (56, 64, 48), n=2)
    for _ in range(3):
        y = c.rng.randrange(CELL)
        pts = [(x, y + int(6 * math.sin(x * 0.15 + y))) for x in range(-4, CELL + 6, 4)]
        for (a, b), (cc, dd) in zip(pts, pts[1:]):
            c.line(a, b, cc, dd, (60, 110, 50), 2)
        for (a, b) in pts[::3]:
            c.disc(a, b - 2, 3, 2, (90, 156, 70))
    c.done()
    c = Cell(room_cell(r, WALL))   # carved ruin with vines
    bricks(c, (124, 128, 104), (60, 66, 50), bw=32, bh=21)
    c.ring(32, 32, 9, 9, (80, 86, 66), 2)
    c.d.arc([27, 27, 37, 37], 0, 270, fill=(80, 86, 66)); c.d.arc([30, 30, 34, 34], 90, 360, fill=(80, 86, 66))
    for x0 in (6, 50):
        for y in range(0, CELL, 2):
            c.put(x0 + int(3 * math.sin(y * 0.3)), y, (60, 120, 52))
            if y % 8 == 0:
                c.disc(x0 + int(3 * math.sin(y * 0.3)) + 2, y, 2, 2, (96, 168, 72))
    c.done()
    c = Cell(room_cell(r, TOP))
    c.fill((70, 110, 56), jitter=6); c.strokes(60, [(96, 160, 72), (50, 90, 44)], 3, 7)
    c.done()
    # vine-hung broken column
    c = Cell(room_cell(r, DECOR_A))
    c.rect(22, 14, 42, BOTTOM, (140, 144, 120))
    c.rect(24, 14, 27, BOTTOM, (168, 172, 148)); c.rect(38, 14, 42, BOTTOM, (106, 110, 90))
    c.poly([(22, 14), (30, 8), (36, 16), (42, 10), (42, 14)], (140, 144, 120))
    for x0 in (26, 36):
        for y in range(10, BOTTOM, 2):
            c.put(x0 + int(4 * math.sin(y * 0.25 + x0)), y, (60, 120, 52))
            if y % 7 == 0:
                c.disc(x0 + int(4 * math.sin(y * 0.25 + x0)) + 2, y, 2, 2, (96, 168, 72))
    c.rect(18, BOTTOM - 5, 46, BOTTOM, (118, 122, 100))
    c.outline(); c.done()
    # fruit pile (peaches and bananas)
    c = Cell(room_cell(r, DECOR_B))
    for (x, y) in ((22, 52), (34, 52), (46, 52), (28, 42), (40, 42), (34, 32)):
        c.disc(x, y, 7, 7, (240, 150, 110)); c.disc(x - 2, y - 2, 3, 3, (255, 200, 160))
        c.line(x, y - 7, x + 2, y - 10, (90, 130, 50), 2)
    c.d.arc([10, 26, 34, 50], 200, 300, fill=(240, 210, 70), width=4)
    c.outline(); c.done()
    # hanging vines
    c = Cell(room_cell(r, DECOR_C))
    for x0, ln in ((16, 52), (26, 60), (38, 46), (48, 58)):
        for y in range(0, ln):
            c.put(x0 + int(3 * math.sin(y * 0.2 + x0)), y, (54, 110, 48))
            c.put(x0 + 1 + int(3 * math.sin(y * 0.2 + x0)), y, (72, 130, 56))
            if y % 6 == 0:
                c.disc(x0 + int(3 * math.sin(y * 0.2 + x0)) + 3, y, 3, 2, (100, 172, 76))
    c.outline(); c.done()
    c = Cell(room_cell(r, ACCENT))   # carved face glyph tile
    slabs(c, (112, 118, 96), (56, 64, 48), n=1)
    c.d.rectangle([8, 8, 55, 55], outline=(70, 76, 58), width=2)
    prev = None
    for i in range(140):   # carved spiral
        a = i * 0.16
        rr = 2 + i * 0.13
        pt = (32 + math.cos(a) * rr, 32 + math.sin(a) * rr)
        if prev:
            c.line(prev[0], prev[1], pt[0], pt[1], (70, 76, 58), 2)
        prev = pt
    c.speckle(16, [(84, 130, 64)], 2)
    c.done()


def room_rooster(r):  # sunrise courtyard
    c = Cell(room_cell(r, FLOOR))
    slabs(c, (214, 170, 126), (150, 104, 76), n=2, jitter=8)
    c.done()
    c = Cell(room_cell(r, FLOOR2))
    ground(c, (196, 160, 112), 5, (-8, 8), specks=(50, [(236, 210, 140), (170, 130, 86)], 1))
    for _ in range(3):
        x, y = c.rng.randrange(8, 56), c.rng.randrange(8, 56)
        c.line(x, y, x + 6, y - 4, (240, 240, 236), 2); c.line(x + 1, y, x + 6, y - 3, (226, 90, 60))
    c.done()
    c = Cell(room_cell(r, WALL))   # picket fence against the dawn
    for y in range(CELL):
        t = y / (CELL - 1)
        col = mix((250, 170, 110), (255, 224, 150), t) if t > 0.5 else mix((180, 120, 170), (250, 170, 110), t * 2)
        c.line(0, y, CELL - 1, y, col)
    c.disc(32, 44, 14, 14, (255, 236, 160))
    for x in range(2, CELL, 10):
        c.rect(x, 10, x + 6, CELL - 1, (236, 226, 210))
        c.poly([(x, 10), (x + 3, 5), (x + 6, 10)], (236, 226, 210))
        c.line(x + 6, 10, x + 6, CELL - 1, (180, 164, 150))
    c.rect(0, 22, CELL - 1, 25, (210, 196, 180)); c.rect(0, 48, CELL - 1, 51, (210, 196, 180))
    c.done()
    c = Cell(room_cell(r, TOP)); top_of(c, (236, 226, 210), (180, 164, 150)); c.done()
    # sunflower
    c = Cell(room_cell(r, DECOR_A))
    c.line(32, BOTTOM, 32, 24, (80, 140, 60), 3)
    c.poly([(32, 44), (20, 36), (30, 40)], (90, 156, 66)); c.poly([(32, 50), (44, 42), (34, 46)], (90, 156, 66))
    for k in range(12):
        a = k * math.tau / 12
        c.disc(32 + math.cos(a) * 11, 16 + math.sin(a) * 11, 5, 5, (250, 204, 50))
    c.disc(32, 16, 8, 8, (120, 76, 40)); c.speckle(0, [])
    c.outline(); c.done()
    # weathervane rooster on a post
    c = Cell(room_cell(r, DECOR_B))
    c.rect(30, 26, 33, BOTTOM, (90, 80, 76))
    c.line(20, 28, 44, 28, (90, 80, 76), 2)
    c.disc(32, 16, 9, 6, (60, 56, 60))                                     # body
    c.poly([(38, 14), (46, 2), (48, 12), (42, 18)], (60, 56, 60))          # tail
    c.disc(25, 10, 4, 4, (60, 56, 60)); c.poly([(21, 9), (17, 11), (21, 12)], (230, 180, 60))
    c.rect(23, 4, 27, 6, (210, 60, 50))
    c.outline(); c.done()
    # chicken coop / feed basket
    c = Cell(room_cell(r, DECOR_C))
    c.poly([(10, 30), (32, 12), (54, 30)], (170, 70, 50))
    c.rect(14, 30, 50, BOTTOM, (200, 160, 110))
    c.rect(26, 40, 38, BOTTOM, (80, 56, 40)); c.disc(32, 40, 6, 6, (80, 56, 40))
    for x in range(16, 50, 6):
        c.line(x, 30, x, BOTTOM, (170, 130, 86))
    c.outline(); c.done()
    c = Cell(room_cell(r, ACCENT))   # sun emblem paving
    slabs(c, (214, 170, 126), (150, 104, 76), n=1, jitter=4)
    for k in range(16):
        a = k * math.tau / 16
        ln = 26 if k % 2 == 0 else 20
        c.line(32, 32, 32 + math.cos(a) * ln, 32 + math.sin(a) * ln, (240, 150, 60), 2)
    c.disc(32, 32, 11, 11, (250, 196, 80)); c.disc(30, 30, 5, 5, (255, 232, 150))
    c.done()


def room_dog(r):   # old shrine yard
    c = Cell(room_cell(r, FLOOR))   # raked gravel
    c.fill((176, 170, 156), jitter=6, block=1)
    for y in range(3, CELL, 6):
        for x in range(CELL):
            c.put(x, y + int(1.5 * math.sin(x * 0.2)), (150, 144, 132))
    c.done()
    c = Cell(room_cell(r, FLOOR2))  # mossy stepping path
    c.fill((176, 170, 156), jitter=6, block=1)
    for (x, y) in ((20, 14), (40, 32), (22, 52)):
        c.disc(x, y, 13, 9, (126, 124, 116)); c.disc(x - 2, y - 2, 9, 6, (148, 146, 138))
        c.disc(x + 5, y + 3, 4, 3, (96, 130, 70))
    c.done()
    c = Cell(room_cell(r, WALL))   # weathered shrine fence: dark wood, red posts, tile roof
    c.fill((84, 62, 48), jitter=3)
    for x in range(0, CELL, 8):
        c.line(x, 14, x, CELL - 1, (62, 44, 34))
    c.rect(0, 0, CELL - 1, 10, (60, 64, 76))
    for x in range(0, CELL, 6):
        c.rect(x + 1, 1, x + 4, 10, (80, 86, 100))
    c.rect(0, 11, CELL - 1, 13, (40, 40, 48))
    for x0 in (0, 30, 58):
        c.rect(x0, 14, x0 + 5, CELL - 1, (178, 48, 38)); c.line(x0 + 1, 14, x0 + 1, CELL - 1, (214, 90, 70))
    c.line(0, 30, CELL - 1, 36, (220, 210, 170), 2)          # shimenawa rope
    for x in (14, 44):
        c.poly([(x, 33), (x + 4, 33), (x + 2, 42)], (244, 244, 236))
    c.done()
    c = Cell(room_cell(r, TOP)); top_of(c, (70, 74, 88), (40, 40, 48)); c.done()
    # stone lantern
    c = Cell(room_cell(r, DECOR_A))
    S = (150, 148, 140)
    c.rect(22, BOTTOM - 6, 42, BOTTOM, S); c.rect(28, 34, 36, BOTTOM - 6, S)
    c.rect(20, 28, 44, 34, S); c.rect(24, 16, 40, 28, S)
    c.rect(28, 19, 36, 25, (255, 210, 110))
    c.poly([(14, 16), (32, 4), (50, 16)], (130, 128, 120)); c.rect(30, 0, 34, 5, S)
    c.disc(40, 10, 4, 2, (96, 130, 70))
    c.outline(); c.done()
    # kennel
    c = Cell(room_cell(r, DECOR_B))
    c.poly([(8, 30), (32, 12), (56, 30)], (150, 52, 40))
    c.poly([(8, 30), (32, 12), (32, 16), (12, 30)], (180, 80, 60))
    c.rect(12, 30, 52, BOTTOM, (156, 110, 70))
    for y in range(34, BOTTOM, 6):
        c.line(12, y, 52, y, (126, 86, 56))
    c.rect(24, 38, 40, BOTTOM, (40, 30, 26)); c.disc(32, 38, 8, 6, (40, 30, 26))
    c.rect(28, 24, 36, 28, (230, 210, 150))                    # name plate
    c.outline(); c.done()
    # red lantern on a post (hanging)
    c = Cell(room_cell(r, DECOR_C))
    c.rect(14, 4, 17, BOTTOM, (90, 62, 44)); c.line(14, 6, 38, 6, (90, 62, 44), 2)
    c.line(36, 6, 36, 14, (40, 30, 26))
    lantern_paper(c, 36, 26, 9, (210, 60, 44), glow=(255, 190, 110))
    c.outline(); c.done()
    c = Cell(room_cell(r, ACCENT))   # paw prints in the gravel
    c.fill((176, 170, 156), jitter=6, block=1)
    for (x, y) in ((18, 50), (30, 38), (20, 24), (34, 10), (46, 56)):
        c.disc(x, y, 4, 3, (120, 112, 100))
        for dx in (-4, 0, 4):
            c.disc(x + dx, y - 5, 1.5, 1.5, (120, 112, 100))
    c.done()


def room_pig(r):   # farm & feast
    c = Cell(room_cell(r, FLOOR))
    ground(c, (112, 88, 60), 5, (-9, 7),
           strokes=(40, [(206, 178, 96), (180, 150, 76)], 3, 6))
    for _ in range(3):
        x, y = c.rng.randrange(8, 56), c.rng.randrange(8, 56)
        c.disc(x, y, 7, 4, (86, 66, 46)); c.line(x - 3, y - 2, x + 2, y - 2, (130, 110, 84))
    c.done()
    c = Cell(room_cell(r, FLOOR2))   # feast cloth (checked)
    for y in range(CELL):
        for x in range(CELL):
            a, b = (x // 8) % 2, (y // 8) % 2
            col = (226, 222, 210) if a == b == 0 else (196, 60, 54) if a and b else (214, 136, 124)
            c.put(x, y, shade(col, c.rng.randint(-4, 4)))
    c.done()
    c = Cell(room_cell(r, WALL))   # pen fence, horizontal rails
    c.fill((150, 120, 80), jitter=3)
    for y0 in range(0, CELL, 16):
        d = c.rng.randint(-12, 12)
        b = shade((168, 124, 80), d)
        c.rect(0, y0 + 1, CELL - 1, y0 + 14, b)
        c.line(0, y0 + 1, CELL - 1, y0 + 1, shade(b, 16)); c.line(0, y0 + 14, CELL - 1, y0 + 14, shade(b, -24))
        for _ in range(3):
            gx = c.rng.randrange(CELL)
            c.line(gx, y0 + 5, gx + 10, y0 + 5, shade(b, -14))
    for x0 in (4, 36):
        c.rect(x0, 0, x0 + 7, CELL - 1, (120, 86, 56)); c.line(x0, 0, x0, CELL - 1, (150, 110, 74))
    c.strokes(20, [(220, 190, 100)], 3, 6, angle=-1.2, spread=0.6)
    c.done()
    c = Cell(room_cell(r, TOP)); top_of(c, (130, 96, 64), (90, 64, 44)); c.done()
    # trough
    c = Cell(room_cell(r, DECOR_A))
    c.poly([(6, 34), (58, 34), (52, BOTTOM - 6), (12, BOTTOM - 6)], (140, 100, 64))
    c.rect(8, 34, 56, 38, (112, 78, 50)); c.rect(10, 36, 54, 38, (200, 176, 110))
    c.rect(12, BOTTOM - 6, 16, BOTTOM, (110, 76, 48)); c.rect(48, BOTTOM - 6, 52, BOTTOM, (110, 76, 48))
    c.line(6, 44, 58, 44, (110, 76, 48))
    c.outline(); c.done()
    # cabbages
    c = Cell(room_cell(r, DECOR_B))
    for (x, y, rr) in ((20, 50, 11), (42, 50, 11), (31, 36, 11)):
        c.disc(x, y, rr, rr * 0.9, (110, 170, 80))
        c.disc(x, y, rr * 0.6, rr * 0.55, (170, 214, 120))
        c.line(x, y - rr * 0.6, x, y + rr * 0.5, (90, 140, 66))
        c.d.arc([x - rr, y - rr, x + rr, y + rr], 200, 340, fill=(70, 130, 56))
    c.outline(); c.done()
    # bamboo steamer stack with buns
    c = Cell(room_cell(r, DECOR_C))
    for i, y in enumerate((48, 36, 24)):
        c.rect(14, y, 50, y + 11, (206, 170, 110)); c.line(14, y, 50, y, (230, 200, 140))
        c.line(14, y + 11, 50, y + 11, (150, 116, 70))
        for x in range(18, 50, 6):
            c.line(x, y + 2, x, y + 9, (184, 148, 94))
    c.disc(32, 20, 18, 5, (176, 140, 90)); c.disc(32, 17, 5, 4, (200, 160, 100))
    for k, x in enumerate((24, 32, 40)):
        c.disc(x, 12 - (k % 2) * 2, 4, 3, (250, 244, 232))
    for y in range(2, 10, 2):
        c.put(30 + y % 3, y, (220, 220, 228))
    c.outline(); c.done()
    c = Cell(room_cell(r, ACCENT))   # mud wallow
    ground(c, (112, 88, 60), 5, (-9, 7))
    c.disc(32, 32, 26, 20, (84, 62, 42)); c.disc(32, 32, 20, 14, (100, 76, 52))
    c.disc(26, 28, 6, 3, (126, 104, 80))
    c.done()


def room_mochi(r):  # starry void library
    VOID = (24, 18, 48)

    def stars(c, n):
        for _ in range(n):
            x, y = c.rng.randrange(CELL), c.rng.randrange(CELL)
            b = c.rng.choice([(150, 150, 220), (210, 210, 255), (255, 240, 200)])
            c.put(x, y, b)
            if c.rng.random() < 0.15:
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    c.put(x + dx, y + dy, shade(b, -70))

    c = Cell(room_cell(r, FLOOR))
    c.fill(VOID, jitter=3); c.patches(5, 6, 12, (6, 10)); stars(c, 40)
    c.done()
    c = Cell(room_cell(r, FLOOR2))   # floating glass tile with faint rune
    c.fill(VOID, jitter=3)
    c.patches(6, 8, 14, (8, 14))            # nebula wisps
    stars(c, 45)
    c.d.arc([10, 10, 54, 54], 200, 260, fill=(90, 80, 170))   # a stray rune arc
    c.line(46, 18, 50, 14, (90, 80, 170))
    c.done()
    c = Cell(room_cell(r, WALL))   # bookshelf
    c.fill((60, 36, 40), jitter=2)
    for y0 in (2, 22, 42):
        x = 3
        while x < 60:
            w = c.rng.randint(3, 6)
            h = c.rng.randint(12, 17)
            col = c.rng.choice([(110, 50, 60), (60, 70, 130), (70, 110, 80), (150, 120, 60), (90, 60, 120)])
            c.rect(x, y0 + 18 - h, x + w - 1, y0 + 17, col)
            c.line(x, y0 + 18 - h, x, y0 + 17, shade(col, 30))
            c.put(x + w // 2, y0 + 20 - h + 2, (230, 200, 120))
            x += w + (1 if c.rng.random() < 0.8 else 4)
        c.rect(0, y0 + 18, CELL - 1, y0 + 19, (96, 62, 50))
    c.rect(0, 0, 1, CELL - 1, (96, 62, 50)); c.rect(CELL - 2, 0, CELL - 1, CELL - 1, (96, 62, 50))
    c.done()
    c = Cell(room_cell(r, TOP))
    c.fill((40, 26, 34), jitter=3); stars(c, 12)
    c.done()
    # floating books
    c = Cell(room_cell(r, DECOR_A))
    for (x, y, col, tilt) in ((18, 14, (110, 50, 60), 4), (40, 26, (60, 70, 130), -5), (24, 40, (150, 120, 60), 2)):
        c.poly([(x - 10, y + tilt), (x + 10, y - tilt), (x + 10, y - tilt + 7), (x - 10, y + tilt + 7)], col)
        c.poly([(x - 10, y + tilt), (x + 10, y - tilt), (x + 10, y - tilt + 2), (x - 10, y + tilt + 2)], (240, 230, 200))
    c.disc(32, BOTTOM - 2, 10, 2, (90, 80, 170))           # glow below them
    c.outline(); c.done()
    # rune stone (glowing obelisk)
    c = Cell(room_cell(r, DECOR_B))
    c.poly([(22, BOTTOM), (26, 10), (32, 4), (38, 10), (42, BOTTOM)], (46, 40, 70))
    c.poly([(22, BOTTOM), (26, 10), (32, 4), (32, BOTTOM)], (60, 54, 92))
    for i, y in enumerate((16, 28, 40)):
        c.line(28, y, 36, y + 4, (140, 220, 255)); c.line(36, y, 28, y + 4, (140, 220, 255))
        c.put(32, y - 2, (200, 240, 255))
    c.outline(); c.done()
    # candle stand with floating star
    c = Cell(room_cell(r, DECOR_C))
    c.rect(30, 24, 33, BOTTOM, (200, 170, 80)); c.rect(24, BOTTOM - 3, 39, BOTTOM, (200, 170, 80))
    c.rect(28, 16, 35, 24, (240, 232, 210)); flame(c, 31, 16, 10, 3)
    c.poly([(48, 6), (50, 11), (55, 11), (51, 14), (53, 19), (48, 16), (43, 19), (45, 14), (41, 11), (46, 11)],
           (255, 230, 120))
    c.outline(); c.done()
    c = Cell(room_cell(r, ACCENT))   # rune circle
    c.fill(VOID, jitter=3); stars(c, 15)
    c.ring(32, 32, 27, 27, (150, 130, 255), 2); c.ring(32, 32, 20, 20, (110, 96, 220))
    for k in range(8):
        a = k * math.tau / 8
        x, y = 32 + math.cos(a) * 23.5, 32 + math.sin(a) * 23.5
        c.line(x - 2, y - 2, x + 2, y + 2, (200, 190, 255)); c.line(x - 2, y + 2, x + 2, y - 2, (200, 190, 255))
    for k in range(4):     # two crossed squares: an eight-point star
        a0 = k * math.pi / 2 + math.pi / 4
        a1 = a0 + math.pi / 2
        for off in (0, math.pi / 4):
            c.line(32 + math.cos(a0 + off) * 18, 32 + math.sin(a0 + off) * 18,
                   32 + math.cos(a1 + off) * 18, 32 + math.sin(a1 + off) * 18, (170, 150, 255))
    c.disc(32, 32, 8, 5, (250, 220, 110)); c.disc(32, 32, 1.5, 4.5, (24, 18, 48))   # cat's eye
    c.done()


def room_hub(r):   # the hall of twelve doors
    MARBLE = (196, 190, 178)
    c = Cell(room_cell(r, FLOOR))   # marble with arcs of the great ring
    c.fill(MARBLE, jitter=3)
    c.patches(6, 5, 10, (-6, 5))
    for _ in range(4):
        x, y = c.rng.randrange(CELL), c.rng.randrange(CELL)
        c.line(x, y, x + c.rng.randint(-14, 14), y + c.rng.randint(-14, 14), (170, 164, 156))
    c.d.arc([-40, -40, 104, 104], 0, 360, fill=(150, 120, 70), width=2)
    c.d.arc([-28, -28, 92, 92], 0, 360, fill=(170, 140, 80))
    c.done()
    c = Cell(room_cell(r, FLOOR2))  # dark marble inlay
    c.fill((70, 72, 86), jitter=3)
    c.patches(6, 5, 10, (-6, 6))
    for _ in range(4):
        x, y = c.rng.randrange(CELL), c.rng.randrange(CELL)
        c.line(x, y, x + c.rng.randint(-14, 14), y + c.rng.randint(-14, 14), (110, 112, 128))
    c.d.rectangle([0, 0, CELL - 1, CELL - 1], outline=(170, 140, 80))
    c.done()
    c = Cell(room_cell(r, WALL))   # hall wall: dressed stone, gold string course
    bricks(c, (150, 144, 136), (80, 76, 76), bw=32, bh=16, jitter=8)
    c.rect(0, 0, CELL - 1, 5, (110, 104, 98)); c.rect(0, 6, CELL - 1, 7, (200, 160, 80))
    c.rect(0, CELL - 6, CELL - 1, CELL - 1, (110, 104, 98))
    c.done()
    c = Cell(room_cell(r, TOP)); top_of(c, (130, 124, 116), (80, 76, 76)); c.done()
    # tall brazier on a tripod
    c = Cell(room_cell(r, DECOR_A))
    c.line(32, 30, 22, BOTTOM, (170, 130, 60), 2); c.line(32, 30, 42, BOTTOM, (170, 130, 60), 2)
    c.line(32, 30, 32, BOTTOM, (200, 160, 80), 2)
    c.poly([(20, 22), (44, 22), (38, 32), (26, 32)], (210, 170, 80))
    c.line(20, 22, 44, 22, (250, 220, 130), 2)
    flame(c, 32, 22, 20, 10)
    c.outline(); c.done()
    # zodiac banner on a stand
    c = Cell(room_cell(r, DECOR_B))
    c.rect(30, 2, 33, BOTTOM, (110, 80, 50)); c.rect(16, 4, 47, 6, (110, 80, 50))
    c.rect(18, 7, 45, 46, (60, 40, 100))
    c.poly([(18, 46), (31, 54), (45, 46)], (60, 40, 100))
    c.ring(31, 26, 10, 10, (230, 190, 90), 2)
    for k in range(12):
        a = k * math.tau / 12
        c.put(31 + math.cos(a) * 7, 26 + math.sin(a) * 7, (230, 190, 90))
    c.rect(26, BOTTOM - 2, 37, BOTTOM, (110, 80, 50))
    c.outline(); c.done()
    # column
    c = Cell(room_cell(r, DECOR_C))
    c.rect(22, 6, 41, BOTTOM, (206, 200, 190))
    for x in range(24, 41, 4):
        c.line(x, 10, x, BOTTOM - 6, (170, 164, 156))
    c.rect(18, 2, 45, 7, (220, 214, 204)); c.rect(18, BOTTOM - 5, 45, BOTTOM, (220, 214, 204))
    c.line(18, 7, 45, 7, (200, 160, 80))
    c.outline(); c.done()
    # zodiac wheel medallion (draw it as one big flat quad at the hall's centre)
    c = Cell(room_cell(r, ACCENT))
    c.fill((70, 72, 86), jitter=2)
    c.disc(32, 32, 30, 30, (200, 160, 80)); c.disc(32, 32, 27, 27, (60, 46, 96))
    c.ring(32, 32, 18, 18, (200, 160, 80))
    for k in range(12):
        a = k * math.tau / 12 - math.pi / 2
        c.line(32 + math.cos(a) * 18, 32 + math.sin(a) * 18,
               32 + math.cos(a) * 27, 32 + math.sin(a) * 27, (200, 160, 80))
        am = a + math.pi / 12
        c.disc(32 + math.cos(am) * 22.5, 32 + math.sin(am) * 22.5, 2, 2, ROOM_ACCENT[k])
    c.disc(32, 32, 8, 8, (200, 160, 80)); c.disc(32, 32, 5, 5, (240, 220, 150))
    c.done()


# Each animal's signature colour: door lacquer, wheel gems, emblem plate.
ROOM_ACCENT = [
    (150, 120, 90),    # Rat      grain brown
    (150, 70, 50),     # Ox       barn red
    (220, 140, 40),    # Tiger    orange
    (170, 190, 230),   # Rabbit   moon blue
    (210, 50, 40),     # Dragon   red
    (70, 130, 90),     # Snake    marsh green
    (200, 170, 80),    # Horse    steppe gold
    (150, 160, 180),   # Goat     slate
    (90, 160, 70),     # Monkey   jungle green
    (240, 150, 70),    # Rooster  dawn orange
    (170, 60, 50),     # Dog      shrine red
    (230, 150, 150),   # Pig      pink
    (130, 100, 220),   # Mochi    violet
]


# =============================================================================
# EMBLEMS — one small silhouette per animal, drawn into a 30x30 box
# =============================================================================

def emblem(c, animal, ox, oy, col, eye):
    """Draw the animal's glyph with its top-left at (ox, oy), 30x30."""
    def D(cx, cy, rx, ry, cc=col):
        c.disc(ox + cx, oy + cy, rx, ry, cc)

    def P(pts, cc=col):
        c.poly([(ox + x, oy + y) for x, y in pts], cc)

    def L(x0, y0, x1, y1, w=2, cc=col):
        c.line(ox + x0, oy + y0, ox + x1, oy + y1, cc, w)

    def E(x, y):
        c.rect(ox + x, oy + y, ox + x + 1, oy + y + 1, eye)

    if animal == 0:      # Rat: round ears, pointed face, tail
        c.d.arc([ox + 17, oy + 17, ox + 29, oy + 29], 300, 150, fill=col, width=2)  # tail
        D(7, 7, 5, 5); D(21, 7, 5, 5); D(14, 14, 8, 7); P([(7, 15), (21, 15), (14, 26)])
        D(7, 7, 2, 2, eye); D(21, 7, 2, 2, eye)
        E(10, 13); E(17, 13); D(14, 25, 1.5, 1.5, eye)
        L(6, 20, 11, 21, 1, eye); L(22, 20, 17, 21, 1, eye)
    elif animal == 1:    # Ox: head with wide horns
        P([(2, 6), (8, 12), (6, 4)]); P([(28, 6), (22, 12), (24, 4)])
        L(3, 6, 10, 11, 3); L(27, 6, 20, 11, 3)
        D(15, 15, 8, 8); D(15, 23, 7, 5); E(11, 14); E(18, 14)
        D(12, 24, 1.5, 1.5, eye); D(18, 24, 1.5, 1.5, eye)
    elif animal == 2:    # Tiger: round head, ears, 王 stripes
        D(6, 6, 4, 4); D(24, 6, 4, 4); D(15, 16, 12, 11)
        L(10, 6, 20, 6, 1, eye); L(10, 9, 20, 9, 1, eye); L(15, 5, 15, 9, 1, eye)
        E(9, 15); E(20, 15); L(3, 18, 7, 19, 1, eye); L(23, 19, 27, 18, 1, eye)
        P([(13, 21), (17, 21), (15, 24)], eye)
    elif animal == 3:    # Rabbit: long ears
        D(10, 8, 3, 9); D(20, 8, 3, 9); D(15, 21, 9, 8)
        E(11, 20); E(18, 20); D(15, 25, 1.5, 1, eye)
    elif animal == 4:    # Dragon: S body with spines, horned head
        # profile head facing left: long snout, open jaw, swept horns, mane
        P([(1, 12), (10, 8), (17, 5), (24, 8), (27, 16), (24, 24), (16, 22), (10, 18), (2, 18)])
        P([(4, 20), (14, 20), (20, 26), (10, 25)])                    # lower jaw
        L(17, 6, 28, 0, 3); L(22, 8, 30, 5, 2)                         # horns
        for k in range(4):                                             # mane spikes
            P([(25, 10 + k * 4), (30, 12 + k * 4), (25, 14 + k * 4)])
        L(2, 18, 13, 18, 1, eye)                                       # mouth line
        c.d.arc([ox - 4, oy + 16, ox + 8, oy + 30], 180, 300, fill=col, width=1)  # whisker
        D(15, 10, 2, 1.5, eye); D(3, 13, 1, 1, eye)
    elif animal == 5:    # Snake: coil + raised head
        c.ring(ox + 14, oy + 20, 10, 7, col, 4)
        c.ring(ox + 14, oy + 20, 4, 3, col, 3)
        L(22, 16, 24, 6, 4); D(24, 5, 4, 3); E(25, 4)
        L(27, 6, 30, 7, 1, eye)
    elif animal == 6:    # Horse: profile head with mane
        P([(8, 4), (16, 2), (22, 8), (28, 22), (24, 27), (18, 22), (12, 26), (6, 26)])
        P([(8, 4), (6, 0), (11, 3)])
        for k in range(5):
            P([(8 - k, 6 + k * 4), (3 - k, 9 + k * 4), (8 - k, 10 + k * 4)])
        E(17, 9); D(25, 23, 1, 1, eye)
    elif animal == 7:    # Goat: curled horns, beard
        for s in (-1, 1):   # horns: up, out, curling down
            pts = [(15 + s * 3, 8), (15 + s * 6, 2), (15 + s * 11, 1), (15 + s * 14, 5),
                   (15 + s * 13, 10), (15 + s * 10, 11)]
            for a, b in zip(pts, pts[1:]):
                L(a[0], a[1], b[0], b[1], 3)
        D(15, 15, 6, 8); P([(10, 18), (20, 18), (15, 26)])
        P([(12, 24), (18, 24), (15, 30)])                              # beard
        P([(9, 12), (2, 15), (9, 16)]); P([(21, 12), (28, 15), (21, 16)])  # ears
        L(11, 13, 13, 13, 1, eye); L(17, 13, 19, 13, 1, eye)           # goat's bar pupils
    elif animal == 8:    # Monkey: big ears, heart-shaped face mask
        D(4, 15, 4, 5); D(26, 15, 4, 5); D(15, 14, 11, 12)
        D(11, 13, 4, 4, eye); D(19, 13, 4, 4, eye); D(15, 20, 6, 4, eye)
        E(10, 12); E(19, 12)
        c.put(ox + 11, oy + 13, col); c.put(ox + 20, oy + 13, col)
        L(13, 21, 17, 21, 1, col)
    elif animal == 9:    # Rooster: body, comb, tail
        for k, (x, y) in enumerate(((4, 3), (7, 1), (10, 2))):        # comb
            D(x, y, 2, 2)
        D(8, 8, 4, 4); P([(5, 9), (12, 6), (16, 14), (10, 18)])        # head + neck
        P([(4, 7), (0, 9), (4, 10)])                                   # beak
        D(5, 13, 1.5, 2.5)                                             # wattle
        D(15, 19, 9, 6)                                                # body
        for k in range(3):                                             # sickle tail
            c.d.arc([ox + 14 + k * 2, oy + 2 + k * 3, ox + 30, oy + 22 + k], 250, 70, fill=col, width=3)
        L(12, 24, 11, 29, 2); L(17, 24, 18, 29, 2)
        L(9, 29, 13, 29, 1); L(16, 29, 20, 29, 1)
        E(8, 7); c.d.arc([ox + 9, oy + 15, ox + 21, oy + 23], 20, 160, fill=eye)  # wing line
    elif animal == 10:   # Dog: floppy ears
        D(15, 14, 9, 9); D(6, 14, 4, 8); D(24, 14, 4, 8); D(15, 22, 6, 5)
        E(11, 12); E(18, 12); D(15, 19, 2.5, 2, eye); L(15, 21, 15, 24, 1, eye)
    elif animal == 11:   # Pig: round face, snout, triangular ears
        P([(4, 2), (12, 6), (6, 12)]); P([(26, 2), (18, 6), (24, 12)])
        D(15, 16, 12, 11); D(15, 20, 5, 4, mix(col, eye, 0.35))
        D(13, 20, 1, 1.5, eye); D(17, 20, 1, 1.5, eye); E(9, 13); E(20, 13)
    elif animal == 12:   # Mochi: cat head, star between the ears
        P([(4, 2), (11, 9), (4, 14)]); P([(26, 2), (19, 9), (26, 14)])
        D(15, 17, 11, 10)
        D(10, 15, 2.5, 3, eye); D(20, 15, 2.5, 3, eye)
        c.put(ox + 10, oy + 15, col); c.put(ox + 20, oy + 15, col)
        P([(13, 20), (17, 20), (15, 22)], eye)
        for s in (-1, 1):
            L(15 + s * 4, 22, 15 + s * 13, 20, 1, eye); L(15 + s * 4, 23, 15 + s * 13, 25, 1, eye)
        P([(15, 0), (16, 3), (19, 3), (16, 5), (17, 8), (15, 6), (13, 8), (14, 5), (11, 3), (14, 3)],
          (255, 236, 140))


# =============================================================================
# DOORS
# =============================================================================

def door(animal, state):
    c = Cell(door_cell(animal, state))
    c.rng = random.Random(9100 + animal)   # same wood grain for all three states
    accent = ROOM_ACCENT[animal]
    # stone frame (the hall wall around the door)
    bricks(c, (150, 144, 136), (80, 76, 76), bw=32, bh=16, jitter=8)
    c.rect(0, 0, CELL - 1, 5, (110, 104, 98)); c.rect(0, 6, CELL - 1, 7, (200, 160, 80))
    # arched door leaf
    leaf = mix(accent, (60, 40, 30), 0.45)
    c.rect(8, 22, 55, CELL - 1, (60, 50, 46))
    c.disc(32, 22, 24, 16, (60, 50, 46))
    c.rect(10, 22, 53, CELL - 1, leaf)
    c.disc(32, 22, 22, 14, leaf)
    for x in range(12, 53, 7):     # planks
        c.line(x, 14 if abs(x - 32) < 16 else 20, x, CELL - 1, shade(leaf, -22))
    c.line(32, 9, 32, CELL - 1, (40, 32, 28), 2)    # the two leaves meet
    for y in (26, 52):              # iron straps with studs
        c.rect(10, y, 53, y + 2, (70, 66, 70))
        for x in range(13, 53, 8):
            c.put(x, y + 1, (170, 170, 176))
    # emblem plate
    plate = (226, 190, 96) if state == 2 else (56, 44, 40)
    c.disc(32, 34, 17, 17, (40, 32, 28)); c.disc(32, 34, 16, 16, plate)
    c.ring(32, 34, 16, 16, (200, 160, 80) if state != 1 else (120, 110, 100), 2)
    if state == 2:
        emblem(c, animal, 17, 19, (96, 60, 24), (240, 220, 160))
    else:
        emblem(c, animal, 17, 19, mix(accent, (255, 255, 255), 0.35), (40, 30, 26))
    if state == 1:   # sealed: dim, crossed chains, red paper seal
        c.multiply((140, 140, 158))
        # two sagging chains, above and below the emblem (which stays readable)
        for (yl, sag) in ((14, 4), (55, 3)):
            n = 14
            for i in range(n + 1):
                t = i / n
                x = 6 + 52 * t
                y = yl + sag * math.sin(t * math.pi)
                if i % 2:
                    c.disc(x, y, 2.5, 2, (70, 70, 78)); c.ring(x, y, 2.5, 2, (160, 160, 170))
                else:
                    c.ring(x, y, 2, 3, (130, 130, 140), 2)
        c.rect(27, 55, 37, 63, (60, 56, 62)); c.d.rectangle([27, 55, 37, 63], outline=(24, 22, 26))  # padlock
        c.d.arc([28, 49, 36, 59], 180, 360, fill=(170, 170, 180), width=2)
        c.rect(31, 58, 32, 60, (20, 18, 20))
        # red paper seal across the seam, top
        c.rect(27, 2, 37, 22, (232, 220, 186)); c.d.rectangle([27, 2, 37, 22], outline=(150, 40, 30))
        c.disc(32, 11, 4, 4, (196, 40, 30))
        c.line(30, 11, 34, 11, (250, 200, 180)); c.line(32, 9, 32, 13, (250, 200, 180))
        c.line(29, 17, 35, 17, (60, 40, 40)); c.line(29, 19, 35, 19, (60, 40, 40))
    elif state == 2:  # cleared: gold trim and a gold mark above
        c.d.arc([8, 6, 56, 38], 180, 360, fill=(240, 200, 90), width=2)
        c.line(10, 22, 10, CELL - 1, (240, 200, 90), 2); c.line(53, 22, 53, CELL - 1, (240, 200, 90), 2)
        c.disc(32, 10, 6, 6, (255, 220, 110)); c.ring(32, 10, 6, 6, (150, 100, 30))
        c.line(29, 10, 31, 13, (120, 70, 20), 2); c.line(31, 13, 36, 7, (120, 70, 20), 2)
        for (x, y) in ((14, 30), (50, 30), (20, 58), (44, 58)):
            c.put(x, y, (255, 250, 210)); c.put(x - 1, y, (240, 200, 90)); c.put(x + 1, y, (240, 200, 90))
            c.put(x, y - 1, (240, 200, 90)); c.put(x, y + 1, (240, 200, 90))
    c.done()


# --- build the sheet ----------------------------------------------------------

ROOM_BUILDERS = [room_rat, room_ox, room_tiger, room_rabbit, room_dragon, room_snake,
                 room_horse, room_goat, room_monkey, room_rooster, room_dog, room_pig,
                 room_mochi, room_hub]
for r, build in enumerate(ROOM_BUILDERS):
    build(r)
for a in range(13):
    for s in range(3):
        door(a, s)

sheet.save("art/zodiac_rooms.png", optimize=True)
print("wrote art/zodiac_rooms.png (%dx%d, %d cells of %dpx)" % (W, H, COLS * ROWS, CELL))


# --- preview (contact sheet + fake top-down mocks), not part of the build ------

def preview(out_dir):
    import os
    os.makedirs(out_dir, exist_ok=True)
    S = 2
    # contact sheet on a checker background, with room labels
    cs = Image.new("RGBA", (W * S + 90, H * S), (40, 40, 48, 255))
    chk = Image.new("RGBA", (W, H))
    cd = ImageDraw.Draw(chk)
    for y in range(0, H, 8):
        for x in range(0, W, 8):
            cd.rectangle([x, y, x + 7, y + 7],
                         fill=(78, 78, 92, 255) if (x // 8 + y // 8) % 2 else (64, 64, 76, 255))
    chk.alpha_composite(sheet)
    cs.paste(chk.resize((W * S, H * S), Image.NEAREST), (90, 0))
    d = ImageDraw.Draw(cs)
    for r in range(14):
        y = (r // 2) * CELL * S + 4 + (r % 2) * 14
        d.text((4, y), ("L:" if r % 2 == 0 else "R:") + ROOM_NAMES[r], fill=(255, 255, 255, 255))
    for s, nm in enumerate(("open", "sealed", "cleared")):
        d.text((4, (7 + s) * CELL * S + 4), "doors " + nm, fill=(255, 255, 255, 255))
    cs.save(os.path.join(out_dir, "contact_sheet.png"))

    def tile(i):
        return sheet.crop(((i % COLS) * CELL, (i // COLS) * CELL,
                           (i % COLS) * CELL + CELL, (i // COLS) * CELL + CELL))

    def mock_room(room, n=9, light=(1, 1, 1)):
        """Fake 3/4 top-down: floor grid, a wall storey across the back, decor."""
        rng = random.Random(room)
        T = 48                                   # on-screen cell size (scaled down)
        im = Image.new("RGBA", (n * T, (n + 1) * T), (0, 0, 0, 255))
        for z in range(n):
            for x in range(n):
                if x in (0, n - 1) or z in (0, n - 1):
                    t = tile(room_cell(room, TOP))
                else:
                    k = rng.random()
                    t = tile(room_cell(room, ACCENT if (x, z) == (n // 2, n // 2) else
                                       FLOOR2 if k < 0.2 else FLOOR))
                    t = t.rotate(90 * rng.randrange(4))
                im.paste(t.resize((T, T), Image.NEAREST), (x * T, (z + 1) * T))
        for x in range(n):                        # back wall face, one storey
            im.paste(tile(room_cell(room, WALL)).resize((T, T), Image.NEAREST), (x * T, T))
            im.paste(tile(room_cell(room, TOP)).resize((T, T // 2), Image.NEAREST), (x * T, T // 2))
        spots = [(2, 3), (6, 3), (3, 6), (6, 6), (2, 7), (5, 2), (7, 5)]
        for i, (x, z) in enumerate(spots):
            t = tile(room_cell(room, DECOR_A + i % 3)).resize((T, T), Image.NEAREST)
            im.alpha_composite(t, (x * T, (z + 1) * T - T // 2))
        # mood: multiply by the room light
        px = im.load()
        for y in range(im.size[1]):
            for x in range(im.size[0]):
                p = px[x, y]
                px[x, y] = (int(p[0] * light[0]), int(p[1] * light[1]), int(p[2] * light[2]), 255)
        return im

    def mock_hub():
        T = 40
        n = 13
        im = Image.new("RGBA", (n * T, n * T), (20, 20, 26, 255))
        rng = random.Random(99)
        cx = cy = n / 2
        for z in range(n):
            for x in range(n):
                dist = math.hypot(x + 0.5 - cx, z + 0.5 - cy)
                if dist < 5.2:
                    t = tile(room_cell(13, FLOOR2 if dist < 1.8 or 3.6 < dist < 4.3 else FLOOR))
                    im.paste(t.rotate(90 * rng.randrange(4)).resize((T, T), Image.NEAREST), (x * T, z * T))
        med = tile(room_cell(13, ACCENT)).resize((T * 3, T * 3), Image.NEAREST)
        im.alpha_composite(med, (int((cx - 1.5) * T), int((cy - 1.5) * T)))
        for a in range(13):
            ang = -math.pi / 2 + a * math.tau / 13
            x = cx + math.cos(ang) * 5.6 - 0.5
            y = cy + math.sin(ang) * 5.6 - 0.5
            st = 2 if a < 3 else (1 if a == 12 else 0)
            im.alpha_composite(tile(door_cell(a, st)).resize((T, T), Image.NEAREST), (int(x * T), int(y * T)))
        return im

    from_header = {0: (0.80, 0.70, 0.56), 4: (1.0, 0.86, 0.72), 12: (0.72, 0.70, 1.0)}  # = light[] in zodiac_rooms.h
    mocks = [mock_room(r, light=from_header[r]) for r in (0, 4, 12)]
    hub = mock_hub()
    w = sum(m.size[0] for m in mocks) + 20 * 3 + hub.size[0]
    sheet_im = Image.new("RGBA", (w, max(max(m.size[1] for m in mocks), hub.size[1])), (12, 12, 16, 255))
    x = 0
    for m in mocks + [hub]:
        sheet_im.paste(m, (x, 0)); x += m.size[0] + 20
    sheet_im.save(os.path.join(out_dir, "mock_rooms.png"))
    # doors at game scale, larger
    doors = Image.new("RGBA", (13 * 70, 3 * 70), (20, 20, 26, 255))
    for s in range(3):
        for a in range(13):
            doors.alpha_composite(tile(door_cell(a, s)), (a * 70 + 3, s * 70 + 3))
    doors.resize((doors.size[0] * 2, doors.size[1] * 2), Image.NEAREST).save(os.path.join(out_dir, "doors.png"))
    print("preview written to", out_dir)


if len(sys.argv) > 2 and sys.argv[1] == "--preview":
    preview(sys.argv[2])
