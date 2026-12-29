// rime.cpp — the road to the lake (start of chapter 7), between the wolf and Spirolo: a wood where even the snow has stopped falling.
//
// Two people are announced here, and neither is shown or named. SPIROLO: something goes by, too fast to be seen. First there is a tunnel
// through the hanging snow and a furrow on the ground; the noise comes after it; one second later the trees shake. The third time he goes
// round Clare. DESIRIS: whatever was moving has been taken by the cold as it was. Nobody explains either of them.
// The flakes hang in the air. Those that Clare touches fall: in this wood she is the only thing that moves.
//
// Theme `rime`. Commands: `rush X0 Z0 X1 Z1` (he goes by), `rush round X Z` (round her, then away to X Z), `held NAME LIFT` (somebody of
// this place, taken by the ice as they are), `thaw` (the very end, in the north: the deer, her fawn and the birds cross the lake; they did not
// wait for the spring). Props: icebirds, icestag, twosoldiers' snowball, coldseat.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "../stage/build.h"
#include "../stage/synth.h"
#include "director.h"
#include "regions.h"
#include "sprite_index.h"
#include "waits.h"
using namespace st;
namespace sol {
namespace {
const float CELL = 1.55f, SNOW_R = 15, TOUCH = .62f, FALL_V = .75f, SNOW_TOP = 5.2f; const int IN_CELL = 3;      // the hanging snow
const float FAST = 85, TUNNEL = 1.5f, TUNNEL_BACK = 26, FURROW = .16f;                    // metres a second; how wide a hole he makes in the snow, and how long it stays; the furrow
const float NOISE_LATE = .38f, TREES_LATE = 1.0f, SHAKE_T = 2.2f, SHAKE_NEAR = 4.5f;      // seconds after him
const float ROUND_R = 2.5f, ROUND_TURNS = 2.5f;
const float LAKE_Y = -.9f, VIEW = 210;
float sm(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
Mat cloth(uint32_t c, float e = 0) { return {hex(c), M_CLOTH, e, 0, 0}; }
Mat plain(uint32_t c, float e = 0) { return {hex(c), M_PLAIN, e, 0, 0}; }
Mat ice(float e = .16f) { return {hex(0x9cc8ee), M_PLAIN, e, 0, 0}; }
// The trees that he shakes (they stand where he goes by): x, z, height
const float SHAKEN[][3] = {{-6.4f, -15.4f, 5.2f}, {-8.2f, -18.2f, 6.4f}, {6.2f, -15.2f, 5.6f}, {8.6f, -18.0f, 6.8f}, {10.6f, -14.6f, 5.0f}, {-10.8f, -14.4f, 5.6f}, {-1.6f, -80, 5.0f}, {-2.4f, -90, 6.2f}, {9.2f, -82, 5.8f}, {8.4f, -96, 6.4f}, {-6.6f, -146, 5.4f}, {6.4f, -148, 6.2f}, {-7.6f, -154, 6.4f}, {7.4f, -156, 5.2f}};
int pineMesh(int j) { static int M[sizeof SHAKEN / sizeof *SHAKEN]; static bool ready = false; if (!ready) { ready = true; for (int& m : M) m = -1; } if (M[j] < 0) { Builder b; b.pine({0, 0, 0}, SHAKEN[j][2], j * 7 + 3); M[j] = gfxMesh(b.v, b.i); } return M[j]; }
void leaf(Builder& b, V3 p, V3 q, V3 r, const Mat& m) { b.tri(p, q, r, m); b.tri(p, r, q, m); }
// A pointed piece of ice, from a wide foot.
void spike(Builder& b, V3 a, V3 tip, float r, int k) { const V3 mid = lerp(a, tip, .35f + .2f * hash2(k, 3)); b.tube(a, mid, r, r * .72f, 5, ice(.12f), false); b.tube(mid, tip, r * .72f, .004f, 5, ice(.22f), false); }
void bird(Builder& b, V3 p, float yaw, float pitch, float flap, float k, uint32_t back = 0xc8283a, uint32_t dark = 0x7a1828) {
    const M4 sv = b.xf; b.xf = sv * translate(p) * rotY(yaw) * rotX(-pitch) * scale({k, k, k}); const Mat red = cloth(back, .20f), dk = cloth(dark, .10f), ink = plain(0x14101a);
    b.ball({0, 0, 0}, {.105f, .10f, .20f}, 9, red); b.ball({0, .07f, .17f}, {.085f, .085f, .09f}, 9, red); leaf(b, {-.02f, .13f, .16f}, {.02f, .13f, .16f}, {0, .25f, .06f}, red); b.tube({0, .06f, .24f}, {0, .05f, .33f}, .030f, .004f, 5, plain(0xe89040, .15f), false); for (int q = -1; q <= 1; q += 2) b.ball({q * .062f, .09f, .215f}, {.014f, .016f, .012f}, 5, ink);
    leaf(b, {-.05f, .02f, -.16f}, {.05f, .02f, -.16f}, {.09f, .03f, -.46f}, dk); leaf(b, {-.05f, .02f, -.16f}, {.09f, .03f, -.46f}, {-.09f, .03f, -.46f}, dk);
    for (int q = -1; q <= 1; q += 2) { const float a = flap; const V3 el{q * .24f * std::cos(a), .05f + .24f * std::sin(a), .04f}, tip{q * (.24f * std::cos(a) + .26f * std::cos(a * .5f)), .05f + .24f * std::sin(a) + .26f * std::sin(a * .5f), -.10f}; leaf(b, {q * .07f, .05f, .10f}, el + V3{0, 0, .06f}, {q * .07f, .04f, -.12f}, red); leaf(b, el + V3{0, 0, .06f}, el - V3{0, 0, .17f}, {q * .07f, .04f, -.12f}, dk); leaf(b, el + V3{0, 0, .06f}, tip, el - V3{0, 0, .17f}, dk); }
    b.xf = sv; }
// A deer that was jumping. It looks at +z, its back at y = 0; the fawn is the same one, smaller, without its antlers.
void deer(Builder& b, V3 p, float yaw, float pitch, float k, bool horns) {
    const M4 sv = b.xf; b.xf = sv * translate(p) * rotY(yaw) * rotX(-pitch) * scale({k, k, k}); const Mat fur = cloth(0x9a6844, .05f), pale = cloth(0xe0ccb0, .08f), dk = cloth(0x5a3a2a, .03f), horn = plain(0xe0d0b0, .10f), ink = plain(0x100c12);
    b.ball({0, -.22f, .16f}, {.21f, .25f, .40f}, 12, fur); b.ball({0, -.20f, -.28f}, {.22f, .24f, .34f}, 12, fur); b.ball({0, -.33f, .0f}, {.16f, .16f, .42f}, 10, pale); b.tube({0, -.12f, .42f}, {0, .34f, .74f}, .145f, .085f, 10, fur, false); b.tube({0, -.20f, .46f}, {0, .24f, .76f}, .085f, .05f, 8, pale, false);
    b.ball({0, .42f, .82f}, {.095f, .105f, .14f}, 10, fur); b.tube({0, .40f, .90f}, {0, .34f, 1.08f}, .068f, .044f, 9, fur); b.ball({0, .345f, 1.10f}, {.040f, .034f, .028f}, 7, ink); for (int q = -1; q <= 1; q += 2) { b.ball({q * .085f, .46f, .87f}, {.018f, .026f, .024f}, 6, ink); leaf(b, {q * .06f, .50f, .76f}, {q * .10f, .48f, .72f}, {q * .25f, .60f, .66f}, fur); leaf(b, {q * .06f, .50f, .76f}, {q * .25f, .60f, .66f}, {q * .12f, .56f, .78f}, pale); }
    if (horns) for (int q = -1; q <= 1; q += 2) { V3 o{q * .05f, .52f, .78f}; const V3 P[5] = {{q * .14f, .74f, .66f}, {q * .26f, .92f, .52f}, {q * .30f, 1.10f, .48f}, {q * .25f, 1.27f, .52f}, {q * .20f, 1.40f, .60f}}; for (int j = 0; j < 5; j++) { b.tube(o, P[j], .030f - .004f * j, .026f - .004f * j, 6, horn, false); if (j < 4) b.tube(P[j], P[j] + V3{q * .03f, .16f, .15f - .02f * j}, .018f, .005f, 5, horn, false); o = P[j]; } }
    auto leg = [&](V3 a, V3 c, V3 e, V3 h) { b.tube(a, c, .085f, .050f, 8, fur, false); b.ball(c, {.050f, .050f, .050f}, 7, fur); b.tube(c, e, .046f, .030f, 7, fur, false); b.tube(e, h, .032f, .036f, 6, ink); };
    for (int q = -1; q <= 1; q += 2) { leg({q * .12f, -.32f, .36f}, {q * .12f, -.40f + .05f * q, .74f}, {q * .12f, -.70f + .08f * q, .66f}, {q * .12f, -.76f + .08f * q, .60f}); leg({q * .13f, -.26f, -.48f}, {q * .13f, -.44f, -.80f + .06f * q}, {q * .13f, -.62f, -1.16f + .10f * q}, {q * .13f, -.70f, -1.24f + .10f * q}); }   // the forelegs are folded, the others have just left the ground
    b.ball({0, -.06f, -.62f}, {.05f, .09f, .06f}, 7, pale); b.xf = sv; }
int deerMesh(bool horns) { static int M[2] = {-1, -1}; if (M[horns] < 0) { Builder b; deer(b, {0, 0, 0}, 0, 0, horns ? 1.12f : .62f, horns); M[horns] = gfxMesh(b.v, b.i); } return M[horns]; }
int birdMesh(int wing) { static int M[3] = {-1, -1, -1}; if (M[wing] < 0) { Builder b; bird(b, {0, 0, 0}, 0, 0, wing == 0 ? 1.0f : wing == 1 ? .15f : -.7f, 1.25f); M[wing] = gfxMesh(b.v, b.i); } return M[wing]; }
const float THAW_T = 6.5f, HOP = 2.7f, HOP_H = .75f, BOUND = 5.0f; const int FLOCK = 26; const V3 THAW_FROM{-11, 0, -9.4f}, THAW_WAY{1, 0, .07f};   // seconds; metres of one leap, its height, metres a second
bool fallenYet(const std::vector<Fallen>& l, int id, double& at) { auto i = std::lower_bound(l.begin(), l.end(), id, [](const Fallen& a, int b) { return a.id < b; }); if (i == l.end() || i->id != id) return false; at = i->at; return true; }
V3 onWay(const Rush& r, float u) {   // where he is, u metres after he set out
    if (!r.round) { const V3 d = norm(r.b - r.a); return r.a + d * u; } const float ring = ROUND_TURNS * 2 * PI * ROUND_R; if (u < ring) { const float a = r.from + u / ROUND_R; return r.a + V3{std::sin(a), 0, std::cos(a)} * (ROUND_R + .25f * u / ring); } const float a = r.from + ROUND_TURNS * 2 * PI; const V3 o = r.a + V3{std::sin(a), 0, std::cos(a)} * (ROUND_R + .25f); return o + norm(r.b - o) * (u - ring); }
float wayLong(const Rush& r) { return r.round ? ROUND_TURNS * 2 * PI * ROUND_R + len(r.b - r.a) : len(r.b - r.a); }
float awayFrom(const Rush& r, V3 p) { const float ring = r.round ? std::fabs(std::hypot(p.x - r.a.x, p.z - r.a.z) - ROUND_R) : 1e9f; V3 a = r.a; if (r.round) a = onWay(r, ROUND_TURNS * 2 * PI * ROUND_R); const V3 d = r.b - a; const float L2 = std::max(.01f, d.x * d.x + d.z * d.z), t = clamp(((p.x - a.x) * d.x + (p.z - a.z) * d.z) / L2, 0, 1); return std::min(ring, std::hypot(p.x - a.x - d.x * t, p.z - a.z - d.z * t)); }
}  // namespace

// What one sees from the edge of the wood: the lake, white and flat, and the mountains round it.
void rime(Set& s, Builder& b, int seed) {
    const float edge = s.z0 - 7; b.ground(-VIEW, edge - VIEW, VIEW, edge, 7, [](float, float) { return LAKE_Y; }, {hex(0x8fb4dc), M_ICE, 0, 0, 0});
    auto high = [&](float x, float z) { const float d = std::hypot(x, (z - edge + 40) * 1.05f), r = d + 26 * (vnoise(x * .02f, z * .02f, seed) - .5f); return z > edge - 12 && std::fabs(x) < 60 ? -6.f : -6 + sm((r - 118) / 52) * (16 + 44 * vnoise(x * .018f, z * .018f, seed + 1) + 9 * vnoise(x * .07f, z * .07f, seed + 2)); };
    const size_t v0 = b.v.size(); b.ground(-VIEW, edge - VIEW, VIEW, edge + 4, 5.5f, high, {{1, 1, 1}, M_SNOW, 0, 0, 5 / 255.f}); for (size_t i = v0; i < b.v.size(); i++) { const V3 p = b.v[i].p, c = lerp(hex(0x3c5488), hex(0xe0eaff), sm((p.y - 8 + 9 * (vnoise(p.x * .09f, p.z * .09f, 3) - .5f)) / 16)); b.v[i].c[0] = (uint8_t)(255 * c.x); b.v[i].c[1] = (uint8_t)(255 * c.y); b.v[i].c[2] = (uint8_t)(255 * c.z); }
    for (int j = 0; j < 60; j++) { const float x = -70 + 140 * hash2(j, 31), z = edge - 6 - 70 * hash2(j, 32); if (std::fabs(x) < 9) continue; const float h = .5f + 1.7f * hash2(j, 33); spike(b, {x, LAKE_Y, z}, {x + .5f * h * (hash2(j, 34) - .5f), LAKE_Y + h, z + .3f * h}, .22f * h, j); } }

int swallow(int wing) { static int M[3] = {-1, -1, -1}; if (M[wing] < 0) { Builder b; bird(b, {0, 0, 0}, 0, 0, wing == 0 ? .8f : wing == 1 ? .10f : -.6f, 1.05f, 0x34487e, 0x1a2450); M[wing] = gfxMesh(b.v, b.i); } return M[wing]; }
bool rimeProp(Set& s, Builder& b, const std::string& n, V3 p, float yaw, float k) {
    const M4 sv = b.xf; const V3 r{std::cos(yaw), 0, -std::sin(yaw)}, d{std::sin(yaw), 0, std::cos(yaw)};
    if (n == "icebirds") {   // they were leaving, all together: they rise from one side of the road, over it, to the other side
        const int N = 26; for (int j = 0; j < N; j++) { const float u = (j + .5f) / N, h = hash2(j, 5), g = hash2(j, 6); const V3 c = p + r * ((-5.2f + 10.6f * u) * k + .5f * (h - .5f)) + d * (1.9f * (g - .5f) * (.5f + u)) + V3{0, .30f + 4.9f * std::pow(u, .80f) + .8f * (hash2(j, 7) - .5f) * u, 0}; const float bk = 1.05f + .35f * hash2(j, 8); bird(b, c, yaw + PI / 2 + .5f * (h - .5f), .55f * (1 - u) + .15f, -.5f + 1.5f * hash2(j, 9), bk);
            for (int q = 0; q < 5; q++) { const float a = q * 1.257f + j; spike(b, c + V3{std::cos(a) * .10f, -.02f, std::sin(a) * .10f} * bk, c + V3{std::cos(a) * (.30f + .12f * hash2(j, q)), -.10f - .28f * hash2(j, q + 9), std::sin(a) * .30f} * bk, .050f * bk, j * 9 + q); }
            spike(b, c - V3{0, .06f, 0}, c - V3{.05f, .45f + .55f * hash2(j, 11), 0}, .055f, j); if (c.y < 1.3f) spike(b, {c.x, 0, c.z}, c, .16f, j + 60); }
        for (int j = 0; j < 9; j++) { const V3 o = p + r * ((-5.6f + .32f * j) * k) + d * (1.6f * (hash2(j, 13) - .5f)); spike(b, o, o + r * .35f + V3{0, .35f + .5f * hash2(j, 14), 0}, .10f, j + 20); } s.solids.push_back({p.x - r.x * 5.0f * k, p.z - r.z * 5.0f * k, .8f}); s.lights.push_back({p + V3{0, 2.4f, 0}, V3{.5f, .95f, 1.7f}, 8, 0, false}); return true; }
    if (n == "icestag") {    // the mother has jumped over the trunk. The little one, behind her, was still wondering
        const V3 log = p; b.tube(log - r * 2.5f * k + V3{0, .30f, 0}, log + r * 2.5f * k + V3{0, .36f, 0}, .30f, .24f, 12, {hex(0x5a4034), M_WOOD, 0, 0, 1}); b.ball(log + V3{0, .60f, 0}, {1.9f * k, .09f, .20f}, 9, cloth(0xeef4ff, .10f)); const V3 c = p + d * .30f + V3{0, 1.95f, 0}; deer(b, c, yaw, .30f, 1.12f * k, true);
        spike(b, p - d * .95f, c - d * 1.15f - V3{0, .75f, 0}, .34f, 3); for (int j = 0; j < 7; j++) { const V3 o = p - d * (.9f + .5f * hash2(j, 1)) + r * (1.1f * (hash2(j, 2) - .5f)); spike(b, o, o + d * .5f + V3{0, .5f + .9f * hash2(j, 3), 0}, .13f, j); } for (int j = 0; j < 12; j++) { const float u = j / 11.f; const V3 o = c + d * (-.85f + 1.3f * u) + r * ((j & 1 ? .17f : -.17f)) - V3{0, .36f - .2f * u, 0}; spike(b, o, o - V3{0, .28f + .45f * hash2(j, 7), 0} - d * .12f, .050f, j + 30); }   // the ice took her by the hooves
        const V3 f = p - d * 2.7f + r * .55f; deer(b, f + V3{0, .60f, 0}, yaw + .12f, .02f, .60f * k, false); for (int j = 0; j < 8; j++) { const float a = j * .785f; const V3 o = f + V3{std::cos(a) * .30f, 0, std::sin(a) * .46f}; spike(b, o, f + V3{std::cos(a) * .12f, .30f + .18f * hash2(j, 9), std::sin(a) * .34f}, .10f, j + 50); }
        for (int j = -2; j <= 2; j++) s.solids.push_back({log.x + r.x * j * 1.05f * k, log.z + r.z * j * 1.05f * k, .45f}); s.solids.push_back({f.x, f.z, .5f}); s.lights.push_back({p + V3{0, 1.8f, 0} + d * .4f, V3{.6f, 1.1f, 1.9f}, 6, 0, false}); return true; }
    if (n == "snowball") {   // it has been in the air for years
        b.ball(p + V3{0, 1.62f, 0}, {.115f, .115f, .115f}, 10, cloth(0xf6faff, .35f), .08f, 2); for (int j = 0; j < 5; j++) b.ball(p + V3{0, 1.60f - .02f * j, 0} - d * (.17f + .13f * j) + r * (.05f * (hash2(j, 1) - .5f)), V3{1, 1, 1} * (.030f - .003f * j), 5, cloth(0xf6faff, .35f)); return true; }
    if (n == "coldseat") {   // it looks at the lake. One place on it has no snow
        b.xf = sv * translate(p) * rotY(yaw); const Mat w{hex(0x6a5a5c), M_WOOD, 0, 0, 0}, sn = cloth(0xf0f5ff, .12f); for (int q = -1; q <= 1; q++) b.box({0, .46f, q * .15f}, {1.15f, .035f, .065f}, w); for (int q = 0; q < 2; q++) b.box({0, .72f + .20f * q, -.28f}, {1.15f, .07f, .028f}, w); for (int q = -1; q <= 1; q += 2) { b.box({q * .95f, .22f, 0}, {.05f, .24f, .20f}, w); b.box({q * .95f, .68f, -.27f}, {.05f, .32f, .035f}, w); }
        for (int j = 0; j < 7; j++) { const float x = -1.02f + .235f * j; if (j >= 4 && j <= 5) continue; b.ball({x, .55f, .0f}, {.17f, .10f + .02f * (j & 1), .20f}, 8, sn, .06f, j); b.ball({x, 1.02f, -.28f}, {.15f, .06f, .06f}, 7, sn, .05f, j); } b.ball({.95f, .57f, 0}, {.14f, .11f, .19f}, 8, sn, .06f, 9);
        for (int q = 0; q < 2; q++) b.ball({.02f + .12f * q, .012f, .42f}, {.045f, .012f, .11f}, 7, plain(0x7a92c0)); b.xf = sv; for (int q = -1; q <= 1; q++) s.solids.push_back({p.x + r.x * .75f * q, p.z + r.z * .75f * q, .45f}); return true; }   // two marks in front of it: bare feet
    return false; }

bool Director::rimeCmd(const Cmd& c) {
    if (c.op == "held") { if (Actor* a = actor(c.a[0])) { a->ice = a->iceTo = 1.5f; a->lift = c.a.size() > 1 ? (float)atof(c.a[1].c_str()) : 0; } return true; }
    if (c.op == "thaw") { thawAt = now; synthSfx(SFX_ICE, .8f, -.6f, .8f); return true; }
    if (c.op != "rush") return false; Rush r; r.at = now; if (c.a[0] == "round") { r.round = true; r.a = {w.p.x, 0, w.p.z}; r.b = {(float)atof(c.a[1].c_str()), 0, (float)atof(c.a[2].c_str())}; r.from = std::atan2(-w.p.dx, -w.p.dz) + .9f; } else { r.a = {(float)atof(c.a[0].c_str()), 0, (float)atof(c.a[1].c_str())}; r.b = {(float)atof(c.a[2].c_str()), 0, (float)atof(c.a[3].c_str())}; }
    r.pan = clamp((r.b.x - r.a.x) / 20, -.8f, .8f); rushes_.push_back(r); return true; }

void Director::rimeTick() {
    if (thawAt >= 0) { const float t = (float)(now - thawAt), a = t * BOUND / HOP; if (t > THAW_T + 2) thawAt = -1; else { if (std::floor(a) != std::floor(a - BOUND / HOP / HZ)) synthSfx(SFX_LAND, .5f, clamp(-.8f + .27f * t, -.8f, .8f), 1.5f); if (std::fmod(t, .16f) < 1 / HZ && t < 5) synthSfx(SFX_FLAP, .30f, clamp(-.7f + .3f * t, -.8f, .8f), 2.2f + .3f * hash2((int)(t * 50), 1)); } }
    if (theme != "rime" || place.empty()) { if (!rushes_.empty()) rushes_.clear(); if (!snowDown.empty()) snowDown.clear(); return; }
    const int cx = (int)std::floor(w.p.x / CELL), cz = (int)std::floor(w.p.z / CELL); for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) for (int k = 0; k < IN_CELL; k++) { const int id = ((cx + i + 512) * 1024 + (cz + j + 512)) * IN_CELL + k; const float x = (cx + i + hash2(id, 1)) * CELL, z = (cz + j + hash2(id, 2)) * CELL, y = .25f + SNOW_TOP * hash2(id, 3); if (y > 1.9f || std::hypot(x - w.p.x, z - w.p.z) > TOUCH) continue; double at; if (!fallenYet(snowDown, id, at)) snowDown.insert(std::lower_bound(snowDown.begin(), snowDown.end(), id, [](const Fallen& a, int b) { return a.id < b; }), Fallen{id, now}); }
    for (Rush& r : rushes_) { const float t = (float)(now - r.at), L = wayLong(r), u = t * FAST; if (u < L + 6) for (int j = 0; j < 5; j++) { const V3 p = onWay(r, clamp(u - j * FAST / HZ / 5, 0, L)); if (std::hypot(p.x - w.p.x, p.z - w.p.z) < 18) burst(p + V3{0, .1f, 0}, 3, {.85f, 1.0f, 1.35f, .1f}, 1.5f, j % 3 ? 0 : 1, 1.5f); }
        if (r.said < 1) { r.said = 1; shake = std::max(shake, .22f); } if (r.said < 2 && t > (r.round ? .10f : NOISE_LATE)) { r.said = 2; synthSfx(SFX_WIND, 2.2f, r.pan, 1.7f); synthSfx(SFX_SWING, 1.3f, -r.pan, .55f); synthSfx(SFX_DASH, 1.2f, r.pan, .7f); if (r.round) synthSfx(SFX_WIND, 1.8f, -.6f, 2.3f); } if (r.said < 3 && t > TREES_LATE) { r.said = 3; for (int j = 0; j < 4; j++) synthSfx(SFX_STEP, 2.4f, (j - 1.5f) * .4f, .35f + .1f * j); for (const auto& q : SHAKEN) if (awayFrom(r, {q[0], 0, q[1]}) < SHAKE_NEAR) burst({q[0], q[2] * .55f, q[1]}, 14, {.9f, 1.05f, 1.35f, .1f}, 1.5f, 1, -.3f); } } }

void Director::rimeDraw(Frame& f) const {
    if (thawAt >= 0) { const float T = (float)(now - thawAt); const V3 d = norm(THAW_WAY); const float yaw = std::atan2(d.x, d.z);
        for (int j = 0; j < 2; j++) { const float hop = j ? HOP * .62f : HOP, s = T * BOUND - (j ? 2.6f : 0), a = s / hop, u = a - std::floor(a), y = (j ? .45f : HOP_H) * 4 * u * (1 - u); const V3 p = THAW_FROM + d * s + V3{0, y + (j ? .50f : .84f), j ? .5f : 0.f}; f.draws.push_back({deerMesh(!j), translate(p) * rotY(yaw) * rotX(-.42f + .84f * u), {1.9f, 1.8f, 1.8f, 0}}); Fx e; e.c = {p.x, .02f, p.z}; e.u = {j ? .35f : .6f, 0, 0}; e.v = {0, 0, .22f}; e.kind = FX_BLOB; e.col = {.002f, .003f, .012f, .6f - .4f * y}; f.fx.push_back(e);  }
        for (int j = 0; j < 2; j++) f.lights.push_back({{-10 + BOUND * T + (j ? 4.f : -1.f), 7.4f, -4.2f}, {8.4f, 7.8f, 8.0f}, 12.5f, 0, false});   // above the picture: a lamp in it has a halo
        for (int j = 0; j < FLOCK; j++) { const float h = hash2(j, 5), late = 1.7f * hash2(j, 6), u = (T - late) / 4.4f; if (u < 0 || u > 1.3f) continue; const V3 p{-10 + 25 * u + 1.6f * (h - .5f), 1.0f + 3.2f * u + 1.7f * (hash2(j, 7) - .5f) * (.4f + u) + .12f * std::sin(T * 9 + j), -8.6f + 1.5f * u + 2.4f * (hash2(j, 8) - .5f)}; const int w = (int)std::floor(T * 11 + j * 1.7f) & 3; f.draws.push_back({birdMesh(w == 3 ? 1 : w), translate(p) * rotY(1.35f + .3f * (h - .5f)) * rotX(-.22f), {1, 1, 1, 0}}); } }
    if (theme != "rime" || place.empty()) return; const float t = (float)now; const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}, fw = norm(f.at - f.eye), up = cross(right, fw) * -1.f; auto quad = [&](V3 c, V3 u, V3 v, int kind, V4 col, V4 par = {}) { Fx e; e.c = c; e.u = u; e.v = v; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); };
    for (size_t j = 0; j < sizeof SHAKEN / sizeof *SHAKEN; j++) { const V3 p{SHAKEN[j][0], 0, SHAKEN[j][1]}; if (std::hypot(p.x - w.p.x, p.z - w.p.z) > 45) continue; float a = 0; for (const Rush& r : rushes_) { const float s = (float)(now - r.at) - TREES_LATE; if (s > 0 && s < SHAKE_T && awayFrom(r, p) < SHAKE_NEAR) a += .13f * std::sin(s * 17 + j) * (1 - s / SHAKE_T) * (1 - s / SHAKE_T); } f.draws.push_back({pineMesh((int)j), translate(p) * rotZ(a) * rotX(a * .6f), {1, 1, 1, 0}}); }
    // the snow that hangs
    const V3 mid = V3{w.p.x, 0, w.p.z} + V3{fw.x, 0, fw.z} * 4; const int cx = (int)std::floor(mid.x / CELL), cz = (int)std::floor(mid.z / CELL), R = (int)(SNOW_R / CELL) + 1;
    for (int i = -R; i <= R; i++) for (int j = -R; j <= R; j++) for (int k = 0; k < IN_CELL; k++) { const int id = ((cx + i + 512) * 1024 + (cz + j + 512)) * IN_CELL + k; V3 p{(cx + i + hash2(id, 1)) * CELL, .25f + SNOW_TOP * hash2(id, 3), (cz + j + hash2(id, 2)) * CELL}; const float d = std::hypot(p.x - mid.x, p.z - mid.z); if (d > SNOW_R || (k && d > SNOW_R * .75f)) continue;
        double at; if (k < IN_CELL && p.y < 1.95f && fallenYet(snowDown, id, at)) { p.y -= (float)(now - at) * FALL_V; if (p.y < .03f) continue; p.x += .12f * std::sin(t * 2 + id); }
        float gone = 0; for (const Rush& r : rushes_) { const float s = (float)(now - r.at), away = awayFrom(r, p); if (away < TUNNEL && p.y < 2.9f && s > .05f && s < TUNNEL_BACK) { gone = std::max(gone, clamp((TUNNEL_BACK - s) / 6, 0, 1)); } } if (gone >= 1) continue;
        const float edge = clamp((SNOW_R - d) / 4, 0, 1) * (1 - gone) * (.72f + .28f * std::sin(t * .9f + id * 1.7f)), a = id * 1.3f, s = .020f + .018f * hash2(id, 4); const V4 col = V4{1.15f, 1.35f, 1.75f, .15f} * edge;
        if (id % 5 == 0 && d < 9) for (int q = 0; q < 3; q++) { const float b = a + q * PI / 3; const V3 u = right * std::cos(b) + up * std::sin(b), v = right * -std::sin(b) + up * std::cos(b); quad(p, u * (s * 3.4f), v * (s * .55f), FX_GLOW, col); } else quad(p, right * s, up * s, FX_GLOW, col); }
    // the furrow, and for an instant the wind of it
    for (const Rush& r : rushes_) { const float s = (float)(now - r.at), L = wayLong(r), u = std::min(L, s * FAST); const float step = r.round ? .42f : 1.5f; for (float q = 0; q < u; q += step) { const V3 a = onWay(r, q), c = onWay(r, std::min(u, q + step)), m = (a + c) * .5f, d = (c - a) * .5f; if (std::hypot(m.x - w.p.x, m.z - w.p.z) > 24) continue; const V3 n = norm(V3{-d.z, 0, d.x}); quad(m + V3{0, .03f, 0}, d * 1.08f, n * FURROW, FX_BLOB, {.10f, .16f, .34f, .62f}); const float live = clamp(1 - (s - q / FAST) / .28f, 0, 1); if (live > 0) quad(m + V3{0, .85f, 0}, d * 1.15f, V3{0, .85f, 0}, FX_GLOW, V4{.70f, .95f, 1.35f, 0} * (live * .75f)); } } }
}  // namespace sol
