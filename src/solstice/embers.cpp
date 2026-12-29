// embers.cpp — the burnt wood (start of chapter 3), and what the fire has woken there (the user's three ideas; their rules are in sim.cpp, "the burnt wood").
//
// The MATCH MEN stand by the road like posts. They keep away and throw fire; at the first touch they catch it themselves, and spend what is left of
// them (Enemy::fear) throwing themselves at Clare. The CATERPILLAR leaves flames behind it, and burning insects come out of them. The FLOATING HEADS
// spit, stop, and go on; some hang beside the road where no sword reaches, and are machines like the others (`trap spit X0 Z0 X1 Z1 EVERY AT TICKS`).
// Nothing here but the picture: fire is drawn where it hurts, and nowhere else, or nobody could tell what to leap over.
#include <algorithm>
#include <cmath>
#include "director.h"
#include "regions.h"
#include "sprite_index.h"
using namespace st;
namespace sol {
namespace {
const V4 FIRE{3.2f, 1.25f, .34f, 1}, SURE{1.7f, .74f, .20f, 0};
const V3 FIRELIGHT{3.6f, 1.35f, .40f};
const float MOUTH = 1.02f, JET_END = .42f, JET_GAP = .42f, JET_FLOW = 5.5f;   // a jet: from which height it leaves, to which it comes down; metres between two tongues, and per second
const float MITE_UP = .28f, HEAD_UP = 1.62f, HEAD_LOW = .62f;                 // how high an insect flies; the head of a match man, standing and thrown on the ground
const int GOES_OUT = 90, SPENT = 44;                                          // ticks: his last ones, and those a head takes to get its breath back

float i0(const Enemy& e) { return (e.hpMax * 7 + e.kind) * .5f; }
struct Fire {                                                                  // tongues of flame that stand up and look at the viewer
    Frame& f; V3 right; float t;
    Fire(Frame& f, float t) : f(f), right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}, t(t) {}
    void tongue(V3 foot, float s, float seed, float speed = 1.7f) { if (s < .03f) return; Fx e; e.c = foot + V3{0, s * .95f, 0}; e.u = right * (s * .62f); e.v = {0, s, 0}; e.kind = FX_FLAME; e.col = FIRE; e.par = {seed, 0, speed, 0}; f.fx.push_back(e); }
    void glow(V3 at, float s, V4 col) { Fx e; e.c = at; e.u = right * s; e.v = {0, s, 0}; e.kind = FX_GLOW; e.col = col; f.fx.push_back(e); }
    void light(V3 at, float k, float r) { f.lights.push_back({at, FIRELIGHT * k, r, .12f, false}); }
    void jet(float x, float z, float yaw, float L, float seed) {
        if (L < .1f) return; const V3 d{std::sin(yaw), 0, std::cos(yaw)}, a = V3{x, MOUTH, z} + d * .35f; const float run = std::fmod(t * JET_FLOW, JET_GAP);
        for (float u = run; u < L; u += JET_GAP) { const float q = u / JET_L, s = .20f + .30f * q; tongue({a.x + d.x * u, MOUTH + (JET_END - MOUTH) * std::min(1.f, q * 1.6f) - s * .8f, a.z + d.z * u}, s, seed + std::floor((t * JET_FLOW - u) / JET_GAP) * 2.7f, 2.4f); }
        glow(a, .42f, V4{2.8f, 1.5f, .5f, 0}); light(a + d * (L * .35f), 1, 4.f); light(a + d * (L * .85f), .9f, 4.f); }
};
}  // namespace

void emberClip(const Enemy& e, double now, Sprite& s, const char*& c, float& fps, float& age) {
    const float t = (float)now + e.x; if (e.kind == K_MATCH) {
        if (e.st == E_IDLE) { c = "post"; fps = 1; age = t; return; } if (e.st == E_STUN) { c = "down"; fps = -1; age = .5f; return; } if (e.fear <= 0) return;
        if (e.st == E_WIND) { c = "crouch"; fps = 1; } else if (e.st == E_STRIKE) { c = "dive"; fps = 1; s.pos.y += .22f * std::sin(3.14159f * std::min(1.f, e.t / (float)phaseLen(e))); } else if (e.st == E_RECOVER) { c = "down"; fps = -2 / std::max(.1f, phaseLen(e) / 60.f); age = e.t / 60.f; } else if (e.st == E_MOVE) { c = "wild"; fps = 13; age = t; } return; }
    if (e.kind == K_MITE) { c = "fly"; fps = 22; age = t; s.pos.y += MITE_UP + .10f * std::sin(t * 7); if (e.st == E_ENTER) s.pos.y -= .5f * (1 - std::min(1.f, e.t / 30.f)); if (e.st == E_DEAD) s.tint.w = clamp(1 - e.t / 14.f, 0, 1); return; }
    if (e.kind == K_GRUB) { if (e.st == E_HURT || e.st == E_STUN) { c = "hurt"; fps = 1; } else if (e.st != E_DEAD) { c = "run"; fps = e.fear > 0 ? 16 : 8; age = t; } return; }
    if (e.kind == K_LAMP && e.st == E_STRIKE) { c = "strike"; fps = 12; age = t; } }

bool Director::emberTrap(Frame& f, const Trap& q, float k) const {
    if (q.kind != TR_SPIT) return false; Fire F(f, (float)now); const float dx = q.x1 - q.x0, dz = q.z1 - q.z0, L = std::hypot(dx, dz), yaw = std::atan2(dx, dz), told = clamp(k / TRAP_LEAD, 0, 1), g = k - TRAP_LEAD;
    Sprite s; s.sheet = SH_LAMPION; s.pos = {q.x0, 0, q.z0}; s.yaw = yaw; s.scale = SHEETS[SH_LAMPION].scale; s.shadow = 1; const char* c = "idle"; float fps = 5, age = (float)now + q.x0 + q.z0;
    if (g < 0) { c = "windup"; fps = -2 / (TRAP_LEAD / 60.f * .8f); age = k / 60; } else if (g < q.v) { c = "strike"; fps = 12; } else if (g < q.v + SPENT) { c = "recover"; fps = 4; } s.anim = clipAnim(s.sheet, c, now, age, fps, &s.loop); f.sprites.push_back(s); F.light({q.x0, 1.2f, q.z0 + .4f}, g < 0 ? .35f + .5f * told : .3f, 3.2f);
    if (g < 0) { Fx e; e.c = {q.x0 + dx * .5f, .05f, q.z0 + dz * .5f}; e.u = V3{std::cos(yaw), 0, -std::sin(yaw)} * JET_R; e.v = V3{std::sin(yaw), 0, std::cos(yaw)} * (L * .5f); e.kind = FX_LINE; e.col = SURE * (.25f + .75f * told); e.par = {told, std::floor(L * 1.4f), 0, 0}; f.fx.push_back(e); }
    else if (g < q.v) F.jet(q.x0, q.z0, yaw, std::min(L, g * L / 8 + .3f), q.x0 * 3 + q.z0); return true; }

void Director::emberDraw(Frame& f) const {
    Fire F(f, (float)now); const float t = (float)now;
    int n = 0; for (const Soft<Haz>& h : B.h) if (h.on && h.kind == H_EMBER) {   // what the caterpillar has left behind: it burns, then it goes out
        const float k = clamp((EMBER_LIFE - h.t) / 10.f, 0, 1) * clamp(h.t / 35.f, 0, 1), sd = h.x * 5 + h.z * 3; for (int j = 0; j < 3; j++) { const float a = sd + j * 2.1f; F.tongue({h.x + std::sin(a) * .17f, 0, h.z + std::cos(a) * .17f}, (.30f + .09f * j) * k, sd + j * 1.9f); } if (n++ % 3 == 0) F.light({h.x, .6f, h.z + .2f}, .62f * k, 3.2f); }
    for (const Shot& s : B.s) if (s.on && s.kind == 4) { const float v = std::max(.001f, std::hypot(s.vx, s.vz)); const V3 c{s.x, .95f, s.z}, d{s.vx / v, 0, s.vz / v}; Fx e; e.c = c; e.u = F.right * .19f; e.v = {0, .19f, 0}; e.kind = FX_BALL; e.col = {3.0f, 1.0f, .18f, 1}; e.par = {t * 9, 0, 0, 0}; f.fx.push_back(e);
        for (int j = 0; j < 4; j++) F.tongue(c - d * (.10f + .17f * j) - V3{0, .20f, 0}, .36f - .06f * j, s.x + j * 2.3f, 2.6f); F.glow(c, .55f, V4{1.7f, .7f, .2f, 0}); F.light(c, .85f, 3.6f); }
    for (const SoftEnemy& e : B.e) if (e.on) {
        const V3 d{std::sin(e.yaw), 0, std::cos(e.yaw)};
        if (e.kind == K_MATCH && e.fear > 0 && e.st != E_DEAD) { const bool low = e.st == E_STRIKE || e.st == E_RECOVER, bent = e.st == E_WIND; const float k = clamp(e.fear / (float)GOES_OUT, .25f, 1), y = low ? HEAD_LOW : bent ? 1.1f : HEAD_UP; const V3 at = V3{e.x, y, e.z} + d * (low ? .62f : bent ? .30f : .16f);
            for (int j = 0; j < 5; j++) { const float a = j * 1.257f + .4f; F.tongue(at + F.right * (std::sin(a) * .15f) + V3{0, -.16f + .06f * (j & 1), 0} - d * (.09f * (j % 3)), (.52f - .06f * (j % 3)) * k, e.nth + j * 2.9f + i0(e), 2.f); } F.tongue(V3{e.x, low ? .1f : y - .75f, e.z}, .36f * k, 7 + i0(e), 2.f); F.light(at + V3{0, .2f, .2f}, 1.1f * k, 5.f); }
        if (e.kind == K_MATCH && !e.fear && e.st == E_WIND) { const float k = e.t / (float)phaseLen(e); F.tongue({e.x - d.z * .30f - d.x * .1f, 1.42f, e.z + d.x * .30f - d.z * .1f}, .34f * k, e.x, 2.f); F.light({e.x, 1.6f, e.z}, .8f * k, 3.4f); }
        if (e.kind == K_MITE && e.st != E_DEAD) { const V3 at{e.x, MITE_UP + .72f, e.z}; F.tongue(at - d * .22f - V3{0, .18f, 0}, .26f, e.x * 3, 2.6f); F.light(at, .45f, 2.4f); }
        if (e.kind == K_LAMP) { F.light({e.x + d.x * .5f, 1.2f, e.z + d.z * .5f + .3f}, e.st == E_DEAD ? .3f * clamp(1 - e.t / 40.f, 0, 1) : e.st == E_WIND ? .5f + .6f * e.t / phaseLen(e) : e.st == E_RECOVER ? .22f : .5f, 3.6f); F.jet(e.x, e.z, e.yaw, jetAt(e), e.x); }
        if (e.kind == K_GRUB) { F.light({e.x, .9f, e.z + .3f}, e.st == E_DEAD ? .3f : .8f, 3.6f); const int left = e.st == E_DEAD ? 2 : rings(e); float px = e.x, pz = e.z;
            for (int k = 0; k < left; k++) { Sprite s; s.sheet = SH_GRUB; s.pos = {B.wx[k], 0, B.wz[k]}; s.yaw = std::atan2(px - B.wx[k], pz - B.wz[k]); s.scale = SHEETS[SH_GRUB].scale * (1.02f - .045f * k); s.shadow = 1; px = B.wx[k]; pz = B.wz[k]; if (e.st == E_DEAD) { s.anim = clipAnim(s.sheet, "ringdie", now, e.t / 60.f, -5, &s.loop); s.tint.w = clamp(1 - (e.t - 20) / 45.f, 0, 1); } else s.anim = clipAnim(s.sheet, "ring", now, t - k * .10f + 9, e.fear > 0 ? 16.f : 8.f, &s.loop); s.flash = e.flash > 0 ? .4f * std::min(1.f, e.flash / 10.f) : 0; f.sprites.push_back(s); }
            if (left) F.light({B.wx[left - 1], .7f, B.wz[left - 1] + .3f}, .7f, 3.2f); } }
    }

void Director::emberEv(const Ev& e, V3 p, float pan) {
    const float near = clamp(1.35f - std::hypot(e.x - w.p.x, e.z - w.p.z) / 11, 0, 1);
    if (e.k == EV_FLARE) { synthSfx(SFX_FLAME, 1.3f, pan, .8f); synthSfx(SFX_SHRIEK, .16f, pan, .6f); lands.push_back({p + V3{0, 1.4f, 0}, 0, now, true, 0}); shake = std::max(shake, .4f); hitstop = 5; burst(p + V3{0, 1.4f, 0}, 34, {3.2f, 1.3f, .35f, 0}, 3.4f, 0, 3.4f); return; }
    if (e.k == EV_HATCH) { synthSfx(SFX_FLAME, .4f * near, pan, 1.9f); burst(p + V3{0, .4f, 0}, 9, {3.f, 1.4f, .4f, 0}, 1.6f, 0, 2.4f); return; }
    if (e.k == EV_SHOOT) { synthSfx(SFX_FLAME, .7f * near, pan, 1.4f); return; }
    synthSfx(SFX_FLAME, (e.a == K_LAMP ? 1.1f : .8f) * near, pan, e.a == K_LAMP ? .9f : 1.3f); if (e.a == K_MATCH) synthSfx(SFX_SWING, .5f * near, pan, .8f); }
}  // namespace sol
