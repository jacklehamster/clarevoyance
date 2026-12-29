// duel.cpp — the fights seen from near the ground, looking up at whoever is in front of Clare.
//
// Only the picture changes: the fight itself (sim.cpp) is the same to the last tick.
//   - the camera keeps the way it is turned, goes down to the height of a belt and stands behind the nearest fighter;
//   - when a spell is laid on the ground it draws back and rises, until its whole pattern can be read;
//   - a great one who begins a spell is seen closer for a moment; then the camera draws back, and there is time to answer;
//   - a blow that Clare lands throws the body backwards, it bounces, and the camera rises above her;
//   - a blow that she takes throws her back, and the camera draws back with her.
#include <algorithm>
#include <cmath>
#include "director.h"
#include "waits.h"
using namespace st;
namespace sol {
namespace {
const float STEP = 1.f / HZ;
const float EYE_H = .85f, AIM_H = 1.30f, FOV = .80f;                 // the eye, what it looks at, how wide it sees
const float NEAR_D = 3.7f, SPREAD = .58f;                            // metres behind the nearest fighter; more when they stand far apart
const float WIDE_EYE = 5.4f, WIDE_BACK = 3.6f, WIDE_AIM = -.55f;     // a spell: how much higher, farther back, lower the look
const float HIT_BACK = 1.9f, HIT_UP = .35f;                          // she is struck
const float TOP_EYE = 2.7f, TOP_BACK = .9f, TOP_AIM = -.75f, TOP_T = 1.15f;   // she strikes: the camera rises over her for that long
const float ZOOM_IN = 1.5f, ZOOM_TO = .5f, ZOOM_FOV = -.17f, ZOOM_EYE = -.28f, ZOOM_PART = .42f, IN_SIGHT = .74f; const int ZOOM_MAX = 24;   // the beginning of a spell: nearer, towards the caster, narrower, lower; for that part of the gesture, and never longer; Clare stays within that part of the picture
const float FIELD = 11;                                              // who is farther than that is not in the picture yet
const float THROW_T = .70f, THROW_FAR = 1.25f, THROW_H = .62f, FALL_FAR = 2.6f, FALL_H = 1.0f, LANDS = .60f, BOUNCE = .34f;   // thrown back, and for the last time; when the body first touches the ground, and how high it bounces
const float SHE_H = .42f, THIN = .3f;
const float SKY_H = 9, SKY_TOP = 4.2f, NEEDLE = .16f;                // where the threads of danger hang from, how high their needles are at first
const int   HEAVY_BLOW = 2;                                          // knots
}

// What has just happened, read from the fight.
void Director::duelTick() {
    const bool on = lowDuels && mode == M_PLAY && waitFor == W_FIGHT && !w.chase && !show.on; duelK = clamp(duelK + (on ? 1.6f : -2.2f) * STEP, 0, 1);
    float ask = 0; if (w.grand) ask = 1; for (const Soft<Haz>& h : B.h) if (h.on && h.kind != H_HOLE && h.kind != H_FROST && h.t > -8) ask = std::max(ask, h.kind == H_FIST ? .12f : .38f);
    duelWide += (ask - duelWide) * std::min(1.f, (ask > duelWide ? 4.2f : 1.5f) * STEP); duelHit = std::max(0.f, duelHit - STEP * 1.25f);
    if (w.hurtsTaken > duelHurts && on) duelHit = 1; duelHurts = w.hurtsTaken; duelTop = std::max(0.f, duelTop - STEP / TOP_T);
    bool spell = false; for (const Enemy& e : w.e) if (on && e.on && !e.lie && !e.hidden && !e.friendly() && !e.carried() && e.st == E_WIND && e.kind >= K_HIRI && e.kind != K_SEAM && e.kind != K_SPIROLO && e.t < std::min(ZOOM_MAX, (int)(phaseLen(e) * ZOOM_PART))) { spell = true; duelCast = {e.x, 0, e.z}; }
    duelZoom += ((spell ? 1.f : 0.f) - duelZoom) * std::min(1.f, (spell ? 9.f : 5.f) * STEP);
    for (int i = 0; i < MAX_E; i++) { const Enemy& e = w.e[i]; const int hp = e.on && !e.lie ? e.hp : 0; const bool fell = e.st == E_DEAD || (w.truce && e.st == E_STUN);
        const bool great = e.kind >= K_HIRI && e.kind != K_SEAM, free = now - duelThrown[i].at > THROW_T * 2;
        if (e.on && !e.lie && duelHp[i] > 0 && on && hp < duelHp[i] && (fell || (free && (great || duelHp[i] - hp >= HEAVY_BLOW)))) { float dx = e.x - w.p.x, dz = e.z - w.p.z, d = std::hypot(dx, dz); if (d < .05f) { dx = -e.dx; dz = -e.dz; d = 1; } duelThrown[i] = {dx / d, dz / d, now, e.st == E_DEAD}; duelTop = 1; duelFell = {e.x + dx / d * THROW_FAR, 0, e.z + dz / d * THROW_FAR}; }
        duelHp[i] = hp; } }

// Where that body is drawn, against where it stands. It comes back to its feet at the right place; the dead stay where they fell.
V3 Director::thrown(int i) const {
    const Thrown& t = duelThrown[i]; const float u = (float)(now - t.at) / THROW_T; if (!lowDuels || t.at < 0 || u < 0) return {0, 0, 0};
    const float out = 1 - (1 - std::min(u, 1.f)) * (1 - std::min(u, 1.f)), up = u < LANDS ? std::sin(u / LANDS * PI) : u < 1 ? BOUNCE * std::sin((u - LANDS) / (1 - LANDS) * PI) : 0; if (t.last) return V3{t.dx * FALL_FAR * out, FALL_H * up, t.dz * FALL_FAR * out};
    const float back = u < 1 ? 1 : std::max(0.f, 2 - u); return V3{t.dx * THROW_FAR * out * back, THROW_H * up, t.dz * THROW_FAR * out * back}; }
float Director::sheFlies(const Player& p) const { return lowDuels && duelK > 0 && p.st == P_HURT ? SHE_H * std::sin(PI * clamp(p.t / 18.f, 0, 1)) * duelK : 0; }

void Director::duelLook(Frame& f) {
    if (duelK <= .001f || show.on) return; const float s = std::sin(f.camYaw), c = std::cos(f.camYaw), k = smooth(duelK); const Player& p = w.p;
    auto side = [&](float x, float z) { return x * c - z * s; }; auto near = [&](float x, float z) { return x * s + z * c; };
    float x0 = side(p.x, p.z), x1 = x0, n1 = near(p.x, p.z), n0 = n1; const float me = x0;
    for (int i = 0; i < MAX_E; i++) { const Enemy& e = w.e[i]; if (!e.on || e.st == E_DEAD || e.unseen() || e.carried() || std::hypot(e.x - p.x, e.z - p.z) > FIELD) continue; const float a = side(e.x, e.z), b = near(e.x, e.z); x0 = std::min(x0, a); x1 = std::max(x1, a); n0 = std::min(n0, b); n1 = std::max(n1, b); }
    const float hit = smooth(clamp(duelHit, 0, 1)), top = smooth(clamp(duelTop * 2.2f, 0, 1)) * smooth(clamp(duelTop * 4, 0, 1)), zoom = smooth(duelZoom) * (1 - top), wide = duelWide * (1 - zoom); float mid = (x0 + x1) * .5f * .7f + me * .3f, front = n1;
    mid += (side(duelCast.x, duelCast.z) - mid) * ZOOM_TO * zoom + (side(duelFell.x, duelFell.z) - mid) * .35f * top;
    if (duelEase <= 0) { duelMid = mid; duelFront = front; duelSpan = x1 - x0; } const float q = duelEase <= 0 ? 1 : std::min(1.f, 3.4f * STEP); duelEase = 1;
    duelMid += (mid - duelMid) * q; duelFront += (front - duelFront) * q; duelSpan += (x1 - x0 - duelSpan) * q; const float back = std::max(2.6f, NEAR_D + SPREAD * duelSpan + WIDE_BACK * wide + HIT_BACK * hit + TOP_BACK * top - ZOOM_IN * zoom), fov = FOV + ZOOM_FOV * zoom;
    const float half = std::tan(fov * .5f) * (16.f / 9) * (duelFront + back - near(p.x, p.z)) * IN_SIGHT, view = clamp(duelMid, me - half, me + half);   // she is always in the picture
    const float js = std::sin(f.time * 71) * shake * .05f, ju = std::sin(f.time * 87 + 1) * shake * .05f; auto world = [&](float a, float b, float y) { return V3{a * c + b * s, y, -a * s + b * c}; };
    const V3 eye = world(view + js, duelFront + back, EYE_H + WIDE_EYE * wide + HIT_UP * hit + TOP_EYE * top + ZOOM_EYE * zoom), at = world(view + js, duelFront - 1.2f, AIM_H + WIDE_AIM * wide + TOP_AIM * top + ju);
    f.eye = f.eye + (eye - f.eye) * k; f.at = f.at + (at - f.at) * k; f.fovY += (fov - f.fovY) * k; f.post.focus += (duelFront + back - (n1 + near(p.x, p.z)) * .5f - f.post.focus) * k; f.gauze = true; }

// Seen from down here a circle on the ground is a line: danger is read in the sky. Gold threads come down
// all round the place that will be struck, and the blow falls when their needles touch the ground.
void Director::duelSky(Frame& f) const {
    if (duelK <= .001f || mode != M_PLAY) return; const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}; const Player& p = w.p; const float a0 = duelK; int many = 0; for (const Soft<Haz>& h : B.h) many += h.on && h.t > 0 && h.kind != H_HOLE && h.kind != H_FROST; const float veil = 1.f / (1 + .22f * many);   // many pillars together must not blind
    auto hang = [&](float x, float z, float tip, V4 col, float thin) { Fx e; const float h = (SKY_H - tip) * .5f; e.c = {x, tip + h, z}; e.u = right * (thin * .5f); e.v = {0, h, 0}; e.kind = FX_THREAD; e.col = col; f.fx.push_back(e); Fx n; n.c = {x, tip + NEEDLE, z}; n.u = right * (thin * 1.6f); n.v = {0, NEEDLE, 0}; n.kind = FX_SHARD; n.col = col * 1.5f; f.fx.push_back(n); };
    auto pillar = [&](float x, float z, float r, float k, bool hers) { const V4 col = hers ? V4{2.6f, .62f, .22f, 0} : V4{1.75f, .85f, .26f, 0}; Fx e; e.c = {x, SKY_H * .5f, z}; e.u = right * r; e.v = {0, SKY_H * .5f, 0}; e.kind = FX_BEAM; e.col = col * ((.05f + .22f * k * k) * a0 * veil * (hers ? 1.5f : 1)); e.par = {.35f, .1f, 0, 0}; f.fx.push_back(e);
        const int n = std::max(5, (int)(r * 5)); const float tip = SKY_TOP * std::pow(1 - k, 1.25f); for (int q = 0; q < n; q++) { const float an = q * 2 * PI / n + x; hang(x + std::sin(an) * r, z + std::cos(an) * r, tip, col * ((.35f + .65f * k) * a0), .03f); } };
    for (const Soft<Haz>& h : B.h) if (h.on && h.t > 0 && h.kind != H_HOLE && h.kind != H_FROST && h.kind != H_THREAD && h.kind != H_RING && h.kind != H_BLADE) { const float T = h.kind == H_NEEDLE ? 75.f : h.kind == H_HAND ? 72.f : h.kind == H_FIST ? 49.f : 58.f; pillar(h.x, h.z, h.r, 1 - clamp(h.t / T, 0, 1), std::hypot(p.x - h.x, p.z - h.z) < h.r + .3f); }
    for (const Soft<Cut>& c : B.c) if (c.on && c.foe && c.t > 0) pillar(c.x, c.z, .95f, 1 - clamp(c.t / (float)HORIZON, 0, 1), std::hypot(p.x - c.x, p.z - c.z) < 1.25f);
    for (const Blow& b : vis.blows) if ((b.in <= 40 || (b.kind & 16)) && !(b.kind & 8)) {
        if (b.r < THIN) {   // a needle of ice, an arrow: one thread, where it passes nearest to her
            const float dx = std::sin(b.yaw), dz = std::cos(b.yaw), d = clamp((p.x - b.x) * dx + (p.z - b.z) * dz, .5f, b.len), x = b.x + dx * d, z = b.z + dz * d; if (std::hypot(p.x - x, p.z - z) < 1.3f) hang(x, z, SKY_TOP * std::pow((b.in - B.k) / (float)HORIZON, 1.25f), V4{2.4f, .75f, .20f, 0} * a0, .034f); continue; }
        const float k = 1 - (b.in - B.k) / (float)HORIZON, tip = SKY_TOP * std::pow(1 - k, 1.25f), dx = std::sin(b.yaw), dz = std::cos(b.yaw); for (float d = .8f; d < b.len; d += 1.1f) for (int q = -1; q <= 1; q += 2) hang(b.x + dx * d + dz * b.r * q, b.z + dz * d - dx * b.r * q, tip, V4{1.7f, .72f, .20f, 0} * (k * a0), .022f); } }
}  // namespace sol
