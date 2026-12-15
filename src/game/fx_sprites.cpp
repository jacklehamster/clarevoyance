// fx_sprites.cpp — see fx_sprites.h. Effects painted from heat fields.
//
// Most effects are one or more Fields (a float per pixel: 0 = nothing, 1 = white
// hot) built from soft blobs, tapered rays, rings and crescents, perturbed by
// hashed noise, then mapped through a Ramp of hard colour bands. The bands keep
// the pixel-art look (no smooth gradients) and their last, darkest stops are
// half transparent: that dark translucent rim is what makes a bright core read
// as glowing over both a light floor and a dark wall. A few solid shapes (the
// heart, rubble, heal crosses) are drawn directly with an outline.
#include "fx_sprites.h"
#include "zodiac_paint.h"
#include "rng.h"

#include <algorithm>
#include <cmath>

namespace cv {

namespace {

using zpaint::Color;
using zpaint::rgb;
using zpaint::Pix;

constexpr int W = FX_W, H = FX_H;
static_assert(W == zpaint::PIX_W && H == zpaint::PIX_H, "fx cells reuse the 48x48 zodiac Pix");
constexpr float PI = 3.14159265f;
constexpr float TAU = 6.28318531f;
constexpr float DEG = PI / 180.0f;
constexpr int GROUND_Y = H - 2;   // lowest painted row of ground effects

// --- Deterministic maths (no libm trig: same pixels on desktop and WebAssembly) --

float fsin(float x) {
    x = x - TAU * std::floor((x + PI) / TAU);          // [-pi, pi)
    if (x > PI / 2) x = PI - x;
    else if (x < -PI / 2) x = -PI - x;                  // [-pi/2, pi/2]
    const float x2 = x * x;
    return x * (1 - x2 / 6 * (1 - x2 / 20 * (1 - x2 / 42 * (1 - x2 / 72))));
}
float fcos(float x) { return fsin(x + PI / 2); }

float fatan2(float y, float x) {
    const float ax = std::fabs(x), ay = std::fabs(y);
    if (ax == 0 && ay == 0) return 0;
    const float z = ay > ax ? ax / ay : ay / ax, z2 = z * z;
    float a = z * (0.9998660f + z2 * (-0.3302995f + z2 * (0.1801410f + z2 * (-0.0851330f + z2 * 0.0208351f))));
    if (ay > ax) a = PI / 2 - a;
    if (x < 0) a = PI - a;
    return y < 0 ? -a : a;
}

float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

// Uniform in [0, 1) from integer keys.
float hash01(uint64_t a, uint64_t b, uint64_t c = 0) {
    return static_cast<float>(hashKey(a, b, c) >> 40) / 16777216.0f;
}

// --- Compositing ------------------------------------------------------------------

// Straight-alpha "src over dst".
void blendOver(Pix& img, int x, int y, Color s) {
    if (!img.in(x, y) || s.a == 0) return;
    Color d = img.get(x, y);
    if (s.a == 255 || d.a == 0) { img.put(x, y, s); return; }
    const int sa = s.a, da = d.a * (255 - sa) / 255, oa = sa + da;
    auto ch = [&](int sc, int dc) { return (sc * sa + dc * da) / oa; };
    img.put(x, y, rgb(ch(s.r, d.r), ch(s.g, d.g), ch(s.b, d.b), oa));
}

// Composite a whole layer, its alpha scaled by alphaPct.
void layerOver(Pix& img, const Pix& layer, int alphaPct = 100) {
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            Color c = layer.get(x, y);
            if (c.a == 0) continue;
            c.a = static_cast<uint8_t>(c.a * alphaPct / 100);
            blendOver(img, x, y, c);
        }
}

// --- Heat fields --------------------------------------------------------------------

struct Field {
    std::vector<float> v = std::vector<float>(static_cast<size_t>(W) * H, 0.0f);

    float get(int x, int y) const { return (x >= 0 && y >= 0 && x < W && y < H) ? v[y * W + x] : 0.0f; }
    void raise(int x, int y, float s) {
        if (x >= 0 && y >= 0 && x < W && y < H) v[y * W + x] = std::max(v[y * W + x], s);
    }

    // A dome: s at the centre, 0 at the edge (merged by max).
    void blob(float cx, float cy, float rx, float ry, float s) {
        if (rx <= 0 || ry <= 0) return;
        for (int y = static_cast<int>(std::floor(cy - ry)); y <= static_cast<int>(cy + ry); ++y)
            for (int x = static_cast<int>(std::floor(cx - rx)); x <= static_cast<int>(cx + rx); ++x) {
                const float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry, d2 = dx * dx + dy * dy;
                if (d2 < 1) raise(x, y, s * (1 - d2));
            }
    }
    // A tapered stroke from (x0,y0) along `ang`: radius w0 -> w1, heat s0 -> s1.
    void ray(float x0, float y0, float ang, float len, float w0, float w1, float s0, float s1) {
        const float c = fcos(ang), s = fsin(ang);
        const int steps = static_cast<int>(len * 2) + 1;
        for (int i = 0; i <= steps; ++i) {
            const float t = static_cast<float>(i) / steps, r = w0 + (w1 - w0) * t;
            blob(x0 + c * len * t, y0 + s * len * t, r, r, s0 + (s1 - s0) * t);
        }
    }
    // A ring of radius R, half-thickness th; `gaps` (0..1) of its 10-degree arcs dropped.
    void ring(float cx, float cy, float R, float th, float s, float gaps = 0, uint64_t seed = 0) {
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                const float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
                const float d = std::fabs(std::sqrt(dx * dx + dy * dy) - R);
                if (d >= th) continue;
                if (gaps > 0) {
                    const int arc = static_cast<int>(std::floor((fatan2(dy, dx) + PI) / (10 * DEG)));
                    if (hash01(seed, static_cast<uint64_t>(arc)) < gaps) continue;
                }
                raise(x, y, s * (1 - d / th));
            }
    }
    // A glowing pixel with a dimmer plus around it.
    void ember(float x, float y, float s) {
        const int ix = static_cast<int>(std::floor(x)), iy = static_cast<int>(std::floor(y));
        raise(ix, iy, s);
        raise(ix + 1, iy, s * 0.55f); raise(ix - 1, iy, s * 0.55f);
        raise(ix, iy + 1, s * 0.55f); raise(ix, iy - 1, s * 0.55f);
    }
    // n embers scattered on a ring of radius R (+-spread).
    void embers(float cx, float cy, float R, float spread, int n, float s, uint64_t seed) {
        for (int k = 0; k < n; ++k) {
            const float a = hash01(seed, k, 1) * TAU, r = R + (hash01(seed, k, 2) - 0.5f) * 2 * spread;
            ember(cx + fcos(a) * r, cy + fsin(a) * r, s * (0.8f + 0.3f * hash01(seed, k, 3)));
        }
    }
    // Hashed per-pixel jitter on the lit pixels: crunchy band edges, frame flicker.
    void noise(float amp, uint64_t seed) {
        for (int i = 0; i < W * H; ++i)
            if (v[i] > 0) v[i] += (hash01(seed, static_cast<uint64_t>(i)) - 0.5f) * 2 * amp;
    }
    // Light from above: lit pixels gain k per row above `y0`.
    void topLight(float y0, float k) {
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                if (v[y * W + x] > 0) v[y * W + x] += (y0 - y) * k;
    }
};

struct Stop {
    float t;
    Color c;
};
// Map a field through colour bands (stops sorted by t, highest first) onto img.
template <int N>
void paintRamp(Pix& img, const Field& f, const Stop (&stops)[N], int alphaPct = 100) {
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const float v = f.get(x, y);
            for (int i = 0; i < N; ++i)
                if (v >= stops[i].t) {
                    Color c = stops[i].c;
                    c.a = static_cast<uint8_t>(c.a * alphaPct / 100);
                    blendOver(img, x, y, c);
                    break;
                }
        }
}

// --- Palettes --------------------------------------------------------------------------

const Stop FIRE[] = {{0.92f, rgb(255, 255, 232)}, {0.76f, rgb(255, 236, 122)}, {0.56f, rgb(255, 172, 52)},
                     {0.38f, rgb(238, 96, 34)},   {0.22f, rgb(172, 42, 36, 235)}, {0.10f, rgb(96, 26, 42, 175)}};
const Stop SMOKE_DARK[] = {{0.6f, rgb(120, 110, 112, 190)}, {0.35f, rgb(86, 78, 84, 160)}, {0.15f, rgb(56, 50, 58, 110)}};
const Stop STEEL[] = {{0.85f, rgb(255, 255, 255)}, {0.66f, rgb(214, 242, 255)}, {0.48f, rgb(140, 204, 255, 240)},
                      {0.30f, rgb(78, 132, 222, 205)}, {0.12f, rgb(48, 68, 160, 145)}};
const Stop IMPACT[] = {{0.90f, rgb(255, 255, 240)}, {0.72f, rgb(255, 246, 150)}, {0.52f, rgb(255, 198, 60)},
                       {0.34f, rgb(240, 118, 40)},  {0.18f, rgb(150, 52, 40, 225)}, {0.08f, rgb(80, 30, 40, 155)}};
const Stop SPARK[] = {{0.85f, rgb(255, 255, 255)}, {0.65f, rgb(255, 250, 180)}, {0.45f, rgb(255, 212, 80)},
                      {0.25f, rgb(222, 140, 40, 220)}, {0.10f, rgb(140, 70, 40, 145)}};
const Stop DUST[] = {{0.75f, rgb(236, 224, 198, 240)}, {0.50f, rgb(198, 180, 150, 230)},
                     {0.30f, rgb(150, 132, 110, 210)}, {0.12f, rgb(104, 90, 80, 155)}};
const Stop EARTH[] = {{0.70f, rgb(226, 206, 168, 235)}, {0.45f, rgb(186, 160, 120, 220)},
                      {0.25f, rgb(140, 112, 84, 200)}, {0.10f, rgb(96, 76, 62, 140)}};
const Stop ICE[] = {{0.90f, rgb(255, 255, 255)}, {0.72f, rgb(222, 248, 255)}, {0.54f, rgb(150, 214, 250)},
                    {0.38f, rgb(90, 150, 232, 240)}, {0.22f, rgb(52, 84, 176, 215)}, {0.12f, rgb(36, 50, 120, 160)}};
const Stop MIST[] = {{0.20f, rgb(200, 235, 255, 90)}, {0.10f, rgb(170, 210, 250, 40)}};
const Stop POISON[] = {{0.85f, rgb(214, 255, 140)}, {0.68f, rgb(150, 222, 72)}, {0.50f, rgb(88, 172, 62)},
                       {0.34f, rgb(66, 118, 70, 240)}, {0.20f, rgb(96, 52, 120, 215)}, {0.08f, rgb(64, 34, 86, 150)}};
const Stop DAWN[] = {{0.90f, rgb(255, 255, 246)}, {0.74f, rgb(255, 248, 196)}, {0.56f, rgb(255, 224, 120, 240)},
                     {0.38f, rgb(255, 184, 80, 205)}, {0.22f, rgb(244, 136, 72, 160)}, {0.10f, rgb(210, 96, 90, 100)}};
const Stop BLINK[] = {{0.86f, rgb(255, 255, 255)}, {0.68f, rgb(246, 226, 255)}, {0.50f, rgb(214, 170, 250)},
                      {0.34f, rgb(168, 118, 232, 235)}, {0.20f, rgb(110, 70, 182, 200)}, {0.08f, rgb(70, 42, 130, 140)}};
const Stop GLOW_GREEN[] = {{0.60f, rgb(170, 255, 170, 190)}, {0.35f, rgb(90, 220, 110, 140)}, {0.15f, rgb(40, 150, 80, 85)}};
const Stop AURA_GREY[] = {{0.85f, rgb(255, 255, 255, 245)}, {0.65f, rgb(236, 236, 236, 215)},
                          {0.45f, rgb(196, 196, 196, 185)}, {0.27f, rgb(150, 150, 150, 150)}, {0.10f, rgb(110, 110, 110, 100)}};
const Stop SMOKE[] = {{0.85f, rgb(255, 255, 255)}, {0.62f, rgb(230, 228, 238)}, {0.42f, rgb(186, 184, 204)},
                      {0.24f, rgb(136, 132, 160, 235)}, {0.10f, rgb(90, 86, 114, 190)}};

uint64_t seedOf(int clip, int frame, int salt = 0) {
    return hashKey(0xF5u, static_cast<uint64_t>(clip) * 64 + frame, static_cast<uint64_t>(salt));
}

// A four-point twinkle: white centre, arms of length len fading in `arm`.
void sparkle(Pix& img, int x, int y, int len, Color arm) {
    blendOver(img, x, y, rgb(255, 255, 255));
    for (int i = 1; i <= len; ++i) {
        Color c = arm;
        c.a = static_cast<uint8_t>(arm.a * (len + 1 - i) / (len + 1));
        blendOver(img, x + i, y, c); blendOver(img, x - i, y, c);
        blendOver(img, x, y + i, c); blendOver(img, x, y - i, c);
    }
    if (len >= 3) {
        Color d = arm;
        d.a = static_cast<uint8_t>(arm.a / 2);
        blendOver(img, x + 1, y + 1, d); blendOver(img, x - 1, y - 1, d);
        blendOver(img, x + 1, y - 1, d); blendOver(img, x - 1, y + 1, d);
    }
}

// =============================================================================
// The clips
// =============================================================================

void paintFireball(Pix& img, int f) {
    const float ph = TAU * f / 6;
    Field h;
    // Three strands of flame trailing to the left, the middle one longest.
    for (int s = 0; s < 3; ++s) {
        const float yoff = (s - 1) * 4.0f, lenK = s == 1 ? 1.0f : 0.72f, rK = s == 1 ? 1.0f : 0.72f;
        for (int i = 0; i < 9; ++i) {
            const float t = i / 8.0f * lenK;
            const float cx = 30 - t * 27;
            const float cy = 24 + yoff * (0.25f + t) + fsin(ph + i * 0.9f + s * 2.1f) * (0.4f + t * 3.2f);
            const float r = 7.5f * (1 - t * 0.78f) * rK;
            h.blob(cx, cy, r, r * 0.85f, 1.0f - t * 0.72f);
        }
    }
    const float pulse = 0.7f * fsin(ph * 2);
    h.blob(31, 24, 8.5f + pulse, 8.0f + pulse, 1.2f);
    h.noise(0.07f, seedOf(FX_FIREBALL, f));
    // Embers shed behind.
    for (int k = 0; k < 4; ++k) {
        const float age = static_cast<float>((f + k * 3) % 6);
        h.ember(18 - age * 2.6f - k * 1.5f, 24 + (hash01(7, k) - 0.5f) * 14 + fsin(ph + k) * 1.5f, 0.85f - age * 0.08f);
    }
    paintRamp(img, h, FIRE);
}

void paintFireballHit(Pix& img, int f) {
    const float cx = 24, cy = 24;
    const uint64_t seed = seedOf(FX_FIREBALL_HIT, 0);
    Field h, smoke;
    switch (f) {
    case 0:
        h.blob(cx, cy, 8, 8, 1.35f);
        for (int k = 0; k < 4; ++k) h.ray(cx, cy, (45 + 90 * k) * DEG, 12, 2.6f, 0.6f, 1.1f, 0.45f);
        break;
    case 1:
        h.blob(cx, cy, 13, 13, 1.25f);
        for (int k = 0; k < 8; ++k)
            h.ray(cx, cy, (k * 45 + 10 + hash01(seed, k) * 14) * DEG, k % 2 ? 16.0f : 22.0f, 3.0f, 0.6f, 1.05f, 0.35f);
        break;
    case 2:
        h.blob(cx, cy, 11, 11, 0.6f);
        h.ring(cx, cy, 13, 5, 0.95f);
        for (int k = 0; k < 8; ++k) {
            const float a = (k * 45 + 25 + hash01(seed, k, 5) * 10) * DEG;
            h.ray(cx + fcos(a) * 11, cy + fsin(a) * 11, a, 11, 1.6f, 0.5f, 0.8f, 0.3f);
        }
        h.embers(cx, cy, 19, 2, 6, 0.9f, seed + 2);
        break;
    case 3:
        smoke.blob(cx, cy, 12, 11, 0.5f);
        h.ring(cx, cy, 17, 3.2f, 0.62f, 0.35f, seed + 3);
        h.embers(cx, cy, 20, 2.5f, 9, 0.85f, seed + 3);
        break;
    default:
        for (int k = 0; k < 5; ++k) {
            const float a = (k * 72 + 20) * DEG;
            smoke.blob(cx + fcos(a) * 9, cy + fsin(a) * 8 - 3, 6, 5, 0.75f);
        }
        smoke.blob(cx, cy - 4, 7, 6, 0.65f);
        h.embers(cx, cy, 22, 1.5f, 6, 0.7f, seed + 4);
        break;
    }
    smoke.noise(0.08f, seedOf(FX_FIREBALL_HIT, f, 1));
    h.noise(0.06f, seedOf(FX_FIREBALL_HIT, f));
    paintRamp(img, smoke, SMOKE_DARK);
    paintRamp(img, h, FIRE);
}

void paintSlash(Pix& img, int f) {
    struct Phase { float a0, a1, th, s, breakup; };
    static const Phase P[4] = {{-88, -28, 4.0f, 1.0f, 0.0f},
                               {-88, 66, 8.0f, 1.18f, 0.0f},
                               {-45, 72, 5.5f, 0.92f, 0.22f},
                               {12, 78, 2.6f, 0.66f, 0.5f}};
    const Phase& p = P[f];
    const float cx = 14, cy = 24, R = 20.5f;
    const uint64_t seed = seedOf(FX_SLASH, f);
    Field h;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            const float r = std::sqrt(dx * dx + dy * dy), a = fatan2(dy, dx) / DEG;
            if (a < p.a0 || a > p.a1) continue;
            const float u = (a - p.a0) / (p.a1 - p.a0);      // 0 = tail, 1 = blade (leading)
            const float thick = p.th * (u < 0.78f ? 0.2f + 0.8f * u / 0.78f : (1 - u) / 0.22f) + 0.5f;
            const float depth = R - r;
            if (depth < -0.6f || depth > thick) continue;
            float v = p.s * (1 - clamp01(depth / thick) * 0.88f);
            // Speed lines along the arc, and a ragged break-up as it fades.
            v *= 0.82f + 0.18f * hash01(seed, static_cast<uint64_t>(r * 1.4f));
            if (p.breakup > 0 && hash01(seed + 1, static_cast<uint64_t>(r), static_cast<uint64_t>(a / 7 + 20)) < p.breakup)
                v *= 0.35f;
            h.raise(x, y, v);
        }
    if (f >= 1) {   // a glint at the blade's leading edge
        const float a = (p.a1 - 6) * DEG;
        h.ember(cx + fcos(a) * (R - 1), cy + fsin(a) * (R - 1), 1.2f);
    }
    paintRamp(img, h, STEEL);
}

// An 8-point star: four long points at rot (+90s), four shorter between.
void starField(Field& h, float cx, float cy, float rin, float rout, float rot, float s, float hollow) {
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const float dx = x + 0.5f - cx, dy = y + 0.5f - cy, r = std::sqrt(dx * dx + dy * dy);
            const float c4 = fcos(4 * (fatan2(dy, dx) - rot));
            float L = std::max(0.0f, c4), S = std::max(0.0f, -c4);
            L = L * L * L; S = S * S * S;
            const float R = rin + (rout - rin) * (L + 0.5f * S);
            if (r >= R) continue;
            const float q = r / R;
            float v = s * (1 - q * q * 0.85f);
            if (hollow > 0 && q < hollow) v *= q / hollow;
            h.raise(x, y, v);
        }
}

// Dust kicked up on the ground: puffs spreading from x = cx.
void dustPuffs(Pix& img, float cx, float spread, float r, float s, uint64_t seed) {
    Field d;
    const float y = GROUND_Y - r * 0.6f;
    d.blob(cx - spread, y, r, r * 0.8f, s);
    d.blob(cx + spread, y, r, r * 0.8f, s);
    d.blob(cx - spread * 0.5f, y + 1, r * 0.7f, r * 0.6f, s * 0.9f);
    d.blob(cx + spread * 0.5f, y + 1, r * 0.7f, r * 0.6f, s * 0.9f);
    d.topLight(y, 0.03f);
    d.noise(0.06f, seed);
    paintRamp(img, d, DUST);
}

void paintKickImpact(Pix& img, int f) {
    const float cx = 24, cy = 21;
    Field h;
    switch (f) {
    case 0: starField(h, cx, cy, 4, 12, 0.3f, 1.3f, 0); break;
    case 1:
        starField(h, cx, cy, 7, 22, 0.3f, 1.22f, 0);
        for (int k = 0; k < 4; ++k)
            h.ray(cx + fcos(0.3f + (45 + 90 * k) * DEG) * 13, cy + fsin(0.3f + (45 + 90 * k) * DEG) * 13,
                  0.3f + (45 + 90 * k) * DEG, 8, 1.2f, 0.4f, 0.75f, 0.3f);
        break;
    case 2:
        starField(h, cx, cy, 6, 18, 0.42f, 0.9f, 0.55f);
        dustPuffs(img, cx, 9, 5, 0.9f, seedOf(FX_KICK_IMPACT, f, 1));
        break;
    default:
        starField(h, cx, cy - 2, 3, 10, 0.55f, 0.62f, 0.6f);
        dustPuffs(img, cx, 14, 6.5f, 0.8f, seedOf(FX_KICK_IMPACT, f, 1));
        break;
    }
    h.noise(0.05f, seedOf(FX_KICK_IMPACT, f));
    paintRamp(img, h, IMPACT);
}

void paintHitSpark(Pix& img, int f) {
    const float cx = 24, cy = 24;
    Field h;
    if (f == 0) {
        h.blob(cx, cy, 4.5f, 4.5f, 1.35f);
        for (int k = 0; k < 4; ++k) h.ray(cx, cy, k * 90 * DEG, 10, 1.7f, 0.5f, 1.15f, 0.5f);
    } else if (f == 1) {
        h.blob(cx, cy, 5.5f, 5.5f, 1.25f);
        for (int k = 0; k < 8; ++k)
            h.ray(cx, cy, (k * 45 + 22.5f) * DEG, k % 2 ? 10.0f : 16.0f, 2.1f, 0.5f, 1.1f, 0.35f);
    } else {
        h.blob(cx, cy, 2.5f, 2.5f, 0.75f);
        for (int k = 0; k < 7; ++k) {
            const float a = (k * 51 + hash01(31, k) * 20) * DEG, r = 11 + hash01(32, k) * 5;
            h.ray(cx + fcos(a) * (r - 3), cy + fsin(a) * (r - 3), a, 3, 1.1f, 0.5f, 0.95f, 0.5f);
        }
    }
    paintRamp(img, h, SPARK);
}

void paintDust(Pix& img, int f) {
    const float r = 4.5f + f * 1.7f, y = GROUND_Y - 3 - f * 2.0f, s = 1.0f - f * 0.14f, sp = 5 + f * 2.4f;
    Field d;
    d.blob(24, y, r * 1.1f, r * 0.9f, s);
    d.blob(24 - sp, y + 2 + f * 0.4f, r * 0.8f, r * 0.7f, s * 0.92f);
    d.blob(24 + sp, y + 2 + f * 0.4f, r * 0.8f, r * 0.7f, s * 0.92f);
    d.blob(22, y - r * 0.6f, r * 0.65f, r * 0.6f, s * 0.95f);
    for (int y2 = 0; y2 < H; ++y2)   // light from the top-left
        for (int x = 0; x < W; ++x)
            if (d.v[y2 * W + x] > 0) d.v[y2 * W + x] += ((24 - x) + (y - y2)) * 0.012f;
    d.noise(0.05f + f * 0.035f, seedOf(FX_DUST, f));
    paintRamp(img, d, DUST);
}

// A crystal shard: a long diamond from (x0,y0) along ang, one facet lit.
void shard(Field& h, float x0, float y0, float ang, float len, float wmax, float s, float breakAt = -1) {
    const float c = fcos(ang), sn = fsin(ang);
    const float ext = len + wmax + 1;
    for (int y = static_cast<int>(y0 - ext); y <= static_cast<int>(y0 + ext); ++y)
        for (int x = static_cast<int>(x0 - ext); x <= static_cast<int>(x0 + ext); ++x) {
            const float dx = x + 0.5f - x0, dy = y + 0.5f - y0;
            const float along = dx * c + dy * sn, perp = -dx * sn + dy * c;
            const float t = along / len;
            if (t < 0 || t > 1) continue;
            if (breakAt >= 0 && std::fabs(t - breakAt) < 0.07f) continue;
            const float w = wmax * (t < 0.3f ? t / 0.3f : (1 - t) / 0.7f) + 0.55f;
            if (std::fabs(perp) >= w) continue;
            float v = s * (1 - std::fabs(perp) / w * 0.55f) * (1 - t * 0.3f);
            v += perp < 0 ? 0.12f : -0.06f;
            h.raise(x, y, v);
        }
}

void paintFrost(Pix& img, int f) {
    const float cx = 24, cy = 24, rot = -90 * DEG;
    const uint64_t seed = seedOf(FX_FROST, 0);
    Field h, mist;
    switch (f) {
    case 0:
        h.blob(cx, cy, 3.5f, 3.5f, 1.2f);
        for (int k = 0; k < 6; ++k) shard(h, cx, cy, rot + k * 60 * DEG, 8, 1.3f, 1.05f);
        break;
    case 1:
        mist.blob(cx, cy, 13, 13, 0.3f);
        h.blob(cx, cy, 5, 5, 1.15f);
        for (int k = 0; k < 6; ++k) shard(h, cx, cy, rot + k * 60 * DEG, 15, 3.2f, 1.1f);
        break;
    case 2:
        mist.blob(cx, cy, 18, 18, 0.28f);
        h.blob(cx, cy, 6, 6, 1.05f);
        for (int k = 0; k < 6; ++k) {
            shard(h, cx, cy, rot + k * 60 * DEG, 21, 4.2f, 1.05f);
            shard(h, cx, cy, rot + (k * 60 + 30) * DEG, 11, 2.2f, 0.9f);
        }
        break;
    case 3:
        mist.blob(cx, cy, 15, 15, 0.2f);
        for (int k = 0; k < 6; ++k) {
            const float a = rot + k * 60 * DEG;
            shard(h, cx + fcos(a) * 3, cy + fsin(a) * 3, a, 20, 4.0f, 0.85f, 0.35f + hash01(seed, k) * 0.3f);
            shard(h, cx + fcos(a + 30 * DEG) * 4, cy + fsin(a + 30 * DEG) * 4, a + 30 * DEG, 8, 1.8f, 0.7f);
        }
        break;
    default:
        for (int k = 0; k < 8; ++k) {
            const float a = (k * 45 + hash01(seed, k, 1) * 30) * DEG, r = 14 + hash01(seed, k, 2) * 6;
            shard(h, cx + fcos(a) * r, cy + fsin(a) * r, a + 0.4f, 5, 1.5f, 0.75f);
        }
        break;
    }
    h.noise(0.04f, seedOf(FX_FROST, f));
    mist.noise(0.05f, seedOf(FX_FROST, f, 1));
    paintRamp(img, mist, MIST);
    paintRamp(img, h, ICE);
    if (f >= 2) {
        static const int SP[5][2] = {{8, 10}, {39, 13}, {12, 38}, {37, 36}, {24, 5}};
        for (int k = 0; k < 5; ++k)
            if ((k + f) % 2 == 0) sparkle(img, SP[k][0], SP[k][1] + (f - 2), f == 4 ? 2 : 3, rgb(170, 225, 255, 230));
    }
}

void paintPoisonCloud(Pix& img, int f) {
    const float ph = TAU * f / 6;
    static const float B[8][3] = {{24, 33, 9}, {13, 36, 7}, {35, 36, 7}, {17, 27, 7},
                                  {30, 26, 7.5f}, {7, 40, 5}, {41, 40, 5}, {24, 40, 8}};
    Field h;
    for (int i = 0; i < 8; ++i) {
        const float r = B[i][2] + 1.2f * fsin(ph + i * 1.9f);
        h.blob(B[i][0] + 0.6f * fsin(ph + i * 2.7f), B[i][1] + 0.8f * fsin(ph + i * 1.3f + 1), r * 1.1f, r, 0.84f);
    }
    // Clip at the floor so it sits on the ground.
    for (int y = GROUND_Y + 1; y < H; ++y)
        for (int x = 0; x < W; ++x) h.v[y * W + x] = 0;
    h.topLight(30, 0.026f);
    h.noise(0.05f, seedOf(FX_POISON_CLOUD, f));
    paintRamp(img, h, POISON);
    // Bubbles rise from the cloud and pop.
    const Color body = rgb(176, 244, 112), rim = rgb(44, 86, 50), shine = rgb(255, 255, 230);
    for (int k = 0; k < 4; ++k) {
        const int age = (f + k * 3 / 2 + k) % 6;
        const float bx = 10 + hash01(41, k) * 28, by = 30 - age * 3.0f - hash01(42, k) * 4;
        if (age == 5) {   // pop
            for (int d = 0; d < 4; ++d) {
                const int ox = d == 0 ? 3 : d == 1 ? -3 : 0, oy = d == 2 ? 3 : d == 3 ? -3 : 0;
                blendOver(img, static_cast<int>(bx) + ox, static_cast<int>(by) + oy, body);
            }
            continue;
        }
        const float r = 1.4f + age * 0.35f;
        Pix b;
        b.ellipse(bx, by, r, r, body);
        b.outline(rim);
        b.put(static_cast<int>(bx - r * 0.4f), static_cast<int>(by - r * 0.4f), shine);
        layerOver(img, b);
    }
}

void paintFireLine(Pix& img, int f) {
    const float ph = TAU * f / 6;
    Field h;
    auto wrap = [](float d) { return d - W * std::floor((d + W / 2.0f) / W); };
    auto tongues = [&](int n, float x0, float hBase, float hAmp, float wb, float s, int salt) {
        for (int i = 0; i < n; ++i) {
            const float xi = x0 + i * (static_cast<float>(W) / n) + 1.5f * fsin(i * 1.7f + salt);
            const float Hi = hBase + hAmp * fsin(ph + i * 2.3f + salt) + hAmp * 0.5f * fsin(2 * ph + i * 1.1f);
            for (int y = 0; y <= GROUND_Y; ++y) {
                const float up = static_cast<float>(GROUND_Y - y), vy = up / Hi;
                if (vy >= 1) continue;
                const float sway = fsin(ph + i * 1.3f + up * 0.22f + salt) * 1.8f * vy;
                const float w = wb * (1 - vy) + 0.6f;
                for (int x = 0; x < W; ++x) {
                    const float d = std::fabs(wrap(x + 0.5f - xi) - sway);
                    if (d < w) h.raise(x, y, (1 - d / w) * s * (1.15f - vy * 0.75f));
                }
            }
        }
    };
    tongues(4, 2, 34, 6, 8.0f, 0.78f, 9);      // tall dark flames at the back
    tongues(6, 4, 25, 6, 6.0f, 1.0f, 0);       // the flames
    tongues(6, 8, 13, 3, 3.6f, 1.12f, 5);      // hot short cores between them
    for (int y = GROUND_Y - 4; y <= GROUND_Y; ++y)   // the burning floor line
        for (int x = 0; x < W; ++x) h.raise(x, y, 0.9f - (GROUND_Y - y) * 0.08f);
    for (int k = 0; k < 3; ++k) {
        const int age = (f + 2 * k) % 6;
        h.ember(6 + 16 * k + hash01(51, k) * 8 + fsin(ph + k) * 1.5f, 14 - age * 2.2f, 0.85f - age * 0.07f);
    }
    h.noise(0.07f, seedOf(FX_FIRE_LINE, f));
    paintRamp(img, h, FIRE);
}

void paintQuake(Pix& img, int f) {
    const float cx = 24, cy = 24;
    static const float RING_R[5] = {7, 13, 18, 21, 23}, RING_T[5] = {3, 4, 4, 3, 2.5f},
                       RING_S[5] = {1.0f, 0.9f, 0.75f, 0.55f, 0.35f}, CRACK_L[5] = {9, 17, 21, 22, 22};
    const uint64_t seed = seedOf(FX_QUAKE, 0);
    // The dust ring rolling outward (under the cracks).
    Field d;
    d.ring(cx, cy, RING_R[f], RING_T[f], RING_S[f], f >= 3 ? 0.3f : 0.0f, seed + f);
    d.noise(0.08f, seedOf(FX_QUAKE, f));
    paintRamp(img, d, EARTH);
    // Cracks radiating from the centre, glowing hot while fresh.
    Pix cracks, glow;
    const Color dark = rgb(46, 30, 26, 240), hot = rgb(255, 160, 64);
    const float L = CRACK_L[f];
    const float glowUpTo = f == 0 ? 1.0f : f == 1 ? 0.66f : f == 2 ? 0.33f : 0.0f;
    for (int k = 0; k < 7; ++k) {
        const float a0 = k * TAU / 7 + hash01(seed, k) * 0.4f;
        float px = cx, py = cy;
        for (int j = 1; j <= 6; ++j) {
            const float a = a0 + (hash01(seed, k, j) - 0.5f) * 0.6f, r = L * j / 6;
            const float nx = cx + fcos(a) * r, ny = cy + fsin(a) * r;
            cracks.line(px, py, nx, ny, dark, j <= 3 ? 2 : 1);
            if (static_cast<float>(j) / 6 <= glowUpTo) glow.line(px, py, nx, ny, hot, 1);
            if (j == 3 && f >= 1) {   // a branch
                const float ba = a + (k % 2 ? 0.7f : -0.7f);
                cracks.line(nx, ny, nx + fcos(ba) * L / 4, ny + fsin(ba) * L / 4, dark, 1);
            }
            px = nx; py = ny;
        }
    }
    layerOver(img, cracks, f == 4 ? 60 : 100);
    layerOver(img, glow);
    // Rubble thrown on the ring.
    if (f >= 1 && f <= 3) {
        const Color rock = rgb(150, 120, 90), lit = rgb(200, 174, 134), shadow = rgb(52, 38, 34);
        for (int k = 0; k < 10; ++k) {
            const float a = (k * 36 + hash01(seed, k, 9) * 20) * DEG, r = RING_R[f] + (hash01(seed, k, 10) - 0.5f) * 3;
            const int x = static_cast<int>(cx + fcos(a) * r), y = static_cast<int>(cy + fsin(a) * r);
            blendOver(img, x, y, lit); blendOver(img, x + 1, y, rock);
            blendOver(img, x, y + 1, rock); blendOver(img, x + 1, y + 1, shadow);
            if (k % 3 == 0) { blendOver(img, x + 2, y + 1, shadow); blendOver(img, x + 2, y, rock); }
        }
    }
}

void paintFlash(Pix& img, int f) {
    const float cx = 24, cy = 24;
    static const float RC[4] = {6, 11, 14, 10}, SC[4] = {1.3f, 1.3f, 1.1f, 0.72f},
                       LEN[4] = {13, 27, 32, 26}, SR[4] = {1.0f, 1.1f, 0.92f, 0.55f};
    const float rot = f * 0.12f;
    Field h;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const float dx = x + 0.5f - cx, dy = y + 0.5f - cy, r = std::sqrt(dx * dx + dy * dy);
            const float a = fatan2(dy, dx) - rot;
            float sharp = std::max(0.0f, fcos(12 * a));
            sharp *= sharp; sharp *= sharp; sharp *= sharp;
            const float len = LEN[f] * (fcos(6 * a) > 0 ? 1.0f : 0.62f);
            const float rayV = SR[f] * sharp * (1 - r / len);
            const float q = r / RC[f], coreV = SC[f] * (1 - q * q);
            const float haloV = 0.4f * SR[f] * (1 - r / (LEN[f] * 0.75f));
            const float v = std::max({rayV, coreV, haloV});
            if (v > 0) h.raise(x, y, v);
        }
    if (f == 2) h.ring(cx, cy, 18, 2, 0.5f);
    h.noise(0.03f, seedOf(FX_FLASH, f));
    paintRamp(img, h, DAWN);
}

void paintTeleport(Pix& img, int f) {
    const float cx = 24, cy = 28;
    const uint64_t seed = seedOf(FX_TELEPORT, 0);
    Field h;
    auto puffRing = [&](float R, float ry, float r, float s, int every) {
        for (int k = 0; k < 8; ++k) {
            if (every > 1 && k % every) continue;
            const float a = (k * 45 + 10) * DEG;
            h.blob(cx + fcos(a) * R, cy + fsin(a) * ry, r, r, s);
        }
    };
    switch (f) {
    case 0:
        h.blob(cx, cy - 4, 2.4f, 20, 1.3f);
        h.blob(cx, GROUND_Y - 2, 10, 2.5f, 0.75f);
        break;
    case 1:
        h.blob(cx, cy - 4, 4.5f, 21, 1.15f);
        puffRing(10, 8, 5, 0.95f, 1);
        break;
    case 2:
        h.blob(cx, cy, 5, 5, 0.6f);
        puffRing(14, 11, 5, 0.85f, 1);
        break;
    case 3: puffRing(17, 13, 3.6f, 0.7f, 2); break;
    default: puffRing(19, 15, 2.2f, 0.55f, 3); break;
    }
    h.topLight(cy, 0.01f);
    h.noise(0.05f, seedOf(FX_TELEPORT, f));
    paintRamp(img, h, BLINK);
    if (f >= 1) {
        const int n = f == 1 ? 2 : f + 2;
        for (int k = 0; k < n; ++k) {
            const float a = hash01(seed, k) * TAU, r = 12 + hash01(seed, k, 1) * 9 + f;
            sparkle(img, static_cast<int>(cx + fcos(a) * r), static_cast<int>(cy + fsin(a) * r * 0.85f),
                    f >= 4 ? 1 : (k % 2 ? 2 : 3), rgb(220, 170, 255, 235));
        }
    }
}

void paintRegen(Pix& img, int f) {
    static const float SX[7] = {9, 16, 23, 30, 38, 13, 34};
    static const int SIZE_BY_AGE[5] = {1, 2, 3, 2, 1};
    Field glow;
    glow.blob(24, GROUND_Y - 1, 15, 3.5f, 0.55f + 0.1f * fsin(TAU * f / 5));
    struct Spot { int x, y, size, kind; };
    Spot spots[7];
    for (int k = 0; k < 7; ++k) {
        const int age = (f + k * 2) % 5;
        spots[k] = {static_cast<int>(SX[k] + fsin(age * 1.3f + k) * 1.5f),
                    static_cast<int>(42 - age * 8 - hash01(61, k) * 4), SIZE_BY_AGE[age], k % 2};
        glow.blob(spots[k].x + 0.5f, spots[k].y + 0.5f, spots[k].size + 3.0f, spots[k].size + 3.0f, 0.5f);
    }
    paintRamp(img, glow, GLOW_GREEN);
    const Color white = rgb(255, 255, 255), light = rgb(170, 255, 160), rim = rgb(26, 96, 56, 230);
    for (const Spot& s : spots) {
        if (s.kind == 0) {   // a heal cross
            Pix c;
            const int L = s.size + 1, t = s.size >= 3 ? 1 : 0;
            c.rect(static_cast<float>(s.x - L), static_cast<float>(s.y - t), static_cast<float>(s.x + L),
                   static_cast<float>(s.y + t), light);
            c.rect(static_cast<float>(s.x - t), static_cast<float>(s.y - L), static_cast<float>(s.x + t),
                   static_cast<float>(s.y + L), light);
            c.rect(static_cast<float>(s.x - t), static_cast<float>(s.y - t), static_cast<float>(s.x + t),
                   static_cast<float>(s.y + t), white);
            c.outline(rim);
            layerOver(img, c);
        } else {
            sparkle(img, s.x, s.y, s.size + 1, rgb(120, 240, 130, 235));
        }
    }
}

void paintAura(Pix& img, int f) {
    const float ph = TAU * f / 6, cx = 24, cy = 30, rx = 11, ry = 15;
    Field h;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry;
            const float e = std::sqrt(dx * dx + dy * dy);
            if (e < 0.78f) continue;
            const float a = fatan2(dy, dx), up = clamp01(-dy / (e + 0.001f));
            const float t1 = 0.5f + 0.5f * fsin(6 * a + ph), t2 = 0.5f + 0.5f * fsin(11 * a - 2 * ph + 1.3f);
            const float ext = 0.2f + (0.22f + 0.95f * up) * (0.6f * t1 * t1 + 0.4f * t2);
            float v;
            if (e < 0.88f) v = (e - 0.78f) / 0.1f * 0.9f;
            else v = 0.9f - (e - 0.88f) / ext * 0.82f;
            if (v > 0) h.raise(x, y, v);
        }
    // Sparks drifting up off the flames.
    for (int k = 0; k < 5; ++k) {
        const int age = (f + k * 5) % 6;
        const float a = (-150 + k * 30) * DEG;
        h.ember(cx + fcos(a) * rx * 1.15f + fsin(ph + k) * 1.2f, cy + fsin(a) * ry * 1.1f - age * 2.5f, 0.9f - age * 0.1f);
    }
    h.noise(0.05f, seedOf(FX_AURA, f));
    paintRamp(img, h, AURA_GREY);
}

void paintDecoyPoof(Pix& img, int f) {
    const float cx = 24, cy = 28;
    static const float CR[4] = {9, 11, 0, 0}, LR[4] = {6, 11, 15, 18}, LS[4] = {6, 7, 5.5f, 3.2f},
                       S[4] = {1.0f, 1.0f, 0.85f, 0.62f};
    Field h;
    if (CR[f] > 0) h.blob(cx, cy, CR[f], CR[f], S[f]);
    const int n = f == 0 ? 4 : 6;
    for (int k = 0; k < n; ++k) {
        const float a = (k * 360.0f / n + 15 + f * 10) * DEG;
        h.blob(cx + fcos(a) * LR[f], cy + fsin(a) * LR[f] * 0.85f, LS[f], LS[f], S[f]);
    }
    h.topLight(cy, 0.012f);
    h.noise(0.04f, seedOf(FX_DECOY_POOF, f));
    Pix p;
    paintRamp(p, h, SMOKE);
    if (f <= 1) p.outline(rgb(70, 60, 92, 215));
    layerOver(img, p);
    if (f == 1) sparkle(img, 30, 17, 4, rgb(255, 250, 200, 240));
    if (f == 2) { sparkle(img, 10, 14, 2, rgb(255, 250, 200, 220)); sparkle(img, 38, 40, 2, rgb(255, 250, 200, 220)); }
}

void paintHealHeart(Pix& img, int f) {
    static const float SCALE[4] = {5.5f, 9.5f, 8.5f, 7.5f}, CY[4] = {30, 25, 21, 16};
    static const int ALPHA[4] = {100, 100, 100, 70};
    const float s = SCALE[f], cx = 24, cy = CY[f];
    const Color red = rgb(232, 52, 72), lit = rgb(255, 142, 152), deep = rgb(168, 28, 58), glint = rgb(255, 255, 255);
    Pix p;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const float X = (x + 0.5f - cx) / s, Y = -(y + 0.5f - cy) / s + 0.1f;
            const float k = X * X + Y * Y - 1;
            if (k * k * k - X * X * Y * Y * Y > 0) continue;
            Color c = red;
            if ((X + 0.45f) * (X + 0.45f) + (Y - 0.55f) * (Y - 0.55f) < 0.12f) c = lit;
            else if (X - Y > 0.85f || Y < -0.55f) c = deep;
            p.put(x, y, c);
        }
    p.put(static_cast<int>(cx - s * 0.5f), static_cast<int>(cy - s * 0.62f), glint);
    if (s > 7) p.put(static_cast<int>(cx - s * 0.5f) + 1, static_cast<int>(cy - s * 0.62f), glint);
    p.outline(rgb(96, 18, 42));
    layerOver(img, p, ALPHA[f]);
    if (f >= 1) {
        static const int SP[3][2] = {{11, 12}, {38, 18}, {35, 6}};
        for (int k = 0; k < 3; ++k)
            if ((k + f) % 2 == 1 || f == 1)
                sparkle(img, SP[k][0], SP[k][1] + 10 - f * 4, f == 3 ? 1 : 2, rgb(255, 190, 200, 230));
    }
}

} // namespace

void paintFx(FxCanvas& c, int clip, int frame) {
    c.w = W; c.h = H;
    c.rgba.assign(static_cast<size_t>(W) * H * 4, 0);
    if (clip < 0 || clip >= FX_COUNT) return;
    frame = std::max(0, std::min(frame, fxClipFrames(clip) - 1));
    Pix img;
    switch (clip) {
    case FX_FIREBALL:     paintFireball(img, frame); break;
    case FX_FIREBALL_HIT: paintFireballHit(img, frame); break;
    case FX_SLASH:        paintSlash(img, frame); break;
    case FX_KICK_IMPACT:  paintKickImpact(img, frame); break;
    case FX_HIT_SPARK:    paintHitSpark(img, frame); break;
    case FX_DUST:         paintDust(img, frame); break;
    case FX_FROST:        paintFrost(img, frame); break;
    case FX_POISON_CLOUD: paintPoisonCloud(img, frame); break;
    case FX_FIRE_LINE:    paintFireLine(img, frame); break;
    case FX_QUAKE:        paintQuake(img, frame); break;
    case FX_FLASH:        paintFlash(img, frame); break;
    case FX_TELEPORT:     paintTeleport(img, frame); break;
    case FX_REGEN:        paintRegen(img, frame); break;
    case FX_AURA:         paintAura(img, frame); break;
    case FX_DECOY_POOF:   paintDecoyPoof(img, frame); break;
    case FX_HEAL_HEART:   paintHealHeart(img, frame); break;
    default: break;
    }
    for (int i = 0; i < W * H; ++i) {
        const Color p = img.px[i];
        c.rgba[i * 4] = p.r; c.rgba[i * 4 + 1] = p.g; c.rgba[i * 4 + 2] = p.b; c.rgba[i * 4 + 3] = p.a;
    }
}

PixelSheet generateFxSheet() {
    PixelSheet s;
    s.cols = FX_SHEET_COLS; s.rows = FX_SHEET_ROWS;
    s.width = W * s.cols; s.height = H * s.rows;
    s.rgba.assign(static_cast<size_t>(s.width) * s.height * 4, 0);
    for (int clip = 0; clip < FX_COUNT; ++clip)
        for (int f = 0; f < fxClipFrames(clip); ++f) {
            FxCanvas cell;
            paintFx(cell, clip, f);
            const int idx = fxFrame(clip, f);
            const int col = idx % FX_SHEET_COLS, row = idx / FX_SHEET_COLS;
            for (int y = 0; y < H; ++y)
                for (int x = 0; x < W; ++x)
                    for (int k = 0; k < 4; ++k)
                        s.rgba[((static_cast<size_t>(row) * H + y) * s.width + col * W + x) * 4 + k] =
                            cell.rgba[(static_cast<size_t>(y) * W + x) * 4 + k];
        }
    return s;
}

} // namespace cv
