// lava.cpp — the mountain that burns, between the burnt wood and Darius (chapter 3; the user's idea: "on traverse une montagne et à un endroit
// y'a un lac de lave. On doit traverser en sautant sur des pierres, qui s'effondrent dans la lave. Si on rate, on fait le coup rewind au début du lac").
//
// Theme `crater`. `prop lava X Z 0 RADIUS` is a pool; `stone X Z RADIUS HOLD [EVERY AT]` a stone in it: it gives HOLD ticks after her foot has touched it,
// or goes down and comes up in its own time (EVERY). Their rules are in sim.cpp (`overLava`, `foothold`): eight ways to run are enough, a leap lands on
// the middle of the stone it goes towards, and where there is none she falls. Nothing but the shore is a landmark: whoever falls begins the lake again.
// The machines here: `needles` are stones thrown by the mountain, `beam` a ridge of fire that comes up through the lava, `spool` a boulder.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "../stage/build.h"
#include "director.h"
#include "regions.h"
#include "sprite_index.h"
#include "waits.h"
using namespace st;
namespace sol {
namespace {
const float LAVA_Y = -.42f, BED = -2.2f, RIM = 1.6f;            // the surface, the ground under it, how wide the shore slopes down
const float CONE_H = 74, CONE_R = 96, CONE_AWAY = 128, MOUTH_R = 9; // the mountain itself: far, always ahead
const float CRAGS_FROM = 17, CRAGS_TO = 74;                      // the rocks all round: never near enough to hide her
const int   SIDES = 9, EMBERS = 46, PUFFS = 9;
const float BOMB_UP = 11; const int BOMB_FALL = 30, BOMB_LIES = 26;   // what the mountain throws
const int   RIDGE_IN = 7, RIDGE_OUT = 16;
const float SWALLOWS = 2.0f, RISES_AGAIN = .35f;                 // how fast the lava takes her once the stone is under (metres a second); how long both take to come up again when time goes back
const V4    SURE{1.7f, .74f, .20f, 0}, FIRE{3.2f, 1.25f, .34f, 1}, HOT{3.0f, .85f, .16f, 0};
float sm(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
Mat rock(uint32_t c) { return {hex(c), M_STONE, 0, 0, 0}; }
Mat glows(uint32_t c, float k) { return {hex(c), M_PLAIN, k, 0, 0}; }
enum { P_STONE, P_BOULDER, P_COUNT };
int part(int which) {
    static int M[P_COUNT] = {-1, -1}; if (M[which] >= 0) return M[which]; Builder b;
    if (which == P_STONE) {   // the top of a column of basalt; y = 0 is where she stands
        auto rim = [&](int j, float r, float y) { const float a = j * 2 * PI / SIDES; const float w = r * (.94f + .10f * hash2(j % SIDES, 4)); return V3{std::sin(a) * w, y, std::cos(a) * w}; }; const Mat top = rock(0x8a7f90), side = rock(0x3c3340), hot = glows(0xff5a1c, 1.3f);
        for (int j = 0; j < SIDES; j++) { b.quad({0, 0, 0}, {0, 0, 0}, rim(j, .90f, 0), rim(j + 1, .90f, 0), top); b.quad(rim(j + 1, .90f, 0), rim(j, .90f, 0), rim(j, 1.02f, -.10f), rim(j + 1, 1.02f, -.10f), rock(0x6a5f70)); b.quad(rim(j + 1, 1.02f, -.10f), rim(j, 1.02f, -.10f), rim(j, 1.05f, -.34f), rim(j + 1, 1.05f, -.34f), side); b.quad(rim(j + 1, 1.05f, -.34f), rim(j, 1.05f, -.34f), rim(j, 1.0f, -1.7f), rim(j + 1, 1.0f, -1.7f), hot); } }
    else { b.ball({0, 0, 0}, {1, 1, 1}, 13, rock(0x4a3f4a), .16f, 5); for (int j = 0; j < 14; j++) { const float y = 1 - 2 * (j + .5f) / 14, a = j * 2.4f, r = std::sqrt(1 - y * y); b.ball(V3{std::cos(a) * r, y, std::sin(a) * r} * .93f, {.20f, .13f, .20f}, 6, j % 2 ? glows(0xff5a1c, 1.2f) : rock(0x2c242e), .2f, j); } }
    return M[which] = gfxMesh(b.v, b.i); }
struct Flames { Frame& f; V3 right; void tongue(V3 foot, float s, float seed, float speed = 1.7f) { if (s < .03f) return; Fx e; e.c = foot + V3{0, s * .95f, 0}; e.u = right * (s * .62f); e.v = {0, s, 0}; e.kind = FX_FLAME; e.col = FIRE; e.par = {seed, 0, speed, 0}; f.fx.push_back(e); }
    void flat(V3 c, float yaw, float sx, float sz, int kind, V4 col, V4 par) { Fx e; e.c = c; e.u = V3{std::cos(yaw), 0, -std::sin(yaw)} * sx; e.v = V3{std::sin(yaw), 0, std::cos(yaw)} * sz; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); }
    void light(V3 at, float k, float r) { f.lights.push_back({at, V3{3.4f, 1.1f, .28f} * k, r, .12f, false}); } };
}  // namespace
int lavaBoulder() { return part(P_BOULDER); }

// The ground of the mountain: `d` metres outside the way, `L` metres outside the nearest pool (less than nothing: in it).
float craterGround(float d, float L, float bank) { const float in = sm((RIM - L) / (2 * RIM)); return bank + (std::max(BED, -1.35f * std::max(0.f, d - .25f)) - bank) * in; }

// What is beyond: the lava, the rocks all round, and the mountain that has thrown all this.
void crater(Set& s, Builder& b, const std::vector<Lane>& pools, int seed) {
    auto tint = [&](size_t v0, const std::function<V3(const V3&)>& f) { for (size_t i = v0; i < b.v.size(); i++) { const V3 c = f(b.v[i].p); for (int k = 0; k < 3; k++) b.v[i].c[k] = (uint8_t)(255 * clamp(k == 0 ? c.x : k == 1 ? c.y : c.z, 0, 1)); } };
    for (const Lane& l : pools) b.ground(std::min(l.x0, l.x1) - l.r - RIM, std::min(l.z0, l.z1) - l.r - RIM, std::max(l.x0, l.x1) + l.r + RIM, std::max(l.z0, l.z1) + l.r + RIM, 2.2f, [](float, float) { return LAVA_Y; }, {{1, 1, 1}, M_WATER, .5f, 0, 0});   // M_WATER with a glow: FS_MESH draws lava
    auto out = [&](float x, float z) { return std::max(std::max(s.x0 - x, x - s.x1), std::max(s.z0 - z, z - s.z1)); };
    size_t v0 = b.v.size(); b.ground(s.x0 - CRAGS_TO, s.z0 - CRAGS_TO, s.x1 + CRAGS_TO, s.z1 + CRAGS_TO, 3.4f, [&](float x, float z) { const float o = out(x, z) - CRAGS_FROM; if (o < 0) return -5.f; const float n = vnoise(x * .07f, z * .07f, seed), q = vnoise(x * .19f, z * .19f, seed + 1); return -5 + sm(o / 20) * (9 + 22 * n * n + 9 * q); }, {{1, 1, 1}, M_SNOW, 0, 0, 4 / 255.f});
    tint(v0, [&](const V3& p) { return lerp(hex(0x5a2c2c), hex(0x54475c), sm((p.y + 2) / 14)) * (.7f + .5f * vnoise(p.x * .12f, p.z * .12f, 4)); });
    const float cx = (s.x0 + s.x1) * .5f - 26, cz = s.z0 - CONE_AWAY; v0 = b.v.size(); b.ground(cx - CONE_R - 14, cz - CONE_R, cx + CONE_R + 14, cz + CONE_R, 3.6f, [&](float x, float z) { const float r = std::hypot(x - cx, z - cz), a = std::atan2(z - cz, x - cx), rib = 1 + .06f * std::sin(a * 9 + 1) + .04f * std::sin(a * 23 + r * .05f); const float h = CONE_H * std::pow(std::max(0.f, 1 - r * rib / CONE_R), 1.5f); return std::min(h, CONE_H * .80f - 9 * sm((MOUTH_R - r) / 6)) - 5 + 1.4f * vnoise(x * .12f, z * .12f, seed); }, {{1, 1, 1}, M_SNOW, 0, 0, 4 / 255.f});
    tint(v0, [&](const V3& p) { return lerp(hex(0x5c3038), hex(0x40364c), sm(p.y / 40)) * (.75f + .4f * vnoise(p.x * .10f, p.z * .10f, 6)); });
    for (int j = 0; j < 4; j++) {   // what comes down its side
        const float a0 = .45f + .62f * j; V3 o{}; for (int k = 0; k <= 15; k++) { const float r = MOUTH_R + 2 + k * 5.2f, a = a0 + .13f * std::sin(k * .8f + j * 2), rib = 1 + .06f * std::sin(a * 9 + 1) + .04f * std::sin(a * 23 + r * .05f), y = std::min(CONE_H * std::pow(std::max(0.f, 1 - r * rib / CONE_R), 1.5f), CONE_H * .80f) - 4.4f + 1.4f * vnoise((cx + std::cos(a) * r) * .12f, (cz + std::sin(a) * r) * .12f, seed); const V3 e{cx + std::cos(a) * r, y, cz + std::sin(a) * r}; if (k && y > -3) b.tube(o, e, 1.3f - .05f * k, 1.25f - .05f * k, 6, glows(k & 1 ? 0xff5a1c : 0xe8400f, 1.5f), false); o = e; } }
    s.lights.push_back({{cx, CONE_H * .78f, cz + 6}, V3{9, 2.8f, .7f}, 60, .10f, false}); }

// Two small things to look at. The pads are melted into the rock; the comb was his, before he was a sorcerer.
bool craterProp(Builder& b, const std::string& n, V3 p, float yaw, float k) {
    const V3 d{std::sin(yaw), 0, std::cos(yaw)}, r{d.z, 0, -d.x}, up{0, .03f, 0}; const Mat black = {hex(0x0c0608), M_PLAIN, 0, 0, 0}, edge = glows(0xc83a14, .8f);
    if (n == "paws") { for (int j = 0; j < 7; j++) { const V3 o = p + d * (j * .52f * k) + r * ((j & 1 ? .16f : -.16f) * k) + up; b.ball(o, {.105f * k, .018f, .095f * k}, 9, black); b.ball(o - V3{0, .006f, 0}, {.128f * k, .016f, .118f * k}, 9, edge); for (int q = 0; q < 4; q++) { const float a = (q - 1.5f) * .48f; const V3 c = o + d * (std::cos(a) * .165f * k) + r * (std::sin(a) * .18f * k); b.ball(c, {.040f * k, .018f, .045f * k}, 7, black); } } return true; }
    if (n == "comb") { const Mat horn = {hex(0xd8a868), M_PLAIN, .06f, 0, 0}; b.box(p + V3{0, .30f * k, 0}, {.30f * k, .055f * k, .035f * k}, horn, yaw, 0, .22f); for (int j = 0; j < 10; j++) { const float u = (j - 4.5f) / 4.5f, L = (.24f - .13f * sm((u + .1f) * 1.1f)) * k; const V3 o = p + r * (u * .28f * k) + V3{0, (.27f + .062f * u) * k, 0}; b.tube(o, o - V3{0, L, 0} + r * (u > .2f ? .05f * k : 0), .012f * k, .009f * k, 4, horn); } return true; }
    return false; }

bool Director::lavaCmd(const Cmd& c) {
    if (c.op != "stone") return false; auto n = [&](size_t i, float d) { return i < c.a.size() ? (float)atof(c.a[i].c_str()) : d; }; if (w.nStones >= MAX_STONE) { fprintf(stderr, "world: too many stones\n"); return true; }
    Stone& s = w.stones[w.nStones++]; s = Stone(); s.x = n(0, 0); s.z = n(1, 0); s.r = n(2, 1); s.hold = (int16_t)n(3, 90); s.every = (int16_t)n(4, 0); s.at = (int16_t)n(5, 0); w.b.lava = pools.data(); w.b.nLava = (int)pools.size(); return true; }

void Director::lavaEv(const Ev& e, V3 p, float pan) {
    if (e.k == EV_STONE) { synthSfx(SFX_SHATTER, .30f, pan, .50f); synthSfx(SFX_LAND, .5f, pan, .7f); burst(p + V3{0, .05f, 0}, 9, {2.6f, .8f, .2f, 0}, 1.8f, 0, 1.6f); return; }
    synthSfx(SFX_FLAME, 1.4f, pan, .62f); synthSfx(SFX_DOUSE, .9f, pan, .5f); burst(p + V3{0, .1f, 0}, 46, {3.4f, 1.1f, .22f, 0}, 3.6f, 0, 5.2f); shake = std::max(shake, .5f); }

// One of the machines, as it looks here.
bool Director::lavaTrap(Frame& f, const Trap& q, float k) const {
    if (theme != "crater" || (q.kind != TR_NEEDLES && q.kind != TR_BEAM)) return false; Flames F{f, {std::cos(f.camYaw), 0, -std::sin(f.camYaw)}};
    const float dx = q.x1 - q.x0, dz = q.z1 - q.z0, L = std::max(.01f, std::hypot(dx, dz)), yaw = std::atan2(dx, dz), told = clamp(k / TRAP_LEAD, 0, 1), g = k - TRAP_LEAD; const V3 a{q.x0, 0, q.z0}, d{dx / L, 0, dz / L};
    if (q.kind == TR_NEEDLES) { const int n = std::max(1, (int)std::lround(L / (2 * NEEDLE_R)) + 1); for (int j = 0; j < n; j++) { const V3 p = a + d * (L * (n > 1 ? j / (float)(n - 1) : 0)); const float u = g - (int)(q.v * j); if (u < -BOMB_FALL || u > BOMB_LIES) continue; const float h = u < 0 ? -u / BOMB_FALL : 0, y = BOMB_UP * h + .16f, size = .40f * (u < 0 ? 1 : 1 - sm(u / BOMB_LIES)); const V3 at = p + V3{1.6f * h, y, -2.4f * h};
            f.draws.push_back({part(P_BOULDER), translate(at) * rotX(u * .2f + j) * rotZ(u * .13f) * scale({size, size, size}), {1, 1, 1, 0}}); if (u < 0) for (int t = 0; t < 4; t++) F.tongue(at + V3{.16f * t, .30f * t, -.24f * t}, .50f - .09f * t, j * 3.1f + t * 2, 2.6f); else F.tongue(p, .6f * (1 - u / BOMB_LIES), j * 3.1f, 2); F.light(at + V3{0, .3f, 0}, .8f * (u < 0 ? 1 : 1 - u / BOMB_LIES), 4); } return true; }
    if (g < 0) { F.flat({a.x + dx * .5f, .05f, a.z + dz * .5f}, yaw, BEAM_R + .06f, L * .5f, FX_LINE, SURE * (.25f + .75f * told), {told, std::floor(L * 1.4f), 0, 0}); return true; }
    if (g > q.v + RIDGE_OUT) return true; const float up = sm(std::min((g + 3) / RIDGE_IN, (q.v + RIDGE_OUT - g) / RIDGE_OUT)); const int n = std::max(2, (int)(L / .38f)); for (int j = 0; j < n; j++) { const float s = (.55f + .28f * hash2(j, 5) + .16f * std::sin(j * 1.1f + g * .16f)) * up; F.tongue(a + d * (L * (j + .5f) / n) + V3{0, -.12f, .10f * (hash2(j, 9) - .5f)}, s, j * 3.3f + a.x, 2.2f); }
    F.light(a + d * (L * .3f) + V3{0, .8f, .2f}, 1.1f * up, 5); F.light(a + d * (L * .7f) + V3{0, .8f, .2f}, 1.1f * up, 5); return true; }

// When a stone has let her fall the world stands still, but the stone does not: it goes right down and takes her with it (it used to stop there, one
// hand lower, and she was seen sinking THROUGH it: the user). As time goes back it comes up again. In ticks.
float Director::lavaLate() const { if (!w.p.burnt) return 0; const float all = dyingFor(DYING_TIME) * HZ; return mode == M_DYING ? (float)modeT * HZ : mode == M_REWIND ? all * std::max(0.f, 1 - (float)modeT / RISES_AGAIN) : 0; }

// The clock of the stone she has missed, while she dies: it goes on sinking, but does not come up again under her.
static float missedClock(const Stone& s, uint32_t wtick, float late) { const float c = (float)stoneClock(s, wtick); return !s.every ? c + (s.t ? late : 0) : std::max(c, std::min(c + late, (float)(s.every - STONE_RISES - 1))); }

// How far under her usual place she is drawn: on a stone that goes down, or gone into the lava.
float Director::lavaUnder(const World& W) const {
    if (!W.nStones) return 0; const Player& p = W.p; const float late = lavaLate();
    for (int i = 0; i < W.nStones; i++) { const Stone& s = W.stones[i]; if (p.stone ? p.stone != i + 1 : !w.p.burnt || std::hypot(s.x - p.x, s.z - p.z) > s.r + .1f || p.st == P_DASH) continue;
        const float down = stoneDown(s, missedClock(s, W.wtick, late)); return STONE_DEEP * down + (p.burnt || mode == M_REWIND ? SWALLOWS * std::max(0.f, late / HZ - STONE_SINKS / (float)HZ) : 0); }
    return p.burnt ? .30f + SWALLOWS * late / HZ : 0; }

void Director::lavaDraw(Frame& f) const {
    if (theme != "crater") return; const float t = (float)now; Flames F{f, {std::cos(f.camYaw), 0, -std::sin(f.camYaw)}}; const float late = lavaLate(); const World* W = &w; if (mode == M_REWIND && !past.empty()) W = &past[(size_t)clamp(rewindPos, 0, past.size() - 1.f)]; const Player& p = W->p; auto hot = [&](float x, float z) { return !pools.empty() && laneDist(pools.data(), (int)pools.size(), x, z) < -.6f && laneDist(set.lanes.data(), (int)set.lanes.size(), x, z) > .8f; };
    for (int i = 0; i < W->nStones; i++) { const Stone& s = W->stones[i]; float c = stoneClock(s, W->wtick) + (s.every || s.t ? B.k + late : 0); if (late > 0 && std::hypot(s.x - p.x, s.z - p.z) < s.r + 1) c = missedClock(s, W->wtick, late);
        const float down = stoneDown(s, c), left = s.hold - c, warn = c < 0 || down > 0 || (s.every && c > s.hold) ? 0 : s.every ? clamp(1 - left / 45.f, 0, 1) : clamp(c / s.hold, 0, 1); const float sh = warn * warn * .035f + (down > 0 && down < 1 ? .03f : 0), y = -STONE_DEEP * down - (p.stone == i + 1 ? .03f : 0);
        f.draws.push_back({part(P_STONE), translate({s.x + sh * std::sin(t * 61 + i), y, s.z + sh * std::sin(t * 53 + i * 2)}) * rotY(i * 1.7f) * rotZ(.10f * down * (i & 1 ? 1 : -1)) * scale({s.r, 1, s.r}), {1 + .5f * warn, 1 - .25f * warn, 1 - .45f * warn, 0}}); if (warn > .02f && down < .2f) F.flat({s.x, y + .02f, s.z}, i, s.r * .95f, s.r * .95f, FX_CRACK, V4{3.0f, .75f, .14f, 0} * (.25f + .9f * warn), {7, i * 3.7f, .4f, 0});   // it is giving way
        if (down > 0 && down < .95f) for (int j = 0; j < 5; j++) { const float a = j * 1.257f + i; F.tongue({s.x + std::sin(a) * s.r * 1.05f, LAVA_Y, s.z + std::cos(a) * s.r * 1.05f}, .34f * std::sin(down * PI), a, 2.2f); }
        if (std::hypot(s.x - p.x, s.z - p.z) < 9 && i % 2 == 0) F.light({s.x + 1.5f, .1f, s.z + .6f}, .42f, 4.6f); }
    if (hot(p.x, p.z) || p.stone) for (int j = 0; j < 3; j++) { const float a = j * 2.09f + .5f; F.light({p.x + std::sin(a) * 2.2f, .05f, p.z + std::cos(a) * 2.2f}, .40f + .06f * std::sin(t * 2 + j), 5); }
    // sparks that rise from it, and bubbles
    for (int j = 0; j < EMBERS; j++) { const float life = 3.2f + 2.5f * hash2(j, 3), s = t / life + hash2(j, 4), n = std::floor(s), u = s - n; const int id = (int)n * 53 + j; const float x = p.x + 30 * (hash2(id, 1) - .5f), z = p.z - 5 + 30 * (hash2(id, 2) - .5f); if (!hot(x, z) && hash2(id, 6) > .22f) continue; Fx e; const float sz = .035f + .03f * hash2(id, 5); e.c = {x + .5f * std::sin(u * 5 + j), LAVA_Y + 5.2f * u, z}; e.u = F.right * sz; e.v = {0, sz, 0}; e.kind = FX_GLOW; e.col = V4{3.4f, 1.1f, .25f, 0} * (std::sin(u * PI) * 1.2f); f.fx.push_back(e); }
    for (int j = 0; j < 12; j++) { const float s = t / 1.9f + hash2(j, 14), n = std::floor(s), u = s - n; const int id = (int)n * 31 + j; const float x = p.x + 24 * (hash2(id, 11) - .5f), z = p.z - 4 + 24 * (hash2(id, 12) - .5f); if (!hot(x, z)) continue; if (u < .5f) F.flat({x, LAVA_Y + .03f, z}, 0, .5f * u + .1f, .5f * u + .1f, FX_DISC, HOT * (.9f * u), {1, 0, 0, 0}); else F.flat({x, LAVA_Y + .03f, z}, 0, .35f + 1.3f * (u - .5f), .35f + 1.3f * (u - .5f), FX_RING, HOT * (1 - u), {.08f, 0, 0, 0}); }
    // its smoke, lit from below
    const float cx = (set.x0 + set.x1) * .5f - 26, cz = set.z0 - CONE_AWAY; for (int j = 0; j < PUFFS; j++) { const float s = t * .021f + j / (float)PUFFS, u = s - std::floor(s); Fx e; const float R = 9 + 30 * u; e.c = {cx + 34 * u * u + 3 * std::sin(j * 2.f), CONE_H * .74f + 58 * u, cz}; e.u = F.right * R; e.v = {0, R * .72f, 0}; e.kind = FX_SMOKE; const V3 sc = lerp(V3{1.5f, .42f, .16f}, V3{.17f, .12f, .17f}, sm(u * 2.2f)); e.col = V4{sc.x, sc.y, sc.z, .8f * std::min(1.f, u * 6) * (1 - u)}; e.par = {j * 5.1f, j * 3.3f, 0, 0}; f.fx.push_back(e); } }

// The films (SOL_LEARN): somebody who plays well, but has not looked whether the stone in front of them is going down.
bool Director::rash() const { const int i = w.p.stone; return learns && refused < learns && i && i < w.nStones && w.stones[i].every; }

// The visitor of the tests: from stone to stone, in the order in which they were laid.
bool Director::hop(Input& in, bool& dash) {
    if (!w.nStones || w.p.burnt) return false; const Player& p = w.p; const float FAR = 4.5f, READY = .40f; dash = false; in.mx = in.mz = 0;
    auto bank = [&](const Stone& s, float& x, float& z) { float nx, nz; const float d = laneDist(set.lanes.data(), (int)set.lanes.size(), s.x, s.z, &nx, &nz), a = std::max(.01f, std::hypot(s.x - nx, s.z - nz)), r = a - d - .36f; x = nx + (s.x - nx) / a * r; z = nz + (s.z - nz) / a * r; return std::hypot(x - s.x, z - s.z); };
    auto good = [&](const Stone& s) { if (rash()) return true; const int k = stoneClock(s, w.wtick); return s.every ? k < s.hold - 50 || k > s.every - 12 : k < 0; }; auto leap = [&](float x, float z, bool now_) { const float ax = x - p.x, az = z - p.z, a = std::max(.01f, std::hypot(ax, az)); if (!now_ || p.dashCd > 0 || p.st != P_FREE) return; in.mx = ax / a; in.mz = az / a; dash = true; };
    if (p.stone) { const int i = p.stone; float x, z; if (i < w.nStones && std::hypot(w.stones[i].x - p.x, w.stones[i].z - p.z) < FAR) leap(w.stones[i].x, w.stones[i].z, good(w.stones[i])); else { bank(w.stones[i - 1], x, z); leap(x, z, true); } return true; }
    for (int i = w.nStones - 1; i >= 0; i--) { float x, z; if (bank(w.stones[i], x, z) > FAR) continue; if (std::hypot(p.x - x, p.z - z) < READY) { leap(w.stones[i].x, w.stones[i].z, good(w.stones[i])); return true; } Input go; bool d = false; if (route(x, z, .3f, go, d)) { in = go; dash = d; return true; } } return false; }
}  // namespace sol
