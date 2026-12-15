// mochi_boss_sprites.cpp — see mochi_boss_sprites.h. The cat wizard, painted by code.
//
// Mochi is drawn from a small rig: a rump and a chest joined into one body, a
// head on a neck, four two-bone legs solved from hip to paw, a tail grown
// segment by segment from a bend profile, and two ears that can flick or lay
// flat. Each frame of each clip only sets the rig (Rig below); paintRig draws
// it. The tail, ears and whiskers of a frame are taken from the frame before,
// so they follow the body one beat late.
//
// No randomness and no libm trigonometry: the few angles go through dsin/dcos
// below (plain arithmetic), so desktop and WebAssembly paint the same pixels.
#include "mochi_boss_sprites.h"

#include <algorithm>
#include <cmath>

namespace cv {

namespace {

struct Color {
    uint8_t r = 0, g = 0, b = 0, a = 0;
};
const Color CLEAR = {0, 0, 0, 0};
const Color INK = {28, 22, 34, 255};   // outline, pupils — same as sprites.cpp

Color rgb(int r, int g, int b, int a = 255) {
    return {static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b),
            static_cast<uint8_t>(a)};
}
Color hex(uint32_t c) { return rgb((c >> 16) & 255, (c >> 8) & 255, c & 255); }
Color shade(Color c, int pct) {
    auto f = [pct](int v) { int x = v * pct / 100; return x > 255 ? 255 : (x < 0 ? 0 : x); };
    return rgb(f(c.r), f(c.g), f(c.b), c.a);
}
Color mixc(Color a, Color b, int pctB) {
    auto f = [pctB](int x, int y) { return x + (y - x) * pctB / 100; };
    return rgb(f(a.r, b.r), f(a.g, b.g), f(a.b, b.b), f(a.a, b.a));
}
bool same(Color a, Color b) { return a.a == b.a && a.r == b.r && a.g == b.g && a.b == b.b; }
bool isInk(Color c) { return c.a != 0 && c.r == INK.r && c.g == INK.g && c.b == INK.b; }

// The companion's palette (sprites.cpp, paintMochi).
const Color FUR = rgb(120, 118, 132), FUR_DARK = rgb(84, 82, 98), CHEST = rgb(236, 232, 226);
const Color EYE_GOLD = rgb(250, 200, 70), PINK = rgb(230, 160, 170), NOSE = rgb(230, 140, 150);
const Color WHISKER = rgb(214, 214, 224);
// The boss's own touches, ancient-Greek: a bronze cord with an owl coin (the
// owl of wisdom), a little laurel wreath and a philosopher's himation.
const Color COLLAR = rgb(150, 98, 46), GOLD = rgb(214, 156, 70), GOLD_HI = rgb(255, 228, 150);
const Color OWL = rgb(96, 60, 30);
const Color LAUREL = rgb(140, 176, 62), LAUREL_HI = rgb(220, 232, 120);
const Color HIMATION = rgb(170, 78, 52), MEANDER = rgb(240, 220, 180);

const int W = MOCHI_BOSS_W, H = MOCHI_BOSS_H;
const float GROUND = H - 2.0f;   // the lowest row of the paws; the outline takes the row below
const float PI = 3.14159265f;

// Deterministic sine/cosine (degrees): range reduction plus a Taylor series.
float dsin(float deg) {
    float x = deg;
    while (x > 180.0f) x -= 360.0f;
    while (x < -180.0f) x += 360.0f;
    if (x > 90.0f) x = 180.0f - x;
    if (x < -90.0f) x = -180.0f - x;
    float r = x * (PI / 180.0f), r2 = r * r;
    return r * (1 - r2 / 6 * (1 - r2 / 20 * (1 - r2 / 42 * (1 - r2 / 72 * (1 - r2 / 110)))));
}
float dcos(float deg) { return dsin(deg + 90.0f); }

struct V { float x = 0, y = 0; };
V v(float x, float y) { return {x, y}; }
V operator+(V a, V b) { return {a.x + b.x, a.y + b.y}; }
V lerpv(V a, V b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t}; }

// The pixel buffer and drawing kit (the same as sprites.cpp's Canvas), with an
// offset so a whole frame can be nudged (recoil, stagger).
struct Pix {
    std::vector<Color> px = std::vector<Color>(static_cast<size_t>(W) * H);
    float ox = 0, oy = 0;

    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < W && y < H; }
    Color get(int x, int y) const { return in(x, y) ? px[y * W + x] : CLEAR; }
    void put(int x, int y, Color c) { if (in(x, y)) px[y * W + x] = c; }
    bool solid(int x, int y) const { return get(x, y).a != 0; }

    void set(float x, float y, Color c) {
        put(static_cast<int>(std::floor(x + ox)), static_cast<int>(std::floor(y + oy)), c);
    }
    void rect(float x0, float y0, float x1, float y1, Color c) {
        int ax = static_cast<int>(std::floor(x0 + ox)), ay = static_cast<int>(std::floor(y0 + oy));
        int bx = static_cast<int>(std::floor(x1 + ox)), by = static_cast<int>(std::floor(y1 + oy));
        for (int y = ay; y <= by; ++y)
            for (int x = ax; x <= bx; ++x) put(x, y, c);
    }
    void ellipse(float cx, float cy, float rx, float ry, Color c) {
        cx += ox; cy += oy;
        for (int y = static_cast<int>(cy - ry - 1); y <= static_cast<int>(cy + ry + 1); ++y)
            for (int x = static_cast<int>(cx - rx - 1); x <= static_cast<int>(cx + rx + 1); ++x) {
                float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry;
                if (dx * dx + dy * dy <= 1.0f) put(x, y, c);
            }
    }
    void line(float x0, float y0, float x1, float y1, Color c, int width = 1) {
        x0 += ox; x1 += ox; y0 += oy; y1 += oy;
        int steps = static_cast<int>(std::max(std::fabs(x1 - x0), std::fabs(y1 - y0))) + 1;
        for (int i = 0; i <= steps; ++i) {
            float t = static_cast<float>(i) / steps;
            int x = static_cast<int>(std::floor(x0 + (x1 - x0) * t));
            int y = static_cast<int>(std::floor(y0 + (y1 - y0) * t));
            for (int dy = 0; dy < width; ++dy)
                for (int dx = 0; dx < width; ++dx) put(x + dx - width / 2, y + dy - width / 2, c);
        }
    }
    // A round stroke from a to b whose radius goes from r0 to r1.
    void tube(V a, V b, float r0, float r1, Color c) {
        float len = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y));
        int steps = static_cast<int>(len * 2) + 1;
        for (int s = 0; s <= steps; ++s) {
            float t = static_cast<float>(s) / steps;
            float r = r0 + (r1 - r0) * t;
            ellipse(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, r, r, c);
        }
    }
    void tri(V p0, V p1, V p2, Color c) {
        float minx = std::min({p0.x, p1.x, p2.x}), maxx = std::max({p0.x, p1.x, p2.x});
        float miny = std::min({p0.y, p1.y, p2.y}), maxy = std::max({p0.y, p1.y, p2.y});
        auto edge = [](V a, V b, float px, float py) {
            return (b.x - a.x) * (py - a.y) - (b.y - a.y) * (px - a.x);
        };
        for (int y = static_cast<int>(std::floor(miny)); y <= static_cast<int>(std::ceil(maxy)); ++y)
            for (int x = static_cast<int>(std::floor(minx)); x <= static_cast<int>(std::ceil(maxx)); ++x) {
                float px = x + 0.5f, py = y + 0.5f;
                float e0 = edge(p0, p1, px, py), e1 = edge(p1, p2, px, py), e2 = edge(p2, p0, px, py);
                if ((e0 >= 0 && e1 >= 0 && e2 >= 0) || (e0 <= 0 && e1 <= 0 && e2 <= 0))
                    set(static_cast<float>(x), static_cast<float>(y), c);
            }
    }

    void outline(Color c = INK) {
        std::vector<int> edge;
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                if (!solid(x, y) && (solid(x + 1, y) || solid(x - 1, y) || solid(x, y + 1) || solid(x, y - 1)))
                    edge.push_back(y * W + x);
        for (int i : edge) px[i] = c;
    }
    void rimLight() {
        std::vector<Color> out = px;
        auto open = [&](int x, int y) { return !solid(x, y) || isInk(get(x, y)); };
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                Color c = get(x, y);
                if (c.a == 0 || isInk(c)) continue;
                int pct = 100;
                if (open(x - 1, y) || open(x, y - 1)) pct = 118;
                if (open(x + 1, y)) pct = 80;
                else if (open(x, y + 1)) pct = 86;
                out[y * W + x] = shade(c, pct);
            }
        px = out;
    }
};

// =============================================================================
// The rig
// =============================================================================

enum Eyes { E_OPEN, E_HALF, E_SHUT, E_CONTENT, E_GLOW, E_WIDE, E_SQUEEZE, E_SLY };
enum Legs { LEGS_STAND, LEGS_SIT, LEGS_LIE, LEGS_CURL };
enum Feet { NEAR_FRONT, FAR_FRONT, NEAR_HIND, FAR_HIND };

struct Rig {
    V rump = v(22, 45), chest = v(39, 44);
    float rumpR = 8.0f, chestR = 7.5f, flat = 0.92f, wide = 1.0f;
    float arch = 0;              // a hump in the middle of the back (hurt)
    V head = v(47, 31);
    int face = 1;                // 1 three-quarter right, 0 to the camera, -1 looking back
    int eyes = E_OPEN;
    bool mouth = false;          // open: a hiss or a gasp
    int legs = LEGS_STAND;
    V foot[4] = {v(42, GROUND), v(39, GROUND), v(22, GROUND), v(19, GROUND)};
    float blade[2] = {0, 0};     // shoulder blades rising above the back (near, far)
    bool pawUp = false;          // the near front paw raised (shows its pads)
    // Secondary motion — copied from the previous frame.
    float tailA0 = -110, tailCurl = 0, tailSway = 0, tailLen = 24, tailPuff = 0;
    float earBack = 0, earFlick = 0, whisk = 0;
    // Effects.
    float puff = 0;              // fur on end
    bool flash = false;          // hurt flash
    int glyph = 0, aura = 0;     // cast: glyph stage 0-4, aura density 0-3
    bool smear = false, dust = false, motes = false, glint = false;
};

// Two-bone leg from hip to foot, knee pushed backward (-x) when the leg is
// shorter than its full length.
void leg(Pix& c, V hip, V foot, float len, float r0, float r1, Color col, Color paw, float bend = 1.0f) {
    float dx = foot.x - hip.x, dy = foot.y - hip.y;
    float d = std::sqrt(dx * dx + dy * dy);
    V knee = lerpv(hip, foot, 0.5f);
    if (d > 0.01f && d < len) {
        float h = std::sqrt(len * len * 0.25f - d * d * 0.25f) * bend;
        knee = knee + v(-dy / d * h, dx / d * h);
    }
    c.tube(hip, knee, r0, (r0 + r1) * 0.5f, col);
    c.tube(knee, foot + v(0, -1), (r0 + r1) * 0.5f, r1, col);
    c.ellipse(foot.x + 0.8f, foot.y - 0.7f, r1 + 0.9f, 1.4f, paw);
}

// The tail: N segments from the base, each turning a little more. `rim`
// draws an ink rim first (for a tail lying over the body, same fur colour).
void tail(Pix& c, const Rig& r, V base, bool rim = false) {
    const int N = 12;
    const float CURL_SUM = 506.0f / 144.0f;   // sum of (i/N)^2: tailCurl is the tip's total turn, degrees
    for (int pass = rim ? 0 : 1; pass < 2; ++pass) {
        float seg = r.tailLen / N, ang = r.tailA0;
        V p = base;
        const float fat = r.tailPuff + (pass == 0 ? 1.0f : 0.0f);
        for (int i = 0; i < N; ++i) {
            float t = static_cast<float>(i) / N;
            // S-curve: bends one way near the base and the other way near the tip;
            // the curl hooks the tip.
            ang += r.tailSway * (1.0f - 2.0f * t) + r.tailCurl * t * t / CURL_SUM;
            V q = p + v(dcos(ang) * seg, dsin(ang) * seg);
            float r0 = 2.5f - 0.8f * t + fat, r1 = 2.5f - 0.8f * (t + 1.0f / N) + fat;
            c.tube(p, q, r0, r1, pass == 0 ? INK : i >= N - 3 ? FUR_DARK : FUR);
            if (pass == 1 && r.tailPuff > 0 && (i % 2 == 0)) {   // bottle-brush tufts
                c.set(q.x - fat - 2, q.y, FUR);
                c.set(q.x + fat + 1.5f, q.y - 1, FUR);
            }
            p = q;
        }
    }
}

// An ear: a triangle on the head, its tip laid back by `back`.
void ear(Pix& c, V b0, V b1, V tip, float back, float flick, int dir) {
    V t = tip + v(-dir * 5.5f * back - dir * 3.0f * flick, 4.5f * back + 2.0f * flick);
    c.tri(b0, b1, t, FUR);
    V m = lerpv(b0, b1, 0.5f);
    c.tri(lerpv(b0, m, 0.45f), lerpv(b1, m, 0.45f), lerpv(m, t, 0.62f), PINK);
}

void eye(Pix& c, const Rig& r, float x, float y, Color cast, bool left) {
    switch (r.eyes) {
        case E_SHUT:
            c.rect(x, y + 1, x + 2, y + 1, INK);
            break;
        case E_CONTENT:   // closed in a smile: a soft arch
            c.set(x, y + 1, INK); c.set(x + 1, y, INK); c.set(x + 2, y + 1, INK);
            break;
        case E_HALF:
            c.rect(x, y, x + 2, y, FUR_DARK);
            c.rect(x, y + 1, x + 2, y + 2, EYE_GOLD);
            c.set(x + 1, y + 1, INK); c.set(x + 1, y + 2, INK);
            c.rect(x, y - 0.0f, x + 2, y, INK);
            break;
        case E_SLY:
            c.rect(x, y, x + 2, y, INK);
            c.rect(x, y + 1, x + 2, y + 2, mixc(EYE_GOLD, rgb(255, 250, 210), 40));
            c.set(x + (left ? 2 : 2), y + 1, INK); c.set(x + 2, y + 2, INK);
            break;
        case E_GLOW: {
            Color core = mixc(cast, rgb(255, 255, 255), 70);
            c.rect(x - 1, y, x + 3, y + 2, cast);
            c.rect(x, y - 1, x + 2, y + 3, cast);
            c.rect(x, y, x + 2, y + 2, core);
            c.set(x + 1, y + 1, rgb(255, 255, 255));
            break;
        }
        case E_WIDE:
            c.rect(x, y - 1, x + 2, y + 2, EYE_GOLD);
            c.rect(x, y, x + 2, y + 2, INK);
            c.set(x, y, rgb(255, 255, 245));
            break;
        case E_SQUEEZE:
            if (left) { c.set(x, y, INK); c.set(x + 1, y + 1, INK); c.set(x + 2, y + 2, INK); c.set(x, y + 2, INK); }
            else { c.set(x + 2, y, INK); c.set(x + 1, y + 1, INK); c.set(x, y + 2, INK); c.set(x + 2, y + 2, INK); }
            break;
        default:   // open: gold, a slit pupil, a catch-light
            c.rect(x, y, x + 2, y + 2, EYE_GOLD);
            c.set(x + 1, y, INK); c.set(x + 1, y + 1, INK); c.set(x + 1, y + 2, INK);
            c.set(x, y, rgb(255, 250, 230));
            break;
    }
}

// Head, ears, face, collar and charm (colours only; whiskers come after the outline).
void head(Pix& c, const Rig& r, Color cast) {
    const V h = r.head;
    const int d = r.face == 0 ? 1 : r.face;
    const float sx = r.face == 0 ? -0.5f : 0.0f;   // front view: symmetric about hx - 0.5
    // Ears first, so the skull overlaps their bases.
    if (r.face == 0) {
        ear(c, h + v(-8.5f, -3), h + v(-2.5f, -6), h + v(-7.5f, -13), r.earBack, 0, 1);
        ear(c, h + v(1.5f, -6), h + v(7.5f, -3), h + v(6.5f, -13), r.earBack, r.earFlick, -1);
    } else {
        ear(c, h + v(-8.0f * d, -3), h + v(-2.0f * d, -6), h + v(-7.0f * d, -13), r.earBack, 0, d);
        ear(c, h + v(1.0f * d, -6), h + v(7.5f * d, -3.5f), h + v(6.0f * d, -13), r.earBack, r.earFlick, d);
    }
    c.ellipse(h.x + sx, h.y, 8.0f, 7.0f, FUR);
    c.ellipse(h.x + sx + 1.0f * (r.face == 0 ? 0 : d), h.y + 2.5f, 8.2f, 5.0f, FUR);   // round cheeks
    // Muzzle, a little lighter.
    const float mx = r.face == 0 ? h.x - 0.5f : h.x + 4.5f * d;
    c.ellipse(mx, h.y + 3.8f, 3.2f, 2.2f, mixc(FUR, CHEST, 45));
    // Collar under the chin and a charm hanging from it.
    if (r.face == 0) {
        c.line(h.x - 7, h.y + 5.5f, h.x - 0.5f, h.y + 8, COLLAR, 2);
        c.line(h.x - 0.5f, h.y + 8, h.x + 6, h.y + 5.5f, COLLAR, 2);
    } else {
        c.line(h.x - 7.0f * d, h.y + 4.5f, h.x - 1.0f * d, h.y + 8, COLLAR, 2);
        c.line(h.x - 1.0f * d, h.y + 8, h.x + 3.5f * d, h.y + 7, COLLAR, 2);
    }
    {   // The owl coin: a round bronze tetradrachm, two big owl eyes struck on it.
        const float cx = r.face == 0 ? h.x - 1 : h.x - 1.0f * d - (d < 0 ? 1 : 0);
        const float cy = h.y + 9;
        c.rect(cx - 1, cy, cx + 2, cy + 3, GOLD);
        c.rect(cx, cy - 1, cx + 1, cy + 4, GOLD);
        c.set(cx - 1, cy, COLLAR); c.set(cx + 2, cy, COLLAR);   // round the corners darker
        c.set(cx, cy + 1, OWL); c.set(cx + 1, cy + 1, OWL);     // the owl's eyes
        c.set(cx, cy + 3, r.glyph > 0 ? mixc(cast, rgb(255, 255, 255), 50) : GOLD_HI);
        c.set(cx + 1, cy - 1, GOLD_HI);
    }
    // A small laurel wreath over the brow, between the ears.
    {
        const float wx = r.face == 0 ? h.x - 0.5f : h.x;
        const int wd = r.face == 0 ? 1 : d;
        for (int i = 0; i < 7; ++i) {
            const float t = (i - 3) / 3.0f;                 // -1 .. 1 across the crown
            const float x = wx + t * 6.5f * wd;
            const float y = h.y - 5.0f - (1.0f - t * t) * 1.6f;
            c.set(x, y, LAUREL);
            c.set(x, y + 1, shade(LAUREL, 70));
            c.set(x - 1.0f * wd * (t < 0 ? -1 : 1), y - 1, (i % 2) ? LAUREL_HI : LAUREL);
        }
        c.set(wx, h.y - 7.0f, GOLD_HI);   // a gold berry at the front
    }
    // Eyes, nose, mouth.
    float e1, e2;
    if (r.face == 0) { e1 = h.x - 5.5f; e2 = h.x + 1.5f; }
    else if (d > 0) { e1 = h.x - 5; e2 = h.x + 1; }
    else { e1 = h.x - 3; e2 = h.x + 3; }
    const float ey = h.y - 1;
    eye(c, r, e1, ey, cast, true);
    eye(c, r, e2, ey, cast, false);
    const float nx = r.face == 0 ? h.x - 1 : (d > 0 ? h.x + 6 : h.x - 7);
    c.rect(nx, h.y + 2, nx + 1, h.y + 2, NOSE);
    if (r.mouth) {
        c.rect(nx - 1, h.y + 4, nx + 2, h.y + 5, INK);
        c.set(nx - 1, h.y + 4, rgb(250, 250, 245)); c.set(nx + 2, h.y + 4, rgb(250, 250, 245));
    } else {
        c.set(nx + 0.5f - 0.5f * d, h.y + 3.6f, FUR_DARK);
        c.set(nx - 0.5f, h.y + 4.6f, FUR_DARK); c.set(nx + 1.5f, h.y + 4.6f, FUR_DARK);
    }
}

void whiskers(Pix& c, const Rig& r) {
    const V h = r.head;
    const float w = r.whisk;
    if (r.face == 0) {
        c.line(h.x + 3, h.y + 3, h.x + 11, h.y + 1 - w, WHISKER);
        c.line(h.x + 3, h.y + 4, h.x + 11, h.y + 5 - w, WHISKER);
        c.line(h.x - 4, h.y + 3, h.x - 12, h.y + 1 - w, WHISKER);
        c.line(h.x - 4, h.y + 4, h.x - 12, h.y + 5 - w, WHISKER);
    } else {
        const int d = r.face;
        const float x0 = h.x + 5.0f * d;
        c.line(x0, h.y + 3, x0 + 9.0f * d, h.y + 1 - w, WHISKER);
        c.line(x0, h.y + 4, x0 + 9.0f * d, h.y + 5 - w, WHISKER);
        c.line(h.x - 6.0f * d, h.y + 3, h.x - 10.0f * d, h.y + 2 - w * 0.5f, WHISKER);
    }
    // Old-wizard brows: two long hairs over the eyes.
    if (r.eyes != E_SQUEEZE) {
        const float bx = r.face == 0 ? h.x - 4.5f : (r.face > 0 ? h.x - 4 : h.x + 4);
        const int bd = r.face == 0 ? -1 : -r.face;
        c.line(bx, h.y - 3, bx + 3.0f * bd, h.y - 7 - w * 0.5f, WHISKER);
        const float bx2 = r.face == 0 ? h.x + 3.5f : (r.face > 0 ? h.x + 2 : h.x - 2);
        c.line(bx2, h.y - 3, bx2 + 2.0f * (r.face == 0 ? 1 : r.face), h.y - 6 - w * 0.5f, WHISKER);
    }
}

// The cast glyph: a ring of runes in the cast colour around (cx, cy).
void glyph(Pix& c, int stage, Color cast, float cx, float cy) {
    if (stage <= 0) return;
    const Color core = mixc(cast, rgb(255, 255, 255), 65), dim = shade(cast, 70);
    if (stage == 1) {   // gathering motes
        for (int k = 0; k < 5; ++k) {
            float a = k * 72.0f + 20;
            c.set(cx + dcos(a) * 6, cy + dsin(a) * 6, k % 2 ? cast : core);
        }
        c.set(cx, cy, core);
        return;
    }
    const float rad = stage == 2 ? 5.0f : stage == 3 ? 7.0f : 8.5f;
    const float sweep = stage == 2 ? 200.0f : 360.0f;
    for (float a = 0; a < sweep; a += 4.0f) {
        float ang = 120.0f + a;
        c.set(cx + dcos(ang) * rad, cy + dsin(ang) * rad, (static_cast<int>(a) / 4) % 6 == 0 ? core : cast);
    }
    if (stage >= 3) {   // the runes: Greek letters inside, a meander ring outside
        // Delta, Psi, Xi, Pi as 3x3 marks at the four quarters of the ring.
        static const char* const LETTERS[4][3] = {
            {".#.", "#.#", "###"},   // Delta
            {"#.#", "###", ".#."},   // Psi
            {"###", "...", "###"},   // Xi
            {"###", "#.#", "#.#"},   // Pi
        };
        const Color ink = stage == 4 ? core : dim;
        const float lr = rad - 3.6f;
        for (int k = 0; k < 4; ++k) {
            const float a = -90.0f + k * 90.0f;
            const float lx = cx + dcos(a) * lr - 1.0f, ly = cy + dsin(a) * lr - 1.0f;
            for (int yy = 0; yy < 3; ++yy)
                for (int xx = 0; xx < 3; ++xx)
                    if (LETTERS[k][yy][xx] == '#') c.set(lx + xx, ly + yy, ink);
        }
        // Meander: a stepped key band just outside the ring, in and out.
        for (int k = 0; k < 24; ++k) {
            const float a = k * 15.0f;
            const float rr = rad + ((k / 2) % 2 ? 2.0f : 1.2f);
            c.set(cx + dcos(a) * rr, cy + dsin(a) * rr, (k % 4 == 0) ? core : cast);
        }
    }
    if (stage == 4) {   // flare: rays and a bright heart
        for (int k = 0; k < 8; ++k) {
            float a = k * 45.0f + 22.5f;
            c.line(cx + dcos(a) * (rad + 2), cy + dsin(a) * (rad + 2), cx + dcos(a) * (rad + 5), cy + dsin(a) * (rad + 5),
                   k % 2 ? cast : core);
        }
        c.ellipse(cx, cy, 2.2f, 2.2f, core);
        c.set(cx, cy, rgb(255, 255, 255));
    }
}

void sparkle(Pix& c, float x, float y, Color col) {
    c.set(x, y, rgb(255, 255, 255));
    c.set(x - 1, y, col); c.set(x + 1, y, col); c.set(x, y - 1, col); c.set(x, y + 1, col);
}

// Fur on end: a tuft out of the silhouette at regular spots.
void puffFur(Pix& c, float amount, V head) {
    if (amount <= 0) return;
    std::vector<std::pair<int, Color>> add;
    for (int y = 1; y < H - 3; ++y)
        for (int x = 1; x < W - 1; ++x) {
            Color col = c.get(x, y);
            if (col.a == 0 || !(same(col, FUR) || same(col, FUR_DARK))) continue;
            const float hdx = x - head.x - c.ox, hdy = y - head.y - c.oy;
            if (hdx * hdx + hdy * hdy < 13.0f * 13.0f) continue;
            if ((x * 5 + y * 3) % (amount >= 0.8f ? 4 : 7) != 0) continue;
            int dx = !c.solid(x - 1, y) ? -1 : !c.solid(x + 1, y) ? 1 : 0;
            int dy = !c.solid(x, y - 1) ? -1 : 0;
            if (dx == 0 && dy == 0) continue;
            add.push_back({(y + dy) * W + (x + dx), col});
            if (amount >= 0.8f && c.in(x + 2 * dx, y + 2 * dy)) add.push_back({(y + 2 * dy) * W + (x + 2 * dx), col});
        }
    for (auto& a : add) c.px[a.first] = a.second;
}

void paintRig(Pix& c, const Rig& r, Color cast) {
    const Color farFur = shade(FUR, 82);
    const V hipF = r.chest + v(1, 3), hipH = r.rump + v(0, 3);
    // --- Far side: legs and shoulder blade -------------------------------------
    if (r.legs == LEGS_STAND) {
        leg(c, hipF + v(-2, 0), r.foot[FAR_FRONT], 15.5f, 2.0f, 1.5f, farFur, farFur);
        leg(c, hipH + v(-2, 0), r.foot[FAR_HIND], 17.0f, 2.4f, 1.5f, farFur, farFur);
    } else if (r.legs == LEGS_SIT) {
        leg(c, hipF + v(-2, 0), r.foot[FAR_FRONT], 15.5f, 2.0f, 1.5f, farFur, farFur);
    } else if (r.legs == LEGS_LIE) {
        c.ellipse(r.foot[FAR_FRONT].x, r.foot[FAR_FRONT].y - 1.2f, 4.0f, 1.6f, farFur);
    }
    if (r.blade[1] > 0)
        c.ellipse(r.chest.x - 4, r.chest.y - r.chestR * r.flat + 1.5f - r.blade[1], 2.5f, 2.2f, farFur);
    // --- Tail (behind the body) ---------------------------------------------------
    const V tailBase = r.legs == LEGS_CURL ? r.rump + v(-11, 3.5f)
                     : r.legs == LEGS_STAND ? r.rump + v(-6.5f, -2.5f)
                     : r.rump + v(-6.5f, 3.5f);
    if (r.legs != LEGS_CURL) tail(c, r, tailBase);
    // --- Body -----------------------------------------------------------------------
    if (r.legs == LEGS_CURL) {
        c.ellipse(r.rump.x, r.rump.y, 15.0f, 7.5f * r.flat / 0.92f, FUR);
    } else {
        for (int i = 0; i <= 10; ++i) {
            float t = i / 10.0f;
            V p = lerpv(r.rump, r.chest, t);
            float rad = r.rumpR + (r.chestR - r.rumpR) * t;
            float hump = r.arch * (1.0f - (2 * t - 1) * (2 * t - 1));
            c.ellipse(p.x, p.y - hump, rad * r.wide, rad * r.flat, FUR);
        }
    }
    // Shoulder blade, near side, rolling over the back with the stride.
    if (r.blade[0] > 0)
        c.ellipse(r.chest.x - 1.5f, r.chest.y - r.chestR * r.flat + 1.5f - r.blade[0], 3.0f, 2.5f, FUR);
    // Haunch: a darker crescent where the thigh meets the belly.
    if (r.legs == LEGS_STAND) {
        c.ellipse(r.rump.x + 1, r.rump.y + 2, 6.5f * r.wide, 7.0f * r.flat, FUR_DARK);
        c.ellipse(r.rump.x + 0.2f, r.rump.y + 1.0f, 6.0f * r.wide, 6.6f * r.flat, FUR);
    } else if (r.legs == LEGS_SIT) {
        c.ellipse(r.rump.x + 2, r.rump.y + 1, 7.5f, 7.0f, FUR_DARK);
        c.ellipse(r.rump.x + 1.2f, r.rump.y + 0.2f, 7.0f, 6.6f, FUR);
        c.ellipse(r.foot[NEAR_HIND].x, GROUND - 1.0f, 4.5f, 1.8f, FUR);   // hind paw tucked forward
    }
    // Chest bib.
    if (r.legs != LEGS_CURL)
        c.ellipse(r.chest.x + 3.0f, r.chest.y + 1.0f, 3.6f, r.chestR * r.flat * 0.85f, CHEST);
    // A philosopher's himation: a terracotta cloth over the shoulder, falling
    // across the chest, with a pale key-pattern edge.
    if (r.legs != LEGS_CURL) {
        const float top = r.chest.y - r.chestR * r.flat;
        const V a = v(r.chest.x - 11.0f, top - 0.5f), b = v(r.chest.x + 1.0f, top - 0.5f);
        const V tip = v(r.chest.x - 1.0f, r.chest.y + r.chestR * r.flat * 0.9f);
        const V back = v(r.chest.x - 13.0f, r.chest.y + 2.5f);
        c.tri(a, b, tip, HIMATION);
        c.tri(a, tip, back, shade(HIMATION, 84));
        c.line(a.x + 2, a.y + 1, tip.x - 1, tip.y - 2, shade(HIMATION, 112));   // a fold
        for (int k = 0; k <= 12; ++k) {   // the hem: a pale key pattern, stepping up and down
            const V q = lerpv(back, tip, k / 12.0f);
            c.set(q.x, q.y - 1, MEANDER);
            if (k % 3 != 2) c.set(q.x, q.y - ((k / 3) % 2 ? 0 : 2), MEANDER);
        }
    }
    // --- Near legs ------------------------------------------------------------------
    if (r.legs == LEGS_STAND) {
        leg(c, hipH, r.foot[NEAR_HIND], 17.0f, 2.6f, 1.6f, FUR, FUR);
        leg(c, hipF, r.foot[NEAR_FRONT], 15.5f, 2.2f, 1.6f, FUR, CHEST);
    } else if (r.legs == LEGS_SIT) {
        if (r.pawUp) {
            leg(c, hipF, r.foot[NEAR_FRONT], 13.0f, 2.2f, 1.7f, FUR, CHEST, -0.6f);
            const V p = r.foot[NEAR_FRONT];
            c.ellipse(p.x + 0.8f, p.y - 1.2f, 2.4f, 2.4f, CHEST);
            c.set(p.x + 1, p.y - 1, PINK); c.set(p.x, p.y - 2.5f, PINK); c.set(p.x + 2, p.y - 2.5f, PINK);
        } else {
            leg(c, hipF, r.foot[NEAR_FRONT], 15.5f, 2.2f, 1.6f, FUR, CHEST);
        }
    } else if (r.legs == LEGS_LIE) {
        c.ellipse(r.foot[NEAR_FRONT].x, r.foot[NEAR_FRONT].y - 1.0f, 4.5f, 1.8f, FUR);
        c.ellipse(r.foot[NEAR_FRONT].x + 3.0f, r.foot[NEAR_FRONT].y - 1.0f, 1.8f, 1.5f, CHEST);
        c.ellipse(r.rump.x + 1, r.rump.y, 6.0f, 5.0f, FUR_DARK);
        c.ellipse(r.rump.x + 0.3f, r.rump.y - 0.5f, 5.5f, 4.6f, FUR);
    } else {   // curled: front paws tucked under the chin, tail wrapped round the front
        c.ellipse(r.foot[NEAR_FRONT].x, r.foot[NEAR_FRONT].y - 1.2f, 4.0f, 1.8f, CHEST);
        tail(c, r, tailBase, true);
    }
    // --- Neck and head --------------------------------------------------------------
    if (r.legs != LEGS_CURL) c.tube(r.chest + v(1.5f, -2.5f), r.head + v(-1, 4), 5.5f, 5.0f, FUR);
    head(c, r, cast);
}

// =============================================================================
// The clips: one Rig per frame
// =============================================================================

Rig sitting() {
    Rig r;
    r.legs = LEGS_SIT;
    r.rump = v(24, 52); r.rumpR = 8.5f;
    r.chest = v(31, 40); r.chestR = 6.5f; r.flat = 1.0f;
    r.head = v(37, 27);
    r.foot[NEAR_FRONT] = v(36, GROUND); r.foot[FAR_FRONT] = v(33, GROUND);
    r.foot[NEAR_HIND] = v(31, GROUND);
    r.tailA0 = 178; r.tailCurl = 120; r.tailLen = 19;
    return r;
}

Rig curled() {
    Rig r;
    r.legs = LEGS_CURL;
    r.rump = v(30, 55); r.flat = 0.92f;
    r.head = v(43, 50);
    r.foot[NEAR_FRONT] = v(47, GROUND);
    r.tailA0 = 25; r.tailCurl = -70; r.tailLen = 27;
    return r;
}

float wrap01(float x) { return x - std::floor(x); }

Rig rigFor(int clip, int f) {
    Rig r;
    switch (clip) {
        case MB_IDLE: {
            const float breath[4] = {0, 0.6f, 1.0f, 0.6f};
            r.chestR += breath[f] * 0.7f;
            r.rumpR += breath[f] * 0.3f;
            r.head.y -= breath[f] * 0.6f;
            r.tailA0 = -102;
            r.tailSway = 7.0f * dsin(f * 90.0f);
            r.tailCurl = 70;
            r.earFlick = f == 2 ? 1.0f : 0.0f;
            r.eyes = f == 3 ? E_HALF : E_OPEN;
            r.whisk = f == 1 ? 1.0f : 0.0f;
            break;
        }
        case MB_PROWL: {
            // A walk on diagonal pairs: near-front with far-hind, far-front with near-hind.
            // Each paw spends 60% of the stride planted, sliding back under the body,
            // then lifts and swings forward.
            const float base[4] = {42, 39, 23, 20};
            const float phase[4] = {0.0f, 0.5f, 0.5f, 0.0f};
            const float stride = 12;
            const float t = (f + 0.5f) / 6.0f;
            for (int k = 0; k < 4; ++k) {
                float p = wrap01(t + phase[k]);
                if (p < 0.6f) r.foot[k] = v(base[k] + stride * (0.5f - p / 0.6f), GROUND);
                else {
                    float q = (p - 0.6f) / 0.4f;
                    r.foot[k] = v(base[k] + stride * (q - 0.5f), GROUND - 3.5f * dsin(q * 180.0f));
                }
            }
            // Low and stalking; the body bobs as each pair passes under it, the head stays level.
            const float bob = 0.6f * dcos(t * 720.0f);
            r.chest = v(40, 46 + bob); r.rump = v(22, 45.5f + bob);
            r.flat = 0.86f;
            r.head = v(49, 36);
            // A blade rises when its paw is pushed back.
            r.blade[0] = std::max(0.0f, (base[NEAR_FRONT] - r.foot[NEAR_FRONT].x) / stride * 2.0f) * 2.2f + 0.6f;
            r.blade[1] = std::max(0.0f, (base[FAR_FRONT] - r.foot[FAR_FRONT].x) / stride * 2.0f) * 1.8f + 0.4f;
            r.tailA0 = -94; r.tailCurl = 95; r.tailLen = 25;
            r.tailSway = 4.0f * dsin(t * 360.0f);
            r.earBack = -0.1f;
            r.whisk = 0.5f * dsin(t * 720.0f);
            break;
        }
        case MB_CAST: {
            r = sitting();
            const V paw[5] = {v(36, GROUND), v(42, 42), v(45, 34), v(46, 32), v(47, 31)};
            r.foot[NEAR_FRONT] = paw[f];
            r.pawUp = f > 0;
            r.eyes = f == 0 ? E_OPEN : f == 1 ? E_HALF : E_GLOW;
            r.glyph = f;
            r.aura = f <= 1 ? 0 : f - 1;
            r.puff = f == 4 ? 0.5f : 0.0f;
            r.head = f >= 2 ? v(37, 26) : v(37, 27);
            r.earBack = f == 4 ? -0.2f : 0;
            r.whisk = f >= 2 ? 1.5f : 0;
            r.tailSway = f == 4 ? -4.0f : 2.5f * (f % 2 ? 1 : -1);
            r.tailCurl = f >= 3 ? 150 : 120;
            r.mouth = f == 4;
            break;
        }
        case MB_POUNCE: {
            if (f <= 1) {   // crouch, butt up, wiggle
                r.chest = v(39, 52); r.chestR = 6.5f;
                r.rump = v(22 + f * 2.0f, 47 - f * 1.0f); r.rumpR = 7.5f; r.flat = 0.85f;
                r.head = v(48, 46);
                r.foot[NEAR_FRONT] = v(47, GROUND); r.foot[FAR_FRONT] = v(44, GROUND);
                r.foot[NEAR_HIND] = v(25 + f * 1.0f, GROUND); r.foot[FAR_HIND] = v(22 + f * 2.0f, GROUND);
                r.eyes = E_WIDE;
                r.earBack = -0.25f;
                r.tailA0 = 182; r.tailLen = 22; r.tailCurl = f == 0 ? 45 : -35;
                r.whisk = 1.0f;
            } else if (f == 2) {   // the leap: long and thin, paws reaching, a smear behind
                r.chest = v(43, 34); r.chestR = 6.0f;
                r.rump = v(19, 37); r.rumpR = 6.5f; r.flat = 0.78f; r.wide = 1.15f;
                r.head = v(51, 26);
                r.foot[NEAR_FRONT] = v(60, 44); r.foot[FAR_FRONT] = v(57, 46);
                r.foot[NEAR_HIND] = v(4, 45); r.foot[FAR_HIND] = v(7, 48);
                r.eyes = E_WIDE;
                r.earBack = 0.7f;
                r.tailA0 = 188; r.tailLen = 16; r.tailCurl = 0;
                r.smear = true;
            } else if (f == 3) {   // landing squash
                r.chest = v(42, 55); r.chestR = 7.0f;
                r.rump = v(24, 51); r.rumpR = 8.0f; r.flat = 0.78f; r.wide = 1.12f;
                r.head = v(50, 47);
                r.foot[NEAR_FRONT] = v(50, GROUND); r.foot[FAR_FRONT] = v(47, GROUND);
                r.foot[NEAR_HIND] = v(28, GROUND); r.foot[FAR_HIND] = v(25, GROUND);
                r.eyes = E_OPEN;
                r.earBack = 0.5f;
                r.tailA0 = -168; r.tailLen = 22; r.tailCurl = 40;
                r.dust = true;
            } else {   // recover: up again, tail rising
                r.chest = v(40, 45);
                r.head = v(48, 32);
                r.foot[NEAR_FRONT] = v(44, GROUND);
                r.tailA0 = -128; r.tailCurl = 70;
            }
            break;
        }
        case MB_FEINT: {
            const int faces[3] = {0, -1, 0};
            const V heads[3] = {v(45, 31), v(39, 30), v(46, 31)};
            r.face = faces[f];
            r.head = heads[f];
            r.eyes = f == 0 ? E_OPEN : E_SLY;
            r.glint = f == 2;
            r.earFlick = f == 1 ? 1.0f : 0.0f;
            r.tailCurl = f == 2 ? 120 : 70;
            r.tailSway = f == 1 ? -6.0f : 3.0f;
            r.whisk = f == 2 ? -1.0f : 0.0f;
            break;
        }
        case MB_HURT: {
            r.chest = v(38, 46); r.rump = v(22, 46);
            r.arch = f == 0 ? 4.0f : 3.0f;
            r.head = v(44, 35);
            r.foot[NEAR_FRONT] = v(45, GROUND); r.foot[FAR_FRONT] = v(41, GROUND);
            r.foot[NEAR_HIND] = v(19, GROUND); r.foot[FAR_HIND] = v(16, GROUND);
            r.eyes = f == 0 ? E_SQUEEZE : E_WIDE;
            r.mouth = f == 1;
            r.earBack = f == 0 ? 1.0f : 0.7f;
            r.puff = f == 0 ? 1.0f : 0.8f;
            r.tailA0 = -92; r.tailCurl = 0; r.tailPuff = 1.6f;
            r.flash = f == 0;
            break;
        }
        case MB_DEFEATED: {
            if (f == 0) {   // stagger: the front gives way
                r.chest = v(38, 48); r.rump = v(22, 45);
                r.head = v(45, 38);
                r.foot[NEAR_FRONT] = v(45, GROUND); r.foot[FAR_FRONT] = v(40, GROUND);
                r.eyes = E_HALF;
                r.earBack = 0.5f;
                r.tailA0 = -165; r.tailCurl = 25;
            } else if (f == 1) {   // sits down, head low
                r = sitting();
                r.head = v(37, 30);
                r.eyes = E_HALF;
                r.earBack = 0.35f;
            } else if (f == 2) {   // lies down like a sphinx
                r.legs = LEGS_LIE;
                r.rump = v(24, 55); r.rumpR = 6.8f;
                r.chest = v(38, 55); r.chestR = 6.3f; r.flat = 0.85f;
                r.head = v(45, 46);
                r.foot[NEAR_FRONT] = v(48, GROUND); r.foot[FAR_FRONT] = v(46, GROUND - 1);
                r.eyes = E_HALF;
                r.earBack = 0.2f;
                r.tailA0 = 172; r.tailCurl = 100; r.tailLen = 20;
            } else {   // curled up, eyes closed, at peace
                r = curled();
                r.eyes = f == 3 ? E_SHUT : E_CONTENT;
                r.earBack = 0.15f;
                r.motes = f == 4;
                if (f == 4) r.flat = 0.96f;   // a slow, deep breath
            }
            break;
        }
        default: break;
    }
    return r;
}

} // namespace

void paintMochiBossFrame(MochiBossCanvas& out, int clip, int frame, uint32_t castColor) {
    if (clip < 0 || clip >= MB_COUNT) return;
    const int n = mochiBossClipFrames(clip);
    frame = std::max(0, std::min(frame, n - 1));
    const Color cast = clip == MB_CAST ? hex(castColor) : hex(MOCHI_BOSS_CAST_DEFAULT);

    Rig r = rigFor(clip, frame);
    // Secondary motion trails by one frame (wrapping in loops, held at the start otherwise).
    const int prevFrame = mochiBossClipLoops(clip) ? (frame + n - 1) % n : std::max(0, frame - 1);
    const Rig prev = rigFor(clip, prevFrame);
    r.tailA0 = prev.tailA0; r.tailCurl = prev.tailCurl; r.tailSway = prev.tailSway;
    r.tailLen = prev.tailLen; r.tailPuff = prev.tailPuff;
    r.earBack = prev.earBack; r.earFlick = prev.earFlick; r.whisk = prev.whisk;
    // ...except where the rig changes shape so much the old tail would not fit.
    const Rig now = rigFor(clip, frame);
    if (now.legs != prev.legs) {
        r.tailA0 = now.tailA0; r.tailCurl = now.tailCurl; r.tailLen = now.tailLen; r.tailSway = now.tailSway;
    }
    if (clip == MB_HURT) { r.earBack = now.earBack; r.tailPuff = now.tailPuff; }   // a flinch is instant

    Pix c;
    paintRig(c, r, cast);
    puffFur(c, r.puff, r.head);
    c.outline();
    c.rimLight();
    whiskers(c, r);
    // The leap smear: speed streaks of fur trailing behind (dithered, no outline).
    if (r.smear) {
        for (int y = 30; y <= 48; ++y) {
            const int row = y - 30;
            if (row % 3 == 2) continue;
            const int len = 10 + (row * 5) % 7;
            for (int x = 0; x < len; ++x)
                if (!c.solid(x, y) && (x + y) % 2 == 0 && x >= (row * 3) % 4)
                    c.put(x, y, x < len / 2 ? shade(FUR, 115) : FUR);
        }
    }

    // Power aura: a dithered halo in the cast colour just outside the ink.
    if (r.aura > 0) {
        std::vector<int> halo;
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                if (c.solid(x, y)) continue;
                bool nearInk = isInk(c.get(x + 1, y)) || isInk(c.get(x - 1, y)) ||
                               isInk(c.get(x, y + 1)) || isInk(c.get(x, y - 1));
                if (!nearInk || y >= GROUND) continue;
                int mod = r.aura == 1 ? 4 : r.aura == 2 ? 2 : 1;
                if ((x + y * 3) % mod == 0) halo.push_back(y * W + x);
            }
        for (int i : halo) c.px[i] = r.aura == 3 ? mixc(cast, rgb(255, 255, 255), 35) : cast;
        if (r.aura == 3) {   // a second, sparser ring further out
            std::vector<int> outer;
            for (int y = 0; y < H - 2; ++y)
                for (int x = 0; x < W; ++x) {
                    if (c.solid(x, y) || (x * 3 + y) % 3 != 0) continue;
                    if (c.solid(x + 1, y) || c.solid(x - 1, y) || c.solid(x, y + 1) || c.solid(x, y - 1))
                        outer.push_back(y * W + x);
                }
            for (int i : outer) c.px[i] = cast;
        }
    }
    if (r.glyph > 0) glyph(c, r.glyph, cast, 51, 19);
    if (r.glint) {   // a knowing twinkle in the eye
        sparkle(c, r.head.x + 3, r.head.y - 3, rgb(255, 236, 150));
    }
    if (r.dust) {
        const Color d1 = rgb(214, 206, 190), d2 = rgb(178, 170, 156);
        c.ellipse(55, GROUND - 0.5f, 2.2f, 1.2f, d1); c.ellipse(58, GROUND - 2.0f, 1.3f, 1.0f, d2);
        c.ellipse(16, GROUND - 0.5f, 2.0f, 1.1f, d1); c.ellipse(13, GROUND - 2.0f, 1.2f, 1.0f, d2);
        c.set(60, GROUND - 4, d2); c.set(11, GROUND - 4, d2);
    }
    if (r.motes) {   // drifting motes of quiet magic, like the companion's nap
        const Color m = rgb(200, 220, 255);
        sparkle(c, 50, 38, m);
        c.set(54, 33, m); c.set(46, 31, m); c.set(52, 27, rgb(255, 255, 255));
    }
    if (r.flash) {   // hurt: everything washed towards white
        for (auto& p : c.px)
            if (p.a != 0) p = isInk(p) ? rgb(120, 96, 110) : mixc(p, rgb(255, 255, 255), 62);
    }

    for (int i = 0; i < W * H; ++i) {
        const Color& p = c.px[i];
        out.rgba[i * 4 + 0] = p.r; out.rgba[i * 4 + 1] = p.g;
        out.rgba[i * 4 + 2] = p.b; out.rgba[i * 4 + 3] = p.a;
    }
}

PixelSheet generateMochiBoss(const uint32_t* castColors, int castCount) {
    const int extra = castCount > 1 ? castCount - 1 : 0;
    const int frames = MOCHI_BOSS_FRAMES + extra * mochiBossClipFrames(MB_CAST);
    PixelSheet s;
    s.cols = MOCHI_BOSS_COLS;
    s.rows = (frames + s.cols - 1) / s.cols;
    s.width = MOCHI_BOSS_W * s.cols; s.height = MOCHI_BOSS_H * s.rows;
    s.rgba.assign(static_cast<size_t>(s.width) * s.height * 4, 0);
    auto blit = [&s](const MochiBossCanvas& cell, int index) {
        const int col = index % s.cols, row = index / s.cols;
        for (int y = 0; y < MOCHI_BOSS_H; ++y)
            for (int x = 0; x < MOCHI_BOSS_W; ++x) {
                size_t src = (static_cast<size_t>(y) * MOCHI_BOSS_W + x) * 4;
                size_t dst = ((static_cast<size_t>(row) * MOCHI_BOSS_H + y) * s.width
                              + static_cast<size_t>(col) * MOCHI_BOSS_W + x) * 4;
                for (int k = 0; k < 4; ++k) s.rgba[dst + k] = cell.rgba[src + k];
            }
    };
    const uint32_t first = castCount > 0 && castColors ? castColors[0] : MOCHI_BOSS_CAST_DEFAULT;
    for (int clip = 0; clip < MB_COUNT; ++clip)
        for (int f = 0; f < mochiBossClipFrames(clip); ++f) {
            MochiBossCanvas cell;
            paintMochiBossFrame(cell, clip, f, first);
            blit(cell, mochiBossFrame(clip, f));
        }
    for (int i = 1; i <= extra; ++i)
        for (int f = 0; f < mochiBossClipFrames(MB_CAST); ++f) {
            MochiBossCanvas cell;
            paintMochiBossFrame(cell, MB_CAST, f, castColors[i]);
            blit(cell, mochiBossCastFrame(i, f));
        }
    return s;
}

} // namespace cv
