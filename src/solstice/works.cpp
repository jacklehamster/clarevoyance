// works.cpp — the workshop under the palace (start of chapter 11; the user: "avant l'android, on traverse des couloirs de machines").
//
// It sews the King's uniforms, day and night, and nobody works there. Everything in it goes by ONE clock (BEAT): on the tick the gold
// lights up, on the tock it falls. Whoever has crossed it knows how to count, and then meets the one who is made of nothing but that.
// So every machine of this place must have a period that is an even number of beats (120 ticks), and an `at` that is a whole number of
// beats: worksTick says so in the log when one is out of time. At the end of it: what the King has made here to hurt her with, by the hundred. No danger there.
//
// The machines are those of dungeon.cpp; theme `works` changes two of them: `beam` is a press that comes out of one side and gives off
// steam, `needles` hang from a rail. `belt` (TR_BELT) is a moving floor: it hurts nobody, it carries whoever stands on it.
// Command: `dolls X Z0 ZA ZB Z1`: a row of dolls on a bench, that goes from Z0 to Z1; sewn at ZA (the coat) and at ZB (the hair).
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "director.h"
#include "regions.h"
using namespace st;
namespace sol {
M4 limb(V3 a, V3 b, float r);                                // dungeon.cpp
namespace {
const int BEAT = TRAP_LEAD;                                  // ticks
const float TICK_V = .10f, TICK_P = 2.6f, TOCK_P = 1.9f, HEARD = 12;
const int PRESS_GO = 8, PRESS_BACK = 26; const float PRESS_REST = -.55f, PRESS_Y = .52f;
const float RAIL_Y = 3.15f;
const float SLAT = .42f;                                     // metres between two slats of a belt
const float COAT_X = 5.2f, COAT_Y = 4.3f, COAT_GAP = 1.5f, SEES = 22;
const float GEAR_GAP = 5.5f; const int TEETH = 14;
const float DOLL_GAP = .95f, BENCH_Y = .64f, SEWS = .34f;    // the bench; how long before the needle a doll is still bare
const V4 SURE{1.7f, .74f, .20f, 0};
float sm(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
float jerk(float beat) { const float n = std::floor(beat); return n + sm((beat - n) * 2.4f); }   // all of it moves, then all of it waits
}  // namespace

bool Director::worksCmd(const Cmd& c) { if (c.op != "dolls") return false; row.clear(); for (const std::string& a : c.a) row.push_back((float)atof(a.c_str())); return true; }

void Director::worksTick() {
    if (theme != "works" || mode != M_PLAY || workHeard == w.wtick) return; if (!workHeard) for (const Trap& q : traps) if (q.kind != TR_BELT && (q.every % (2 * BEAT) || q.at % BEAT)) fprintf(stderr, "story: a machine of the workshop is out of time (%.0f, %.0f)\n", q.x0, q.z0);
    workHeard = w.wtick;
    if (w.wtick % BEAT == 0) synthSfx(SFX_CLANG, TICK_V, 0, (w.wtick / BEAT) & 1 ? TOCK_P : TICK_P);
    for (int i = 0; i < w.nTraps; i++) { const Trap& q = w.traps[i]; if (q.kind != TR_BEAM) continue; const int k = trapClock(q, w.wtick); const float v = clamp(1 - std::hypot((q.x0 + q.x1) * .5f - w.p.x, (q.z0 + q.z1) * .5f - w.p.z) / HEARD, 0, 1), pan = clamp((q.x1 - w.p.x) / 9, -.8f, .8f); if (v <= 0) continue;
        if (k == TRAP_LEAD) { synthSfx(SFX_CLANG, .30f * v, pan, .42f); synthSfx(SFX_DOUSE, .20f * v, pan, 1.3f); burst({q.x1, .7f, q.z1}, 12, {.7f, .8f, .9f, .25f}, 1.7f, 0, 1.9f); } } }

bool Director::worksTrap(Frame& f, const Trap& q, float k) const {
    if (q.kind != TR_BELT && (theme != "works" || (q.kind != TR_BEAM && q.kind != TR_NEEDLES))) return false;
    const float dx = q.x1 - q.x0, dz = q.z1 - q.z0, L = std::max(.01f, std::hypot(dx, dz)), yaw = std::atan2(dx, dz), told = clamp(k / TRAP_LEAD, 0, 1), g = k - TRAP_LEAD; const V3 a{q.x0, 0, q.z0}, d{dx / L, 0, dz / L}, m = a + d * (L * .5f);
    if (q.kind == TR_BELT) { const float run = std::fmod((w.wtick + B.k) * q.v / HZ, SLAT); for (float u = run; u < L; u += SLAT) { const V3 p = a + d * u; if (std::fabs(p.z - w.p.z) > SEES) continue; f.draws.push_back({thingMesh(TM_SLAT), translate({p.x, .012f, p.z}) * rotY(yaw), {1, 1, 1, 0}}); }
        for (int e = 0; e < 2; e++) f.draws.push_back({thingMesh(TM_ROLLER), translate(e ? a + d * L : a) * rotY(yaw), {1, 1, 1, 0}}); return true; }
    if (q.kind == TR_NEEDLES) { f.draws.push_back({thingMesh(TM_LIMB), limb(a - d * .5f + V3{0, RAIL_Y, 0}, a + d * (L + .5f) + V3{0, RAIL_Y, 0}, .045f), {.42f, .48f, .62f, 0}}); return false; }   // the needles themselves: as everywhere
    float x = PRESS_REST - .10f * told; if (g > -PRESS_GO && g < q.v) x = PRESS_REST - .10f + (L - PRESS_REST + .10f) * std::pow(clamp((g + PRESS_GO) / PRESS_GO, 0, 1), 2.f); else if (g >= q.v) x = L + (PRESS_REST - L) * sm((g - q.v) / PRESS_BACK);
    if (k < TRAP_LEAD) { Fx e; e.c = {m.x, .05f, m.z}; e.u = V3{std::cos(yaw), 0, -std::sin(yaw)} * (BEAM_R + .10f); e.v = V3{std::sin(yaw), 0, std::cos(yaw)} * (L * .5f); e.kind = FX_LINE; e.col = SURE * (.25f + .75f * told); e.par = {told, std::floor(L * 1.4f), 0, 0}; f.fx.push_back(e); }
    f.draws.push_back({thingMesh(TM_HOUSING), translate(a - d * 1.25f) * rotY(yaw), {1, 1, 1, 0}}); f.draws.push_back({thingMesh(TM_PLATEN), translate(a + d * x + V3{0, PRESS_Y, 0}) * rotY(yaw), {1, 1, 1, 0}});
    for (int s = -1; s <= 1; s += 2) f.draws.push_back({thingMesh(TM_LIMB), limb(a - d * 1.0f + V3{0, PRESS_Y + s * .17f, 0}, a + d * (x - .30f) + V3{0, PRESS_Y + s * .17f, 0}, .062f), {.95f, 1.15f, 1.5f, 0}});
    if (g > 0 && g < q.v + 10) for (int j = 0; j < 5; j++) { const float u = std::fmod(g / 26 + j * .2f, 1.f); Fx e; e.c = a + d * (L * (.15f + .175f * j)) + V3{0, .9f + u * 1.1f, 0}; const float s = .22f + .42f * u; e.u = V3{std::cos(f.camYaw), 0, -std::sin(f.camYaw)} * s; e.v = {0, s, 0}; e.kind = FX_SMOKE; e.col = {.55f, .62f, .72f, .34f * (1 - u) * clamp((q.v + 10 - g) / 14, 0, 1)}; f.fx.push_back(e); }
    return true; }

void Director::worksDraw(Frame& f) const {
    if (theme != "works") return; const float beat = (w.wtick + B.k) / BEAT, go = jerk(beat), cz = w.p.z; auto put = [&](int mesh, const M4& at) { f.draws.push_back({thingMesh(mesh), at, {1, 1, 1, 0}}); };
    for (int j = (int)std::floor((cz - SEES - 8) / GEAR_GAP); j * GEAR_GAP < cz + 6; j++) for (int s = -1; s <= 1; s += 2) {   // the wheels, down in the dark on both sides
        const float h = hash2(j, 3 + s), R = 1.3f + 1.7f * hash2(j, 7 + s), x = s * (4.6f + R + 2.6f * h), y = -2.2f + 1.9f * hash2(j, 11 + s); put(TM_GEAR, translate({x, y, j * GEAR_GAP + 2 * h}) * rotZ(((j & 1) ? 1 : -1) * go * 2 * PI / TEETH) * scale({R, R, 1})); if (h > .4f) put(TM_GEAR, translate({x + s * (R + .9f), y + 1.3f, j * GEAR_GAP + 2 * h}) * rotZ(((j & 1) ? -1 : 1) * go * 2 * PI / TEETH * R) * scale({.95f, .95f, 1})); }
    const float slide = std::fmod(go * COAT_GAP * .5f, COAT_GAP); for (int s = -1; s <= 1; s += 2) { f.draws.push_back({thingMesh(TM_LIMB), limb({s * COAT_X, COAT_Y + .30f, cz + 8}, {s * COAT_X, COAT_Y + .30f, cz - SEES - 6}, .05f), {.35f, .4f, .55f, 0}}); const float z0 = std::floor((cz + 6) / COAT_GAP) * COAT_GAP;
        for (float z = z0; z > cz - SEES - 6; z -= COAT_GAP) put(TM_COAT, translate({s * COAT_X, COAT_Y, z - slide}) * rotY(.35f * s + .05f * std::sin(beat * PI * 2 + z)) * rotZ(.05f * std::sin(beat * PI * 2 + z * .7f))); }   // uniforms, and nobody in them
    if (row.size() < 5) return; const float X = row[0], Z0 = row[1], ZA = row[2], ZB = row[3], Z1 = row[4], off = std::fmod(go, 1.f) * DOLL_GAP, fr = beat - std::floor(beat);
    for (float z = Z0 - off; z > Z1; z -= DOLL_GAP) { if (std::fabs(z - cz) > SEES) continue; const float hop = 0; put(z > ZA - SEWS ? TM_POP0 : z > ZB - SEWS ? TM_POP1 : TM_POP2, translate({X, BENCH_Y + hop, z}) * rotY(.5f)); }
    const float dip = fr > .52f && fr < .80f ? sm((fr - .52f) / .08f) * (1 - sm((fr - .64f) / .16f)) : 0; for (float z : {ZA, ZB}) { put(TM_STITCHER, translate({X, 0, z})); put(TM_NEEDLE, translate({X, 2.05f - 1.15f * dip, z}) * scale({.8f, .42f, .8f})); } }
}  // namespace sol
