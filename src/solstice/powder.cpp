// powder.cpp — what bombs are for, just after Clare has found them (chapter 0; the user: "on vient de récupérer des bombes, et on a presque pas
// d'occasion pour l'utiliser. Faudrait ajouter plus, avec des puzzles de bombe"). Her father's games, for a child who was going to have his bombs.
// NOBODY IS EVER HURT HERE: a puzzle has no danger in it (the user). Each room has one idea, and one sees it before doing anything.
//
// Commands (after `build`, and after the `pit`s of tombs.cpp):
//   keg X Z [FROM]               one of her father's big bombs. It is tied by a fuse to the one numbered FROM (the first is 0): when one of the two bursts, a spark runs along
//                                the fuse, and the other bursts in its turn. A bomb of Clare's sets any of them off, and is thrown at it when she faces it (KEG_REACH)
//   isle X Z R                   a flat stone in a pit, for a keg to stand on
//   drawbridge VAR X0 Z0 X1 Z1   a door that stands on end at (X0, Z0), tied with blue thread. Whatever bursts at its foot makes it fall across the pit, as far as (X1, Z1): VAR = 1
//   rail X0 Z0 X1 Z1             a groove in the floor       bobbin X Z   a great reel of blue thread in it. A bomb pushes it AWAY FROM CLARE, along the groove, to its other end
//   nest VAR X Z gap|slab        the end of its way: it falls into the pit there and one walks over it, or its weight holds a slab down for good: VAR = 1
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <queue>
#include "../stage/build.h"
#include "director.h"
#include "regions.h"
#include "waits.h"
using namespace st;
namespace sol {
namespace {
const float DT = 1.f / HZ, AWAY = 9e3f;
const float KEG_REACH = 4.6f, KEG_NEAR = 1.9f, KEG_R = .42f, SPARK_V = 4.6f, SPARK_MIN = .45f, KEG_RING = .45f;   // from how far she throws one at it; how near one must burst; metres a second along a fuse
const float FOOT_R = 2.5f, FALLS_T = .95f, DECK_HALF = .95f;                                                       // how near the foot of a door one must burst; how long it falls; half of its width
const float BOB_R = 1.0f, BOB_HALF = 1.05f, BOB_SOLID = 1.12f, BOB_NEAR = 3.0f, BOB_V = 5.2f, BOB_SIDE = 1.65f, AT_END = .12f, ALONG = .55f, SINKS_T = .45f, TOP = .30f, SUNK = TOP - 2 * BOB_R - .03f, DECK_UP = .14f;   // the reel; on which side of it a bomb lies; how far it goes down into its gap
const float LOOKS = .55f, LOOK_EASE = .05f;                                                                        // the camera leans towards what is happening
const uint32_t BLUE_ = 0x3a6ad0;
enum { P_KEG, P_CORD, P_ISLE, P_DOOR, P_TIE, P_RAIL, P_SOCKET, P_REEL, P_NEST, P_COUNT };
Mat wood(uint32_t c) { return {hex(c), M_WOOD, 0, 0, 0}; }
Mat plain(uint32_t c, float e = 0) { return {hex(c), M_PLAIN, e, 0, 0}; }
Mat rough(uint32_t c) { return {hex(c), M_STONE, 0, 0, 0}; }
int part(int which) {
    static int M[P_COUNT]; static bool ready = false; if (!ready) { ready = true; std::fill(M, M + P_COUNT, -1); } if (M[which] >= 0) return M[which]; Builder b; const Mat iron = plain(0x4a4e5c, .04f), blue = plain(BLUE_, .22f);
    switch (which) {
    case P_KEG: b.ball({0, .46f, 0}, {.46f, .46f, .46f}, 20, plain(0x2c4a9a, .16f)); for (int j = 0; j < 5; j++) { const float y = .18f + j * .14f, r = std::sqrt(std::max(0.f, .47f * .47f - (y - .46f) * (y - .46f))) + .012f; for (int k = 0; k < 18; k++) { const float p = k * PI / 9, q = (k + 1) * PI / 9; b.tube({r * std::cos(p), y, r * std::sin(p)}, {r * std::cos(q), y, r * std::sin(q)}, .020f, .020f, 5, plain(0x6c94ec, .25f), false); } }
        b.tube({0, .88f, 0}, {.02f, 1.02f, 0}, .12f, .10f, 12, plain(0x9a6a3a, .05f)); b.tube({.02f, 1.02f, 0}, {.16f, 1.20f, .05f}, .030f, .022f, 6, plain(0xe8dcc0, .4f)); b.tube({0, 0, 0}, {0, .07f, 0}, .36f, .30f, 14, wood(0x6a4a34)); break;
    case P_CORD: b.tube({0, .05f, 0}, {1, .05f, 0}, .045f, .045f, 6, plain(0xd8ccb0, .20f), false); break;
    case P_ISLE: b.tube({0, -.4f, 0}, {0, .03f, 0}, .90f, 1.f, 16, rough(0x6e7690)); b.tube({0, .03f, 0}, {0, .045f, 0}, .86f, .84f, 16, rough(0x8890a8)); break;
    case P_DOOR: for (int j = 0; j < 9; j++) b.box({(j + .5f) / 9, .08f, 0}, {.5f / 9 * .93f, .07f, DECK_HALF - .03f * hash2(j, 3)}, wood(j & 1 ? 0x8a6244 : 0x74503a), 0, 0, .0f); for (int q = -1; q <= 1; q += 2) b.box({.5f, .17f, q * .62f}, {.5f, .035f, .07f}, iron); for (int j = 0; j < 3; j++) b.box({.16f + j * .34f, .165f, 0}, {.016f, .03f, DECK_HALF - .05f}, iron); break;
    case P_TIE: for (int q = -1; q <= 1; q += 2) { b.tube({0, 0, q * 1.3f}, {0, 1.5f, q * 1.3f}, .11f, .09f, 8, wood(0x5a4030)); b.tube({.06f, .25f, q * 1.3f}, {.06f, 1.35f, -q * 1.3f}, .035f, .035f, 6, blue, false); } b.tube({.06f, .8f, -1.3f}, {.06f, .8f, 1.3f}, .035f, .035f, 6, blue, false); b.ball({.10f, .8f, 0}, {.12f, .14f, .14f}, 8, blue); break;
    case P_RAIL: b.box({.5f, .012f, 0}, {.5f, .012f, 1.0f}, rough(0x2e3448)); for (int q = -1; q <= 1; q += 2) b.box({.5f, .035f, q * 1.05f}, {.5f, .035f, .07f}, wood(0x9a7654)); break;
    case P_SOCKET: b.tube({0, 0, 0}, {0, .030f, 0}, 1.30f, 1.28f, 30, wood(0x8a6a4c)); b.tube({0, .030f, 0}, {0, .036f, 0}, 1.12f, 1.12f, 30, rough(0x2e3448)); break;
    case P_REEL: {   // it lies on its side and rolls along x
        for (int q = -1; q <= 1; q += 2) { b.tube({0, 0, q * (BOB_HALF - .10f)}, {0, 0, q * BOB_HALF}, BOB_R, BOB_R, 30, wood(0xb08458)); b.tube({0, 0, q * BOB_HALF}, {0, 0, q * (BOB_HALF + .03f)}, .30f, .28f, 18, wood(0x7a5638)); for (int j = 0; j < 6; j++) { const float a = j * PI / 3; b.box({std::cos(a) * .64f, std::sin(a) * .64f, q * (BOB_HALF + .012f)}, {.20f, .040f, .016f}, wood(0x7a5638), 0, 0, a); } }
        const int N = 17; for (int j = 0; j < N; j++) { const float z = -.90f + 1.80f * (j + .5f) / N; b.tube({0, 0, z - .057f}, {0, 0, z + .057f}, .82f + .014f * (j & 1), .82f + .014f * (j & 1), 30, plain(j & 1 ? 0x4a7ce4 : 0x345fc0, .20f)); } break; }
    case P_NEST: b.tube({0, 0, 0}, {0, .05f, 0}, 1.20f, 1.16f, 6, rough(0x8890a8)); b.tube({0, .05f, 0}, {0, .062f, 0}, .92f, .90f, 6, plain(0x5a86d8, .25f)); break;
    default: break; }
    return M[which] = gfxMesh(b.v, b.i); }
M4 along(V3 a, V3 c, float y = 0) { const float dx = c.x - a.x, dz = c.z - a.z; return translate({a.x, y, a.z}) * rotY(std::atan2(-dz, dx)) * scale({std::hypot(dx, dz), 1, 1}); }
}  // namespace

bool Director::powderCmd(const Cmd& c) {
    const std::string& o = c.op; auto n = [&](size_t i, float d = 0) { return i < c.a.size() ? (float)atof(c.a[i].c_str()) : d; }; auto a = [&](size_t i) { return i < c.a.size() ? c.a[i] : std::string(); };
    auto solid = [&](float x, float z, float r) { set.solids.push_back({x, z, r}); w.b.solids = set.solids.data(); w.b.n = (int)set.solids.size(); return (int)set.solids.size() - 1; };
    if (o == "keg") { Keg k; k.x = n(0); k.z = n(1); k.from = (int)n(2, -1); k.solid = solid(k.x, k.z, KEG_R); powder.kegs.push_back(k); }
    else if (o == "isle") powder.isles.push_back({n(0), 0, n(1)}), powder.isleR.push_back(n(2, 1));
    else if (o == "drawbridge") { Drawbridge d; d.var = a(0); d.x0 = n(1); d.z0 = n(2); d.x1 = n(3); d.z1 = n(4); powder.doors.push_back(d); if (var(d.var)) bridged(powder.doors.back()); }
    else if (o == "rail") powder.rails.push_back({n(0), n(1), n(2), n(3)});
    else if (o == "bobbin") { Reel r; r.x = r.tx = n(0); r.z = r.tz = n(1); r.way.push_back({r.x, 0, r.z}); r.solid = solid(r.x, r.z, BOB_SOLID); powder.reels.push_back(r); }
    else if (o == "nest") { Nest q; q.var = a(0); q.x = n(1); q.z = n(2); q.gap = a(3) == "gap"; powder.nests.push_back(q);
        if (var(q.var)) { Reel* r = nullptr; float bd = 1e9f; for (Reel& k : powder.reels) { const float d = std::hypot(k.x - q.x, k.z - q.z); if (!k.home && d < bd) { bd = d; r = &k; } } if (r) { r->x = r->tx = q.x; r->z = r->tz = q.z; r->way = {{q.x, 0, q.z}}; nested(*r, powder.nests.back()); r->sunk = 1; } } }
    else return false;
    return true; }

// The pit is shut where the door lies, or where the reel has fallen in.
void Director::bridged(Drawbridge& d) { d.t = FALLS_T + 1; const float dx = d.x1 - d.x0, dz = d.z1 - d.z0, L = std::max(.01f, std::hypot(dx, dz)); for (auto& s : set.solids) if (s.r > 0 && !s.low) { const float u = ((s.x - d.x0) * dx + (s.z - d.z0) * dz) / L, v = std::fabs((s.x - d.x0) * dz - (s.z - d.z0) * dx) / L; if (u > -.8f && u < L + .4f && v < DECK_HALF + .25f) s = {AWAY, AWAY, 0, false}; }
    for (Keg& k : powder.kegs) if (k.gone < 0 && std::hypot(k.x - d.x0, k.z - d.z0) < FOOT_R) { k.gone = 9; } }
void Director::nested(Reel& r, const Nest& q) { r.home = true; r.gap = q.gap; if (!q.gap) return; set.solids[r.solid] = {AWAY, AWAY, 0, false}; for (auto& s : set.solids) if (s.r > 0 && !s.low && std::hypot(s.x - q.x, s.z - q.z) < BOB_SOLID + .75f) s = {AWAY, AWAY, 0, false}; }

void Director::bang(Keg& k) {
    k.t = -1; k.gone = 0; set.solids[k.solid] = {AWAY, AWAY, 0, false}; const V3 p{k.x, 0, k.z}; const float pan = clamp((k.x - w.p.x) / 9, -1, 1); synthSfx(SFX_SLAM, .9f, pan, 1.05f + .05f * (powder.heard++ % 6)); synthSfx(SFX_LAND, .6f, pan, .7f); lands.push_back({p + V3{0, .8f, 0}, 0, now, true, 0}); shake = std::max(shake, .6f); burst(p + V3{0, .5f, 0}, 34, {2.6f, 1.5f, .5f, 0}, 5.5f, 0, 3); burst(p + V3{0, .5f, 0}, 30, {.5f, .8f, 1.5f, .8f}, 5, 1, 3); powder.look = {k.x, 0, k.z}; powder.lookT = 1.1f;
    const int me = (int)(&k - powder.kegs.data()); for (size_t i = 0; i < powder.kegs.size(); i++) { Keg& q = powder.kegs[i]; if (q.gone < 0 && q.t < 0 && (q.from == me || k.from == (int)i)) { q.t = q.t0 = std::max(SPARK_MIN, std::hypot(q.x - k.x, q.z - k.z) / SPARK_V); q.by = me; synthSfx(SFX_SLIP, .6f, pan, 1.9f); } }
    Ev e{EV_BURST, k.x, k.z, 0}; thingEvent(e); blastAt(e.x, e.z); }

// Something has burst there: doors fall, reels roll.
void Director::blastAt(float x, float z) {
    for (Drawbridge& d : powder.doors) if (d.t < 0 && std::hypot(x - d.x0, z - d.z0) < FOOT_R) { d.t = 0; synthSfx(SFX_CHAIN, .9f, 0, .6f); }
    for (Reel& r : powder.reels) if (!r.home && std::hypot(r.tx - r.x, r.tz - r.z) < .02f && std::hypot(x - r.x, z - r.z) < BOB_NEAR) {
        const float ax = r.x - x, az = r.z - z, a = std::max(.01f, std::hypot(ax, az)); float best = ALONG; bool goes = false; for (const V4& q : powder.rails) for (int e = 0; e < 2; e++) { const float sx = e ? q.z : q.x, sz = e ? q.w : q.y, fx = e ? q.x : q.z, fz = e ? q.y : q.w; if (std::hypot(sx - r.x, sz - r.z) > .3f) continue; const float L = std::max(.01f, std::hypot(fx - sx, fz - sz)), dot = ((fx - sx) * ax + (fz - sz) * az) / (L * a); if (dot > best) { best = dot; r.tx = fx; r.tz = fz; goes = true; } }
        const float pan = clamp((r.x - w.p.x) / 9, -1, 1); if (goes) { synthSfx(SFX_CHAIN, .7f, pan, .5f); r.way.push_back({r.x, 0, r.z}); } else { r.shakes = 1; synthSfx(SFX_CLANG, .6f, pan, .45f); } } }

void Director::powderEvent(const Ev& e) {
    if (powder.kegs.empty() && powder.reels.empty()) return;
    if (e.k == EV_THROW) for (Bomb& b : w.o) { if (!b.on || b.t < HORIZON - 1) continue;   // at whatever she faces
        float best = 1e9f; const Player& p = w.p; auto at = [&](float x, float z, float tx, float tz) { const float dx = x - p.x, dz = z - p.z, d = std::max(.01f, std::hypot(dx, dz)), dot = (p.dx * dx + p.dz * dz) / d, s = d - dot * 3; if (d < KEG_REACH && dot > ALONG && s < best) { best = s; b.x = tx; b.z = tz; } };
        for (const Keg& k : powder.kegs) if (k.gone < 0) { const float dx = p.x - k.x, dz = p.z - k.z, d = std::max(.01f, std::hypot(dx, dz)); at(k.x, k.z, k.x + dx / d * .62f, k.z + dz / d * .62f); } for (const Reel& r : powder.reels) if (!r.home) { const float dx = p.x - r.x, dz = p.z - r.z, d = std::max(.01f, std::hypot(dx, dz)), q = std::min(d, BOB_SIDE); at(r.x, r.z, r.x + dx / d * q, r.z + dz / d * q); } }
    if (e.k != EV_BURST) return; blastAt(e.x, e.z); int lit = -1; float ld = KEG_NEAR; for (size_t i = 0; i < powder.kegs.size(); i++) { const Keg& k = powder.kegs[i]; const float d = std::hypot(k.x - e.x, k.z - e.z); if (k.gone < 0 && k.t < 0 && d < ld) { ld = d; lit = (int)i; } } if (lit >= 0) { Keg& k = powder.kegs[lit]; k.t = k.t0 = .10f; k.by = -1; } }

void Director::powderTick() {
    if (powder.kegs.empty() && powder.reels.empty()) return; powder.lookT = std::max(0.f, powder.lookT - DT);
    for (size_t i = 0; i < powder.kegs.size(); i++) { Keg& k = powder.kegs[i]; if (k.gone >= 0) { if (k.gone > 8.5f && k.solid >= 0 && set.solids[k.solid].r > 0) set.solids[k.solid] = {AWAY, AWAY, 0, false}; k.gone += DT; continue; } if (k.t >= 0 && (k.t -= DT) <= 0) bang(k); }
    for (Drawbridge& d : powder.doors) if (d.t >= 0 && d.t < FALLS_T) { powder.look = {(d.x0 + d.x1) / 2, 0, (d.z0 + d.z1) / 2}; powder.lookT = 1; if ((d.t += DT) >= FALLS_T) { bridged(d); shake = 1; synthSfx(SFX_SLAM, 1, 0, .55f); for (int k = 0; k < 7; k++) burst({d.x0 + (d.x1 - d.x0) * k / 6, .1f, d.z0 + (d.z1 - d.z0) * k / 6}, 9, {.55f, .58f, .70f, .6f}, 2.4f, 1, 1.4f); solved(d.var); } }
    for (Reel& r : powder.reels) { r.shakes = std::max(0.f, r.shakes - DT * 2); if (r.home) { if (r.gap && r.sunk < 1 && (r.sunk += DT / SINKS_T) >= 1) { r.sunk = 1; shake = .8f; synthSfx(SFX_SLAM, .9f, 0, .5f); burst({r.x, .1f, r.z}, 30, {.55f, .58f, .70f, .6f}, 2.6f, 1, 1.4f); } continue; }
        const float dx = r.tx - r.x, dz = r.tz - r.z, d = std::hypot(dx, dz); if (d < .02f) continue; const float want = std::atan2(-dz, dx); if (std::fabs(std::remainder(want - r.yaw, PI)) > .01f) { r.yaw += clamp((float)std::remainder(want - r.yaw, PI), -DT * 9, DT * 9); }
        const float s = std::min(d, std::min(BOB_V, .9f + 3.2f * d) * DT), side = std::cos(r.yaw) * dx - std::sin(r.yaw) * dz; r.x += dx / d * s; r.z += dz / d * s; r.roll -= (side > 0 ? 1.f : -1.f) * s / BOB_R; if (!r.home) set.solids[r.solid] = {r.x, r.z, BOB_SOLID}; powder.look = {r.x, 0, r.z}; powder.lookT = .6f; if ((int)(d * 2.2f) != (int)((d - s) * 2.2f)) synthSfx(SFX_LAND, .30f, 0, .8f);
        if (d - s < AT_END) { r.x = r.tx; r.z = r.tz; synthSfx(SFX_LAND, .8f, 0, .5f); shake = std::max(shake, .25f); for (Nest& q : powder.nests) if (std::hypot(q.x - r.x, q.z - r.z) < .4f) { nested(r, q); solved(q.var); } } } }

// How high the boards are, or the back of the reel that lies in its gap.
float Director::powderUp(float x, float z) const {
    for (const Drawbridge& d : powder.doors) if (d.t >= FALLS_T) { const float dx = d.x1 - d.x0, dz = d.z1 - d.z0, L = std::max(.01f, std::hypot(dx, dz)), u = ((x - d.x0) * dx + (z - d.z0) * dz) / L, v = std::fabs((x - d.x0) * dz - (z - d.z0) * dx) / L; if (u > 0 && u < L && v < DECK_HALF) return DECK_UP; }
    for (const Reel& r : powder.reels) if (r.gap && r.sunk >= 1) { const float u = std::fabs((x - r.x) * std::cos(r.yaw) - (z - r.z) * std::sin(r.yaw)), v = std::fabs((x - r.x) * std::sin(r.yaw) + (z - r.z) * std::cos(r.yaw)); if (u < BOB_R && v < BOB_HALF + .5f) return std::max(0.f, std::sqrt(BOB_R * BOB_R - u * u) - BOB_R + TOP); }
    return 0; }
V3 Director::powderLook(V3 want) { powder.lookK += ((powder.lookT > 0 ? LOOKS : 0.f) - powder.lookK) * LOOK_EASE; return powder.lookK < .004f ? want : want + (V3{powder.look.x, want.y, powder.look.z} - want) * powder.lookK; }

// The visitor of the tests: it follows the fuses back to one it can reach, and looks for the shortest way along the grooves.
bool Director::powderBot(Keys& k) {
    if (powder.kegs.empty() && powder.reels.empty()) return false; bool dash = false; auto go = [&](float x, float z, float r) { const bool y = route(x, z, r, k.in, dash); k.in.dash = dash; botHeld = k.in; return y; };
    auto at = [&](float x, float z) { const float dx = x - w.p.x, dz = z - w.p.z, d = std::max(.01f, std::hypot(dx, dz)); k.in = Input(); k.in.mx = dx / d * .2f; k.in.mz = dz / d * .2f; botHeld = Input(); k.in.bomb = w.p.dx * dx + w.p.dz * dz > .95f * d && w.p.bombCd <= 0; return true; }; auto rest = [&] { k.in = Input(); botHeld = Input(); return true; };
    for (const Bomb& b : w.o) if (b.on && b.t > 0) return rest(); for (const Keg& q : powder.kegs) if (q.gone < 0 && q.t >= 0) return rest(); for (const Drawbridge& d : powder.doors) if (d.t >= 0 && d.t < FALLS_T) return rest(); for (const Reel& r : powder.reels) if (r.home ? r.gap && r.sunk < 1 : std::hypot(r.tx - r.x, r.tz - r.z) > .02f) return rest();
    for (const Drawbridge& d : powder.doors) if (d.t < 0) { const int N = (int)powder.kegs.size(); std::vector<char> in(N, 0); for (int i = 0; i < N; i++) in[i] = powder.kegs[i].gone < 0 && std::hypot(powder.kegs[i].x - d.x0, powder.kegs[i].z - d.z0) < FOOT_R; for (int round = 0; round < N; round++) for (int i = 0; i < N; i++) { const int f = powder.kegs[i].from; if (f >= 0 && powder.kegs[i].gone < 0 && powder.kegs[f].gone < 0 && in[i] != in[f]) in[i] = in[f] = 1; }
        for (int i = 0; i < N; i++) if (in[i]) { const Keg& q = powder.kegs[i]; const float far = std::hypot(q.x - w.p.x, q.z - w.p.z); if (!route(q.x, q.z, KEG_REACH - .5f, k.in, dash)) continue; if (far < KEG_REACH - .3f) return at(q.x, q.z); return go(q.x, q.z, KEG_REACH - .5f); } }
    for (const Reel& r : powder.reels) if (!r.home) { struct Step { float x, z; int first; }; std::queue<Step> Q; std::vector<V3> been{{r.x, 0, r.z}}; Q.push({r.x, r.z, -1}); int first = -1; while (!Q.empty() && first < 0) { const Step s = Q.front(); Q.pop(); for (const Nest& q : powder.nests) if (!var(q.var) && std::hypot(q.x - s.x, q.z - s.z) < .4f) first = s.first; for (size_t j = 0; j < powder.rails.size() && first < 0; j++) for (int e = 0; e < 2; e++) { const V4& q = powder.rails[j]; const float sx = e ? q.z : q.x, sz = e ? q.w : q.y, fx = e ? q.x : q.z, fz = e ? q.y : q.w; if (std::hypot(sx - s.x, sz - s.z) > .3f) continue; bool seen = false; for (const V3& b : been) seen |= std::hypot(b.x - fx, b.z - fz) < .3f; if (seen) continue; been.push_back({fx, 0, fz}); Q.push({fx, fz, s.first < 0 ? (int)(j * 2 + e) : s.first}); } }
        if (first < 0) continue; const V4& q = powder.rails[first / 2]; const bool e = first & 1; const float fx = e ? q.x : q.z, fz = e ? q.y : q.w, L = std::max(.01f, std::hypot(fx - r.x, fz - r.z)), sx = r.x - (fx - r.x) / L * 2.3f, sz = r.z - (fz - r.z) / L * 2.1f; if (std::hypot(sx - w.p.x, sz - w.p.z) > .45f) { if (!go(sx, sz, .35f)) continue; return true; } return at(r.x, r.z); }
    return false; }

void Director::powderDraw(Frame& f) const {
    if (powder.kegs.empty() && powder.reels.empty()) return; const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}; const float t = (float)now; const V4 white{1, 1, 1, 0}; auto put = [&](int mesh, const M4& at) { f.draws.push_back({part(mesh), at, white}); };
    auto glow = [&](V3 c, float s, V4 col) { Fx e; e.c = c; e.u = right * s; e.v = {0, s, 0}; e.kind = FX_GLOW; e.col = col; f.fx.push_back(e); }; auto ring = [&](float x, float z, float s, V4 col, float wide) { Fx e; e.c = {x, .07f, z}; e.u = {s, 0, 0}; e.v = {0, 0, s}; e.kind = FX_RING; e.col = col; e.par = {wide, 0, 0, 0}; f.fx.push_back(e); };
    for (size_t i = 0; i < powder.isles.size(); i++) put(P_ISLE, translate(powder.isles[i]) * scale({powder.isleR[i], 1, powder.isleR[i]}));
    for (const Keg& k : powder.kegs) {   // the fuse burns away behind the spark
        if (k.from >= 0 && k.from < (int)powder.kegs.size()) { const Keg& q = powder.kegs[k.from]; const bool fwd = k.t >= 0 && k.by == k.from, back = q.t >= 0 && q.by == (int)(&k - powder.kegs.data()); const V3 a{k.x, 0, k.z}, c{q.x, 0, q.z}; if (fwd || back) { const Keg& to = fwd ? k : q; const V3 end = fwd ? a : c, sta = fwd ? c : a, s = end + (sta - end) * clamp(to.t / std::max(.01f, to.t0), 0, 1); put(P_CORD, along(end, s)); const float j = .8f + .3f * std::sin(t * 61); glow(s + V3{0, .12f, 0}, .55f * j, {2.8f, 1.6f, .6f, 0}); glow(s + V3{0, .12f, 0}, .18f, {4, 3.4f, 2.4f, 0}); f.lights.push_back({s + V3{0, .5f, 0}, V3{3.4f, 1.9f, .8f} * j, 4.5f, 0, false}); } else if (k.gone < 0 && q.gone < 0) put(P_CORD, along(a, c)); }
        if (k.gone < 0) { put(P_KEG, translate({k.x, .02f, k.z}) * rotY(k.x * 2.1f)); f.lights.push_back({{k.x + .3f, 1.3f, k.z + .6f}, {.55f, .80f, 1.5f}, 2.6f, 0, false}); } else if (k.gone < KEG_RING) { const float u = k.gone / KEG_RING; ring(k.x, k.z, 1.75f * (.6f + .5f * u), V4{2.6f, 1.5f, .6f, 0} * (1 - u), .22f); glow({k.x, .7f, k.z}, 2.3f * (1 - u), V4{3.f, 1.8f, .8f, 0} * (1 - u)); f.lights.push_back({{k.x, 1.2f, k.z}, V3{6, 3.6f, 1.6f} * (1 - u), 9, 0, false}); } }
    for (const Drawbridge& d : powder.doors) { const float dx = d.x1 - d.x0, dz = d.z1 - d.z0, L = std::hypot(dx, dz), yaw = std::atan2(-dz, dx), u = d.t < 0 ? 0 : clamp(d.t / FALLS_T, 0, 1), up = (PI / 2 + .05f) * (1 - u * u * u); const M4 at = translate({d.x0, 0, d.z0}) * rotY(yaw); put(P_DOOR, at * rotZ(up) * scale({L, 1, 1})); if (d.t < 0) put(P_TIE, at * translate({.12f, 0, 0})); if (d.t < 0) f.lights.push_back({{d.x0 + dx / L * 1.4f, 2.2f, d.z0 + dz / L * 1.4f}, {1.1f, 1.3f, 1.9f}, 5, .02f, false}); }
    for (const V4& q : powder.rails) put(P_RAIL, along({q.x, 0, q.y}, {q.z, 0, q.w})); for (const V4& q : powder.rails) for (int e = 0; e < 2; e++) { const float x = e ? q.z : q.x, z = e ? q.w : q.y; bool gap = false; for (const Nest& n : powder.nests) gap |= std::hypot(n.x - x, n.z - z) < .4f; if (!gap) put(P_SOCKET, translate({x, 0, z})); }
    for (const Nest& q : powder.nests) if (!q.gap) { put(P_NEST, translate({q.x, var(q.var) ? -.03f : 0, q.z})); const float beat = var(q.var) ? 1.f : .45f + .2f * std::sin(t * 2.2f); ring(q.x, q.z, 1.4f, V4{.45f, .95f, 1.8f, 0} * beat, .07f); f.lights.push_back({{q.x, .9f, q.z}, V3{.5f, 1.2f, 2.2f} * beat, 4, 0, false}); }
    for (const Reel& r : powder.reels) { for (size_t i = 1; i < r.way.size(); i++) f.draws.push_back({part(P_CORD), along(r.way[i - 1], r.way[i]), {.16f, .34f, 1.05f, .8f}}); if (r.way.size() > 1 && std::hypot(r.way.back().x - r.x, r.way.back().z - r.z) > .1f) f.draws.push_back({part(P_CORD), along(r.way.back(), {r.x, 0, r.z}), {.16f, .34f, 1.05f, .8f}});
        const float down = r.sunk * r.sunk, sh = .05f * r.shakes * std::sin(t * 50); put(P_REEL, translate({r.x + sh, BOB_R + .03f + SUNK * down, r.z}) * rotY(r.yaw) * rotZ(r.roll)); if (!r.home) f.lights.push_back({{r.x - .4f, 2.1f, r.z + 1.2f}, {1.0f, 1.3f, 2.0f}, 4.2f, .02f, false}); } }
}  // namespace sol
