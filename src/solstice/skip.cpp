// skip.cpp — the thread between the twins, and the rope of light (chapter 9). Picture and sound only: where it cuts is in sim.cpp (rope(), SKIP_AT).
//
// The small one is drawn where it is, and nothing else beside it: no ghost, no mark on the ground (one danger is one shape).
// The great one is seen from the ground, looking up: the two of them stand in the sky, as tall as towers, and turn it over the whole room.
#include "director.h"
#include "sprite_index.h"
#include "../stage/synth.h"
#include <algorithm>
#include <cmath>
#include <cstring>
using namespace st;
namespace sol {
const float HAND_Y = .82f, TAUT_Y = .30f, ROPE_THICK = .055f; const int ROPE_BITS = 26, SKY_BITS = 60;   // where they hold it; how high it is when it is taut; pieces it is drawn in
const V4 ROPE_COL{2.7f, .62f, .55f, .25f}, SKY_COL{3.0f, 2.1f, 1.0f, .2f};
const float SKY_FAR = 12.5f, SKY_SIDE = 7.6f, SKY_SCALE = 5.4f, SKY_LOW = -11, SKY_Y = 1.6f, SKY_RAD = 5.4f, SKY_THICK = .085f;   // the giants: how far behind the middle, to the side, how large, where they come from, where they stand; how far their rope swings
const float SKY_HAND_X = -2.4f, SKY_HAND_LO = 2.6f, SKY_HAND_HI = 9.6f;   // their hand, from their middle outwards or inwards; when the rope is low, high
const float EYE_BACK = 5.6f, EYE_Y = .30f, EYE_FOV = 1.0f, AIM_UP = 2.75f, SKY_IN = 1.6f, SKY_OUT = 1.3f, SKY_CALLS = 24, SKY_TITLE = 170, EYE_WITHIN = 7.0f, EYE_NEAREST = 3.4f;   // (the last two: it stays within the ring of lamps, but never nearer to her than that) the camera: behind Clare, just over the ground; how quickly it goes there and back; ticks before it passes when one hears it come; how long its name stays

bool Director::skipping() const { return w.grand == K_DOLLR && w.grandVar == SKIPS; }

// A rope from a to b whose belly is at `low`.
static void bent(Frame& f, V3 a, V3 b, V3 low, int n, float thick, V4 col, float halo) {
    auto at = [&](float u) { const float q = std::fabs(2 * u - 1), k = 1 - std::pow(q, 2.6f); const V3 m = a + (b - a) * u; return m + (low - (a + b) * .5f) * k; }; V3 was = at(0);
    for (int i = 1; i <= n; i++) { const V3 p = at(i / (float)n), d = p - was, c = (p + was) * .5f; was = p; const V3 side = norm(cross(d, norm(f.eye - c))); for (int k = 0; k < (halo > 0 ? 2 : 1); k++) { Fx e; e.c = c; e.u = side * (k ? thick * 5.5f : thick); e.v = d * (k ? .62f : .56f); e.kind = k ? FX_GLOW : FX_THREAD; e.col = k ? V4{col.x * halo, col.y * halo, col.z * halo, 0} : col; f.fx.push_back(e); } } }

void Director::skipTick() {   // sixty times a second, with the story
    const bool on = skipping() && w.p.st != P_DEAD; skyK = clamp(skyK + (on ? SKY_IN : -SKY_OUT) / HZ, 0, 1); if (!on) return;
    if (w.grandT == 1) { gfxNeedSheet(SH_GIANTR, "giantr"); gfxNeedSheet(SH_GIANTB, "giantb"); synthSfx(SFX_LAUGH, 1.1f, -.5f, .62f); synthSfx(SFX_LAUGH, 1.1f, .5f, .54f); shake = 1; }
    if (skipNext(w.grandT) == (int)SKY_CALLS) synthSfx(SFX_WIND, 1.1f, 0, 1.5f); }
void Director::ropeEv(const Ev& e, V3 p) {
    if (e.a < 0) { synthSfx(SFX_CLANG, .5f, 0, 2.1f); return; } const bool great = e.a >= 100, over = w.p.st == P_DASH || w.p.slipT > 0; const int n = great ? e.a - 100 : e.a;
    if (!great && !n) return; synthSfx(SFX_SWING, great ? 1.3f : .8f, 0, great ? .5f : .8f); if (over) synthSfx(SFX_BELL, .8f, 0, 1 + .125f * n);   // one note higher each time
    if (great) { shake = std::max(shake, .45f); burst(p + V3{0, .08f, 0}, 26, {2.8f, 1.9f, .8f, 0}, 4.2f, 0, .8f); } }

void Director::ropeDraw(Frame& f) {
    const SoftEnemy *a = nullptr, *b = nullptr; for (const SoftEnemy& e : B.e) if (e.on && e.ropes()) (e.kind == K_DOLLR ? a : b) = &e;
    if (a && b && !skipping()) { const float t = a->t + B.k, ph = a->st == E_STRIKE ? ropeTurn(0) + 6.28318f * t / ROPE_T : 0, k = a->st == E_STRIKE ? 1 : clamp((t - ROPE_READY + 14) / 14.f, 0, 1); const bool taut = a->st == E_WIND; const V3 A{a->x, HAND_Y, a->z}, C{b->x, HAND_Y, b->z}, n = norm(V3{C.z - A.z, 0, A.x - C.x}); V3 low = (A + C) * .5f;
        const float out = clamp(t / 16.f, 0, 1); if (taut) low.y = t < ROPE_READY ? .05f : TAUT_Y; else { const float R = ROPE_RAD; low = low + n * (R * std::sin(ph)); low.y = R * (1 - std::cos(ph)) + .06f + TAUT_Y * clamp(1 - t / 8, 0, 1); }
        const float dim = .25f + .75f * k; bent(f, A, C, low, ROPE_BITS, ROPE_THICK, V4{ROPE_COL.x * dim, ROPE_COL.y * dim, ROPE_COL.z * dim, ROPE_COL.w} * out, 0); f.lights.push_back({low + V3{0, .4f, 0}, V3{1.2f, .3f, .25f} * k, 2.6f, 0, false}); }
    if (skyK <= .01f) return; const float s = std::sin(f.camYaw), c = std::cos(f.camYaw), up = smooth(skyK), t = w.grandT + B.k, ph = skipping() ? skipTurn(t) : PI, turn = ph / (2 * PI), high = .5f - .5f * std::cos(ph); const V3 away{-s, 0, -c}, right{c, 0, -s}, mid{(w.b.x0 + w.b.x1) * .5f, 0, (w.b.z0 + w.b.z1) * .5f}, me{w.p.x, 0, w.p.z}; V3 hand[2];
    for (int q = 0; q < 2; q++) { const float side = q ? 1.f : -1.f; Sprite g; g.sheet = q ? SH_GIANTB : SH_GIANTR; g.scale = SKY_SCALE; g.shadow = 0; g.glow = 1.5f; g.yaw = f.camYaw; g.pos = mid + away * SKY_FAR + right * (side * SKY_SIDE) + V3{0, SKY_LOW + (SKY_Y - SKY_LOW) * up + .25f * std::sin((float)now * 1.7f + q), 0};
        int first = 0, n = 1; for (int i = 0; i < SHEETS[g.sheet].nclips; i++) if (!strcmp(SHEETS[g.sheet].clips[i].name, "reach")) { first = SHEETS[g.sheet].clips[i].first; n = SHEETS[g.sheet].clips[i].count; } const float u = turn + 1 - std::floor(turn + 1); g.anim = {(float)(first + std::min(n - 1, (int)(u * n))), 1, 1, 0}; g.loop = 0; f.sprites.push_back(g);
        hand[q] = g.pos + right * (-side * SKY_HAND_X) + V3{0, SKY_HAND_LO + (SKY_HAND_HI - SKY_HAND_LO) * high, 0} - away * 1.2f; f.lights.push_back({g.pos + V3{0, 8, 0} - away * 5, q ? V3{3.4f, 2.0f, 2.2f} : V3{3.4f, 1.5f, 1.2f}, 17, .04f, false}); Fx e; e.c = hand[q]; e.u = right * .8f; e.v = {0, .8f, 0}; e.kind = FX_GLOW; e.col = V4{SKY_COL.x, SKY_COL.y, SKY_COL.z, 0} * (.7f * up); f.fx.push_back(e); }
    if (!skipping()) return; const V3 low = me - away * (SKY_RAD * std::sin(ph)) + V3{0, SKY_RAD * (1 - std::cos(ph)) + .07f, 0}; bent(f, hand[0], hand[1], low, SKY_BITS, SKY_THICK, SKY_COL * up, .16f);
    const float near = clamp(1 - high * 6, 0, 1); f.lights.push_back({low + V3{0, .6f, 0}, V3{3.4f, 2.3f, 1.0f} * (.3f + near), 9, 0, false}); }

void Director::skipLook(Frame& f) {
    if (skyK <= .001f) return; const float k = smooth(skyK), s = std::sin(f.camYaw), c = std::cos(f.camYaw), j = std::sin(f.time * 77) * shake * .04f; const V3 p{w.p.x, 0, w.p.z}; V3 eye{p.x + s * EYE_BACK, EYE_Y, p.z + c * EYE_BACK}; { const float mx = (w.b.x0 + w.b.x1) * .5f, mz = (w.b.z0 + w.b.z1) * .5f, r = std::hypot(eye.x - mx, eye.z - mz); if (r > EYE_WITHIN) { eye.x = mx + (eye.x - mx) * EYE_WITHIN / r; eye.z = mz + (eye.z - mz) * EYE_WITHIN / r; } const float back = (eye.x - p.x) * s + (eye.z - p.z) * c; if (back < EYE_NEAREST) { eye.x += s * (EYE_NEAREST - back); eye.z += c * (EYE_NEAREST - back); } } const V3 at{p.x, EYE_Y + AIM_UP + j, p.z};
    f.at = f.at + (at - f.at) * k; f.eye = f.eye + (eye - f.eye) * k; f.fovY += (EYE_FOV - f.fovY) * k; f.post.focus += (EYE_BACK + 4 - f.post.focus) * k; f.gauze = false; f.stars = std::max(f.stars, k); f.aurora += (.12f - f.aurora) * k; f.skyTop = f.skyTop + (V3{.05f, .005f, .035f} - f.skyTop) * (k * .85f); f.skyHor = f.skyHor + (V3{.42f, .06f, .12f} - f.skyHor) * (k * .8f); }

void Director::skipUi(Frame& f) {
    if (w.grand == K_KING && show.cmd >= 0 && w.grandT < SKY_TITLE) { const float t = (float)w.grandT, a = clamp(t / 14, 0, 1) * clamp((SKY_TITLE - t) / 24, 0, 1); text(f, 0, 28, 640, 150, tr("The swords fall where you are GOING. Change your mind!", "Les épées tombent là où tu VAS. Change d'avis !"), {1, 1, 1, .95f * a}, 1); }
    if (!skipping() || show.cmd < 0 || w.grandT > SKY_TITLE) return; const float t = (float)w.grandT, a = clamp(t / 14, 0, 1) * clamp((SKY_TITLE - t) / 24, 0, 1), slam = clamp(1 - t / 12, 0, 1); const Cmd& c = cmds[show.cmd];
    text(f, 2, 74 * (1 + .5f * slam), 640, 176, tr(c.en, c.fr), {1, .93f, .80f, a}, 1); text(f, 0, 28, 640, 218, tr("Leap as it passes: {dash}", "Bondis quand elle passe : {dash}"), {1, 1, 1, .9f * a}, 1); }
}  // namespace sol
