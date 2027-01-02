// strays.cpp — soldiers of another kind, as they are shown (their rules are in sim.cpp, "the strays"). The user asked for enemies that fly, that are
// invisible, that are somewhere else all of a sudden; and for places with many archers.
//
//   spawn kite X Z      a kite of patched cloth: it turns round Clare out of reach, dives along a line, and its beak stays in the ground. It has no sheet: a mesh, as the dragon
//   spawn veil X Z      an empty sheet with nobody under it. One does not see him, one sees where he will be one second from now: Clare's gift, and nothing else, shows him
//   spawn needle X Z    a needle as tall as a man: it goes into the cloth, a red stitch runs to the circle where it comes out again
//   rank X0 Z0 X1 Z1 N YAW    N archers in a line, who look towards YAW (degrees) and loose by halves, one half after the other
// Nothing is foreseen of the kite nor of the needle but what hurts (one line, one circle): no ghost of them.
#include <algorithm>
#include <cmath>
#include "../stage/build.h"
#include "director.h"
#include "sprite_index.h"
using namespace st;
namespace sol {
namespace {
enum { K_BODY, K_WING, K_TAIL, K_BOW, K_PARTS };
const int TAIL_BITS = 9; const float TAIL_L = .26f, KITE_COMES = 7.5f, KITE_K = 1.15f, UNDER = -2.15f, POPS = .30f;      // the tail; from how high it comes; its size; how deep the needle goes; how far it jumps out
const V4 RED{2.6f, .30f, .38f, 0};
float sm(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
Mat cloth(uint32_t c, float e = .10f) { return {hex(c), M_CLOTH, e, 0, 0}; }
Mat plain(uint32_t c, float e = .05f) { return {hex(c), M_PLAIN, e, 0, 0}; }
M4 frame(V3 x, V3 y, V3 z, V3 o) { M4 m; m.m[0] = x.x; m.m[1] = x.y; m.m[2] = x.z; m.m[4] = y.x; m.m[5] = y.y; m.m[6] = y.z; m.m[8] = z.x; m.m[9] = z.y; m.m[10] = z.z; m.m[12] = o.x; m.m[13] = o.y; m.m[14] = o.z; return m; }
// Forward is +z, its right wing goes towards +x.
int part(int which) {
    static int M[K_PARTS]; static bool ready = false; if (!ready) { ready = true; std::fill(M, M + K_PARTS, -1); } if (M[which] >= 0) return M[which]; Builder b; const Mat seam = plain(0xe8dcc0, .30f), cane = plain(0x8a6038, .08f), steel = plain(0xaab4c8, .18f);
    auto both = [&](V3 p, V3 q, V3 r, const Mat& m) { b.tri(p, q, r, m); b.tri(p, r, q, m); };
    switch (which) {
    case K_BODY: { const V3 nose{0, 0, .62f}, l{-.24f, .02f, .05f}, r{.24f, .02f, .05f}, tail{0, 0, -.72f}, top{0, .17f, .12f}, low{0, -.12f, .10f}; const Mat c1 = cloth(0x8c2438, .16f), c2 = cloth(0x6a1a30, .12f), c3 = cloth(0x34406c, .12f);
        both(nose, top, l, c1); both(nose, r, top, c2); both(top, tail, l, c2); both(top, r, tail, c1); both(nose, l, low, c3); both(nose, low, r, c3); both(low, l, tail, c3); both(low, tail, r, c3); b.tube(nose + V3{0, 0, -.06f}, {0, -.05f, 1.28f}, .050f, .006f, 7, steel); b.tube({0, .01f, .52f}, {0, .01f, .64f}, .085f, .060f, 8, seam); b.tube(top, tail, .016f, .010f, 5, cane, false);
        for (int q = -1; q <= 1; q += 2) { b.ball({q * .115f, .085f, .40f}, {.060f, .060f, .045f}, 8, plain(0xf2e6c8, .5f)); b.ball({q * .125f, .092f, .432f}, {.030f, .030f, .026f}, 6, plain(0x140c14, 0)); for (int k = 0; k < 2; k++) b.tube({q * .115f - .03f, .085f + .03f * (k * 2 - 1), .452f}, {q * .115f + .03f, .085f - .03f * (k * 2 - 1), .452f}, .008f, .008f, 4, plain(0x140c14, 0), false); } } break;   // two buttons for eyes
    case K_WING: { const V3 a{.16f, .02f, .40f}, c{.20f, .02f, -.42f}, tip{1.42f, .10f, -.30f}, mid{.82f, .07f, .20f}, back{.74f, .03f, -.46f}, in{.52f, .05f, -.08f}; both(a, mid, in, cloth(0xb04a34, .16f)); both(a, in, c, cloth(0x34406c, .14f)); both(in, mid, tip, cloth(0xc89a4a, .14f)); both(in, tip, back, cloth(0x7c2440, .14f)); both(in, back, c, cloth(0xd8c8a4, .16f));
        b.tube(a, mid, .022f, .018f, 5, cane, false); b.tube(mid, tip, .018f, .008f, 5, cane, false); b.tube(in, tip, .010f, .006f, 4, seam, false); b.tube(c, back, .010f, .010f, 4, seam, false); b.tube(back, tip, .010f, .006f, 4, seam, false); b.tube(a, in, .010f, .010f, 4, seam, false); b.tube(in, c, .010f, .010f, 4, seam, false); b.tube(in, back, .009f, .009f, 4, seam, false); b.tube(in, mid, .009f, .009f, 4, seam, false); } break;
    case K_TAIL: b.tube({0, 0, 0}, {0, 1, 0}, .020f, .018f, 5, plain(0xe0d0b0, .25f), false); break;
    default: for (int q = -1; q <= 1; q += 2) { both({0, 0, 0}, {q * .15f, .075f, 0}, {q * .15f, -.075f, .02f}, cloth(q > 0 ? 0xc83a48 : 0xa82c40, .22f)); } b.ball({0, 0, 0}, {.030f, .030f, .030f}, 6, seam); }
    return M[which] = gfxMesh(b.v, b.i); }
float high(const SoftEnemy& e, float t) {      // how far above the ground it is
    const float bob = .16f * std::sin(t * 2.6f + e.hpMax + e.ox), k = e.t / std::max(1, phaseLen(e));
    switch (e.st) { case E_ENTER: return lerp(KITE_COMES, KITE_HIGH, sm(e.t / 44.f)) + bob; case E_MOVE: return (e.combo ? lerp(KITE_LOW, KITE_HIGH, sm(e.t / 36.f)) : KITE_HIGH) + bob; case E_WIND: return KITE_HIGH + .55f * sm(k) + bob * (1 - k); case E_STRIKE: return lerp(KITE_HIGH + .55f, KITE_LOW, sm(k * 1.15f)); case E_HURT: return KITE_LOW + .25f * std::sin(PI * clamp(e.t / 26.f, 0, 1)); case E_DEAD: return std::max(.12f, KITE_LOW - e.t * .03f); default: return KITE_LOW; } }
}  // namespace

// What becomes of a sprite before it is drawn. False: there is nothing to draw (the kite is a mesh, the needle is under the cloth).
bool Director::strayLook(const SoftEnemy& e, Sprite& s) const {
    if (e.kind == K_KITE) return false;
    if (e.kind == K_VEIL) { float a = 1; switch (e.st) { case E_ENTER: a = 1 - sm((e.t - 6) / 18.f); break; case E_MOVE: a = e.combo ? 1 - sm(e.t / 20.f) : 0; break; case E_WIND: a = sm((e.t - phaseLen(e) + 11) / 10.f); break; default: break; } if (w.truce) a = 1; if (a < .02f) return false; s.tint.w *= a; if (a < .6f) s.shadow = 0; return true; }
    float y = 0; if (e.st == E_ENTER) y = UNDER * (1 - sm(e.t / 22.f)); else if (e.st == E_WIND) { if (e.t >= NEEDLE_SINKS) return false; const float q = e.t / (float)NEEDLE_SINKS; y = UNDER * q * q + .18f * std::sin(PI * std::min(1.f, q * 2.2f)); } else if (e.st == E_STRIKE) y = lerp(UNDER * .7f, POPS, sm(e.t / 5.f)); else if (e.st == E_RECOVER) y = POPS * std::max(0.f, 1 - e.t / 9.f);
    s.pos.y += y; if (y < -.05f) { s.near = .02f; s.shadow = 0; } return true; }

void Director::strayDraw(Frame& f) const {
    const float t = (float)now; const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}; auto fx = [&](V3 c, V3 u, V3 v, int kind, V4 col, V4 par = {}) { Fx q; q.c = c; q.u = u; q.v = v; q.kind = kind; q.col = col; q.par = par; f.fx.push_back(q); };
    auto flat = [&](float x, float z, float yaw, float sx, float sz, int kind, V4 col, V4 par, float y) { fx({x, y, z}, V3{std::cos(yaw), 0, -std::sin(yaw)} * sx, V3{std::sin(yaw), 0, std::cos(yaw)} * sz, kind, col, par); };
    for (const SoftEnemy& e : B.e) if (e.on && stray(e.kind)) {
        const float k = clamp(e.t / std::max(1, phaseLen(e)), 0, 1);
        if (e.kind == K_VEIL) { const bool shown = e.st == E_STRIKE || e.st == E_RECOVER || e.st == E_HURT || e.st == E_STUN; if (shown) f.lights.push_back({{e.x, 1.5f, e.z + .5f}, V3{.75f, .85f, 1.25f} * .7f, 3.2f, 0, false}); continue; }
        if (e.kind == K_NEEDLE) {
            const bool gone = e.st == E_WIND && e.t >= NEEDLE_SINKS; const float out = e.st == E_WIND ? 1 : e.st == E_STRIKE ? 1 : e.st == E_RECOVER ? clamp(1 - e.t / 30.f, 0, 1) : 0;
            if (out > 0 && (e.st != E_WIND || e.t > NEEDLE_SINKS * .6f)) { const float run = e.st == E_WIND ? sm((e.t - NEEDLE_SINKS * .6f) / (phaseLen(e) - NEEDLE_SINKS)) : 1, dx = e.tx - e.ox, dz = e.tz - e.oz, L = std::hypot(dx, dz) * run, yaw = std::atan2(dx, dz); if (L > .1f) flat(e.ox + std::sin(yaw) * L * .5f, e.oz + std::cos(yaw) * L * .5f, yaw, .035f, L * .5f, FX_THREAD, RED * (.55f * out), {L * 1.6f, 1.2f, 0, 0}, .046f);      // the stitch it is making
                flat(e.ox, e.oz, 0, .34f, .34f, FX_BLOB, {.01f, .005f, .01f, .8f * out}, {}, .020f); }
            if (!gone && e.st != E_DEAD) f.lights.push_back({{e.x, 1.7f, e.z + .5f}, V3{1.5f, .95f, .55f} * (e.st == E_RECOVER ? .9f : .6f), 3.4f, 0, false}); continue; }
        // --- the kite
        const float y = high(e, t), yaw = e.yaw, side = (int)(&e - B.e) & 1 ? 1.f : -1.f; const bool dead = e.st == E_DEAD, low = e.st == E_RECOVER || e.st == E_STUN, shakes = low && e.t < 26;
        float pitch = .16f + .05f * std::sin(t * 1.9f + e.ox), roll = e.st == E_MOVE ? side * .38f : 0, flap = .30f * std::sin(t * (e.st == E_ENTER ? 9.f : 5.2f) + e.ox), K = KITE_K;
        if (e.st == E_WIND) { pitch = lerp(.10f, -.55f, sm(k * 2)) + .95f * sm((k - .45f) * 2); flap = .55f * sm(k) + .10f * std::sin(t * 24) * k; } else if (e.st == E_STRIKE) { pitch = .62f + .35f * k; flap = .85f; } else if (low) { pitch = 1.02f; flap = .25f + (shakes ? .30f * std::sin(t * 46) * (1 - e.t / 26.f) : .16f * std::sin(t * 9)); roll = shakes ? .12f * std::sin(t * 39) * (1 - e.t / 26.f) : 0; } else if (e.st == E_HURT) { pitch = .2f; roll = .6f * std::sin(t * 17); flap = .5f * std::sin(t * 31); } else if (dead) { pitch = 0; roll = .2f; flap = -.15f; K *= clamp(1.3f - e.t / 46.f, 0, 1); }
        if (K < .03f) continue; const V4 tint = e.flash > 0 ? V4{2.6f, 2.4f, 2.1f, .35f} : V4{1, 1, 1, 0}; const M4 at = translate({e.x, y, e.z}) * rotY(yaw) * rotX(pitch) * rotZ(roll) * scale({K, K, K}); f.draws.push_back({part(K_BODY), at, tint});
        for (int q = -1; q <= 1; q += 2) f.draws.push_back({part(K_WING), at * scale({(float)q, 1, 1}) * rotZ(flap), tint});
        const V3 back{-std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)}, across{std::cos(yaw), 0, -std::sin(yaw)}; V3 was = V3{e.x, y, e.z} + back * (.70f * K);      // its tail: a string with bows
        for (int j = 1; j <= TAIL_BITS; j++) { const float u = j / (float)TAIL_BITS; V3 d = norm(back + V3{0, -.9f * u * (low ? .7f : 1.f), 0} + across * (.55f * u * std::sin(t * 5.f - j * .75f + e.ox))); V3 q = was + d * (TAIL_L * K); q.y = std::max(q.y, .07f); const V3 yy = q - was, xx = norm(cross(yy, V3{.2f, .1f, 1})), zz = norm(cross(xx, yy)); f.draws.push_back({part(K_TAIL), frame(xx, yy, zz, was), tint}); if (j % 3 == 0) f.draws.push_back({part(K_BOW), translate(q) * rotY(f.camYaw + .5f * std::sin(t * 4 + j)) * scale({K, K, K}), tint}); was = q; }
        const float h = clamp(1 - (y - .4f) / 5.5f, .15f, 1); flat(e.x, e.z, yaw, .9f * K, .7f * K, FX_BLOB, {.003f, .004f, .010f, .55f * h * (dead ? K : 1)}, {}, .019f); if (!dead) f.lights.push_back({{e.x, y + .5f, e.z + .9f}, V3{1.25f, 1.05f, .85f}, 3.4f, 0, false}); (void)right; } }

void Director::strayEv(const Ev& e, V3 p, float pan) {
    const float near = clamp(1.3f - std::hypot(e.x - w.p.x, e.z - w.p.z) / 11, .1f, 1);
    if (e.k == EV_STEP) { if (e.a == STRAY_TRAILS) { synthSfx(SFX_SEW, .10f * near, pan, .6f); if (set.snow) gfxStampSnow(p, .20f, .8f, 0, 1.f); burst(p + V3{0, .05f, 0}, 2, {.55f, .60f, .80f, 0}, .5f, 0, .9f); } else if (e.a == STRAY_FLAPS) synthSfx(SFX_FLAP, .22f * near, pan, 1.7f); else { synthSfx(SFX_SEW, .9f * near, pan, 1.5f); burst(p + V3{0, .1f, 0}, 12, {2.2f, .35f, .4f, 0}, 1.8f, 0, 2.f); } return; }
    if (e.k == EV_SLAM) { synthSfx(SFX_LAND, .8f * near, pan, 1.3f); synthSfx(SFX_CLANG, .22f * near, pan, 2.1f); burst(p + V3{0, .1f, 0}, 16, {1.1f, .9f, .7f, .2f}, 2.2f, 0, 2.2f); shake = std::max(shake, .2f * near); return; }
    if (e.k == EV_WIND) { synthSfx(e.a == K_KITE ? SFX_FLAP : SFX_WIND, .6f * near, pan, e.a == K_KITE ? 1.1f : e.a == K_NEEDLE ? 1.9f : .7f); return; }
    if (e.a == K_NEEDLE) { synthSfx(SFX_STRIKE, .6f, pan, 1.8f); synthSfx(SFX_CLANG, .30f, pan, 2.6f); burst(p + V3{0, .2f, 0}, 20, {2.4f, .5f, .45f, 0}, 3.0f, 0, 2.6f); shake = std::max(shake, .3f); return; }
    synthSfx(SFX_STRIKE, .7f, pan, e.a == K_KITE ? 1.3f : .8f); if (e.a == K_KITE) synthSfx(SFX_SWING, .5f, pan, .7f); }

// Archers in a line: `rank X0 Z0 X1 Z1 N YAW`
void Director::rank(float x0, float z0, float x1, float z1, int n, float yaw) {
    gfxNeedSheet(SH_ARCHER, "archer"); for (int i = 0; i < n; i++) { const float u = n > 1 ? i / (float)(n - 1) : .5f; if (Enemy* e = w.spawn(K_ARCHER, lerp(x0, x1, u), lerp(z0, z1, u))) { e->nth = (uint8_t)(1 + (i & 1)); e->arcYaw = yaw; e->yaw = yaw; burst({e->x, 1, e->z}, 10, {1.6f, 1, .4f, 0}, 1.6f, 1); } } synthSfx(SFX_EVADE, .5f); }
}  // namespace sol
