// dungeon.cpp — the machines her father built under the house, and how they are shown.
//
// They live in the World (sim.cpp, trapStep): each strikes in its own time, looks at nobody, and says so one second before,
// in gold, on the ground. So they are lessons of foresight, and whoever has it can cross without a sword.
// Commands: `trap`, `rest` (see places.cpp).
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "director.h"
#include "regions.h"
#include "sprite_index.h"
#include "waits.h"
using namespace st;
namespace sol {
M4 limb(V3 a, V3 b, float r) { const V3 y = b - a, X = norm(cross(y, V3{.13f, 0, 1})), Z = norm(cross(X, y)); M4 m; m.m[0] = X.x * r; m.m[1] = X.y * r; m.m[2] = X.z * r; m.m[4] = y.x; m.m[5] = y.y; m.m[6] = y.z; m.m[8] = Z.x * r; m.m[9] = Z.y * r; m.m[10] = Z.z * r; m.m[12] = a.x; m.m[13] = a.y; m.m[14] = a.z; return m; }
namespace {
const float REST_R = 1.35f;                                  // how near a knot of blue thread she must pass
const float NEEDLE_UP = 3.0f; const int NEEDLE_FALL = 11, NEEDLE_STAYS = 16, NEEDLE_RISES = 34, NEEDLE_SHIVERS = 30;   // where the needles wait, and how they come down
const float JAW_UP = .86f, JAW_Y = .10f; const int JAW_FALL = 6, JAW_STAYS = 14, JAW_RISES = 40;                       // the upper blade of the shears
const V4 SURE{1.7f, .74f, .20f, 0};                          // gold: it is certain
const int ONCE_ONLY = 30000;                                // a machine that comes round only after so many ticks (eight minutes): it comes once
const int CARE_GO = 9, CARE_WAIT = 46, CARE_WAYS = 16;       // the test visitor: she only goes where she can then stand still for a while
float sm(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
const float ROOF = 3.4f; const int BEAM_FALL = 13, BEAM_DIES = 24;   // a beam: from how high, how fast, how long it takes to go out
// The Tall Ones (TR_STRIDE): four legs that end in thimbles, and far above, a belly. Their steps are the World's (hoofAt); the rest is only drawn.
const float HIP = 14.2f, SHANK = 7.7f, STEP_UP = 3.4f, STANDS = .60f, LEG_THICK = .30f;   // how high the legs begin, half a leg, how high a foot is raised, the share of its walk that a foot spends on the ground
const float HERD_NEAR = 46, HERD_GAP = 24; const int HERD = 6, HERD_WALK = 5200;             // those one only sees far away
void strider(Frame& f, const Trap& q, float k) {
    const float dx = q.x1 - q.x0, dz = q.z1 - q.z0, L = std::max(.1f, std::hypot(dx, dz)), yaw = std::atan2(dx, dz), go = L * k / q.every; const V3 d{dx / L, 0, dz / L}, r{d.z, 0, -d.x}; const V3 at{q.x0 + d.x * go, HIP + .22f * std::sin(k * 2 * PI / (2 * HOOF_BEAT)), q.z0 + d.z * go};
    f.draws.push_back({thingMesh(TM_STRIDER), translate(at) * rotY(yaw) * rotZ(.035f * std::sin(k * PI / (2 * HOOF_BEAT))), {1, 1, 1, 0}});
    for (int j = 0; j < HOOFS; j++) { const float s = (k - TRAP_LEAD) / HOOF_BEAT; int n = (int)std::floor((s - j) / HOOFS) * HOOFS + j; const float u = (s - n) / HOOFS; float x0, z0, x1, z1; hoofAt(q, n, x0, z0); hoofAt(q, n + HOOFS, x1, z1); const float v = u < STANDS ? 0 : (u - STANDS) / (1 - STANDS), g = sm(v); const V3 foot{x0 + (x1 - x0) * g, STEP_UP * std::sin(PI * std::pow(v, .8f)) * (v < 1 ? 1 : 0), z0 + (z1 - z0) * g};
        const float fore = j == 0 || j == 2 ? 1.f : -1.f, side = j == 0 || j == 3 ? -1.f : 1.f; const V3 hip = at + d * (fore * q.v * .85f) - r * (side * 1.35f), ankle = foot + V3{0, 1.45f, 0}, m = (hip + ankle) * .5f, w = ankle - hip; const float half = len(w) * .5f, out = std::sqrt(std::max(0.f, SHANK * SHANK - half * half)); const V3 knee = m + d * (fore * out);
        f.draws.push_back({thingMesh(TM_LIMB), limb(hip, knee, LEG_THICK * 1.25f), {1, 1, 1, 0}}); f.draws.push_back({thingMesh(TM_LIMB), limb(knee, ankle, LEG_THICK * .85f), {1, 1, 1, 0}}); f.draws.push_back({thingMesh(TM_THIMBLE), translate(foot) * rotY(yaw), {1, 1, 1, 0}}); } }
}  // namespace

bool Director::trapCmd(const Cmd& c) {
    if (c.a[0] == "off") { traps.clear(); w.traps = nullptr; w.nTraps = 0; return true; }   // nothing moves any more: a scene begins
    auto n = [&](size_t i, float d = 0) { return i < c.a.size() ? (float)atof(c.a[i].c_str()) : d; };
    if (c.op == "rest") { things.push_back({TH_REST, c.a.size() > 2 && mends() ? c.a[2] : "", n(0), n(1)}); return true;   /* `quiet`: one comes back to it, but there is nothing to see nor to sew (mend.cpp) */ }
    static const char* const KIND[TR_COUNT] = {"needles", "arrow", "shears", "spool", "thread", "stride", "beam", "belt", "spit"}; static const float V[TR_COUNT] = {0, 8, 0, 6, 6, 3.4f, 110, 2, 60};
    for (int k = 0; k < TR_COUNT; k++) if (c.a[0] == KIND[k]) { Trap t; t.kind = (uint8_t)k; if (k == TR_SPIT) gfxNeedSheet(SH_LAMPION, SHEETS[SH_LAMPION].name); t.x0 = n(1); t.z0 = n(2); t.x1 = n(3); t.z1 = n(4); t.every = (int16_t)std::max(1.f, n(5, 180)); t.at = (int16_t)n(6); t.v = n(7, V[k]); if (t.every >= ONCE_ONLY) t.at = (int16_t)((w.wtick + (uint32_t)t.at) % t.every);   /* one time and no more, counted from now */ traps.push_back(t); w.traps = traps.data(); w.nTraps = (int)traps.size(); return true; }
    fprintf(stderr, "world: no trap '%s'\n", c.a[0].c_str()); return true; }

void Director::restTick(Thing& t) {
    t.lit += ((t.v > 0 ? 1.f : 0.f) - t.lit) * .05f; if (t.v > 0 || waitFor != W_EXPLORE || inRule || std::hypot(w.p.x - t.x, w.p.z - t.z) > REST_R || std::fabs(restHeight(t) - deckY) > .2f) return;
    t.v = 1; checkpoint(); if (bot) tells("REST %s %.0f,%.0f t=%.1f\n", place.c_str(), t.x, t.z, now); synthSfx(SFX_SLIP, .6f, 0, 1.3f); burst({t.x, 1.1f, t.z}, 22, {.5f, 1.2f, 2.2f, 0}, 1.8f, 1, 2); }

// THE WHEEL OF THE SOLSTICE (chapter 10): the wheel of a cart, wrapped in straw. The user did not understand what it was: seen from in front it was a burning post. So it is shown standing, before it is lit, and it weaves as it rolls: one always sees its spokes. `seen`: only a vision, blue.
const float WEAVES = .85f, WEAVE = .30f, WHEEL_K = 1.35f;
void Director::fireWheel(Frame& f, V3 p, float yaw, float roll, float in, float lit, bool seen) {
    if (in < .02f) return; const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}, d{std::sin(yaw), 0, std::cos(yaw)}; const float y = SPOOL_R * WHEEL_K; f.draws.push_back({thingMesh(TM_WHEEL), translate({p.x, y * in, p.z}) * rotY(yaw) * rotX(roll) * scale(V3{.9f, WHEEL_K, WHEEL_K} * in), seen ? V4{.14f, .40f, 1.05f, 1} : V4{1, 1, 1, 0}}); if (lit < .02f) return;
    for (int j = 0; j < 9; j++) { const float g = j * .698f + roll * WHEEL_K, s = (.95f + .2f * hash2(j, 3)) * in * lit; Fx e; e.c = p + V3{0, y + std::cos(g) * 1.35f - .25f + s * .95f, 0} + d * (std::sin(g) * 1.35f); e.u = right * (s * .62f); e.v = V3{0, s, 0}; e.kind = FX_FLAME; e.col = seen ? V4{.35f, 1.0f, 2.6f, 1} : V4{3.2f, 1.25f, .34f, 1}; e.par = {j * 2.3f, seen ? 1.f : 0.f, 1.8f, 0}; f.fx.push_back(e); }
    f.lights.push_back({p + V3{0, 1.6f, 0}, (seen ? V3{.6f, 1.7f, 4.0f} : V3{4.6f, 1.8f, .5f}) * (in * lit), 9.f, .10f, false}); }

void Director::drawTraps(Frame& f) {
    const float t = (float)now; auto flat = [&](V3 c, float yaw, float sx, float sz, int kind, V4 col, V4 par) { Fx e; e.c = {c.x, .05f, c.z}; e.u = V3{std::cos(yaw), 0, -std::sin(yaw)} * sx; e.v = V3{std::sin(yaw), 0, std::cos(yaw)} * sz; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); };
    if (mode == M_PLAY) for (const Thing& q : things) if (q.kind == TH_REST && q.name.empty()) { const float up = restHeight(q), call = !mends() ? 1 : q.done ? .25f : w.p.hp < hpMax ? 1.25f + .35f * std::sin(t * 3.2f) : .8f;      // it calls whoever needs it   // a post, and his blue thread knotted round it
        f.draws.push_back({thingMesh(TM_KNOT), translate({q.x, up, q.z}), {1, 1, 1, 0}}); const float k = (mends() ? .8f : .35f + .65f * q.lit) * call; f.lights.push_back({{q.x, up + 1.3f, q.z + .3f}, V3{.45f, 1.15f, 2.2f} * k, 4.2f, .02f, false}); if (q.lit > .02f && up < .1f && !q.done) flat({q.x, 0, q.z}, t * .4f, .85f, .85f, FX_RING, V4{.45f, .95f, 1.8f, 0} * (.6f * q.lit), {.08f, 0, 0, 0}); }
    if (theme == "plain" && !place.empty()) for (int j = 0; j < HERD; j++) { const float z = (set.z0 + set.z1) * .5f + (j - (HERD - 1) * .5f) * HERD_GAP - 26, side = j & 1 ? 1.f : -1.f, x = side * (HERD_NEAR + 17 * hash2(j, 3)); Trap q; q.kind = TR_STRIDE; q.x0 = x - side * 30; q.x1 = x + side * 90; q.z0 = z; q.z1 = z - 40; q.every = HERD_WALK; q.v = 3.4f; if (j % 3 == 0) std::swap(q.x0, q.x1); const float k = std::fmod(w.wtick + B.k + HERD_WALK * hash2(j, 7), (float)HERD_WALK); const float px = q.x0 + (q.x1 - q.x0) * k / HERD_WALK; if (std::fabs(px) > 30) strider(f, q, k); }
    for (const Thing& q : things) if (q.kind == TH_SLEEPER) {   // it breathes. What it dreams of is under the eyelid
        const float br = std::sin(t * .75f); f.draws.push_back({thingMesh(TM_SLEEPER), translate({q.x, 0, q.z}) * rotY(q.x1) * scale({q.v * (1 + .008f * br), q.v * (1 + .030f * br), q.v * (1 + .012f * br)}), {1, 1, 1, 0}}); if (q.lit < .02f) continue;
        const V3 fw{std::sin(q.x1), 0, std::cos(q.x1)}, c = V3{q.x, 0, q.z} + fw * (2.72f * q.v) + V3{0, 1.28f * q.v * (1 + .03f * br), 0}; const float look = std::atan2(w.p.x - c.x, w.p.z - c.z); f.draws.push_back({thingMesh(TM_ORB), translate(c) * rotY(q.x1 + clamp(std::remainder(look - q.x1, 2 * PI), -.55f, .55f)) * scale({.80f * q.v, .62f * q.v * q.lit, .55f * q.v}), {1, 1, 1, 0}}); f.lights.push_back({c + fw * 1.6f, V3{1.0f, 1.2f, .55f} * q.lit, 7.5f, .02f, false}); }
    const World* W = &w; if (mode == M_REWIND && !past.empty()) W = &past[(size_t)clamp(rewindPos, 0, past.size() - 1.f)];
    for (int i = 0; i < W->nTraps; i++) { const Trap& q = W->traps[i]; const float dx = q.x1 - q.x0, dz = q.z1 - q.z0, L = std::max(.01f, std::hypot(dx, dz)), yaw = std::atan2(dx, dz), k = trapClock(q, W->wtick) + B.k, told = clamp(k / TRAP_LEAD, 0, 1); const V3 a{q.x0, 0, q.z0}, d{dx / L, 0, dz / L}, m{(q.x0 + q.x1) * .5f, 0, (q.z0 + q.z1) * .5f};
        if (q.kind != TR_THREAD && std::hypot(m.x - W->p.x, m.z - W->p.z) > TRAP_FAR + L * .5f) continue;
        if (cragTrap(f, q, k) || lavaTrap(f, q, k) || tarnTrap(f, q, k) || zenTrap(f, q, k) || worksTrap(f, q, k) || emberTrap(f, q, k)) continue;
        switch (q.kind) {
        case TR_NEEDLES: { const int n = std::max(1, (int)std::lround(L / (2 * NEEDLE_R)) + 1); for (int j = 0; j < n; j++) { const V3 p = a + d * (L * (n > 1 ? j / (float)(n - 1) : .5f)); const float g = k - TRAP_LEAD - (int)(q.v * j); float y = NEEDLE_UP; if (g > -NEEDLE_FALL && g < 0) y = NEEDLE_UP * std::pow(-g / NEEDLE_FALL, 1.5f); else if (g >= 0 && g < NEEDLE_STAYS) y = 0; else if (g >= NEEDLE_STAYS && g < NEEDLE_STAYS + NEEDLE_RISES) y = NEEDLE_UP * sm((g - NEEDLE_STAYS) / NEEDLE_RISES);
                const float s = g < -NEEDLE_FALL && g > -NEEDLE_FALL - NEEDLE_SHIVERS ? .02f * std::sin(t * 60 + j) : 0; f.draws.push_back({thingMesh(TM_NEEDLE), translate({p.x + s, y, p.z}), {1, 1, 1, 0}}); flat(p, 0, .15f, .15f, FX_BLOB, {.002f, .002f, .004f, .9f}, {}); } break; }
        case TR_ARROW: f.draws.push_back({thingMesh(TM_SLIT), translate(a - d * .15f) * rotY(yaw), {1, 1, 1, 0}}); if (k < TRAP_LEAD) { flat(m, yaw, .16f, L * .5f, FX_LINE, SURE * (.25f + .75f * told), {told, std::floor(L * 1.4f), 0, 0}); f.lights.push_back({a + V3{0, 1.f, 0} + d * .4f, V3{2.2f, 1.f, .3f} * told, 2.5f, 0, false}); } break;
        case TR_SHEARS: { const float g = k - TRAP_LEAD; float up = JAW_UP; if (g > -JAW_FALL && g < 0) up = JAW_UP * (1 - sm(1 + g / JAW_FALL)); else if (g >= 0 && g < JAW_STAYS) up = 0; else if (g >= JAW_STAYS && g < JAW_STAYS + JAW_RISES) up = JAW_UP * sm((g - JAW_STAYS) / JAW_RISES); else if (g < 0) up = JAW_UP + .05f * told + .012f * std::sin(t * 50) * told;
            const M4 at = translate(a + V3{0, JAW_Y, 0}) * rotY(yaw - PI / 2); f.draws.push_back({thingMesh(TM_JAW), at * scale({L, 1, 1}), {1, 1, 1, 0}}); f.draws.push_back({thingMesh(TM_JAW), at * translate({0, .05f, .05f}) * rotZ(up) * scale({L, 1, 1}), {1, 1, 1, 0}}); if (k < TRAP_LEAD) flat(m, yaw, SNIP_R, L * .5f, FX_LINE, SURE * (.25f + .75f * told), {told, std::floor(L * 1.4f), 0, 0}); break; }
        case TR_SPOOL: { const float WHEEL = theme == "feast" ? 1.35f : 1; const float u = spoolAt(q, k), far = std::max(u, 0.f) * L; if (u > 1) break; const V3 p = a + d * far; const float in = sm(k / 18), shake1 = u < 0 ? .03f * std::sin(t * 45) * told : 0; if (theme != "feast") f.draws.push_back({theme == "crater" ? lavaBoulder() : thingMesh(theme == "pass" ? TM_SNOWBALL : theme == "zen" ? TM_BEAD : setId == SET_BRIDGE ? TM_TEMARI : TM_SPOOL), translate({p.x, SPOOL_R * WHEEL * in + shake1, p.z}) * rotY(yaw) * rotX(far / (SPOOL_R * WHEEL)) * scale(V3{WHEEL > 1 ? .9f : 1, WHEEL, WHEEL} * std::max(.02f, in)), {1, 1, 1, 0}}); f.lights.push_back({p + V3{0, 2.2f, 0}, V3{1.5f, .55f, .35f} * in, 4.5f, 0, false});
            if (theme == "feast") { const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}; fireWheel(f, p, yaw + WEAVES + WEAVE * std::sin(far * .55f), far / (SPOOL_R * WHEEL), in, 1, false); for (int j = 1; j < 12 && far > j * 1.7f; j++) { Fx e; const float s1 = .60f * (1 - j / 12.f); e.c = p - d * (j * 1.7f) + right * ((hash2(j + (int)(far / 1.7f), 4) - .5f) * .5f) + V3{0, s1 * .95f, 0}; e.u = right * (s1 * .62f); e.v = V3{0, s1, 0}; e.kind = FX_FLAME; e.col = {3.2f, 1.25f, .34f, 1}; e.par = {j * 3.7f, 0, 1.8f, 0}; f.fx.push_back(e); } }   // it leaves fire behind it
            const float left = L - far; if (left > .3f) { const V3 c = p + d * (left * .5f); flat(c, yaw, SPOOL_R * .9f, left * .5f, FX_LINE, SURE * (u < 0 ? .12f + .30f * told : .42f), {u < 0 ? told : 1, std::floor(left * 1.4f), 0, 0}); } const float next = far + q.v * HORIZON / HZ; if (u >= 0 && next < L) flat(a + d * next, 0, SPOOL_R, SPOOL_R, FX_DISC, SURE, {.8f, 0, 0, 0}); break; }
        case TR_BEAM: { const float g = k - TRAP_LEAD, burns = q.v, y = g < 0 ? .16f + ROOF * (1 - sm(1 + g / BEAM_FALL)) : .16f; const M4 at = translate({a.x, y, a.z}) * rotY(yaw) * scale({1, 1, L}); if (g > -BEAM_FALL && g < burns + BEAM_DIES) { const float out = clamp((g - burns) / BEAM_DIES, 0, 1); f.draws.push_back({thingMesh(TM_BEAM), translate({0, -.4f * out, 0}) * at, {1 - .5f * out, 1 - .6f * out, 1 - .6f * out, 0}}); }
            if (g < 0) { flat(m, yaw, BEAM_R + .06f, L * .5f, FX_LINE, SURE * (.25f + .75f * told), {told, std::floor(L * 1.4f), 0, 0}); f.draws.push_back({thingMesh(TM_BEAM), translate({a.x, .16f, a.z}) * rotY(yaw) * scale({.6f, .3f + .3f * told, L}), {1.75f * (.35f + .65f * told), .98f * (.35f + .65f * told), .30f, 1}}); }   // one sees it lie there before it falls
            else if (g < burns + BEAM_DIES) { const float up = clamp(std::min((g + 4) / 10, (burns + BEAM_DIES - g) / (float)BEAM_DIES), 0, 1); const int n = std::max(2, (int)(L / .55f)); const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}; for (int j = 0; j < n; j++) { const V3 p = a + d * (L * (j + .5f) / n); const float s = (.46f + .16f * ((j * 5) % 3)) * up; Fx e; e.c = {p.x, .20f + s * .9f, p.z}; e.u = right * (s * .62f); e.v = {0, s, 0}; e.kind = FX_FLAME; e.col = {2.6f, .92f, .20f, 1}; e.par = {j * 3.3f + a.x, 0, 1.6f, 0}; f.fx.push_back(e); } f.lights.push_back({m + V3{0, .9f, .2f}, V3{3.6f, 1.35f, .4f} * up, 4.6f, .12f, false}); } break; }
        case TR_STRIDE: strider(f, q, k); break;
        case TR_THREAD: f.draws.push_back({thingMesh(TM_WIRE), scale({3.2f, 1.7f, 3.2f}), {1, 1, 1, 0}}); break;
        default: break; } } }

// The bot does what a player who sees does: she tries it in her head first. If going there is not safe, she waits; if waiting is not, she finds a way out.
Input Director::careful(Input in) const { if (rash()) return in;
    auto lasts = [&](const Input& go, int ticks) { World g = w; for (int i = 0; i < CARE_GO + CARE_WAIT; i++) { Input j = i < ticks ? go : Input(); if (i) j.dash = j.bomb = j.strike = false; g.step(j, nullptr); if (g.hurtsTaken > w.hurtsTaken) return i; } return 999; };
    if (w.p.st == P_DASH || w.p.st == P_HURT || w.p.held()) return in; if (lasts(in, CARE_GO) == 999) return in; if (waitFor == W_REACH) for (int q = -1; q <= 1; q += 2) { Input j = in; j.mx = q * .8f; j.mz = -.6f; if (lasts(j, CARE_GO) == 999) return j; } if (waitFor == W_EXPLORE && w.p.dashCd <= 0 && std::hypot(in.mx, in.mz) > .5f) { Input j = in; j.dash = true; if (lasts(j, CARE_GO) == 999) return j; }   /* over it, as anybody would */ Input still; still.bomb = in.bomb; int best = lasts(still, 1); if (best == 999) return still; Input out = still;
    for (int k = 0; k < CARE_WAYS * 2; k++) { Input j; const float a = k * 2 * PI / CARE_WAYS; j.mx = std::sin(a); j.mz = std::cos(a); j.dash = k >= CARE_WAYS; const int l = std::max(lasts(j, CARE_GO), lasts(j, 3 * CARE_GO)); if (l > best) { best = l; out = j; } } return out; }
}  // namespace sol
