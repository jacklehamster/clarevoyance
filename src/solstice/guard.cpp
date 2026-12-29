// guard.cpp — when a cut goes in (the user, about the great ones: "des fois c'est bloqué, des fois ça touche"). Two signs and no more ("essaye de limiter les visuals pendant les combats"):
// under their name, three diamonds: each cut lights one, and once all three are lit the next cut is ALWAYS parried; she breathes, they go out. At their feet, just after their blow or when they are stunned, a WHITE ring that closes with the time that is left: they stop nothing at all.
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
// HASTE: the diamonds. What is lit is what counts (World::row): there is nothing hidden behind it.
const float PLATE = 25, PLATE_GAP = 36, PLATE_Y = 68, HASTY_SAID = 1.1f;
void Director::guardUi(Frame& f) {
    auto rect = [&](float x, float y, float w1, float h, V4 c) { f.ui.push_back({x, y, w1, h, 0, 0, 1, 1, c, 4, 0}); };
    bool any = false; for (const Enemy& q : w.e) any |= q.on && !q.lie && !q.friendly() && guarded(q.kind) && q.st != E_DEAD; if (!any || !w.canStrike) return;
    const bool all = w.row >= ROW_MOST; const float x = 640 - (ROW_MOST - 1) * PLATE_GAP / 2, t = (float)(now - hastyAt);
    for (int i = 0; i < ROW_MOST; i++) { const float cx = x + i * PLATE_GAP; rect(cx - PLATE / 2 - 1.5f, PLATE_Y - 1.5f, PLATE + 3, PLATE + 3, {.01f, .015f, .05f, .85f}); rect(cx - PLATE / 2, PLATE_Y, PLATE, PLATE, {.16f, .19f, .28f, .8f}); if (i < w.row) rect(cx - PLATE / 2, PLATE_Y, PLATE, PLATE, all ? V4{1, .42f, .34f, 1} : V4{.72f, .80f, .95f, 1}); }
    if (t < HASTY_SAID) text(f, 2, 28, 640, PLATE_Y + 54, tr("FOURTH IN A ROW: PARRIED", "QUATRIÈME DE SUITE : PARÉ"), {.78f, .86f, 1, clamp((HASTY_SAID - t) * 3, 0, 1)}, 1); }
}  // namespace sol
