// maize.cpp — the great field (start of chapter 9), between the White City and the bridge of the twins. The user: "un truc qui manque c'est un
// paysage avec un champ… Clare qui traverse. C'est plus open."
//
// It is no corridor: nearly fifty metres of maize from one fence to the other, and she goes where she likes. The wind goes over it in long waves,
// the leaves lie down where she walks, and her trail stays behind her for half a minute (M_CROP in shaders.h, drawn from the same picture as the
// footprints in the snow). Round it, other fields, like a quilt; ahead, a cloud of wool and the rain, that hangs from it in threads.
// The camera is LOW and the maize taller than she is (the user: "comme ça on voit pas trop ce qu'y a devant, c'est mystérieux"): leaves, sky, and
// whatever is taller than the leaves. In the middle, a great crop circle (their idea too). From inside it is only a ring and clumps that were left
// standing; at its heart the camera draws back a little (maizeLook), just enough to guess what was drawn: a round face that laughs with its eyes
// shut. Two other trails run in front of her, and one never sees who makes them. They are SMALL, and they have set a table for three. It is the
// twins, long before one sees them enormous: NO TEXT MAY SAY SO, nor what the circle is. The third chair is taken: the doll that they will hold.
//
// Her sword mows what is in front of her and a bomb a whole round (the user's idea; `maizeEvent`): what has been cut stays down.
//
// Theme `maize`. Commands: `flat X Z R` (nothing stands there), `pups X Z` (the two trails begin), `pups off X Z` (they run away to that place),
// `flush X Z` (the swallows go up). Props: teaparty, kiteoak, mill.
#include <algorithm>
#include <cmath>
#include <map>
#include "../stage/build.h"
#include "../stage/synth.h"
#include "director.h"
#include "regions.h"
#include "waits.h"
using namespace st;
namespace sol {
int swallow(int wing);   // rime.cpp
namespace {
const float HALF = 24, NEAR_Z = -8, FAR_Z = -176, TILE = 12, TALL = 2.05f;               // the field, one square of it, how high it stands: taller than she is (what stands between her and the viewer comes undone)
const float ROW = .80f, APART = .40f, FINE_R = 21, ROUGH_R = 74; const int KINDS = 4;     // metres; farther than that it is drawn with fewer leaves
const float TREAD_R = .95f, TREAD = .33f, PUP_R = .50f;                                   // how wide a trail is; how deep: less than what takes the stitches out of the ground
const float MOWN_AT = 1.65f, MOWN_ASIDE = .62f, MOWN_R = 1.10f, MOWN_BOMB = 1.70f, MOWN_NEAR = 24; const int MOWN_MOST = 120, MOWN_EVERY = 20;   // what her sword cuts: how far from her, how far aside, how wide; a bomb: times what it wounds. How many are remembered
const float PUP_AHEAD = 8.5f, PUP_SIDE = 3.4f, PUP_SPEED = 8.4f, PUP_FLEES = 10.5f, GIGGLE = 4.3f;
const float DT_PUP = 1.f / HZ, DOLL_GOES = 17, SAIL_TURN = .34f, FLUSH_T = 7; const int FLUSHED = 34, SKIMMING = 12;
const float RING_X = 0, RING_Z = -110, RING_R = 15.5f;                                    // the crop circle; the middle of a square of the field, so that it is cut evenly
const float HIS_X = 2.1f, HIS_Z = -143.4f, HIS_R = 5.2f;                                     // the small clearing of the scarecrow
const float RISE_D = 15, RISE_PITCH = .36f, RISE_FROM = .95f, RISE_TO = .55f, RISE_EASE = .034f, RISE_AIM = .08f;   // the camera only draws back a little (the user: "on a pas à lever trop la caméra"); between which parts of the radius; how much it looks at the middle
float sm(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
Mat cloth(uint32_t c, float e = 0) { return {hex(c), M_CLOTH, e, 0, 0}; }
Mat plain(uint32_t c, float e = 0) { return {hex(c), M_PLAIN, e, 0, 0}; }
Mat wood(uint32_t c) { return {hex(c), M_WOOD, 0, 0, 0}; }
Mat crop(uint32_t c, float k = 1) { return {hex(c, k), M_CROP, 0, 0, 0}; }
float outside(float x, float z) { return std::max(std::fabs(x) - HALF, std::max(z - NEAR_Z, FAR_Z - z)); }
// Whatever stands in the wind knows its own height above the ground.
void standing(Builder& b, size_t v0, float y0) { for (size_t i = v0; i < b.v.size(); i++) b.v[i].m[2] = (uint8_t)(255 * clamp((b.v[i].p.y - y0) / 4, 0, 1)); }
void leaf(Builder& b, V3 p, float a, float l, float up, const Mat& m, bool fine) {
    const V3 d{std::sin(a), 0, std::cos(a)}, s{d.z, 0, -d.x}, n = norm(V3{d.x * .35f, 1, d.z * .35f}), mid = p + d * (l * .45f) + V3{0, up, 0}, tip = p + d * l + V3{0, up - .30f * l, 0}; const float w = fine ? .066f : .085f;
    const uint32_t k = b.vert(p - s * (w * .5f), n, m); b.vert(p + s * (w * .5f), n, m); b.vert(mid - s * w, n, m); b.vert(mid + s * w, n, m); b.vert(tip, n, m);
    if (fine) b.i.insert(b.i.end(), {k, k + 1, k + 2, k + 1, k + 3, k + 2}); b.i.insert(b.i.end(), {k + 2, k + 3, k + 4}); if (!fine) b.i.insert(b.i.end(), {k, k + 1, k + 4}); }
// What was left standing in the circle: a thin ring, two eyes that are shut, and a very wide smile. Everything else was laid down.
bool his(float x, float z, float more = 0) { return std::hypot(x - HIS_X, z - HIS_Z) < HIS_R + more; }
bool laid(float x, float z) {
    if (his(x, z)) return true;
    const float u = (x - RING_X) / RING_R, v = (RING_Z - z) / RING_R, r = std::sqrt(u * u + v * v); if (r > 1) return false; if (r > .80f && r < .885f) return false;
    const float ex = std::fabs(u) - .33f, ey = v - .16f, e = std::sqrt(ex * ex + ey * ey); if (ey > -.02f && std::fabs(e - .17f) < .048f) return false;
    const float my = v + .02f, m = std::sqrt(u * u + my * my); return !(my < -.16f && std::fabs(m - .50f) < .055f); }
void flattened(Builder& b, V3 p, int id, int level) {   // all of it turned the same way round, as one does with a board and a rope
    static const uint32_t G[3] = {0xa4c2a0, 0x92b690, 0xb4ccb0}; const bool h = his(p.x, p.z); const float dx = p.x - (h ? HIS_X : RING_X), dz = p.z - (h ? HIS_Z : RING_Z), l = std::max(.01f, std::hypot(dx, dz)); const int n = level == 0 ? 4 : 2; for (int j = 0; j < n; j++) { const float a = .30f * (hash2(id, j) - .5f), tx = -dz / l + a * dx / l, tz = dx / l + a * dz / l, L = .75f + .35f * hash2(id, j + 3), w = level == 0 ? .055f : .12f; const V3 o = p + V3{.5f * (hash2(id, j + 7) - .5f), .035f + .05f * hash2(id, j + 5), .4f * (hash2(id, j + 9) - .5f)}, s{-tz * w, .02f, tx * w}, e = o + V3{tx * L, -.02f, tz * L}; b.quad(o - s, o + s, e + s * .4f, e - s * .4f, crop(G[(id + j) % 3])); } }
// One plant. `level`: 0 near her, 1 farther, 2 at the end of the field.
void plant(Builder& b, V3 p, int id, int level) {
    static const uint32_t G[5] = {0x3f7f4c, 0x4f9152, 0x347050, 0x5e9a58, 0x468a62}; const float h = TALL * (.84f + .30f * hash2(id, 1)), a = 6.2832f * hash2(id, 2); const Mat g = crop(G[id % 5]), stem = crop(0x587f4a), silk = crop(0xb04a50), top = crop(0xd8c4b4);
    const size_t v0 = b.v.size(); const float w = level == 0 ? .020f : .034f; const V3 s{std::sin(a) * w, 0, std::cos(a) * w}; b.quad(p - s, p + s, p + s * .6f + V3{0, h, 0}, p - s * .6f + V3{0, h, 0}, stem);
    const int n = level == 0 ? 7 : level == 1 ? 4 : 3; const float wide = level == 0 ? 1 : level == 1 ? 1.25f : 1.7f; for (int j = 0; j < n; j++) { const float u = (j + .5f) / n; leaf(b, p + V3{0, h * (.16f + .74f * u), 0}, a + j * 2.5f + .5f * hash2(id, j + 5), (.70f - .28f * u) * wide, .24f, g, level == 0); }
    if (level < 2) for (int j = 0; j < (level ? 1 : 3); j++) { const float c = a + j * 2.1f; b.tri(p + V3{-.016f, h - .03f, 0}, p + V3{.016f, h - .03f, 0}, p + V3{std::sin(c) * .10f, h + .24f, std::cos(c) * .10f}, top); }
    if (level == 0 && id % 3) { const float c = a + 1.1f; const V3 o = p + V3{std::sin(c) * .035f, h * .50f, std::cos(c) * .035f}, e = o + V3{std::sin(c) * .09f, .25f, std::cos(c) * .09f}; b.tube(o, lerp(o, e, .5f), .020f, .040f, 5, crop(0x9ab878), false); b.tube(lerp(o, e, .5f), e, .040f, .014f, 5, crop(0x9ab878), false); b.tri(e + V3{-.02f, -.01f, 0}, e + V3{.02f, -.01f, 0}, e + V3{std::sin(c) * .06f, .07f, std::cos(c) * .06f}, silk); }
    standing(b, v0, p.y); }
int tile(int kind, int level) {
    static int M[KINDS][3]; static bool ready = false; if (!ready) { ready = true; for (auto& m : M) for (int& q : m) q = -1; } int& m = M[kind][level]; if (m >= 0) return m; Builder b; int id = kind * 5000; const float row = level == 2 ? ROW * 2 : ROW, apart = level == 2 ? APART * 2 : APART;
    for (float x = -TILE / 2 + row / 2; x < TILE / 2; x += row) for (float z = -TILE / 2 + apart / 2; z < TILE / 2; z += apart) { id++; plant(b, {x + .20f * (hash2(id, 31) - .5f), 0, z + .30f * (hash2(id, 32) - .5f)}, id, level); }
    return m = gfxMesh(b.v, b.i); }
// The squares that the circle cuts are made one by one, where they stand.
bool cut(float x, float z) { const float h = TILE / 2, dx = std::max(0.f, std::fabs(x - RING_X) - h), dz = std::max(0.f, std::fabs(z - RING_Z) - h); const float ex = std::max(0.f, std::fabs(x - HIS_X) - h), ez = std::max(0.f, std::fabs(z - HIS_Z) - h); return std::hypot(dx, dz) < RING_R || std::hypot(ex, ez) < HIS_R; }
int ringTile(int id, float cx, float cz, int level) {
    static std::map<int, int> made; int& m = made.emplace(id * 3 + level, -1).first->second; if (m >= 0) return m; Builder b; int k = id * 7000; const float row = ROW / 2, apart = level == 2 ? APART * 2 : APART; int line = 0;
    for (float x = -TILE / 2 + row / 2; x < TILE / 2; x += row, line++) for (float z = -TILE / 2 + apart / 2; z < TILE / 2; z += apart) { k++; const V3 p{x + .12f * (hash2(k, 31) - .5f), 0, z + .20f * (hash2(k, 32) - .5f)}; const float X = p.x + cx, Z = p.z + cz; if (laid(X, Z)) { if (line % 2 == 0) flattened(b, {X, 0, Z}, k, level); continue; } if (line % 2 && std::hypot(X - RING_X, Z - RING_Z) > RING_R * .9f) continue; plant(b, {X, 0, Z}, k, level); }   /* what was left standing in it is thicker, or the drawing is not read */
    return m = gfxMesh(b.v, b.i); }
int sails() { static int M = -1; if (M >= 0) return M; Builder b; static const uint32_t C[6] = {0xc8ccd8, 0x9a4a58, 0x5a78b0, 0xd8d0c8, 0x7a5a98, 0x5a8a78}; b.ball({0, 0, .1f}, {.34f, .34f, .30f}, 10, wood(0x5a4034));
    for (int q = 0; q < 4; q++) { const M4 sv = b.xf; b.xf = sv * rotZ(q * PI / 2); b.box({0, 3.3f, 0}, {.09f, 3.3f, .07f}, wood(0x6a4c3a)); for (int j = 0; j < 5; j++) { b.box({.62f, 1.55f + j * 1.05f, .03f}, {.56f, .50f, .025f}, cloth(C[(j + q * 2) % 6]), 0, .10f); b.box({.62f, 1.03f + j * 1.05f, .05f}, {.60f, .03f, .03f}, wood(0x6a4c3a)); } b.xf = sv; } return M = gfxMesh(b.v, b.i); }
// A rag doll as long as a hand is wide: red hair, a blue coat with a yellow hem.
int ragDoll() { static int M = -1; if (M >= 0) return M; Builder b; const Mat skin = cloth(0xe8c8b0, .06f), red = cloth(0xc8342c, .14f), blue = cloth(0x2c4ca0, .12f), hem = cloth(0xe0b848, .10f), ink = plain(0x14101a); b.tube({0, 0, 0}, {0, .26f, 0}, .135f, .065f, 10, blue); b.tube({0, -.01f, 0}, {0, .035f, 0}, .142f, .138f, 10, hem);
    for (int q = -1; q <= 1; q += 2) { b.tube({q * .06f, .22f, .01f}, {q * .17f, .10f, .07f}, .030f, .026f, 6, blue); b.ball({q * .175f, .092f, .075f}, {.028f, .028f, .028f}, 6, skin); b.tube({q * .055f, .02f, .08f}, {q * .065f, .0f, .22f}, .030f, .028f, 6, cloth(0x6a4436)); b.ball({q * .038f, .375f, .098f}, {.013f, .015f, .008f}, 6, ink); }
    b.ball({0, .36f, 0}, {.105f, .110f, .100f}, 12, skin); b.ball({0, .395f, -.022f}, {.118f, .105f, .105f}, 12, red); for (int j = 0; j < 7; j++) { const float a = PI + (j - 3) * .36f; b.tube({std::sin(a) * .09f, .38f, std::cos(a) * .09f}, {std::sin(a) * .14f, .16f, std::cos(a) * .13f}, .030f, .016f, 5, red); } for (int j = 0; j < 4; j++) b.box({-.024f + j * .016f, .328f, .100f}, {.004f, .009f, .003f}, plain(0x7a2a30)); return M = gfxMesh(b.v, b.i); }
const float CHAIR_R = 1.12f, SEAT = .30f;
V3 seatAt(V3 p, float yaw, int j) { const float a = yaw + j * 2.0944f; return p + V3{std::sin(a) * CHAIR_R, 0, std::cos(a) * CHAIR_R}; }
}  // namespace
int millSails() { return sails(); }
float maizeGround(float x, float z) { const float d = outside(x, z); if (d < 1.5f) return 0; return sm((d - 1.5f) / 70) * (1.0f + 9 * vnoise(x * .017f, z * .017f, 3)); }
void maize(Set& s, Builder& b, int seed) {
    auto tint = [&](size_t v0, const std::function<V3(const V3&)>& f) { for (size_t i = v0; i < b.v.size(); i++) { const V3 c = f(b.v[i].p); b.v[i].c[0] = (uint8_t)(255 * clamp(c.x, 0, 1)); b.v[i].c[1] = (uint8_t)(255 * clamp(c.y, 0, 1)); b.v[i].c[2] = (uint8_t)(255 * clamp(c.z, 0, 1)); } };
    // the other fields: a quilt, each square with its own crop and its own hand (flax, poppies, buckwheat, clover, bare earth). Nothing of the colour of gold
    static const struct { uint32_t c; int hand; } CROPS[] = {{0x5f7fc0, 255}, {0x4c8458, 5}, {0xd2ced8, 255}, {0x9a3c4a, 255}, {0x3e7062, 2}, {0x745a78, 5}, {0x6c4c50, 2}, {0x86a88c, 5}, {0x8a70b0, 255}}; const float PX = 36, PZ = 31; int id = 0;
    for (float z = FAR_Z - 5 * PZ; z < NEAR_Z + 2.9f * PZ; z += PZ) for (float x = -HALF - 5 * PX; x < HALF + 5 * PX - 1; x += (std::fabs(x + HALF) < .1f ? 2 * HALF : PX)) { id++; const float w = std::fabs(x + HALF) < .1f ? 2 * HALF : PX; if (w > PX && z > FAR_Z - PZ + 1 && z < NEAR_Z - 1) continue; const auto& q = CROPS[w > PX && z < FAR_Z ? (z > FAR_Z - PZ - 1 ? 0 : 3) : (int)(hash2(id, 3, seed) * 9) % 9];   /* she leaves by a field of flax */ const size_t v0 = b.v.size(); b.ground(x, z, x + w, z + PZ, 4.5f, [](float a, float c) { return maizeGround(a, c) + .05f; }, {{1, 1, 1}, M_SNOW, 0, 0, q.hand / 255.f}); const float n = id * 3.7f; tint(v0, [&](const V3& p) { return hex(q.c) * (.80f + .35f * vnoise(p.x * .10f + n, p.z * .10f, 4)); });
        for (int e = 0; e < 2; e++) for (int j = 0; j < 9; j++) { if (hash2(id * 20 + j, e + 7) < .30f) continue; const V3 p = e ? V3{x, 0, z + PZ * (j + .5f) / 9} : V3{x + w * (j + .5f) / 9, 0, z}; if (outside(p.x, p.z) < 6 || (std::fabs(p.x) < 20 && p.z > 0) /* the viewer stands there */ || (std::fabs(p.x) < 5 && p.z < 0 && p.z > FAR_Z - 26)) continue; const float r = .9f + 1.1f * hash2(id * 20 + j, e + 9); b.ball(p + V3{0, maizeGround(p.x, p.z) + r * .4f, 0}, {r * 1.3f, r, r * 1.3f}, 7, {hex(j % 3 ? 0x2f5e4c : 0x3c6e50), M_LEAF, 0, 0, 0}, .16f, id + j); } }
    for (int j = 0; j < 26; j++) { const float x = (hash2(j, 41) - .5f) * 250, z = 40 - 330 * hash2(j, 42); if (outside(x, z) < 14) continue; const V3 p{x, maizeGround(x, z) - .1f, z}; if (j % 7 == 0) b.house(p, 6 * hash2(j, 43), {2.6f, 2.5f, 2.1f}, hex(0xc8beb4), hex(j % 2 ? 0x7a3a3c : 0x3c4c78), j); else b.birch(p, 4 + 4 * hash2(j, 44), j); }
    // the fence: two rails, with a way in and a way out, and poppies at its foot
    auto rail = [&](V3 p, V3 q) { const float L = len(q - p); const int n = std::max(1, (int)(L / 2.6f)); for (int j = 0; j <= n; j++) { const V3 o = lerp(p, q, j / (float)n); b.tube(o, o + V3{.05f * (hash2(j, 3) - .5f), 1.05f, 0}, .075f, .060f, 6, wood(0x7a6458)); if (j < n) for (int k = 0; k < 2; k++) { const V3 e = lerp(p, q, (j + 1) / (float)n), y{0, .48f + .42f * k + .05f * hash2(j, k + 4), 0}; b.tube(o + y, e + y, .042f, .042f, 5, wood(k ? 0x8a7466 : 0x74604f)); } } };
    const float F = HALF + .5f, Z0 = NEAR_Z + .5f, Z1 = FAR_Z - .5f; rail({-F, 0, Z0}, {-2.2f, 0, Z0}); rail({2.2f, 0, Z0}, {F, 0, Z0}); rail({-F, 0, Z0}, {-F, 0, Z1}); rail({F, 0, Z0}, {F, 0, Z1}); rail({-F, 0, Z1}, {-2.4f, 0, Z1}); rail({2.4f, 0, Z1}, {F, 0, Z1});
    for (int j = 0; j < 420; j++) { const float u = hash2(j, 61), e = .3f + 1.7f * hash2(j, 62); V3 p = j % 3 == 0 ? V3{(u - .5f) * 2 * F, 0, Z0 + e} : V3{(j % 2 ? F + e : -F - e), 0, lerp(Z0, Z1, u)}; if (j % 3 == 0 && std::fabs(p.x) < 2.6f) continue; p.y = maizeGround(p.x, p.z) - .02f; const float h = .42f + .34f * hash2(j, 63); const size_t v0 = b.v.size(); b.tube(p, p + V3{0, h, 0}, .012f, .009f, 3, crop(0x4a7a50), false); b.ball(p + V3{0, h, 0}, {.095f, .060f, .095f}, 6, crop(j % 5 ? 0xb83440 : 0x5c78c4)); standing(b, v0, p.y); }
    // the weather: wool, and the rain that hangs from it
    for (int j = 0; j < 84; j++) { const float x = -150 + 300 * (j % 42 + hash2(j, 51)) / 42, z = FAR_Z - 62 - 46 * (j / 42) - 16 * hash2(j, 52), r = 7 + 9 * hash2(j, 53); b.ball({x, 48 + 11 * (j / 42) + 9 * hash2(j, 54), z}, {r * 1.5f, r * .72f, r}, 18, cloth(j % 3 == 0 ? 0x3c4684 : j % 3 == 1 ? 0x2e3870 : 0x5c5c98), .03f, j); }
    for (int j = 0; j < 460; j++) { const float x = -135 + 270 * hash2(j, 55), z = FAR_Z - 58 - 44 * hash2(j, 56), y = 48; if (vnoise(x * .055f, 3, seed) < .42f) continue; const V3 a{x, y, z}, e{x - 9, -4, z + 2}; const float t0 = .10f * hash2(j, 57), t1 = 1 - .30f * hash2(j, 58); b.tube(lerp(a, e, t0), lerp(a, e, t1), .075f, .045f, 3, cloth(j % 4 ? 0x4c5c9c : 0x7c88c4, .03f), false); } }
bool maizeProp(Set& s, Builder& b, const std::string& n, V3 p, float yaw, float k) {
    if (n == "teaparty") {   // for people who are not tall
        const Mat w = wood(0x8a5a48), dk = wood(0x5e3c34), cup = plain(0xf0eef4, .16f), red = plain(0xb03040, .10f); b.tube(p + V3{0, .40f, 0}, p + V3{0, .45f, 0}, .56f, .56f, 20, w); b.tube(p, p + V3{0, .40f, 0}, .07f, .06f, 8, dk); b.ball(p + V3{0, .455f, 0}, {.50f, .012f, .50f}, 18, cloth(0xe4e0ec, .08f)); s.solids.push_back({p.x, p.z, .60f});
        b.ball(p + V3{0, .56f, 0}, {.115f, .095f, .115f}, 12, red); b.ball(p + V3{0, .665f, 0}, {.028f, .028f, .028f}, 6, cup); b.tube(p + V3{.09f, .54f, .04f}, p + V3{.21f, .63f, .09f}, .026f, .014f, 6, red);
        for (int j = 0; j < 3; j++) { const V3 c = seatAt(p, yaw, j), d = norm(c - p), r{d.z, 0, -d.x}; const float a = std::atan2(d.x, d.z); const Mat paint = plain(j == 0 ? 0x9a2434 : j == 1 ? 0x24222e : 0x3458a0, .05f); b.box(c + V3{0, SEAT - .02f, 0}, {.17f, .02f, .16f}, paint, a); b.box(c + d * .15f + V3{0, SEAT + .22f, 0}, {.16f, .10f, .016f}, paint, a); for (int q = -1; q <= 1; q += 2) { b.tube(c + r * (q * .14f) + d * .15f, c + r * (q * .14f) + d * .15f + V3{0, SEAT + .32f, 0}, .018f, .016f, 5, paint); b.tube(c + r * (q * .14f) - d * .13f, c + r * (q * .14f) - d * .13f + V3{0, SEAT, 0}, .018f, .018f, 5, paint); } s.solids.push_back({c.x, c.z, .20f});
            if (j == 0) { const V3 o = c + d * .45f, t = o + V3{.12f, 2.05f, 0}; b.tube(o, t, .028f, .022f, 6, dk); for (int q = 0; q < 10; q++) { const float a0 = q * PI / 5, a1 = a0 + PI / 5; b.tri(t + V3{0, .12f, 0}, t + V3{std::sin(a0) * .95f, -.26f, std::cos(a0) * .95f}, t + V3{std::sin(a1) * .95f, -.26f, std::cos(a1) * .95f}, cloth(q & 1 ? 0xe8e4ee : 0xc02c3c, .16f)); } }   /* a paper parasol: one sees it from far away */
            const V3 u = p + d * .36f + V3{0, .465f, 0}; b.tube(u, u + V3{0, .012f, 0}, .075f, .080f, 10, cup); b.tube(u + V3{0, .012f, 0}, u + V3{0, .075f, 0}, .032f, .048f, 10, cup); } return true; }
    if (n == "kiteoak") {   // one sees it from the gate: the only tree of the field, and somebody's kite
        const Mat bark = wood(0x5a4640); b.tube(p, p + V3{.1f, 2.3f, 0}, .52f, .36f, 10, bark); b.tube(p + V3{.1f, 2.3f, 0}, p + V3{-.2f, 4.2f, .1f}, .36f, .22f, 8, bark); for (int q = 0; q < 5; q++) { const float a = q * 1.26f; b.tube(p + V3{.05f, 2.4f + .2f * q, 0}, p + V3{std::sin(a) * 1.9f, 3.9f + .3f * q, std::cos(a) * 1.9f}, .17f, .07f, 6, bark); }
        for (int j = 0; j < 17; j++) { const float a = j * 2.4f, r = 2.1f * std::sqrt((j + .5f) / 17) * k; b.ball(p + V3{std::sin(a) * r, 5.1f + 1.3f * hash2(j, 71) - .25f * r, std::cos(a) * r}, {1.25f, .95f, 1.25f}, 9, {hex(j % 3 == 0 ? 0x3c7a54 : j % 3 == 1 ? 0x2e6450 : 0x4c8a58), M_LEAF, 0, .25f, 0}, .14f, j); } s.solids.push_back({p.x, p.z, .62f});
        const V3 c = p + V3{1.5f, 4.15f, 2.35f}; const M4 sv = b.xf; b.xf = sv * translate(c) * rotY(.3f) * rotZ(.5f) * rotX(-.25f); const Mat A = cloth(0xc83444, .16f), B = cloth(0xe8e4ee, .14f); b.tri({0, .85f, 0}, {-.55f, .15f, 0}, {0, .15f, .05f}, A); b.tri({0, .85f, 0}, {0, .15f, .05f}, {.55f, .15f, 0}, B); b.tri({-.55f, .15f, 0}, {0, -.85f, 0}, {0, .15f, .05f}, B); b.tri({.55f, .15f, 0}, {0, .15f, .05f}, {0, -.85f, 0}, A); b.xf = sv;
        V3 o = c + V3{.38f, -.75f, .2f}; for (int j = 0; j < 9; j++) { const V3 e = o + V3{.10f * std::sin(j * 1.3f) + .05f, -.24f, .05f * std::cos(j * 1.7f)}; b.tube(o, e, .012f, .012f, 4, cloth(0xe8e4ee)); if (j % 2) for (int q = -1; q <= 1; q += 2) b.tri(e, e + V3{q * .14f, .07f, 0}, e + V3{q * .14f, -.07f, 0}, j % 4 == 1 ? A : cloth(0x5a78c0, .14f)); o = e; } return true; }
    if (n == "mill") { const float y = maizeGround(p.x, p.z); p.y = y; for (int j = 0; j < 7; j++) b.tube(p + V3{0, j * 1.5f, 0}, p + V3{0, (j + 1) * 1.5f, 0}, 2.5f - .17f * j, 2.5f - .17f * (j + 1), 14, {hex(j % 2 ? 0xc4bcc0 : 0xb0a8b4), M_STONE, 0, 0, 0}, false); b.tube(p + V3{0, 10.5f, 0}, p + V3{0, 13.2f, 0}, 1.75f, .10f, 14, {hex(0x46528a), M_ROOF, 0, 0, 0}); b.box(p + V3{0, 1.1f, 2.40f}, {.55f, 1.1f, .10f}, {hex(0xffb870), M_GLOW, 1.1f, 0, 0}); b.box(p + V3{-.95f, 1.1f, 2.75f}, {.50f, 1.1f, .05f}, wood(0x8a3a34), -.75f); for (int q = -1; q <= 1; q++) b.box(p + V3{q * .62f, q ? 1.15f : 2.28f, 2.50f}, {q ? .08f : .72f, q ? 1.2f : .09f, .14f}, wood(0x5a3a34)); b.box(p + V3{0, 5.4f, 2.0f}, {.30f, .40f, .10f}, {hex(0xffc890), M_GLOW, 1.4f, 0, 0}); s.solids.push_back({p.x, p.z, 2.6f}); s.lights.push_back({p + V3{0, 1.6f, 3.6f}, V3{1.3f, .78f, .40f}, 6, .10f, false}); return true; }
    return false; }

bool Director::maizeCmd(const Cmd& c) {
    auto num = [&](size_t i) { return i < c.a.size() ? (float)std::atof(c.a[i].c_str()) : 0.f; };
    if (c.op == "flat") { field.flats.push_back({num(0), num(2), num(1)}); return true; }
    if (c.op == "flush") { field.flushAt = now; field.from = {num(0), 0, num(1)}; for (int k = 0; k < 7; k++) synthSfx(SFX_FLAP, .34f, .25f * (k % 3 - 1), 1.9f + .16f * k); return true; }
    if (c.op == "pups") { const bool off = !c.a.empty() && c.a[0] == "off"; field.fleeing = off; if (off) { field.to = {num(1), 0, num(2)}; synthSfx(SFX_LAUGH, .55f, -.25f, 1.42f); synthSfx(SFX_LAUGH, .45f, .3f, 1.55f); } else { field.pups = true; field.giggled = now - GIGGLE + 1.6f; for (int k = 0; k < 2; k++) field.pup[k] = {num(0) + 2.4f * (k * 2 - 1), 0, num(1)}; } return true; }
    return false; }
void Director::maizeEvent(const Ev& e) {
    if (theme != "maize" || place.empty() || (e.k != EV_SWING && e.k != EV_BURST)) return; const V3 at{e.x, 0, e.z}; const bool bomb = e.k == EV_BURST; if (!bomb && std::hypot(e.x - w.p.x, e.z - w.p.z) > MOWN_R) return;
    auto mow = [&](V3 q, float r, int bits) { if (outside(q.x, q.z) > 0 || laid(q.x, q.z)) return; field.mown.push_back({q.x, r, q.z}); if ((int)field.mown.size() > MOWN_MOST) field.mown.erase(field.mown.begin()); gfxStampSnow(q, r, TREAD, 0, 1);
        burst(q + V3{0, 1.7f, 0}, bits, {.72f, 1.15f, .50f, .9f}, bomb ? 4.6f : 2.6f, 1, bomb ? 4.2f : 2.4f); burst(q + V3{0, 1.9f, 0}, bits / 3, {1.35f, 1.10f, .62f, .9f}, bomb ? 4.0f : 2.2f, 1, 2.8f); };
    const size_t had = field.mown.size(); if (bomb) mow(at, w.p.blast() * MOWN_BOMB, 90); else for (int k = -2; k <= 2; k++) { const float a = w.p.yaw + k * MOWN_ASIDE; mow(at + V3{std::sin(a), 0, std::cos(a)} * MOWN_AT, MOWN_R, 13); }
    if (field.mown.size() != had || (int)had == MOWN_MOST) synthSfx(SFX_LEAVES, bomb ? 1.3f : 1.0f, 0, bomb ? .7f : 1.25f); }
void Director::maizeTick() {
    if (theme != "maize" || place.empty()) return; const V3 at{w.p.x, 0, w.p.z};
    for (const V3& q : field.flats) if (std::hypot(q.x - at.x, q.z - at.z) < 21 - q.y) gfxStampSnow({q.x, 0, q.z}, q.y * 1.25f, TREAD, 0, 1);
    if ((int)(now * HZ) % MOWN_EVERY == 0) for (const V3& q : field.mown) if (std::hypot(q.x - at.x, q.z - at.z) < MOWN_NEAR - q.y - 3) gfxStampSnow({q.x, 0, q.z}, q.y, TREAD, 0, 1);   // what was cut does not stand up again
    if (at.z < NEAR_Z + 1 && at.z > FAR_Z - 1 && len(at - field.trodden) > .16f) { field.trodden = at; gfxStampSnow(at, TREAD_R, TREAD, 0, 1); if (len(at - field.rustled) > .75f) { field.rustled = at; synthSfx(SFX_LEAVES, .55f, .2f * std::sin(at.z * 3), .9f + .25f * hash2((int)(now * 60), 4)); } }
    if (field.fleeing) for (const Prop& q : props) if (q.kind == "teaparty" && std::hypot(q.x - at.x, q.z - at.z) > DOLL_GOES) field.dollGone = true;   // whoever goes back finds two empty chairs, and a third one
    if (!field.pups) return; bool there = true; float pan = 0;
    for (int k = 0; k < 2; k++) { V3& p = field.pup[k]; const float t = (float)now, side = k * 2 - 1; V3 to = field.fleeing ? field.to + V3{side * 1.0f, 0, 0} : V3{at.x * .75f + side * PUP_SIDE + 2.3f * std::sin(t * .85f + k * 2.2f), 0, at.z - PUP_AHEAD + 1.9f * std::sin(t * 1.25f + k * 2.9f)}; to.x = clamp(to.x, -HALF + 2, HALF - 2); if (!field.fleeing) to.z = std::max(to.z, FAR_Z + 6);
        const V3 d = to - p; const float L = std::hypot(d.x, d.z), go = std::min(L, (field.fleeing ? PUP_FLEES : PUP_SPEED) * DT_PUP); if (L > .3f) { p = p + V3{d.x / L * go, 0, d.z / L * go}; there = false; } if (p.z > FAR_Z) gfxStampSnow(p, PUP_R, TREAD, 0, 1); pan += clamp((p.x - at.x) / 12, -.5f, .5f); }
    if (field.fleeing && there) field.pups = false;
    if (!field.fleeing && now - field.giggled > GIGGLE) { field.giggled = now; synthSfx(SFX_LAUGH, .30f, pan, 1.45f + .12f * std::sin((float)now)); } }
// As she walks to the heart of the circle the camera draws back a little, and it comes near again as she leaves. Nothing is taken from her.
void Director::maizeLook(float& d, float& pitch, float& up, V3& at) {
    const bool here = theme == "maize" && !place.empty(); const float r = std::hypot(w.p.x - RING_X, w.p.z - RING_Z) / RING_R, to = here && mode == M_PLAY && camMode == 0 ? sm((RISE_FROM - r) / (RISE_FROM - RISE_TO)) : 0;
    field.rise += (to - field.rise) * (here ? RISE_EASE : 1); const float k = field.rise; if (k < .001f) return; d += (RISE_D - d) * k; pitch += (RISE_PITCH - pitch) * k; at = at + (V3{RING_X, at.y, RING_Z} - at) * (RISE_AIM * k); }
void Director::maizeDraw(Frame& f) const {
    if (theme != "maize" || place.empty()) return; const V3 fw = norm(f.at - f.eye); int id = 0; bool above = false; for (const Prop& q : props) above |= q.kind == "millstage";   // from the mill the face is seen the right way up: it is turned round (nobody can have measured it)
    for (float z = NEAR_Z - TILE / 2; z > FAR_Z; z -= TILE) for (float x = -HALF + TILE / 2; x < HALF; x += TILE) { id++; const V3 c{x, .7f, z}, v = c - f.eye; const float front = dot(v, fw), away = std::hypot(x - w.p.x, z - w.p.z); if (away > FINE_R + TILE && (front < -TILE || len(v - fw * front) > front * 1.15f + TILE)) continue; const int level = away < FINE_R ? 0 : away < ROUGH_R ? 1 : 2; if (cut(x, z)) { const bool turned_ = above && std::hypot(x - RING_X, z - RING_Z) < RING_R + TILE; f.draws.push_back({ringTile(id, x, z, level), turned_ ? translate({2 * RING_X, 0, 2 * RING_Z}) * rotY(PI) : M4(), {1, 1, 1, 0}}); } else f.draws.push_back({tile((int)(hash2(id, 5) * KINDS) % KINDS, level), translate({x, 0, z}) * rotY(id % 2 ? PI : 0), {1, 1, 1, 0}}); }
    const float t = (float)now; for (const Prop& q : props) { const V3 p{q.x, 0, q.z};
        if (q.kind == "mill") f.draws.push_back({sails(), translate(p + V3{0, maizeGround(q.x, q.z) + 9.6f, 2.35f}) * rotZ(t * SAIL_TURN), {1, 1, 1, 0}});
        if (q.kind == "teaparty" && !(field.fleeing && field.dollGone)) { const V3 c = seatAt(p, q.yaw, 2), d = norm(p - c); f.draws.push_back({ragDoll(), translate(c + V3{0, SEAT, 0}) * rotY(std::atan2(d.x, d.z)), {1, 1, 1, 0}}); } }
    // the swallows: they fly low before the rain
    auto draw = [&](V3 p, V3 v, int j, bool beats) { const float flat = std::max(.1f, std::hypot(v.x, v.z)); const int k = beats ? (int)std::floor(t * 12 + j * 1.7f) & 3 : 1; f.draws.push_back({swallow(k == 3 ? 1 : k), translate(p) * rotY(std::atan2(v.x, v.z)) * rotX(-clamp(std::atan2(v.y, flat), -.7f, .8f)), {1, 1, 1, 0}}); };
    for (int j = 0; j < SKIMMING; j++) { auto at = [&](float u) { const float a = u * (.42f + .10f * hash2(j, 2)) + j * 2.4f, c = u * .31f + j * 1.3f; return V3{21 * std::sin(a), 2.1f + 1.0f * std::sin(u * .9f + j) + .8f * hash2(j, 4), w.p.z - 20 + 17 * std::sin(c)}; }; const V3 p = at(t), v = (p - at(t - .05f)) * 20.f; draw(p, v, j, std::sin(t * 1.1f + j * 2) > .1f); }
    const float T = (float)(now - field.flushAt); if (T >= 0 && T < FLUSH_T) for (int j = 0; j < FLUSHED; j++) { const float wait = .55f * hash2(j, 11); auto at = [&](float u) { u = std::max(0.f, u - wait); const float a = j * 2.4f, r = 2.6f * std::sqrt((j + .5f) / FLUSHED); return field.from + V3{std::sin(a) * r * (1 + .5f * u) + 1.1f * u * u * (hash2(j, 12) - .35f), .9f + 3.1f * u + .35f * u * u, std::cos(a) * r * (1 + .5f * u) - 2.2f * u * u * (.5f + .5f * hash2(j, 13))}; }; if (T < wait) continue; draw(at(T), (at(T) - at(T - .05f)) * 20.f, j, true); } }
}  // namespace sol
