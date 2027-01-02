// treat.cpp — somebody buys an ice cream in the street of the White City (chapter 8), and the two of them see it.
//
// The user: "on voit juste la charrette, elle ne peut pas deviner autant juste sur ça". Deborah says that this cart sells snow, in a cup, and that
// people pay for it: so that is what is SHOWN, just before she says it. Nobody speaks. The seller bends over the cart and comes up with a white
// cup; a child gives a coin, takes the cup, and eats. Command: `treat SELLER CHILD X Z` (X Z: the middle of the cart). The place is set by `set`.
// Their gestures are the clips `give` and `lick` of the sheets cityc and citye (tools/bake): HAND is where the right hand is in them.
#include <cmath>
#include <cstdlib>
#include "../stage/build.h"
#include "../stage/synth.h"
#include "director.h"
#include "modern.h"
#include "sprite_index.h"
using namespace st;
namespace sol { using town::mt;
namespace {
const V3    HAND_GIVES{-.12f, 1.07f, .40f}, HAND_EATS{-.07f, 1.34f, .25f}, HAND_RESTS{-.13f, .92f, .17f};
const float ASIDE = 1.2f, IN_THE_WAY = 2.6f, STOPS = .5f;   // metres: the middle of what would hide them, towards the viewer, how wide, and where people stop
const float BENDS = .5f, SERVED = 1.35f, TURNS = 1.55f, PAYS = 2.05f, SWAP = .30f, TAKES = 2.75f, EATS_AT = 3.5f, CART_TOP = 1.06f, TO_TURN = 7;   // seconds: she bends over the cart, has the cup, turns round; the coin goes one way, then the cup the other; the first mouthful
float easedIn(float t, float a, float d) { const float k = clamp((t - a) / d, 0, 1); return k * k * (3 - 2 * k); }
V3 mixed(V3 a, V3 b, float k) { return a + (b - a) * k; }
int cup() { static int M = -1; if (M >= 0) return M; Builder b; const Mat white = mt(0xf6f6f2), band = mt(0xd87c94), snow = mt(0xfcfdff, M_MATT, .10f), wood = mt(0xc89c64); b.tube({0, -.05f, 0}, {0, .035f, 0}, .034f, .050f, 18, white); b.tube({0, -.022f, 0}, {0, .006f, 0}, .0405f, .0475f, 18, band, false);
    b.ball({0, .050f, 0}, {.052f, .044f, .052f}, 16, snow); b.ball({.008f, .088f, .004f}, {.032f, .030f, .032f}, 14, snow); b.box({.030f, .105f, -.018f}, {.006f, .050f, .003f}, wood, 0, 0, -.4f); return M = gfxMesh(b.v, b.i); }
int coin() { static int M = -1; if (M >= 0) return M; Builder b; b.tube({0, 0, -.004f}, {0, 0, .004f}, .024f, .024f, 18, mt(0xc8ccd0, M_METAL)); return M = gfxMesh(b.v, b.i); }
V3 hand(const Actor& a, V3 h) { const float s = std::sin(a.yaw), c = std::cos(a.yaw); h = h * (SHEETS[a.sheet].scale * a.scale); return {a.x + h.x * c + h.z * s, a.lift + h.y, a.z - h.x * s + h.z * c}; }
}  // namespace

bool Director::treatCmd(const Cmd& c) {
    if (c.op != "treat") return false; treat = Treat(); if (c.a.size() < 4) return true; treat.on = true; treat.at = now; treat.seller = c.a[0]; treat.child = c.a[1]; treat.x = (float)atof(c.a[2].c_str()); treat.z = (float)atof(c.a[3].c_str()); return true; }

void Director::treatTick() {
    if (!treat.on) return; Actor *s = actor(treat.seller), *k = actor(treat.child); if (!s || !k) { treat.on = false; return; } const float t = (float)(now - treat.at), was = t - 1.f / HZ;
    auto at = [&](float q) { return was < q && t >= q; }; auto pose = [&](Actor& a, const char* clip) { a.clip = a.still = clip; a.clipAt = now; }; auto look = [&](Actor& a, float x, float z) { a.yaw += std::remainder(std::atan2(x - a.x, z - a.z) - a.yaw, 2 * PI) * std::min(1.f, TO_TURN / HZ); };
    if (t < TAKES + 2) { look(*s, t < TURNS ? treat.x : k->x, t < TURNS ? treat.z : k->z); look(*k, s->x, s->z); }
    if (at(BENDS)) { pose(*s, "give"); synthSfx(SFX_STEP, .5f, -.2f, 1.9f); } if (at(SERVED)) synthSfx(SFX_STEP, .6f, -.2f, 1.5f);
    if (at(PAYS - .45f)) pose(*k, "give"); if (at(PAYS + SWAP)) synthSfx(SFX_CLANG, .16f, -.15f, 2.6f);
    if (at(EATS_AT - .2f)) { pose(*s, "idle"); } if (at(EATS_AT)) pose(*k, "lick"); }

bool Director::treatStops(const Actor& a) const {   // whoever comes along stops before walking between the viewer and the two of them, and looks on; whoever is there already goes by
    if (!treat.on) return false; for (const Actor& k : actors) if (k.name == treat.child) { const float d = std::hypot(a.x - k.x - ASIDE, a.z - k.z - ASIDE); return k.clip != "run" && d > IN_THE_WAY && d < IN_THE_WAY + STOPS; } return false; }

void Director::treatDraw(Frame& f) const {
    if (!treat.on) return; const Actor *s = nullptr, *k = nullptr; for (const Actor& a : actors) { if (a.name == treat.seller) s = &a; if (a.name == treat.child) k = &a; } if (!s || !k) return; const float t = (float)(now - treat.at); const V4 white{1, 1, 1, 0};
    const bool walks = k->clip == "run"; const V3 hers = hand(*s, HAND_GIVES), his = hand(*k, mixed(HAND_GIVES, HAND_EATS, easedIn(t, EATS_AT, .15f))), from{treat.x + .05f, CART_TOP - .16f, treat.z - .32f};
    const V3 up{0, .05f, 0}; V3 q = t < SERVED ? mixed(from, hers + up, easedIn(t, BENDS + .25f, SERVED - BENDS - .25f)) : mixed(hers, his, easedIn(t, TAKES, SWAP)) + up; if (walks) q = hand(*k, HAND_RESTS) + up;
    if (t > BENDS + .25f) f.draws.push_back({cup(), translate(q) * rotY(k->yaw), white});
    if (t > PAYS - .35f && t < PAYS + SWAP + .25f) f.draws.push_back({coin(), translate(mixed(his, hand(*s, {.14f, 1.02f, .30f}), easedIn(t, PAYS, SWAP)) + V3{0, .03f, 0}) * rotY(.6f + t * 2), white}); }
}  // namespace sol
