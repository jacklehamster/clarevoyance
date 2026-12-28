// walker.cpp — the machine of Dr. Mad (chapter 7), as it is shown (the user's idea).
//
// It has six legs. High on them the Doctor strolls round the room and nothing reaches him; it has to sit down before he can
// cast. Where it is, and whether it stands, is the World's (doctor() in sim.cpp: Enemy::evade counts the ticks it takes to
// get up). Everything here is only drawn: each foot stays where it was put until the belly has gone too far from it, and
// two neighbours are never in the air together. Command: `walker X Z YAW` (it waits there, empty), `walker off`.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "director.h"
#include "regions.h"
using namespace st;
namespace sol {
M4 limb(V3 a, V3 b, float r);   // dungeon.cpp
namespace {
const float HIP_R = .78f, HIP_Y = .20f, THIGH = 1.62f, SHIN = 1.86f, THICK = .085f, FEET_UP = 1.72f, FEET_SAT = 1.58f;   // where the legs begin, the two halves of one, how far from the middle the feet are when it stands, when it sits
const float STRAYS = .62f, LEADS = .22f, STEP_T = .17f, STEP_UP = .50f, HURRY = 1.9f;   // how far a foot may be left behind; it is put down where the belly will be in so many seconds; how long a step lasts, how high it goes; strides
const float WRECK_TILT = .30f, DT = 1.f / HZ;
float ease01(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
V3 homeOf(const Machine& q, int j, float up) { const float a = q.yaw + (j + .5f) * PI / 3, r = FEET_SAT + (FEET_UP - FEET_SAT) * up; return {q.x + std::sin(a) * r, 0, q.z + std::cos(a) * r}; }
}  // namespace

float walkerY(float evade) { return WALKER_SAT + (WALKER_UP - WALKER_SAT) * ease01(evade / STAND_T); }

bool Director::walkerCmd(const Cmd& c) {
    crab = Machine(); if (c.a.empty() || c.a[0] == "off") return true; auto n = [&](size_t i) { return i < c.a.size() ? (float)atof(c.a[i].c_str()) : 0.f; };
    crab.on = true; crab.x = n(0); crab.z = n(1); crab.yaw = n(2) * PI / 180; for (int j = 0; j < 6; j++) crab.foot[j].to = crab.foot[j].from = homeOf(crab, j, 0); return true; }

void Director::walkerTick() {
    Machine& q = crab; const Enemy* m = nullptr; for (const Enemy& e : w.e) if (e.on && e.kind == K_MAD) m = &e; if (!m && !q.on) return;
    if (m && !q.on) { q.on = true; q.x = m->x; q.z = m->z; for (int j = 0; j < 6; j++) q.foot[j].to = q.foot[j].from = homeOf(q, j, 0); }
    if (m) { const float k = .12f; q.vx += ((m->x - q.x) / DT - q.vx) * k; q.vz += ((m->z - q.z) / DT - q.vz) * k; q.x = m->x; q.z = m->z; q.up = m->evade / (float)STAND_T; if (m->st == E_DEAD) q.wreck = true; float want = q.yaw; if (std::hypot(q.vx, q.vz) > .6f) want = std::atan2(q.vx, q.vz); q.yaw += std::remainder(want - q.yaw, 2 * PI) * .05f; } else { q.vx = q.vz = 0; q.up = std::max(0.f, q.up - .1f); }
    if (q.wreck) q.tilt += (1 - q.tilt) * .06f;
    const float quick = std::hypot(q.vx, q.vz) > 5 ? HURRY : 1; for (int j = 0; j < 6; j++) { Machine::Foot& f = q.foot[j]; if (f.u < 1) { f.u += DT * quick / STEP_T; if (f.u >= 1) { f.u = 1; f.from = f.to; const float pan = clamp((f.to.x - w.p.x) / 8, -1, 1); synthSfx(SFX_CLANG, .055f, pan, .55f + .05f * j); synthSfx(SFX_STEP, .22f, pan, .6f); burst(f.to + V3{0, .05f, 0}, 2, {.7f, .7f, .6f, .3f}, .8f, 0, .8f); } }
        else { if (q.wreck || w.p.st == P_DEAD || q.foot[(j + 1) % 6].u < 1 || q.foot[(j + 5) % 6].u < 1) continue; const V3 h = homeOf(q, j, q.up); if (len(h - f.to) < STRAYS) continue; f.from = f.to; f.to = h + V3{q.vx, 0, q.vz} * LEADS; f.u = 0; } } }

void Director::drawWalker(Frame& f) {
    const Machine& q = crab; if (!q.on) return; const float t = (float)now; float x = q.x, z = q.z, ev = q.up * STAND_T; bool held = false; for (const SoftEnemy& e : B.e) if (e.on && e.kind == K_MAD) { x = e.x; z = e.z; ev = e.evade; held = e.st == E_STUN; }
    const float up = clamp(ev / STAND_T, 0, 1), y = walkerY(ev) + .035f * std::sin(t * 3.1f) * (q.wreck ? 0 : 1) - .14f * q.tilt, lean = WRECK_TILT * q.tilt; const M4 body = translate({x, y, z}) * rotY(q.yaw) * rotZ(lean + (held ? .03f * std::sin(t * 43) : 0)) * rotX(clamp(std::hypot(q.vx, q.vz) * .018f, 0, .12f));
    const V4 tint = held ? V4{.75f, 1.15f, 1.5f, 0} : V4{1, 1, 1, 0}; f.draws.push_back({thingMesh(TM_HULL), body, tint});
    for (int j = 0; j < 6; j++) { const Machine::Foot& g = q.foot[j]; const float a = q.yaw + (j + .5f) * PI / 3, u = ease01(g.u); V3 foot = g.from + (g.to - g.from) * u; foot.y = g.u < 1 ? STEP_UP * std::sin(PI * g.u) : 0; const V3 out{std::sin(a), 0, std::cos(a)}, hip = V3{x, y + HIP_Y, z} + out * HIP_R, ankle = foot + V3{0, .15f, 0};
        const V3 d = ankle - hip; const float L = std::min(len(d), THIGH + SHIN - .02f), along = (L * L + THIGH * THIGH - SHIN * SHIN) / (2 * L), high = std::sqrt(std::max(0.f, THIGH * THIGH - along * along)); const V3 dir = norm(d); V3 bend = V3{0, 1, 0} + out * .55f; bend = norm(bend - dir * dot(bend, dir)); const V3 knee = hip + dir * along + bend * high;
        f.draws.push_back({thingMesh(TM_SHANK), limb(hip, knee, THICK * 1.25f), tint}); f.draws.push_back({thingMesh(TM_SHANK), limb(knee, ankle, THICK), tint}); f.draws.push_back({thingMesh(TM_FOOT), translate(foot) * rotY(a), tint}); }
    if (!q.wreck) { const float fl = .9f + .1f * std::sin(t * 9); f.lights.push_back({{x, y - .25f, z}, V3{.35f, 1.7f, 1.0f} * (fl * (.5f + .5f * up)), 4.6f, 0, false}); } }
}  // namespace sol
