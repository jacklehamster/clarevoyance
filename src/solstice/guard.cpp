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
}  // namespace sol
