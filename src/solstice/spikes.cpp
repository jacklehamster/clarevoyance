// spikes.cpp — a hole in the ice (H_HOLE): an EXPLOSION THAT FROZE AS IT WAS, so that one sees at once that one must not walk into it (the user:
// "faut que ça soit clair", then, of a neat crown of spikes: "ça a l'air d'un piège où on a mis des piques"). So nothing here
// is in order: the ice of the lake is broken into slabs, thrown up on edge, one side more than the other; the water that flew up is caught in
// twisted tongues, with its last drops; and splinters hang in the air where they were flying. It bursts out in a few ticks, then stops dead.
// She leaps over it (LEAP_H, 1.05 metres), so nothing in it is higher than TOP, and less at the edge, where she is lower.
// The rule is the old one (FALL_R in sim.cpp): it hurts in the middle, a leap goes over it. Picture only.
#include <algorithm>
#include <cmath>
#include "../stage/build.h"
#include "director.h"
using namespace st;
namespace sol {
namespace {
const int KINDS = 4, SLABS = 9, TONGUES = 10, SPLINTERS = 34, STEPS = 7;
const float BURSTS = 9, MELTS = 40, LIVES = 600;                             // ticks: how long it flies before the cold stops it, how long it takes to go, how long a hole lives
const float TOP = .80f, WIDE = 2.0f;                                         // metres: how high it may stand in the middle; how far from there it would come down to nothing
const float LEAN = .45f;                                                      // how much more of it goes to one side
Mat ice(uint32_t c, float glow) { return {hex(c), M_PLAIN, glow, 0, 0}; }
V3 under(V3 p) { const float r = std::sqrt(p.x * p.x + p.z * p.z) / WIDE, top = std::max(.12f, TOP * (1 - r * r)); if (p.y > 0) p.y = top * std::tanh(p.y / top * .92f); return p; }
V3 turned(V3 p, float yaw, float pitch, float roll) { float c = std::cos(roll), s = std::sin(roll); p = {p.x * c - p.y * s, p.x * s + p.y * c, p.z}; c = std::cos(pitch); s = std::sin(pitch); p = {p.x, p.y * c + p.z * s, -p.y * s + p.z * c}; c = std::cos(yaw); s = std::sin(yaw); return {p.x * c + p.z * s, p.y, -p.x * s + p.z * c}; }
// A piece of the ice of the lake, with a broken outline: snow on it, blue where it broke. at: its middle.
void slab(Builder& b, V3 at, float yaw, float pitch, float roll, float size, float thick, int k) {
    const int n = 5 + (int)(hash2(k, 1) * 2.9f); V3 up[8], low[8]; for (int i = 0; i < n; i++) { const float a = 2 * PI * (i + .55f * hash2(k, i + 10)) / n, r = size * (.55f + .65f * hash2(k, i + 20)); const V3 p{std::sin(a) * r, 0, std::cos(a) * r * .72f}; up[i] = at + turned(p + V3{0, thick * .5f, 0}, yaw, pitch, roll); low[i] = at + turned(p * .86f - V3{0, thick * .5f, 0}, yaw, pitch, roll); }
    const Mat top = ice(0x8fccf4, .42f), side = ice(0x3f94e0, .60f), under = ice(0x2a6fb8, .25f); for (int i = 1; i + 1 < n; i++) { b.tri(up[0], up[i], up[i + 1], top); b.tri(low[0], low[i + 1], low[i], under); }
    for (int i = 0; i < n; i++) { const int j = (i + 1) % n; b.tri(up[i], low[i], low[j], side); b.tri(up[i], low[j], up[j], side); } }
int mesh(int kind) {
    static int M[KINDS] = {-1, -1, -1, -1}; if (M[kind] >= 0) return M[kind];
    Builder b; const int z = kind * 131; const float way = 2 * PI * hash2(z, 9); auto more = [&](float a) { return 1 + LEAN * std::cos(a - way); };
    for (int i = 0; i < SLABS; i++) { const int k = z + i * 7; const float a = 2 * PI * (i + 1.1f * hash2(k, 1)) / SLABS, m = more(a), r = (.62f + .34f * hash2(k, 2)) * (.8f + .2f * m), size = (.17f + .19f * hash2(k, 3)) * m, pitch = -(.35f + 1.0f * hash2(k, 4)) * std::min(1.2f, m);   // the edge near the hole is up
        slab(b, {std::sin(a) * r, size * .55f * std::sin(-pitch) - .02f, std::cos(a) * r}, a + .7f * (hash2(k, 5) - .5f), pitch, .8f * (hash2(k, 6) - .5f), size, .07f + .05f * hash2(k, 7), k); }
    for (int i = 0; i < TONGUES; i++) { const int k = z + i * 13 + 300; const float a = 2 * PI * (i + 1.3f * hash2(k, 1)) / TONGUES, m = more(a), h = (.65f + 1.0f * hash2(k, 2)) * m, far = (.35f + .75f * hash2(k, 3)) * m, w = .065f + .085f * hash2(k, 4), bend = 1.1f * (hash2(k, 5) - .5f), end = .62f + .42f * hash2(k, 6);   // up, then over, as water goes; where the cold caught it
        auto at = [&](float u) { const float q = a + bend * u, r = .10f + far * u; return under({std::sin(q) * r, h * 4 * u * (1 - .52f * u) * .52f - .05f, std::cos(q) * r}); };
        for (int s = 0; s < STEPS; s++) { const float u = s / (float)STEPS, v = (s + 1) / (float)STEPS; auto wide = [&](float x) { return std::max(.004f, w * (1 - x) * (1 + .45f * std::sin(x * 9 + k))); }; b.tube(at(u * end), at(v * end), wide(u), wide(v), 6, u < .3f ? ice(0x5fa8e0, .22f) : u < .7f ? ice(0xa4d6f6, .34f) : ice(0xeef9ff, .70f), false); }
        for (int d = 0; d < 3; d++) { const float u = end * (1.10f + .16f * d + .05f * hash2(k, d + 40)), r = .034f - .008f * d; V3 p = at(u); if (p.y > .05f) b.ball(p, {r, r * 1.3f, r}, 6, ice(0xe6f6ff, .60f)); } }   // the drops that had left it
    for (int i = 0; i < SPLINTERS; i++) { const int k = z + i * 17 + 700; const float a = 2 * PI * hash2(k, 1), m = more(a), r = (.35f + 1.05f * hash2(k, 2)) * m, y = .16f + 1.15f * hash2(k, 3) * m * (1.25f - .55f * r), l = .045f + .11f * hash2(k, 4) * hash2(k, 5); const V3 c = under({std::sin(a) * r, std::max(.08f, y), std::cos(a) * r}), out = norm(V3{std::sin(a), .55f + .5f * hash2(k, 6), std::cos(a)}), s = norm(cross(out, V3{hash2(k, 7) - .5f, 1, hash2(k, 8) - .5f})), t = cross(out, s);
        const V3 p0 = c + out * l * 1.5f, p1 = c - out * l * .7f + s * l * .55f, p2 = c - out * l * .5f - s * l * .35f + t * l * .45f, p3 = c - out * l * .9f - t * l * .40f; const Mat bright = ice(0xdff3ff, .50f), blue = ice(0x6fb4e6, .30f); b.tri(p0, p1, p2, bright); b.tri(p0, p2, p3, blue); b.tri(p0, p3, p1, bright); b.tri(p1, p3, p2, blue); b.tri(p0, p2, p1, bright); b.tri(p0, p3, p2, blue); b.tri(p0, p1, p3, bright); }
    return M[kind] = gfxMesh(b.v, b.i); }
// ---- the jets (the user's idea, thin as needles, "à la Saint Seiya"): from the very place that hurts, splinters of ice go on flying straight up into the sky, as long as the
// hole is open. The first ones, as it bursts, are long and all together; then a few at a time.
const int JETS = 30, FIRST = 16; const float SKY = 8.5f, PLUME_R = .42f, PLUME_T = 34, FIRST_T = 26;      // how many, how many in the first burst; metres; ticks from the ice to the sky
int needleMesh() { static int M = -1; if (M >= 0) return M; Builder b; const Mat blue = ice(0x58a8ea, .55f), pale = ice(0xb4e0fb, .80f), white = ice(0xf6fdff, 1.2f); b.tube({0, 0, 0}, {0, .30f, 0}, .012f, .055f, 5, blue, false); b.tube({0, .30f, 0}, {0, .62f, 0}, .055f, .040f, 5, pale, false); b.tube({0, .62f, 0}, {0, 1, 0}, .040f, .001f, 5, white, false); return M = gfxMesh(b.v, b.i); }
}  // namespace
void Director::spikesDraw(Frame& f) const {
    for (const Soft<Haz>& h : B.h) if (h.on && h.kind == H_HOLE) {
        const float age = std::max(0.f, LIVES - h.t), u = clamp(age / BURSTS, 0, 1), out = .12f + .88f * (1 - (1 - u) * (1 - u) * (1 - u)), melt = clamp(h.t / MELTS, 0, 1); if (age <= 0 || melt < .02f) continue;   // thrown out, and stopped at once: it does not settle
        const int kind = (int)(std::fabs(h.x * 13 + h.z * 29)) % KINDS; const float wide = h.r / 1.15f * out; f.draws.push_back({mesh(kind), translate({h.x, 0, h.z}) * rotY(h.x * 5 + h.z * 3) * scale({wide, out * melt, wide}), {1, 1, 1, 0}});
        const float cold = std::exp(-std::max(0.f, age - BURSTS) * .09f); f.lights.push_back({{h.x, .6f, h.z}, V3{.45f, .95f, 1.35f} * ((.7f + 2.2f * cold * u) * melt), 2.8f, 0, false});      // a flash as the cold takes it
        const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}; auto jet = [&](float x, float z, float v, float len, float thick, float a) {   // v: 0 it leaves the ice, 1 it is gone
            const float y = SKY * std::pow(v, 1.35f), k = std::min(1.f, v * 9) * clamp((1 - v) * 3.5f, 0, 1) * a; if (k < .03f) return; f.draws.push_back({needleMesh(), translate({x, y, z}) * rotY(x * 40 + v * 7) * scale({thick * k, len * k, thick * k}), {1, 1, 1, 0}});
            const float tail = len * (1.1f + 2.2f * v); Fx e; e.c = {x, std::max(.05f, y - tail * .5f + len * .4f), z}; e.u = right * (.012f + .022f * thick); e.v = {0, tail * .5f, 0}; e.kind = FX_BEAM; e.col = V4{.55f, 1.15f, 1.7f, 0} * (k * .75f); e.par = {1.2f, .2f, .3f, 0}; f.fx.push_back(e); };
        const int seed = (int)(h.x * 71 + h.z * 137); if (age < FIRST_T * 1.4f) for (int i = 0; i < FIRST; i++) { const float an = 2 * PI * hash2(seed, i + 60), r0 = PLUME_R * std::sqrt(hash2(seed, i + 80)), v = (age - 5 * hash2(seed, i + 100)) / (FIRST_T * (.8f + .4f * hash2(seed, i + 120))); if (v > 0 && v < 1) jet(h.x + std::sin(an) * r0, h.z + std::cos(an) * r0, v, 1.5f + .9f * hash2(seed, i + 140), .62f, 1); }
        for (int i = 0; i < JETS; i++) { const float period = PLUME_T * (1.5f + 1.1f * hash2(seed, i)), clock = (age - 8) / period + hash2(seed, i + 20), turn = std::floor(clock), v = (clock - turn) * period / PLUME_T; if (age < 8 || v >= 1 || (turn < 1 && age < 8 + v * PLUME_T)) continue; const int q = seed + (int)turn * 31; const float an = 2 * PI * hash2(q, i + 40), r0 = PLUME_R * std::sqrt(hash2(q, i + 200)); jet(h.x + std::sin(an) * r0, h.z + std::cos(an) * r0, v, .55f + .75f * hash2(q, i + 220), .30f + .25f * hash2(q, i + 240), melt); }
        Fx g; g.c = {h.x, SKY * .32f, h.z}; g.u = right * (PLUME_R * 1.25f); g.v = {0, SKY * .32f, 0}; g.kind = FX_BEAM; g.col = V4{.30f, .75f, 1.15f, 0} * ((.07f + .9f * cold * u) * melt); g.par = {1.6f, .1f, 0, 0}; f.fx.push_back(g); } }
}  // namespace sol
