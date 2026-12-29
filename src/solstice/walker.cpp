// walker.cpp — the machine of Dr. Mad (chapter 8), as it is shown (the user's idea).
//
// It has six legs. High on them the Doctor strolls round the room and nothing reaches him; it has to sit down before he can
// cast. Where it is, and whether it stands, is the World's (doctor() in sim.cpp: Enemy::evade counts the ticks it takes to
// get up). Everything here is only drawn: each foot stays where it was put until the belly has gone too far from it, and
// two neighbours are never in the air together. Command: `walker X Z YAW` (it waits there, empty; `walker X Z YAW high`: up on its legs), `walker falls`, `walker off`.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "director.h"
#include "regions.h"
#include "waits.h"
using namespace st;
namespace sol {
M4 limb(V3 a, V3 b, float r);   // dungeon.cpp
namespace {
const float HIP_R = .78f, HIP_Y = .20f, THIGH = 1.62f, SHIN = 1.86f, THICK = .085f, FEET_UP = 1.72f, FEET_SAT = 1.58f;   // where the legs begin, the two halves of one, how far from the middle the feet are when it stands, when it sits
const float STRAYS = .62f, LEADS = .22f, STEP_T = .17f, STEP_UP = .50f, HURRY = 1.9f;   // how far a foot may be left behind; it is put down where the belly will be in so many seconds; how long a step lasts, how high it goes; strides
const int CRYSTALS = 13; const float ICE_SHUTS = 9, ZAP_T = 1.9f;   // the ice round his machine: how many pieces, in how many ticks; seconds: how long his lightning runs over Desiris
const float BOLT_SEEN = 26, BOLT_STAYS = 15;   // ticks: how long before it strikes sparks run along its way, how long it stays afterwards
const int KEEN_ENDS = 62, KEEN_FALL = 46; const float KEEN_SAFE = 1.6f;   // the camera is back up so many ticks before he breaks the ice; how long it stays down when she falls; no danger nearer than that
const int SWEATS = 7, ALARM = 14; const float CRY_GAP = 2.6f, PANIC_SHAKE = .055f;   // when he panics: ticks between two drops, between two rings of his alarm; seconds between two cries; how much his machine struggles
const float WRECK_FALLS = .045f, WRECK_TILT = .30f, DT = 1.f / HZ;
float ease01(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
V3 homeOf(const Machine& q, int j, float up) { const float a = q.yaw + (j + .5f) * PI / 3, r = FEET_SAT + (FEET_UP - FEET_SAT) * up; return {q.x + std::sin(a) * r, 0, q.z + std::cos(a) * r}; }
}  // namespace

float walkerY(float evade) { return WALKER_SAT + (WALKER_UP - WALKER_SAT) * ease01(evade / STAND_T); }

bool Director::walkerCmd(const Cmd& c) {
    if (!c.a.empty() && c.a[0] == "falls") { crab.high = false; crab.wreck = true; synthSfx(SFX_CLANG, 1, 0, .45f); synthSfx(SFX_SHATTER, .7f, 0, .6f); burst({crab.x, 1.6f, crab.z}, 40, {2.4f, 1.6f, .5f, 0}, 4, 0, 3); return true; }
    crab = Machine(); if (c.a.empty() || c.a[0] == "off") return true; auto n = [&](size_t i) { return i < c.a.size() ? (float)atof(c.a[i].c_str()) : 0.f; };
    crab.on = true; crab.x = n(0); crab.z = n(1); crab.yaw = n(2) * PI / 180; for (int j = 0; j < 6; j++) crab.foot[j].to = crab.foot[j].from = homeOf(crab, j, c.a.size() > 3 ? 1.f : 0.f); if (c.a.size() > 3) { crab.high = crab.staged = true; crab.up = 1; } return true; }

// The ice of Desiris is what beats him, and he knows it: he shouts, waves his arms, strikes every button, sweats; his alarm rings.
void Director::cries(V3 at) {
    synthSfx(SFX_CLANG, .6f, 0, 1.9f); burst(at + V3{0, 1.6f, 0}, 16, {.7f, 1.5f, 2.2f, 0}, 2.8f, 0, 2.4f); if (now - criedAt < CRY_GAP || helds.empty()) return; criedAt = now; bark(cmds[helds[heldsUsed++ % helds.size()]]); }

void Director::walkerTick() {
    Machine& q = crab; const Enemy* m = nullptr; for (const Enemy& e : w.e) if (e.on && e.kind == K_MAD && !q.staged) m = &e; if (!m && !q.on) return;
    if (m && !q.on) { q.on = true; q.x = m->x; q.z = m->z; for (int j = 0; j < 6; j++) q.foot[j].to = q.foot[j].from = homeOf(q, j, 0); }
    if (m) { const float k = .12f; q.vx += ((m->x - q.x) / DT - q.vx) * k; q.vz += ((m->z - q.z) / DT - q.vz) * k; q.x = m->x; q.z = m->z; q.up = m->evade / (float)STAND_T; if (m->st == E_DEAD) q.wreck = true; float want = q.yaw; if (std::hypot(q.vx, q.vz) > .6f) want = std::atan2(q.vx, q.vz); q.yaw += std::remainder(want - q.yaw, 2 * PI) * .05f; } else { q.vx = q.vz = 0; if (!q.high && q.up > 0) { q.up = std::max(0.f, q.up - (q.wreck ? WRECK_FALLS : .1f)); if (q.up <= 0 && q.wreck) { synthSfx(SFX_SLAM, 1.1f, 0, .55f); shake = std::max(shake, .9f); burst({q.x, .3f, q.z}, 44, {.9f, .8f, .6f, .3f}, 4, 0, 2.4f); } } }
    if (q.wreck) q.tilt += (1 - q.tilt) * .06f;
    if (m && m->st != E_DEAD && panics(*m)) { const int k = (int)(now * HZ); const V3 head{m->x, walkerY(m->evade) + WALKER_SEAT + 1.45f, m->z}; if (k % SWEATS == 0) burst(head, 3, {.8f, 1.5f, 2.f, .4f}, 2.6f, 0, 1.6f); if (k % ALARM == 0) { synthSfx(SFX_BELL, .30f, 0, k / ALARM & 1 ? 1.5f : 2.f); burst({m->x + .5f * std::sin(k * 1.7f), head.y - 1.1f, m->z + .5f * std::cos(k * 1.7f)}, 5, {2.6f, 1.2f, .3f, 0}, 2.4f, 0, 2); } }
    const float quick = std::hypot(q.vx, q.vz) > 5 ? HURRY : 1; for (int j = 0; j < 6; j++) { Machine::Foot& f = q.foot[j]; if (f.u < 1) { f.u += DT * quick / STEP_T; if (f.u >= 1) { f.u = 1; f.from = f.to; const float pan = clamp((f.to.x - w.p.x) / 8, -1, 1); synthSfx(SFX_CLANG, .055f, pan, .55f + .05f * j); synthSfx(SFX_STEP, .22f, pan, .6f); burst(f.to + V3{0, .05f, 0}, 2, {.7f, .7f, .6f, .3f}, .8f, 0, .8f); } }
        else { if (q.wreck || w.p.st == P_DEAD || q.foot[(j + 1) % 6].u < 1 || q.foot[(j + 5) % 6].u < 1) continue; const V3 h = homeOf(q, j, q.up); if (len(h - f.to) < STRAYS) continue; f.from = f.to; f.to = h + V3{q.vx, 0, q.vz} * LEADS; f.u = 0; } } }

void Director::drawWalker(Frame& f) {
    const Machine& q = crab; if (!q.on) return; const float t = (float)now; float x = q.x, z = q.z, ev = q.up * STAND_T; bool held = false; if (!q.staged) for (const SoftEnemy& e : B.e) if (e.on && e.kind == K_MAD) { x = e.x; z = e.z; ev = e.evade; held = e.st == E_STUN; }
    const float up = clamp(ev / STAND_T, 0, 1), y = walkerY(ev) + .035f * std::sin(t * 3.1f) * (q.wreck ? 0 : 1) - .14f * q.tilt, lean = WRECK_TILT * q.tilt; const M4 body = translate({x, y, z}) * rotY(q.yaw) * rotZ(lean + (held || w.bitten ? PANIC_SHAKE * std::sin(t * 43) * (.6f + .4f * std::sin(t * 5)) : 0)) * rotX(clamp(std::hypot(q.vx, q.vz) * .018f, 0, .12f));
    const V4 tint = held ? V4{.75f, 1.15f, 1.5f, 0} : V4{1, 1, 1, 0}; f.draws.push_back({thingMesh(TM_HULL), body, tint});
    for (int j = 0; j < 6; j++) { const Machine::Foot& g = q.foot[j]; const float a = q.yaw + (j + .5f) * PI / 3, u = ease01(g.u); V3 foot = g.from + (g.to - g.from) * u; foot.y = g.u < 1 ? STEP_UP * std::sin(PI * g.u) : 0; const V3 out{std::sin(a), 0, std::cos(a)}, hip = V3{x, y + HIP_Y, z} + out * HIP_R, ankle = foot + V3{0, .15f, 0};
        const V3 d = ankle - hip; const float L = std::min(len(d), THIGH + SHIN - .02f), along = (L * L + THIGH * THIGH - SHIN * SHIN) / (2 * L), high = std::sqrt(std::max(0.f, THIGH * THIGH - along * along)); const V3 dir = norm(d); V3 bend = V3{0, 1, 0} + out * .55f; bend = norm(bend - dir * dot(bend, dir)); const V3 knee = hip + dir * along + bend * high;
        f.draws.push_back({thingMesh(TM_SHANK), limb(hip, knee, THICK * 1.25f), tint}); f.draws.push_back({thingMesh(TM_SHANK), limb(knee, ankle, THICK), tint}); f.draws.push_back({thingMesh(TM_FOOT), translate(foot) * rotY(a), tint}); }
    const float bitten = held ? 0 : std::min(1.f, w.bitten / 3.f);   // each time it bites, more of it stays on his machine
    if ((held || bitten > 0) && !q.wreck) for (const SoftEnemy& e : B.e) if (e.on && e.kind == K_MAD) {   // the ice of Desiris has shut on it: it stands all round, and trembles before it breaks
        const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}, up1{0, 1, 0}; const float was = std::min(1.f, w.bitten / 3.f) * .5f, grown = held ? was + (1 - was) * ease01(e.t / ICE_SHUTS) : bitten * .5f, sick = !held ? 1 : clamp((e.t - (FROZEN - KEEN_ENDS)) / (float)KEEN_ENDS, 0, 1);
        for (int j = 0; j < CRYSTALS; j++) { const float a = j * 2.39996f, r = .95f + .75f * (j % 3) / 2.f, high = (1.0f + .75f * (j * 5 % 7) / 7.f) * grown, tip = .30f * std::sin(a * 3) + .05f * sick * std::sin(t * 47 + j); Fx c; c.c = {x + std::sin(a) * r, high * .5f, z + std::cos(a) * r}; c.v = (up1 * std::cos(tip) + right * std::sin(tip)) * (high * .62f); c.u = (right * std::cos(tip) - up1 * std::sin(tip)) * (.21f + .05f * (j % 2)); c.kind = FX_STONE; c.col = V4{.62f, 1.15f, 1.7f, .80f}; c.par = {tip, 0, 0, 0}; f.fx.push_back(c); }
        Fx g; g.c = {x, 1.0f, z}; g.u = right * 2.4f; g.v = up1 * 2.0f; g.kind = FX_GLOW; g.col = V4{.16f, .42f, .80f, 0} * grown; f.fx.push_back(g); f.lights.push_back({{x, 1.2f, z}, V3{.5f, 1.3f, 2.3f} * grown, 5.5f, 0, false}); }
    if ((held || w.bitten) && !q.wreck) { const float on = std::sin(t * PI * HZ / ALARM) > 0 ? 1.f : .15f; f.lights.push_back({{x, y + 1.2f, z}, V3{2.6f, .28f, .12f} * on, 5.f, 0, false}); Fx g; g.c = {x, y + .9f, z}; g.u = V3{std::cos(f.camYaw), 0, -std::sin(f.camYaw)} * .8f; g.v = V3{0, .8f, 0}; g.kind = FX_GLOW; g.col = V4{1.5f, .15f, .06f, 0} * on; f.fx.push_back(g); }   // his alarm
    if (!q.wreck) { const float fl = .9f + .1f * std::sin(t * 9); f.lights.push_back({{x, y - .25f, z}, V3{.35f, 1.7f, 1.0f} * (fl * (.5f + .5f * up)), 4.6f, 0, false}); } }

// He is held by the ice, or she has just been thrown: the camera comes down. Not while something is about to fall on Clare: then the ground must be read.
float Director::keen() const {
    if (mode != M_PLAY || waitFor != W_FIGHT || show.on || lowDuels) return 0; float k = 0; for (const Enemy& e : w.e) if (e.on) { if (e.kind == K_MAD && e.st == E_STUN && e.t < FROZEN - KEEN_ENDS) k = 1; if (e.friendly() && e.st == E_HURT && e.t < KEEN_FALL) for (const Enemy& m : w.e) if (m.on && m.kind == K_MAD) k = std::max(k, .8f); }
    for (const Haz& h : w.h) if (h.on && h.kind != H_FROST && h.t > 0 && std::hypot(h.x - w.p.x, h.z - w.p.z) < h.r + KEEN_SAFE) k = 0; return k; }

// The lightning that runs out along the ground when he strikes his red button: a thin line of sparks first, then the whole bolt, knot after knot.
void Director::drawBolts(Frame& f) {
    const float t = (float)now, jump = std::floor(t * 24); auto wild = [&](float a) { const float v = std::sin(a * 127.1f + jump * 3.7f) * 43758.5f; return (v - std::floor(v)) * 2 - 1; };
    auto line = [&](V3 a, V3 b, float wide, V4 col) { const V3 d = b - a, eye = norm(f.eye - (a + b) * .5f), side = norm(cross(d, eye)); Fx e; e.c = (a + b) * .5f; e.u = side * wide; e.v = d * .5f; e.kind = FX_THREAD; e.col = col; f.fx.push_back(e); };
    if (const float z0 = (float)(now - zapped) / ZAP_T; z0 >= 0 && z0 < 1) for (const SoftEnemy& e : B.e) if (e.on && e.kind == K_DESIRIS) {   // it runs over her long after it has struck
        for (int q = 0; q < 6; q++) { V3 a{e.x + .7f * wild(q * 1.7f), .1f + .5f * std::fabs(wild(q * 2.9f)), e.z + .5f * wild(q * 4.1f)}; for (int s = 0; s < 3; s++) { const V3 b = a + V3{.38f * wild(q * 5.3f + s), .30f * wild(q * 7.7f + s) + .05f, .30f * wild(q * 9.1f + s)}; line(a, b, .035f, V4{.6f, 2.8f, 1.6f, 0} * (1 - z0)); line(a, b, .012f, V4{2.6f, 3, 2.8f, 0} * (1 - z0)); a = b; } }
        f.lights.push_back({{e.x, .7f, e.z}, V3{.5f, 2.4f, 1.3f} * (1 - z0), 4, 0, false}); }
    if (w.grand != K_MAD) return;
    for (const Soft<Haz>& h : B.h) if (h.on && h.kind == H_FLASK && h.t < BOLT_SEEN && h.t > -BOLT_STAYS) { const float dx = h.x - w.grandX, dz = h.z - w.grandZ, d = std::hypot(dx, dz); if (d < .5f) continue; const bool now0 = h.t <= 0; const float k = now0 ? 1 + h.t / BOLT_STAYS : .30f * (1 - h.t / BOLT_SEEN), L = std::min(d, 1.5f), ux = dx / d, uz = dz / d; const V4 col = V4{.5f, 2.6f, 1.4f, 0} * k;
        V3 a{h.x - ux * L, .22f, h.z - uz * L}; for (int q = 1; q <= 5; q++) { const float u = q / 5.f, j = q == 5 ? 0 : (now0 ? .34f : .12f) * wild(h.x * 3 + h.z * 7 + q); V3 b{h.x - ux * L * (1 - u) + uz * j, .22f + (now0 ? .30f * std::fabs(wild(h.x + q * 5)) : 0), h.z - uz * L * (1 - u) - ux * j}; line(a, b, now0 ? .085f : .03f, col); if (now0) line(a, b, .03f, V4{2.6f, 3.f, 2.8f, 0} * k); a = b; }
        if (now0) { const V3 up{h.x + .3f * wild(h.x), 1.5f * k + .2f, h.z + .3f * wild(h.z)}; line({h.x, .1f, h.z}, up, .05f, col); if (h.t > -4) f.lights.push_back({{h.x, .8f, h.z}, V3{.5f, 2.4f, 1.3f} * k, 3.2f, 0, false}); } } }
}  // namespace sol
