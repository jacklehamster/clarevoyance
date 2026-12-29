// guard.cpp — when a cut goes in (the user, about the great ones: "des fois c'est bloqué, des fois ça touche"). Two signs and no more ("essaye de limiter les visuals pendant les combats"):
// under their name, three diamonds: each cut lights one, and once all three are lit the next one is the big one: it throws them to the ground, and they get up casting. She breathes, they go out. At their feet, just after their blow or when they are stunned, a WHITE ring that closes with the time that is left: whoever strikes now runs no risk.
// White, because gold is a blow that is certain and blue one that can still be changed. It says what opening() says in sim.cpp, nothing of its own.
#include "director.h"
#include "waits.h"
#include <algorithm>
#include <cmath>
using namespace st;
namespace sol {
const float OPEN_WIDE = 1.55f, OPEN_SHUT = .55f, OPEN_THICK = .12f;   // the ring: as it opens, as it closes
void Director::openings(Frame& f) {
    if (mode != M_PLAY || waitFor != W_FIGHT || !w.canStrike || show.on) return;
    for (int i = 0; i < MAX_E; i++) { const float left = opening(w, w.e[i]); if (left <= 0) continue; const SoftEnemy& e = B.e[i]; const float big = giant(e.kind) ? 1.9f : e.kind == K_MAD ? 1.5f : 1, r = big * (OPEN_SHUT + (OPEN_WIDE - OPEN_SHUT) * left), beat = .8f + .2f * std::sin((float)now * 14);
        Fx q; q.c = {e.x, .07f, e.z}; q.u = {r, 0, 0}; q.v = {0, 0, r}; q.kind = FX_RING; q.col = V4{2.5f, 2.6f, 2.8f, 0} * beat; q.par = {OPEN_THICK, 0, 0, 0}; f.fx.push_back(q); } }
// THE DIAMONDS: what is lit is what counts (World::row): there is nothing hidden behind it. All three: they beat, and they drain with the time that is left for the big one.
const float PLATE = 25, PLATE_GAP = 36, PLATE_Y = 68, FULL_IN = .22f;
void Director::guardUi(Frame& f) {
    auto rect = [&](float x, float y, float w1, float h, V4 c) { f.ui.push_back({x, y, w1, h, 0, 0, 1, 1, c, 4, 0}); };
    bool any = false; for (const Enemy& q : w.e) any |= q.on && !q.lie && !q.friendly() && guarded(q.kind) && q.st != E_DEAD; if (!any || !w.canStrike) return;
    const bool all = w.row >= ROW_MOST; const float x = 640 - (ROW_MOST - 1) * PLATE_GAP / 2, t = (float)(now - fullAt), in = all ? clamp(1 - t / FULL_IN, 0, 1) : 0, left = all ? clamp(w.breath / (float)FULL_T, 0, 1) : 1, beat = .5f + .5f * std::sin((float)now * (left < .35f ? 26 : 15));
    for (int i = 0; i < ROW_MOST; i++) { const float cx = x + i * PLATE_GAP, big = PLATE * (1 + .9f * in + (all ? .16f * beat : 0)); rect(cx - big / 2 - 1.5f, PLATE_Y + (PLATE - big) / 2 - 1.5f, big + 3, big + 3, {.01f, .015f, .05f, .85f}); rect(cx - big / 2, PLATE_Y + (PLATE - big) / 2, big, big, {.16f, .19f, .28f, .8f}); if (i < w.row) { const float in1 = all ? big * (.45f + .55f * left) : big; rect(cx - in1 / 2, PLATE_Y + (PLATE - in1) / 2, in1, in1, all ? V4{1, .93f - .12f * beat, .70f - .30f * beat, 1} : V4{.72f, .80f, .95f, 1}); } }
    if (all) text(f, 2, 28 * (1 + .25f * in), 640, PLATE_Y + 56, tr("THE BIG ONE: NOW", "LE GRAND COUP : MAINTENANT"), {1, .90f, .62f, .75f + .25f * beat}, 1); }
}  // namespace sol
