// ambient_sprites.cpp — see ambient_sprites.h. Small, muted, outline-free.
//
// Shapes are flat colours with one darker shade underneath (no INK outline: an
// outline is what makes a character pop, and these must stay in the background).
// Animated clips move a few pixels per frame along a closed path so the loop
// never jumps. All maths is integer hashing plus a polynomial sine.
#include "ambient_sprites.h"
#include "zodiac_paint.h"
#include "rng.h"

#include <cmath>

namespace cv {

namespace {

using zpaint::Color;
using zpaint::rgb;
using zpaint::shade;
using zpaint::mixc;
using zpaint::Pix;

constexpr int W = AMB_W, H = AMB_H;
static_assert(W == zpaint::PIX_W && H == zpaint::PIX_H, "ambient cells reuse the 48x48 zodiac Pix");
constexpr float PI = 3.14159265f;
constexpr float TAU = 6.28318531f;
constexpr int GY = H - 2;   // ground row

// Same polynomial sine as fx_sprites.cpp: identical pixels on every platform.
float fsin(float x) {
    x = x - TAU * std::floor((x + PI) / TAU);
    if (x > PI / 2) x = PI - x;
    else if (x < -PI / 2) x = -PI - x;
    const float x2 = x * x;
    return x * (1 - x2 / 6 * (1 - x2 / 20 * (1 - x2 / 42 * (1 - x2 / 72))));
}
float fcos(float x) { return fsin(x + PI / 2); }

float hash01(uint64_t a, uint64_t b, uint64_t c = 0) {
    return static_cast<float>(hashKey(a, b, c) >> 40) / 16777216.0f;
}

// Phase of frame f in an n-frame loop, radians.
float ph(int f, int n) { return TAU * static_cast<float>(f) / static_cast<float>(n); }

// Straight-alpha "src over dst" for one pixel.
void blend(Pix& img, int x, int y, Color s) {
    if (!img.in(x, y) || s.a == 0) return;
    Color d = img.get(x, y);
    if (s.a == 255 || d.a == 0) { img.put(x, y, s); return; }
    const int sa = s.a, da = d.a * (255 - sa) / 255, oa = sa + da;
    auto ch = [&](int sc, int dc) { return (sc * sa + dc * da) / oa; };
    img.put(x, y, rgb(ch(s.r, d.r), ch(s.g, d.g), ch(s.b, d.b), oa));
}
void dot(Pix& img, float x, float y, Color c) {
    blend(img, static_cast<int>(std::floor(x)), static_cast<int>(std::floor(y)), c);
}
// A soft glowing point: bright pixel, dim plus around it.
void glow(Pix& img, float x, float y, Color c, int a) {
    Color core = c; core.a = static_cast<uint8_t>(a);
    Color rim = c;  rim.a = static_cast<uint8_t>(a * 2 / 5);
    dot(img, x, y, core);
    dot(img, x + 1, y, rim); dot(img, x - 1, y, rim); dot(img, x, y + 1, rim); dot(img, x, y - 1, rim);
}
void softEllipse(Pix& img, float cx, float cy, float rx, float ry, Color c) {
    for (int y = static_cast<int>(cy - ry - 1); y <= static_cast<int>(cy + ry + 1); ++y)
        for (int x = static_cast<int>(cx - rx - 1); x <= static_cast<int>(cx + rx + 1); ++x) {
            const float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry, d2 = dx * dx + dy * dy;
            if (d2 > 1) continue;
            Color k = c; k.a = static_cast<uint8_t>(c.a * (1 - d2));
            blend(img, x, y, k);
        }
}
void lineA(Pix& img, float x0, float y0, float x1, float y1, Color c) {
    const float dx = x1 - x0, dy = y1 - y0;
    const int n = static_cast<int>(std::fabs(dx) > std::fabs(dy) ? std::fabs(dx) : std::fabs(dy)) + 1;
    for (int i = 0; i <= n; ++i) dot(img, x0 + dx * i / n, y0 + dy * i / n, c);
}

// --- Palette: muted, never pure white or saturated ---------------------------------
const Color FUR = rgb(128, 118, 112), FUR_D = rgb(92, 84, 82), PINK = rgb(176, 128, 124);
const Color GRAIN = rgb(196, 168, 106), GRAIN_D = rgb(150, 124, 76);
const Color WEB = rgb(210, 210, 214, 120);
const Color STRAW = rgb(196, 172, 102), STRAW_D = rgb(150, 128, 70);
const Color INSECT = rgb(60, 58, 64);
const Color WATER = rgb(96, 120, 132, 150), WATER_L = rgb(196, 214, 220, 190);
const Color LEAF = rgb(140, 150, 84), LEAF_D = rgb(104, 112, 62);
const Color GREEN = rgb(86, 128, 74), GREEN_D = rgb(62, 96, 56);
const Color GOLD = rgb(232, 204, 110);

// --- Painters ----------------------------------------------------------------------

void mouse(Pix& p, int f) {
    const int nose = (f == 1 || f == 3) ? 1 : 0, tail = (f >= 2) ? 1 : 0;
    p.ellipse(24, GY - 3, 5, 3, FUR);                 // body
    p.rect(20, GY - 1, 28, GY, FUR_D);                 // belly shade
    p.ellipse(30 + nose * 0.5f, GY - 3, 2.5f, 2, FUR); // head
    dot(p, 32 + nose, GY - 3, PINK);                   // nose
    dot(p, 29, GY - 5, PINK);                          // ear
    dot(p, 30, GY - 4, rgb(40, 36, 40));               // eye
    lineA(p, 19, GY - 2, 14, GY - 2 - tail * 2, PINK); // tail
    dot(p, 22, GY + 1, FUR_D); dot(p, 27, GY + 1, FUR_D);
}

void grain(Pix& p) {
    softEllipse(p, 24, 24, 11, 7, rgb(150, 124, 76, 90));
    for (int k = 0; k < 40; ++k) {
        const float a = hash01(11, k) * TAU, r = hash01(11, k, 1);
        const float x = 24 + fcos(a) * r * 11, y = 24 + fsin(a) * r * 7;
        dot(p, x, y, k % 3 ? GRAIN : GRAIN_D);
    }
}

void cobweb(Pix& p) {
    // Anchored in the top-left corner: radial threads + sagging rings.
    for (int k = 0; k < 5; ++k) {
        const float a = k * (PI / 2) / 4;
        lineA(p, 0, 0, fcos(a) * 22, fsin(a) * 22, WEB);
    }
    for (int r = 6; r <= 20; r += 5)
        for (int k = 0; k < 4; ++k) {
            const float a0 = k * (PI / 2) / 4, a1 = (k + 1) * (PI / 2) / 4;
            const float mx = fcos((a0 + a1) / 2) * (r - 1.5f), my = fsin((a0 + a1) / 2) * (r - 1.5f);
            lineA(p, fcos(a0) * r, fsin(a0) * r, mx, my, WEB);
            lineA(p, mx, my, fcos(a1) * r, fsin(a1) * r, WEB);
        }
}

void straw(Pix& p) {
    for (int k = 0; k < 9; ++k) {
        const float x = 18 + hash01(21, k) * 12, lean = (hash01(21, k, 1) - 0.5f) * 10;
        const float h = 6 + hash01(21, k, 2) * 6;
        lineA(p, x, GY, x + lean, GY - h, k % 2 ? STRAW : STRAW_D);
    }
}

void insect(Pix& p, float x, float y, int f, Color body, bool bee) {
    const bool up = f % 2 == 0;
    Color wing = rgb(220, 224, 230, 150);
    dot(p, x - 1, y - (up ? 2 : 0), wing); dot(p, x + 1, y - (up ? 2 : 0), wing);
    dot(p, x, y, body); dot(p, x + 1, y, bee ? rgb(70, 60, 40) : body);
    if (bee) dot(p, x - 1, y, body);
}

void fly(Pix& p, int f) {
    const float a = ph(f, 4);
    insect(p, 24 + fcos(a) * 5, 22 + fsin(a * 2) * 3, f, INSECT, false);
}

void puddle(Pix& p, int f) {
    softEllipse(p, 24, 24, 13, 8, WATER);
    softEllipse(p, 20, 26, 7, 4, rgb(80, 102, 114, 110));
    const float a = ph(f, 4);
    dot(p, 26 + fcos(a) * 4, 21 + fsin(a) * 1.5f, WATER_L);
    dot(p, 27 + fcos(a) * 4, 21 + fsin(a) * 1.5f, rgb(196, 214, 220, 110));
}

void leaves(Pix& p) {
    for (int k = 0; k < 5; ++k) {
        const float cx = 14 + hash01(31, k) * 20, cy = 16 + hash01(31, k, 1) * 16;
        const float a = hash01(31, k, 2) * PI;
        p.ellipseRot(cx, cy, 5, 1.3f, a, k % 2 ? LEAF : LEAF_D);
    }
}

void butterfly(Pix& p, int f) {
    const float a = ph(f, 6);
    const float x = 24 + fsin(a) * 4, y = 22 + fsin(a * 2) * 2;
    const int open = (f % 3 == 0) ? 3 : (f % 3 == 1 ? 2 : 1);
    const Color w1 = rgb(222, 196, 120), w2 = rgb(186, 150, 96);
    p.ellipse(x - open, y - 1, open * 0.8f + 0.4f, 2, w1);
    p.ellipse(x + open, y - 1, open * 0.8f + 0.4f, 2, w1);
    dot(p, x - open, y + 1, w2); dot(p, x + open, y + 1, w2);
    p.rect(x, y - 2, x, y + 1, rgb(70, 60, 50));
}

void fireflies(Pix& p, int f) {
    const Color c = rgb(214, 236, 140);
    for (int k = 0; k < 2; ++k) {
        const float a = ph(f, 6) + k * 2.3f;
        const float x = 18 + k * 12 + fcos(a) * 3, y = 20 + k * 6 + fsin(a) * 2;
        const int bright = 110 + static_cast<int>(100 * (0.5f + 0.5f * fsin(a * 1 + k)));
        glow(p, x, y, c, bright);
    }
}

void clover(Pix& p) {
    for (int k = 0; k < 6; ++k) {
        const float cx = 16 + hash01(41, k) * 16, cy = 18 + hash01(41, k, 1) * 12;
        for (int l = 0; l < 3; ++l) {
            const float a = l * TAU / 3 + hash01(41, k, 2);
            p.ellipse(cx + fcos(a) * 1.6f, cy + fsin(a) * 1.6f, 1.3f, 1.3f, k % 2 ? GREEN : GREEN_D);
        }
    }
}

void moonglint(Pix& p, int f) {
    softEllipse(p, 24, 24, 10, 6, rgb(150, 170, 220, 70));
    for (int k = 0; k < 5; ++k) {
        const float y = 20 + k * 2, wob = fsin(ph(f, 4) + k * 1.4f) * 2;
        lineA(p, 20 + wob, y, 28 + wob - (k == 0 || k == 4 ? 3 : 0), y, rgb(210, 220, 240, 120 - k * 10));
    }
}

void smoke(Pix& p, int f) {
    // Incense stick standing in a tiny pot; smoke drawn as a wavy stream.
    p.rect(22, GY - 2, 26, GY, rgb(120, 70, 50));
    p.rect(24, GY - 12, 24, GY - 3, rgb(110, 60, 40));
    dot(p, 24, GY - 13, rgb(230, 130, 70));
    for (int i = 0; i < 22; ++i) {
        const float y = GY - 14 - i;
        const float x = 24 + fsin(i * 0.35f - ph(f, 6)) * (i * 0.18f);
        const int a = 130 - i * 5;
        if (a <= 0) break;
        dot(p, x, y, rgb(200, 196, 204, a));
        if (i > 8) dot(p, x + 1, y, rgb(200, 196, 204, a / 2));
    }
}

void embers(Pix& p, int f) {
    for (int k = 0; k < 3; ++k) {
        const float t = std::fmod(static_cast<float>(f) / 6 + k / 3.0f, 1.0f);
        const float x = 16 + k * 8 + fsin(t * TAU + k) * 2, y = 40 - t * 30;
        const int a = static_cast<int>(220 * (1 - t));
        glow(p, x, y, mixc(rgb(240, 200, 110), rgb(200, 80, 40), static_cast<int>(t * 100)), a);
    }
}

void petals(Pix& p) {
    for (int k = 0; k < 6; ++k) {
        const float cx = 12 + hash01(51, k) * 24, cy = 14 + hash01(51, k, 1) * 20;
        p.ellipseRot(cx, cy, 2.2f, 1.2f, hash01(51, k, 2) * PI, k % 2 ? rgb(176, 72, 70) : rgb(146, 58, 62));
    }
}

void dragonfly(Pix& p, int f) {
    const float x = 24 + fsin(ph(f, 4)) * 1.5f, y = 22 + (f % 2);
    const Color body = rgb(70, 120, 130), wing = rgb(210, 226, 232, 120);
    lineA(p, x - 5, y, x + 3, y, body);
    const int sp = f % 2 ? 1 : 0;
    lineA(p, x, y, x - 2, y - 4 + sp, wing); lineA(p, x, y, x + 2, y - 4 + sp, wing);
    lineA(p, x, y, x - 2, y + 3 - sp, wing); lineA(p, x, y, x + 2, y + 3 - sp, wing);
}

void ripple(Pix& p, int f) {
    for (int k = 0; k < 2; ++k) {
        const float t = std::fmod(static_cast<float>(f) / 6 + k * 0.5f, 1.0f);
        const float r = 2 + t * 12;
        const int a = static_cast<int>(150 * (1 - t));
        for (int s = 0; s < 40; ++s) {
            const float ang = s * TAU / 40;
            dot(p, 24 + fcos(ang) * r, 24 + fsin(ang) * r * 0.6f, rgb(190, 210, 210, a));
        }
    }
}

void mist(Pix& p, int f) {
    const float sh = fsin(ph(f, 6)) * 3;
    softEllipse(p, 20 + sh, GY - 6, 14, 4, rgb(214, 224, 222, 90));
    softEllipse(p, 30 - sh, GY - 9, 10, 3, rgb(214, 224, 222, 70));
}

void grass(Pix& p, int f) {
    const float bend = 1.5f + fsin(ph(f, 4)) * 2.5f;
    for (int k = 0; k < 8; ++k) {
        const float x = 18 + k * 1.6f, h = 8 + hash01(61, k) * 7;
        const Color c = k % 2 ? rgb(170, 168, 96) : rgb(136, 140, 78);
        lineA(p, x, GY, x + bend * 0.5f, GY - h * 0.5f, c);
        lineA(p, x + bend * 0.5f, GY - h * 0.5f, x + bend * 1.6f, GY - h, c);
    }
}

void pennant(Pix& p, int f) {
    p.rect(20, GY - 20, 20, GY, rgb(110, 86, 60));
    for (int i = 0; i < 9; ++i) {
        const float y0 = GY - 20 + fsin(ph(f, 4) + i * 0.6f) * 1.2f;
        const float half = 3.5f * (1 - i / 9.0f);
        lineA(p, 21 + i, y0 + 3 - half, 21 + i, y0 + 3 + half, i % 3 == 2 ? rgb(150, 70, 60) : rgb(176, 86, 70));
    }
}

void pebbles(Pix& p) {
    for (int k = 0; k < 6; ++k) {
        const float cx = 14 + hash01(71, k) * 20, cy = 16 + hash01(71, k, 1) * 16;
        const float r = 1.2f + hash01(71, k, 2) * 1.8f;
        p.ellipse(cx, cy + 0.5f, r, r * 0.8f, rgb(104, 104, 108));
        p.ellipse(cx, cy, r, r * 0.8f, rgb(150, 148, 150));
    }
}

void edelweiss(Pix& p) {
    lineA(p, 24, GY, 24, GY - 7, GREEN_D);
    for (int l = 0; l < 6; ++l) {
        const float a = l * TAU / 6;
        p.ellipse(24 + fcos(a) * 2.2f, GY - 8 + fsin(a) * 2.2f, 1.3f, 1.3f, rgb(214, 216, 206));
    }
    p.ellipse(24, GY - 8, 1, 1, rgb(196, 184, 110));
}

void snow(Pix& p, int f) {
    for (int k = 0; k < 4; ++k) {
        const float t = std::fmod(static_cast<float>(f) / 6 + hash01(81, k), 1.0f);
        const float x = 8 + k * 10 + fsin(t * TAU + k) * 2.5f, y = 4 + t * 40;
        const int a = static_cast<int>(200 * (t < 0.15f ? t / 0.15f : (t > 0.85f ? (1 - t) / 0.15f : 1)));
        glow(p, x, y, rgb(232, 238, 246), a);
    }
}

void vine(Pix& p, int f) {
    for (int s = 0; s < 2; ++s) {
        const float x0 = 18 + s * 11, len = 26 + s * 8;
        for (int i = 0; i < static_cast<int>(len); ++i) {
            const float sway = fsin(ph(f, 4) + s) * (i / len) * 3;
            dot(p, x0 + sway, i, GREEN_D);
            if (i % 6 == 3) p.ellipse(x0 + sway + (i % 12 == 3 ? 2 : -2), i, 1.6f, 1, GREEN);
        }
    }
}

void peel(Pix& p) {
    const Color y = rgb(210, 190, 96), d = rgb(156, 136, 62);
    p.ellipse(24, 24, 3, 2.2f, y);
    for (int k = 0; k < 3; ++k) {
        const float a = -0.6f + k * 1.7f;
        lineA(p, 24, 24, 24 + fcos(a) * 6, 24 + fsin(a) * 5, k == 1 ? d : y);
    }
    dot(p, 24, 24, rgb(120, 96, 50));
}

void bird(Pix& p, int f) {
    const int peck = (f == 1 || f == 2) ? 1 : 0;
    const Color b = rgb(120, 98, 80), bd = rgb(92, 74, 62);
    p.ellipse(24, GY - 4, 4, 2.6f, b);
    p.ellipse(28, GY - 6 + peck * 3, 2, 2, b);
    dot(p, 30, GY - 6 + peck * 3, rgb(196, 160, 80));
    dot(p, 28, GY - 7 + peck * 3, rgb(40, 36, 40));
    lineA(p, 20, GY - 4, 17, GY - 6, bd);
    dot(p, 23, GY - 1, bd); dot(p, 25, GY - 1, bd);
    dot(p, 23, GY, bd); dot(p, 25, GY, bd);
}

void feathers(Pix& p) {
    for (int k = 0; k < 3; ++k) {
        const float cx = 16 + k * 8, cy = 20 + hash01(91, k) * 10, a = hash01(91, k, 1) * PI;
        p.ellipseRot(cx, cy, 4, 1.4f, a, k == 1 ? rgb(196, 124, 76) : rgb(214, 206, 190));
        lineA(p, cx - fcos(a) * 4, cy - fsin(a) * 4, cx + fcos(a) * 4, cy + fsin(a) * 4, rgb(150, 130, 110));
    }
}

void seeds(Pix& p) {
    for (int k = 0; k < 24; ++k) {
        const float a = hash01(101, k) * TAU, r = hash01(101, k, 1);
        dot(p, 24 + fcos(a) * r * 10, 24 + fsin(a) * r * 6, k % 2 ? rgb(180, 160, 110) : rgb(130, 112, 80));
    }
}

void chick(Pix& p, int f) {
    const int peck = (f == 1 || f == 2) ? 1 : 0;
    const Color y = rgb(220, 200, 120), yd = rgb(180, 158, 90);
    p.ellipse(24, GY - 3, 3, 2.5f, y);
    p.ellipse(26 + peck, GY - 6 + peck * 3, 1.8f, 1.8f, y);
    dot(p, 28 + peck, GY - 6 + peck * 3, rgb(200, 120, 60));
    dot(p, 26 + peck, GY - 7 + peck * 3, rgb(40, 36, 40));
    dot(p, 23, GY, yd); dot(p, 25, GY, yd);
}

void paws(Pix& p) {
    const Color c = rgb(90, 80, 74, 120);
    for (int k = 0; k < 3; ++k) {
        const float cx = 14 + k * 9, cy = 30 - k * 6 + (k % 2) * 3;
        p.ellipse(cx, cy, 1.8f, 1.4f, c);
        for (int t = 0; t < 3; ++t) dot(p, cx - 1.5f + t * 1.5f, cy - 2.5f, c);
    }
}

void bone(Pix& p) {
    const Color b = rgb(214, 206, 186), bd = rgb(170, 160, 140);
    p.rect(19, GY - 2, 29, GY - 1, b);
    p.ellipse(18.5f, GY - 3, 1.5f, 1.4f, b); p.ellipse(18.5f, GY, 1.5f, 1.4f, b);
    p.ellipse(29.5f, GY - 3, 1.5f, 1.4f, b); p.ellipse(29.5f, GY, 1.5f, 1.4f, b);
    p.rect(19, GY, 29, GY, bd);
}

void charm(Pix& p, int f) {
    const float sw = fsin(ph(f, 4)) * 2;
    lineA(p, 24, 0, 24 + sw * 0.5f, 8, rgb(120, 100, 80));
    const float x = 24 + sw;
    p.rect(x - 2, 9, x + 2, 22, rgb(210, 196, 160));
    p.rect(x - 2, 21, x + 2, 22, rgb(176, 160, 126));
    lineA(p, x, 11, x, 19, rgb(160, 70, 60));
    dot(p, x - 1, 13, rgb(160, 70, 60)); dot(p, x + 1, 16, rgb(160, 70, 60));
}

void mud(Pix& p) {
    for (int k = 0; k < 4; ++k) {
        const float cx = 14 + hash01(111, k) * 20, cy = 16 + hash01(111, k, 1) * 16;
        const float r = 2 + hash01(111, k, 2) * 3;
        softEllipse(p, cx, cy, r * 1.4f, r, rgb(100, 76, 56, 170));
        dot(p, cx + r * 1.5f, cy - 1, rgb(100, 76, 56, 140));
    }
}

void apples(Pix& p) {
    const Color r = rgb(170, 70, 60), rd = rgb(130, 52, 48);
    p.ellipse(21, GY - 2.5f, 3, 2.8f, r); p.rect(19, GY - 1, 23, GY, rd);
    p.ellipse(27.5f, GY - 2, 2.6f, 2.4f, rgb(160, 140, 70)); p.rect(26, GY, 29, GY, rgb(120, 106, 52));
    dot(p, 21, GY - 6, rgb(90, 70, 50)); dot(p, 22, GY - 6, GREEN);
    dot(p, 20, GY - 4, rgb(210, 140, 120));
}

void bee(Pix& p, int f) {
    const float a = ph(f, 4);
    insect(p, 24 + fcos(a) * 4, 22 + fsin(a) * 2.5f, f, rgb(210, 170, 70), true);
}

void dust(Pix& p, int f) {
    for (int k = 0; k < 5; ++k) {
        const float a = ph(f, 6) + hash01(121, k) * TAU;
        const float x = 8 + hash01(121, k, 1) * 32 + fsin(a) * 1.5f;
        const float y = 8 + hash01(121, k, 2) * 32 + fcos(a * 0.5f) * 2;
        const int al = 60 + static_cast<int>(90 * (0.5f + 0.5f * fsin(a)));
        dot(p, x, y, rgb(232, 222, 196, al));
    }
}

void page(Pix& p, int f) {
    const float a = ph(f, 6);
    const float x = 24 + fsin(a) * 6, y = 22 + fsin(a * 2) * 2;
    const float tilt = fcos(a) * 0.6f;
    p.ellipseRot(x, y, 4, 2.6f, tilt, rgb(214, 204, 176));
    lineA(p, x - 2, y - 0.5f, x + 2, y - 0.5f + tilt * 2, rgb(150, 140, 120));
    lineA(p, x - 2, y + 1, x + 1, y + 1 + tilt * 2, rgb(150, 140, 120));
}

void star(Pix& p, int f) {
    static const int LEN[4] = {1, 2, 3, 2};
    const int l = LEN[f % 4];
    const Color c = rgb(214, 210, 240, 200), cd = rgb(170, 160, 220, 120);
    dot(p, 24, 24, c);
    for (int i = 1; i <= l; ++i) {
        dot(p, 24 + i, 24, cd); dot(p, 24 - i, 24, cd);
        dot(p, 24, 24 + i, cd); dot(p, 24, 24 - i, cd);
    }
}

void torch(Pix& p, int f) {
    // A small iron sconce at mid-cell, a flame of 3 heights.
    p.rect(22, 30, 26, 31, rgb(80, 70, 70));
    p.rect(23, 32, 25, 38, rgb(70, 60, 60));
    p.rect(24, 39, 24, 42, rgb(70, 60, 60));
    static const int FH[4] = {7, 9, 6, 8};
    const int h = FH[f % 4];
    const float lean = (f == 1 ? 0.5f : (f == 3 ? -0.5f : 0));
    p.ellipse(24 + lean, 29 - h * 0.45f, 2.6f, h * 0.5f, rgb(210, 110, 50, 220));
    p.ellipse(24 + lean, 28 - h * 0.3f, 1.4f, h * 0.3f, rgb(240, 200, 110));
    glow(p, 24 + lean * 2, 28 - h - 1, rgb(240, 160, 80), f % 2 ? 140 : 60);
}

void banner(Pix& p, int f) {
    p.rect(14, 2, 34, 3, rgb(110, 86, 60));
    for (int i = 0; i < 16; ++i) {
        const float sway = fsin(ph(f, 4) + i * 0.2f) * (i / 16.0f) * 2;
        p.rect(17 + sway, 4 + i, 31 + sway, 4 + i, rgb(140, 56, 52));
        dot(p, 24 + sway, 4 + i, rgb(180, 150, 80));
    }
    for (int i = 0; i < 4; ++i) {   // swallow-tail
        const float sway = fsin(ph(f, 4) + 3.2f) * 2;
        p.rect(17 + sway + i, 20 + i, 20 + sway, 20 + i, rgb(140, 56, 52));
        p.rect(28 + sway, 20 + i, 31 + sway - i, 20 + i, rgb(140, 56, 52));
    }
}

void beam(Pix& p, int f) {
    // A pale slanted shaft (the tint keeps it translucent) with motes in it.
    for (int y = 0; y < H; ++y) {
        const float cx = 14 + y * 0.35f;
        const int a = 26 + y / 4;
        for (int x = static_cast<int>(cx - 5); x <= static_cast<int>(cx + 5); ++x)
            blend(p, x, y, rgb(246, 230, 190, a));
    }
    for (int k = 0; k < 4; ++k) {
        const float t = std::fmod(static_cast<float>(f) / 6 + k * 0.25f, 1.0f);
        const float y = 6 + t * 36, x = 14 + y * 0.35f + fsin(t * TAU + k) * 2;
        dot(p, x, y, rgb(250, 240, 210, static_cast<int>(180 * fsin(t * PI))));
    }
}

} // namespace

void paintAmbient(AmbCanvas& c, int clip, int frame) {
    Pix p;
    const int n = ambClipFrames(clip);
    if (n <= 0) return;
    const int f = frame < 0 ? 0 : (frame >= n ? n - 1 : frame);
    switch (clip) {
        case AMB_MOUSE: mouse(p, f); break;
        case AMB_GRAIN: grain(p); break;
        case AMB_COBWEB: cobweb(p); break;
        case AMB_STRAW: straw(p); break;
        case AMB_FLY: fly(p, f); break;
        case AMB_PUDDLE: puddle(p, f); break;
        case AMB_LEAVES: leaves(p); break;
        case AMB_BUTTERFLY: butterfly(p, f); break;
        case AMB_FIREFLY: fireflies(p, f); break;
        case AMB_CLOVER: clover(p); break;
        case AMB_MOONGLINT: moonglint(p, f); break;
        case AMB_SMOKE: smoke(p, f); break;
        case AMB_EMBERS: embers(p, f); break;
        case AMB_PETALS: petals(p); break;
        case AMB_DRAGONFLY: dragonfly(p, f); break;
        case AMB_RIPPLE: ripple(p, f); break;
        case AMB_MIST: mist(p, f); break;
        case AMB_GRASS: grass(p, f); break;
        case AMB_PENNANT: pennant(p, f); break;
        case AMB_PEBBLES: pebbles(p); break;
        case AMB_EDELWEISS: edelweiss(p); break;
        case AMB_SNOW: snow(p, f); break;
        case AMB_VINE: vine(p, f); break;
        case AMB_PEEL: peel(p); break;
        case AMB_BIRD: bird(p, f); break;
        case AMB_FEATHER: feathers(p); break;
        case AMB_SEEDS: seeds(p); break;
        case AMB_CHICK: chick(p, f); break;
        case AMB_PAWS: paws(p); break;
        case AMB_BONE: bone(p); break;
        case AMB_CHARM: charm(p, f); break;
        case AMB_MUD: mud(p); break;
        case AMB_APPLE: apples(p); break;
        case AMB_BEE: bee(p, f); break;
        case AMB_DUST: dust(p, f); break;
        case AMB_PAGE: page(p, f); break;
        case AMB_STAR: star(p, f); break;
        case AMB_TORCH: torch(p, f); break;
        case AMB_BANNER: banner(p, f); break;
        case AMB_BEAM: beam(p, f); break;
        default: break;
    }
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const Color k = p.get(x, y);
            uint8_t* d = &c.rgba[(static_cast<size_t>(y) * W + x) * 4];
            d[0] = k.r; d[1] = k.g; d[2] = k.b; d[3] = k.a;
        }
}

PixelSheet generateAmbientSheet() {
    PixelSheet s;
    s.cols = AMB_SHEET_COLS; s.rows = AMB_SHEET_ROWS;
    s.width = W * s.cols; s.height = H * s.rows;
    s.rgba.assign(static_cast<size_t>(s.width) * s.height * 4, 0);
    for (int clip = 0; clip < AMB_COUNT; ++clip)
        for (int f = 0; f < ambClipFrames(clip); ++f) {
            AmbCanvas cell;
            paintAmbient(cell, clip, f);
            const int idx = ambFrame(clip, f);
            const int col = idx % AMB_SHEET_COLS, row = idx / AMB_SHEET_COLS;
            for (int y = 0; y < H; ++y)
                for (int x = 0; x < W; ++x)
                    for (int k = 0; k < 4; ++k)
                        s.rgba[((static_cast<size_t>(row) * H + y) * s.width + col * W + x) * 4 + k] =
                            cell.rgba[(static_cast<size_t>(y) * W + x) * 4 + k];
        }
    return s;
}

} // namespace cv
