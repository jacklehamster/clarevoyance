// crag.cpp — THE STRIPED MOUNTAIN (start of chapter 2; the user: "la première partie jusqu'au capitaine, y'a beaucoup du même paysage enneigé… on
// traverse une montagne sur des paths un peu étroits, et y'a des boulets de roche qui tombent… ça donne aussi un peu de height platforming").
//
// Two themes. `crag`: a narrow ledge, the mountain on the LEFT of whoever walks (in the order in which the `path`s are laid), nothing on the right.
// `crest`: the ridge, nothing on either side. Every layer of the rock is another cloth. No snow at all.
// The machines are the old ones in other clothes: `spool` is a boulder that comes down the slope, crosses the ledge and falls; `needles` are stones from
// above, which land on the rocks one climbs too. A small BELL is heard one second before each boulder: on the ridge one sees at last who wears it.
//   cap X Z RADIUS STOREY        (decks.cpp) is a pillar of rock here
//   goat X Z DEGREES SIZE [TRAP] a great goat; with the number of a `trap` (from 0) it is the one that pushes that boulder
//   marble X Z [X1 Z1]           the boulder that a goat has put at her feet. With X1 Z1 it rolls there, and falls: nobody hears it for a long time
//   prop tuft|dented             white wool on a thorn; a boulder with the mark of a forehead
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "../stage/build.h"
#include "../stage/synth.h"
#include "director.h"
#include "regions.h"
using namespace st;
namespace sol {
namespace {
const float HAND = 1 / 255.f, LAYER = 1.15f;                       // how thick a layer is
const float FOOT = .55f, SLOPE = .95f, STEEP_FROM = 6, STEEP = .12f;   // the mountain beside the ledge: it begins; it rises; then it rises more
const float FAR_LAYERS = 3.1f;                                     // far away they are thicker, or one would not see them
const float MIST = -12.5f, VOID_K = .55f, VOID_MOST = -16;
const float STONE_UP = 11; const int STONE_FALL = 30, STONE_LIES = 24;
const float STONE_SIZE = .36f, BUTT_T = 16, BUTT_BACK = 26, GIRTH = .52f;        // ticks: its head goes down; it comes back
const float MARBLE_V = 5.2f, MARBLE_G = 9, HEARD_AT = 3.4f;        // metres a second; how fast it falls; seconds after the edge when it lands at last
const V4    SURE{1.75f, .80f, .22f, 0};
float sm(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
Mat cloth(uint32_t c, float e = 0) { return {hex(c), M_CLOTH, e, 0, 0}; }
Mat plain(uint32_t c, float e = 0) { return {hex(c), M_PLAIN, e, 0, 0}; }
V3 layer(V3 p, float bend = 1, float thick = 1) {   // which cloth is at that height: the layers lean and wave, and no two are as thick
    static const uint32_t C[9] = {0xb4503e, 0xe4ccb8, 0x7a3c58, 0xd48478, 0x3c7480, 0xe0b8ac, 0x9c3c3c, 0xa48cb4, 0x54405e};
    const float y = p.y + bend * (.055f * p.x - .035f * p.z + .9f * (vnoise(p.x * .11f, p.z * .11f, 31) - .5f)) + 60, q = y / (LAYER * thick); const int k = (int)std::floor(q); const float u = q - k;
    return lerp(hex(C[(k * 5 + k / 4) % 9]), hex(C[((k + 1) * 5 + (k + 1) / 4) % 9]), smooth((u - .84f) / .16f)) * (.84f + .24f * hash2(k, 3)) * (u < .07f ? .62f : 1.f); }
void dye(Builder& b, size_t from, float bend = 1, float thick = 1) { for (size_t i = from; i < b.v.size(); i++) { const V3 c = layer(b.v[i].p, bend, thick); b.v[i].c[0] = (uint8_t)(255 * clamp(c.x, 0, 1)); b.v[i].c[1] = (uint8_t)(255 * clamp(c.y, 0, 1)); b.v[i].c[2] = (uint8_t)(255 * clamp(c.z, 0, 1)); } }
enum { P_BALL, P_GOAT, P_HEAD, P_COUNT };
int part(int which) {
    static int M[P_COUNT] = {-1, -1, -1}; if (M[which] >= 0) return M[which]; Builder b;
    if (which == P_BALL) {   // y = 0 is its middle, one metre of radius; three bands, so that one sees it roll
        b.ball({0, 0, 0}, {1, .97f, 1}, 16, {{1, 1, 1}, M_STONE, 0, 0, 0}, .13f, 7); static const uint32_t C[4] = {0x7a5a68, 0xc88c80, 0x5c4858, 0x94687a};
        for (Vtx& v : b.v) { const V3 c = hex(C[(int)clamp((v.p.y * .9f + .25f * v.p.x + 1.3f) * 1.7f, 0, 3.99f) & 3]); v.c[0] = (uint8_t)(255 * c.x); v.c[1] = (uint8_t)(255 * c.y); v.c[2] = (uint8_t)(255 * c.z); } }
    else if (which == P_GOAT) {   // it looks at +z; its feet are at y = 0
        const Mat wool = cloth(0xe8e2e4, .05f), shade = cloth(0xb8acbc, .03f), leg = cloth(0x5c4650), hoof = plain(0x2a2028);
        b.ball({0, .98f, -.05f}, {.44f, .42f, .66f}, 14, wool, .09f, 3); for (int j = 0; j < 22; j++) { const float a = j * 2.4f, y = .62f + .62f * hash2(j, 1), z = -.60f + 1.1f * hash2(j, 2); b.ball({std::sin(a) * .40f, y, z}, V3{.17f, .20f, .17f} * (.8f + .5f * hash2(j, 3)), 7, j % 3 ? wool : shade, .10f, j); }
        for (int j = 0; j < 9; j++) { const float z = -.55f + j * .13f; for (int e = -1; e <= 1; e += 2) b.tube({e * .30f, .68f, z}, {e * .34f, .30f + .12f * hash2(j, e + 5), z + .03f}, .060f, .008f, 5, j & 1 ? wool : shade, false); }   // it hangs down to its knees
        for (int e = -1; e <= 1; e += 2) for (int j = -1; j <= 1; j += 2) { b.tube({e * .24f, .70f, j * .40f - .05f}, {e * .25f, .34f, j * .42f - .03f}, .085f, .060f, 7, leg); b.tube({e * .25f, .34f, j * .42f - .03f}, {e * .25f, .08f, j * .42f - .05f}, .055f, .050f, 7, leg); b.tube({e * .25f, 0, j * .42f - .03f}, {e * .25f, .10f, j * .42f - .05f}, .075f, .055f, 7, hoof); }
        b.tube({0, 1.06f, .44f}, {0, 1.38f, .74f}, .25f, .17f, 10, wool); b.tube({0, 1.22f, -.66f}, {0, 1.44f, -.80f}, .07f, .02f, 6, wool); }
    else {   // the head, from the nape: +z is its nose
        const Mat wool = cloth(0xe8e2e4, .05f), face = cloth(0x6a5058), horn = plain(0x8a6a62), ring = plain(0x503a42), eye = plain(0xe6b0a0, .25f), ink = plain(0x100c12), bell = plain(0x8c9cac, .10f);
        b.ball({0, .06f, .08f}, {.17f, .18f, .19f}, 11, wool, .06f, 2); b.tube({0, .04f, .14f}, {0, -.12f, .46f}, .135f, .085f, 10, face); b.ball({0, -.13f, .47f}, {.088f, .075f, .075f}, 9, face); b.tube({0, -.20f, .40f}, {0, -.50f, .36f}, .060f, .006f, 6, wool, false);
        for (int e = -1; e <= 1; e += 2) { b.ball({e * .125f, .05f, .24f}, {.030f, .038f, .040f}, 8, eye); b.ball({e * .148f, .05f, .25f}, {.012f, .010f, .030f}, 6, ink); b.tube({e * .15f, .10f, .06f}, {e * .38f, .03f, .03f}, .052f, .012f, 6, wool);
            V3 o{e * .07f, .20f, .10f}; for (int j = 1; j <= 11; j++) { const float a = j * .36f, r = .30f - .009f * j; const V3 q{e * (.07f + .030f * j), .20f + std::sin(a) * r, .10f - r * .95f + std::cos(a) * r * .95f}; b.tube(o, q, .078f - .0055f * j, .073f - .0055f * j, 8, j & 1 ? horn : ring, false); o = q; } }
        b.tube({0, -.14f, .02f}, {0, -.17f, .02f}, .205f, .205f, 14, cloth(0x8a2c3c)); b.tube({0, -.20f, .20f}, {0, -.36f, .21f}, .045f, .10f, 10, bell); b.ball({0, -.37f, .21f}, {.03f, .03f, .03f}, 6, ink); }
    return M[which] = gfxMesh(b.v, b.i); }
bool outside(const std::string& t) { return t == "crag" || t == "crest"; }
}  // namespace

V3 cragLayer(V3 p, float thick) { return layer(p, 1, thick); }
// The ground, `d` metres outside the way: up on the left, nothing on the right. Behind a round place (the foot of the climb) it goes up too.
float cragGround(const std::vector<Lane>& lanes, float x, float z, float d, bool crest, int seed) {
    if (d < .5f) return 0; if (!crest) { auto round = [](const Lane& l) { return std::hypot(l.x1 - l.x0, l.z1 - l.z0) < .1f; }; const bool foot = round(lanes.back());      // the last one is round: the foot of a climb
        const Lane* n = nullptr; float best = 1e9f; for (const Lane& l : lanes) { if (!foot && round(l)) continue; const float q = laneDist(&l, 1, x, z); if (q < best) { best = q; n = &l; } }
        if (n) { const float dx = n->x1 - n->x0, dz = n->z1 - n->z0; const bool up = round(*n) ? z < n->z0 - n->r * .4f || (x < n->x0 && z < n->z0 + n->r * .5f) : dx * (z - n->z0) - dz * (x - n->x0) < 0;
            if (up) { const float q = std::max(0.f, d - FOOT); return SLOPE * q + .8f * smooth(q / 2) * (vnoise(x * .5f, z * .5f, seed) - .3f) + (q > STEEP_FROM ? STEEP * (q - STEEP_FROM) * (q - STEEP_FROM) : 0); } } }
    const float q = std::max(0.f, d - .6f); return std::max(VOID_MOST, -VOID_K * q * q * (.8f + .5f * vnoise(x * .4f, z * .4f, seed + 2))); }

void cragDye(Builder& b, size_t from, const std::function<float(float, float)>& out) {   // the near ground: the ledge keeps its own colour, worn by whoever goes that way
    for (size_t i = from; i < b.v.size(); i++) { Vtx& v = b.v[i]; const float t = smooth((out(v.p.x, v.p.z) - .25f + .3f * vnoise(v.p.x, v.p.z, 4)) / .6f); const V3 c = layer(v.p); for (int k = 0; k < 3; k++) { const float l = k == 0 ? c.x : k == 1 ? c.y : c.z; v.c[k] = (uint8_t)(255 * clamp(v.c[k] / 255.f * (1 - t) + l * t, 0, 1)); } } }

void crag(Set& s, Builder& b, bool crest, int seed) {
    const float cx = (s.x0 + s.x1) * .5f, cz = (s.z0 + s.z1) * .5f, R = 190;
    size_t v0 = b.v.size(); b.ground(cx - R, cz - R, cx + R, cz + R, 4.6f, [&](float x, float z) { return MIST + 2.6f * vnoise(x * .045f, z * .045f, seed) + 1.0f * vnoise(x * .15f, z * .15f, seed + 1); }, {{1, 1, 1}, M_SNOW, 0, 0, 0});      // the mist: one never sees what is under it
    for (size_t i = v0; i < b.v.size(); i++) { const V3 c = lerp(hex(0x54548c), hex(0xe8a8a8), smooth((b.v[i].p.y - MIST) / 3.4f)); b.v[i].c[0] = (uint8_t)(255 * c.x); b.v[i].c[1] = (uint8_t)(255 * c.y); b.v[i].c[2] = (uint8_t)(255 * c.z); }
    // the other mountains: x and z from the middle, height, slope. Cut with a knife: one sees every layer
    static const float P[13][4] = {{-52, -46, 20, 1.25f}, {-30, -96, 30, 1.20f}, {16, -128, 24, 1.05f}, {62, -104, 34, 1.25f}, {96, -52, 19, 1.0f}, {58, -28, 6, 1.1f}, {112, 20, 22, 1.0f}, {-104, -30, 26, 1.0f}, {-88, -108, 38, 1.15f}, {136, -128, 30, 1.0f}, {-70, 52, 16, 1.0f}, {64, 66, 15, 1.0f}, {-8, 104, 18, 1.0f}};
    v0 = b.v.size(); for (const float* p : P) { const float up = crest ? p[2] * .55f : p[2], px = cx + p[0], pz = cz + p[1] * (1 + (s.z1 - s.z0) * .006f), w = (up + 15) / p[3]; if (px + w > s.x0 - 9 && px - w < s.x1 + 9 && pz + w > s.z0 - 9 && pz - w < s.z1 + 9 && std::hypot(p[0], p[1]) < 70) continue;
        b.ground(px - w, pz - w, px + w, pz + w, std::max(1.3f, w / 17), [&](float x, float z) { const float r = std::hypot(x - px, z - pz), a = std::atan2(z - pz, x - px); return up - std::pow(r, .92f) * p[3] * 1.25f * (1 + .18f * std::sin(a * 4 + p[0]) + .10f * std::sin(a * 9 + p[1])) + 3.0f * (vnoise(x * .15f, z * .15f, seed) - .5f); }, {{1, 1, 1}, M_SNOW, 0, 0, 2 * HAND}); }
    dye(b, v0, 1, FAR_LAYERS);
    // the flank under her feet, down into the mist
    v0 = b.v.size(); int id = 700; for (const Lane& l : s.lanes) { const float dx = l.x1 - l.x0, dz = l.z1 - l.z0, L = std::hypot(dx, dz); const int n = std::max(1, (int)(L / 2.0f)); for (int j = 0; j <= n; j++) { id++; const float u = j / (float)n, r = l.r * (.82f + .2f * hash2(id, 1)); const V3 c{l.x0 + dx * u + (hash2(id, 2) - .5f) * .5f, 0, l.z0 + dz * u + (hash2(id, 3) - .5f) * .5f};
        float y = -.25f, w = r; for (int q = 0; q < 12; q++) { const float w2 = w * (.94f + .20f * hash2(id, q + 9)), y2 = y - LAYER; b.tube(c + V3{0, y2, 0}, c + V3{0, y, 0}, w2, w, 9, {{1, 1, 1}, M_STONE, 0, 0, 0}, false); w = w2; y = y2; } } }
    dye(b, v0); }

void cragRock(Builder& b, V3 p, float R, float H, int seed) {   // a pillar one climbs: layers that do not quite fit, and a flat top worn smooth
    const size_t v0 = b.v.size(); const Mat m{{1, 1, 1}, M_STONE, 0, 0, 0}; float y = 0; int q = 0; while (y < H - .01f) { const float y2 = std::min(H - .10f, y + .36f + .30f * hash2(seed, q)); if (y2 <= y + .01f) break; const float r = R * (.84f + .13f * hash2(seed, q + 20)); const V3 o{(hash2(seed, q + 40) - .5f) * .12f, 0, (hash2(seed, q + 60) - .5f) * .12f}; b.tube(p + o + V3{0, y, 0}, p + o + V3{0, y2, 0}, r, r * .97f, 11, m); y = y2; q++; }
    dye(b, v0, .6f); const Mat top{hex(0xe6ccc0), M_STONE, 0, 0, 0}, rim{hex(0x8c5a60), M_STONE, 0, 0, 0}; b.tube(p + V3{0, H - .14f, 0}, p + V3{0, H - .03f, 0}, R * .99f, R * 1.03f, 13, rim); b.tube(p + V3{0, H - .03f, 0}, p + V3{0, H, 0}, R * 1.02f, R * .97f, 13, top);
    for (int j = 0; j < 4; j++) { const float a = j * 1.7f + seed, r = R * (.25f + .5f * hash2(seed, j + 80)); b.tube(p + V3{std::sin(a) * r, H + .008f, std::cos(a) * r}, p + V3{std::sin(a + .5f) * r * 1.2f, H + .008f, std::cos(a + .5f) * r * 1.2f}, .018f, .008f, 4, rim, false); } }

bool cragProp(Builder& b, const std::string& kind, V3 p, float yaw, float k) {
    if (kind == "tuft") { const Mat th = cloth(0x6a3c44), w = cloth(0xeae4e8, .10f); for (int j = 0; j < 5; j++) { const float a = j * 1.3f + yaw; const V3 e = p + V3{std::sin(a) * .24f, .42f + .10f * (j & 1), std::cos(a) * .24f} * k; b.tube(p, e, .022f, .010f, 4, th, false); b.tube(lerp(p, e, .6f), lerp(p, e, .6f) + V3{.07f, .05f, -.05f}, .010f, .003f, 3, th, false); } for (int j = 0; j < 7; j++) b.ball(p + V3{(hash2(j, 1) - .5f) * .34f, .36f + .16f * hash2(j, 2), (hash2(j, 3) - .5f) * .26f} * k, V3{.085f, .07f, .085f} * k, 7, w, .15f, j); for (int j = 0; j < 4; j++) b.tube(p + V3{.1f, .40f, 0} * k, p + V3{.42f + .08f * j, .30f + .10f * hash2(j, 5), .05f * j} * k, .016f, .004f, 4, w, false); return true; }
    if (kind == "dented") { const float r = .60f * k; const V3 f{std::sin(yaw), 0, std::cos(yaw)}, c = p + V3{0, r * .92f, 0}; b.ball(c, {r, r * .97f, r}, 14, {hex(0x8a6472), M_STONE, 0, 0, 0}, .10f, 5); const V3 o = c + f * (r * .93f) + V3{0, r * .12f, 0}; b.ball(o, {r * .30f, r * .30f, r * .30f}, 11, plain(0x3c2c38)); const V3 s{f.z, 0, -f.x}; for (int j = 0; j < 7; j++) { const float a = j * .9f; const V3 d = s * std::cos(a) + V3{0, std::sin(a), 0}; b.tube(o + d * (r * .26f) + f * (r * .06f), o + d * (r * (.48f + .2f * hash2(j, 3))) - f * (r * .05f), .018f, .004f, 4, plain(0x2c2028), false); } return true; }
    return false; }

bool Director::cragCmd(const Cmd& c) {
    auto n = [&](size_t i, float d) { return i < c.a.size() ? (float)atof(c.a[i].c_str()) : d; };
    if (c.op == "goat") { Goat g; g.x = n(0, 0); g.z = n(1, 0); g.yaw = n(2, 0) * PI / 180; g.s = n(3, 1.6f); g.trap = (int)n(4, -1); herd.push_back(g); set.solids.push_back({g.x, g.z, GIRTH * g.s}); w.b.solids = set.solids.data(); w.b.n = (int)set.solids.size(); return true; }
    if (c.op == "marble") { if (c.a.size() > 3 && marble.on) { marble.x1 = n(2, 0); marble.z1 = n(3, 0); marble.t = 0; synthSfx(SFX_LAND, .8f, 0, .6f); float best = 1e9f; for (Goat& g : herd) best = std::min(best, std::hypot(g.x - marble.x, g.z - marble.z)); for (Goat& g : herd) if (std::hypot(g.x - marble.x, g.z - marble.z) <= best + .01f) g.nods = (float)now; }
        else { marble = Marble(); marble.on = true; marble.x = marble.x1 = n(0, 0); marble.z = marble.z1 = n(1, 0); } return true; }
    return false; }

void Director::cragTick() {
    if (!outside(theme) || mode != M_PLAY) return; if (marble.on && marble.t >= 0) { marble.t += 1.f / HZ; const float L = std::hypot(marble.x1 - marble.x, marble.z1 - marble.z), edge = L / MARBLE_V; if (!marble.heard && marble.t > edge + HEARD_AT) { marble.heard = true; synthSfx(SFX_LAND, .30f, 0, 1.5f); synthSfx(SFX_BELL, .10f, 0, .45f); } if (marble.t > edge + HEARD_AT + 1) marble.on = false; }
    if (w.wtick == cragHeard) return; cragHeard = w.wtick;
    for (const Trap& q : traps) { const int k = trapClock(q, w.wtick); if (q.kind != TR_SPOOL || (k != 1 && k != 15 && k != TRAP_LEAD)) continue; const float x = (q.x0 + q.x1) * .5f, z = (q.z0 + q.z1) * .5f, v = clamp(1.25f - std::hypot(x - w.p.x, z - w.p.z) / 24, 0, 1), pan = clamp((q.x0 - w.p.x) / 11, -.9f, .9f); if (v <= 0) continue;
        if (k == TRAP_LEAD) { synthSfx(SFX_SLAM, .45f * v, pan, .6f); continue; } synthSfx(SFX_BELL, (k == 1 ? .26f : .17f) * v, pan, k == 1 ? 2.1f : 2.35f); } }

bool Director::cragTrap(Frame& f, const Trap& q, float k) const {
    if (!outside(theme) || (q.kind != TR_SPOOL && q.kind != TR_NEEDLES)) return false; auto flat = [&](V3 c, float yaw, float sx, float sz, int kind, V4 col, V4 par) { Fx e; e.c = c; e.u = V3{std::cos(yaw), 0, -std::sin(yaw)} * sx; e.v = V3{std::sin(yaw), 0, std::cos(yaw)} * sz; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); };
    const float dx = q.x1 - q.x0, dz = q.z1 - q.z0, L = std::max(.01f, std::hypot(dx, dz)), yaw = std::atan2(dx, dz), told = clamp(k / TRAP_LEAD, 0, 1); const V3 a{q.x0, 0, q.z0}, d{dx / L, 0, dz / L};
    if (q.kind == TR_NEEDLES) { const int n = std::max(1, (int)std::lround(L / (2 * NEEDLE_R)) + 1); for (int j = 0; j < n; j++) { V3 p = a + d * (L * (n > 1 ? j / (float)(n - 1) : .5f)); p.y = w.nDecks ? deckAt(w, p.x, p.z) * STOREY : 0; const float u = k - TRAP_LEAD - (int)(q.v * j), h = hash2(j, (int)(q.x0 * 3 + q.z0)); if (u < -STONE_FALL || u > STONE_LIES) continue; const float y = u < 0 ? STONE_UP * (1 - (1 + u / STONE_FALL) * (1 + u / STONE_FALL)) : 0;
            if (u < 0) { f.draws.push_back({part(P_BALL), translate(p + V3{0, y + STONE_SIZE, 0}) * rotX(u * .16f + h * 6) * rotZ(h * 4) * scale({STONE_SIZE, STONE_SIZE * .85f, STONE_SIZE}), {1, 1, 1, 0}}); flat(p + V3{0, .06f, 0}, 0, .4f, .4f, FX_BLOB, {.004f, .004f, .010f, .6f * (1 + u / STONE_FALL)}, {}); continue; }
            for (int c = 0; c < 5; c++) { const float an = c * 1.257f + h * 6, v = u / STONE_LIES, s = STONE_SIZE * .46f * (1 - v * v); f.draws.push_back({part(P_BALL), translate(p + V3{std::sin(an) * (.15f + .8f * v), s + .9f * v * (1 - v), std::cos(an) * (.15f + .8f * v)}) * rotX(u * .3f + c) * scale({s, s * .8f, s}), {1, 1, 1, 0}}); } } return true; }   // it breaks
    const bool crest = theme == "crest"; const float u = spoolAt(q, k), far = std::max(u, 0.f) * L; if (far > L + 9) return true; V3 p = a + d * far; const float in = sm(k / 18); const float out = laneDist(w.b.lanes, w.b.nl, p.x, p.z); p.y = out < .5f ? 0 : cragGround(set.lanes, p.x, p.z, out, crest, 5); if (p.y < -11) return true;
    const float R = SPOOL_R * 1.08f, shiver = u < 0 ? .03f * std::sin((float)now * 45) * told : 0; f.draws.push_back({part(P_BALL), translate({p.x + shiver, p.y + R * in, p.z}) * rotY(yaw) * rotX(far / R) * rotZ(.5f) * scale(V3{1, 1, 1} * (R * std::max(.02f, in))), {1, 1, 1, 0}});
    if (p.y > -.5f && p.y < 1) flat({p.x, .05f, p.z}, 0, R * 1.05f, R * 1.05f, FX_BLOB, {.004f, .004f, .010f, .7f * in}, {});
    float l0 = -1, l1 = -1; for (float g = far; g <= L; g += .25f) { const V3 c = a + d * g; if (laneDist(w.b.lanes, w.b.nl, c.x, c.z) < .15f) { if (l0 < 0) l0 = g; l1 = g; } } if (l0 >= 0 && l1 - l0 > .3f) { V3 c = a + d * ((l0 + l1) * .5f); c.y = .05f; flat(c, yaw, SPOOL_R * .9f, (l1 - l0) * .5f, FX_LINE, SURE * (u < 0 ? .12f + .30f * told : .42f), {u < 0 ? told : 1, std::floor((l1 - l0) * 1.4f), 0, 0}); }      // only where there is ground to be struck on
    return true; }

void Director::cragDraw(Frame& f) const {
    if (!outside(theme)) return; const float t = (float)now;
    for (size_t i = 0; i < herd.size(); i++) { const Goat& g = herd[i]; float push = 0; if (g.trap >= 0 && g.trap < (int)traps.size()) { const float k = trapClock(traps[(size_t)g.trap], w.wtick) + B.k - TRAP_LEAD; push = k < -BUTT_T || k > BUTT_BACK ? 0 : k < 0 ? -.45f * sm(1 + k / BUTT_T) : 1 - sm(k / BUTT_BACK); } if (g.nods > 0) { const float k = (t - g.nods) * HZ; if (k < BUTT_BACK + 8) push = k < 8 ? k / 8 : 1 - sm((k - 8) / BUTT_BACK); }
        const V3 fw{std::sin(g.yaw), 0, std::cos(g.yaw)}; const float s = g.s, br = std::sin(t * 1.3f + i * 2); V3 p{g.x, 0, g.z}; p = p + fw * (.42f * s * push); f.draws.push_back({part(P_GOAT), translate(p) * rotY(g.yaw) * rotX(.12f * push) * scale({s * (1 + .008f * br), s * (1 + .012f * br), s}), {1, 1, 1, 0}});
        const float look = clamp(std::remainder(std::atan2(w.p.x - p.x, w.p.z - p.z) - g.yaw, 2 * PI), -1.1f, 1.1f) * (push != 0 ? 0 : 1), chew = .03f * std::sin(t * 7 + i * 3) * (std::sin(t * .6f + i * 2) > 0 ? 1 : 0), down = push > 0 ? .9f * push : push < 0 ? push * .8f : 0; const V3 nape = V3{fw.x * .78f, 1.44f - .10f * down, fw.z * .78f} * s;
        f.draws.push_back({part(P_HEAD), translate(p + nape) * rotY(g.yaw + look) * rotX(down + chew + .08f) * scale({s, s, s}), {1, 1, 1, 0}}); Fx e; e.c = {p.x, .05f, p.z}; e.u = V3{std::cos(g.yaw), 0, -std::sin(g.yaw)} * (.55f * s); e.v = fw * (.85f * s); e.kind = FX_BLOB; e.col = {.004f, .004f, .010f, .6f}; f.fx.push_back(e); }
    if (marble.on) { const float L = std::max(.01f, std::hypot(marble.x1 - marble.x, marble.z1 - marble.z)), go = std::max(0.f, marble.t) * MARBLE_V, late = std::max(0.f, (go - L) / MARBLE_V), R = .62f, y = R - MARBLE_G * .5f * late * late, yaw = std::atan2(marble.x1 - marble.x, marble.z1 - marble.z); if (y > -40) f.draws.push_back({part(P_BALL), translate({marble.x + (marble.x1 - marble.x) / L * go, y, marble.z + (marble.z1 - marble.z) / L * go}) * rotY(yaw) * rotX(go / R) * rotZ(.5f) * scale({R, R, R}), {1, 1, 1, 0}}); } }
}  // namespace sol
