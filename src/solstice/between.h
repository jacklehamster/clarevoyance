// In the Sight the world makes one step in SIGHT_SLOW, but the picture must never stutter (the user asked for it): between
// two of those steps, everybody is drawn on the way to where the next one will put them. The world is deterministic, so
// where that is can be known at once, by stepping a copy: nothing is late and nothing is guessed. Pictures only: the
// simulation, its clocks and its ghosts are what they were.
#pragma once
#include "sim.h"
#include <cmath>
#include <cstdlib>

namespace sol {
const float TOO_FAR = 1.2f;                    // further than this in one step, he has vanished and come back: that is not drawn half-way
template <class T> struct Soft : T { float t = 0; };          // the same thing, with a clock that has a fraction
struct SoftEnemy : Enemy { float t = 0, evade = 0; };

struct Between {
    SoftEnemy e[MAX_E]; Soft<Haz> h[MAX_HAZ]; Soft<Cut> c[MAX_CUT]; Soft<Bomb> o[MAX_BOMB]; Soft<Echo> waits[MAX_ECHO]; Shot s[MAX_SHOT]; float wx[WORM], wz[WORM]; float k = 0;

    void set(const World& a, float part) {     // part: 0 this step, 1 the next one
        k = part; World b; if (k > 0) { b = a; b.p.sight = 0; b.stepWorld(nullptr); }
        auto clock = [&](int now, int next, bool same, int way) { return k <= 0 ? (float)now : same && std::abs(next - now) <= 1 ? now + (next - now) * k : now + way * k; };
        for (int i = 0; i < MAX_E; i++) { const Enemy &p = a.e[i], &q = b.e[i]; SoftEnemy& d = e[i]; (Enemy&)d = p; if (!p.on) continue; const bool same = k > 0 && q.on && q.kind == p.kind;
            d.t = clock(p.t, q.t, same && q.st == p.st, 1); d.evade = clock(p.evade, q.evade, same, 0); if (!same || std::hypot(q.x - p.x, q.z - p.z) > TOO_FAR) continue;
            d.x += (q.x - p.x) * k; d.z += (q.z - p.z) * k; d.yaw += std::remainder(q.yaw - p.yaw, 6.2831853f) * k; }
        auto falls = [&](auto& to, const auto& from, const auto& next, int n) { for (int i = 0; i < n; i++) { static_cast<Plain<decltype(from[0])>&>(to[i]) = from[i]; if (from[i].on) to[i].t = clock(from[i].t, next[i].t, next[i].on == from[i].on && next[i].x == from[i].x, -1); } };
        falls(h, a.h, b.h, MAX_HAZ); falls(c, a.c, b.c, MAX_CUT); falls(o, a.o, b.o, MAX_BOMB); falls(waits, a.waits, b.waits, MAX_ECHO);
        for (int i = 0; i < WORM; i++) { const float go = k > 0 && std::hypot(b.wormX[i] - a.wormX[i], b.wormZ[i] - a.wormZ[i]) < TOO_FAR ? k : 0; wx[i] = a.wormX[i] + (b.wormX[i] - a.wormX[i]) * go; wz[i] = a.wormZ[i] + (b.wormZ[i] - a.wormZ[i]) * go; }
        for (int i = 0; i < MAX_SHOT; i++) { s[i] = a.s[i]; s[i].x += s[i].vx * k; s[i].z += s[i].vz * k; } }

private:
    template <class T> struct Bare { using type = T; }; template <class T> struct Bare<const T&> { using type = T; };
    template <class T> using Plain = typename Bare<T>::type;
};
}  // namespace sol
