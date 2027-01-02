// whale.cpp — the patchwork whale: she swims through the sky, slowly.
//
// She is not a sprite: thirty rings of cloth, one behind the other, on a line that waves (the user: "plus majestueuse… de longues ondulations lentes").
// One wave takes BEAT seconds to go from her head to her tail; the head hardly moves, the tail a great deal, and it turns over at the end of each stroke.
// Her fins follow later, their tips later still. Whoever is `actor NAME whale` is drawn here (see director.cpp); `size` is the same as ever.
#include <algorithm>
#include <cmath>
#include "../stage/build.h"
#include "whale.h"
using namespace st;
namespace sol {
namespace {
const int   RINGS = 30, ROUND = 32;
const float LONG = 10, LAP = .10f;                            // her length, in her own metres; how far a ring goes under the next one
const float BEAT = 8.5f, WAVES = .62f;                        // seconds between two strokes of the tail; how much of a wave her body holds
const float HEAD_SWAY = .10f, TAIL_SWAY = 1.15f, ROLL = .07f, RISE = .34f, FIN_BEAT = .42f, LATE = .16f;   // how far the head and the tail go; how much she rolls and rises; her fins; how late each part is, in strokes
const float BACK_LIT = .30f, BELLY_LIT = .22f;               // she is seen from far, against the light: a little of her own
const float SIZE = .235f, MIDDLE = 1.15f;                     // for the old sprite of the same `size`: her scale, and how high her middle is
enum Part { FIN = RINGS, FINTIP, FLUKE, FLUKETIP, PARTS };
const uint32_t BLUES[8] = {0x2c4c8c, 0x3c6ea8, 0x243a70, 0x5a88b8, 0x34589c, 0x2a6a90, 0x4a5a9c, 0x1f3264};
float sm(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
float girth(float u) { return u < .34f ? .16f + 1.06f * std::pow(1 - std::pow(1 - u / .34f, 2.3f), .55f) : .15f + 1.07f * (1 - sm(std::pow((u - .34f) / .66f, .86f))); }   // u: 0 the nose, 1 where the tail begins
Mat cloth(uint32_t c, float glow = 0) { return {hex(c), M_CLOTH, glow, 0, 0}; }
V3 skin(float u, float a) {                                   // a: 0 her back, PI her belly
    const float r = girth(u), flat = u < .30f ? 1 - .22f * (1 - u / .30f) : 1, deep = std::cos(a) < 0 ? 1.06f + .10f * sm(1 - std::fabs(u - .26f) / .24f) : .94f; return {std::sin(a) * r * 1.05f, std::cos(a) * r * flat * deep, LONG * (.5f - u)}; }
void ring(Builder& b, int j) {
    const float u0 = j / (float)RINGS, u1 = std::min(1.f, (j + 1 + LAP * 3) / RINGS), um = (u0 + u1) * .5f; const V3 o{0, 0, LONG * (.5f - u0)}; const int row = j / 2;
    for (int g = 0; g < ROUND; g++) {
        const float a0 = g * 2 * PI / ROUND, a1 = (g + 1) * 2 * PI / ROUND, am = (a0 + a1) * .5f, down = std::fabs(am - PI); const int patch = (g + (row & 1) * 2) / 4; const float h = hash2(patch, row, 5); const bool belly = down < (um < .55f ? 1.02f : .70f - .5f * (um - .55f));
        Mat m = belly ? cloth((g & 1) && um < .52f ? 0xaab4cc : 0xdfe2ec, BELLY_LIT) : cloth(BLUES[(int)(h * 7.99f)], BACK_LIT); if (!belly && h > .975f) m = cloth(0xb8323c, BACK_LIT); if (!belly && h < .03f) m = cloth(0xd8c8a0, BACK_LIT);
        auto n = [&](float u, float a) { const V3 p = skin(u, a), pu = skin(std::min(1.f, u + .01f), a) - p, pa = skin(u, a + .02f) - p; V3 q = norm(cross(pa, pu)); return q.x * p.x + q.y * p.y < 0 ? q * -1.f : q; };
        const float tuck = 1 - .02f; auto at = [&](float u, float a, bool in) { V3 p = skin(u, a) - o; if (in) { p.x *= tuck; p.y *= tuck; } return p; };
        const uint32_t k = b.vert(at(u0, a0, false), n(u0, a0), m); b.vert(at(u0, a1, false), n(u0, a1), m); b.vert(at(u1, a1, true), n(u1, a1), m); b.vert(at(u1, a0, true), n(u1, a0), m); b.i.insert(b.i.end(), {k, k + 2, k + 1, k, k + 3, k + 2});
        if (!belly && (g + (row & 1) * 2) % 4 == 0) { const V3 p = (skin(u0, a0) + skin(u1, a0)) * .5f - o; b.box(p * 1.004f, {.045f, .014f, .020f}, cloth(0xe8dcc0, .10f), 0, 0, -a0); }                    // the seams: long pale stitches
        if (!belly && !(j & 1) && (g & 1)) { const V3 p = skin(u0 + .004f, am) - o; b.box(V3{p.x * 1.006f, p.y * 1.006f, p.z}, {.014f, .012f, .060f}, cloth(0xe8dcc0, .10f), 0, 0, -am); } }
    if (j == 0) b.ball({0, 0, -.02f}, {girth(0) * 1.04f, girth(0) * .82f, .10f}, 14, cloth(0x3c6ea8, .03f));
    for (int k = 0; k < 3; k++) { const float a = (hash2(j, k, 9) - .5f) * 3.4f, u = u0 + (u1 - u0) * .5f * hash2(j, k, 11); if (hash2(j, k, 13) > .55f) { const V3 p = skin(u, a) - o; b.ball(p, V3{1, 1, 1} * (.030f + .028f * hash2(j, k, 15)), 6, {hex(0xfff0c8), M_GLOW, 1.5f, 0, 0}); } }                                 // stars, sewn on her back
    if (j == RINGS * 17 / 100) for (int q = -1; q <= 1; q += 2) {                                                             // a small eye, very old, half shut
        const V3 p = skin(u0 + .018f, q * 1.86f) - o, n = norm(V3{(float)q, -.10f, .16f}); b.ball(p, {.075f, .125f, .155f}, 12, cloth(0x182448)); b.ball(p + n * .045f, {.055f, .070f, .090f}, 12, {hex(0x0a0c18), M_PLAIN, 0, 0, 0}); b.ball(p + n * .095f + V3{0, .022f, .025f}, {.012f, .018f, .018f}, 6, {hex(0xffffff), M_GLOW, 1.6f, 0, 0}); b.box(p + n * .075f + V3{0, .062f, 0}, {.040f, .020f, .115f}, cloth(0x2c4c8c, .03f), 0, .14f, 0); }
    if (u0 > .02f && u0 < .30f) for (int q = -1; q <= 1; q += 2) { const float s = u0 / .30f; const V3 p = skin((u0 + u1) * .5f, q * (1.98f + .18f * s * s - .10f * s)) - o; b.box(p * 1.004f, {.020f, .020f, LONG / RINGS * .56f}, cloth(0x182448), 0, 0, 0); }   // her mouth, a long line
    if (j == RINGS * 66 / 100 || j == RINGS * 66 / 100 + 1) { const bool first = !(j & 1) == !((RINGS * 66 / 100) & 1); const float y = girth(u0) * .90f; const V3 A{0, y + (first ? .02f : .26f), 0}, B{0, y - .03f, -LONG / RINGS * 1.05f}, C{0, y + (first ? .30f : .10f), -LONG / RINGS * 1.05f}, D{0, y - .03f, 0}; for (int q = -1; q <= 1; q += 2) { const V3 e{q * .05f, 0, 0}; if (q > 0) b.quad(D + e, B + e, C, A, cloth(0x243a70, .03f)); else b.quad(D + e, A, C, B + e, cloth(0x34589c, .03f)); } } }
void blade(Builder& b, V3 a0, V3 a1, V3 b0, V3 b1, float thick, uint32_t c, uint32_t under) {     // a flat piece of cloth between two edges, a little thick
    const int N = 5; const V3 up{0, thick, 0}; for (int k = 0; k < N; k++) { const float s = k / (float)N, t = (k + 1) / (float)N, f0 = std::sin(PI * std::min(1.f, .15f + s * .85f)), f1 = std::sin(PI * std::min(1.f, .15f + t * .85f)); const V3 p0 = lerp(a0, a1, s), p1 = lerp(a0, a1, t), q0 = lerp(b0, b1, s), q1 = lerp(b0, b1, t); const Mat m = cloth(k & 1 ? c : BLUES[(k * 3 + 1) % 8], BACK_LIT), w = cloth(under, BELLY_LIT);
        auto two = [&](V3 A, V3 B, V3 C, V3 D, const Mat& g, float sgn) { if (cross(B - A, D - A).y * sgn > 0) b.quad(A, B, C, D, g); else b.quad(A, D, C, B, g); }; two(p0 + up * f0, p1 + up * f1, q1 + up * (f1 * .6f), q0 + up * (f0 * .6f), m, 1); two(p0 - up * f0, p1 - up * f1, q1 - up * (f1 * .6f), q0 - up * (f0 * .6f), w, -1); }
    b.tube(a0, b0, thick * .9f, thick * .5f, 6, cloth(0x182448)); }
int part(int which) {
    static int M[PARTS]; static bool ready = false; if (!ready) { ready = true; std::fill(M, M + PARTS, -1); } if (M[which] >= 0) return M[which]; Builder b;
    if (which < RINGS) ring(b, which);
    else if (which == FIN) blade(b, {0, 0, .48f}, {0, 0, -.42f}, {1.55f, 0, .16f}, {1.55f, 0, -.60f}, .11f, 0x2c4c8c, 0xc8d0e0);       // both go along +x
    else if (which == FINTIP) { blade(b, {0, 0, .16f}, {0, 0, -.60f}, {1.25f, 0, -.42f}, {1.25f, 0, -.86f}, .07f, 0x34589c, 0xdfe2ec); b.ball({1.25f, 0, -.64f}, {.10f, .04f, .22f}, 8, cloth(0xdfe2ec, .05f)); }
    else if (which == FLUKE) blade(b, {0, 0, .30f}, {0, 0, -.34f}, {.95f, 0, .02f}, {.95f, 0, -.62f}, .10f, 0x243a70, 0xaab4cc);
    else { blade(b, {0, 0, .02f}, {0, 0, -.62f}, {1.0f, 0, -.52f}, {1.0f, 0, -.86f}, .06f, 0x2a6a90, 0xdfe2ec); b.ball({1.0f, 0, -.69f}, {.07f, .03f, .17f}, 8, cloth(0x2a6a90, .03f)); }
    return M[which] = gfxMesh(b.v, b.i); }
M4 basis(V3 x, V3 y, V3 z, V3 o) { M4 m; m.m[0] = x.x; m.m[1] = x.y; m.m[2] = x.z; m.m[4] = y.x; m.m[5] = y.y; m.m[6] = y.z; m.m[8] = z.x; m.m[9] = z.y; m.m[10] = z.z; m.m[12] = o.x; m.m[13] = o.y; m.m[14] = o.z; return m; }

struct Swim {   // where every part of her is, at that moment
    float beat; M4 body; float wave(float late) const { return std::sin(2 * PI * (beat - late)); }
    Swim(V3 at, float yaw, float size, double now, float bank) { const float s = SIZE * size; beat = (float)(std::fmod(now, BEAT * 64.) / BEAT); body = translate({at.x, at.y + MIDDLE * size + RISE * s * wave(.25f), at.z}) * rotY(yaw) * rotX(-.05f * wave(0)) * rotZ(ROLL * std::sin(PI * beat * .73f) - bank) * scale({s, s, s}); }
    V3 line(float u) const { const float a = HEAD_SWAY + (TAIL_SWAY - HEAD_SWAY) * std::pow(std::max(0.f, u - .12f) / .88f, 1.7f); return V3{.10f * std::sin(PI * beat * .5f + u * 2) * u, a * wave(u * WAVES), LONG * (.5f - u)}; }
    M4 stand(float u, V3 o) const { const V3 z = norm(line(std::max(0.f, u - .02f)) - line(std::min(1.08f, u + .02f))), x = norm(cross(V3{0, 1, 0}, z)); return basis(x, cross(z, x), z, o); } };
}  // namespace

float whaleMiddle(float size) { return MIDDLE * size; }
V3 whaleBack(V3 at, float yaw, float size, double now, float bank, float u, float side) { const Swim w(at, yaw, size, now, bank); const V3 p = skin(u, side); return xform(w.body * w.stand(u, w.line(u)), {p.x, p.y, 0}); }

void whaleDraw(Frame& f, V3 at, float yaw, float size, float alpha, double now, float bank) {
    const Swim w(at, yaw, size, now, bank); const M4& body = w.body; const V4 tint{f.fogCol.x, f.fogCol.y, f.fogCol.z, clamp(1 - alpha, 0, 1)}; auto wave = [&](float late) { return w.wave(late); }; auto line = [&](float u) { return w.line(u); }; auto stand = [&](float u, V3 o) { return w.stand(u, o); };
    auto put = [&](int which, const M4& m) { f.draws.push_back({part(which), body * m, tint}); };
    for (int j = 0; j < RINGS; j++) { const float u = j / (float)RINGS; put(j, stand(u, line(u))); }
    for (int q = -1; q <= 1; q += 2) { const M4 side = scale({(float)q, 1, 1});
        const float fin = -.32f + FIN_BEAT * wave(LATE), tip = .10f + .62f * FIN_BEAT * wave(2 * LATE); const M4 sh = stand(.30f, line(.30f)) * translate({q * girth(.30f) * .86f, -.46f, 0}) * side * rotY(.30f) * rotX(.14f * wave(LATE + .2f)) * rotZ(fin); put(FIN, sh); put(FINTIP, sh * translate({1.52f, 0, 0}) * rotZ(tip - fin * .35f));
        const float turn = -.55f * wave(WAVES + .22f), curl = .34f * wave(WAVES + .34f); const M4 t = stand(.99f, line(1.f)) * rotX(turn) * side * rotY(.16f) * rotZ(.10f + curl * .5f); put(FLUKE, t); put(FLUKETIP, t * translate({.93f, 0, 0}) * rotZ(curl)); } }
}  // namespace sol
