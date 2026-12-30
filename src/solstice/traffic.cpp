// traffic.cpp — the street of the White City (chapter 8): cars that drive, a lamp that turns red for whoever wants to cross, and the
// doors of the clinic, which open for whoever comes near. What their wheels do to the puddles is in puddles.cpp. Nobody is ever run over: they stop.
#include <algorithm>
#include <cmath>
#include "director.h"
#include "modern.h"
namespace sol {
using namespace st;
using namespace town;
namespace {
const float LANE_X[2] = {-.40f, 3.35f}, WAY[2] = {-1, 1};                      // one lane goes away from her, the other one comes
const float ROAD_X0 = -1.75f, ROAD_X1 = 4.90f;                                     // between the kerbs
const float FROM[2] = {-34, -92}, TO[2] = {92, 34};                            // along their way (-z, then +z): where they come in, where they go out
const float KERB = 1.25f;                                                      // one waits this far from the cars: the chair goes first
const float SPEED = 9.5f, BRAKE = 4.6f, HARDEST = 9, PULL = 2.4f;              // m/s; how hard they brake, at most; how fast they start
const float STOP = 4.6f, BEHIND = 6.2f, BEFORE_HER = 3.6f;                     // from the middle of the car: to the middle of the crossing, to the next car, to her
const float WANTS_X = 3.6f, WANTS_Z = 3.4f, RED_AT_LEAST = 5, AMBER = 1.1f;    // how near the crossing one waits; seconds
const float HUSHED = .35f, CAR_Y = 0;                                          // what is left of the noise of the street when they all stand still
const uint32_t PAINT[6] = {0xa8241e, 0xd8dade, 0x1e3a66, 0x26282b, 0x8a9298, 0xe8e4d8};
const float LEAF = .66f, SLIDES = 1.24f; const float DOOR_SPEED = 1.5f, DOOR_Z = -9, DOOR_SEES = 4.6f, DOOR_WIDE = 3.2f;        // the doors of the clinic: half a door, how far it slides; how fast, where they are, from how near they see somebody
int glow(uint32_t c) { Builder b; b.ball({0, 0, 0}, {.095f, .095f, .035f}, 12, mt(c, M_MATT, 1.6f)); return gfxMesh(b.v, b.i); }
int walker(uint32_t c) { Builder b; const Mat m = mt(c, M_MATT, 1.5f); b.ball({0, .072f, 0}, {.018f, .018f, .010f}, 8, m); b.box({0, .015f, 0}, {.020f, .036f, .006f}, m); for (int q = -1; q <= 1; q += 2) { b.box({q * .016f, -.052f, 0}, {.007f, .040f, .006f}, m, 0, 0, q * .22f); b.box({q * .031f, .014f, 0}, {.006f, .032f, .006f}, m, 0, 0, q * .30f); } return gfxMesh(b.v, b.i); }
}  // namespace

bool Director::across(float x) const { return !cars.empty() && (x < ROAD_MID) != (w.p.x < ROAD_MID); }

void Director::traffic() {
    { const float to = std::fabs(w.p.x) < DOOR_WIDE && w.p.z - DOOR_Z < DOOR_SEES ? 1.f : 0.f; if (setId == SET_TILL && place.empty() && to > 0 && doorsK == 0) synthSfx(SFX_BELL, .35f, 0, 1.7f); doorsK += clamp(to - doorsK, -DOOR_SPEED / HZ, DOOR_SPEED / HZ); }   // the doors of the clinic open for anybody who comes near, always: nobody is locked in (the user insists)
    if (setId != SET_CITY || !place.empty() || set.cars < 0) return;
    const float dt = 1.f / HZ; if (cars.empty()) for (int k = 0; k < CARS; k++) { const int l = k & 1; cars.push_back({FROM[l] + (TO[l] - FROM[l]) * (k / 2 + .18f + .5f * hash2(k, 7)) / (CARS / 2), SPEED, (uint8_t)l, (uint8_t)((k * 5 + k / 3) % 6)}); }
    // whoever stands at the crossing is let through; it stays red for as long as there is somebody on the road
    const float x = w.p.x, z = w.p.z; const bool on = x > ROAD_X0 && x < ROAD_X1, wants = std::fabs(z - CROSS_Z) < WANTS_Z && x > ROAD_X0 - WANTS_X && x < ROAD_X1 + WANTS_X; if (on || wants) { if (!red) { red = true; redAt = now; } } else if (red && now - redAt > RED_AT_LEAST) red = false;
    bool free = red; float sum = 0; for (Car& c : cars) {
        const float line = WAY[c.lane] * CROSS_Z - STOP; float d = 1e3f; for (const Car& o : cars) if (&o != &c && o.lane == c.lane && o.at > c.at) d = std::min(d, o.at - c.at - BEHIND);
        if (red && c.at < line + .3f && line - c.at > c.v * c.v / (2 * HARDEST) - .4f) d = std::min(d, line - c.at); if (on && std::fabs(x - LANE_X[c.lane]) < 2.0f) { const float h = WAY[c.lane] * z - c.at; if (h > 0) d = std::min(d, h - BEFORE_HER); }
        const float most = std::min(SPEED, std::sqrt(2 * BRAKE * std::max(0.f, d))); c.v += clamp(most - c.v, -HARDEST * dt, PULL * dt); if (d < .02f) c.v = std::min(c.v, .05f); c.at += c.v * dt; sum += c.v; splash(LANE_X[c.lane], WAY[c.lane] * c.at, WAY[c.lane], c.v, dt, swish);
        if (c.at > TO[c.lane]) { bool room = true; for (const Car& o : cars) if (&o != &c && o.lane == c.lane && o.at < FROM[c.lane] + BEHIND * 1.4f) room = false; if (room) c.at = FROM[c.lane]; else { c.at = TO[c.lane] + .01f; c.v = SPEED; } }
        const float left = WAY[c.lane] * CROSS_Z - c.at; if (left > -5.5f && left < 17 && c.v > .4f) free = false; }
    puddles(dt); hush += (HUSHED + (1 - HUSHED) * sum / (SPEED * cars.size()) - hush) * .02f;
    for (size_t k = 0; k < cars.size(); k++) for (int q = -1; q <= 1; q++) set.solids[set.cars + k * 3 + q + 1] = {LANE_X[cars[k].lane], WAY[cars[k].lane] * cars[k].at + q * 1.35f, .95f};
    walkNow = free || on; w.b.x0 = walkNow || x < ROAD_MID ? set.x0 : std::min(ROAD_X1 + KERB, std::max(ROAD_X1, x)); w.b.x1 = walkNow || x > ROAD_MID ? set.x1 : std::max(ROAD_X0 - KERB, std::min(ROAD_X0, x)); }   // one does not walk among cars that drive

void Director::trafficDraw(Frame& f) {
    if (setId == SET_TILL && place.empty()) { static int leaf = -1; if (leaf < 0) { Builder b; const Mat st = mt(0xa4acb0, M_METAL); b.box({0, 1.58f, 0}, {LEAF - .05f, 1.5f, .008f}, mt(0x0, M_GLASS)); for (int q = -1; q <= 1; q += 2) { b.box({q * (LEAF - .035f), 1.58f, 0}, {.035f, 1.58f, .03f}, st); b.box({0, 1.58f + q * 1.54f, 0}, {LEAF, .04f, .03f}, st); } b.box({0, 1.05f, .02f}, {LEAF - .06f, .025f, .02f}, st); leaf = gfxMesh(b.v, b.i); }
        const float k = doorsK * doorsK * (3 - 2 * doorsK); for (int q = -1; q <= 1; q += 2) f.draws.push_back({leaf, translate({q * (LEAF + SLIDES * k), 0, -9.0f - .12f * k}), {1, 1, 1, 0}}); }
    if (setId != SET_CITY || !place.empty() || cars.empty()) return;
    static int body[6] = {-1}, lamp[3] = {-1}, man[2] = {-1}; if (body[0] < 0) { for (int k = 0; k < 6; k++) { Builder b; car(b, {0, CAR_Y, 0}, false, PAINT[k]); body[k] = gfxMesh(b.v, b.i); } lamp[0] = glow(0xff3020); lamp[1] = glow(0xffa020); lamp[2] = glow(0x30e070); man[0] = walker(0xff4030); man[1] = walker(0x40ff80); }
    for (const Car& c : cars) if (c.at <= TO[c.lane]) f.draws.push_back({body[c.col], translate({LANE_X[c.lane], 0, WAY[c.lane] * c.at}) * rotY(WAY[c.lane] < 0 ? PI : 0), {1, 1, 1, 0}});
    puddlesDraw(f); const int lit = !red ? 2 : now - redAt < AMBER ? 1 : 0; const V3 COL[3] = {{.9f, .10f, .05f}, {.9f, .45f, .05f}, {.08f, .8f, .25f}}; for (int q = 0; q < 2; q++) { const float a = q ? -1.f : 1.f; const V3 c = LAMP[q] + V3{0, 3.64f - lit * .28f, .125f * a}; f.draws.push_back({lamp[lit], translate(c), {1, 1, 1, 0}}); f.lights.push_back({c + V3{0, 0, .4f * a}, COL[lit], 2.2f, 0, false});
        for (int s = -1; s <= 1; s += 2) f.draws.push_back({man[walkNow], translate(LAMP[q] + V3{0, walkNow ? 2.16f : 2.40f, .108f * s}), {1, 1, 1, 0}}); f.draws.push_back({man[walkNow], translate(LAMP[q] + V3{q ? -.14f : .14f, walkNow ? 2.16f : 2.40f, 0}) * rotY(PI / 2), {1, 1, 1, 0}}); } }
}  // namespace sol
