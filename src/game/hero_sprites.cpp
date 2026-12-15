// hero_sprites.cpp — see hero_sprites.h. Clare, animated, painted by code.
//
// How a frame is made:
//  1. poseFor(clip, frame) returns a Pose: hip position, torso lean, joint
//     angles for both legs and both arms, the face, and the effect (sword,
//     smear, fireball...). All angles are in degrees, keyed by hand per frame.
//  2. Forward kinematics turns the angles into joint positions (Rig).
//  3. Secondary motion: the hair, the skirt and the cloak are pushed by how the
//     head and the hips moved between the two PREVIOUS frames — so they react
//     one frame late, like real cloth and hair.
//  4. The body is painted back to front (cloak, hair, far limbs, torso, near
//     limbs, head), outlined in INK and rim-lit like sprites.cpp; effects
//     (smears, glow) go on top without an outline.
#include "hero_sprites.h"

#include <algorithm>
#include <cmath>

namespace cv {

namespace {

// ---------------------------------------------------------------- colours ----

struct Color {
    uint8_t r = 0, g = 0, b = 0, a = 0;
};
const Color CLEAR = {0, 0, 0, 0};
const Color INK = {28, 22, 34, 255};   // outline, eyes — same as sprites.cpp

Color rgb(int r, int g, int b, int a = 255) {
    return {static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b),
            static_cast<uint8_t>(a)};
}
Color shade(Color c, int pct) {
    auto f = [pct](int v) { int x = v * pct / 100; return x > 255 ? 255 : (x < 0 ? 0 : x); };
    return rgb(f(c.r), f(c.g), f(c.b), c.a);
}
Color mixc(Color a, Color b, int pctB) {
    auto f = [pctB](int x, int y) { return x + (y - x) * pctB / 100; };
    return rgb(f(a.r, b.r), f(a.g, b.g), f(a.b, b.b), f(a.a, b.a));
}
bool isInk(Color c) { return c.a != 0 && c.r == INK.r && c.g == INK.g && c.b == INK.b; }

// Clare's palette — an ancient-Greek heroine: cream chiton with a meander
// hem, an Aegean-blue himation, a golden laurel in her red hair (her red hair
// is her identity), laced sandals, bronze cuffs and a bronze xiphos.
const Color SKIN   = rgb(248, 214, 184);
const Color HAIR   = rgb(172, 66, 42);
const Color HAIR_HI = rgb(214, 104, 64);
const Color TUNIC  = rgb(244, 238, 222);     // chiton: undyed linen
const Color MEANDER = rgb(190, 84, 46);      // terracotta key pattern
const Color SANDAL = rgb(120, 76, 42);       // leather soles and laces
const Color CLOAK  = rgb(30, 78, 150);       // himation: deep Aegean blue
const Color TRIM   = rgb(232, 192, 84);      // gold
const Color LAUREL = rgb(214, 176, 60);      // golden laurel leaves
const Color LAUREL_HI = rgb(250, 226, 130);
const Color BELT   = rgb(190, 84, 46);       // terracotta girdle cord
const Color MOUTH  = rgb(120, 40, 50);
const Color STEEL  = rgb(206, 150, 70);      // xiphos: bronze blade
const Color STEEL_HI = rgb(252, 222, 150);
const Color BRONZE = rgb(196, 138, 60);      // arm cuffs
const Color HILT   = rgb(92, 58, 36);
const int FAR_SHADE = 72;   // far-side limbs are this much darker (percent)

const int W = HERO_W, H = HERO_H, GROUND = HERO_GROUND;

// Body proportions, pixels.
const float THIGH = 7.0f, SHIN = 6.5f, FOOT = 3.0f;
const float TORSO = 10.0f, NECK = 6.5f, HEAD_R = 5.4f;
const float UPPER_ARM = 5.5f, FOREARM = 5.0f;
const float STAND_X = W * 0.5f;   // hip x when standing: mirroring keeps her in place

// --------------------------------------------------------- deterministic trig --

const float PI = 3.14159265358979f;

// sin of an angle in degrees, by polynomial: the same bits on every platform
// (libm sin/cos may differ between desktop and WebAssembly).
float sinDeg(float d) {
    d = d - 360.0f * std::floor((d + 180.0f) / 360.0f);   // [-180, 180)
    float x = d * (PI / 180.0f);
    if (x > PI * 0.5f) x = PI - x;
    if (x < -PI * 0.5f) x = -PI - x;
    const float x2 = x * x;
    return x * (1.0f - x2 / 6.0f * (1.0f - x2 / 20.0f * (1.0f - x2 / 42.0f * (1.0f - x2 / 72.0f))));
}
float cosDeg(float d) { return sinDeg(d + 90.0f); }

struct V2 {
    float x = 0, y = 0;
};
V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.y + b.y}; }
V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.y - b.y}; }
V2 operator*(V2 a, float s) { return {a.x * s, a.y * s}; }
// Unit vector at angle d, measured from straight DOWN, positive toward +x (forward).
V2 fromDown(float d) { return {sinDeg(d), cosDeg(d)}; }
// Unit vector at angle d, measured from straight UP, positive toward +x.
V2 fromUp(float d) { return {sinDeg(d), -cosDeg(d)}; }
V2 normalize(V2 v) {
    float l = std::sqrt(v.x * v.x + v.y * v.y);
    return l > 1e-5f ? v * (1.0f / l) : V2{0, 1};
}

// ------------------------------------------------------------------ canvas ----

struct Pix {
    std::vector<Color> px = std::vector<Color>(static_cast<size_t>(W) * H);

    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < W && y < H; }
    Color get(int x, int y) const { return in(x, y) ? px[y * W + x] : CLEAR; }
    void put(int x, int y, Color c) { if (in(x, y)) px[y * W + x] = c; }
    bool solid(int x, int y) const { return get(x, y).a != 0; }
    void dot(V2 p, Color c) { put(static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.y)), c); }

    // Alpha-blend c over what is there.
    void blend(int x, int y, Color c) {
        if (!in(x, y) || c.a == 0) return;
        Color d = px[y * W + x];
        if (d.a == 0) { px[y * W + x] = c; return; }
        Color m = mixc(d, c, c.a * 100 / 255);
        m.a = static_cast<uint8_t>(std::max<int>(d.a, c.a));
        px[y * W + x] = m;
    }

    // Every pixel whose centre is within r of the segment a-b.
    void capsule(V2 a, V2 b, float r, Color c) {
        int x0 = static_cast<int>(std::floor(std::min(a.x, b.x) - r - 1));
        int x1 = static_cast<int>(std::floor(std::max(a.x, b.x) + r + 1));
        int y0 = static_cast<int>(std::floor(std::min(a.y, b.y) - r - 1));
        int y1 = static_cast<int>(std::floor(std::max(a.y, b.y) + r + 1));
        V2 ab = b - a;
        float len2 = ab.x * ab.x + ab.y * ab.y;
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                V2 p = {x + 0.5f, y + 0.5f};
                float t = len2 > 1e-6f ? ((p.x - a.x) * ab.x + (p.y - a.y) * ab.y) / len2 : 0.0f;
                t = std::max(0.0f, std::min(1.0f, t));
                V2 q = a + ab * t;
                float dx = p.x - q.x, dy = p.y - q.y;
                if (dx * dx + dy * dy <= r * r) put(x, y, c);
            }
    }
    void disc(V2 c0, float r, Color c) { capsule(c0, c0, r, c); }
    void ellipse(V2 c0, float rx, float ry, Color c) {
        for (int y = static_cast<int>(c0.y - ry - 1); y <= static_cast<int>(c0.y + ry + 1); ++y)
            for (int x = static_cast<int>(c0.x - rx - 1); x <= static_cast<int>(c0.x + rx + 1); ++x) {
                float dx = (x + 0.5f - c0.x) / rx, dy = (y + 0.5f - c0.y) / ry;
                if (dx * dx + dy * dy <= 1.0f) put(x, y, c);
            }
    }
    // Even-odd fill of a polygon, sampled at pixel centres.
    void poly(const V2* p, int n, Color c) {
        float minY = p[0].y, maxY = p[0].y, minX = p[0].x, maxX = p[0].x;
        for (int i = 1; i < n; ++i) {
            minY = std::min(minY, p[i].y); maxY = std::max(maxY, p[i].y);
            minX = std::min(minX, p[i].x); maxX = std::max(maxX, p[i].x);
        }
        for (int y = static_cast<int>(std::floor(minY)); y <= static_cast<int>(std::floor(maxY)); ++y)
            for (int x = static_cast<int>(std::floor(minX)); x <= static_cast<int>(std::floor(maxX)); ++x) {
                float px0 = x + 0.5f, py0 = y + 0.5f;
                bool inside = false;
                for (int i = 0, j = n - 1; i < n; j = i++) {
                    if ((p[i].y > py0) != (p[j].y > py0)) {
                        float xi = p[j].x + (py0 - p[j].y) * (p[i].x - p[j].x) / (p[i].y - p[j].y);
                        if (px0 < xi) inside = !inside;
                    }
                }
                if (inside) put(x, y, c);
            }
    }

    // Dark rim around every opaque shape.
    void outline() {
        std::vector<int> edge;
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                if (!solid(x, y) && (solid(x + 1, y) || solid(x - 1, y) ||
                                     solid(x, y + 1) || solid(x, y - 1)))
                    edge.push_back(y * W + x);
        for (int i : edge) px[i] = INK;
    }
    // Light from the top-left, as in sprites.cpp.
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
    // Nothing below the floor.
    void clipGround() {
        for (int y = GROUND + 1; y < H; ++y)
            for (int x = 0; x < W; ++x) px[y * W + x] = CLEAR;
    }
    // Squash and stretch about the point (cx, GROUND): sx wider, sy shorter.
    void squash(float cx, float sx, float sy) {
        std::vector<Color> out(px.size());
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                int sxp = static_cast<int>(std::floor(cx + (x + 0.5f - cx) / sx));
                int syp = static_cast<int>(std::floor(GROUND + 1 - (GROUND + 1 - (y + 0.5f)) / sy));
                out[y * W + x] = get(sxp, syp);
            }
        px = out;
    }
    // A hit flash: everything toward white.
    void flash(int pct) {
        for (Color& c : px)
            if (c.a && !isInk(c)) { Color m = mixc(c, rgb(255, 255, 255), pct); m.a = c.a; c = m; }
    }
};

// -------------------------------------------------------------------- pose ----

enum Eyes { EYE_OPEN, EYE_BLINK, EYE_SHUT, EYE_HAPPY, EYE_WIDE };
enum Mouth { MOUTH_REST, MOUTH_OPEN, MOUTH_SMILE, MOUTH_GRIT };

struct Limb {
    float a = 0;   // upper segment: degrees from down, + forward (arms: relative to the torso)
    float k = 0;   // knee: bends the shin BACK; elbow: bends the forearm FORWARD
};

const float NO_SWORD = -1000.0f;

struct Pose {
    float hx = STAND_X;        // hip x
    float lift = 0;            // feet this far above the floor (a hop, the run's flight)
    float lean = 3;            // torso, degrees from vertical, + forward
    float neck = 0;            // head tilt on top of the lean, + forward
    float torsoAdd = 0;        // breathing: the chest rises
    Limb leg[2] = {{4, 4}, {-5, 4}};      // [0] near side, [1] far side
    Limb arm[2] = {{-6, 14}, {10, 16}};
    bool pointToe[2] = {false, false};
    int eyes = EYE_OPEN, mouth = MOUTH_REST;
    // Secondary motion, before the one-frame lag is added.
    float hairTrail = 0.6f;    // + streams backward
    float hairLift = 0;        // + lifts up
    float hairWave = 0;        // a ripple along the strands
    float clothTrail = 0;      // skirt and cloak: + streams backward
    // Effects.
    float sword = NO_SWORD;    // blade angle from up, + forward
    float smearFrom = 0, smearTo = 0;   // sword arc smear (angles as `sword`); none if equal
    bool kickSmear = false;
    float orb = 0;             // fireball radius in the near hand; 0 none
    float orbFreeX = 0;        // > 0: the fireball has left, flying at this x
    bool sparks = false;
    bool flashWhite = false;
    float squashAmt = 0;       // 0..1
    bool glint = false;        // a star on the raised fist
};

Pose idlePose(int f) {
    Pose p;
    const float add[4] = {0, 1, 1, 0};
    const float knee[4] = {4, 3, 3, 7};
    const float wave[4] = {0, 0.6f, 1.0f, 0.4f};
    const float cloth[4] = {0.1f, 0.35f, 0.5f, 0.25f};
    p.torsoAdd = add[f];
    p.leg[0].k = knee[f]; p.leg[1].k = knee[f];
    p.arm[0].a = -6 + add[f] * 2; p.arm[1].a = 10 - add[f];
    p.hairWave = wave[f];
    p.hairTrail = 0.5f + wave[f] * 0.3f;
    p.clothTrail = cloth[f];
    if (f == 2) p.eyes = EYE_BLINK;
    return p;
}

Pose runPose(int f) {
    // Near leg through the cycle: contact, down, passing, up, then the far leg's
    // turn (the far leg runs the same table four frames later).
    const float thigh[8] = {30, 14, -6, -30, -26, -12, 24, 44};
    const float knee[8]  = {12, 34, 18, 22, 44, 84, 98, 60};
    const float lift[8]  = {0, 0, 0.6f, 1.6f, 0, 0, 0.6f, 1.6f};
    Pose p;
    p.lean = 14;
    p.hx = STAND_X - 1;
    p.lift = lift[f];
    for (int s = 0; s < 2; ++s) {
        int i = (f + s * 4) % 8;
        p.leg[s] = {thigh[i], knee[i]};
        // Arms swing opposite to their own side's leg, elbows bent.
        p.arm[s] = {-thigh[i] * 1.1f + 6, 78 + thigh[i] * 0.3f};
    }
    p.neck = -6;
    p.hairTrail = 2.6f;
    p.hairLift = 0.4f;
    p.hairWave = (f % 4) * 0.5f;
    p.clothTrail = 2.4f + (f % 2) * 0.4f;
    p.mouth = MOUTH_REST;
    return p;
}

Pose kickPose(int f) {
    Pose p;
    switch (f) {
        case 0:   // anticipation: knee chambered high, guard up, lean back
            p.lean = -8; p.hx = STAND_X - 1;
            p.leg[0] = {78, 118}; p.leg[1] = {-4, 14};
            p.arm[0] = {50, 95}; p.arm[1] = {35, 105};
            p.mouth = MOUTH_GRIT;
            break;
        case 1:   // extension: the leg snaps out straight, toes pointed
            p.lean = -24; p.hx = STAND_X - 2;
            p.leg[0] = {88, 0}; p.leg[1] = {-8, 6};
            p.pointToe[0] = true;
            p.arm[0] = {-55, 25}; p.arm[1] = {-30, 45};
            p.kickSmear = true;
            p.mouth = MOUTH_OPEN;
            break;
        case 2:   // hold
            p.lean = -22; p.hx = STAND_X - 2;
            p.leg[0] = {86, 2}; p.leg[1] = {-8, 6};
            p.pointToe[0] = true;
            p.arm[0] = {-45, 30}; p.arm[1] = {-25, 50};
            p.mouth = MOUTH_OPEN;
            break;
        case 3:   // recoil: back to the chamber
            p.lean = -10; p.hx = STAND_X - 1;
            p.leg[0] = {68, 108}; p.leg[1] = {-4, 12};
            p.arm[0] = {40, 90}; p.arm[1] = {30, 100};
            p.mouth = MOUTH_GRIT;
            break;
        default:  // settle
            p.lean = 4;
            p.leg[0] = {14, 18}; p.leg[1] = {-8, 8};
            p.arm[0] = {12, 50}; p.arm[1] = {18, 60};
            break;
    }
    p.hairTrail = 0.8f;
    return p;
}

Pose swordPose(int f) {
    Pose p;
    switch (f) {
        case 0:   // wind-up: blade over the shoulder, weight back
            p.lean = -10; p.hx = STAND_X - 1;
            p.leg[0] = {18, 16}; p.leg[1] = {-18, 10};
            p.arm[0] = {195, 40}; p.arm[1] = {45, 60};
            p.sword = -115;
            p.mouth = MOUTH_GRIT;
            break;
        case 1:   // slash: a lunge, the arc smeared over her head
            p.lean = 18; p.hx = STAND_X - 1;
            p.leg[0] = {40, 36}; p.leg[1] = {-32, 6};
            p.arm[0] = {88, 0}; p.arm[1] = {-45, 25};
            p.sword = 100; p.smearFrom = -80; p.smearTo = 100;
            p.mouth = MOUTH_OPEN;
            break;
        case 2:   // follow-through: the blade keeps going down
            p.lean = 24; p.hx = STAND_X - 1;
            p.leg[0] = {42, 40}; p.leg[1] = {-32, 6};
            p.arm[0] = {50, 0}; p.arm[1] = {-40, 30};
            p.sword = 155; p.smearFrom = 100; p.smearTo = 155;
            p.mouth = MOUTH_OPEN;
            break;
        case 3:   // recover: blade back up
            p.lean = 8;
            p.leg[0] = {26, 22}; p.leg[1] = {-16, 8};
            p.arm[0] = {70, 55}; p.arm[1] = {0, 30};
            p.sword = 55;
            break;
        default:  // settle into a low guard
            p.lean = 4;
            p.leg[0] = {10, 10}; p.leg[1] = {-8, 6};
            p.arm[0] = {25, 45}; p.arm[1] = {12, 25};
            p.sword = 115;
            break;
    }
    p.hairTrail = 0.8f;
    return p;
}

Pose castPose(int f) {
    Pose p;
    p.leg[0] = {18, 14}; p.leg[1] = {-16, 6};
    switch (f) {
        case 0:   // draw back: hands at the hip, a spark kindles
            p.lean = -8; p.hx = STAND_X - 1;
            p.arm[0] = {-35, 100}; p.arm[1] = {-25, 95};
            p.orb = 1.3f; p.sparks = true;
            p.mouth = MOUTH_GRIT;
            break;
        case 1:   // hands come forward, the orb grows
            p.lean = 4;
            p.arm[0] = {50, 40}; p.arm[1] = {42, 46};
            p.orb = 2.6f;
            break;
        case 2:   // full thrust, the orb at its brightest
            p.lean = 12; p.hx = STAND_X + 1;
            p.leg[0] = {24, 20}; p.leg[1] = {-20, 4};
            p.arm[0] = {84, 0}; p.arm[1] = {78, 6};
            p.orb = 4.0f;
            p.mouth = MOUTH_OPEN;
            break;
        case 3:   // released: it flies, she rocks back
            p.lean = -6; p.hx = STAND_X - 1;
            p.arm[0] = {78, 12}; p.arm[1] = {70, 18};
            p.orb = 3.6f; p.orbFreeX = 41;
            p.mouth = MOUTH_OPEN;
            break;
        default:  // recoil settles
            p.lean = 1;
            p.leg[0] = {12, 10}; p.leg[1] = {-10, 6};
            p.arm[0] = {25, 45}; p.arm[1] = {15, 40};
            break;
    }
    p.hairTrail = 0.8f;
    return p;
}

Pose hurtPose(int f) {
    Pose p;
    if (f == 0) {
        p.lean = -22; p.hx = STAND_X - 2; p.neck = -10;
        p.leg[0] = {16, 26}; p.leg[1] = {-4, 22};
        p.arm[0] = {70, 50}; p.arm[1] = {52, 60};
        p.eyes = EYE_SHUT; p.mouth = MOUTH_OPEN;
        p.flashWhite = true; p.squashAmt = 1.0f;
        p.hairTrail = -1.6f; p.hairLift = 1.0f;   // thrown forward by the hit
    } else {
        p.lean = -8; p.hx = STAND_X - 1;
        p.leg[0] = {12, 22}; p.leg[1] = {-6, 18};
        p.arm[0] = {25, 45}; p.arm[1] = {20, 50};
        p.eyes = EYE_SHUT; p.mouth = MOUTH_GRIT;
        p.squashAmt = 0.35f;
        p.hairTrail = -0.4f;
    }
    return p;
}

Pose deathPose(int f) {
    Pose p;
    p.eyes = EYE_SHUT;
    switch (f) {
        case 0:   // the blow
            p.lean = -26; p.hx = STAND_X - 2; p.neck = -12;
            p.leg[0] = {14, 20}; p.leg[1] = {-6, 16};
            p.arm[0] = {75, 40}; p.arm[1] = {55, 50};
            p.mouth = MOUTH_OPEN; p.flashWhite = true;
            p.hairTrail = -1.8f; p.hairLift = 1.2f;
            break;
        case 1:   // knees buckle, head drops
            p.lean = 18; p.neck = 24;
            p.leg[0] = {30, 62}; p.leg[1] = {22, 56};
            p.arm[0] = {-4, 6}; p.arm[1] = {4, 6};
            p.hairTrail = 0.2f; p.hairLift = 0.8f;
            break;
        case 2:   // on her knees
            p.lean = 30; p.neck = 26;
            p.leg[0] = {22, 112}; p.leg[1] = {12, 104};
            p.arm[0] = {-12, 4}; p.arm[1] = {-6, 4};
            p.hairTrail = -0.6f;
            break;
        case 3:   // tipping forward, hands out
            p.lean = 62; p.neck = 18; p.hx = STAND_X - 2;
            p.leg[0] = {40, 115}; p.leg[1] = {30, 110};
            p.arm[0] = {-20, 30}; p.arm[1] = {-10, 25};
            p.hairTrail = -1.4f; p.hairLift = 0.6f;
            break;
        default:  // lying still, face down
            p.lean = 90; p.neck = 4; p.hx = STAND_X - 6;
            p.leg[0] = {-86, 2}; p.leg[1] = {-84, 6};
            p.pointToe[0] = p.pointToe[1] = true;
            p.arm[0] = {8, 0}; p.arm[1] = {-12, 6};
            p.hairTrail = 0.4f; p.hairLift = 0.9f;
            break;
    }
    return p;
}

Pose victoryPose(int f) {
    Pose p;
    p.eyes = EYE_HAPPY; p.mouth = MOUTH_SMILE;
    p.arm[1] = {-40, 105};   // far hand on her hip
    switch (f) {
        case 0:   // the fist comes up
            p.leg[0] = {8, 10}; p.leg[1] = {-6, 10};
            p.arm[0] = {45, 100};
            break;
        case 1:   // fist high, a little hop, the hair flips
            p.lift = 1.2f; p.lean = -10; p.neck = -10;
            p.leg[0] = {6, 4}; p.leg[1] = {-8, 6};
            p.arm[0] = {160, 0};
            p.hairLift = 2.6f; p.hairTrail = 1.6f;
            p.mouth = MOUTH_OPEN; p.glint = true;
            break;
        case 2:   // hold: the hair lands
            p.lean = -10; p.neck = -10;
            p.arm[0] = {162, 0};
            p.hairLift = 0.9f; p.hairTrail = 1.0f; p.hairWave = 1.0f;
            p.clothTrail = 0.6f;
            break;
        default:  // a pump
            p.leg[0] = {6, 9}; p.leg[1] = {-6, 9};
            p.lean = 4;
            p.arm[0] = {30, 105};
            p.hairWave = 0.5f;
            break;
    }
    return p;
}

Pose poseFor(int clip, int f) {
    switch (clip) {
        case HC_IDLE: return idlePose(f);
        case HC_RUN: return runPose(f);
        case HC_KICK: return kickPose(f);
        case HC_SWORD: return swordPose(f);
        case HC_CAST: return castPose(f);
        case HC_HURT: return hurtPose(f);
        case HC_DEATH: return deathPose(f);
        default: return victoryPose(f);
    }
}

// --------------------------------------------------------------------- rig ----

struct LegRig { V2 hip, knee, ankle, toe; };
struct ArmRig { V2 shoulder, elbow, hand; };
struct Rig {
    V2 hip, shoulder, head;
    V2 up, fwd;          // torso axis and its forward normal
    V2 headUp, headFwd;  // the head's own frame
    LegRig leg[2];
    ArmRig arm[2];
};

LegRig solveLeg(V2 hip, Limb l, bool pointed) {
    LegRig r;
    r.hip = hip;
    r.knee = hip + fromDown(l.a) * THIGH;
    const float shin = l.a - l.k;
    r.ankle = r.knee + fromDown(shin) * SHIN;
    V2 footDir = pointed ? fromDown(shin) : V2{cosDeg(shin), -sinDeg(shin)};
    r.toe = r.ankle + footDir * FOOT;
    return r;
}

Rig solve(const Pose& p) {
    Rig r;
    r.up = fromUp(p.lean);
    r.fwd = {-r.up.y, r.up.x};
    // Legs first at hip height 0, then lift the whole body so the lowest foot
    // stands on the floor (plus any hop).
    V2 hip0 = {p.hx, 0};
    float lowest = -1000;
    for (int s = 0; s < 2; ++s) {
        LegRig l = solveLeg(hip0, p.leg[s], p.pointToe[s]);
        lowest = std::max({lowest, l.knee.y, l.ankle.y, l.toe.y});
    }
    const float hy = GROUND - 0.5f - lowest - p.lift;
    r.hip = {p.hx, hy};
    for (int s = 0; s < 2; ++s) r.leg[s] = solveLeg(r.hip, p.leg[s], p.pointToe[s]);
    r.shoulder = r.hip + r.up * (TORSO + p.torsoAdd);
    r.headUp = fromUp(p.lean + p.neck);
    r.headFwd = {-r.headUp.y, r.headUp.x};
    r.head = r.shoulder + r.headUp * NECK;
    for (int s = 0; s < 2; ++s) {
        ArmRig& a = r.arm[s];
        const float wa = p.arm[s].a + p.lean;
        a.shoulder = r.shoulder + r.up * -1.0f + r.fwd * (s == 0 ? 0.3f : -0.3f);
        a.elbow = a.shoulder + fromDown(wa) * UPPER_ARM;
        a.hand = a.elbow + fromDown(wa + p.arm[s].k) * FOREARM;
    }
    return r;
}

// ------------------------------------------------------------------ painting --

struct Motion {
    V2 head, hip;   // how far they moved between the two previous frames
};

void paintCloak(Pix& c, const Rig& r, float trail) {
    // A pendulum hanging from the back of the shoulders, swung back by `trail`.
    const float swing = std::max(-10.0f, std::min(58.0f, 6.0f + trail * 16.0f));
    const V2 down = {-sinDeg(swing), cosDeg(swing)};
    const V2 topF = r.shoulder + r.fwd * 1.0f + r.up * 0.5f;
    const V2 topB = r.shoulder + r.fwd * -3.6f + r.up * 0.2f;
    const float len = TORSO + 5.0f;
    V2 hemB = topB + down * len + V2{-2.5f, 0};
    V2 hemF = topF + down * (len - 1.5f);
    V2 hemM = (hemB + hemF) * 0.5f + V2{-down.y, down.x} * (0.8f * (trail > 1 ? 1 : 0)) + down * 1.0f;
    hemB.y = std::min(hemB.y, static_cast<float>(GROUND));
    hemF.y = std::min(hemF.y, static_cast<float>(GROUND));
    hemM.y = std::min(hemM.y, static_cast<float>(GROUND));
    const V2 pts[5] = {topF, topB, hemB, hemM, hemF};
    c.poly(pts, 5, shade(CLOAK, 88));
    c.capsule(hemB, hemM, 0.7f, TRIM);
    c.capsule(hemM, hemF, 0.7f, TRIM);
    // A thin gold border down the leading edge of the himation.
    c.capsule(topF + down * 2.0f, hemF, 0.45f, shade(TRIM, 90));
}

void hairChain(const Rig& r, float trail, float lift, float wave, V2* pts, int n) {
    pts[0] = r.head + r.headFwd * -3.2f + r.headUp * 0.6f;
    for (int i = 1; i < n; ++i) {
        const float t = static_cast<float>(i) / (n - 1);
        V2 d = {-0.35f - trail * (0.25f + 0.35f * t), 1.0f - lift * (0.3f + 0.35f * t)};
        d.x += sinDeg(i * 70.0f + wave * 90.0f) * 0.25f * wave;
        pts[i] = pts[i - 1] + normalize(d) * 3.3f;
    }
}

void paintHairBack(Pix& c, const Rig& r, float trail, float lift, float wave) {
    const int N = 6;
    V2 pts[N];
    hairChain(r, trail, lift, wave, pts, N);
    const float rad[N] = {3.4f, 3.1f, 2.7f, 2.2f, 1.6f, 1.0f};
    for (int i = 0; i + 1 < N; ++i) c.capsule(pts[i], pts[i + 1], rad[i + 1], HAIR);
    for (int i = 1; i + 1 < N; ++i)   // a lighter strand down the middle
        c.capsule(pts[i] + V2{0.4f, -0.3f}, pts[i + 1] + V2{0.4f, -0.3f}, 0.5f, HAIR_HI);
}

void paintLeg(Pix& c, const LegRig& l, bool far, bool pointed) {
    const int pct = far ? FAR_SHADE : 100;
    // Bare legs, laced sandals.
    c.capsule(l.hip, l.knee, 1.9f, shade(SKIN, pct - 4));
    c.capsule(l.knee, l.ankle, 1.55f, shade(SKIN, pct));
    c.capsule(l.ankle, l.toe, pointed ? 1.2f : 1.3f, shade(SKIN, pct));
    // Sole under the foot, laces criss-crossing up the shin.
    const V2 ft = l.toe - l.ankle;
    const V2 sn = normalize(V2{-ft.y, ft.x});
    const V2 soleN = sn.y > 0 ? sn : sn * -1.0f;   // the side facing the ground
    c.capsule(l.ankle + soleN * 1.1f, l.toe + soleN * 1.0f, 0.7f, shade(SANDAL, pct));
    for (int i = 0; i < 4; ++i) {
        const V2 q = l.ankle + (l.knee - l.ankle) * (0.1f + 0.15f * i);
        c.dot(q + V2{(i % 2) ? 0.8f : -0.8f, 0}, shade(SANDAL, pct));
        c.dot(q + V2{(i % 2) ? -0.6f : 0.6f, 0.6f}, shade(SANDAL, pct + 10));
    }
    c.capsule(l.ankle, l.ankle + ft * 0.3f, 0.6f, shade(SANDAL, pct));
}

void paintArm(Pix& c, const ArmRig& a, bool far) {
    const int pct = far ? FAR_SHADE : 100;
    // Bare arms: a short chiton sleeve at the shoulder, a bronze cuff above the wrist.
    c.capsule(a.shoulder, a.elbow, 1.6f, shade(SKIN, pct - 4));
    c.capsule(a.elbow, a.hand, 1.4f, shade(SKIN, pct));
    c.capsule(a.shoulder, a.shoulder + (a.elbow - a.shoulder) * 0.45f, 1.9f, shade(TUNIC, pct - 4));
    const V2 cuff = a.elbow + (a.hand - a.elbow) * 0.62f;
    c.capsule(cuff, a.elbow + (a.hand - a.elbow) * 0.82f, 1.55f, shade(BRONZE, pct));
    c.disc(a.hand, 1.5f, shade(SKIN, far ? 86 : 100));
}

void paintSword(Pix& c, V2 hand, float angle) {
    const V2 d = fromUp(angle);
    const V2 n = {-d.y, d.x};
    // Xiphos: short grip, round pommel, small bar guard, leaf-shaped bronze blade.
    c.capsule(hand - d * 2.0f, hand + d * 0.8f, 0.8f, HILT);
    c.disc(hand - d * 2.4f, 1.0f, TRIM);
    c.capsule(hand + d * 1.4f + n * 1.8f, hand + d * 1.4f - n * 1.8f, 0.7f, TRIM);
    c.capsule(hand + d * 2.0f, hand + d * 5.0f, 0.75f, STEEL);    // narrow at the hilt
    c.capsule(hand + d * 5.0f, hand + d * 8.0f, 1.25f, STEEL);    // the leaf's belly
    c.capsule(hand + d * 8.0f, hand + d * 10.0f, 0.8f, STEEL);
    c.dot(hand + d * 10.8f, STEEL);                                // the point
    c.capsule(hand + d * 2.5f + n * 0.3f, hand + d * 9.0f + n * 0.3f, 0.35f, STEEL_HI);   // midrib
}

void paintTorso(Pix& c, const Rig& r, const Pose& p, float skirtTrail) {
    // Tunic: a tapered body from the hips to the shoulders.
    c.capsule(r.hip + r.up * 1.0f, r.shoulder + r.up * -1.2f, 3.0f, TUNIC);
    c.disc(r.shoulder + r.up * -2.0f + r.fwd * 0.4f, 3.1f, TUNIC);
    // Skirt: an A-line from the waist that follows the thighs and trails.
    const float aFront = std::min(std::max(p.leg[0].a, p.leg[1].a), 55.0f);
    const float aBack = std::max(std::min(p.leg[0].a, p.leg[1].a), -60.0f);
    const V2 waist = r.hip + r.up * 2.5f;
    const V2 wF = waist + r.fwd * 3.0f, wB = waist + r.fwd * -3.2f;
    V2 hemF = r.hip + fromDown(aFront) * 6.0f + V2{3.2f, 0};
    V2 hemB = r.hip + fromDown(aBack) * 6.0f + V2{-3.4f - skirtTrail * 1.3f, -std::max(0.0f, skirtTrail) * 0.6f};
    V2 hemM = (hemF + hemB) * 0.5f + V2{0, 1.0f};
    if (p.lean > 60) {   // lying down: the skirt lies along her
        hemF = r.hip + V2{-1, 3.0f}; hemB = r.hip + V2{-7, 2.5f}; hemM = r.hip + V2{-4, 3.5f};
    }
    hemF.y = std::min(hemF.y, static_cast<float>(GROUND));
    hemB.y = std::min(hemB.y, static_cast<float>(GROUND));
    hemM.y = std::min(hemM.y, static_cast<float>(GROUND));
    const V2 pts[5] = {wB, wF, hemF, hemM, hemB};
    c.poly(pts, 5, shade(TUNIC, 94));
    // Meander hem: a terracotta band with black key ticks, following the hem.
    const V2 hemPts[3] = {hemB, hemM, hemF};
    for (int s = 0; s < 2; ++s) {
        const V2 a = hemPts[s], b = hemPts[s + 1];
        c.capsule(a + V2{0, -1.0f}, b + V2{0, -1.0f}, 0.75f, MEANDER);
        const int steps = std::max(2, static_cast<int>(std::fabs(b.x - a.x) / 1.5f));
        for (int k = 0; k <= steps; k += 2) {
            const V2 q = a + (b - a) * (static_cast<float>(k) / steps);
            c.dot(q + V2{0, -1.4f}, INK);
            c.dot(q + V2{0.9f, -0.6f}, INK);
        }
    }
    // Terracotta girdle cord with a gold knot.
    c.capsule(waist + r.fwd * -3.0f, waist + r.fwd * 2.8f, 0.6f, BELT);
    c.dot(waist + r.fwd * 2.0f, TRIM);
    c.dot(waist + r.fwd * 2.0f + r.up * -1.0f, BELT);
    // Himation over the far shoulder, pinned with a gold fibula.
    c.capsule(r.shoulder + r.fwd * -2.6f, r.shoulder + r.fwd * 1.8f + r.up * -2.6f, 0.9f, CLOAK);
    c.dot(r.shoulder + r.fwd * 1.6f + r.up * -0.6f, TRIM);
}

void paintHead(Pix& c, const Rig& r, const Pose& p) {
    const V2 C = r.head, u = r.headUp, f = r.headFwd;
    auto at = [&](float fx, float uy) { return C + f * fx + u * uy; };
    c.capsule(r.shoulder + u * -0.5f, at(0.5f, -3.5f), 1.4f, SKIN);   // neck
    c.disc(C, HEAD_R, SKIN);
    // Hair over the crown and the back of the head, the face left clear.
    c.disc(at(-0.9f, 1.3f), HEAD_R - 0.2f, HAIR);
    c.disc(at(-2.4f, -0.6f), 3.7f, HAIR);
    c.disc(at(2.3f, -1.4f), 3.5f, SKIN);                // face
    c.dot(at(5.6f, -1.0f), SKIN);                       // nose (3/4 view)
    c.capsule(at(0.8f, 3.0f), at(4.4f, 2.0f), 1.2f, HAIR);   // fringe
    c.dot(at(4.9f, 1.3f), HAIR);
    c.capsule(at(-0.6f, 3.6f), at(2.6f, 3.4f), 0.5f, HAIR_HI);   // shine
    // Golden laurel wreath round the crown: a band with leaves pointing back.
    for (int i = 0; i < 6; ++i) {
        const float fx = 3.4f - i * 1.35f;
        const float uy = 2.4f + (i < 3 ? i * 0.35f : (5 - i) * 0.35f) - 0.2f;
        const V2 q = at(fx, uy);
        c.dot(q, LAUREL);
        c.dot(q + f * -0.8f + u * 0.9f, (i % 2) ? LAUREL_HI : LAUREL);
        c.dot(q + f * -0.8f + u * -0.9f, LAUREL);
    }
    c.dot(at(-4.6f, 1.4f), LAUREL_HI);   // the ribbon ends at the back
    // Eyes: two, 3/4 view, like the people sheet.
    const V2 e1 = at(1.4f, -0.6f), e2 = at(4.2f, -0.6f);
    switch (p.eyes) {
        case EYE_OPEN:
        case EYE_WIDE:
            c.dot(e1, INK); c.dot(e1 + u, INK);
            c.dot(e2, INK); c.dot(e2 + u, INK);
            break;
        case EYE_BLINK:
            c.dot(e1, INK); c.dot(e2, INK);
            break;
        case EYE_SHUT:   // squeezed: > <
            c.dot(e1, INK); c.dot(e1 + u + f * -0.9f, INK);
            c.dot(e2, INK); c.dot(e2 + u + f * 0.9f, INK);
            break;
        case EYE_HAPPY:  // ^ ^
            c.dot(e1 + u, INK); c.dot(e1 + f * -0.9f, INK); c.dot(e1 + f * 0.9f, INK);
            c.dot(e2 + u, INK); c.dot(e2 + f * -0.9f, INK); c.dot(e2 + f * 0.9f, INK);
            break;
    }
    c.dot(at(4.6f, -2.2f), shade(SKIN, 88));   // cheek
    const V2 m = at(3.0f, -3.6f);
    switch (p.mouth) {
        case MOUTH_OPEN: c.dot(m, MOUTH); c.dot(m + f, MOUTH); c.dot(m - u, MOUTH); c.dot(m - u + f, MOUTH); break;
        case MOUTH_SMILE: c.dot(m + f * -0.8f + u * 0.6f, shade(SKIN, 55)); c.dot(m, MOUTH); c.dot(m + f, MOUTH); break;
        case MOUTH_GRIT: c.dot(m, shade(SKIN, 55)); c.dot(m + f, shade(SKIN, 55)); c.dot(m + f * 2.0f, shade(SKIN, 55)); break;
        default: c.dot(m, shade(SKIN, 60)); c.dot(m + f, shade(SKIN, 60)); break;
    }
}

// --- effects: drawn after the outline, without one ---------------------------

void paintSmear(Pix& c, V2 centre, float from, float to, bool strong) {
    if (from == to) return;
    const float step = from < to ? 2.0f : -2.0f;
    const int span = static_cast<int>(std::fabs(to - from) / 2.0f);
    for (int i = 0; i <= span; ++i) {
        const float a = from + step * i;
        const float t = static_cast<float>(i) / std::max(1, span);   // 0 tail .. 1 lead
        const V2 d = fromUp(a);
        const float r0 = 10.0f + (1.0f - t) * 5.0f, r1 = 18.5f;
        const int alpha = static_cast<int>((strong ? 70 : 40) + t * (strong ? 170 : 110));
        for (float rr = r0; rr <= r1; rr += 0.5f) {
            const V2 p = centre + d * rr;
            const bool edge = rr > r1 - 1.6f;
            c.blend(static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.y)),
                    edge ? rgb(255, 255, 255, std::min(255, alpha + 40)) : rgb(255, 236, 190, alpha));
        }
    }
}

void paintOrb(Pix& c, V2 at, float r, bool flying) {
    if (flying) {
        for (int i = 1; i <= 4; ++i) {   // a tail of embers behind it
            const float t = static_cast<float>(i);
            c.disc(at + V2{-t * 2.6f, (i % 2 ? -0.8f : 0.8f)}, std::max(0.6f, r - t * 0.8f),
                   rgb(255, 150 - i * 20, 40, 220 - i * 40));
        }
    }
    for (int y = static_cast<int>(at.y - r - 3); y <= static_cast<int>(at.y + r + 3); ++y)
        for (int x = static_cast<int>(at.x - r - 3); x <= static_cast<int>(at.x + r + 3); ++x) {
            const float dx = x + 0.5f - at.x, dy = y + 0.5f - at.y;
            const float d = std::sqrt(dx * dx + dy * dy);
            if (d <= r * 0.45f) c.put(x, y, rgb(255, 250, 214));
            else if (d <= r * 0.8f) c.put(x, y, rgb(255, 196, 72));
            else if (d <= r) c.put(x, y, rgb(240, 110, 36));
            else if (d <= r + 1.6f) c.blend(x, y, rgb(255, 120, 40, 110));
        }
}

void paintSparks(Pix& c, V2 at) {
    const V2 off[4] = {{-2, -3}, {2, -2}, {-3, 1}, {1, 3}};
    for (const V2& o : off) c.blend(static_cast<int>(std::floor(at.x + o.x)),
                                    static_cast<int>(std::floor(at.y + o.y)), rgb(255, 220, 120, 230));
}

void paintKickSmear(Pix& c, const LegRig& l) {
    // Streaks trailing the foot along the swing (it came up from below).
    for (int i = 0; i < 4; ++i) {
        const V2 from = l.toe + V2{-1.0f - i * 0.5f, 2.0f + i * 1.8f};
        const V2 to = l.toe + V2{-8.0f + i, 4.0f + i * 3.0f};
        const int alpha = 200 - i * 40;
        const int steps = 10;
        for (int s = 0; s <= steps; ++s) {
            const V2 p = from + (to - from) * (static_cast<float>(s) / steps);
            c.blend(static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.y)),
                    rgb(255, 250, 235, alpha * (steps - s) / steps));
        }
    }
}

void paintGlint(Pix& c, V2 at) {
    const Color w = rgb(255, 250, 210, 240);
    for (int i = -3; i <= 3; ++i) {
        c.blend(static_cast<int>(std::floor(at.x + i)), static_cast<int>(std::floor(at.y)), w);
        c.blend(static_cast<int>(std::floor(at.x)), static_cast<int>(std::floor(at.y + i)), w);
    }
}

void paint(Pix& c, int clip, int frame) {
    const int n = heroClipFrames(clip);
    const bool loops = heroClipLoops(clip);
    auto frameAt = [&](int f) { return loops ? ((f % n) + n) % n : std::max(0, std::min(n - 1, f)); };
    const Pose p = poseFor(clip, frame);
    const Rig r = solve(p);
    // The one-frame lag: secondary motion answers the move between the two
    // previous frames.
    const Rig r1 = solve(poseFor(clip, frameAt(frame - 1)));
    const Rig r2 = solve(poseFor(clip, frameAt(frame - 2)));
    Motion m;
    m.head = r1.head - r2.head;
    m.hip = r1.hip - r2.hip;
    auto lag = [](float v) { return std::max(-1.2f, std::min(1.2f, v)); };
    const float hairTrail = p.hairTrail + lag(m.head.x * 0.45f);
    const float hairLift = p.hairLift + lag(m.head.y * 0.35f);
    const float clothTrail = p.clothTrail + lag(m.hip.x * 0.5f);

    // Back to front.
    paintCloak(c, r, clothTrail);
    paintHairBack(c, r, hairTrail, hairLift, p.hairWave);
    paintArm(c, r.arm[1], true);
    paintLeg(c, r.leg[1], true, p.pointToe[1]);
    paintLeg(c, r.leg[0], false, p.pointToe[0]);
    paintTorso(c, r, p, clothTrail);
    paintHead(c, r, p);
    if (p.sword != NO_SWORD) paintSword(c, r.arm[0].hand, p.sword);
    paintArm(c, r.arm[0], false);

    if (p.squashAmt > 0) c.squash(r.hip.x, 1.0f + 0.10f * p.squashAmt, 1.0f - 0.12f * p.squashAmt);
    c.clipGround();
    c.outline();
    c.rimLight();
    if (p.flashWhite) c.flash(62);

    // Effects, unoutlined, on top.
    if (p.smearTo != p.smearFrom) paintSmear(c, r.arm[0].shoulder, p.smearFrom, p.smearTo, frame == 1);
    if (p.kickSmear) paintKickSmear(c, r.leg[0]);
    if (p.orb > 0) {
        const V2 hands = (r.arm[0].hand + r.arm[1].hand) * 0.5f;
        if (p.orbFreeX > 0) paintOrb(c, {p.orbFreeX, hands.y}, p.orb, true);
        else paintOrb(c, hands + V2{p.orb * 0.8f, 0}, p.orb, false);
    }
    if (p.sparks) paintSparks(c, r.arm[0].hand);
    if (p.glint) paintGlint(c, r.arm[0].hand + V2{1, -2});
}

} // namespace

void paintHeroFrame(HeroCanvas& out, int clip, int frame) {
    clip = std::max(0, std::min(HC_COUNT - 1, clip));
    frame = std::max(0, std::min(heroClipFrames(clip) - 1, frame));
    Pix c;
    paint(c, clip, frame);
    out.w = W; out.h = H;
    out.rgba.assign(static_cast<size_t>(W) * H * 4, 0);
    for (int i = 0; i < W * H; ++i) {
        out.rgba[i * 4 + 0] = c.px[i].r; out.rgba[i * 4 + 1] = c.px[i].g;
        out.rgba[i * 4 + 2] = c.px[i].b; out.rgba[i * 4 + 3] = c.px[i].a;
    }
}

PixelSheet generateHeroSheet() {
    PixelSheet s;
    s.cols = HERO_SHEET_COLS; s.rows = HERO_SHEET_ROWS;
    s.width = W * s.cols; s.height = H * s.rows;
    s.rgba.assign(static_cast<size_t>(s.width) * s.height * 4, 0);
    for (int clip = 0; clip < HC_COUNT; ++clip)
        for (int f = 0; f < heroClipFrames(clip); ++f) {
            HeroCanvas cell;
            paintHeroFrame(cell, clip, f);
            const int idx = heroFrame(clip, f);
            const int col = idx % HERO_SHEET_COLS, row = idx / HERO_SHEET_COLS;
            for (int y = 0; y < H; ++y)
                for (int x = 0; x < W; ++x)
                    for (int k = 0; k < 4; ++k)
                        s.rgba[((static_cast<size_t>(row) * H + y) * s.width + col * W + x) * 4 + k] =
                            cell.rgba[(static_cast<size_t>(y) * W + x) * 4 + k];
        }
    return s;
}

} // namespace cv
