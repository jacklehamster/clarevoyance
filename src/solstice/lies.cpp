// lies.cpp — the garden of lies: ten of Amblico around Clare, ten swords one after the other, and only one of them is real.
// What her gift shows is the same for the ten (that is his power): the same gold line, the same gesture, the same blade. The light alone does not lie:
// he has a shadow, and so has his sword. A false one comes undone in the middle, in violet thread. The fight itself is in sim.cpp (lies()).
#include "director.h"
#include "sprite_index.h"
#include "../stage/synth.h"
#include <algorithm>
#include <cmath>
#include <cstring>
using namespace st;
namespace sol {
const float BLADE_L = 1.05f, BLADE_W = .085f, BLADE_H = 1.35f, HANGS = .75f;     // half its length, its width, how high it flies, how far in front of him it hangs
const int   LIE_IN = 16, LIE_STEP = 2, LIE_OUT = 18;                             // ticks: they appear, one after the other; and go
const V4    LIE_COL{1.15f, .50f, 1.6f, 0}, STEEL{1.5f, 1.45f, 1.8f, .95f}, WARN{1.75f, .74f, .20f, 0};

void Director::liesTick() {   // the sounds, and the lies that come undone
    if (w.grand != K_AMBLICO) { liesAt = -1; return; } if (w.grandT == liesAt) return; liesAt = w.grandT; const LieWave v = lieWave(w.grandT); if (v.k < 0) return;
    if (v.r == 1) { synthSfx(SFX_EVADE, .7f, 0, .7f); shake = std::max(shake, .25f); }
    for (int i = 0; i < LIARS; i++) { const LieBody b = lieBody(w, i, v.gap); const float pan = clamp((b.x - w.p.x) * .12f, -.8f, .8f);
        if (v.r == LIE_IN / 2 + i * LIE_STEP) burst({b.x, 1.f, b.z}, 7, LIE_COL, 1.6f, .4f, 1.2f);
        if (v.r == b.at) synthSfx(SFX_SWING, .55f, pan, 1.25f + .05f * (i % 4));
        if (!b.real && v.r == b.at + LIE_FLY / 2) { burst({w.lieX, BLADE_H * .8f, w.lieZ}, 9, LIE_COL, 2.6f, .2f, 1.4f); }
        if (b.real && v.r == b.at + LIE_FLY) synthSfx(SFX_CLANG, .7f, pan, .8f); } }

void Director::liesDraw(Frame& f) {
    if (w.grand != K_AMBLICO) return; const LieWave v = lieWave(w.grandT); if (v.k < 0 || v.r < 1) return; const float r = v.r + B.k, gone = clamp((v.len - r) / LIE_OUT, 0, 1);
    auto flat = [&](float x, float z, float yaw, float sx, float sz, int kind, V4 col, V4 par, float y) { Fx e; e.c = {x, y, z}; e.u = V3{std::cos(yaw), 0, -std::sin(yaw)} * sx; e.v = V3{std::sin(yaw), 0, std::cos(yaw)} * sz; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); };
    auto frame = [&](const char* clip, float at) { const SheetDef& S = SHEETS[SH_AMBLICO]; for (int i = 0; i < S.nclips; i++) if (!strcmp(S.clips[i].name, clip)) return V4{(float)(S.clips[i].first + std::min(S.clips[i].count - 1, (int)(clamp(at, 0, .999f) * S.clips[i].count))), 1, 1, 0}; return V4{0, 1, 1, 0}; };
    for (int i = 0; i < LIARS; i++) { const LieBody b = lieBody(w, i, v.gap); const float in = clamp((r - i * LIE_STEP) / LIE_IN, 0, 1), yaw = std::atan2(b.dx, b.dz), fly = (r - b.at) / LIE_FLY, near = clamp(1 - (b.at - r) / (float)LIE_SHOW, 0, 1); if (in <= 0) continue;
        Sprite s; s.sheet = SH_AMBLICO; s.scale = SHEETS[SH_AMBLICO].scale; s.pos = {b.x, 0, b.z}; s.yaw = yaw; s.loop = 0; s.shadow = b.real ? 1.f : 0.f; s.tint.w = in * gone; s.anim = fly < 0 ? frame("windup", near) : fly < 1.2f ? frame("strike", fly) : frame("recover", (fly - 1.2f) * .5f); f.sprites.push_back(s);
        if (fly < 0) { flat(b.x + b.dx * LIE_RING, b.z + b.dz * LIE_RING, yaw, .30f + .22f * near, LIE_RING, FX_LINE, WARN * (in * (.22f + .6f * near * near)), {near, std::floor(2 * LIE_RING * 1.4f), 0, 0}, .035f); }
        if (fly >= 1 || (!b.real && fly >= .5f)) continue;
        const float d = HANGS + (fly > 0 ? fly * 2 * LIE_RING : -.25f * near); const V3 c{b.x + b.dx * d, BLADE_H - (fly > 0 ? .55f * fly : 0), b.z + b.dz * d}, dir{b.dx, fly > 0 ? -.05f : 0, b.dz}, side{b.dz, 0, -b.dx};
        for (int q = 0; q < 2; q++) { Fx e; e.c = c; e.v = dir * (BLADE_L * in); e.u = (q ? V3{0, 1, 0} : side) * BLADE_W; e.kind = FX_STONE; e.col = STEEL * in; e.par = {i * .7f + q, 0, 0, 0}; f.fx.push_back(e); }
        { Fx e; e.c = c - dir * (BLADE_L * .62f); e.u = side * .24f; e.v = dir * .045f; e.kind = FX_STONE; e.col = V4{1.3f, .85f, .3f, .95f} * in; f.fx.push_back(e); }   // the guard
        if (fly > 0) { Fx e; e.c = c - dir * 1.1f; e.u = side * .05f; e.v = dir * 1.3f; e.kind = FX_SHARD; e.col = V4{1.1f, .8f, 1.6f, 0} * .8f; f.fx.push_back(e); f.lights.push_back({c, {1.2f, .8f, 1.7f}, 2.6f, 0, false}); }
        if (b.real) flat(c.x, c.z, yaw, .20f, BLADE_L * 1.05f, FX_BLOB, {.004f, .002f, .012f, .9f * in}, {}, .05f); } }   // the only thing that tells
}  // namespace sol
