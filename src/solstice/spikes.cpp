// spikes.cpp — a hole in the ice (H_HOLE): an EXPLOSION THAT FROZE AS IT WAS, so that one sees at once that one must not walk into it (the user:
// "faut que ça soit clair", then, of a neat crown of spikes: "ça a l'air d'un piège où on a mis des piques"). So nothing here
// is in order: the ice of the lake is broken into slabs, thrown up on edge, one side more than the other; the water that flew up is caught in
// twisted tongues, with its last drops; and splinters hang in the air where they were flying. It bursts out in a few ticks, then stops dead.
// She leaps over it (LEAP_H, 1.05 metres), so nothing in it is higher than TOP, and less at the edge, where she is lower.
// The rule is the old one (FALL_R in sim.cpp): it hurts in the middle, a leap goes over it. Desiris glides over it. Picture only.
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
// ---- what flies up (the user's idea, "à la Saint Seiya"; then, of needles as long as spears: "plus fins, plus petits"): from the very place that hurts, small CUT CRYSTALS
// of ice go up into the sky, turning, each facet its own blue, between threads of light as thin as a hair, as long as the hole is open. Many at once as it bursts, then a few at a time.
const int GEMS = 40, HAIRS = 16, BURST_GEMS = 30, BURST_HAIRS = 14;
const float SKY = 8.5f, PLUME_R = .50f, GEM_T = 78, HAIR_T = 30, HAIR_W = .011f;      // metres; ticks from the ice to the sky; how wide a hair is
int gemMesh(int k) {   // a long crystal with six sides, a point at each end, one longer than the other
    static int M[3] = {-1, -1, -1}; if (M[k] >= 0) return M[k];
    Builder b; const uint32_t C[4] = {0x2f7fe0, 0x7cc4f8, 0xe8f7ff, 0x4aa0ee}; const float G[4] = {.45f, .75f, 1.25f, .60f}; const V3 top{.06f * k, 1, 0}, low{0, -.62f, .05f * k}; V3 up[6], dn[6];
    for (int i = 0; i < 6; i++) { const float a = PI / 3 * i, r = .30f + .10f * hash2(k * 9 + 3, i); up[i] = {std::sin(a) * r, .34f + .16f * hash2(k, i + 30), std::cos(a) * r}; dn[i] = {std::sin(a) * r * .92f, -.16f - .12f * hash2(k, i + 50), std::cos(a) * r * .92f}; }
    for (int i = 0; i < 6; i++) { const int j = (i + 1) % 6, q = (i * 3 + k) % 4; const Mat m = ice(C[q], G[q]), n = ice(C[(q + 1) % 4], G[(q + 1) % 4]), o = ice(C[(q + 3) % 4], G[(q + 3) % 4]); b.tri(up[i], up[j], top, m); b.tri(dn[i], dn[j], up[j], n); b.tri(dn[i], up[j], up[i], n); b.tri(dn[j], dn[i], low, o); }
    return M[k] = gfxMesh(b.v, b.i); }
}  // namespace
void Director::spikesDraw(Frame& f) const {
    for (const Soft<Haz>& h : B.h) if (h.on && h.kind == H_HOLE) {
        const float age = std::max(0.f, LIVES - h.t), u = clamp(age / BURSTS, 0, 1), out = .12f + .88f * (1 - (1 - u) * (1 - u) * (1 - u)), melt = clamp(h.t / MELTS, 0, 1); if (age <= 0 || melt < .02f) continue;   // thrown out, and stopped at once: it does not settle
        const int kind = (int)(std::fabs(h.x * 13 + h.z * 29)) % KINDS; const float wide = h.r / 1.15f * out; f.draws.push_back({mesh(kind), translate({h.x, 0, h.z}) * rotY(h.x * 5 + h.z * 3) * scale({wide, out * melt, wide}), {1, 1, 1, 0}});
        const float cold = std::exp(-std::max(0.f, age - BURSTS) * .09f); f.lights.push_back({{h.x, .6f, h.z}, V3{.45f, .95f, 1.35f} * ((.7f + 2.2f * cold * u) * melt), 2.8f, 0, false});      // a flash as the cold takes it
        const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}; const int seed = (int)(h.x * 71 + h.z * 137);
        auto from = [&](int q, int i) { const float an = 2 * PI * hash2(q, i + 40), r = PLUME_R * std::sqrt(hash2(q, i + 200)); return V3{h.x + std::sin(an) * r, 0, h.z + std::cos(an) * r}; };   // v below: 0 it leaves the ice, 1 it is gone
        auto gem = [&](int q, int i, float v, float big) { const float k = std::min(1.f, v * 8) * clamp((1 - v) * 3, 0, 1), size = (.045f + .075f * hash2(q, i + 220) * hash2(q, i + 230)) * big * k; if (size < .006f) return; V3 p = from(q, i); const float out = 1 + .7f * v; p = {h.x + (p.x - h.x) * out, .15f + SKY * std::pow(v, 1.15f) * (.65f + .35f * hash2(q, i + 250)), h.z + (p.z - h.z) * out};
            f.draws.push_back({gemMesh((q + i) % 3 < 0 ? 0 : (q + i) % 3), translate(p) * rotY(i * 2.1f + v * 9) * rotX(.5f * (hash2(q, i + 260) - .5f) + .35f * std::sin(v * 11 + i)) * scale({size * .8f, size * 1.7f, size * .8f}), {1, 1, 1, 0}}); };
        auto hair = [&](int q, int i, float v, float a) { const float k = std::min(1.f, v * 7) * clamp((1 - v) * 3, 0, 1) * a, len = .5f + 1.5f * hash2(q, i + 270); if (k < .03f) return; V3 p = from(q, i + 500); const float y = SKY * std::pow(v, 1.3f); Fx e; e.c = {p.x, std::max(len * .5f, y), p.z}; e.u = right * HAIR_W; e.v = {0, len * .5f, 0}; e.kind = FX_BEAM; e.col = V4{.75f, 1.35f, 1.9f, 0} * k; e.par = {.8f, .1f, .5f, 0}; f.fx.push_back(e); };
        for (int i = 0; i < BURST_GEMS; i++) { const float v = (age - 6 * hash2(seed, i + 100)) / (GEM_T * (.45f + .35f * hash2(seed, i + 120))); if (v > 0 && v < 1) gem(seed, i, v, 1.35f); }
        for (int i = 0; i < BURST_HAIRS; i++) { const float v = (age - 6 * hash2(seed, i + 140)) / (HAIR_T * (.7f + .5f * hash2(seed, i + 160))); if (v > 0 && v < 1) hair(seed, i, v, 1); }
        auto again = [&](int i, float flight, int salt, auto draw) { const float period = flight * (1.2f + .9f * hash2(seed + salt, i)), clock = (age - 8) / period + hash2(seed + salt, i + 20), turn = std::floor(clock), v = (clock - turn) * period / flight; if (age < 8 || v >= 1 || (turn < 1 && age < 8 + v * flight)) return; draw((seed + salt + (int)turn * 31) & 0xffff, i, v); };
        for (int i = 0; i < GEMS; i++) again(i, GEM_T, 0, [&](int q, int j, float v) { gem(q, j, v, melt); });
        for (int i = 0; i < HAIRS; i++) again(i, HAIR_T, 900, [&](int q, int j, float v) { hair(q, j, v, .8f * melt); });
        Fx g; g.c = {h.x, SKY * .32f, h.z}; g.u = right * (PLUME_R * 1.25f); g.v = {0, SKY * .32f, 0}; g.kind = FX_BEAM; g.col = V4{.30f, .75f, 1.15f, 0} * ((.025f + .8f * cold * u) * melt); g.par = {1.6f, .1f, 0, 0}; f.fx.push_back(g); } }
// ---- the wave of Desiris (the user's idea): the Doctor's goes out in gold, hers answers it in ice. A crest of small crystals that leans the way it goes; where the two of them cross, they strike each other.
// Before it leaves, pale circles round her feet say so. It wounds nobody: it is blue.
const float CREST_GAP = .30f, CREST_H = .30f, OUT_OF_ROOM = 1.2f; const int CREST_MOST = 84, CLASH_GEMS = 7;
bool Director::iceWave(Frame& f, const Soft<Haz>& h) const {
    if (!icy(w, h)) return false; const float R = ringAt(h, h.t), t = (float)now, room = w.b.round > 0 ? w.b.round + OUT_OF_ROOM : 1e9f; auto ring = [&](float r, float wide, V4 c, float y) { Fx e; e.c = {h.x, y, h.z}; e.u = {r, 0, 0}; e.v = {0, 0, r}; e.kind = FX_RING; e.col = c; e.par = {wide / r, 0, 0, 0}; f.fx.push_back(e); };
    if (R < 0) { for (int q = 1; q <= 2; q++) ring(q * 1.1f, .12f, V4{.35f, .95f, 1.5f, 0} * (.28f + .22f * std::sin(t * 11 - q * 1.6f)), .04f); f.lights.push_back({{h.x, .8f, h.z}, {.6f, 1.3f, 1.9f}, 3.0f, 0, false}); return true; }
    const float left = w.b.round > 0 ? clamp((w.b.round + std::hypot(h.x, h.z) + .6f - R) / 1.6f, 0, 1) : clamp(h.t / 24.f, 0, 1); if (left <= 0) return true;
    ring(R + .3f, .55f, V4{.75f, 1.8f, 2.7f, 0} * left, .05f);   // one ring and no more: his has two already
    const int n = std::min(CREST_MOST, (int)(2 * PI * R / CREST_GAP)); for (int q = 0; q < n; q++) { const float a = (q + .6f * hash2(q, 5)) * 2 * PI / n, r = R + .16f * (hash2(q, 9) - .5f), x = h.x + std::sin(a) * r, z = h.z + std::cos(a) * r; if (std::hypot(x, z) > room) continue; const float H = CREST_H * (.55f + .8f * hash2(q, 13)) * left; f.draws.push_back({gemMesh(q % 3), translate({x, H * .45f, z}) * rotY(a) * rotX(.55f) * scale({H * .62f, H, H * .62f}), {1, 1, 1, 0}}); }
    for (int q = 0; q < 6; q++) f.lights.push_back({{h.x + std::sin(q * PI / 3) * R, .6f, h.z + std::cos(q * PI / 3) * R}, V3{.6f, 1.5f, 2.4f} * left, 3.0f, 0, false});
    for (const Soft<Haz>& o : B.h) if (o.on && o.kind == H_RING && !icy(w, o)) { const float Q = ringAt(o, o.t), dx = o.x - h.x, dz = o.z - h.z, d = std::hypot(dx, dz); if (Q <= 0 || d < .1f || d > R + Q || d < std::fabs(R - Q)) continue;      // two circles cross in two points
        const float al = (d * d + R * R - Q * Q) / (2 * d), up = std::sqrt(std::max(0.f, R * R - al * al)); for (int s = -1; s <= 1; s += 2) { const float x = h.x + (dx * al - dz * up * s) / d, z = h.z + (dz * al + dx * up * s) / d; if (std::hypot(x, z) > room) continue;
            f.lights.push_back({{x, .9f, z}, {2.6f, 2.8f, 3.0f}, 3.4f, 0, false}); for (int k = 0; k < CLASH_GEMS; k++) { const float v = std::fmod(t * 2.6f + hash2(k, 3), 1.f), a = 2 * PI * hash2(k + (int)(t * 2.6f + hash2(k, 3)) * 7, 21), size = .11f * (1 - v); f.draws.push_back({gemMesh(k % 3), translate({x + std::sin(a) * v * .8f, .2f + 1.7f * v, z + std::cos(a) * v * .8f}) * rotY(a + v * 8) * rotX(v * 5) * scale({size, size * 1.7f, size}), {1, 1, 1, 0}}); } } }
    return true; }
}  // namespace sol
