// guard.cpp — when a cut goes in (the user, about the great ones: "des fois c'est bloqué, des fois ça touche").
// They parry nearly all the time. While they do not, a WHITE ring lies at their feet and closes with the time that is left, and a white stone turns over their head: white, because gold is a blow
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
// Under the life of a great one, one diamond for each cut that the guard can still stop. Each parry puts one out; when there is none left the guard is down for a while, and it comes back with fewer of them.
const float DIAMOND = 19, DIAMOND_GAP = 30, DIAMOND_Y = 69, BROKEN_SAID = 1.8f;
void Director::guardUi(Frame& f) {
    auto rect = [&](float x, float y, float w1, float h, V4 c) { f.ui.push_back({x, y, w1, h, 0, 0, 1, 1, c, 4, 0}); };
    const Enemy* e = nullptr; for (const Enemy& q : w.e) if (q.on && !q.lie && !q.friendly() && guarded(q.kind) && q.st != E_DEAD) { e = &q; break; } if (!e || !w.canStrike) return;
    const int n = guardHolds(w, *e), left = e->ajar > 0 ? 0 : n - e->worn; const float x = 640 - (n - 1) * DIAMOND_GAP / 2;
    for (int i = 0; i < n; i++) { rect(x + i * DIAMOND_GAP - DIAMOND / 2 - 1.5f, DIAMOND_Y - 1.5f, DIAMOND + 3, DIAMOND + 3, {.01f, .015f, .05f, .85f}); rect(x + i * DIAMOND_GAP - DIAMOND / 2, DIAMOND_Y, DIAMOND, DIAMOND, i < left ? V4{.72f, .80f, .95f, 1} : V4{.16f, .19f, .28f, .8f}); }
    const float t = (float)(now - brokeAt); if (t < BROKEN_SAID && e->ajar > 0) text(f, 2, 30, 640, DIAMOND_Y + 54, tr("GUARD BROKEN: STRIKE", "GARDE BRISÉE : FRAPPE"), {1, 1, 1, clamp((BROKEN_SAID - t) * 3, 0, 1)}, 1); }
}  // namespace sol
