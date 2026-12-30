// mill.cpp — the mill at the end of the great field (chapter 9; the user: "Je peux pas aller dans le moulin? J'ai vraiment envie de visiter dedans").
//
// Nobody is there, and it is somebody's home. All of it is under flour, and in the flour there are prints: small, round, in one line. Whoever
// lives here has only one leg, and it is a pole: it is the scarecrow, who has just given her an ear of maize. NO TEXT MAY SAY SO. She drops the
// ear between the stones, and the whole mill wakes up: wheels, stones, light, a rain of flour; the hoist that lifts the sacks lifts her as well.
// From the balcony, at the top, one sees at last what somebody has drawn in the field: the round face that laughs, and two small trails that run
// away from it. Nobody fights, nothing is given, one may go by without going in.
//
// Theme `mill`. Props: millworks (the stones, the posts), millflour (the prints), millsacks, millpegs, millpole, millhoist, millstage (the balcony).
// Commands: `grind 0|1`: the wheels stand still, or turn. `gate X Z YAW +VAR : TITLE`: an arch that ends the `explore` and sets VAR (places.cpp).
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "../stage/build.h"
#include "../stage/synth.h"
#include "director.h"
#include "regions.h"
#include "waits.h"
using namespace st;
namespace sol {
int millSails();   // maize.cpp
M4 limb(V3 a, V3 b, float r);   // dungeon.cpp
namespace {
const float STONE_Z = -1.5f, TUB_H = .72f, TUB_R = 1.22f;                                     // where the stones lie
const float GREAT_Y = 2.75f, GREAT_R = 1.55f, NUT_R = .42f, BRAKE_R = 1.38f, BRAKE_Y = 4.72f, BRAKE_Z = -.62f, WALLOW_Y = 3.42f, WALLOW_R = .50f, DRUM_X = -2.35f, DRUM_Y = 3.9f;
const float RUNS = .85f, WAKES = .010f, RUMBLE = .52f;                                        // radians a second; how it gathers speed; seconds between two teeth that one hears
const float STAGE_Y = 30.3f, SAILS_X = -7.6f, SAILS_Y = 2.6f, SAILS_Z = 7.5f; const int SPECKS = 46;
const float FAR_CLEAR = .10f;                                                                // from the balcony one looks at what is far away
Mat wood(uint32_t c) { return {hex(c), M_WOOD, 0, 0, 0}; }
Mat stone(uint32_t c) { return {hex(c), M_STONE, 0, 0, 0}; }
Mat cloth(uint32_t c, float e = .02f) { return {hex(c), M_CLOTH, e, 0, 0}; }
Mat plain(uint32_t c, float e = 0) { return {hex(c), M_PLAIN, e, 0, 0}; }
Mat glow(uint32_t c, float e) { return {hex(c), M_GLOW, e, 0, 0}; }
// A wheel of wood that lies flat: a rim, four arms, and pegs for teeth (`up`: they stand on it, like those of a wheel that turns another one at its side).
int gear(int which) {
    static int M[5] = {-1, -1, -1, -1, -1}; if (M[which] >= 0) return M[which]; Builder b; const Mat rim = wood(0x8a5c3a), arm = wood(0x6e4630), peg = wood(0xc49a6a), iron = plain(0x3a3c48);
    auto flat = [&](float R, int teeth, bool up) { const int N = 28; for (int j = 0; j < N; j++) { const float a = j * 2 * PI / N; b.box({std::sin(a) * (R - .11f), 0, std::cos(a) * (R - .11f)}, {R * PI / N + .01f, .085f, .11f}, j & 1 ? rim : arm, a); } for (int j = 0; j < 2; j++) b.box({0, .02f, 0}, {j ? .085f : R - .15f, .06f, j ? R - .15f : .085f}, arm);
        for (int j = 0; j < teeth; j++) { const float a = j * 2 * PI / teeth; const V3 c{std::sin(a), 0, std::cos(a)}; if (up) b.box(c * (R - .11f) + V3{0, .15f, 0}, {.036f, .08f, .036f}, peg, a); else b.box(c * (R + .055f), {.036f, .045f, .07f}, peg, a); } };
    if (which == 0) flat(GREAT_R, 34, false); if (which == 1) flat(BRAKE_R, 30, true);
    if (which == 2) { for (int q = 0; q < 2; q++) b.tube({0, -.20f + q * .36f, 0}, {0, -.16f + q * .36f, 0}, NUT_R, NUT_R, 20, rim); for (int j = 0; j < 10; j++) { const float a = j * PI / 5; b.tube({std::sin(a) * (NUT_R - .07f), -.18f, std::cos(a) * (NUT_R - .07f)}, {std::sin(a) * (NUT_R - .07f), .18f, std::cos(a) * (NUT_R - .07f)}, .034f, .034f, 6, peg, false); } }   // a lantern: two plates and staves
    if (which == 3) { b.tube({0, 0, 0}, {0, .20f, 0}, 1.02f, 1.02f, 30, stone(0xb8b2b6)); b.tube({0, .20f, 0}, {0, .205f, 0}, .19f, .19f, 16, plain(0x2a2628)); for (int q = 0; q < 2; q++) b.box({0, .215f, 0}, {q ? .045f : .30f, .02f, q ? .30f : .045f}, iron); for (int j = 0; j < 8; j++) { const float a = j * PI / 4; b.box({std::sin(a) * .66f, .203f, std::cos(a) * .66f}, {.020f, .010f, .27f}, stone(0x8a848a), a + .35f); } b.tube({0, .04f, 0}, {0, .09f, 0}, 1.035f, 1.035f, 30, iron, false); }   // the stone that turns, dressed with furrows
    if (which == 4) { b.tube({-.50f, 0, 0}, {.50f, 0, 0}, .24f, .24f, 16, wood(0x7a5236)); for (int q = -1; q <= 1; q += 2) b.tube({q * .50f, 0, 0}, {q * .56f, 0, 0}, .40f, .40f, 18, rim); for (int j = 0; j < 7; j++) b.tube({-.40f + j * .13f, 0, 0}, {-.33f + j * .13f, 0, 0}, .275f, .275f, 14, plain(0x8a8c98)); b.box({.57f, .2f, 0}, {.02f, .05f, .05f}, peg); }   // the drum of the hoist
    return M[which] = gfxMesh(b.v, b.i); }
void sack(Builder& b, V3 p, float s, float a, uint32_t c, int id) { const Mat m = cloth(c, .05f); b.ball(p + V3{0, .34f * s, 0}, {.30f * s, .37f * s, .25f * s}, 12, m, .10f, id); b.tube(p + V3{0, .62f * s, 0}, p + V3{.02f, .72f * s, 0}, .10f * s, .055f * s, 8, plain(0x6a3a34)); b.ball(p + V3{.02f, .78f * s, 0}, {.12f * s, .09f * s, .11f * s}, 8, m, .16f, id + 1); b.box(p + V3{std::sin(a) * .235f * s, .36f * s, std::cos(a) * .235f * s}, {.09f * s, .012f, .010f}, plain(0x34508c), a); }
}  // namespace

bool millProp(Set& s, Builder& b, const std::string& n, V3 p, float yaw, float k) {
    if (n.compare(0, 4, "mill") != 0 || n == "mill") return false; auto solid = [&](V3 q, float r) { s.solids.push_back({q.x, q.z, r}); }; const M4 sv = b.xf; auto at = [&] { b.xf = b.xf * translate(p) * rotY(yaw); };
    if (n == "millworks") {   // what does not turn: the tub, the hopper, the posts, the beams over them
        const V3 c{0, 0, STONE_Z}; b.tube(c, c + V3{0, TUB_H - .12f, 0}, TUB_R + .10f, TUB_R + .05f, 26, wood(0x5e4030)); for (int j = 0; j < 26; j++) { const float a = j * 2 * PI / 26; b.box(c + V3{std::sin(a) * TUB_R, TUB_H * .55f, std::cos(a) * TUB_R}, {.135f, TUB_H * .55f, .045f}, wood(j & 1 ? 0x8a6244 : 0x7a5438), a); } for (float y : {.18f, .62f}) b.tube(c + V3{0, y, 0}, c + V3{0, y + .05f, 0}, TUB_R + .065f, TUB_R + .065f, 28, plain(0x3a3c48), false);
        solid(c, TUB_R + .12f); b.tube(c + V3{0, TUB_H - .16f, 0}, c + V3{0, TUB_H - .02f, 0}, 1.04f, 1.04f, 28, stone(0x9a949a));
        const V3 h = c + V3{.62f, 1.72f, .10f}; for (int j = 0; j < 4; j++) { const float a = j * PI / 2, a1 = a + PI / 2; auto R = [&](float an, float r, float y) { return h + V3{std::sin(an + PI / 4) * r, y, std::cos(an + PI / 4) * r}; }; b.quad(R(a, .13f, -.38f), R(a1, .13f, -.38f), R(a1, .52f, .16f), R(a, .52f, .16f), wood(j & 1 ? 0xa07850 : 0x8e6844)); b.quad(R(a, .52f, .16f), R(a1, .52f, .16f), R(a1, .13f, -.38f), R(a, .13f, -.38f), wood(0x6e4c32)); }   // the hopper: open at the top
        b.box(h + V3{-.18f, -.44f, 0}, {.26f, .03f, .10f}, wood(0x9a7048), 0, 0, .22f); for (int q = -1; q <= 1; q += 2) for (int r = -1; r <= 1; r += 2) b.tube(c + V3{.62f + q * .40f, TUB_H - .05f, .10f + r * .40f}, h + V3{q * .36f, -.02f, r * .36f}, .032f, .032f, 6, wood(0x5a3e2c));
        for (int q = -1; q <= 1; q += 2) { const V3 o{q * 2.05f, 0, STONE_Z - 1.25f}; b.box(o + V3{0, 2.7f, 0}, {.13f, 2.7f, .13f}, wood(0x5a3e2e)); solid(o, .24f); b.box(o + V3{-q * .42f, 2.15f, 0}, {.07f, .55f, .07f}, wood(0x6a4a36), 0, 0, q * .75f); } b.box({0, 2.20f, STONE_Z - 1.25f}, {2.5f, .12f, .12f}, wood(0x5e4232)); b.box({0, BRAKE_Y + 1.62f, STONE_Z - .1f}, {3.8f, .14f, .16f}, wood(0x4c3428)); b.box({0, 3.92f, STONE_Z - 1.25f}, {3.6f, .12f, .12f}, wood(0x54392a));
        { const V3 o{-.95f, .10f, STONE_Z + 1.55f}; b.tube(c + V3{-.70f, TUB_H - .22f, 1.0f}, o + V3{0, .44f, 0}, .10f, .08f, 8, wood(0xa07850), false); sack(b, o - V3{0, .10f, 0}, .82f, .2f, 0xd8d2cc, 5); solid(o, .30f); }   // where the flour comes out, a sack that is not full
        s.lights.push_back({c + V3{.9f, 2.3f, 1.9f}, V3{1.25f, .82f, .46f}, 6.5f, .10f, false}); { const V3 l = c + V3{1.65f, 2.55f, 1.0f}; b.tube(l + V3{0, .14f, 0}, l + V3{0, 1.35f, 0}, .008f, .008f, 4, plain(0x2a2a30)); b.box(l, {.085f, .11f, .085f}, glow(0xffc070, 2.2f)); b.box(l + V3{0, .13f, 0}, {.11f, .02f, .11f}, plain(0x2a2a30)); }
        return true; }
    if (n == "millflour") {   // a dusting everywhere, thicker near the stones, and the prints of somebody who has one round foot
        const Mat f{{.93f, .90f, .88f}, M_PLAIN, .03f, 0, 0}; for (int j = 0; j < 70; j++) { const float a = hash2(j, 1) * 6.2832f, r = 1.35f + 3.1f * std::pow(hash2(j, 2), 1.4f), q = .05f + .16f * hash2(j, 3) * (1.6f - r / 4.6f); const V3 c{std::sin(a) * r, .006f + .0002f * j, STONE_Z + .4f + std::cos(a) * r}; if (std::hypot(c.x, c.z) > 4.6f) continue; b.tube(c, c + V3{0, .004f, 0}, q * 1.8f, q * 1.7f, 9, f); }
        const V3 way[] = {{0, 0, 4.3f}, {.5f, 0, 2.6f}, {1.7f, 0, .9f}, {2.0f, 0, -.6f}, {3.1f, 0, .4f}, {3.4f, 0, 1.9f}}; float left = .2f; for (int j = 0; j + 1 < 6; j++) { const V3 d = way[j + 1] - way[j]; const float L = len(d); for (; left < L; left += .46f) { const V3 c = way[j] + d * (left / L) + V3{.05f * std::sin(left * 9), .022f, 0}; b.tube(c, c + V3{0, .004f, 0}, .125f, .125f, 14, f); b.tube(c + V3{0, .004f, 0}, c + V3{0, .008f, 0}, .068f, .068f, 12, plain(0x2e2220)); } left -= L; }
        return true; }
    if (n == "millsacks") { at(); static const float Q[7][4] = {{-.62f, 0, 0, 1.05f}, {0, 0, .06f, 1.12f}, {.64f, 0, -.02f, 1.0f}, {-.30f, .60f, .02f, 1.0f}, {.34f, .62f, .02f, .96f}, {.10f, 0, .62f, .9f}, {-.52f, 0, .60f, .8f}}; for (int j = 0; j < 7; j++) sack(b, {Q[j][0] * k, Q[j][1] * k, Q[j][2] * k}, Q[j][3] * k, .3f * (j - 3), j % 3 == 1 ? 0xb8a088 : j % 3 ? 0xd4ccc4 : 0xa8927c, j * 7); b.xf = sv; const V3 r{std::cos(yaw), 0, -std::sin(yaw)}; for (int j = -1; j <= 1; j++) solid(p + r * (j * .6f * k), .48f * k); return true; }
    if (n == "millears") { for (int j = 0; j < 34; j++) { const float a = j * 2.4f, r = .62f * std::sqrt((j + .5f) / 34), y = .06f + .34f * (1 - r / .62f); const V3 c = p + V3{std::sin(a) * r, y, std::cos(a) * r}, d{std::sin(a * 1.7f) * .16f, .05f * std::sin(j * 1.f), std::cos(a * 1.7f) * .16f}; b.tube(c - d, c, .030f, .050f, 7, cloth(0xd8b45a, .06f)); b.tube(c, c + d, .050f, .018f, 7, cloth(j % 3 ? 0xd8b45a : 0xc05a48, .06f)); if (j % 2) b.tri(c - d + V3{0, .02f, 0}, c - d * 1.9f + V3{.05f, .06f, 0}, c - d + V3{.03f, -.02f, .03f}, cloth(0x7aa06a)); } solid(p, .62f); return true; }   // maize, in a heap
    if (n == "millpegs") {   // on the wall: sickles, from the largest to the smallest; one is missing
        at(); b.box({0, 1.86f, 0}, {1.15f, .07f, .04f}, wood(0x6a4a34)); const Mat steel = plain(0xb8c4d8, .10f); for (int j = 0; j < 5; j++) { const float x = -.92f + j * .46f, R = .19f - .022f * j; b.tube({x, 1.86f, .03f}, {x, 1.88f, .14f}, .016f, .016f, 6, wood(0xa07850)); if (j == 1) continue; b.tube({x, 1.86f, .11f}, {x, 1.62f, .11f}, .022f, .026f, 7, wood(0x8a3a34)); V3 o{x, 1.62f, .11f}; for (int q = 1; q <= 9; q++) { const float a = q * .36f; const V3 e{x + R * std::sin(a) * 1.05f - .02f * q * .3f, 1.62f - R + R * std::cos(a), .11f}; b.tube(o, e, .017f - .0012f * q, .016f - .0014f * q, 5, steel); o = e; } } b.xf = sv; return true; }
    if (n == "millpole") {   // his place: a pole planted in a barrel of straw, and a hat for Sundays
        const Mat w = wood(0x7a5a44); b.tube(p, p + V3{0, .46f, 0}, .30f, .33f, 16, wood(0x6a4836)); b.tube(p + V3{0, .10f, 0}, p + V3{0, .14f, 0}, .325f, .325f, 16, plain(0x3a3c48), false); for (int j = 0; j < 26; j++) { const float a = j * 2.4f, r = .27f * std::sqrt((j + .5f) / 26); b.tube(p + V3{std::sin(a) * r, .40f, std::cos(a) * r}, p + V3{std::sin(a) * r * 1.5f, .60f + .10f * hash2(j, 3), std::cos(a) * r * 1.5f}, .010f, .008f, 4, cloth(0xc8a868, .05f)); } b.tube(p, p + V3{.02f, 1.86f, 0}, .042f, .036f, 7, w); b.tube(p + V3{-.62f, 1.38f, 0}, p + V3{.62f, 1.42f, 0}, .032f, .032f, 6, w);
        const V3 h = p + V3{.02f, 1.86f, 0}; b.tube(h, h + V3{0, .02f, 0}, .30f, .29f, 22, cloth(0xb89058, .06f)); b.tube(h + V3{0, .02f, 0}, h + V3{0, .20f, 0}, .165f, .135f, 18, cloth(0xb89058, .06f)); b.tube(h + V3{0, .025f, 0}, h + V3{0, .065f, 0}, .171f, .166f, 18, cloth(0x34508c, .10f), false); b.tri(p + V3{-.52f, 1.40f, .03f}, p + V3{-.20f, 1.41f, .03f}, p + V3{-.38f, .92f, .05f}, cloth(0x9a3c48, .05f)); solid(p, .40f); return true; }   // a scarf that he has hung there
    if (n == "millhoist") {   // a board on two ropes, under a hole in the floor above
        b.box(p + V3{0, .07f, 0}, {.72f, .05f, .72f}, wood(0x8a6244)); for (int j = -2; j <= 2; j++) b.box(p + V3{j * .28f, .125f, 0}, {.12f, .012f, .70f}, wood(j & 1 ? 0x9a7048 : 0x7a5438)); for (int q = -1; q <= 1; q += 2) for (int r = -1; r <= 1; r += 2) b.tube(p + V3{q * .66f, .12f, r * .66f}, p + V3{0, 2.35f, 0}, .016f, .016f, 5, cloth(0xb0a08c)); b.ball(p + V3{0, 2.38f, 0}, {.07f, .07f, .07f}, 8, plain(0x3a3c48)); return true; }
    if (n == "millstage") {   // the balcony that goes round the top of a mill
        p.y = STAGE_Y; for (int j = -9; j <= 9; j++) b.box(p + V3{j * .34f, -.06f, -.3f}, {.16f, .05f, 1.5f}, wood(j & 1 ? 0x8a6a54 : 0x7a5c48)); const float F = 1.15f; for (int j = -4; j <= 4; j++) { b.box(p + V3{j * .78f, .48f, F}, {.045f, .50f, .045f}, wood(0x6a4c3a)); if (j < 4) b.tube(p + V3{j * .78f, .10f, F}, p + V3{(j + 1) * .78f, .86f, F}, .022f, .022f, 5, wood(0x7a5c48)); } for (float y : {.52f, 1.0f}) b.box(p + V3{0, y, F}, {3.3f, .035f, .055f}, wood(0x8a6a54)); return true; }
    return false; }

bool Director::millCmd(const Cmd& c) { if (c.op != "grind") return false; grind.on = !c.a.empty() && c.a[0] == "1"; if (!grind.on) grind.v = 0; return true; }
void Director::millTick() {
    if (theme != "mill" || place.empty() || mode != M_PLAY) return; grind.v += ((grind.on ? 1.f : 0.f) - grind.v) * WAKES; grind.turn += grind.v * RUNS / HZ; if (grind.v < .03f) return;
    const float beat = grind.turn / (RUNS * RUMBLE), pan = clamp(-w.p.x / 9, -.6f, .6f); if ((int)beat != grind.heard) { grind.heard = (int)beat; synthSfx(SFX_JOINT, 1.3f * grind.v, pan, .52f + .05f * (grind.heard % 3)); if (grind.heard % 4 == 0) synthSfx(SFX_LAND, .16f * grind.v, pan, .42f); if (grind.heard % 7 == 0) synthSfx(SFX_CLANG, .035f * grind.v, pan, .7f); } }
void Director::millDraw(Frame& f) const {
    auto put = [&](int m, const M4& at) { f.draws.push_back({m, at, {1, 1, 1, 0}}); }; const float t = (float)now;
    for (const Prop& q : props) if (q.kind == "millstage") { put(millSails(), translate({q.x + SAILS_X, STAGE_Y + SAILS_Y, q.z + SAILS_Z}) * rotZ(t * .30f)); f.post.dof = FAR_CLEAR; }
    if (theme != "mill" || place.empty()) return; const float a = grind.turn, m = grind.v; const V3 c{0, 0, STONE_Z}; const V4 TW{.62f, .48f, .36f, 0};
    auto bar = [&](V3 p, V3 q, float r, V4 col) { f.draws.push_back({thingMesh(TM_LIMB), limb(p, q, r), col}); };
    put(gear(3), translate(c + V3{0, TUB_H + .012f * std::fabs(std::sin(a * 3)) * m, 0}) * rotY(a * 2.2f)); bar(c + V3{0, TUB_H + .15f, 0}, c + V3{0, 6.2f, 0}, .085f, TW);
    put(gear(0), translate(c + V3{0, GREAT_Y, 0}) * rotY(a)); put(gear(2), translate(c + V3{0, WALLOW_Y, 0}) * rotY(a) * scale({WALLOW_R / NUT_R, 1, WALLOW_R / NUT_R})); put(gear(1), translate({0, BRAKE_Y, BRAKE_Z}) * rotX(-PI / 2) * rotY(a * WALLOW_R / BRAKE_R)); bar({0, BRAKE_Y, -4.2f}, {0, BRAKE_Y, 1.2f}, .12f, TW);
    const V3 nut = c + V3{-(GREAT_R + NUT_R + .02f), GREAT_Y, 0}; put(gear(2), translate(nut) * rotY(-a * GREAT_R / NUT_R)); bar(nut - V3{0, .5f, 0}, nut + V3{0, 1.2f, 0}, .05f, TW); put(gear(4), translate({DRUM_X - .55f, DRUM_Y, -.9f}) * rotX(a * 1.6f));
    for (const Prop& q : props) if (q.kind == "millhoist") bar({q.x, 2.4f, q.z}, {q.x, 6.2f, q.z}, .018f, {.75f, .70f, .62f, 0});
    // the light of the window: the sails go by outside, and cut it
    const float sail = .5f + .5f * std::cos(a * 4 * .5f), lit = 1 - .72f * m * std::pow(sail, 3.f); f.lights.push_back({{2.2f, 2.3f, -2.6f}, V3{.95f, .80f, .74f} * (1.5f * lit), 6.8f, 0, false});
    const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}; for (int j = 0; j < SPECKS; j++) { const float u = hash2(j, 5) + t * (.018f + .03f * hash2(j, 6)) * (1 + 2 * m), fall = u - std::floor(u), x = 4.2f * (hash2(j, 7) * 2 - 1) + .3f * std::sin(t * .4f + j), z = -3.6f + 5.8f * hash2(j, 8), s = .010f + .012f * hash2(j, 9); Fx e; e.c = {x, 4.4f * (1 - fall), z}; e.u = right * s; e.v = {0, s, 0}; e.kind = FX_GLOW; e.col = V4{1.0f, .92f, .82f, 0} * ((.25f + .55f * m) * std::sin(PI * fall)); f.fx.push_back(e); }   // flour, in the air
    if (m > .4f) for (int j = 0; j < 14; j++) { const float u = std::fmod(t * 1.7f + j / 14.f, 1.f), an = j * 2.4f + a; Fx e; e.c = c + V3{std::sin(an) * (1.08f + .30f * u), TUB_H + .10f - .5f * u * u, std::cos(an) * (1.08f + .30f * u)}; const float s = .05f + .10f * u; e.u = right * s; e.v = {0, s, 0}; e.kind = FX_SMOKE; e.col = {.90f, .87f, .84f, .30f * (1 - u) * m}; f.fx.push_back(e); } }
}  // namespace sol
