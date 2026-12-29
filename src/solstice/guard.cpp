// guard.cpp — when a cut goes in (the user, about the great ones: "des fois c'est bloqué, des fois ça touche").
// A plain cut goes in, unless she is in too much of a hurry (below). Just after their blow, or stunned, they stop nothing at all, however fast she strikes: then a WHITE ring lies at their feet and closes with the time that is left, and a white stone turns over their head: white, because gold is a blow
// that is certain and blue one that can still be changed. It says what opening() says in sim.cpp, nothing of its own. A cut that is stopped: a cold spark, never white.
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
        Fx q; q.c = {e.x, .07f, e.z}; q.u = {r, 0, 0}; q.v = {0, 0, r}; q.kind = FX_RING; q.col = V4{2.5f, 2.6f, 2.8f, 0} * beat; q.par = {OPEN_THICK, 0, 0, 0}; f.fx.push_back(q); const float up = 2.45f * (giant(e.kind) ? 1.5f : 1) + .07f * std::sin((float)now * 6); Fx s = q; s.c = {e.x, up, e.z}; s.u = {.17f, 0, 0}; s.v = {0, .25f, 0}; s.kind = FX_STONE; s.col = {2.6f, 2.7f, 2.9f, 1}; s.par = {(float)now * 2.2f, 0, 0, 0}; f.fx.push_back(s);
        f.lights.push_back({{e.x, 1.3f, e.z + .5f}, V3{1.5f, 1.6f, 1.8f} * (.5f + .5f * left), 3.6f * big, 0, false}); } }
// HASTE. Under the life of a great one, their guard: five plates of steel. They come up as she hammers, go down as soon as she breathes; the more of them are up, the more cuts are stopped (raised() in sim.cpp).
const int PLATES = 5; const float PLATE = 25, PLATE_GAP = 36, PLATE_Y = 68, HASTY_SAID = 1.1f;
void Director::guardUi(Frame& f) {
    auto rect = [&](float x, float y, float w1, float h, V4 c) { f.ui.push_back({x, y, w1, h, 0, 0, 1, 1, c, 4, 0}); };
    bool any = false; for (const Enemy& q : w.e) any |= q.on && !q.lie && !q.friendly() && guarded(q.kind) && q.st != E_DEAD; if (!any || !w.canStrike) return;
    const float up = raised(w) * PLATES, x = 640 - (PLATES - 1) * PLATE_GAP / 2, t = (float)(now - hastyAt);
    for (int i = 0; i < PLATES; i++) { const float k = clamp(up - i, 0, 1), cx = x + i * PLATE_GAP; rect(cx - PLATE / 2 - 1.5f, PLATE_Y - 1.5f, PLATE + 3, PLATE + 3, {.01f, .015f, .05f, .85f}); rect(cx - PLATE / 2, PLATE_Y, PLATE, PLATE, {.16f, .19f, .28f, .8f}); if (k > 0) rect(cx - PLATE / 2, PLATE_Y + PLATE * (1 - k), PLATE, PLATE * k, {.72f, .80f, .95f, 1}); }
    if (t < HASTY_SAID) text(f, 2, 28, 640, PLATE_Y + 54, tr("TOO FAST: PARRIED", "TROP VITE : PARÉ"), {.78f, .86f, 1, clamp((HASTY_SAID - t) * 3, 0, 1)}, 1); }
}  // namespace sol
