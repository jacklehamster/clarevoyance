// puddles.cpp — it has rained in the White City, and the cars drive through what is left (the user: "ça serait bien si la voiture éclabousse l'eau un peu et
// laisse des ripples"). Where the water lies is computed by the picture (M_TAR in FS_REAL): `wet` below is the same sum, so that a wheel throws water up where
// one sees water, and nowhere else. Rings go out behind it (Frame::ripples) and break what is reflected there. Picture and sound only.
#include <algorithm>
#include <cmath>
#include "director.h"
namespace sol {
using namespace st;
namespace {
const float WHEEL_X = .80f, AXLE[2] = {1.32f, -1.30f};                        // of the car in modern.cpp, from its middle; the front one first
const float WET = .35f, WADES = 2.2f, FAST = 9.5f;                            // how deep it has to be; how fast a wheel must turn to throw anything (m/s), and when it throws the most
const float SEEN = 17, RING_STEP = .85f, RING_LIVES = 1.7f;                   // metres from her: farther away nobody sees it; between two rings of one wheel; seconds
const size_t RINGS = 24, DROPS = 320; const int SPLATTER = 3;                                         // RINGS: as many as uRip in FS_REAL
const float FALLS = 8.5f, DROP_LIVES = .62f, SPRAY_LIVES = .34f, SWISH_EVERY = .55f, SWISH = .55f;
const V4 WATER{.60f, .65f, .70f, .85f}, SPRAY{.52f, .56f, .60f, .55f};
// the noise of shaders.h (h21, vn, fbm), number for number
float fr(float a) { return a - std::floor(a); }
float h21(float x, float y) { float a = fr(x * .1031f), b = fr(y * .1031f), c = fr(x * .1031f); const float d = a * (b + 33.33f) + b * (c + 33.33f) + c * (a + 33.33f); a += d; b += d; c += d; return fr((a + b) * c); }
float vn(float x, float y) { const float ix = std::floor(x), iy = std::floor(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); auto mix = [](float a, float b, float k) { return a + (b - a) * k; }; return mix(mix(h21(ix, iy), h21(ix + 1, iy), fx), mix(h21(ix, iy + 1), h21(ix + 1, iy + 1), fx), fy); }
float fbm(float x, float y) { return vn(x, y) * .5f + vn(x * 2.03f + 7, y * 2.03f + 7) * .25f + vn(x * 4.1f + 3, y * 4.1f + 3) * .125f + vn(x * 8.2f, y * 8.2f) * .0625f; }
float wet(float x, float z) { const float k = clamp((fbm(x * .42f + 17, z * .20f + 17) - .50f) / .10f, 0, 1); return k * k * (3 - 2 * k); }
}  // namespace

void Director::splash(float x, float z, float way, float v, float dt, double& swish) {   // one car, one tick
    for (int a = 0; a < 2; a++) for (int q = -1; q <= 1; q += 2) {
        const float wx = x + q * WHEEL_X, wz = z + way * AXLE[a]; if (v < WADES || std::hypot(wx - w.p.x, wz - w.p.z) > SEEN) continue; const float deep = wet(wx, wz); if (deep < WET) continue;
        const float k = std::min(1.f, v / FAST) * deep; auto R = [&] { return hash2((int)(++drip), 31); };
        if (!a && std::floor(wz / RING_STEP) != std::floor((wz - way * v * dt) / RING_STEP)) { if (ripples.size() >= RINGS) ripples.erase(ripples.begin()); ripples.push_back({{wx + .10f * q, 0, wz}, now, k}); }
        for (int n = 0; n < SPLATTER && drops.size() < DROPS; n++) { const float r = R(); drops.push_back({{wx + q * .12f, .05f, wz - way * .15f}, {q * (.7f + 2.3f * r) * k, (.6f + 2.1f * R()) * k, way * v * (.10f + .28f * R())}, DROP_LIVES * (.6f + .4f * R()), DROP_LIVES, .012f + .024f * R() * k, 0}); }
        if (drops.size() < DROPS && drip % 2) drops.push_back({{wx + q * .14f, .07f, wz - way * .2f}, {q * (.8f + 1.1f * R()) * k, (.35f + .7f * R()) * k, way * v * .22f}, SPRAY_LIVES, SPRAY_LIVES, (.08f + .10f * R()) * k, 1});
        if (now - swish > SWISH_EVERY) { swish = now; const float d = std::hypot(wx - w.p.x, wz - w.p.z); synthSfx(SFX_SPRAY, SWISH * k * (1 - d / SEEN), clamp((wx - w.p.x) * .12f, -.8f, .8f), .9f + .2f * R()); } } }

void Director::puddles(float dt) { for (Drop& d : drops) { d.life -= dt; d.p = d.p + d.v * dt; d.v.y -= (d.kind ? FALLS * .4f : FALLS) * dt; if (d.kind) { d.v = d.v * .94f; d.size += .45f * dt; } if (d.p.y < .01f && d.v.y < 0) d.life = 0; }
    drops.erase(std::remove_if(drops.begin(), drops.end(), [](const Drop& d) { return d.life <= 0; }), drops.end()); ripples.erase(std::remove_if(ripples.begin(), ripples.end(), [&](const Ripple& r) { return now - r.at > RING_LIVES || now < r.at; }), ripples.end()); }

void Director::puddlesDraw(Frame& f) {
    for (const Ripple& r : ripples) f.ripples.push_back({r.p.x, r.p.z, (float)(now - r.at), r.k * (1 - (float)(now - r.at) / RING_LIVES)});
    const V3 eye = norm(f.at - f.eye); for (const Drop& d : drops) { const V3 dir = norm(d.v + V3{0, .01f, 0}), side = norm(cross(dir, eye)); const float k = clamp(d.life / d.max * 2, 0, 1); Fx e; e.kind = FX_BLOB; e.c = d.p; e.u = side * d.size; e.v = dir * (d.size * (d.kind ? 1.3f : 1 + .22f * len(d.v))); e.col = (d.kind ? SPRAY * .17f : WATER) * k; f.fx.push_back(e); } }
}  // namespace sol
