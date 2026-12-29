// THE FIRST CUT, SEEN (the user: "faudrait montrer un petit éclair, genre critical hit, comme avec Onimusha").
// The cut that leaves the sheath (sim.h, FIRST_K) is a flash of lightning: it falls once through whoever is struck, with one long thin line of light where the blade
// has passed, and it is over in a third of a second. Small as long as that cut is worth two; the great one is for whoever holds THE FIRST WORD (GF_FIRST; the user), or THE SHEATH has put the sword back. White: neither the gold of what is certain nor the blue of what is not.
// And THE SHEATH (GF_SHEATH): while she stands still a thin light climbs along the sheath at her hip, and nothing else: no number (the user asked for that too).
#include "director.h"
#include <cmath>
using namespace st;
namespace sol {
namespace {
const float CRIT_T = .34f, CRIT_FAR = 4.5f;                                   // how long it lasts; farther from her than that, it is not her blade
const float BOLT_HIGH = 3.4f, BOLT_WILD = .34f, LINE_HALF = 2.5f, LINE_TILT = .42f; const int BOLT_PARTS = 7, BOLT_ARMS = 3, BOLT_RATE = 24;
const float CRIT_SMALL = .5f;                                                 // its size when that cut is worth two
const size_t CRITS = 6;                                                          // at most so many at once: one cut may reach several of them
const int GLEAM_FROM = 12, GLEAM_IN = 14; const float HIP_SIDE = .24f, HIP_H = .86f, HIP_AHEAD = .16f, TIP_BACK = .62f, TIP_H = .50f, GLEAM_NEAR = 1.2f;   // the sheath: at her left hip, its end behind her; drawn a little nearer than she is
}
// She has just struck somebody at p. Was it with the cut that draws the sword? -> how big the flash is, 0 when there is none
float Director::critical(V3 p) {
    if (now - firstAt >= FIRST_LANDS || std::hypot(p.x - w.p.x, p.z - w.p.z) > CRIT_FAR) return 0; if (crits.size() >= CRITS) crits.erase(crits.begin()); const float big = firstGreat ? 1 : CRIT_SMALL; crits.push_back({p, now, big}); return big; }

void Director::flashDraw(Frame& f) {
    const float t = (float)now, jump = std::floor(t * BOLT_RATE); auto wild = [&](float a) { const float v = std::sin(a * 127.1f + jump * 3.7f) * 43758.5f; return (v - std::floor(v)) * 2 - 1; };
    auto line = [&](V3 a, V3 b, float wide, V4 col, int kind = FX_THREAD) { const V3 d = b - a, eye = norm(f.eye - (a + b) * .5f), side = norm(cross(d, eye)); Fx e; e.c = (a + b) * .5f; e.u = side * wide; e.v = d * .5f; e.kind = kind; e.col = col; f.fx.push_back(e); };
    const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)};
    for (size_t i = 0; i < crits.size();) { const float u = (float)(now - crits[i].at) / CRIT_T; if (u >= 1 || u < 0) { crits.erase(crits.begin() + (long)i); continue; }
        const float big = crits[i].big; const V3 p = crits[i++].p, near = norm(f.eye - (p + V3{0, 1, 0})) * .7f, mid = p + V3{0, 1.05f, 0} + near; const float k = (1 - u) * (1 - u), wide = .4f + .6f * big, open = std::min(1.f, u * 6 + .35f);
        const V3 blade = (right * std::cos(LINE_TILT) + V3{0, 1, 0} * std::sin(LINE_TILT)) * (LINE_HALF * big * open);                     // where the blade has passed
        line(mid - blade, mid + blade, .26f * k * big + .02f, V4{.7f, 1.0f, 1.7f, 0} * k, FX_GLOW); line(mid - blade, mid + blade, .07f * k * wide + .008f, V4{4.2f, 4.4f, 4.8f, 0} * k, FX_GLOW);
        if (u < .75f) { const float b = 1 - u / .75f; V3 a = p + near + right * (.7f + .3f * wild(p.x)) + V3{0, BOLT_HIGH * (.35f + .65f * big), 0}; const V3 foot = p + near * .6f + V3{0, .05f, 0}, top = a;      // the lightning
            for (int q = 1; q <= BOLT_PARTS; q++) { const float s = q / (float)BOLT_PARTS, j = q == BOLT_PARTS ? 0 : BOLT_WILD * wide * wild(q * 1.9f + p.z); const V3 n = top + (foot - top) * s + right * j; line(a, n, .16f * b * wide, V4{.6f, 1.0f, 2.0f, 0} * b); line(a, n, .055f * b * wide + .008f, V4{4, 4.2f, 4.6f, 0} * b);
                if (q % 2 == 0 && q / 2 <= BOLT_ARMS) { const V3 out = n + right * (.75f * wide * wild(q * 5.3f)) + V3{0, -.35f + .30f * wild(q * 7.1f), 0}; line(n, out, .030f, V4{2.2f, 2.8f, 4.0f, 0} * b); } a = n; } }
        Fx g; g.c = mid; g.u = right * ((1.1f + .5f * u) * wide); g.v = V3{0, (1.1f + .5f * u) * wide, 0}; g.kind = FX_GLOW; g.col = V4{.9f, 1.1f, 1.6f, 0} * (k * .7f * big); f.fx.push_back(g); f.lights.push_back({p + V3{0, 1.2f, 0}, V3{2.2f, 2.6f, 3.6f} * (k * big), 6.5f * wide, 0, false}); }
    if (const Player& p = w.p; mode == M_PLAY && p.still > GLEAM_FROM) {
        const float in = clamp((p.still - GLEAM_FROM) / (float)GLEAM_IN, 0, 1), full = clamp((p.still - GLEAM_FROM) / (float)(STILL_T - GLEAM_FROM), 0, 1); const V3 ahead{p.dx, 0, p.dz}, left{p.dz, 0, -p.dx}, o = V3{p.x, herGround(p.x, p.z), p.z} + left * HIP_SIDE, near = norm(f.eye - (o + V3{0, HIP_H, 0})) * GLEAM_NEAR;
        const V3 hilt = o + ahead * HIP_AHEAD + V3{0, HIP_H, 0} + near, tip = o - ahead * TIP_BACK + V3{0, TIP_H, 0} + near, at = tip + (hilt - tip) * full;
        line(tip, hilt, .022f, V4{.10f, .14f, .22f, .35f} * in); line(tip, at, .024f, V4{1.5f, 1.9f, 2.5f, 0} * in); Fx g; g.c = at; g.u = right * .10f; g.v = V3{0, .10f, 0}; g.kind = FX_GLOW; g.col = V4{1.3f, 1.7f, 2.4f, 0} * in; f.fx.push_back(g); } }
}  // namespace sol
