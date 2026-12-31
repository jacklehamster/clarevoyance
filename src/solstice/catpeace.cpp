// catpeace.cpp — THE PEACE WITH THE CAT (chapter 3, the duel with Darius; the user's secret, and a part of the free demo).
// Whoever stands still, and has never wounded the cat, is missed by everything after a while: the fire, the wool and the paws go on raging, at full
// strength and very near, and Darius strikes beside her. One step, one cut, one leap, and it all begins again from nothing. If the cat is wounded once, even by
// a bomb, there is no peace any more in that fight. At the end Darius has no breath left, and the cat comes to talk to her.
// NOTHING may tell it: no hint, no text, no sign.
#include "sim.h"
#include <cmath>
namespace sol {
namespace {
const float BESIDE_NEAR = .14f; const int BESIDE_WAYS = 12;   // how far from her body the edge of a blow falls, in metres; ways that are tried
const float THREAD_GAP = .48f, THREAD_LEAST = 4.6f; const int THREAD_RESTS = 40;   // how far from her middle the thread stops, in metres; she is at least so far from what it turns about; how long it lies there, in ticks
float far(float x, float z) { return std::sqrt(x * x + z * z); }
}
bool atPeace(const World& w) { return w.calm > CALM_FROM; }
void calmTick(World& w) {
    const Enemy* cat = nullptr; bool man = false; for (const Enemy& e : w.e) if (e.on) { if (e.kind == K_MOCHI && e.st != E_DEAD) cat = &e; man |= e.kind == K_MAN; }
    if (!cat || !man || w.scorned || cat->hp < cat->hpMax || cat->st == E_IDLE || cat->st == E_ENTER || w.truce || w.p.st == P_DEAD) { w.calm = 0; return; }
    if (w.calm < CALM_END || w.grand) { if (w.calm < CALM_END) w.calm++; return; }
    w.spared = w.truce = 1; for (Haz& h : w.h) h.on = 0; }   // nobody has been struck: nothing sounds
void fallBeside(World& w, float& x, float& z, float r) {
    const float need = r + .15f + BESIDE_NEAR; float dx = x - w.p.x, dz = z - w.p.z; const float d = far(dx, dz); if (d >= need) return;
    const float from = d > .2f ? std::atan2(dx, dz) : w.rnd() * 6.28318f;
    for (int k = 0; k < BESIDE_WAYS; k++) { const float a = from + (k + 1) / 2 * (k & 1 ? 1 : -1) * 6.28318f / BESIDE_WAYS; const float nx = w.p.x + std::sin(a) * need, nz = w.p.z + std::cos(a) * need; x = nx; z = nz;
        if (w.b.round > 0 ? far(nx, nz) < w.b.round : nx > w.b.x0 && nx < w.b.x1 && nz > w.b.z0 && nz < w.b.z1) return; } }   // the edge of the orchard may be behind her: the other side, then
// Its first angle is a few degrees after her and its last one a few degrees before her: at seven metres that makes 170 degrees out of 180.
// As long as Haz::z is less than one turn's worth, it is the thread that stops; the moment she moves it becomes the usual one, goes on from where it is, and she has to leap.
bool threadStops(World& w, int i, float way) {
    if (w.calm <= CALM_FROM - THREAD_WAIT - THREAD_TURN) return false; const float R = w.b.round > 0 ? w.b.round : 12.f; float d = far(w.p.x, w.p.z);
    if (d < THREAD_LEAST) { const float ux = d > .1f ? w.p.x / d : 0, uz = d > .1f ? w.p.z / d : 1; w.knotX = w.p.x - ux * THREAD_LEAST; w.knotZ = w.p.z - uz * THREAD_LEAST; d = THREAD_LEAST; }   // she stands near the middle, where nothing could miss her: it turns about another place
    const float gap = std::asin(THREAD_GAP / d); for (Haz& h : w.h) if (!h.on) { h = Haz(); h.on = 1; h.kind = H_THREAD; h.from = (uint8_t)i; h.x = std::atan2(w.p.x - w.knotX, w.p.z - w.knotZ) + way * gap; h.z = way * (1 - 2 * gap / 3.14159265f) * THREAD_TURN / (THREAD_TURN - 1.f); h.r = R - far(w.knotX, w.knotZ); h.t = THREAD_WAIT + THREAD_TURN; w.rests = 0; return true; }
    return false; }
void threadRests(World& w, Haz& q) {
    if (q.from >= MAX_E || w.e[q.from].kind != K_MOCHI || std::fabs(q.z) >= 1) return;
    if (w.calm <= 1) { const float way = q.z > 0 ? 1.f : -1.f; if (q.t <= THREAD_TURN) { q.x = threadAngle(q); q.t = THREAD_TURN; } q.z = way; return; }
    if (q.t < 1 && w.rests < THREAD_RESTS) { w.rests++; q.t = 1; } }
}  // namespace sol
