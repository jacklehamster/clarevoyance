// pigeons.cpp — the pigeons of the roof, of the square and of the market (chapter 8; the user: "faut qu'ils volent si on part dessus. Et ils peuvent revenir").
// They peck and take a few steps. As soon as somebody comes too near they all go up, one after the other, turn over the roofs, and come
// down again once there is nobody left, each of them a little farther on than before. Picture and sound only.
#include <algorithm>
#include <cmath>
#include <functional>
#include "director.h"
#include "modern.h"
namespace sol {
using namespace st;
using namespace town;
namespace {
struct Yard { const char* theme; int birds; float x, z, hx, hz, r, h; };                             // where they stay; how wide and how high they turn
const Yard YARDS[] = {{"roof", 9, -.4f, -1.9f, 1.5f, 1.3f, 9.0f, 4.2f}, {"square", 15, 5.1f, -3.0f, 1.9f, 1.8f, 9.0f, 5.4f}, {"stalls", 8, -2.9f, -27.4f, 1.4f, 1.3f, 5.6f, 7.4f}};
const float SCARED_R = 1.35f, CLEAR_R = 3.4f;                                                         // how near one may come; how far one must be before they dare
const float UP_AFTER = .07f, UP_TAKES = 1.7f, AWAY_LEAST = 6.5f, DOWN_AFTER = .22f, DOWN_TAKES = 2.6f;   // seconds, from one bird to the next; in the air at least
const float RING_SPEED = .62f, FLAPS = 26, GLIDES = 9, FLAP_WIDE = 1.05f, SIZE = 1.10f, STANDS = .118f;
float h(int a, int b) { return hash2(a, b); }
int mesh(const std::function<void(Builder&)>& f) { Builder b; f(b); return gfxMesh(b.v, b.i); }
V3 home(const Yard& y, int i, int turn) { const float a = i * 2.4f + turn * 1.7f, r = std::sqrt((i + .6f) / y.birds); return {y.x + y.hx * r * std::sin(a), 0, y.z + y.hz * r * std::cos(a)}; }
V3 ring(const Yard& y, int i, float t) { const float a = t * RING_SPEED + i * .17f + .35f * h(i, 4), r = y.r + 2.2f * h(i, 5) + .5f * std::sin(t * 1.3f + i); return {y.x + r * std::sin(a), y.h + 1.5f * h(i, 6) + .45f * std::sin(t * .9f + i * 2), y.z - 4 + r * std::cos(a)}; }
float ease(float u) { u = clamp(u, 0, 1); return u * u * (3 - 2 * u); }
}  // namespace

void Director::pigeonsDraw(Frame& f) {
    const Yard* yard = nullptr; for (const Yard& q : YARDS) if (theme == q.theme) yard = &q; if (!yard || place.empty()) return; const Yard& Y = *yard; const int PIGEONS = Y.birds;
    static int body[2] = {-1, -1}, head = -1, wing[2], folded[2];
    if (head < 0) { for (int q = 0; q < 2; q++) { const Mat g = mt(q ? 0xd8d8d6 : 0x8a94a0), dark = mt(q ? 0xa8a8aa : 0x5c6670);
            body[q] = mesh([&](Builder& b) { b.ball({0, 0, 0}, {.065f, .068f, .125f}, 12, g); b.ball({0, .045f, .075f}, {.045f, .055f, .050f}, 10, mt(q ? 0xc8c8c8 : 0x6c7c86)); b.ball({0, .062f, .092f}, {.036f, .046f, .034f}, 10, mt(q ? 0xc8c8c8 : 0x66747e)); for (int s = -1; s <= 1; s += 2) { b.tri({-.035f * s, .02f, -.08f}, {.035f * s, .02f, -.08f}, {.045f * s, -.005f, -.25f}, dark); b.tri({-.035f * s, .02f, -.08f}, {.045f * s, -.005f, -.25f}, {-.045f * s, -.005f, -.25f}, dark); } });
            wing[q] = mesh([&](Builder& b) { for (int s = 0; s < 2; s++) { const V3 p[5] = {{.03f, .03f, .07f}, {.17f, .03f, .10f}, {.36f, .03f, -.02f}, {.17f, .03f, -.08f}, {.03f, .03f, -.08f}}; for (int k = 1; k < 4; k++) if (s) b.tri(p[0], p[k], p[k + 1], k == 2 ? dark : g); else b.tri(p[0], p[k + 1], p[k], k == 2 ? dark : g); } });
            folded[q] = mesh([&](Builder& b) { b.ball({.052f, .012f, -.035f}, {.022f, .045f, .115f}, 10, g); b.box({.060f, -.004f, -.075f}, {.018f, .008f, .035f}, dark); b.box({.062f, .012f, -.045f}, {.017f, .006f, .030f}, dark); b.tube({.028f, -.05f, .01f}, {.030f, -.105f, .014f}, .006f, .005f, 5, mt(0xc86a5a)); b.ball({.030f, -.106f, .024f}, {.012f, .004f, .020f}, 6, mt(0xc86a5a)); }); }
        head = mesh([](Builder& b) { b.ball({0, .018f, .006f}, {.030f, .033f, .034f}, 10, mt(0x76828c)); b.tube({0, .012f, .004f}, {0, -.045f, -.022f}, .024f, .034f, 9, mt(0x6c7c86)); b.tube({0, .02f, .04f}, {0, .012f, .072f}, .010f, .003f, 6, mt(0x2a2622)); for (int s = -1; s <= 1; s += 2) b.ball({s * .027f, .024f, .016f}, {.005f, .005f, .005f}, 6, mt(0xe08030)); }); }
    // who is near
    float near = 1e9f; const Actor* chair = pushed.empty() ? nullptr : actor(pushed); for (int i = 0; i < PIGEONS; i++) { const V3 p = home(Y, i, flock.turn); near = std::min(near, std::hypot(p.x - w.p.x, p.z - w.p.z)); if (chair) near = std::min(near, std::hypot(p.x - chair->x, p.z - chair->z)); }
    const double up = now - flock.upAt; if (flock.upAt > now) flock = Flock();
    if (flock.upAt < 0) { if (near < SCARED_R) { flock.upAt = now; flock.downAt = -1; flock.heard = 0; } }
    else if (flock.downAt < 0) { for (; flock.heard < PIGEONS && up > flock.heard * UP_AFTER; flock.heard++) synthSfx(SFX_FLAP, .42f, .5f * (h(flock.heard, 9) - .5f), 2.1f + .5f * h(flock.heard, 8)); if (up > AWAY_LEAST) { float clear = 1e9f; for (int i = 0; i < PIGEONS; i++) { const V3 p = home(Y, i, flock.turn + 1); clear = std::min(clear, std::hypot(p.x - w.p.x, p.z - w.p.z)); } if (clear > CLEAR_R) { flock.downAt = now; flock.turn++; } } }
    else if (near < SCARED_R && now - flock.downAt > DOWN_TAKES) { flock.upAt = now; flock.downAt = -1; flock.heard = 0; }
    const float t = (float)now;
    for (int i = 0; i < PIGEONS; i++) {
        const int q = h(i, 1) > .68f; const V3 from = home(Y, i, flock.downAt >= 0 ? flock.turn : flock.turn); V3 p = from; float yaw = h(i, 3) * 6, air = 0, pitch = 0, nod = 0, bank = 0, beat = FLAPS;
        auto at = [&](double when) {   // where it is at that moment: one path, so that it always looks where it goes
            if (flock.upAt < 0) return from; const float a = (float)(when - flock.upAt) - i * UP_AFTER; if (flock.downAt < 0) { if (a <= 0) return from; const float u = clamp(a / UP_TAKES, 0, 1), k = ease(u); const V3 r = ring(Y, i, (float)when); return V3{from.x + (r.x - from.x) * k * u, from.y + (r.y - from.y) * std::sin(u * PI / 2), from.z + (r.z - from.z) * k * u}; }
            const float d = (float)(when - flock.downAt) - i * DOWN_AFTER, u = clamp(d / DOWN_TAKES, 0, 1), k = ease(u); const V3 r = ring(Y, i, (float)when); return V3{r.x + (from.x - r.x) * k, r.y * (1 - k) * (1 - .35f * u), r.z + (from.z - r.z) * k}; };
        p = at(now); const V3 q0 = at(now - .05), v = (p - q0) * 20.f; air = p.y > .02f ? 1.f : 0.f;
        if (air > 0) { const float flat = std::hypot(v.x, v.z); if (flat > .05f) yaw = std::atan2(v.x, v.z); pitch = -clamp(std::atan2(v.y, std::max(1.f, flat)), -.6f, .8f); const bool calm = p.y > Y.h - .4f && std::sin(t * .8f + i * 1.9f) > .35f; beat = calm ? GLIDES : FLAPS; bank = calm ? .22f : .08f; }
        else { const float s = t * .9f + h(i, 2) * 40, n = std::floor(s), u = s - n; const int c = (int)n; const float step = h(c, i + 20); yaw += (h(c, i + 40) - .5f) * 1.6f * ease(u * 3) + (h(c - 1, i + 40) - .5f) * 1.6f * (1 - ease(u * 3)); if (step > .45f) nod = std::pow(std::fabs(std::sin(u * PI * 3)), 2.f); else if (step < .2f) { nod = .12f * std::fabs(std::sin(u * PI * 5)); p.y += .006f * std::fabs(std::sin(u * PI * 5)); } }   // it pecks, or looks about
        const float lift = air > 0 ? STANDS * clamp(1 - p.y, 0, 1) : STANDS; const M4 m = translate(p + V3{0, lift, 0}) * rotY(yaw) * rotX(air > 0 ? pitch : nod * .35f) * rotZ(bank * std::sin(t * .8f + i)) * scale({SIZE, SIZE, SIZE});
        f.draws.push_back({body[q], m, {1, 1, 1, 0}}); f.draws.push_back({head, m * translate({0, .105f - nod * .075f, .105f + nod * .030f}) * rotX(nod * 1.1f), {1, 1, 1, 0}});
        if (air > 0) { const float fl = beat > GLIDES ? FLAP_WIDE * std::sin(t * beat + i * 2.1f) : .16f + .10f * std::sin(t * beat + i); f.draws.push_back({wing[q], m * rotZ(fl), {1, 1, 1, 0}}); f.draws.push_back({wing[q], m * rotY(0) * scale({-1, 1, 1}) * rotZ(fl), {1, 1, 1, 0}}); }
        else for (int s = -1; s <= 1; s += 2) f.draws.push_back({folded[q], m * translate({s < 0 ? -.104f : 0, 0, 0}), {1, 1, 1, 0}});
    }
    if (flock.downAt >= 0 && now - flock.downAt > DOWN_TAKES + PIGEONS * DOWN_AFTER) { flock.upAt = -1; flock.downAt = -1; }
}
}  // namespace sol
