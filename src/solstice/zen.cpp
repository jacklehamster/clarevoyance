// zen.cpp — the garden of the monks (start of chapter 5; the user: "un coin serein mais dangereux").
//
// Everything in it strikes, in its own time, and the monks walk through it without looking: their eyes are shut. They do not avoid
// anything. One of them bends to pick up a leaf as the log goes by over his back; another stops to yawn, and the great bead rolls past
// in front of him. They are as regular as the garden is: whoever walks behind one of them, at his pace, is never touched. No text
// may ever say so. Whoever hurries has to read, wait and leap.
//
// The dangers are the machines of dungeon.cpp in other clothes (theme `zen`): `beam` a hedge of bamboo that springs up, `shears` a log
// that slides under its frame and rings a bell, `spool` the bead of a giant's rosary, `needles` snow that falls from the branches.
// Command: `stroll NAME EVERY AT  X Z PAUSE CLIP  X Z PAUSE CLIP ...`: NAME walks from point to point, always the same way, and is back
// at the first after EVERY ticks. His speed is what is left once the pauses (in ticks) are taken away. One point only: he stays there.
// EVERY must be a multiple of the time of every machine he meets, or he will be struck one day (`zenProof` says so when the bot plays).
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
const float FADE_T = 40, TURNS = .10f;                       // ticks: a monk comes and goes at the two ends of his way; how fast he turns
const float BEHIND = 1.3f, FOLLOWS = 1.0f;                   // where somebody who follows him would be
const float LOG_REST = -3.9f, LOG_BACK = .5f, LOG_END = 1.95f, LOG_Y = 1.16f, LOG_HALF = 1.25f, LOG_R = .25f, RAIL_Y = 3.30f, BELL_X = 3.72f; const int LOG_GO = 12, LOG_HITS = 6, LOG_HOLDS = 8, LOG_HOME = 78;   // the log: where it waits, where it stops; before the blow, after it
const float SHOOT_H = 1.45f; const int SHOOT_UP = 7, SHOOT_DOWN = 26;   // the bamboo
const float LUMP = .50f, LUMP_UP = 7.5f; const int LUMP_FALL = 20, LUMP_LIES = 70;   // the snow
const float LEAF_AT = .55f, LEAF_UP = .30f;                 // a red leaf on the gravel: how far in front of him; when it is in his hand
const float SEEN_R = 7;
const float HEARD = 13;                                      // metres
const V4 SURE{1.7f, .74f, .20f, 0};
float sm(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
struct Where { float x = 0, z = 0, yaw = 0, along = 0; int stop = -1; float t = 0, k = 0; };   // stop: the point where he waits, since t ticks
float legs(const Stroll& s) { float L = 0; for (size_t i = 1; i < s.stops.size(); i++) L += std::hypot(s.stops[i].x - s.stops[i - 1].x, s.stops[i].z - s.stops[i - 1].z); return L; }
Where whereIs(const Stroll& s, float tick) {
    Where o; const size_t n = s.stops.size(); float k = std::fmod(tick - s.at, (float)s.every); if (k < 0) k += s.every; o.k = k; o.x = s.stops[0].x; o.z = s.stops[0].z; if (n < 2) { o.stop = 0; o.t = k; return o; }
    float rest = 0; for (const auto& q : s.stops) rest += q.pause; const float v = legs(s) / std::max(1.f, s.every - rest);
    for (size_t i = 0; i < n; i++) { const auto& q = s.stops[i]; const auto& p = s.stops[i ? i - 1 : 0]; if (i) o.yaw = std::atan2(q.x - p.x, q.z - p.z); else o.yaw = std::atan2(s.stops[1].x - q.x, s.stops[1].z - q.z); if (k < q.pause) { o.x = q.x; o.z = q.z; o.stop = (int)i; o.t = k; return o; } k -= q.pause; if (i + 1 >= n) { o.x = q.x; o.z = q.z; break; }
        const auto& r = s.stops[i + 1]; const float dx = r.x - q.x, dz = r.z - q.z, L = std::hypot(dx, dz), need = L / v; if (k < need) { const float u = k / need; o.x = q.x + dx * u; o.z = q.z + dz * u; o.yaw = std::atan2(dx, dz); o.along += L * u; return o; } k -= need; o.along += L; }
    return o; }
void alongAt(const Stroll& s, float d, float& x, float& z) { d = std::max(0.f, d); for (size_t i = 1; i < s.stops.size(); i++) { const auto &p = s.stops[i - 1], &q = s.stops[i]; const float L = std::hypot(q.x - p.x, q.z - p.z); if (d <= L || i + 1 == s.stops.size()) { const float u = L > 0 ? std::min(1.f, d / L) : 0; x = p.x + (q.x - p.x) * u; z = p.z + (q.z - p.z) * u; return; } d -= L; } }
}  // namespace

bool Director::strollCmd(const Cmd& c) {
    Stroll s; s.who = c.a[0]; s.every = std::max(1, atoi(c.a[1].c_str())); s.at = atoi(c.a[2].c_str()); for (size_t i = 3; i + 3 < c.a.size(); i += 4) s.stops.push_back({(float)atof(c.a[i].c_str()), (float)atof(c.a[i + 1].c_str()), (float)atof(c.a[i + 2].c_str()), c.a[i + 3]});
    if (s.stops.empty()) { fprintf(stderr, "story: `stroll %s` goes nowhere\n", s.who.c_str()); return true; } s.hurts = w.hurtsTaken; strolls.push_back(s); return true; }

// Somebody walks behind him, at his pace, and does nothing else: is she ever touched?
void Director::zenProof() const {
    for (const Stroll& s : strolls) { if (s.stops.size() < 2) continue; World g = w; int struck = 0; const uint32_t t0 = w.wtick - w.wtick % s.every + s.every * 2 + s.at; g.wtick = t0;
        for (int k = 0; k < s.every; k++) { const Where o = whereIs(s, (float)g.wtick); float x = o.x, z = o.z; alongAt(s, o.along - BEHIND, x, z); g.p.x = x; g.p.z = z; g.p.vx = g.p.vz = 0; g.p.inv = 0; g.p.st = P_FREE; g.p.hp = 5; const int was = g.hurtsTaken; g.stepWorld(nullptr); if (g.hurtsTaken > was) { if (!struck++) printf("MONK %s: whoever follows is struck at %.1f,%.1f (tick %d)\n", s.who.c_str(), x, z, k); } }
        printf("MONK %s: %s\n", s.who.c_str(), struck ? "NOT SAFE" : "safe"); } }

void Director::zenTick() {
    if (strolls.empty()) return; const float tick = (float)w.wtick + (w.peace ? (w.tick % SIGHT_SLOW) / (float)SIGHT_SLOW : 0); if (bot && !zenSaid && w.nTraps) { zenSaid = true; zenProof(); }
    vars["ran"] = w.hurtsTaken > strolls[0].hurts; vars["picks"] = vars["yawns"] = 0;
    for (Stroll& s : strolls) { Actor* a = actor(s.who); if (!a) continue; const Where o = whereIs(s, tick); const bool one = s.stops.size() < 2;
        a->tx = a->x = o.x; a->tz = a->z = o.z; if (!one) { a->yaw += clamp(std::remainder(o.yaw - a->yaw, 2 * PI), -TURNS, TURNS); const float ends = std::min(o.k, s.every - o.k); a->alpha = a->alphaTo = std::max(.01f, clamp(ends / FADE_T, 0, 1)); }
        std::string clip = o.stop >= 0 ? s.stops[o.stop].clip : "run"; if (clip == "-") clip = "idle"; if (clip == "pick" && o.t > s.stops[o.stop].pause * .62f) clip = "leaf";   // he straightens up, and looks at it
        if (a->clip != clip) { a->clip = clip; a->clipAt = now; } a->still = clip; if (std::hypot(a->x - w.p.x, a->z - w.p.z) < SEEN_R) { if (clip == "leaf") vars["picks"] = 1; if (clip == "yawn" && o.t > 50) vars["yawns"] = 1; } }   // she only remarks on what she has seen
    if ((theme != "zen" && theme != "tarn") || mode != M_PLAY) return;
    for (int i = 0; i < w.nTraps; i++) { const Trap& q = w.traps[i]; const int k = trapClock(q, w.wtick); const float x = (q.x0 + q.x1) * .5f, z = (q.z0 + q.z1) * .5f, far = std::hypot(x - w.p.x, z - w.p.z), v = clamp(1 - far / HEARD, 0, 1), pan = clamp((x - w.p.x) / 9, -.8f, .8f); if (v <= 0 || (zenHeard == w.wtick)) continue;
        if (q.kind == TR_BEAM && !(theme == "tarn" && tarnLand(x, z) < 1)) { if (k == TRAP_LEAD) { synthSfx(SFX_LAND, .75f * v, pan, 1.9f); synthSfx(SFX_CLANG, .10f * v, pan, .40f); } if (k == TRAP_LEAD + (int)q.v) synthSfx(SFX_SLIP, .22f * v, pan, .7f); }
        if (q.kind == TR_SHEARS) { if (k == TRAP_LEAD - LOG_GO) synthSfx(SFX_WIND, .35f * v, pan, .8f); if (k == TRAP_LEAD + LOG_HITS) { synthSfx(SFX_BELL, .34f * v, pan + .1f, .62f); burst({q.x1 + .8f, LOG_Y, q.z1}, 8, {1.0f, 1.1f, 1.4f, 0}, 1.6f, 0, 1.4f); } } }
    zenHeard = w.wtick; }

// One of the machines, as it looks here. `k`: ticks since its warning began.
bool Director::zenTrap(Frame& f, const Trap& q, float k) const {
    if ((theme != "zen" && theme != "tarn") || q.kind == TR_SPOOL) return false;
    const float dx = q.x1 - q.x0, dz = q.z1 - q.z0, L = std::max(.01f, std::hypot(dx, dz)), yaw = std::atan2(dx, dz), told = clamp(k / TRAP_LEAD, 0, 1), g = k - TRAP_LEAD; const V3 a{q.x0, 0, q.z0}, d{dx / L, 0, dz / L}, m = a + d * (L * .5f);
    auto flat = [&](V3 c, float y, float sx, float sz, int kind, V4 col, V4 par) { Fx e; e.c = {c.x, .05f, c.z}; e.u = V3{std::cos(y), 0, -std::sin(y)} * sx; e.v = V3{std::sin(y), 0, std::cos(y)} * sz; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); };
    if (q.kind == TR_BEAM || q.kind == TR_SHEARS) if (k < TRAP_LEAD) flat(m, yaw, (q.kind == TR_BEAM ? BEAM_R : SNIP_R) + .06f, L * .5f, FX_LINE, SURE * (.25f + .75f * told), {told, std::floor(L * 1.4f), 0, 0});
    if (q.kind == TR_BEAM) { const int n = std::max(2, (int)std::lround(L / .36f)); for (int j = 0; j < n; j++) { const float h = hash2(j, (int)(q.z0 * 7)), late = h * 4, up = g < -4 ? .05f + .05f * told : g < q.v ? sm((g + 4 - late) / SHOOT_UP) : 1 - sm((g - q.v) / SHOOT_DOWN); if (up <= .01f) continue; const V3 p = a + d * (L * (j + .5f) / n) + V3{0, 0, .12f * (h - .5f)}; f.draws.push_back({thingMesh(TM_SHOOT), translate({p.x, -SHOOT_H * 1.25f * (1 - up), p.z}) * rotY(h * 6) * rotZ(.10f * (h - .5f)) * scale({1, .82f + .36f * hash2(j, 5), 1}), {1, 1, 1, 0}}); } return true; }
    if (q.kind == TR_SHEARS) { float x = LOG_REST - LOG_BACK * sm(told * 1.2f), lag = 0; const int go = -LOG_GO; if (g > go && g < LOG_HITS) { const float u = (g - go) / (LOG_HITS - go); x = LOG_REST - LOG_BACK + (LOG_END - LOG_REST + LOG_BACK) * std::pow(u, 1.5f); lag = -.35f * std::sin(PI * u); } else if (g >= LOG_HITS && g < LOG_HITS + LOG_HOLDS) { x = LOG_END - .10f * std::sin((g - LOG_HITS) * .8f); } else if (g >= LOG_HITS + LOG_HOLDS) { const float u = sm((g - LOG_HITS - LOG_HOLDS) / LOG_HOME); x = LOG_END + (LOG_REST - LOG_END) * u; lag = .16f * std::sin(PI * u); }
        const V3 c = m + d * x + V3{0, LOG_Y, 0}; f.draws.push_back({thingMesh(TM_RAM), translate(c) * rotY(yaw - PI / 2), {1, 1, 1, 0}}); for (int s = -1; s <= 1; s += 2) f.draws.push_back({thingMesh(TM_LIMB), limb(c + d * (s * LOG_HALF * .7f) + V3{0, LOG_R, 0}, m + d * (x + lag + s * LOG_HALF * .7f) + V3{0, RAIL_Y, 0}, .026f), {.8f, .7f, .5f, 0}}); flat(c, yaw, LOG_R * 1.3f, LOG_HALF, FX_BLOB, {.004f, .004f, .010f, .6f}, {});
        const float ring = g - LOG_HITS; if (ring > 0 && ring < 34) flat(m + d * BELL_X, 0, .9f + ring * .07f, .9f + ring * .07f, FX_RING, V4{.55f, .6f, .8f, 0} * (.5f * (1 - ring / 34)), {.06f, 0, 0, 0}); return true; }
    if (q.kind == TR_NEEDLES) { const int n = std::max(1, (int)std::lround(L / (2 * NEEDLE_R)) + 1); for (int j = 0; j < n; j++) { const V3 p = a + d * (L * (n > 1 ? j / (float)(n - 1) : .5f)); const float u = g - (int)(q.v * j), h = hash2(j, 9); if (u < -LUMP_FALL || u > LUMP_LIES) continue; const float y = u < 0 ? LUMP_UP * (1 - (1 + u / LUMP_FALL) * (1 + u / LUMP_FALL)) : 0, melt = u < 0 ? 1 : 1 - sm(u / LUMP_LIES), squash = u < 0 ? 1 : .42f; f.draws.push_back({thingMesh(TM_SNOWBALL), translate({p.x, y + LUMP * squash * melt * .8f, p.z}) * rotY(h * 6) * scale(V3{1.05f, squash, 1.05f} * (LUMP * std::max(.05f, melt))), {1, 1, 1, 0}}); if (u < 0) flat(p, 0, .4f, .4f, FX_BLOB, {.004f, .004f, .010f, .5f * (1 + u / LUMP_FALL)}, {}); } return true; }
    return false; }

void Director::zenDraw(Frame& f) const {
    if (strolls.empty() || mode != M_PLAY) return;
    for (const Stroll& s : strolls) { const Actor* a = nullptr; for (const Actor& q : actors) if (q.name == s.who) a = &q; if (!a) continue; if (s.stops.size() == 1 && s.stops[0].clip == "sit") f.draws.push_back({thingMesh(TM_SNOWCAP), translate({a->x, a->lift + 1.02f * a->scale, a->z + .02f}) * scale({a->scale, a->scale, a->scale}), {1, 1, 1, 0}});   // it has been falling on him for a long time
        if (&s != &strolls[0]) continue;
        for (size_t i = 0; i + 1 < s.stops.size(); i++) if (s.stops[i].clip == "pick") {   // the red leaf that he bends for. There is always another one
            bool taken = false; for (const Stroll& r : strolls) if (r.stops.size() == s.stops.size()) { const Where e = whereIs(r, (float)w.wtick); taken |= (e.stop == (int)i && e.t > s.stops[i].pause * LEAF_UP) || (e.stop < 0 && e.along > 0 && std::hypot(e.x - s.stops[i].x, e.z - s.stops[i].z) < 5 && e.z < s.stops[i].z); }
            const auto &p = s.stops[i], &r = s.stops[i + 1]; const float D = std::max(.01f, std::hypot(r.x - p.x, r.z - p.z)); if (!taken) f.draws.push_back({thingMesh(TM_LEAF), translate({p.x + (r.x - p.x) / D * LEAF_AT, .05f, p.z + (r.z - p.z) / D * LEAF_AT}) * rotY(.6f), {1, 1, 1, 0}}); } } }
}  // namespace sol
