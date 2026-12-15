// sprites.cpp — see sprites.h. Pixel art, painted by code.
#include "sprites.h"
#include "zodiac_sprites.h"
#include "hero_sprites.h"
#include "fx_sprites.h"
#include "ambient_sprites.h"
#include "mochi_boss_sprites.h"
#include "rng.h"

#include <algorithm>
#include <cmath>

namespace cv {

namespace {

struct Color {
    uint8_t r = 0, g = 0, b = 0, a = 0;
};
const Color CLEAR = {0, 0, 0, 0};
const Color INK = {28, 22, 34, 255};       // outline, eyes

Color rgb(int r, int g, int b, int a = 255) {
    return {static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b),
            static_cast<uint8_t>(a)};
}

// Scale a colour's brightness by pct percent (100 = unchanged).
Color shade(Color c, int pct) {
    auto f = [pct](int v) { int x = v * pct / 100; return x > 255 ? 255 : (x < 0 ? 0 : x); };
    return rgb(f(c.r), f(c.g), f(c.b), c.a);
}

Color mixc(Color a, Color b, int pctB) {
    auto f = [pctB](int x, int y) { return x + (y - x) * pctB / 100; };
    return rgb(f(a.r, b.r), f(a.g, b.g), f(a.b, b.b), f(a.a, b.a));
}

struct Canvas {
    int w, h;
    std::vector<Color> px;
    Canvas(int width, int height) : w(width), h(height), px(static_cast<size_t>(width) * height) {}

    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
    Color get(int x, int y) const { return in(x, y) ? px[y * w + x] : CLEAR; }
    void set(int x, int y, Color c) { if (in(x, y)) px[y * w + x] = c; }
    bool solid(int x, int y) const { return get(x, y).a != 0; }

    void rect(int x0, int y0, int x1, int y1, Color c) {
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) set(x, y, c);
    }
    void ellipse(float cx, float cy, float rx, float ry, Color c) {
        for (int y = static_cast<int>(cy - ry - 1); y <= static_cast<int>(cy + ry + 1); ++y)
            for (int x = static_cast<int>(cx - rx - 1); x <= static_cast<int>(cx + rx + 1); ++x) {
                float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry;
                if (dx * dx + dy * dy <= 1.0f) set(x, y, c);
            }
    }
    void line(float x0, float y0, float x1, float y1, Color c, int width = 1) {
        int steps = static_cast<int>(std::max(std::fabs(x1 - x0), std::fabs(y1 - y0))) + 1;
        for (int i = 0; i <= steps; ++i) {
            float t = static_cast<float>(i) / steps;
            int x = static_cast<int>(std::floor(x0 + (x1 - x0) * t));
            int y = static_cast<int>(std::floor(y0 + (y1 - y0) * t));
            for (int dy = 0; dy < width; ++dy)
                for (int dx = 0; dx < width; ++dx) set(x + dx - width / 2, y + dy - width / 2, c);
        }
    }

    // Dark rim around every opaque shape — matches the hand-drawn look.
    void outline(Color c = INK) {
        std::vector<int> edge;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                if (!solid(x, y) && (solid(x + 1, y) || solid(x - 1, y) ||
                                     solid(x, y + 1) || solid(x, y - 1)))
                    edge.push_back(y * w + x);
        for (int i : edge) px[i] = c;
    }

    // Light from the top-left: lighten edges facing it, darken the far ones.
    // Leaves the outline colour alone.
    void rimLight() {
        std::vector<Color> out = px;
        auto isInk = [&](int x, int y) {
            Color c = get(x, y);
            return c.a != 0 && c.r == INK.r && c.g == INK.g && c.b == INK.b;
        };
        auto open = [&](int x, int y) { return !solid(x, y) || isInk(x, y); };
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                Color c = get(x, y);
                if (c.a == 0 || isInk(x, y)) continue;
                int pct = 100;
                if (open(x - 1, y) || open(x, y - 1)) pct = 118;
                if (open(x + 1, y)) pct = 80;
                else if (open(x, y + 1)) pct = 86;
                out[y * w + x] = shade(c, pct);
            }
        px = out;
    }

    // Copy into cell (col, row) of a sheet.
    void blitTo(PixelSheet& sheet, int col, int row) const {
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const Color c = px[y * w + x];
                size_t i = ((static_cast<size_t>(row) * h + y) * sheet.width
                            + static_cast<size_t>(col) * w + x) * 4;
                sheet.rgba[i] = c.r; sheet.rgba[i + 1] = c.g;
                sheet.rgba[i + 2] = c.b; sheet.rgba[i + 3] = c.a;
            }
    }
};

PixelSheet makeSheet(int cellW, int cellH, int cols, int rows) {
    PixelSheet s;
    s.cols = cols; s.rows = rows;
    s.width = cellW * cols; s.height = cellH * rows;
    s.rgba.assign(static_cast<size_t>(s.width) * s.height * 4, 0);
    return s;
}

// =============================================================================
// People
// =============================================================================

const Color SKINS[] = {rgb(255, 226, 196), rgb(244, 200, 160), rgb(226, 176, 130),
                       rgb(198, 138, 94),  rgb(150, 96, 62),   rgb(104, 66, 46)};
const Color HAIRS[] = {rgb(42, 34, 40),  rgb(86, 54, 34),  rgb(130, 82, 46),
                       rgb(160, 70, 44), rgb(224, 188, 112), rgb(200, 90, 50)};
const Color GREYS[] = {rgb(178, 178, 184), rgb(222, 222, 228)};
const Color CLOTH[] = {rgb(64, 98, 172),  rgb(170, 60, 60),   rgb(74, 138, 84),  rgb(198, 158, 66),
                       rgb(122, 78, 150), rgb(84, 142, 158),  rgb(178, 114, 66), rgb(204, 200, 186),
                       rgb(98, 98, 112),  rgb(150, 74, 98),   rgb(58, 74, 108),  rgb(166, 142, 102),
                       rgb(222, 152, 62), rgb(112, 132, 62)};
const int NSKIN = 6, NHAIR = 6, NCLOTH = 14;

enum Hair { HAIR_SHORT, HAIR_LONG, HAIR_BUN, HAIR_BALD, HAIR_HOOD, HAIR_TAIL };
enum Outfit { OUT_TUNIC, OUT_ROBE, OUT_APRON };
enum Hat { HAT_NONE, HAT_STRAW, HAT_CAP };

struct Look {
    Color skin, hair, top, bottom, shoes, accent;
    int hairStyle = HAIR_SHORT;
    int outfit = OUT_TUNIC;
    int hat = HAT_NONE;
    Color hatColor;
    bool beard = false;
    bool cloak = false;
    Color cloakColor, trim;
    int width = 1;          // 0 slim, 1 normal, 2 broad
    int shorter = 0;        // pixels shorter than full height
};

Look lookFor(int variant, uint32_t seed) {
    Rng r(hashKey(seed, static_cast<uint64_t>(variant), 0x5045504Cu));
    Look L;
    L.skin = SKINS[r.range(0, NSKIN - 1)];
    L.hair = HAIRS[r.range(0, NHAIR - 1)];
    L.top = CLOTH[r.range(0, NCLOTH - 1)];
    L.bottom = shade(CLOTH[r.range(0, NCLOTH - 1)], 80);
    L.shoes = rgb(70, 50, 40);
    L.accent = CLOTH[r.range(0, NCLOTH - 1)];
    L.hairStyle = r.range(0, 5);
    if (L.hairStyle == HAIR_HOOD) L.hairStyle = HAIR_SHORT;
    L.outfit = r.chance(300) ? OUT_ROBE : OUT_TUNIC;
    L.width = r.range(0, 2);
    L.shorter = r.chance(200) ? r.range(2, 4) : 0;
    L.hatColor = rgb(210, 180, 110);

    if (variant == PERSON_CLARE) {
        L.skin = rgb(248, 214, 184);
        L.hair = rgb(172, 66, 42);
        L.hairStyle = HAIR_LONG;
        L.top = rgb(234, 224, 198);
        L.bottom = rgb(72, 62, 78);
        L.shoes = rgb(96, 62, 40);
        L.outfit = OUT_TUNIC;
        L.cloak = true;
        L.cloakColor = rgb(54, 66, 146);
        L.trim = rgb(232, 192, 84);
        L.width = 1;
        L.shorter = 0;
        L.hat = HAT_NONE;
    } else if (variant < PERSON_ELDER_FIRST + PERSON_ELDER_COUNT) {
        L.hair = GREYS[r.range(0, 1)];
        L.hairStyle = r.chance(500) ? HAIR_BALD : HAIR_SHORT;
        L.beard = r.chance(700);
        L.outfit = OUT_ROBE;
        L.top = shade(CLOTH[r.range(0, NCLOTH - 1)], 85);
        L.bottom = L.top;
        L.shorter = 1;
    } else if (variant < PERSON_MERCHANT_FIRST + PERSON_MERCHANT_COUNT) {
        L.outfit = OUT_APRON;
        L.hat = r.chance(600) ? HAT_STRAW : HAT_CAP;
        L.hatColor = L.hat == HAT_STRAW ? rgb(214, 184, 112) : CLOTH[r.range(0, NCLOTH - 1)];
        L.width = r.range(1, 2);
    } else if (variant < PERSON_HERMIT_FIRST + PERSON_HERMIT_COUNT) {
        L.hairStyle = HAIR_HOOD;
        L.outfit = OUT_ROBE;
        L.top = shade(CLOTH[r.range(8, 11)], 90);
        L.bottom = L.top;
        L.beard = r.chance(500);
        L.hair = GREYS[0];
    } else if (r.chance(250)) {
        L.hat = r.chance(500) ? HAT_STRAW : HAT_CAP;
        L.hatColor = L.hat == HAT_STRAW ? rgb(214, 184, 112) : CLOTH[r.range(0, NCLOTH - 1)];
    }
    return L;
}

void paintPerson(Canvas& c, const Look& L, int pose) {
    // Body offsets per pose: dy moves the upper body (breathing, walking bob),
    // leg offsets lift/stride each foot.
    int bob = 0, lean = 0, legL = 0, legR = 0, armL = 0, armR = 0;
    switch (pose) {
        case POSE_IDLE1: bob = 1; break;
        case POSE_WALK0: legL = -2; legR = 1; armL = 1; armR = -1; break;
        case POSE_WALK1: bob = -1; break;
        case POSE_WALK2: legL = 1; legR = -2; armL = -1; armR = 1; break;
        case POSE_WALK3: bob = -1; break;
        case POSE_STRIKE: lean = 1; legL = -1; break;
        case POSE_HURT: lean = -1; bob = 1; break;
        default: break;
    }
    const int top = L.shorter;                      // pushes the head down
    const int ground = 46;
    const int w = L.width;
    const int tx0 = 11 - w + lean, tx1 = 20 + w + lean;   // torso
    const int ty0 = 26 + bob + top / 2, ty1 = 37;
    const int headCx = 16 + lean, headCy = 18 + bob + top;

    // Cloak, behind everything.
    if (L.cloak) {
        c.rect(tx0 - 2, ty0 - 1, tx1 + 1, ty1 + 4, L.cloakColor);
        c.rect(tx0 - 2, ty1 + 3, tx1 + 1, ty1 + 4, L.trim);
    }
    // Long hair falls behind the shoulders.
    if (L.hairStyle == HAIR_LONG)
        c.rect(headCx - 7, headCy - 2, headCx + 2, ty0 + 6, L.hair);
    if (L.hairStyle == HAIR_TAIL)
        c.rect(headCx - 9, headCy - 3, headCx - 7, headCy + 9, L.hair);

    // Legs (hidden under a robe).
    if (L.outfit != OUT_ROBE) {
        c.rect(13 - w + lean, ty1, 15 - w + lean, ground + legL, L.bottom);
        c.rect(17 + w + lean, ty1, 19 + w + lean, ground + legR, L.bottom);
        c.rect(12 - w + lean, ground + legL - 1, 15 - w + lean, ground + legL, L.shoes);
        c.rect(17 + w + lean, ground + legR - 1, 20 + w + lean, ground + legR, L.shoes);
    }

    // Torso.
    c.rect(tx0, ty0, tx1, ty1, L.top);
    if (L.outfit == OUT_ROBE) {
        for (int y = ty1; y <= ground; ++y) {
            int spread = (y - ty1) / 3;
            c.rect(tx0 - spread, y, tx1 + spread, y, L.bottom);
        }
        c.rect(14 + lean, ground - 1, 18 + lean, ground, L.shoes);
    } else {
        c.rect(tx0, ty1 - 2, tx1, ty1 - 1, shade(L.top, 60));       // belt
        c.set(16 + lean, ty1 - 2, rgb(210, 180, 90));                 // buckle
    }
    if (L.outfit == OUT_APRON) {
        c.rect(tx0 + 2, ty0 + 3, tx1 - 2, ty1 + 4, rgb(232, 228, 214));
        c.rect(tx0 + 2, ty0 + 3, tx1 - 2, ty0 + 3, rgb(200, 196, 182));
    }
    if (L.cloak) {   // clasp and collar
        c.rect(tx0, ty0, tx1, ty0, L.cloakColor);
        c.set(16 + lean, ty0 + 1, L.trim);
    }

    // Arms.
    const Color sleeve = L.cloak ? L.cloakColor : shade(L.top, 92);
    c.rect(tx0 - 2, ty0 + 1 + armL, tx0 - 1, ty0 + 8 + armL, sleeve);
    c.rect(tx0 - 2, ty0 + 9 + armL, tx0 - 1, ty0 + 10 + armL, L.skin);
    if (pose == POSE_STRIKE) {
        c.rect(tx1 + 1, ty0 + 2, tx1 + 8, ty0 + 3, sleeve);
        c.rect(tx1 + 9, ty0 + 1, tx1 + 10, ty0 + 4, L.skin);
    } else {
        c.rect(tx1 + 1, ty0 + 1 + armR, tx1 + 2, ty0 + 8 + armR, sleeve);
        c.rect(tx1 + 1, ty0 + 9 + armR, tx1 + 2, ty0 + 10 + armR, L.skin);
    }

    // Head.
    c.rect(headCx - 1, headCy + 5, headCx + 2, ty0, L.skin);      // neck
    c.ellipse(headCx + 0.5f, headCy + 0.5f, 6.6f, 6.4f, L.skin);
    c.set(headCx + 7, headCy + 1, L.skin);                          // nose (3/4 view)

    // Hair on top.
    switch (L.hairStyle) {
        case HAIR_SHORT:
        case HAIR_LONG:
        case HAIR_BUN:
        case HAIR_TAIL:
            c.ellipse(headCx + 0.5f, headCy - 3.0f, 7.0f, 4.4f, L.hair);
            c.rect(headCx - 6, headCy - 3, headCx - 3, headCy + 3, L.hair);   // back of the head
            c.rect(headCx + 1, headCy - 3, headCx + 6, headCy - 2, L.hair);   // fringe
            if (L.hairStyle == HAIR_BUN) c.ellipse(headCx - 3.5f, headCy - 7.5f, 3.2f, 3.0f, L.hair);
            if (L.hairStyle == HAIR_LONG) c.rect(headCx - 7, headCy - 2, headCx - 5, headCy + 7, L.hair);
            break;
        case HAIR_BALD:
            c.rect(headCx - 6, headCy - 1, headCx - 5, headCy + 2, L.hair);
            break;
        case HAIR_HOOD:
            c.ellipse(headCx + 0.5f, headCy, 8.0f, 7.6f, L.top);
            c.ellipse(headCx + 2.5f, headCy + 1.5f, 4.6f, 4.8f, L.skin);
            break;
    }

    // Hat.
    if (L.hat == HAT_STRAW) {
        c.rect(headCx - 9, headCy - 5, headCx + 10, headCy - 4, L.hatColor);
        c.rect(headCx - 5, headCy - 9, headCx + 6, headCy - 5, L.hatColor);
        c.rect(headCx - 5, headCy - 6, headCx + 6, headCy - 6, shade(L.hatColor, 70));
    } else if (L.hat == HAT_CAP) {
        c.ellipse(headCx + 0.5f, headCy - 3.5f, 6.8f, 4.0f, L.hatColor);
        c.rect(headCx + 4, headCy - 4, headCx + 9, headCy - 3, shade(L.hatColor, 75));
    }

    // Face: the front of the head stays skin, whatever the hair did.
    if (L.hairStyle != HAIR_HOOD) {
        c.ellipse(headCx + 2.5f, headCy + 2.0f, 4.0f, 3.8f, L.skin);
        c.set(headCx + 7, headCy + 1, L.skin);
    }
    const int ey = headCy + 1;
    if (pose == POSE_HURT) {
        c.set(headCx + 1, ey, INK); c.set(headCx + 2, ey + 1, INK);
        c.set(headCx + 2, ey, INK); c.set(headCx + 1, ey + 1, INK);
        c.set(headCx + 4, ey, INK); c.set(headCx + 5, ey + 1, INK);
        c.set(headCx + 5, ey, INK); c.set(headCx + 4, ey + 1, INK);
    } else {
        c.rect(headCx + 1, ey - 1, headCx + 1, ey, INK);
        c.rect(headCx + 4, ey - 1, headCx + 4, ey, INK);
        c.set(headCx + 5, ey + 2, shade(L.skin, 88));                 // cheek
    }
    if (L.beard) {
        c.ellipse(headCx + 2.5f, headCy + 6.0f, 3.8f, 2.8f, L.hair);
        c.rect(headCx + 1, headCy + 4, headCx + 5, headCy + 4, L.hair);
    }
    if (pose == POSE_TALK1 || pose == POSE_HURT || pose == POSE_STRIKE)
        c.rect(headCx + 3, headCy + 4, headCx + 4, headCy + 5, rgb(120, 40, 50));
    else
        c.rect(headCx + 3, headCy + 4, headCx + 4, headCy + 4, shade(L.skin, 60));
}

// =============================================================================
// Creatures
// =============================================================================

struct Beast {
    Canvas body{CREATURE_W, CREATURE_H};
    Color base, dark, eye;
    int eyeX = 0, eyeY = 0;     // the right eye, in body coordinates
    int eyeSize = 2;
    bool crown = false;
    bool teeth = false;
};

const Color BEAST_HUES[] = {rgb(108, 74, 150), rgb(68, 140, 132), rgb(170, 70, 64),
                            rgb(96, 128, 66),  rgb(196, 186, 160), rgb(70, 86, 150),
                            rgb(150, 96, 60),  rgb(140, 60, 120)};

Beast makeBeast(int variant, uint32_t seed) {
    Rng r(hashKey(seed, static_cast<uint64_t>(variant), 0x42454153u));
    Beast b;
    b.base = BEAST_HUES[variant % 8];
    b.base = shade(b.base, r.range(85, 115));
    b.dark = shade(b.base, 62);
    b.eye = rgb(250, 246, 220);
    b.crown = (variant == CREATURE_BOSS);
    if (b.crown) { b.base = rgb(78, 40, 104); b.dark = rgb(48, 24, 66); b.eye = rgb(255, 214, 90); }

    // Mirrored cellular noise: a symmetric, organic silhouette.
    const int HW = 11, HH = 22, OX = 16, OY = 30 - HH;
    std::vector<int> g(HW * HH), n(HW * HH);
    for (int y = 0; y < HH; ++y)
        for (int x = 0; x < HW; ++x) {
            float dx = static_cast<float>(x) / HW;
            float dy = (y - HH * 0.55f) / (HH * 0.55f);
            int p = static_cast<int>(820 - 520 * dx - 380 * dy * dy);
            g[y * HW + x] = r.chance(p) ? 1 : 0;
        }
    for (int it = 0; it < 3; ++it) {
        for (int y = 0; y < HH; ++y)
            for (int x = 0; x < HW; ++x) {
                int count = 0;
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) {
                        int xx = x + dx, yy = y + dy;
                        if (xx < 0) xx = -xx - 1;               // mirror across the middle
                        if (xx >= HW || yy < 0 || yy >= HH) continue;
                        count += g[yy * HW + xx];
                    }
                n[y * HW + x] = count >= 5 ? 1 : 0;
            }
        g = n;
    }
    for (int y = 4; y < HH - 2; ++y) g[y * HW] = 1;   // a solid spine down the middle
    for (int y = 0; y < HH; ++y)
        for (int x = 0; x < HW; ++x) {
            if (!g[y * HW + x]) continue;
            Color c = (y > HH * 3 / 4) ? mixc(b.base, b.dark, 45) : b.base;
            b.body.set(OX + x, OY + y, c);
            b.body.set(OX - 1 - x, OY + y, c);
        }
    // Feet: two to four stubs on the ground line.
    int feet = r.range(1, 2);
    for (int f = 0; f < feet; ++f) {
        int fx = 3 + f * 4 + r.range(0, 1);
        b.body.rect(OX + fx - 1, 28, OX + fx, 30, b.dark);
        b.body.rect(OX - fx - 1, 28, OX - fx, 30, b.dark);
    }
    // The real top of the body, for horns and crown to sit on.
    int bodyTop = OY + HH;
    for (int y = 0; y < CREATURE_H && bodyTop == OY + HH; ++y)
        for (int x = OX - 5; x <= OX + 4; ++x)
            if (b.body.solid(x, y)) { bodyTop = y; break; }
    // Horns or ears.
    if (r.chance(550) || b.crown) {
        int hx = r.range(3, 6);
        int top = bodyTop + 1;
        for (int k = 0; k < 4; ++k) {
            b.body.rect(OX + hx + k / 2, top - k, OX + hx + 1 + k / 2, top - k, shade(b.base, 125));
            b.body.rect(OX - hx - 2 - k / 2, top - k, OX - hx - 1 - k / 2, top - k, shade(b.base, 125));
        }
    }
    if (b.crown) {
        const int cy = bodyTop;
        b.body.rect(OX - 6, cy - 2, OX + 5, cy, rgb(236, 190, 70));
        for (int k = -6; k <= 4; k += 5) b.body.rect(OX + k, cy - 5, OX + k + 1, cy - 3, rgb(236, 190, 70));
        b.body.set(OX - 1, cy - 1, rgb(200, 60, 80));
    }
    b.eyeX = OX + r.range(2, 4);
    b.eyeY = OY + r.range(5, 8);
    b.eyeSize = r.chance(400) ? 3 : 2;
    b.teeth = r.chance(500);
    return b;
}

// Sample the body scaled about its bottom-centre, then paint the face on.
void paintBeast(Canvas& c, const Beast& b, int pose) {
    float sx = 1.0f, sy = 1.0f;
    int dx = 0;
    switch (pose) {
        case CPOSE_IDLE1: sx = 1.05f; sy = 0.94f; break;
        case CPOSE_MOVE0: sx = 0.96f; sy = 1.04f; dx = 1; break;
        case CPOSE_MOVE1: sx = 1.04f; sy = 0.96f; dx = -1; break;
        case CPOSE_WINDUP: sx = 1.14f; sy = 0.80f; break;
        case CPOSE_LUNGE: sx = 1.22f; sy = 0.84f; dx = 2; break;
        case CPOSE_DAZED: sy = 0.92f; break;
        default: break;
    }
    const float cx = 16.0f, by = 31.0f;
    for (int y = 0; y < c.h; ++y)
        for (int x = 0; x < c.w; ++x) {
            int srcX = static_cast<int>(std::floor((x - dx + 0.5f - cx) / sx + cx));
            int srcY = static_cast<int>(std::floor((y + 0.5f - by) / sy + by));
            Color col = b.body.get(srcX, srcY);
            if (col.a == 0) continue;
            if (pose == CPOSE_HURT) col = mixc(col, rgb(255, 255, 255), 70);
            c.set(x, y, col);
        }
    auto map = [&](int x, int y, int& ox, int& oy) {
        ox = static_cast<int>(std::floor((x + 0.5f - cx) * sx + cx)) + dx;
        oy = static_cast<int>(std::floor((y + 0.5f - by) * sy + by));
    };
    int rx, ry, lx, ly;
    map(b.eyeX, b.eyeY, rx, ry);
    map(31 - b.eyeX, b.eyeY, lx, ly);
    const bool angry = (pose == CPOSE_WINDUP || pose == CPOSE_LUNGE);
    const Color eye = angry ? rgb(255, 86, 60) : b.eye;
    const int es = b.eyeSize;
    for (int k = 0; k < 2; ++k) {
        int ex = k ? lx : rx, ey = k ? ly : ry;
        if (pose == CPOSE_DAZED || pose == CPOSE_HURT) {
            c.set(ex, ey, INK); c.set(ex + 1, ey + 1, INK);
            c.set(ex + 1, ey, INK); c.set(ex, ey + 1, INK);
            continue;
        }
        int h = (pose == CPOSE_LUNGE) ? 1 : es;
        c.rect(ex - 1, ey - h + 1, ex + es - 1, ey, eye);
        c.rect(ex + es - 2, ey - h + 1, ex + es - 1, ey, INK);   // pupils look right
    }
    if (b.teeth && pose != CPOSE_HURT) {
        int mx0, my0;
        map(16, b.eyeY + 5, mx0, my0);
        c.rect(mx0 - 3, my0, mx0 + 3, my0 + (angry ? 2 : 1), INK);
        for (int k = -3; k <= 3; k += 2) c.set(mx0 + k, my0, rgb(250, 250, 240));
    }
    if (pose == CPOSE_DAZED) {
        c.set(9, 2, rgb(255, 230, 80)); c.set(16, 0, rgb(255, 230, 80)); c.set(23, 2, rgb(255, 230, 80));
        c.set(9, 3, rgb(255, 230, 80)); c.set(23, 3, rgb(255, 230, 80));
    }
}

// =============================================================================
// Props and effects
// =============================================================================

const Color GOLD = rgb(242, 196, 64), GOLD_DARK = rgb(184, 132, 36), GOLD_LIGHT = rgb(255, 238, 150);
const Color STONE = rgb(140, 138, 146), STONE_DARK = rgb(96, 94, 104);
const Color WOOD = rgb(150, 100, 58), WOOD_DARK = rgb(104, 68, 40);

void heart(Canvas& c, int cx, int cy, int s, Color fill) {
    // Two circles and a triangle.
    c.ellipse(cx - s * 0.5f, cy - s * 0.25f, s * 0.55f, s * 0.55f, fill);
    c.ellipse(cx + s * 0.5f, cy - s * 0.25f, s * 0.55f, s * 0.55f, fill);
    for (int y = 0; y <= s + 1; ++y) {
        int half = s + 1 - y;
        c.rect(cx - half, cy + y - 1, cx + half - 1, cy + y - 1, fill);
    }
}

void crystal(Canvas& c, int cx, int cy, int r, Color base, int glow) {
    for (int y = -r * 2; y <= r * 2; ++y) {
        int half = r - std::abs(y) / 2;
        if (half < 0) continue;
        for (int x = -half; x <= half; ++x) {
            Color col = x < 0 ? shade(base, 120 + glow) : shade(base, 85 + glow);
            if (x == 0) col = shade(base, 150 + glow);
            c.set(cx + x, cy + y, col);
        }
    }
}

// Mochi: a small smoke-grey cat with old golden eyes, seen from the side
// (facing right). pose: 0 idle, 1 blink, 2/3 walk, 4 casting, 5 napping.
void paintMochi(Canvas& c, int pose) {
    const Color fur = rgb(120, 118, 132), furDark = rgb(84, 82, 98), chest = rgb(236, 232, 226);
    const Color eye = pose == 4 ? rgb(130, 230, 255) : rgb(250, 200, 70);
    if (pose == 5) {   // a loaf, asleep
        c.ellipse(15, 25, 10.0f, 5.0f, fur);
        c.ellipse(23, 23, 5.0f, 4.2f, fur);
        c.rect(19, 17, 20, 19, fur); c.rect(25, 17, 26, 19, fur);
        c.line(6, 27, 14, 29, furDark, 2);
        c.line(21, 23, 23, 23, INK); c.line(25, 23, 27, 23, INK);
        c.set(28, 13, rgb(200, 220, 255)); c.set(29, 12, rgb(200, 220, 255)); c.set(30, 13, rgb(200, 220, 255));
        c.set(26, 9, rgb(200, 220, 255)); c.set(27, 8, rgb(200, 220, 255));
        return;
    }
    // Tail.
    const float sway = pose == 1 ? 1.5f : pose == 3 ? -1.0f : 0.0f;
    for (int k = 0; k <= 8; ++k) {
        float t = k / 8.0f;
        c.ellipse(7.0f - 2.5f * t + sway * t, 21.0f - 11.0f * t, 1.6f, 1.6f, k > 6 ? furDark : fur);
    }
    // Legs.
    int lx[4] = {9, 12, 18, 21};
    if (pose == 2) { lx[0] = 8; lx[1] = 13; lx[2] = 17; lx[3] = 22; }
    if (pose == 3) { lx[0] = 10; lx[1] = 11; lx[2] = 19; lx[3] = 20; }
    for (int k = 0; k < 4; ++k) c.rect(lx[k], 25, lx[k] + 1, 30, k % 2 ? fur : furDark);
    // Body, chest, head, ears.
    c.ellipse(15, 22, 8.5f, 4.8f, fur);
    c.ellipse(21.5f, 22, 2.6f, 3.2f, chest);
    const float hy = pose == 4 ? 13.0f : 15.0f;
    c.ellipse(23.5f, hy, 5.6f, 5.0f, fur);
    for (int y = 0; y < 4; ++y) {
        c.rect(19 + y / 2, static_cast<int>(hy) - 8 + y, 21, static_cast<int>(hy) - 8 + y, fur);
        c.rect(25, static_cast<int>(hy) - 8 + y, 27 - y / 2, static_cast<int>(hy) - 8 + y, fur);
    }
    c.set(20, static_cast<int>(hy) - 6, rgb(230, 160, 170)); c.set(26, static_cast<int>(hy) - 6, rgb(230, 160, 170));
    // Eyes: big, old, knowing.
    const int ey = static_cast<int>(hy) - 1;
    if (pose == 1) {
        c.rect(21, ey, 22, ey, INK); c.rect(25, ey, 26, ey, INK);
    } else {
        c.rect(21, ey - 1, 22, ey, eye); c.rect(25, ey - 1, 26, ey, eye);
        c.set(22, ey - 1, INK); c.set(26, ey - 1, INK);
    }
    c.set(28, static_cast<int>(hy) + 1, rgb(230, 140, 150));   // nose
    c.line(24, static_cast<int>(hy) + 3, 29, static_cast<int>(hy) + 2, rgb(200, 200, 210));   // whisker
    if (pose == 4) {   // a paw raised, sparks
        c.rect(27, 18, 28, 22, fur);
        const Color spark = rgb(160, 235, 255);
        c.set(30, 15, spark); c.set(29, 16, spark); c.set(31, 16, spark); c.set(30, 17, spark);
        c.set(17, 6, spark); c.set(16, 7, spark); c.set(18, 7, spark); c.set(17, 8, spark);
        c.set(29, 4, spark);
    }
}

void paintProp(Canvas& c, int cell, int frame) {
    switch (cell) {
        case PROP_COIN: {
            const float widths[] = {6.0f, 4.0f, 1.5f, 4.0f};
            float w = widths[frame];
            c.ellipse(16, 18, w, 6.5f, GOLD_DARK);
            c.ellipse(16 - (w > 2 ? 0.8f : 0), 18, w > 2 ? w - 1.2f : w, 5.4f, GOLD);
            if (w > 3) { c.rect(15, 15, 15, 20, GOLD_LIGHT); }
            c.outline();
            break;
        }
        case PROP_SHARD: {
            const int glows[] = {0, 14, 28, 14};
            crystal(c, 16, 15, 6, rgb(120, 140, 250), glows[frame]);
            c.outline(rgb(40, 30, 90));
            if (frame == 2) { c.set(23, 6, rgb(255, 255, 255)); c.set(8, 22, rgb(255, 255, 255)); }
            if (frame == 1) c.set(22, 20, rgb(220, 230, 255));
            break;
        }
        case PROP_HEART_FULL:
            heart(c, 16, 15, 9, rgb(226, 54, 70));
            c.ellipse(11.5f, 11.5f, 2.0f, 2.0f, rgb(255, 160, 170));
            c.outline();
            break;
        case PROP_HEART_EMPTY:
            heart(c, 16, 15, 9, rgb(70, 52, 64));
            c.outline();
            break;
        case PROP_SHARD_ICON:
            crystal(c, 16, 16, 6, rgb(130, 150, 255), 20);
            c.outline(rgb(40, 30, 90));
            break;
        case PROP_SHARD_ICON_EMPTY:
            crystal(c, 16, 16, 6, rgb(70, 70, 92), 0);
            c.outline(rgb(30, 28, 40));
            break;
        case PROP_CHEST:
        case PROP_CHEST_OPEN: {
            bool open = cell == PROP_CHEST_OPEN;
            c.rect(5, 16, 26, 29, WOOD);
            c.rect(5, 16, 26, 17, WOOD_DARK);
            if (!open) {
                c.ellipse(15.5f, 15.0f, 10.5f, 6.0f, shade(WOOD, 110));
                c.rect(5, 14, 26, 16, shade(WOOD, 110));
            } else {
                c.rect(6, 7, 25, 12, shade(WOOD, 90));
                c.rect(7, 14, 24, 17, rgb(40, 28, 24));
                c.rect(11, 13, 20, 15, rgb(150, 170, 255));
            }
            c.rect(14, 12, 17, 22, GOLD);
            c.rect(15, 18, 16, 20, GOLD_DARK);
            c.rect(5, 23, 26, 24, GOLD_DARK);
            c.outline();
            break;
        }
        case PROP_SLASH: {
            const float a0s[] = {-1.2f, -0.6f, 0.1f}, a1s[] = {-0.3f, 0.6f, 1.2f};
            for (float a = a0s[frame]; a <= a1s[frame]; a += 0.015f)
                for (float rr = 7.0f; rr <= 15.0f; rr += 0.4f) {
                    int x = static_cast<int>(4 + std::cos(a) * rr * 1.6f);
                    int y = static_cast<int>(16 + std::sin(a) * rr);
                    bool core = rr > 10.5f && rr < 13.5f;
                    c.set(x, y, core ? rgb(255, 255, 255, 255 - frame * 40)
                                     : rgb(150, 220, 255, 200 - frame * 50));
                }
            break;
        }
        case PROP_POOF: {
            const float rs[] = {5.0f, 8.0f, 10.0f, 12.0f};
            const int alphas[] = {230, 200, 140, 70};
            Color col = rgb(226, 222, 236, alphas[frame]);
            float r = rs[frame];
            c.ellipse(16, 18, r, r * 0.8f, col);
            c.ellipse(11, 15, r * 0.6f, r * 0.55f, rgb(246, 244, 250, alphas[frame]));
            c.ellipse(21, 16, r * 0.55f, r * 0.5f, rgb(246, 244, 250, alphas[frame]));
            break;
        }
        case PROP_SHADOW:
            for (int y = 0; y < 32; ++y)
                for (int x = 0; x < 32; ++x) {
                    float dx = (x + 0.5f - 16) / 15.0f, dy = (y + 0.5f - 16) / 15.0f;
                    float d = dx * dx + dy * dy;
                    if (d < 1.0f) c.set(x, y, rgb(10, 8, 20, static_cast<int>(200 * (1.0f - d))));
                }
            break;
        case PROP_RING:
            for (int y = 0; y < 32; ++y)
                for (int x = 0; x < 32; ++x) {
                    float dx = x + 0.5f - 16, dy = y + 0.5f - 16;
                    float d = std::sqrt(dx * dx + dy * dy);
                    if (d > 11.5f && d < 15.0f) c.set(x, y, rgb(255, 70, 60, 230));
                    else if (d <= 11.5f) c.set(x, y, rgb(255, 90, 70, 70));
                }
            break;
        case PROP_DOT:
            c.ellipse(16, 16, 5.0f, 5.0f, rgb(150, 220, 255, 150));
            c.ellipse(16, 16, 3.0f, 3.0f, rgb(220, 246, 255, 230));
            break;
        case PROP_WELL:
            c.rect(6, 4, 7, 20, WOOD_DARK); c.rect(24, 4, 25, 20, WOOD_DARK);
            c.rect(4, 2, 27, 5, rgb(160, 70, 50));
            c.rect(15, 5, 16, 13, rgb(180, 170, 150));
            c.rect(14, 12, 17, 15, WOOD);
            c.ellipse(16, 21, 12.0f, 4.0f, STONE);
            c.rect(4, 21, 27, 29, STONE);
            c.ellipse(16, 21, 9.0f, 2.6f, rgb(40, 60, 90));
            for (int x = 6; x < 26; x += 5) c.rect(x, 24, x, 29, STONE_DARK);
            c.outline();
            break;
        case PROP_STATUE:
            c.rect(9, 26, 22, 30, STONE_DARK);
            c.rect(11, 12, 20, 25, STONE);
            c.ellipse(15.5f, 8.0f, 4.5f, 4.5f, STONE);
            c.rect(8, 13, 10, 21, STONE); c.rect(21, 13, 23, 21, STONE);
            c.outline();
            break;
        case PROP_GATE:
            c.rect(0, 0, 31, 31, CLEAR);
            for (int x = 2; x < 32; x += 6) c.rect(x, 0, x + 1, 31, rgb(70, 70, 84));
            c.rect(0, 4, 31, 6, rgb(90, 90, 104));
            c.rect(0, 24, 31, 26, rgb(90, 90, 104));
            for (int x = 2; x < 32; x += 6) c.set(x + 1, 5, rgb(170, 170, 184));
            c.outline();
            break;
        case PROP_SIGN:
            c.rect(15, 12, 16, 30, WOOD_DARK);
            c.rect(5, 6, 26, 15, WOOD);
            c.rect(8, 9, 22, 9, WOOD_DARK); c.rect(8, 12, 19, 12, WOOD_DARK);
            c.outline();
            break;
        case PROP_CHARM:
            c.line(10, 4, 16, 12, GOLD, 1); c.line(22, 4, 16, 12, GOLD, 1);
            heart(c, 16, 19, 6, rgb(236, 110, 160));
            c.set(13, 17, rgb(255, 210, 230));
            c.outline();
            break;
        case PROP_SPARKLE:
            c.rect(15, 6, 16, 25, rgb(255, 250, 220)); c.rect(6, 15, 25, 16, rgb(255, 250, 220));
            c.rect(13, 13, 18, 18, rgb(255, 255, 255));
            break;
        case PROP_BEACON:
            crystal(c, 16, 15, 7, rgb(196, 110, 255), frame ? 30 : 0);
            c.outline(rgb(60, 20, 80));
            break;
        case PROP_BRAZIER:
            c.rect(10, 18, 21, 22, STONE_DARK); c.rect(14, 22, 17, 30, STONE_DARK);
            c.ellipse(15.5f, 13.0f, frame ? 4.0f : 5.0f, frame ? 7.0f : 6.0f, rgb(255, 150, 40));
            c.ellipse(15.5f, 15.0f, 2.5f, 3.5f, rgb(255, 236, 120));
            c.outline();
            break;
        case PROP_CRATE:
            c.rect(5, 10, 26, 30, WOOD);
            c.line(6, 11, 25, 29, WOOD_DARK, 2); c.rect(5, 10, 26, 11, WOOD_DARK);
            c.rect(5, 29, 26, 30, WOOD_DARK);
            c.outline();
            break;
        case PROP_BARREL:
            c.ellipse(16, 20, 9.0f, 11.0f, WOOD);
            c.rect(7, 13, 25, 14, rgb(90, 90, 100)); c.rect(7, 25, 25, 26, rgb(90, 90, 100));
            c.ellipse(16, 10, 7.5f, 2.2f, WOOD_DARK);
            c.outline();
            break;
        case PROP_SEERSTONE:
            c.ellipse(16, 18, 9.0f, 12.0f, rgb(90, 96, 128));
            c.rect(9, 27, 23, 30, STONE_DARK);
            c.rect(15, 10, 16, 24, rgb(140, 200, 255)); c.rect(12, 14, 19, 14, rgb(140, 200, 255));
            c.rect(13, 20, 18, 20, rgb(140, 200, 255));
            c.outline();
            break;
        case PROP_HEART_PICKUP:
            heart(c, 16, 16, 7, rgb(236, 64, 80));
            c.set(12, 13, rgb(255, 180, 190));
            c.outline();
            break;
        case PROP_MOCHI:
        case PROP_MOCHI_CAST:
        case PROP_MOCHI_NAP:
            paintMochi(c, cell == PROP_MOCHI ? frame : cell == PROP_MOCHI_CAST ? 4 : 5);
            c.outline();
            break;
        case PROP_PAW: {
            const Color glow = rgb(255, 226, 140, 230);
            c.ellipse(16, 20, 4.2f, 3.4f, glow);
            c.ellipse(10.5f, 14, 1.8f, 2.2f, glow); c.ellipse(14.5f, 11.5f, 1.8f, 2.2f, glow);
            c.ellipse(18.5f, 11.5f, 1.8f, 2.2f, glow); c.ellipse(22.5f, 14, 1.8f, 2.2f, glow);
            break;
        }
        case PROP_ICE: {
            const Color ice = rgb(170, 225, 255, 150), hi = rgb(235, 250, 255, 200);
            for (int k = 0; k < 5; ++k) {
                float x = 6.0f + k * 5.0f, top = (k % 2) ? 6.0f : 11.0f;
                for (int y = static_cast<int>(top); y <= 29; ++y) {
                    int half = std::min(3, (y - static_cast<int>(top)) / 2 + 1);
                    c.rect(static_cast<int>(x) - half, y, static_cast<int>(x) + half, y, ice);
                }
                c.line(x - 1, top + 2, x - 1, 26, hi);
            }
            break;
        }
        case PROP_STAR:
        case PROP_STAR_EMPTY: {
            const Color fill = cell == PROP_STAR ? rgb(255, 214, 90) : rgb(70, 66, 88);
            for (int y = 0; y < 32; ++y)
                for (int x = 0; x < 32; ++x) {
                    float dx = x + 0.5f - 16.0f, dy = y + 0.5f - 17.0f;
                    float r = std::sqrt(dx * dx + dy * dy);
                    float a = std::atan2(dy, dx) + 1.5707963f;
                    float lim = 5.0f + 6.5f * std::pow(std::fabs(std::cos(a * 2.5f)), 3.0f);
                    if (r < lim) c.set(x, y, fill);
                }
            if (cell == PROP_STAR) c.set(14, 13, rgb(255, 250, 220));
            c.outline();
            break;
        }
        default:
            break;
    }
}

} // namespace

PixelSheet generatePeople(uint32_t seed) {
    PixelSheet sheet = makeSheet(PERSON_W, PERSON_H, PERSON_POSES, PERSON_VARIANTS);
    for (int v = 0; v < PERSON_VARIANTS; ++v) {
        Look L = lookFor(v, seed);
        for (int pose = 0; pose < PERSON_POSES; ++pose) {
            Canvas c(PERSON_W, PERSON_H);
            paintPerson(c, L, pose);
            c.outline();
            c.rimLight();
            c.blitTo(sheet, pose, v);
        }
    }
    return sheet;
}

PixelSheet generateCreatures(uint32_t seed) {
    PixelSheet sheet = makeSheet(CREATURE_W, CREATURE_H, CREATURE_POSES, CREATURE_VARIANTS);
    for (int v = 0; v < CREATURE_VARIANTS; ++v) {
        Beast b = makeBeast(v, seed);
        for (int pose = 0; pose < CREATURE_POSES; ++pose) {
            Canvas c(CREATURE_W, CREATURE_H);
            paintBeast(c, b, pose);
            c.outline();
            c.rimLight();
            c.blitTo(sheet, pose, v);
        }
    }
    return sheet;
}

PixelSheet generateProps(uint32_t) {
    PixelSheet sheet = makeSheet(PROP_W, PROP_H, PROP_COLS, PROP_ROWS);
    // Animated props take consecutive cells.
    struct Anim { int first, frames; };
    const Anim anims[] = {{PROP_COIN, 4}, {PROP_SHARD, 4}, {PROP_SLASH, 3}, {PROP_POOF, 4},
                          {PROP_BEACON, 2}, {PROP_BRAZIER, 2}, {PROP_MOCHI, 4}};
    for (int cell = 0; cell < PROP_CELLS; ++cell) {
        int base = cell, frame = 0;
        for (const Anim& a : anims)
            if (cell >= a.first && cell < a.first + a.frames) { base = a.first; frame = cell - a.first; }
        Canvas c(PROP_W, PROP_H);
        paintProp(c, base, frame);
        c.blitTo(sheet, cell % PROP_COLS, cell / PROP_COLS);
    }
    return sheet;
}

bool generateSheet(const std::string& kind, uint32_t seed, PixelSheet& out) {
    if (kind == "people")    { out = generatePeople(seed); return true; }
    if (kind == "creatures") { out = generateCreatures(seed); return true; }
    if (kind == "props")     { out = generateProps(seed); return true; }
    if (kind == "zodiac")    { out = generateZodiac(); return true; }
    if (kind == "hero")      { out = generateHeroSheet(); return true; }
    if (kind == "fx")        { out = generateFxSheet(); return true; }
    if (kind == "ambient")   { out = generateAmbientSheet(); return true; }
    if (kind == "mochiboss") {
        uint32_t colors[ZODIAC_COUNT];
        for (int i = 0; i < ZODIAC_COUNT; ++i) colors[i] = zodiacColor(i);
        out = generateMochiBoss(colors, ZODIAC_COUNT);
        return true;
    }
    return false;
}

} // namespace cv
