#!/usr/bin/env python3
"""gen_zodiac_rooms.py — generates art/zodiac_rooms.png, the ZODIAC room atlas.

Art direction: ancient Greece. Every arena is a sanctuary (marble, terracotta,
black-figure pottery, meander borders, bronze braziers, olive and cypress).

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
# ROOMS — every arena is a Greek sanctuary: marble, terracotta, black-figure
# pottery, meander borders, bronze braziers, olive and cypress.
# =============================================================================

MARBLE = (214, 206, 190)
CREAM = (226, 216, 194)
TERRA = (190, 98, 52)
BLACK = (30, 24, 22)
BRONZE = (176, 118, 52)
BRONZE_HI = (226, 176, 96)
GOLD = (226, 184, 80)
OLIVE = (112, 128, 70)
OLIVE_HI = (150, 164, 104)
CYPRESS = (38, 70, 46)

# 8x5 meander (Greek key) unit, repeated along a band
MEANDER = ["######..",
           "#....#..",
           "#.##.#..",
           "#..#.#..",
           "####.###"]


def meander(c, y, fg, bg, x0=0, x1=CELL, scale=1):
    """A key band 7*scale tall: a rule, the key, a rule."""
    h = (len(MEANDER) + 4) * scale
    c.rect(x0, y, x1 - 1, y + h - 1, bg)
    c.rect(x0, y, x1 - 1, y + scale - 1, fg)
    c.rect(x0, y + h - scale, x1 - 1, y + h - 1, fg)
    for x in range(x0, x1):
        for k, row in enumerate(MEANDER):
            if row[((x - x0) // scale) % 8] == "#":
                for s in range(scale):
                    c.put(x, y + (2 + k) * scale + s, fg)
    return h


def meander_v(c, x, fg, bg, y0=0, y1=CELL):
    c.rect(x, y0, x + 8, y1 - 1, bg)
    c.line(x, y0, x, y1 - 1, fg); c.line(x + 8, y0, x + 8, y1 - 1, fg)
    for y in range(y0, y1):
        for k, row in enumerate(MEANDER):
            if row[(y - y0) % 8] == "#":
                c.put(x + 2 + k, y, fg)


def veins(c, n, col):
    for _ in range(n):
        x, y = c.rng.uniform(0, CELL), c.rng.uniform(0, CELL)
        a = c.rng.uniform(0, math.tau)
        for _ in range(c.rng.randint(14, 34)):
            a += c.rng.uniform(-0.5, 0.5)
            x, y = x + math.cos(a), y + math.sin(a)
            c.put(x % CELL, y % CELL, col)


def marble(c, base, n=2, vein=None, seam=None):
    """Calm veined marble slabs (low contrast: characters stay readable)."""
    c.fill(base, jitter=2)
    s = CELL // n
    for sy in range(n):
        for sx in range(n):
            d = c.rng.randint(-5, 5)
            c.rect(sx * s, sy * s, (sx + 1) * s - 1, (sy + 1) * s - 1, shade(base, d))
    veins(c, 5, vein or shade(base, -22))
    seam = seam or shade(base, -34)
    for k in range(0, CELL, s):
        c.line(0, k, CELL - 1, k, seam); c.line(k, 0, k, CELL - 1, seam)
        c.line(0, k + 1, CELL - 1, k + 1, shade(base, 10)); c.line(k + 1, 0, k + 1, CELL - 1, shade(base, 10))


def tesserae(c, colors, size=4, jitter=6):
    """Mosaic ground: small square stones with thin grout."""
    grout = shade(colors[0], -40)
    c.fill(grout)
    for y in range(0, CELL, size):
        for x in range(0, CELL, size):
            col = shade(c.rng.choice(colors), c.rng.randint(-jitter, jitter))
            c.rect(x, y, x + size - 2, y + size - 2, col)


def earth(c, base, specks):
    c.fill(base, jitter=3)
    c.patches(8, 4, 9, (-6, 5))
    c.speckle(40, specks)


def tile_floor(c, base, seam):
    """Terracotta floor tiles, 16 px squares."""
    c.fill(seam)
    for y in range(0, CELL, 16):
        for x in range(0, CELL, 16):
            b = shade(base, c.rng.randint(-8, 8))
            c.rect(x + 1, y + 1, x + 14, y + 14, b)
            c.line(x + 1, y + 1, x + 14, y + 1, shade(b, 10))
            for _ in range(4):
                c.put(c.rng.randint(x + 2, x + 13), c.rng.randint(y + 2, y + 13), shade(b, -10))


def flutes(c, x0, x1, y0, y1, base):
    c.rect(x0, y0, x1, y1, base)
    c.rect(x0, y0, x0 + 1, y1, shade(base, 18))
    c.rect(x1 - 2, y0, x1, y1, shade(base, -30))
    for x in range(x0 + 3, x1 - 2, 3):
        c.line(x, y0, x, y1, shade(base, -16))


# --- Greek walls ---------------------------------------------------------------

def wall_colonnade(c, stone, back, frieze_fg, frieze_bg, vines=False):
    c.fill(back, jitter=2)
    c.patches(4, 4, 8, (-6,))
    for x0 in (6, 38):                                   # two fluted columns per tile
        flutes(c, x0, x0 + 19, 14, CELL - 7, stone)
        c.rect(x0 - 3, 12, x0 + 22, 14, shade(stone, 12))    # echinus / capital
    c.rect(0, 0, CELL - 1, 11, shade(stone, -6))         # architrave
    meander(c, 2, frieze_fg, frieze_bg)
    c.rect(0, CELL - 6, CELL - 1, CELL - 1, shade(stone, -10))   # stylobate
    c.line(0, CELL - 6, CELL - 1, CELL - 6, shade(stone, 14))
    if vines:
        for x0 in (8, 42):
            for y in range(16, CELL - 8, 5):
                xx = x0 + int(6 * math.sin(y * 0.35))
                c.disc(xx, y, 2.5, 2, (70, 112, 52)); c.put(xx + 1, y - 1, (110, 150, 70))


def wall_ashlar(c, stone, mortar, fg, bg):
    bricks(c, stone, mortar, bw=32, bh=13, jitter=6, bevel=10)
    c.rect(0, 0, CELL - 1, 3, shade(stone, -18))
    meander(c, 4, fg, bg)
    c.rect(0, CELL - 5, CELL - 1, CELL - 1, shade(stone, -22))


def wall_blackfigure(c, animal, clay=TERRA, ink=BLACK):
    """Terracotta frieze like a pot band: key band, animal silhouette, tongues."""
    c.fill(clay, jitter=2)
    c.rect(0, 0, CELL - 1, 3, ink)
    meander(c, 4, ink, clay)
    c.rect(0, 13, CELL - 1, 13, ink)
    emblem(c, animal, 17, 18, ink, clay)
    c.rect(0, 50, CELL - 1, 50, ink)
    for x in range(0, CELL, 8):                          # tongue pattern
        c.poly([(x, 51), (x + 7, 51), (x + 4, 58)], ink)
    c.rect(0, 59, CELL - 1, CELL - 1, ink)


def wall_fresco(c, plaster, band, sky, figure):
    """Minoan fresco: plaster, red dado, running spirals, a painted beast."""
    c.fill(plaster, jitter=2)
    c.rect(0, 0, CELL - 1, 7, band)
    for x in range(4, CELL, 12):                         # running spiral
        c.ring(x, 4, 3, 2, (232, 220, 190)); c.put(x + 3, 4, (232, 220, 190))
    c.rect(0, 8, CELL - 1, 44, sky)
    c.d.arc([-10, 26, 30, 60], 180, 360, fill=shade(sky, -30), width=2)   # hills
    c.d.arc([30, 30, 74, 62], 180, 360, fill=shade(sky, -30), width=2)
    figure(c)
    c.rect(0, 45, CELL - 1, 47, BLACK)
    c.rect(0, 48, CELL - 1, CELL - 1, band)
    for x in range(2, CELL, 10):
        c.d.rectangle([x, 51, x + 6, 59], outline=(232, 220, 190))


def wall_rock(c, base):
    c.fill(base, jitter=4)
    c.patches(10, 4, 10, (-14, -8, 8))
    for _ in range(7):
        x, y = c.rng.randrange(CELL), c.rng.randrange(CELL)
        c.line(x, y, x + c.rng.randint(-10, 10), y + c.rng.randint(4, 12), shade(base, -30))
    c.rect(0, CELL - 4, CELL - 1, CELL - 1, shade(base, -26))


def wall_scrolls(c):
    c.fill((58, 36, 26))
    meander(c, 0, (200, 160, 80), (58, 36, 26))
    for row, y in enumerate(range(10, CELL - 4, 13)):
        for x in range(2, CELL, 12):
            c.rect(x, y, x + 9, y + 10, (26, 16, 14))
            for k in range(c.rng.randint(2, 4)):          # scroll ends
                sx, sy = x + 2 + (k % 2) * 4, y + 3 + (k // 2) * 4
                c.disc(sx + 1, sy + 1, 2, 2, (226, 210, 168)); c.put(sx + 1, sy + 1, (150, 120, 80))
        c.rect(0, y + 11, CELL - 1, y + 12, (96, 62, 40))


def wall_top(c, base):
    c.fill(base, jitter=3)
    veins(c, 2, shade(base, -16))
    for k in (0, CELL - 1):
        c.line(0, k, CELL - 1, k, shade(base, -40)); c.line(k, 0, k, CELL - 1, shade(base, -40))
    c.rect(3, 3, CELL - 4, 5, shade(base, -14))


# --- Greek props (billboards standing on the cell's bottom) ---------------------

def p_column(c, stone=MARBLE, broken=False, vines=False, ionic=False):
    top = 26 if broken else 8
    flutes(c, 23, 40, top, BOTTOM - 6, stone)
    if broken:
        c.poly([(23, top), (28, top - 5), (33, top - 1), (37, top - 6), (40, top)], stone)
    else:
        c.rect(18, 2, 45, 5, shade(stone, 10))           # abacus
        c.disc(32, 7, 12, 3, shade(stone, -6))           # echinus
        if ionic:
            c.ring(19, 7, 4, 4, shade(stone, -40), 2); c.ring(44, 7, 4, 4, shade(stone, -40), 2)
    c.rect(19, BOTTOM - 6, 44, BOTTOM, shade(stone, -12))
    c.line(19, BOTTOM - 6, 44, BOTTOM - 6, shade(stone, 12))
    if broken:
        c.rect(44, BOTTOM - 6, 56, BOTTOM, shade(stone, -18))   # a fallen drum
        c.disc(50, BOTTOM - 7, 6, 2, shade(stone, 6))
    if vines:
        for y in range(top + 2, BOTTOM - 4, 4):
            x = 31 + int(9 * math.sin(y * 0.3))
            c.disc(x, y, 3, 2, (66, 110, 48)); c.put(x + 1, y - 1, (120, 160, 70))
    c.outline(); c.done()


def p_amphora(c, clay=TERRA, ink=BLACK, animal=None, cx=32):
    c.rect(cx - 4, 8, cx + 3, 18, clay)                  # neck
    c.rect(cx - 7, 6, cx + 6, 9, clay)                   # lip
    c.disc(cx, 34, 15, 17, clay)                         # belly
    c.poly([(cx - 8, 46), (cx + 7, 46), (cx + 3, 56), (cx - 4, 56)], clay)
    c.rect(cx - 7, 56, cx + 6, BOTTOM, ink)              # foot
    c.d.arc([cx - 13, 10, cx - 3, 26], 90, 270, fill=rgba(ink), width=2)   # handles
    c.d.arc([cx + 2, 10, cx + 12, 26], 270, 90, fill=rgba(ink), width=2)
    c.rect(cx - 13, 22, cx + 12, 23, ink)
    if animal is not None:
        emblem(c, animal, cx - 15, 24, ink, clay)
    else:
        for x in range(cx - 12, cx + 12, 4):
            c.rect(x, 25, x + 1, 30, ink)
    c.rect(cx - 13, 44, cx + 12, 45, ink)
    c.disc(cx - 7, 30, 2, 5, shade(clay, 30))            # sheen
    c.outline(); c.done()


def p_pithos(c, clay=(176, 104, 62)):
    c.disc(32, 38, 22, 22, clay)
    c.rect(22, 8, 41, 18, clay); c.rect(19, 6, 44, 10, shade(clay, 14))
    for y in (24, 34, 44):                               # rope bands
        for x in range(12, 53, 4):
            c.disc(x, y, 1.5, 1.5, shade(clay, -34))
    c.rect(18, BOTTOM - 3, 45, BOTTOM, shade(clay, -40))
    c.disc(22, 30, 3, 8, shade(clay, 24))
    c.outline(); c.done()


def p_brazier(c, bronze=BRONZE, fire=True, tall=False):
    y0 = 18 if tall else 30
    for x in (22, 32, 42):                               # tripod legs with lion feet
        c.line(32, y0 + 8, x, BOTTOM - 2, shade(bronze, -30), 2)
        c.disc(x, BOTTOM - 1, 2, 1.5, shade(bronze, -30))
    c.poly([(14, y0), (50, y0), (44, y0 + 10), (20, y0 + 10)], bronze)
    c.line(14, y0, 50, y0, BRONZE_HI, 2)
    for x in range(18, 47, 6):
        c.put(x, y0 + 5, BRONZE_HI)
    if fire:
        flame(c, 32, y0, 22 if tall else 24, 12)
    c.outline(); c.done()


def p_olive(c):
    trunk = (110, 92, 70)
    c.poly([(28, BOTTOM), (36, BOTTOM), (34, 40), (40, 30), (36, 28), (31, 38), (26, 28), (24, 30), (30, 42)], trunk)
    c.line(30, 44, 33, 56, shade(trunk, -24), 2)
    for (x, y, rx, ry) in ((20, 22, 13, 9), (42, 20, 14, 10), (31, 12, 14, 9), (14, 32, 8, 6), (50, 30, 8, 6)):
        c.disc(x, y, rx, ry, OLIVE)
        for _ in range(16):
            c.put(x + c.rng.randint(-rx + 2, rx - 2), y + c.rng.randint(-ry + 2, ry - 2),
                  c.rng.choice((OLIVE_HI, (176, 184, 140), shade(OLIVE, -20))))
    for _ in range(5):
        c.put(c.rng.randint(12, 52), c.rng.randint(10, 32), (40, 44, 40))   # olives
    c.outline(); c.done()


def p_cypress(c, dark=CYPRESS):
    c.rect(30, BOTTOM - 6, 33, BOTTOM, (92, 66, 46))
    c.poly([(32, 1), (22, 30), (24, 50), (32, BOTTOM - 5), (40, 50), (42, 30)], dark)
    c.poly([(32, 1), (22, 30), (24, 50), (32, BOTTOM - 5)], shade(dark, 16))
    for _ in range(18):
        c.put(c.rng.randint(25, 39), c.rng.randint(10, 52), shade(dark, c.rng.choice((-14, 26))))
    c.outline(); c.done()


def p_laurel(c):
    c.rect(30, 46, 33, BOTTOM, (100, 76, 52))
    c.disc(32, 34, 18, 16, (58, 100, 56))
    for _ in range(40):
        x, y = 32 + c.rng.randint(-15, 15), 34 + c.rng.randint(-13, 13)
        if (x - 32) ** 2 / 225 + (y - 34) ** 2 / 169 < 1:
            c.disc(x, y, 2, 1, c.rng.choice(((84, 132, 70), (40, 78, 44))))
    c.outline(); c.done()


def p_altar(c, stone=MARBLE, fire=True, horns=False):
    c.rect(14, 34, 49, BOTTOM, stone)
    c.rect(12, 30, 51, 35, shade(stone, 12))
    c.rect(12, BOTTOM - 4, 51, BOTTOM, shade(stone, -16))
    c.rect(18, 40, 45, 52, shade(stone, -10))
    meander(c, 41, shade(stone, -60), shade(stone, -10), 19, 45)
    if horns:                                            # Minoan horns of consecration
        c.poly([(14, 30), (16, 14), (22, 22), (26, 30)], (226, 216, 194))
        c.poly([(38, 30), (42, 22), (48, 14), (50, 30)], (226, 216, 194))
        c.rect(14, 26, 50, 30, (226, 216, 194))
    elif fire:
        flame(c, 32, 30, 22, 11)
    c.outline(); c.done()


def p_herm(c, stone=MARBLE, beard=(90, 80, 70)):
    c.rect(25, 24, 38, BOTTOM - 4, stone)
    c.rect(22, BOTTOM - 4, 41, BOTTOM, shade(stone, -14))
    c.disc(31, 14, 8, 10, stone)
    c.disc(31, 20, 6, 5, beard)
    c.rect(28, 13, 29, 14, BLACK); c.rect(33, 13, 34, 14, BLACK)
    c.rect(23, 26, 40, 28, shade(stone, -18))            # shoulder blocks
    c.outline(); c.done()


def p_basin(c, stone=MARBLE, water=(70, 140, 170)):
    c.disc(32, 42, 24, 9, stone)
    c.rect(26, 44, 37, BOTTOM, shade(stone, -14))
    c.rect(20, BOTTOM - 3, 43, BOTTOM, shade(stone, -24))
    c.disc(32, 41, 19, 6, water); c.disc(26, 40, 6, 2, shade(water, 50))
    for y in range(10, 36, 4):                           # the sacred spring trickling
        c.put(32 + int(2 * math.sin(y)), y, (150, 210, 230))
    c.outline(); c.done()


def p_tripod(c):
    """Pythia's tall bronze tripod with a cauldron and laurel smoke."""
    for x in (20, 32, 44):
        c.line(32, 26, x, BOTTOM, shade(BRONZE, -24), 2)
    c.disc(32, 22, 14, 8, BRONZE); c.line(18, 18, 46, 18, BRONZE_HI, 2)
    c.ring(20, 12, 4, 4, BRONZE, 2); c.ring(44, 12, 4, 4, BRONZE, 2)
    for y in range(2, 16, 2):
        c.put(32 + int(3 * math.sin(y * 0.7)), y, (210, 220, 210, 200))
    c.outline(); c.done()


def p_krater(c, clay=TERRA, animal=None):
    c.poly([(10, 14), (54, 14), (46, 44), (18, 44)], clay)
    c.rect(8, 12, 55, 15, BLACK)
    c.rect(28, 44, 35, 54, BLACK); c.rect(22, 54, 41, BOTTOM, BLACK)
    c.d.arc([4, 18, 16, 32], 90, 270, fill=rgba(BLACK), width=2)
    c.d.arc([48, 18, 60, 32], 270, 90, fill=rgba(BLACK), width=2)
    if animal is not None:
        emblem(c, animal, 17, 15, BLACK, clay)
    c.outline(); c.done()


def p_shelf(c):
    c.rect(10, 4, 53, BOTTOM, (88, 56, 36))
    for y in range(8, BOTTOM - 6, 12):
        c.rect(13, y, 50, y + 9, (30, 18, 14))
        for x in range(15, 49, 5):
            if c.rng.random() < 0.8:
                c.disc(x + 1, y + 6, 2, 2, (226, 210, 168)); c.put(x + 1, y + 6, (150, 120, 80))
    c.rect(8, 2, 55, 5, (120, 80, 50))
    c.outline(); c.done()


def p_turnpost(c):
    """Hippodrome turning post: three bronze-capped cones on a plinth."""
    c.rect(10, BOTTOM - 8, 53, BOTTOM, MARBLE)
    c.line(10, BOTTOM - 8, 53, BOTTOM - 8, shade(MARBLE, 14))
    for x in (18, 32, 46):
        c.poly([(x - 6, BOTTOM - 8), (x, 8 if x == 32 else 16), (x + 6, BOTTOM - 8)], (200, 190, 170))
        c.poly([(x - 2, 20 if x == 32 else 26), (x, 8 if x == 32 else 16), (x + 2, 20 if x == 32 else 26)], BRONZE_HI)
    c.outline(); c.done()


def accent_medallion(c, animal, ground, ring=BLACK, clay=TERRA):
    """Flat floor medallion: a black-figure tondo of the room's animal."""
    c.disc(32, 32, 27, 27, ring); c.disc(32, 32, 25, 25, clay)
    for k in range(24):                                  # dotted rim
        a = k * math.tau / 24
        c.put(32 + math.cos(a) * 23, 32 + math.sin(a) * 23, ring)
    emblem(c, animal, 17, 17, ring, clay)


def room(r, floor, floor2, wall, top, props, accent):
    for slot, fn in ((FLOOR, floor), (FLOOR2, floor2), (WALL, wall), (TOP, top), (ACCENT, accent)):
        c = Cell(room_cell(r, slot)); fn(c); c.done()
    for k, fn in enumerate(props):
        c = Cell(room_cell(r, DECOR_A + k)); fn(c)


def build_rooms():
    MB, MB_DARK = MARBLE, (150, 144, 136)

    def mosaic_border(colors, fg, bg):
        """Floor variant: the same mosaic with a muted key band (stays calm)."""
        def f(c):
            tesserae(c, colors)
            muted = mix(fg, colors[0], 0.55)
            meander(c, 0, muted, colors[0]); meander(c, CELL - 9, muted, colors[0])
        return f

    def acc(animal, ground_fn, clay=TERRA, ring=BLACK):
        def f(c):
            ground_fn(c); accent_medallion(c, animal, None, ring, clay)
        return f

    # 0 Rat — granary storeroom with pithoi
    fl = lambda c: tile_floor(c, (150, 96, 64), (96, 62, 44))
    room(0, fl, lambda c: (fl(c), c.patches(4, 3, 7, (-14,))),
         lambda c: wall_ashlar(c, (150, 120, 92), (84, 64, 50), (60, 40, 30), (170, 100, 60)),
         lambda c: wall_top(c, (120, 96, 74)),
         [p_pithos, lambda c: p_amphora(c, animal=0), lambda c: p_pithos(c, (150, 92, 58))],
         acc(0, fl))
    # 1 Ox — Cretan bull court
    fl = lambda c: marble(c, (222, 210, 186))
    def bull(c):
        emblem(c, 1, 17, 12, (40, 30, 26), (226, 216, 194))
    room(1, fl, mosaic_border([(200, 160, 110), (214, 180, 130)], (130, 40, 30), (214, 180, 130)),
         lambda c: wall_fresco(c, (226, 214, 190), (150, 44, 34), (120, 170, 200), bull),
         lambda c: wall_top(c, (200, 190, 170)),
         [lambda c: p_column(c, (176, 52, 40)), lambda c: p_altar(c, horns=True), p_olive],
         acc(1, fl, clay=(196, 110, 60)))
    # 2 Tiger — Bronze Age hunting fresco
    fl = lambda c: earth(c, (176, 150, 112), [(150, 126, 92), (196, 172, 130)])
    def hunt(c):
        emblem(c, 2, 17, 12, (200, 110, 30), BLACK)
        for x in (4, 50):
            c.line(x, 40, x + 8, 14, BLACK, 2)            # spears
    room(2, fl, lambda c: (fl(c), c.speckle(20, [(120, 110, 80)], 2)),
         lambda c: wall_fresco(c, (224, 206, 170), (120, 60, 30), (200, 180, 120), hunt),
         lambda c: wall_top(c, (170, 150, 120)),
         [p_cypress, lambda c: p_column(c, broken=True), p_brazier],
         acc(2, fl, clay=(214, 130, 50)))
    # 3 Rabbit — moonlit garden of Artemis
    fl = lambda c: earth(c, (70, 92, 64), [(90, 116, 80), (56, 76, 52), (200, 200, 220)])
    room(3, fl, lambda c: marble(c, (180, 186, 196)),
         lambda c: wall_colonnade(c, (210, 214, 224), (60, 70, 96), (210, 214, 224), (90, 100, 130)),
         lambda c: wall_top(c, (170, 176, 190)),
         [p_cypress, p_laurel, lambda c: p_herm(c, (220, 224, 232))],
         acc(3, lambda c: marble(c, (180, 186, 196)), clay=(200, 206, 226), ring=(40, 50, 80)))
    # 4 Dragon — temple with bronze braziers and a dragon mosaic
    tess = [(150, 52, 40), (140, 48, 38), (158, 58, 44)]
    fl = lambda c: tesserae(c, tess)
    room(4, fl, mosaic_border(tess, BLACK, (190, 110, 60)),
         lambda c: wall_blackfigure(c, 4),
         lambda c: wall_top(c, (130, 60, 40)),
         [lambda c: p_brazier(c, tall=True), p_column, lambda c: p_amphora(c, animal=4)],
         acc(4, fl))
    # 5 Snake — oracle cave with a sacred spring
    fl = lambda c: earth(c, (104, 108, 100), [(88, 92, 86), (124, 128, 118)])
    room(5, fl, lambda c: (fl(c), c.patches(4, 4, 8, (-10,)), c.disc(20, 40, 8, 4, (70, 120, 130))),
         lambda c: wall_rock(c, (96, 98, 92)),
         lambda c: wall_top(c, (86, 88, 82)),
         [p_basin, p_tripod, p_laurel],
         acc(5, fl, clay=(120, 150, 110)))
    # 6 Horse — hippodrome
    fl = lambda c: earth(c, (210, 186, 140), [(190, 166, 120), (226, 204, 160)])
    room(6, fl, lambda c: (fl(c), c.strokes(14, [(186, 160, 116)], 4, 10, 0, 0.3)),
         lambda c: wall_ashlar(c, (210, 196, 170), (150, 136, 110), (120, 60, 30), (220, 200, 160)),
         lambda c: wall_top(c, (196, 180, 150)),
         [p_turnpost, lambda c: p_amphora(c, animal=6), p_olive],
         acc(6, fl))
    # 7 Goat — mountain shrine to Pan
    fl = lambda c: earth(c, (122, 130, 96), [(150, 150, 140), (100, 110, 80), (170, 170, 160)])
    room(7, fl, lambda c: (fl(c), c.disc(30, 30, 10, 6, (150, 150, 144)), c.disc(28, 28, 6, 3, (170, 170, 164))),
         lambda c: wall_rock(c, (150, 150, 146)),
         lambda c: wall_top(c, (140, 140, 136)),
         [lambda c: p_altar(c), lambda c: p_cypress(c, (50, 84, 56)), lambda c: p_herm(c, beard=(60, 50, 40))],
         acc(7, fl))
    # 8 Monkey — ruined palaestra with vines
    fl = lambda c: (marble(c, (200, 194, 176)), c.patches(5, 3, 7, (-12,)), c.speckle(30, [(90, 120, 60)]))
    room(8, fl, lambda c: (earth(c, (150, 140, 100), [(90, 120, 60)])),
         lambda c: wall_colonnade(c, (200, 194, 178), (90, 100, 70), (60, 50, 40), (200, 194, 178), vines=True),
         lambda c: wall_top(c, (170, 166, 150)),
         [lambda c: p_column(c, broken=True, vines=True), p_olive, lambda c: p_column(c, vines=True)],
         acc(8, fl))
    # 9 Rooster — dawn colonnade
    fl = lambda c: marble(c, (230, 210, 186), vein=(214, 176, 150))
    room(9, fl, mosaic_border([(220, 170, 120), (230, 186, 140)], (150, 60, 30), (230, 186, 140)),
         lambda c: wall_colonnade(c, (236, 220, 196), (190, 120, 90), (150, 60, 30), (236, 200, 160)),
         lambda c: wall_top(c, (220, 200, 176)),
         [lambda c: p_column(c, (236, 220, 196), ionic=True), p_brazier, lambda c: p_amphora(c, animal=9)],
         acc(9, fl))
    # 10 Dog — Cerberus gate
    fl = lambda c: marble(c, (110, 106, 108), seam=(70, 66, 70))
    room(10, fl, lambda c: (fl(c), c.patches(4, 4, 8, (-10,))),
         lambda c: wall_ashlar(c, (104, 98, 100), (56, 52, 56), (180, 60, 40), (50, 44, 46)),
         lambda c: wall_top(c, (90, 86, 88)),
         [lambda c: p_brazier(c, tall=True), lambda c: p_column(c, (130, 124, 124)), lambda c: p_herm(c, (140, 134, 134))],
         acc(10, fl))
    # 11 Pig — feast hall with amphorae
    tess = [(200, 170, 130), (190, 160, 120), (210, 180, 140)]
    room(11, lambda c: tesserae(c, tess), mosaic_border(tess, (140, 60, 30), (210, 180, 140)),
         lambda c: wall_blackfigure(c, 11),
         lambda c: wall_top(c, (150, 90, 56)),
         [lambda c: p_amphora(c, animal=11), lambda c: p_krater(c, animal=11), p_pithos],
         acc(11, lambda c: tesserae(c, tess)))
    # 12 Mochi — starlit library of scrolls
    def starry(c):
        marble(c, (54, 50, 76), vein=(80, 76, 110), seam=(36, 32, 54))
        for _ in range(6):
            c.put(c.rng.randrange(CELL), c.rng.randrange(CELL), (230, 220, 160))
    room(12, starry, mosaic_border([(50, 44, 80), (60, 54, 92)], (200, 170, 90), (50, 44, 80)),
         wall_scrolls, lambda c: wall_top(c, (70, 48, 36)),
         [p_shelf, lambda c: p_column(c, (120, 116, 150), ionic=True), lambda c: p_brazier(c, (140, 110, 170))],
         acc(12, starry, clay=(110, 90, 170), ring=(24, 18, 48)))
    # 13 Hub — circular tholos / agora
    def hub_floor(c):
        marble(c, (220, 212, 196), n=1)
        c.d.arc([-40, -40, 104, 104], 0, 360, fill=(170, 130, 80), width=2)
        c.d.arc([-28, -28, 92, 92], 0, 360, fill=(190, 160, 110))

    def hub_floor2(c):   # slightly darker marble with a small terracotta rosette inlay
        marble(c, (204, 194, 176), n=1)
        c.disc(32, 32, 7, 7, (186, 120, 80)); c.disc(32, 32, 4, 4, (214, 200, 180))
        for k in range(8):
            a = k * math.tau / 8
            c.disc(32 + math.cos(a) * 11, 32 + math.sin(a) * 11, 2, 2, (186, 120, 80))

    def hub_wheel(c):
        tesserae(c, [(176, 100, 60), (168, 94, 56)], jitter=4)
        c.disc(32, 32, 30, 30, BLACK); c.disc(32, 32, 28, 28, TERRA)
        c.ring(32, 32, 18, 18, BLACK)
        for k in range(12):
            a = k * math.tau / 12 - math.pi / 2
            c.line(32 + math.cos(a) * 18, 32 + math.sin(a) * 18,
                   32 + math.cos(a) * 28, 32 + math.sin(a) * 28, BLACK)
            am = a + math.pi / 12
            c.disc(32 + math.cos(am) * 23, 32 + math.sin(am) * 23, 2, 2, ROOM_ACCENT[k])
        c.disc(32, 32, 9, 9, BLACK); c.disc(32, 32, 6, 6, GOLD)

    room(13, hub_floor, hub_floor2,
         lambda c: wall_colonnade(c, (224, 216, 200), (120, 70, 50), BLACK, TERRA),
         lambda c: wall_top(c, (200, 192, 176)),
         [lambda c: p_brazier(c, tall=True), p_olive, lambda c: p_column(c, ionic=True)],
         hub_wheel)


# Each animal's signature colour: wheel gems, door emblem plate.
ROOM_ACCENT = [
    (176, 128, 80),    # Rat      grain
    (170, 50, 40),     # Ox       Cretan red
    (220, 140, 40),    # Tiger    ochre
    (176, 190, 226),   # Rabbit   moon silver
    (200, 50, 36),     # Dragon   red
    (70, 140, 110),    # Snake    spring green
    (210, 176, 90),    # Horse    sand gold
    (150, 160, 170),   # Goat     mountain grey
    (100, 150, 70),    # Monkey   vine green
    (240, 150, 70),    # Rooster  dawn
    (120, 60, 50),     # Dog      underworld
    (220, 150, 140),   # Pig      wine rose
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
# DOORS — temple doors in a marble frame with a black-figure emblem panel
# =============================================================================

def door(animal, state):
    c = Cell(door_cell(animal, state))
    c.rng = random.Random(9100 + animal)   # same marble for all three states
    accent = ROOM_ACCENT[animal]
    # marble wall + pediment-topped frame
    c.fill((224, 216, 200), jitter=2)
    veins(c, 3, (200, 192, 176))
    meander(c, 0, BLACK, TERRA)
    c.poly([(4, 22), (32, 10), (59, 22)], (214, 206, 190))        # pediment
    c.line(4, 22, 32, 10, (150, 140, 124)); c.line(32, 10, 59, 22, (150, 140, 124))
    c.rect(4, 22, 59, 24, (170, 160, 144))
    c.rect(6, 25, 13, CELL - 1, (206, 198, 182)); c.rect(50, 25, 57, CELL - 1, (206, 198, 182))   # jambs
    c.line(13, 25, 13, CELL - 1, (150, 140, 124)); c.line(50, 25, 50, CELL - 1, (150, 140, 124))
    # bronze-studded wooden leaves
    leaf = mix(accent, (70, 44, 30), 0.55)
    c.rect(14, 25, 49, CELL - 1, leaf)
    c.line(31, 25, 31, CELL - 1, (36, 24, 18), 2)
    for (x0, x1) in ((16, 29), (34, 47)):
        for (y0, y1) in ((27, 40), (52, 62)):
            c.d.rectangle([x0, y0, x1, y1], outline=rgba(shade(leaf, -26)))
    for x in (17, 28, 35, 46):
        for y in (44, 50):
            c.put(x, y, BRONZE_HI)
    # black-figure emblem panel on terracotta
    plate = GOLD if state == 2 else TERRA
    c.disc(32, 16 + 18, 15, 15, BLACK); c.disc(32, 34, 13, 13, plate)
    sub = Image.new("RGBA", (30, 30), (0, 0, 0, 0))
    tmp = Cell.__new__(Cell)
    tmp.im = sub; tmp.px = sub.load(); tmp.d = ImageDraw.Draw(sub); tmp.rng = c.rng
    emblem(tmp, animal, 0, 0, BLACK, plate)
    c.im.alpha_composite(sub.resize((22, 22), Image.NEAREST), (21, 23))
    c.px = c.im.load(); c.d = ImageDraw.Draw(c.im)
    if state == 1:   # sealed: dim, bronze bars, red wax seal
        c.multiply((150, 146, 156))
        for y in (30, 46):
            c.rect(8, y, 55, y + 3, BRONZE); c.line(8, y, 55, y, BRONZE_HI)
            for x in (10, 53):
                c.disc(x, y + 1.5, 2.5, 2.5, shade(BRONZE, -30))
        c.line(31, 38, 31, 56, (190, 170, 120))                   # cord
        c.disc(31, 56, 5, 5, (170, 30, 26)); c.disc(31, 56, 3, 3, (210, 60, 46))
        c.put(30, 55, (240, 140, 120))
    elif state == 2:  # cleared: a golden laurel wreath around the emblem
        for k in range(18):
            a = k * math.tau / 18
            if abs(a - math.pi / 2) < 0.5:
                continue                                          # wreath opens at the bottom
            x, y = 32 + math.cos(a) * 16, 34 + math.sin(a) * 16
            c.disc(x, y, 2.5, 1.5, (110, 150, 60)); c.put(x, y - 1, (240, 210, 110))
        c.disc(32, 51, 2, 2, (200, 40, 30))                       # ribbon
        c.line(4, 22, 32, 10, GOLD, 2); c.line(32, 10, 59, 22, GOLD, 2)
    c.done()


# --- build the sheet ----------------------------------------------------------

build_rooms()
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
