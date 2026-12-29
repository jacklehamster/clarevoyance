// supper.cpp — the three evenings (chapter 10, story.txt). Clare is nine; her father comes home in GOLD, and so he comes home.
//
// Everywhere else one runs away from the gold. At nine it is a game, and she runs INTO it: the snow slides off the roof,
// the house shakes, things fall from the high shelves, a gold ring says where, and whoever stands in it catches them.
// She is never wrong. Then the ring at the door is her father's, and nobody comes: the only time in the game when gold is
// wrong (the King knew that she would see it). On the third evening things fall and nothing is gold any more.
// The user: it must be good to PLAY, never a filler for the sake of the story. So: no errands, and no danger either.
//
// Commands (story.txt):
//   fall THING X Z AT LEAD   it lands there, LEAD seconds after its ring has shown, which shows AT seconds after `catch`
//   fallblind THING X Z AT   the same, and nothing says so
//   catch                    all that begins now; the story waits until everything has landed. A bowl that was missed falls again
//   catch door X Z           a ring that shuts only while she stands in it
// Variables: sup_got (what is on the table, a bit for each THING), sup_flame (the candle at the window), sup_warm (the bowls steam)
// Themes: eve1, eve2, eve3 (the evenings), eve4 (the morning), eve5 (the step before the door).
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "director.h"
#include "regions.h"
#include "sprite_index.h"
#include "waits.h"
#include "../stage/synth.h"
using namespace st;
namespace sol {
namespace {
enum { T_HIS, T_HERS, T_LOAF, T_JUG, T_CANDLE, T_APPLE, T_SPOON, T_SPOON2, T_PEAR, THINGS_N };
struct Dish { const char* name; int mesh; V3 rest; float turn, big; V4 tint; };         // where it goes once she has it: the same in the four rooms
const V4 ASIS{1, 1, 1, 0};
const Dish DISHES[THINGS_N] = {{"his", TM_BOWL, {.42f, .84f, .30f}, 0, 1, ASIS}, {"hers", TM_BOWL, {-.74f, .84f, .14f}, 0, 1, ASIS}, {"loaf", TM_LOAF, {-.02f, .85f, .44f}, .5f, 1, ASIS}, {"jug", TM_JUG, {.72f, .84f, -.06f}, -.6f, 1, ASIS},
    {"candle", TM_TAPER, {-2.02f, 1.14f, -2.68f}, 0, 1, ASIS}, {"apple", TM_APPLE, {-.24f, .85f, .74f}, 0, 1, ASIS}, {"spoon", TM_SPOON, {.76f, .84f, .42f}, 1.4f, 1, ASIS}, {"spoon2", TM_SPOON, {-.72f, .84f, .48f}, 1.7f, 1, ASIS}, {"pear", TM_APPLE, {-.02f, .85f, .82f}, 2, .92f, {1.15f, 1.9f, .55f, 0}}};
const float CHILD = .80f, WEAK = .30f, WEAK_GAIT = .5f;                               // of a grown woman's step; the third evening
const float REACH = .78f, RING = .62f, WIDE = 1.5f, HIGH = 3.3f, DROPS = .46f, HANDS_Y = .92f, FLIES = .50f, SHARDS = 1.1f, AGAIN = 1.8f;   // how near she must be; the ring, how wide it begins; from how high, in how long; her hands; to the table in; how long the pieces lie
const float DOOR_T = 2.3f, DOOR_IN = .85f;                                             // the ring of the door shuts in so many seconds
const float DT = 1.f / HZ; const int SCALE[] = {0, 2, 4, 7, 9, 12, 14, 16, 19, 21};                                // one step higher for each thing caught in a row
const float STEAM_UP = .55f, WICK = .275f; const int STEAMS = 4;
const V3 CANDLE_LIGHT{2.6f, 1.35f, .45f}; const V4 CANDLE_FIRE{2.6f, 1.25f, .35f, 0}, GOLD{1.30f, .60f, .09f, 0}, GHOST{1.9f, .85f, .12f, .55f};
enum { F_WAITS, F_SHOWN, F_FLIES, F_BROKEN, F_DONE };
int dishOf(const std::string& n) { for (int i = 0; i < THINGS_N; i++) if (n == DISHES[i].name) return i; fprintf(stderr, "story: nothing called %s falls\n", n.c_str()); return T_LOAF; }
}  // namespace

bool Director::atNine() const { return !place.empty() && theme.compare(0, 3, "eve") == 0; }
void Director::supperTick() { if (atNine() && mode == M_PLAY && dress != SH_KID) { gfxNeedSheet(SH_KID, "kid"); dress = SH_KID; } }
void Director::supperPace(Input& in) const { if (!atNine()) return; const float k = theme == "eve3" ? WEAK : CHILD; in.mx *= k; in.mz *= k; }
float Director::supperGait() const { return !atNine() ? 1 : theme == "eve3" ? WEAK_GAIT : 1; }

bool Director::supperCmd(const Cmd& c) {
    auto at = [&](size_t i) { return i < c.a.size() ? (float)atof(c.a[i].c_str()) : 0.f; };
    if (c.op == "fall" || c.op == "fallblind") { Falling f; f.what = dishOf(c.a[0]); f.x = at(1); f.z = at(2); f.at = at(3); f.blind = c.op != "fall"; f.lead = f.blind ? DROPS : std::max(DROPS, at(4)); falls.push_back(f); return true; }
    if (c.op == "catch") { fallT = 0; streak = caught = broken = 0; doorK = 0; atDoor = !c.a.empty(); if (atDoor) { falls.clear(); Falling f; f.x = at(1); f.z = at(2); falls.push_back(f); } return true; }
    return false; }

bool Director::catchTick() {   // true: everything has landed
    if (atDoor) {   // it shuts as the others did, for as long as she stands in it. Nothing falls into her hands
        const Falling& f = falls[0]; const bool in = std::hypot(w.p.x - f.x, w.p.z - f.z) < DOOR_IN; doorK = clamp(doorK + (in ? DT : -DT * .8f) / DOOR_T, 0, 1); if (in && stance.empty()) { stance = "give"; stanceAt = now; } else if (!in) stance.clear();
        if (doorK < 1) return false; stance.clear(); falls.clear(); atDoor = false; synthSfx(SFX_DOUSE, .7f, .2f, .8f); return true; }
    fallT += DT; bool all = true; if (!stance.empty() && now - stanceAt > .3f) stance.clear();
    for (size_t i = 0; i < falls.size(); i++) { Falling& f = falls[i]; const float pan = clamp(f.x / 5, -.6f, .6f);
        if (f.st == F_WAITS && fallT >= f.at) { f.st = F_SHOWN; f.t = 0; if (!f.blind) synthSfx(SFX_SEW, .35f, pan, 1.6f); }
        else if (f.st == F_SHOWN) { const bool was = f.t < f.lead - DROPS; f.t += DT; if (was && f.t >= f.lead - DROPS) { synthSfx(SFX_SLAM, f.blind ? .5f : .28f, pan, .45f); shake = std::max(shake, f.blind ? .45f : .22f); burst({f.x, HIGH - .3f, f.z}, 8, {.8f, .85f, 1.f, .4f}, .8f, 1, .4f); }   /* the snow slides off the roof */
            if (f.t >= f.lead) { f.t = 0; const float near = std::hypot(w.p.x - f.x, w.p.z - f.z);
                if (near < REACH && !f.blind) { f.st = F_FLIES; caught++; stance = "give"; stanceAt = now; const float up = std::pow(2.f, SCALE[std::min(streak, 9)] / 12.f); streak++; synthSfx(SFX_HARP, 3.2f, pan, 2 * up); synthSfx(SFX_BELL, .16f, pan, 4 * up); burst({f.x, HANDS_Y, f.z}, 14, {2.2f, 1.35f, .45f, 0}, 1.8f, 0, 1.2f); }
                else { f.st = F_BROKEN; streak = 0; broken++; synthSfx(f.what == T_LOAF || f.what == T_APPLE || f.what == T_PEAR ? SFX_LAND : SFX_SHATTER, .6f, pan, 1.1f); burst({f.x, .1f, f.z}, 16, f.what <= T_HERS ? V4{.35f, .6f, 1.2f, .7f} : V4{.9f, .8f, .65f, .7f}, 2.1f, 1, 1.6f); } } }
        else if (f.st == F_FLIES) { f.t += DT; if (f.t >= FLIES) { f.st = F_DONE; vars["sup_got"] |= 1 << f.what; if (f.what == T_CANDLE) { vars["sup_flame"] = 1; synthSfx(SFX_FLAME, .5f, -.4f, 1.6f); } else synthSfx(SFX_UI, .5f, pan, .8f); } }
        else if (f.st == F_BROKEN) { f.t += DT; if (f.t >= SHARDS) { f.st = F_DONE; if (f.what <= T_HERS && !f.blind) { Falling g = f; g.st = F_WAITS; g.t = 0; g.at = fallT + .2f; g.lead = AGAIN + .8f; falls.push_back(g); all = false; break; } } }
        all &= f.st == F_DONE; }
    if (all) { if (bot) printf("CAUGHT %d of %d in %s\n", caught, caught + broken, place.c_str()); stance.clear(); falls.clear(); hintT = 0; hintEn.clear(); hintFr.clear(); }
    return all; }

void Director::catchBot(Input& in) {   // towards the ring that shuts first, among those she can still reach
    in = Input(); if (falls.empty()) return; const Falling* best = nullptr; float left = 99; if (atDoor) best = &falls[0]; else for (const Falling& f : falls) if (f.st == F_SHOWN && !f.blind) { const float r = f.lead - f.t; if (r < left && std::hypot(f.x - w.p.x, f.z - w.p.z) / 4.4f < r + .1f) { left = r; best = &f; } }
    bool leap = false; if (best && std::hypot(best->x - w.p.x, best->z - w.p.z) > .3f) route(best->x, best->z, .25f, in, leap); in.dash = in.strike = in.bomb = false; }

const float AT_NINE = .76f, HIS_SIZE = .92f;   // the children are small beside the doors, the tables and the grown-ups (the user: "elle a l'air un peu trop grande")
void Director::supperSizes(Frame& f) const { for (Sprite& s : f.sprites) if (s.sheet == SH_KID) s.scale *= AT_NINE; else if (s.sheet == SH_LAD) s.scale *= HIS_SIZE; }
void Director::supperDraw(Frame& f) {
    if (!atNine() || theme == "eve5") return; const float t = (float)now; const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}, up{0, 1, 0};
    auto quad = [&](V3 c, float rx, float ry, int kind, V4 col, V4 par = {}) { Fx e; e.c = c; e.u = right * rx; e.v = up * ry; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); }; auto flat = [&](float x, float z, float r, int kind, V4 col, V4 par = {}, float y = .035f) { Fx e; e.c = {x, y, z}; e.u = {r, 0, 0}; e.v = {0, 0, r}; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); };
    auto dish = [&](int i, V3 p, float turn, V4 tint) { const Dish& d = DISHES[i]; f.draws.push_back({thingMesh(d.mesh), translate(p) * rotY(turn) * scale({d.big, d.big, d.big}), {tint.x * d.tint.x, tint.y * d.tint.y, tint.z * d.tint.z, tint.w}}); };
    const int got = var("sup_got"); for (int i = 0; i < THINGS_N; i++) if (got >> i & 1) { const Dish& d = DISHES[i]; dish(i, d.rest, d.turn, ASIS);
        if (i <= T_HERS && var("sup_warm")) for (int j = 0; j < STEAMS; j++) { const float u = std::fmod(t * .30f + j / (float)STEAMS + d.rest.x, 1.f); quad(d.rest + V3{.05f * std::sin(t * .9f + j * 2.1f + u * 3), .16f + STEAM_UP * u, 0}, .06f + .09f * u, .10f + .10f * u, FX_GLOW, V4{.30f, .27f, .25f, 0} * (.55f * std::sin(PI * u))); } }
    auto ring = [&](float x, float z, float k) { const float in = clamp(k * 6, 0, 1), pulse = .85f + .15f * std::sin(t * 9); flat(x, z, RING, FX_RING, GOLD * (in * pulse), {.10f, 0, 0, 0}); flat(x, z, RING + (WIDE - RING) * (1 - k), FX_RING, GOLD * (in * .8f), {.05f, 0, 0, 0}); flat(x, z, RING, FX_GLOW, GOLD * (.22f * in)); };
    if (atDoor && !falls.empty()) ring(falls[0].x, falls[0].z, std::max(.17f, doorK));
    for (const Falling& q : falls) { if (atDoor) break;
        if (q.st == F_SHOWN) { if (!q.blind) { ring(q.x, q.z, q.t / q.lead); const float y = HANDS_Y - .1f + .03f * std::sin(t * 3 + q.x); f.lights.push_back({{q.x, .7f, q.z}, V3{1.7f, 1.0f, .35f}, 2.2f, 0, false}); if (q.t < q.lead - DROPS * .5f) dish(q.what, {q.x, y, q.z}, t * .8f, GHOST); }
            const float left = q.lead - q.t; if (left < DROPS) { const float u = 1 - left / DROPS; dish(q.what, {q.x, HIGH + (HANDS_Y - HIGH) * u * u, q.z}, 7 * u, ASIS); flat(q.x, q.z, .34f * u, FX_BLOB, {.002f, .003f, .012f, .6f * u}, {}, .02f); } }
        else if (q.st == F_FLIES) { const float u = clamp(q.t / FLIES, 0, 1); const V3 a{q.x, HANDS_Y, q.z}, b = DISHES[q.what].rest; dish(q.what, a + (b - a) * u + up * (.7f * 4 * u * (1 - u)), DISHES[q.what].turn + 6 * (1 - u), ASIS); }
        else if (q.st == F_BROKEN) for (int j = 0; j < 5; j++) { const float a = j * 1.26f + q.x, u = clamp(q.t * 4, 0, 1), k = clamp((SHARDS - q.t) * 3, 0, 1); f.draws.push_back({thingMesh(DISHES[q.what].mesh), translate({q.x + std::sin(a) * .32f * u, .02f, q.z + std::cos(a) * .32f * u}) * rotZ(1.2f + j) * rotY(a) * scale({.30f * k, .30f * k, .30f * k}), DISHES[q.what].tint}); } }
    if (var("sup_flame")) { const V3 w_ = DISHES[T_CANDLE].rest + up * WICK; const float q = .92f + .08f * std::sin(t * 11) * std::sin(t * 7.3f); quad(w_ + up * .075f, .045f, .085f * q, FX_FLAME, CANDLE_FIRE, {3.7f, 0, 1.3f, 0}); quad(w_ + up * .06f, .42f, .42f, FX_GLOW, V4{.75f, .36f, .11f, 0} * q); f.lights.push_back({w_ + V3{0, .25f, .55f}, CANDLE_LIGHT * q, 5.2f, .10f, false}); } }
}  // namespace sol
