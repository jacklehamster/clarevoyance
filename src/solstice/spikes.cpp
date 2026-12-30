// spikes.cpp — a hole in the ice (H_HOLE): the bomb has burst, and the water that flew up froze as it was. Spears of ice stand in the middle of
// the hole, leaning outwards, sharp, so that one sees at once that one must not walk into it (the user: "faut que ça soit clair. Genre mets des
// piques qui sortent"). The rule is the old one (FALL_R in sim.cpp): it hurts in the middle, a leap goes over it. Picture only.
#include <algorithm>
#include <cmath>
#include "../stage/build.h"
#include "director.h"
using namespace st;
namespace sol {
namespace {
const int KINDS = 3, SPEARS = 11, SPLINTERS = 9;
const float GROWS = 7, MELTS = 40, LIVES = 600, OVER = .28f;                 // ticks: how fast they shoot up, how long they take to go, how long a hole lives; how much too far they go first
const float FOOT = .30f, REACH = .92f, TALL = 1.05f, SMALL = .52f;           // metres: how far from the middle they stand, how far their tips lean, how high
int mesh(int kind) {
    static int M[KINDS] = {-1, -1, -1}; if (M[kind] >= 0) return M[kind];
    Builder b; const Mat deep{hex(0x3f7fc0), M_PLAIN, .10f, 0, 0}, pale{hex(0xa8d8f8), M_PLAIN, .30f, 0, 0}, tip{hex(0xf2fcff), M_PLAIN, .85f, 0, 0};
    auto spear = [&](V3 a, V3 z, float r, int k) { const V3 m = lerp(a, z, .38f + .16f * hash2(k, 5)), n = lerp(a, z, .78f); b.tube(a, m, r * .82f, r, 5, deep, false); b.tube(m, n, r, r * .42f, 5, pale, false); b.tube(n, z, r * .42f, .002f, 5, tip, false); };
    for (int i = 0; i < SPEARS; i++) { const int k = i * 7 + kind * 53; const float a = 2 * PI * (i + .7f * hash2(k, 1)) / SPEARS, out = i % 3 ? REACH * (.72f + .4f * hash2(k, 2)) : .30f, h = TALL * (i % 3 ? .55f + .35f * hash2(k, 3) : .80f + .30f * hash2(k, 3)), s = std::sin(a), c = std::cos(a), foot = i % 3 ? FOOT : FOOT * .4f;
        spear({s * foot, -.10f, c * foot}, {s * out, h, c * out}, .070f + .035f * hash2(k, 4), k); }
    for (int i = 0; i < SPLINTERS; i++) { const int k = i * 11 + kind * 71 + 400; const float a = 2 * PI * (i + .8f * hash2(k, 1)) / SPLINTERS, r = .72f + .22f * hash2(k, 2), s = std::sin(a), c = std::cos(a); spear({s * r, -.06f, c * r}, {s * (r + .30f), SMALL * (.45f + .55f * hash2(k, 3)), c * (r + .30f)}, .040f + .02f * hash2(k, 4), k); }   // round the edge
    return M[kind] = gfxMesh(b.v, b.i); }
}  // namespace
void Director::spikesDraw(Frame& f) const {
    for (const Soft<Haz>& h : B.h) if (h.on && h.kind == H_HOLE) {
        const float age = std::max(0.f, LIVES - h.t), u = clamp(age / GROWS, 0, 1), up = u < 1 ? u * (1 + OVER) : 1 + OVER * std::exp(-(age - GROWS) * .22f) * std::cos((age - GROWS) * .55f), k = up * clamp(h.t / MELTS, 0, 1); if (k < .02f) continue;
        const int kind = (int)(std::fabs(h.x * 13 + h.z * 29)) % KINDS; const float wide = h.r / 1.15f * (.55f + .45f * std::min(1.f, k)); f.draws.push_back({mesh(kind), translate({h.x, 0, h.z}) * rotY(h.x * 5 + h.z * 3) * scale({wide, k, wide}), {1, 1, 1, 0}});
        f.lights.push_back({{h.x, .5f, h.z}, V3{.35f, .85f, 1.25f} * (.7f * std::min(1.f, k)), 2.6f, 0, false}); } }
}  // namespace sol
