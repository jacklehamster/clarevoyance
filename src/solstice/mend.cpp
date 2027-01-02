// mend.cpp — HER LIVES COME BACK WHERE SHE SEWS (the user: "je voulais réfléchir s'il y a un meilleur moyen de replenisher les vies à chaque checkpoint"; then "ça va pour s'asseoir et recoudre",
// "on peut faire plus simple?", "le nœud qui rend tout, c'est un peu trop: ça veut dire, les nœuds c'est des checkpoints").
// Nothing comes back by itself between two fights any more: a knot of her father's blue thread (`rest X Z`, the checkpoint) gives STITCHES lives back, once. She stops beside it, {strike}: she sits down,
// draws the hem of her cape over her knee and mends it; one stitch, one life, one note. Nothing to aim at; whoever moves gets up. Whoever dies begins that fight again with all of them, as ever, and all
// of them are there before somebody great. For now only from chapter MENDS_FROM to MENDS_TO: the user has to play it first.
#include <algorithm>
#include <cmath>
#include "director.h"
#include "sprite_index.h"
#include "waits.h"
#include "../stage/synth.h"
using namespace st;
namespace sol {
const int   MENDS_FROM = 1, MENDS_TO = 2, STITCHES = 2;
const float SEW_NEAR = 1.55f, SITS = .70f, STITCH = .80f, RISES = .55f, SEW_FPS = 8, PILLAR_NEAR = 4.6f;       // how near; seconds before the first stitch, between two, after the last
const int   GIVES_UP = 600;      // ticks: the bot, on its way to a knot
const float NOTE[] = {1, 1.25f, 1.5f, 2, 2.5f};

bool Director::mends() const { return chapter >= MENDS_FROM && chapter <= MENDS_TO && !w.cat.on; }
int  Director::livesAtPause() const { return mends() && bossEn.empty() ? std::min<int>(w.p.hp, hpMax) : hpMax; }      // what a checkpoint leaves her

Thing* Director::knotNear(float within) {   // the one she could sit down at now (or, from a little farther, the one whose name is shown)
    if (!mends() || mend.on || w.p.hp >= hpMax || w.foes() || inRule || w.p.st != P_FREE || advice.on || !w.ally || travelT > 0 || (waitFor != W_EXPLORE && waitFor != W_REACH && waitFor != W_NEAR) || listener() >= 0) return nullptr;
    for (Thing& t : things) if (t.kind == TH_REST && !t.done && t.name.empty() && std::hypot(t.x - w.p.x, t.z - w.p.z) < (within > 0 ? within : SEW_NEAR) && std::fabs(restHeight(t) - deckY) < .2f) return &t; return nullptr; }

void Director::mendTick(Keys& k) {
    if (!mend.on) { Thing* t = k.in.strike ? knotNear() : nullptr; if (!t) return; mend = Mend(); mend.on = true; mend.since = now; mend.x = t->x; mend.z = t->z; gfxNeedSheet(SH_SEWS, "sews"); w.p.vx = w.p.vz = 0; k.in = Input(); synthSfx(SFX_SLIP, .6f, 0, .8f); return; }
    const float s = (float)(now - mend.since); const bool up = s > .25f && (std::hypot(k.in.mx, k.in.mz) > .3f || k.in.dash); k.in = Input();
    if (up || w.p.st != P_FREE || w.foes() || inRule) { mend.on = false; synthSfx(SFX_SLIP, .5f, 0, 1.1f); return; }
    w.p.yaw += std::remainder(camYaw + .55f - w.p.yaw, 2 * PI) * .15f;      // one sees what she does
    if (mend.sewn < STITCHES && w.p.hp < hpMax && s > SITS + mend.sewn * STITCH) {
        w.p.hp++; synthSfx(SFX_SEW, .5f, 0, 1.2f); synthSfx(SFX_BELL, .55f, 0, 2 * NOTE[std::min(mend.sewn, 4)]); burst({w.p.x, .55f, w.p.z}, 16, {.5f, 1.3f, 2.4f, 0}, 1.2f, 1, 2.2f); mend.sewn++; mend.last = now;
        for (Thing& t : things) if (t.kind == TH_REST && t.x == mend.x && t.z == mend.z) t.done = true; if (bot) tells("MEND ch=%d %s hp=%d/%d\n", chapter, place.empty() ? "road" : place.c_str(), w.p.hp, hpMax); }
    if ((mend.sewn >= STITCHES || w.p.hp >= hpMax) && now - mend.last > RISES) mend.on = false; }

bool Director::mendBot(Keys& k) {   // the bot sews whenever it comes by
    if (mend.on) { k.in = Input(); return true; } if (!mends() || w.p.hp >= hpMax || w.foes() || inRule) return false; if (knotNear()) { k.in = Input(); k.in.strike = true; return true; }
    if (w.nDecks && w.p.st == P_FREE) for (const Thing& t : things) if (t.kind == TH_REST && !t.done && t.name.empty()) { const float d = std::hypot(t.x - w.p.x, t.z - w.p.z), up = restHeight(t) - deckY;      // one on a pillar: one leap aside, from the storey below
        if (up > -.1f && up < STOREY * 1.1f && d < PILLAR_NEAR) { k.in = Input(); k.in.mx = (t.x - w.p.x) / std::max(d, .01f); k.in.mz = (t.z - w.p.z) / std::max(d, .01f); if (up > .5f && w.p.dashCd > 0) k.in = Input(); else k.in.dash = up > .5f; return true; } }
    if (waitFor == W_EXPLORE && !w.nDecks) for (Thing& t : things) if (t.kind == TH_REST && !t.done && t.name.empty() && std::hypot(t.x - w.p.x, t.z - w.p.z) < 9 && t.tries < GIVES_UP) { t.tries++; bool leap = false; k.in = Input(); if (route(t.x, t.z, SEW_NEAR * .8f, k.in, leap)) { k.in.dash = leap; return true; } }   // round the corners; if it cannot be reached, never mind
    if (waitFor == W_REACH) for (const Thing& t : things) if (t.kind == TH_REST && !t.done && t.name.empty() && std::hypot(t.x - w.p.x, t.z - w.p.z) < 9) { k.in.mx = clamp(t.x - w.p.x, -1, 1); k.in.mz = clamp(t.z - w.p.z, -1, 1); return true; } return false; }

void Director::mendDraws(Sprite& s) const {
    if (!mend.on || !gfxSheetReady(SH_SEWS)) return; const float t = (float)(now - mend.since); const bool looks = t < .3f || mend.sewn >= STITCHES || w.p.hp >= hpMax; s.sheet = SH_SEWS; s.anim = clipAnim(SH_SEWS, looks ? "look" : "sew", now, t, looks ? 2 : SEW_FPS, &s.loop); }

float Director::restHeight(const Thing& t) const { return w.nDecks ? deckAt(w, t.x, t.z) * STOREY : 0; }
}  // namespace sol
