// tarn.cpp — the great lake, between the garden of the monks and Hiri (chapter 5; the user: "un espace grand et paisible, la montagne,
// un grand lac, la brume, des nuages, au loin… quand Clare regarde le lac, tout part au ralentit, juste pour montrer que le monde est paisible").
//
// Theme `tarn`. The water is the material M_WATER: it shows the real mirror image of what stands over it (`Frame::mirror`). Wherever a way
// goes over the water it is a jetty. Command: `gaze X Z DEGREES`: the heart of the lake. As long as Clare looks towards it, the whole world
// moves as slowly as in the Sight (`World::peace`), her too, and a few notes are heard; it costs nothing, and it
// ends as soon as she looks away. Nobody explains it.
// Its machines are those of the garden (zen.cpp), except that a `beam` over the water is a CARP as long as a boat, which leaps over the jetty.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "../stage/build.h"
#include "director.h"
#include "regions.h"
#include "sprite_index.h"
#include "waits.h"
using namespace st;
namespace sol {
namespace {
const float WATER_Y = -.30f, WATER_FAR = 235, WET = .9f;      // how far under the boards the water is; less land than WET metres: boards
const float BOWL_X = 30, BOWL_Z = -66, BOWL_R = 112;          // the lake: a round valley
const float MOUNT_X = 92, MOUNT_Z = -205, MOUNT_H = 70, MOUNT_R = 104;
const float ISLE_X = 6, ISLE_Z = -62, ISLE_R = 7.4f;
const float SLOW = 1.f / SIGHT_SLOW;
// the carp
const int   SEGS = 11; const float KOI_LONG = 4.3f, KOI_H = 3.3f, KOI_OUT = 2.6f; const int KOI_UP = 26, KOI_DOWN = 34;   // its length, how high and how far out it goes; ticks in the air before and after the middle of the jetty
const int   IDLE_KOI = 3; const float IDLE_EVERY = 11;        // those who leap far out, for nobody
// looking
const float GAZE_IN = .022f, GAZE_OUT = .035f, GAZE_SLACK = .24f;
const float VIEW_TURN = .40f, VIEW_FAR = .20f, VIEW_LOW = .36f, VIEW_UP = .75f, VIEW_SEES = .95f, VIEW_LOSES = .55f;   // how far the picture is turned towards the mountain, drawn back, lowered, raised; turned farther away than that, it is an ordinary one
const float NOTE_EVERY = 1.35f, NOTES[7] = {.5f, .5625f, .6667f, .75f, .8909f, 1.f, 1.3348f};
const int   BANKS_OF_MIST = 30, CLOUDS_UP = 11, CRANES = 5;
const V4    SURE{1.7f, .74f, .20f, 0};
float sm(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
Mat cloth(uint32_t c, float glow = 0) { return {hex(c), M_CLOTH, glow, 0, 0}; }
Mat plain(uint32_t c, float glow = 0) { return {hex(c), M_PLAIN, glow, 0, 0}; }
Mat wood(uint32_t c) { return {hex(c), M_WOOD, 0, 0, 0}; }
M4 basis(V3 x, V3 y, V3 z, V3 o) { M4 m; m.m[0] = x.x; m.m[1] = x.y; m.m[2] = x.z; m.m[4] = y.x; m.m[5] = y.y; m.m[6] = y.z; m.m[8] = z.x; m.m[9] = z.y; m.m[10] = z.z; m.m[12] = o.x; m.m[13] = o.y; m.m[14] = o.z; return m; }
float girth(float u) { return u < .3f ? .16f + .40f * std::sqrt(sm(u / .3f)) : .12f + .44f * (1 - sm((u - .3f) / .7f)); }   // of the carp: 0 its nose, 1 where the tail begins
enum { P_SEG = 0, P_TAIL = SEGS, P_FIN, P_HULL, P_BIRD, P_WING, P_COUNT };
void leaf3(Builder& b, V3 p, V3 q, V3 r, const Mat& m) { b.tri(p, q, r, m); b.tri(p, r, q, m); }
int part(int which) {
    static int M[P_COUNT]; static bool ready = false; if (!ready) { ready = true; std::fill(M, M + P_COUNT, -1); } if (M[which] >= 0) return M[which]; Builder b;
    const Mat white = cloth(0xf4ece4, .16f), red = cloth(0xd8402c, .20f), ink = cloth(0x20222e, .04f), gold = plain(0xe8b04c, .5f);
    if (which < SEGS) { const float u0 = which / (float)SEGS, u1 = std::min(1.f, (which + 1.5f) / SEGS), L = KOI_LONG / SEGS; const float r0 = girth(u0), r1 = girth(u1); const int ROUND = 18; static const uint8_t RED[SEGS] = {0, 1, 1, 0, 1, 1, 1, 0, 0, 1, 1};   // its red patches, on the back only
        for (int g = 0; g < ROUND; g++) { const float a0 = g * 2 * PI / ROUND, a1 = (g + 1) * 2 * PI / ROUND, am = (a0 + a1) * .5f, top = std::cos(am), wave = .15f + .30f * std::sin(which * 1.9f + 1.3f * std::sin(am)); const Mat& m = RED[which] && top > wave ? red : which == 7 && top > .55f && std::sin(am) > -.2f ? ink : white;
            auto at = [&](float a, float r, float z, float in) { return V3{std::sin(a) * r * .74f * in, std::cos(a) * r * in, z}; }; auto n = [&](float a) { return norm(V3{std::sin(a), std::cos(a) * .8f, .1f}); }; const uint32_t k = b.vert(at(a0, r0, 0, 1), n(a0), m); b.vert(at(a1, r0, 0, 1), n(a1), m); b.vert(at(a1, r1, -L * 1.5f, .97f), n(a1), m); b.vert(at(a0, r1, -L * 1.5f, .97f), n(a0), m); b.i.insert(b.i.end(), {k, k + 2, k + 1, k, k + 3, k + 2});
            if (which > 1 && (g + which) % 2 == 0 && top > -.4f) { const V3 q = at(am, (r0 + r1) * .5f, -L * .5f, 1.005f); b.box(q, {.030f, .012f, .055f}, gold, 0, 0, -am); } }                // a few scales sewn in gold
        if (!which) { b.ball({0, 0, .02f}, {.13f, .16f, .15f}, 12, white); for (int q = -1; q <= 1; q += 2) { b.tube({q * .09f, -.05f, .08f}, {q * .22f, -.24f, .20f}, .018f, .006f, 5, gold); } }
        if (which == 1) for (int q = -1; q <= 1; q += 2) { b.ball({q * .245f, .10f, -.02f}, {.045f, .085f, .085f}, 10, gold); b.ball({q * .280f, .10f, 0}, {.025f, .045f, .045f}, 8, ink); }
        if (which >= 3 && which <= 6) { const float h0 = .34f * std::sin((which - 2.6f) / 4.4f * PI), h1 = .34f * std::sin((which - 1.6f) / 4.4f * PI); leaf3(b, {0, r0 * .9f, 0}, {0, r1 * .9f, -L}, {0, r1 + h1, -L * 1.3f}, red); leaf3(b, {0, r0 * .9f, 0}, {0, r1 + h1, -L * 1.3f}, {0, r0 + std::max(0.f, h0), -L * .3f}, white); } }
    else if (which == P_TAIL) for (int q = -1; q <= 1; q += 2) for (int j = 0; j < 4; j++) { const float a0 = q * (.10f + .22f * j), a1 = q * (.10f + .22f * (j + 1)), l0 = .75f + .17f * j, l1 = .75f + .17f * (j + 1); leaf3(b, {0, q * .06f, .08f}, {.04f * j, std::sin(a0) * l0, -std::cos(a0) * l0}, {.04f * (j + 1), std::sin(a1) * l1, -std::cos(a1) * l1}, j & 1 ? red : white); }
    else if (which == P_FIN) for (int j = 0; j < 3; j++) { const float a0 = .2f + .30f * j, a1 = a0 + .30f, l0 = .62f - .10f * j, l1 = .52f - .10f * j; leaf3(b, {0, 0, 0}, {std::cos(a0) * l0, -.04f, -std::sin(a0) * l0}, {std::cos(a1) * l1, -.06f, -std::sin(a1) * l1}, j & 1 ? red : white); }
    else if (which == P_HULL) { const int N = 14; const Mat out = wood(0x6e4636), in = wood(0x4a3028), lip = wood(0xa87850); auto rib = [&](int j, float up) { const float u = 2.f * j / N - 1, w = .66f * std::sqrt(std::max(0.f, 1 - std::pow(std::fabs(u), 2.6f))) + .03f; return V3{w * (.62f + .38f * up), -.18f + .52f * up + .34f * std::pow(std::fabs(u), 3.f), u * 2.5f}; };
        for (int j = 0; j < N; j++) for (int q = -1; q <= 1; q += 2) { auto at = [&](int k, float up) { V3 p = rib(k, up); p.x *= q; return p; }; const V3 A = at(j, 0), B = at(j + 1, 0), C = at(j + 1, 1), D = at(j, 1); leaf3(b, A, B, C, q > 0 ? out : in); leaf3(b, A, C, D, q > 0 ? in : out); b.tube(D, C, .045f, .045f, 6, lip, false); leaf3(b, {0, A.y, A.z}, A, B, in); leaf3(b, {0, A.y, A.z}, B, {0, B.y, B.z}, in); } b.box({0, .16f, .2f}, {.52f, .04f, .22f}, lip); }
    else if (which == P_BIRD) { b.ball({0, 0, 0}, {.16f, .15f, .42f}, 10, white); b.tube({0, .04f, .34f}, {0, .10f, 1.05f}, .075f, .040f, 7, white); b.ball({0, .11f, 1.10f}, {.055f, .055f, .085f}, 8, white); b.ball({0, .155f, 1.09f}, {.035f, .022f, .05f}, 6, red); b.tube({0, .10f, 1.16f}, {0, .08f, 1.42f}, .022f, .004f, 5, ink); b.tube({0, -.03f, -.36f}, {0, -.05f, -1.05f}, .030f, .014f, 5, ink); }   // a crane, stretched out
    else { leaf3(b, {0, 0, .22f}, {.80f, .03f, .26f}, {0, 0, -.24f}, white); leaf3(b, {.80f, .03f, .26f}, {.78f, .02f, -.24f}, {0, 0, -.24f}, white); leaf3(b, {.80f, .03f, .26f}, {1.65f, .03f, -.10f}, {.78f, .02f, -.24f}, white); leaf3(b, {1.05f, .035f, .10f}, {1.65f, .035f, -.12f}, {.78f, .025f, -.40f}, ink); leaf3(b, {.78f, .02f, -.24f}, {.70f, .02f, -.44f}, {0, 0, -.24f}, ink); }
    return M[which] = gfxMesh(b.v, b.i); }
float cone(float r, float H, float R, float p) { return H * std::pow(std::max(0.f, 1 - r / R), p); }
}  // namespace

// Metres of land under this point: less than nothing is water.
float tarnLand(float x, float z) {
    const float shore = z > 2 ? 5.2f + (z - 2) * 1.5f : 4.6f + .5f * std::sin(z * .31f), south = std::min(shore - x, z + 40 + .16f * x), isle = ISLE_R + .5f * std::sin(std::atan2(z - ISLE_Z, x - ISLE_X) * 5) - std::hypot(x - ISLE_X, z - ISLE_Z), north = std::min(-97.5f + 1.2f * std::sin(x * .4f) - z, 13 + (-97.5f - z) * .55f - std::fabs(x));
    return std::max(std::max(south, isle), north); }
float tarnGround(float x, float z, float bank) { const float L = tarnLand(x, z); return -1.5f + 1.5f * sm((L + 1.7f) / 2.6f) + bank * sm((L - 1.2f) / 5); }

// What is beyond the ground she walks on: the water, the valley round it, the mountain; and the jetties.
void tarn(Set& s, Builder& b, int seed) {
    auto tint = [&](size_t v0, const std::function<V3(const V3&)>& f) { for (size_t i = v0; i < b.v.size(); i++) { const V3 c = f(b.v[i].p); for (int k = 0; k < 3; k++) b.v[i].c[k] = (uint8_t)(255 * clamp(k == 0 ? c.x : k == 1 ? c.y : c.z, 0, 1)); } };
    b.ground(-WATER_FAR, BOWL_Z - WATER_FAR, WATER_FAR, BOWL_Z + 150, 9, [](float, float) { return WATER_Y; }, {{1, 1, 1}, M_WATER, 0, 0, 0});
    const float NEAR = 21; auto out = [&](float x, float z) { return std::max(std::max(s.x0 - x, x - s.x1), std::max(s.z0 - z, z - s.z1)) - NEAR; };
    auto hill = [&](float x, float z) { const float o = out(x, z); if (o < 0) return -4.f; const float r = std::hypot(x - BOWL_X, z - BOWL_Z) + 16 * (vnoise(x * .03f, z * .03f, seed) - .5f), far = sm((r - BOWL_R) / 34), L = tarnLand(x, z); return std::max(-4 + far * (7 + 15 * vnoise(x * .024f, z * .024f, seed + 1)), L > 2 ? sm(o / 14) * (1.5f + 6 * vnoise(x * .06f, z * .06f, seed + 2)) - .3f : -4.f); };
    size_t v0 = b.v.size(); b.ground(-190, BOWL_Z - 175, 215, BOWL_Z + 170, 4.8f, hill, {{1, 1, 1}, M_SNOW, 0, 0, 5 * (1 / 255.f)}); tint(v0, [&](const V3& p) { const float r = std::hypot(p.x - BOWL_X, p.z - BOWL_Z); return lerp(lerp(hex(0x50708c), hex(0x8c84b0), sm((r - 90) / 90)), hex(0xdce4f6), .55f * sm((p.y - 7) / 9)) * (.78f + .40f * vnoise(p.x * .07f, p.z * .07f, 4)); });
    v0 = b.v.size(); b.ground(MOUNT_X - 170, MOUNT_Z - 70, MOUNT_X + 125, MOUNT_Z + 105, 3.3f, [&](float x, float z) { const float dx = x - MOUNT_X, dz = z - MOUNT_Z, r = std::hypot(dx, dz), a = std::atan2(dz, dx), rib = 1 + .05f * std::sin(a * 9 + 1) + .035f * std::sin(a * 21 + r * .05f); float h = std::min(cone(r * rib, MOUNT_H, MOUNT_R, 1.75f), MOUNT_H * .93f + .6f * std::sin(a * 6)); h = std::max(h, cone(std::hypot(x - MOUNT_X + 84, z - MOUNT_Z + 8) * (1 + .1f * std::sin(a * 13)), 27, 60, 1.2f)); h = std::max(h, cone(std::hypot(x - MOUNT_X + 128, z - MOUNT_Z + 26), 21, 52, 1.1f)); h = std::max(h, cone(std::hypot(x - MOUNT_X - 82, z - MOUNT_Z - 6), 24, 56, 1.15f)); return h - 4 + 1.5f * (vnoise(x * .2f, z * .2f, seed) - .5f) * std::min(1.f, h * .1f); }, {{1, 1, 1}, M_SNOW, 0, 0, 2 * (1 / 255.f)});
    tint(v0, [&](const V3& p) { const float a = std::atan2(p.z - MOUNT_Z, p.x - MOUNT_X), line = 27 + 9 * std::sin(a * 9 + 1) + 5 * std::sin(a * 21) + 10 * (vnoise(p.x * .16f, p.z * .16f, 6) - .5f), up = sm((p.y - line) / 7); return lerp(lerp(hex(0x56648e), hex(0x4a5a9a), sm(p.y / 24)), hex(0xf8eef0), up); });
    for (int j = 0; j < 420; j++) { const float x = -95 + 170 * hash2(j, 81), z = 45 - 195 * hash2(j, 82), o = out(x, z); if (o < 1 || hill(x, z) < .3f || (tarnLand(x, z) < 2 && std::hypot(x - BOWL_X, z - BOWL_Z) < BOWL_R)) continue; const V3 p{x, hill(x, z) - .3f, z}; const float h = 4 + 4.5f * hash2(j, 83); if (j % 7) b.pine(p, h, j); else b.birch(p, h * .8f, j); }
    // the jetties
    const Mat pl[3] = {wood(0x9a7458), wood(0x86624c), wood(0xaa8462)}, post = wood(0x5a4034), rope = cloth(0xc8b088); int id = 0;
    for (const Lane& l : s.lanes) { const float dx = l.x1 - l.x0, dz = l.z1 - l.z0, L = std::hypot(dx, dz), yaw = std::atan2(dx, dz); if (L < 4) continue; const V3 d{dx / L, 0, dz / L}, r{d.z, 0, -d.x};
        for (float t = 0; t < L; t += .36f) { id++; const V3 c{l.x0 + d.x * t, -.055f, l.z0 + d.z * t}; if (tarnLand(c.x, c.z) > WET + .5f) continue; b.box(c + r * ((hash2(id, 1) - .5f) * .16f), {l.r + .10f, .050f, .162f}, pl[(int)(hash2(id, 2) * 3) % 3], yaw + (hash2(id, 3) - .5f) * .03f);
            if (id % 9 == 0) for (int q = -1; q <= 1; q += 2) { const V3 o = c + r * (q * (l.r + .05f)); b.tube(o - V3{0, 1.6f, 0}, o + V3{0, .34f, 0}, .115f, .10f, 8, post); b.tube(o + V3{0, .16f, 0}, o + V3{0, .27f, 0}, .125f, .125f, 9, rope); b.ball(o + V3{0, .35f, 0}, {.12f, .06f, .12f}, 8, cloth(0xeef2fc)); } }
        for (int q = -1; q <= 1; q += 2) for (float t = 0; t + 1 < L; t += 1) { const V3 p{l.x0 + d.x * t, -.19f, l.z0 + d.z * t}; if (tarnLand(p.x, p.z) < WET) b.tube(p + r * (q * l.r * .7f), p + d + r * (q * l.r * .7f), .07f, .07f, 5, post, false); } }
    // an old pine on the island, leaning over the water; two smaller islands; reeds; a red gate standing in the lake
    auto old = [&](V3 p, float h, int k) { V3 o = p; const Mat bark = wood(0x4c3834); for (int j = 1; j <= 6; j++) { const float u = j / 6.f; const V3 e = p + V3{h * (.42f * u * u + .06f * std::sin(u * 7)), h * .82f * u, h * .10f * std::sin(u * 4)}; b.tube(o, e, .24f * h * .2f * (1.25f - u), .24f * h * .2f * (1.1f - u), 8, bark, false); o = e; if (j > 2) for (int q = 0; q < 2; q++) { const float a = j * 2.2f + q * 2.6f + k; const V3 t = e + V3{std::cos(a), .10f, std::sin(a)} * (h * (.36f - .035f * j)); b.tube(e, t, .05f, .03f, 5, bark, false); b.ball(t + V3{0, .08f, 0}, {h * .20f, h * .058f, h * .16f}, 10, cloth(q ? 0x2c5a58 : 0x35665a), .10f, j + q); b.ball(t + V3{0, .08f + h * .045f, 0}, {h * .16f, h * .030f, h * .13f}, 9, cloth(0xe4ebf8)); } } };
    old({ISLE_X + 5.3f, -.05f, ISLE_Z - 2.6f}, 5.4f, 1); s.solids.push_back({ISLE_X + 5.3f, ISLE_Z - 2.6f, .5f});   // on the right: the camera goes by on the left (tarnLook)
    static const float I[4][3] = {{27, -47, 3.4f}, {38, -84, 5.0f}, {-24, -70, 4.2f}, {58, -30, 5.5f}}; for (int j = 0; j < 4; j++) { const V3 c{I[j][0], -1.0f, I[j][1]}; const float r = I[j][2]; b.ball(c, {r, 1.7f, r * .8f}, 14, {hex(0x66708c), M_STONE, 0, 0, .8f}, .14f, j); b.ball(c + V3{r * .4f, .2f, r * .2f}, {r * .5f, 1.5f, r * .45f}, 10, {hex(0x5a6484), M_STONE, 0, 0, .8f}, .18f, j + 9); old(c + V3{-r * .25f, 1.5f, 0}, r * 1.05f, j * 3); }
    for (int j = 0; j < 260; j++) { const float x = -9 + 24 * hash2(j, 31), z = 14 - 128 * hash2(j, 32), L = tarnLand(x, z), d = laneDist(s.lanes.data(), (int)s.lanes.size(), x, z); if (L > .1f || L < -1.7f || d < .5f) continue; for (int q = 0; q < 4; q++) { const float a = hash2(j, 33 + q) * 6.28f, h = .55f + .55f * hash2(j, 40 + q); const V3 o{x + .22f * std::cos(a), WATER_Y - .1f, z + .22f * std::sin(a)}, e = o + V3{.10f * std::cos(a), h, .10f * std::sin(a)}; b.tube(o, e, .016f, .010f, 4, cloth(0x9a9468), false); if (q < 2) b.tube(e - V3{0, .02f, 0}, e + V3{0, .17f, 0}, .034f, .030f, 6, cloth(0x7a4a34)); } }
    { const V3 g{33, WATER_Y, -62}; const Mat rd = wood(0xb83c2c), top = wood(0x2c3040); for (int q = -1; q <= 1; q += 2) { b.tube(g + V3{0, -1, q * 3.f}, g + V3{0, 6.2f, q * 2.8f}, .34f, .28f, 12, rd); b.box(g + V3{0, .4f, q * 3.f}, {.46f, .5f, .46f}, top); } b.box(g + V3{0, 4.9f, 0}, {.20f, .22f, 3.5f}, rd); for (int j = -4; j <= 4; j++) { const float u = j / 4.f; b.box(g + V3{0, 6.35f + .5f * u * u, j * 1.05f}, {.34f, .24f, .56f}, rd, 0, 0, 0); b.box(g + V3{0, 6.68f + .5f * u * u, j * 1.05f}, {.46f, .11f, .57f}, top); b.box(g + V3{0, 6.82f + .5f * u * u, j * 1.05f}, {.42f, .05f, .55f}, cloth(0xeaf0fc)); } b.box(g + V3{0, 5.6f, 0}, {.12f, .55f, .34f}, top); }
}

bool Director::tarnCmd(const Cmd& c) { if (c.op != "gaze") return false; gaze = Gaze(); gaze.on = true; gaze.x = (float)atof(c.a[0].c_str()); gaze.z = (float)atof(c.a[1].c_str()); gaze.cone = (float)atof(c.a[2].c_str()) * PI / 180; return true; }

void Director::tarnTick() {
    if (!gaze.on) { w.peace = 0; return; }
    const float a = std::fabs(std::remainder(std::atan2(gaze.x - w.p.x, gaze.z - w.p.z) - std::atan2(w.p.dx, w.p.dz), 2 * PI)); const bool looks = mode == M_PLAY && w.ally && waitFor == W_EXPLORE && w.p.st == P_FREE && a < gaze.cone + (w.peace ? GAZE_SLACK : 0);
    if (looks && !w.peace) gaze.note = now + .5; w.peace = looks; if (looks && gaze.k > .85f && !var("gazed")) { vars["gazed"] = 1; for (Rule& r : rules) if (!r.talk) r.in = false; }   /* what waits for that look (`?gazed when near`) starts now, although she has been there all along */ gaze.k = clamp(gaze.k + (looks ? GAZE_IN : -GAZE_OUT), 0, 1); gaze.lost += (1 - SLOW) * sm(gaze.k) / HZ;
    if (looks && now > gaze.note) { gaze.note = now + NOTE_EVERY * (1 + (int)(hash2(gaze.n, 5) * 2.4f) * .5f); gaze.at = clamp(gaze.at + (int)std::floor(hash2(++gaze.n, 3) * 5) - 2, 0, 6); synthSfx(SFX_HARP, .50f, .5f * hash2(gaze.n, 7) - .1f, NOTES[(int)gaze.at]); if (gaze.n % 5 == 1) synthSfx(SFX_BELL, .16f, .3f, .5f); }
    if (din == DIN_PARK) synthDin(din, 1 - .6f * gaze.k);
    for (Actor& q : actors) if (q.sheet == SH_MONK && tarnLand(q.x, q.z) < 0) { q.clip = q.still = "sit"; q.lift = -.10f; q.shadow = 0; }   // the one in the boat
    if (mode != M_PLAY || gaze.heard == w.wtick) return; gaze.heard = w.wtick;
    for (int i = 0; i < w.nTraps; i++) { const Trap& q = w.traps[i]; if (q.kind != TR_BEAM) continue; const float x = (q.x0 + q.x1) * .5f, z = (q.z0 + q.z1) * .5f, v = clamp(1 - std::hypot(x - w.p.x, z - w.p.z) / 15, 0, 1), pan = clamp((x - w.p.x) / 9, -.8f, .8f); if (v <= 0 || tarnLand(x, z) > WET) continue;
        const int k = trapClock(q, w.wtick) - TRAP_LEAD - (int)q.v / 2; if (k != -KOI_UP && k != KOI_DOWN - 6) continue; const float dx = q.x1 - q.x0, dz = q.z1 - q.z0, L = std::hypot(dx, dz); const bool in = k > 0; const V3 at = in ? V3{q.x1 + dx / L * (KOI_OUT - .5f), WATER_Y, q.z1 + dz / L * (KOI_OUT - .5f)} : V3{q.x0 - dx / L * (KOI_OUT - .5f), WATER_Y, q.z0 - dz / L * (KOI_OUT - .5f)};
        synthSfx(SFX_DOUSE, .55f * v, pan, in ? .62f : 1.05f); if (in) synthSfx(SFX_SLAM, .18f * v, pan, .7f); burst(at + V3{0, .3f, 0}, in ? 34 : 22, {.9f, 1.25f, 1.6f, .1f}, in ? 4.2f : 3.2f, 0, 2.2f); } }

// One view for the whole lake, and it stays (the user: "quand je bouge il reset la caméra, c'est un peu chiant"): it once turned to the lake whenever she looked at
// it and came back as soon as she walked. Now the mountain is always in the picture, wherever she is and whatever she looks at; only Q and E turn it away.
void Director::tarnLook(float& d, float& pitch, float& yaw, float& up) const {
    if (!gaze.on) return; const float want = std::remainder(std::atan2(w.p.x - MOUNT_X, w.p.z - MOUNT_Z) - yaw, 2 * PI), k = 1 - sm((std::fabs(want) - VIEW_SEES) / VIEW_LOSES); d *= 1 + VIEW_FAR * k; pitch *= 1 - VIEW_LOW * k; yaw += clamp(want, -VIEW_TURN, VIEW_TURN) * k; up += VIEW_UP * k; }

// The carp in the air: u goes from 0 (out of the water) to 1 (into it again), over the jetty from a to c.
static void koiDraw(Frame& f, V3 a, V3 c, float u, float size, float high) {
    const V3 d = norm(c - a), from = a - d * KOI_OUT, to = c + d * KOI_OUT; const float far = len(to - from), back = KOI_LONG * size / (far + high * .9f);
    auto line = [&](float q) { return V3{from.x + (to.x - from.x) * q, WATER_Y - .55f * size + high * 4 * q * (1 - q), from.z + (to.z - from.z) * q}; };
    auto stand = [&](float q) { const V3 z = norm(line(q + .01f) - line(q - .01f)), x = norm(cross(V3{0, 1, 0}, z)); return basis(x, cross(z, x), z, line(q)); }; const M4 sz = scale({size, size, size});
    for (int j = 0; j < SEGS; j++) { const float q = u - back * (j / (float)SEGS - .35f); if (line(q).y < WATER_Y - 1.2f * size) continue; const M4 m = stand(q) * translate({.10f * size * std::sin(j * .7f - u * 16) * (j / (float)SEGS), 0, 0}) * sz; f.draws.push_back({part(P_SEG + j), m, {1, 1, 1, 0}}); if (j == 2) for (int e = -1; e <= 1; e += 2) f.draws.push_back({part(P_FIN), m * translate({e * .30f, -.24f, 0}) * scale({(float)e, 1, 1}) * rotZ(.35f * std::sin(u * 20)), {1, 1, 1, 0}}); }
    const float q = u - back * .65f; f.draws.push_back({part(P_TAIL), stand(q) * sz * rotY(.5f * std::sin(u * 18)), {1, 1, 1, 0}}); }

static void ripple(Frame& f, V3 p, float r, float k) { for (int j = 0; j < 2; j++) { Fx e; e.c = {p.x, WATER_Y + .03f, p.z}; const float R = r * (1 - .35f * j); e.u = {R, 0, 0}; e.v = {0, 0, R}; e.kind = FX_RING; e.col = V4{.75f, .90f, 1.1f, 0} * k; e.par = {.05f, 0, 0, 0}; f.fx.push_back(e); } }

bool Director::tarnTrap(Frame& f, const Trap& q, float k) const {
    if (theme != "tarn" || q.kind != TR_BEAM) return false; const V3 a{q.x0, 0, q.z0}, c{q.x1, 0, q.z1}, m = (a + c) * .5f; if (tarnLand(m.x, m.z) > WET) return false;
    const float g = k - TRAP_LEAD - q.v * .5f, told = clamp(k / TRAP_LEAD, 0, 1), L = len(c - a), yaw = std::atan2(c.x - a.x, c.z - a.z); const V3 d = norm(c - a);
    if (k < TRAP_LEAD) { Fx e; e.c = {m.x, .05f, m.z}; e.u = V3{std::cos(yaw), 0, -std::sin(yaw)} * (BEAM_R + .10f); e.v = V3{std::sin(yaw), 0, std::cos(yaw)} * (L * .5f); e.kind = FX_LINE; e.col = SURE * (.25f + .75f * told); e.par = {told, std::floor(L * 1.4f), 0, 0}; f.fx.push_back(e); ripple(f, a - d * KOI_OUT, .5f + 1.2f * told, .5f * told); }   // something turns under the water
    if (g > -KOI_UP && g < KOI_DOWN) koiDraw(f, a, c, (g + KOI_UP) / (KOI_UP + KOI_DOWN), 1, KOI_H);
    if (g > KOI_DOWN - 6 && g < KOI_DOWN + 60) { const float u = (g - KOI_DOWN + 6) / 66; ripple(f, c + d * KOI_OUT, 1 + 3.4f * u, .55f * (1 - u)); } if (g > -KOI_UP && g < 50) { const float u = (g + KOI_UP) / (50.f + KOI_UP); ripple(f, a - d * KOI_OUT, 1 + 2.8f * u, .5f * (1 - u)); }
    return true; }

void Director::tarnDraw(Frame& f) const {
    if (theme != "tarn") return; const float t = (float)(now - gaze.lost); const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}, up{0, 1, 0};
    for (const Actor& q : actors) if (q.sheet == SH_MONK && tarnLand(q.x, q.z) < 0) { f.draws.push_back({part(P_HULL), translate({q.x, WATER_Y + .10f + .02f * std::sin(t * 1.1f), q.z}) * rotY(q.yaw) * rotZ(.03f * std::sin(t * .9f)), {1, 1, 1, 0}}); ripple(f, {q.x, 0, q.z}, 2.4f + .2f * std::sin(t), .10f); }
    for (int j = 0; j < IDLE_KOI; j++) { const float s = t / IDLE_EVERY + j * .37f, n = std::floor(s), u = (s - n) * IDLE_EVERY / 1.6f; const int id = (int)n * 7 + j; const V3 o{12 + 26 * hash2(id, 1), 0, -14 - 78 * hash2(id, 2)}; if (tarnLand(o.x, o.z) > -3) continue; const float yaw = 6.28f * hash2(id, 3); const V3 d{std::sin(yaw), 0, std::cos(yaw)}; if (u < 1) koiDraw(f, o - d, o + d, u, .8f, 2.7f); if (u < 4) { ripple(f, o - d * 3.4f, .6f + 1.4f * u, .45f * (1 - u / 4)); if (u > 1) ripple(f, o + d * 3.4f, .6f + 1.6f * (u - 1), .5f * (1 - (u - 1) / 3)); } }
    for (int j = 0; j < CRANES; j++) { const float a = t * .045f + j * .055f + (j & 1) * .02f, R = 46 + 3.2f * j; const V3 p{BOWL_X + 4 + R * std::cos(a), 13 + 1.1f * j + 1.2f * std::sin(t * .3f + j), BOWL_Z + R * .8f * std::sin(a)}; const float yaw = std::atan2(-std::sin(a), .8f * std::cos(a)), fl = .10f + .46f * std::sin(t * 3.1f - j * .8f); const M4 m = translate(p) * rotY(yaw) * scale({1.5f, 1.5f, 1.5f}); f.draws.push_back({part(P_BIRD), m, {1, 1, 1, 0}}); for (int e = -1; e <= 1; e += 2) f.draws.push_back({part(P_WING), m * scale({(float)e, 1, 1}) * rotZ(fl), {1, 1, 1, 0}}); }
    auto veil = [&](V3 c, float sx, float sy, V4 col, float seed) { Fx e; e.c = c; e.u = right * sx; e.v = up * sy; e.kind = FX_SMOKE; e.col = col; e.par = {seed, seed * .7f, 0, 0}; f.fx.push_back(e); };
    for (int j = 0; j < BANKS_OF_MIST; j++) { const float h = hash2(j, 61), x = -40 + std::fmod(150 * h + t * (.25f + .3f * hash2(j, 63)), 150.f), z = -18 - 118 * hash2(j, 62), near = std::hypot(x - f.eye.x, z - f.eye.z), k = clamp((near - 22) / 26, 0, 1) * sm(std::min(x + 40, 110 - x) / 22); if (k <= .02f || tarnLand(x, z) > -2) continue; veil({x, .55f + 1.5f * hash2(j, 64), z}, 13 + 15 * hash2(j, 65), 1.5f + 1.7f * hash2(j, 66), V4{.66f, .60f, .66f, .62f} * (.34f * k), j * 3.7f); }
    for (int j = 0; j < CLOUDS_UP; j++) { const float a = (j + .5f) / CLOUDS_UP, x = MOUNT_X - 150 + std::fmod(300 * a + t * .55f, 300.f), k = sm(std::min(x - MOUNT_X + 150, MOUNT_X + 150 - x) / 50); veil({x, 21 + 12 * hash2(j, 71), MOUNT_Z + 62 + 26 * hash2(j, 72)}, 26 + 22 * hash2(j, 73), 4.2f + 3.4f * hash2(j, 74), V4{1.02f, .86f, .84f, .80f} * (.60f * k), j * 5.1f + 40); } }
}  // namespace sol
