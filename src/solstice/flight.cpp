// flight.cpp — ON THE BACK OF THE WHALE (end of chapter 4; the user: "on peut avoir une petite scène où on voyage au-dessus de la baleine ?").
// The cats had promised to drop her at the gates of the city: so she is carried there, over every country she has walked through since the eve.
// The world stands still and she really moves (theme `aloft`, one long strip of land). No danger, nothing to win: the keys one walks with lean the whale.
//   flight SPEED             they leave, towards the north, from where Clare stands (metres a second)
//   flyto Z                  wait until they are there
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "../stage/build.h"
#include "../stage/synth.h"
#include "director.h"
#include "regions.h"
#include "sprite_index.h"
#include "waits.h"
#include "whale.h"
using namespace st;
namespace sol {
namespace {
const float DT = 1.f / HZ, BIG = 17, HIGH = 31, SINKS = 6, WIDE = 11;       // her size; how high they fly; how far the keys take her, down or up, and to the sides
const float LEAN_V = 6.0f, LEAN_EASE = .022f, BANKS = .30f, TURNS = .16f;    // metres a second sideways; how slowly she answers; how much she rolls and turns
const float STANDS_AT = .31f, CAT_AT = .36f, CAT_SIDE = .24f;                // where on her back: from the nose (0) to the tail (1); a little to one side
const float CALF = 5.4f, CALF_FROM = -205, CALF_TO = -400, CALF_SIDE = 15;   // a little one comes up out of the clouds, swims beside them for a while, and goes
const float LAND = 165, LONG = 720, FINE = 4.6f;
const V3 FIRE{-62, 0, -292}; const float CONE = 40, CONE_R = 50, MOUTH = 7;  // the mountain that burns
const float GATES = -700;                                                    // the city of the King
float sm(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
float in(float z, float from, float to, float soft = 14) { return sm((from - z) / soft + .5f) * sm((z - to) / soft + .5f); }   // from > to: how much one is between them
Mat cloth(uint32_t c, float e = 0) { return {hex(c), M_CLOTH, e, 0, 0}; }
Mat plain(uint32_t c, float e = 0) { return {hex(c), M_PLAIN, e, 0, 0}; }
Mat glow(uint32_t c, float e) { return {hex(c), M_GLOW, e, 0, 0}; }
float land(float x, float z) {
    const float n = vnoise(x * .030f, z * .030f, 7), m = vnoise(x * .11f, z * .11f, 8), ridge = 1 - std::fabs(2 * vnoise(x * .034f + 9, z * .034f, 5) - 1); float h = -1 + 1.6f * m + 2.5f * n;
    h += in(z, -30, -142, 30) * (19 * std::pow(ridge, 2.2f) + 3 * m); h += in(z, -430, -520, 40) * 4 * n; h -= in(z, -322, -424, 30) * (h + .2f) * .92f;      // the striped mountain; the valley; the plain is flat
    const float r = std::hypot(x - FIRE.x, z - FIRE.z); if (r < CONE_R) { const float c = (CONE + 3) * std::pow(1 - r / CONE_R, 1.35f) - 2; h = std::max(h, r < MOUTH ? std::min(c, CONE * .62f) : c + 2.2f * (m - .5f)); }
    h -= 16 * sm((-545 - z) / 50) * (1 - sm((GATES + 42 - z) / 26)); return h; }
}  // namespace

void aloft(Set& s, Builder& b) {
    size_t v0 = b.v.size(); b.ground(-LAND, -LONG, LAND, 46, FINE, land, {{1, 1, 1}, M_SNOW, 0, 0, 5 / 255.f});
    for (size_t i = v0; i < b.v.size(); i++) { const V3 p = b.v[i].p; const float n = .80f + .34f * vnoise(p.x * .09f, p.z * .09f, 3); V3 c = hex(0xc8d0ee) * n;      // snow, where nothing else is said
        c = lerp(c, cragLayer(p, 2.1f), in(p.z, -30, -142, 18) * sm((p.y - .5f) / 4)); c = lerp(c, hex(0x3a3040) * n, in(p.z, -234, -326, 26)); c = lerp(c, lerp(hex(0xb4a070), hex(0xb07c84), vnoise(p.x * .02f, p.z * .02f, 6)) * n, in(p.z, -326, -428, 26));
        c = lerp(c, lerp(hex(0x3c7460), hex(0x3a5c84), vnoise(p.x * .04f, p.z * .04f, 2)) * n, in(p.z, -424, -540, 26)); const float r = std::hypot(p.x - FIRE.x, p.z - FIRE.z); if (r < CONE_R * .62f && p.y > 7) c = lerp(c, hex(0x9a3420), sm(1 - (r - MOUTH) / 15) * (.35f + .65f * vnoise(p.x * .3f, p.z * .1f, 9)));
        for (int k = 0; k < 3; k++) b.v[i].c[k] = (uint8_t)(255 * clamp(k == 0 ? c.x : k == 1 ? c.y : c.z, 0, 1)); }
    b.tube({FIRE.x, CONE * .55f, FIRE.z}, {FIRE.x, CONE * .66f, FIRE.z}, MOUTH * .9f, MOUTH * .95f, 18, glow(0xff5a1c, 2.6f)); for (int j = 0; j < 11; j++) { const float u = j / 10.f, r = 2.4f + 6.5f * u; b.ball(FIRE + V3{9 * u * u + 2 * std::sin(j * 1.7f), CONE * .8f + 30 * u, -6 * u}, {r, r * .8f, r}, 11, cloth(u < .25f ? 0x8a4a40 : 0x5c5064, .04f), .10f, j); }      // its smoke is wool
    auto at = [&](float x, float z, float up = 0) { return V3{x, land(x, z) + up, z}; };
    for (int j = 0; j < 420; j++) { const float z = 30 - 590 * hash2(j, 1), x = (hash2(j, 2) - .5f) * 2 * (LAND - 12), q = hash2(j, 3), h = 3 + 3.5f * hash2(j, 4); const V3 p = at(x, z, -.3f); if (p.y < -6) continue; if (in(z, -326, -428, 4) > .5f && q > .16f) continue;
        if (in(z, -424, -540, 4) > .5f) {   // the valley where everything grows too tall: seen from here, a box of wool
            static const uint32_t C[6] = {0xb85a8c, 0x6a5ab8, 0xd88a70, 0x4a9aa0, 0xe0c8dc, 0x8a4aa0}; const float r = 1.5f + 2.3f * hash2(j, 5); b.tube(p, p + V3{.5f, h + 2, 0}, .22f, .14f, 5, cloth(0x4a7a60), false); b.ball(p + V3{.5f, h + 2, 0}, {r, r * .72f, r}, 9, cloth(C[j % 6], .08f), .08f, j); continue; }
        if (in(z, -234, -326, 4) > .5f) { b.tube(p, p + V3{.4f, h, .2f}, .22f, .03f, 5, plain(0x17121a), false); if (q > .6f) b.ball(p + V3{0, .4f, 0}, {.5f, .25f, .5f}, 6, glow(0xe0481a, 1.3f)); continue; }
        if (in(z, -30, -142, 4) > .5f) { if (q > .5f) b.ball(p + V3{0, .4f, 0}, V3{1, .8f, 1} * (.6f + q), 7, cloth(j & 1 ? 0xb04a34 : 0x3f6a6c), .2f, j); continue; }
        if (q < .7f) b.pine(p, h * 1.2f, j); else b.birch(p, h * 1.2f, j); }
    for (int j = 0; j < 17; j++) { const float a = j * 2.4f, r = 7 + 5.2f * std::sqrt((float)j); const float x = 17 + std::cos(a) * r, z = -190 + std::sin(a) * r * .8f; b.house(at(x, z, -.3f), a, {2.4f, 2.5f, 2.0f}, hex(0xb0a0a8), hex(j % 3 ? 0x54607c : 0x7a3a44), j); b.ball(at(x + 2.6f, z + 2.2f, 2.3f), {.34f, .42f, .34f}, 7, glow(0xffb050, 2.6f)); }      // thirty lamps
    { V3 o{}; for (int j = 0; j <= 66; j++) { const float z = 40 - j * 9.f, x = 13 * std::sin(z * .021f) - 4 + 9 * std::sin(z * .05f); V3 e = at(x, z, .30f); if (j && e.y > -8 && o.y > -8) b.tube(o, e, .75f, .75f, 5, cloth(0xe8dccc, .05f), false); o = e; } }   // the road: one single thread, all the way
    for (int j = 0; j < 74; j++) {   // clouds, never in front of them
        const float side = hash2(j, 31) < .5f ? -1.f : 1.f, z = 20 - 670 * hash2(j, 32), x = side * (27 + 95 * hash2(j, 33)), y = z < -540 ? 2 + 12 * hash2(j, 34) : 15 + 27 * hash2(j, 34), k = 3 + 5 * hash2(j, 35); for (int q = 0; q < 5; q++) b.ball({x + (hash2(j, q + 40) - .5f) * k * 3, y + (hash2(j, q + 50) - .5f) * k * .5f, z + (hash2(j, q + 60) - .5f) * k * 2}, V3{1, .48f, .9f} * (k * (.6f + .5f * hash2(j, q + 70))), 9, cloth(q & 1 ? 0xf0c4c4 : 0xe4d4ec, .10f), .06f, j * 7 + q); }
    for (int j = 0; j < 46; j++) { const float x = (hash2(j, 81) - .5f) * 280, z = -560 - 110 * hash2(j, 82), k = 8 + 8 * hash2(j, 83); b.ball({x, -9 + 3 * hash2(j, 84), z}, {k, k * .34f, k * .8f}, 11, cloth(j & 1 ? 0xe8b4b8 : 0xc8b0d8, .08f), .05f, j); }                // a sea of them, before the city
    const Mat st{hex(0x6a6490), M_STONE, 0, 0, 0}, lit = glow(0xffc070, 2.2f), red = cloth(0x8a2440); const V3 g{0, -2, GATES};                                                // its walls, its gates, and the castle above
    for (int j = -7; j <= 7; j++) { if (j) b.box(g + V3{j * 11.f, 7, -std::fabs((float)j) * 1.3f}, {5.7f, 11, 1.6f}, st, j * -.05f); b.tube(g + V3{j * 11.f + 5.5f, -4, -std::fabs(j + .5f) * 1.3f}, g + V3{j * 11.f + 5.5f, 22, -std::fabs(j + .5f) * 1.3f}, 2.5f, 2.3f, 9, st); b.tube(g + V3{j * 11.f + 5.5f, 22, -std::fabs(j + .5f) * 1.3f}, g + V3{j * 11.f + 5.5f, 29, -std::fabs(j + .5f) * 1.3f}, 3.1f, .05f, 9, red); b.box(g + V3{j * 11.f + 5.5f, 15, 2.5f - std::fabs(j + .5f) * 1.3f}, {.4f, .9f, .2f}, lit); }
    b.box(g + V3{0, 15, 0}, {5.7f, 3.2f, 1.8f}, st); for (int j = 0; j < 46; j++) { const float x = (hash2(j, 91) - .5f) * 130, z = GATES - 9 - 34 * hash2(j, 92), h = 9 + 9 * hash2(j, 93); b.box({x, h * .5f, z}, {2.7f, h * .5f + 2, 2.7f}, cloth(j & 1 ? 0x7c7090 : 0x94808c)); b.tube({x, h + 2, z}, {x, h + 6.5f, z}, 3.9f, .05f, 4, cloth(j % 3 ? 0x54486c : 0x8a3a4c)); if (j % 2) b.box({x, h * .8f, z + 2.8f}, {.4f, .6f, .1f}, lit); }
    for (int j = 0; j < 7; j++) { const float x = (j - 3) * 6.2f, h = 40 + 17 * (j == 3) + 7 * hash2(j, 95); b.tube({x, 0, GATES - 54}, {x, h, GATES - 54}, 3.0f, 2.5f, 10, st); b.tube({x, h, GATES - 54}, {x, h + 11, GATES - 54}, 3.6f, .05f, 10, red); b.box({x, h * .82f, GATES - 51.2f}, {.5f, 1.1f, .2f}, lit); } (void)s; }

bool Director::flightCmd(const Cmd& c) {
    if (c.op == "flight") { flight = Flight(); flight.on = true; flight.v = (float)atof(c.a[0].c_str()); flight.x = w.p.x; flight.z = w.p.z; w.truce = 1; flightTick(); return true; }
    return false; }

void Director::flightSteer(Input& k) { if (!flight.on) return; flight.mx = k.mx; flight.mz = k.mz; if (bot && waitFor == W_FLIGHT) { flight.mx = .8f * std::sin((float)now * .5f); flight.mz = .5f * std::sin((float)now * .31f); } k = Input(); }

V3 Director::onBack(float u, float side, float* y) const { const V3 at{flight.x, flight.y - whaleMiddle(BIG), flight.z}; const V3 p = whaleBack(at, PI - flight.vx / LEAN_V * TURNS, BIG, now, -flight.vx / LEAN_V * BANKS, u, side); if (y) *y = p.y; return p; }

void Director::flightTick() {   // after deckTick: her height is ours
    if (!flight.on) return; Flight& g = flight; const float tx = clamp(g.mx, -1, 1) * LEAN_V, ty = HIGH - clamp(g.mz, -1, 1) * -SINKS; g.vx += (tx - g.vx) * LEAN_EASE; if ((g.x > WIDE && g.vx > 0) || (g.x < -WIDE && g.vx < 0)) g.vx *= .94f; g.x += g.vx * DT; g.z -= g.v * DT; if (g.y <= 0) g.y = HIGH; g.y += (ty - g.y) * .012f;
    const V3 p = onBack(STANDS_AT, 0); w.p.x = p.x; w.p.z = p.z; deckY = p.y; w.p.yaw = PI - g.vx / LEAN_V * TURNS; w.p.dx = std::sin(w.p.yaw); w.p.dz = std::cos(w.p.yaw); w.p.hx = w.p.hz = 0;
    if (Actor* m = actor("mochi")) { const V3 q = onBack(CAT_AT - .05f, CAT_SIDE); m->x = m->tx = q.x; m->z = m->tz = q.z; m->lift = q.y; m->yaw = w.p.yaw + .25f; }
    for (const float sings : {-60.f, CALF_FROM - 22, -520.f}) if (g.z < sings && g.z + g.v * DT >= sings) { synthSfx(SFX_BELL, .34f, sings < -100 && sings > -300 ? .5f : 0, sings < -100 && sings > -300 ? .62f : .30f); synthSfx(SFX_WIND, .5f, 0, .5f); } }

void Director::flightDraw(Frame& f) const {
    if (!flight.on) return; const Flight& g = flight; whaleDraw(f, {g.x, g.y - whaleMiddle(BIG), g.z}, PI - g.vx / LEAN_V * TURNS, BIG, 1, now, -g.vx / LEAN_V * BANKS);
    if (g.z < CALF_FROM && g.z > CALF_TO - 60) { const float come = sm((CALF_FROM - g.z) / 46), go = sm((CALF_TO - g.z) / 60), z = g.z - 9 + 15 * (1 - come) - 22 * go, x = g.x * .4f + CALF_SIDE + 26 * go + 1.6f * std::sin((float)now * .7f), y = 22 * come + 10 + 2 * std::sin((float)now * .9f) + 9 * go; whaleDraw(f, {x, y - whaleMiddle(CALF), z}, PI - .55f * go, CALF, 1, now * 1.7, .35f * go); }
    f.focus = {w.p.x, deckY, w.p.z}; f.lights.push_back({{w.p.x - 2, deckY + 3, w.p.z + 3}, {1.5f, 1.05f, .85f}, 9, 0, false}); }
}  // namespace sol
