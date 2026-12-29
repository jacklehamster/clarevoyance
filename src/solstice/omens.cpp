// omens.cpp — what Clare sees that is not a blow (the user's idea), and the fire that follows it.
//
// The rule is the one of the fights: BLUE can still change, GOLD is certain.
//   omen birds                birds of gold fall on the square, in silence: nobody else sees them
//   omen fall                 the same birds, for good, on fire, at the very same places      omen wrecks   they lie there already
//   omen house X Z YAW SIZE   a house burns, and it is only what will be: blue, then little by little gold, while a `doom` runs
//   omen burns                now it burns for good          omen ruin   it has burnt down
//   omen shade                the shadow of something enormous goes over the ground       omen off
//   doom SECONDS | off        so much time, and nothing on the screen says it but the colour of what she sees. When it is up, the story goes on
//                             from the `near` where she is waited for, with `late` = 1 (0 if she got there)
//   firewheel X Z YAW [1] | lit | goes X Z SECS | off   the wheel of the solstice, standing; 1: she only sees it coming; it catches fire; it rolls there
//   blaze X Z SIZE [1]        a flame, only to be seen (beyond the walls); 1: she only sees it coming          smoke K   how thick the smoke of a room is; 0: none
// SOL_LATE=n (tests): the bot lets the first n dooms go by.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "director.h"
#include "regions.h"
#include "waits.h"
using namespace st;
namespace sol {
namespace {
const float DT = 1.f / HZ, FALLS = 1.55f, HIGH = 13, APART = .21f, VISION_LIES = 1.6f, BIRD_BURNS = 26, SHADE_T = 2.6f;   // how long a bird falls, from how high, the time between two of them; how long the vision of it stays; how long it burns
struct Fall { float x, z; }; const Fall BIRDS[] = {{-2.5f, -1.3f}, {2.4f, -9.4f}, {3.7f, -3.4f}, {-4.2f, -6.0f}, {.9f, .9f}, {-1.6f, -9.0f}, {4.6f, -6.6f}, {-3.0f, -10.0f}, {1.7f, -2.6f}, {-.6f, 4.6f}};   // the same in the vision and in the world: that is the whole point
const int FLOCK = sizeof BIRDS / sizeof BIRDS[0];
const V4 SEEN{.30f, .62f, 1.35f, 1}, SURE{1.9f, 1.05f, .30f, 1}, FIRE{2.6f, .92f, .20f, 1};
float num(const Cmd& c, size_t i, float d = 0) { return i < c.a.size() ? (float)atof(c.a[i].c_str()) : d; }
float sm(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
}  // namespace

V4 Director::omenCol() const { const float u = sm(omen.ripe); return {lerp(SEEN.x, SURE.x, u), lerp(SEEN.y, SURE.y, u), lerp(SEEN.z, SURE.z, u), 1}; }

bool Director::omenCmd(const Cmd& c) {
    const std::string& o = c.op; const std::string a = c.a.empty() ? "" : c.a[0];
    if (o == "doom") { doomT = saveDoom = 0; doomFor = a == "off" ? 0 : num(c, 0); if (doomFor > 0) { vars["late"] = 0; omen.ripe = 0; } return true; }
    if (o == "smoke") { smokeTo = num(c, 0); return true; }
    if (o == "blaze") { if (a == "off") blazes.clear(); else blazes.push_back({num(c, 0), num(c, 1), num(c, 2, 1), num(c, 3) > 0}); return true; }
    if (o == "firewheel") { if (a == "off") wheel.on = false; else if (a == "lit") { wheel.lit = true; synthSfx(SFX_FLAME, 1.2f); } else if (a == "goes") { wheel.x1 = num(c, 1); wheel.z1 = num(c, 2); wheel.secs = num(c, 3, 2); wheel.at = now; } else { wheel = Wheel(); wheel.on = true; wheel.x = num(c, 0); wheel.z = num(c, 1); wheel.yaw = num(c, 2) * PI / 180; wheel.seen = wheel.lit = num(c, 3) > 0; wheel.k = wheel.seen; } return true; }
    if (o != "omen") return false;
    if (a == "off") omen = Omen(); else if (a == "birds" || a == "fall") { omen.birds = true; omen.real = a == "fall"; omen.down = false; omen.birdsAt = now; omen.heard = 0; } else if (a == "wrecks") { omen.birds = omen.real = omen.down = true; omen.birdsAt = now - 6; omen.heard = FLOCK; }
    else if (a == "house") { omen.house = true; omen.burns = omen.ruin = false; omen.k = 0; omen.x = num(c, 1); omen.z = num(c, 2); omen.yaw = num(c, 3) * PI / 180; omen.s = num(c, 4, 1); }
    else if (a == "burns") { omen.burns = true; omen.k = 0; synthSfx(SFX_FLAME, 1.2f); } else if (a == "ruin") { omen.burns = omen.ruin = true; omen.k = 1; }
    else if (a == "shade") { omen.shadeAt = now; synthSfx(SFX_FLAP, 1.2f, 0, .6f); synthSfx(SFX_ROAR, .5f, 0, .8f); } else fprintf(stderr, "story: no omen '%s'\n", a.c_str());
    return true; }

void Director::omenTick() {
    smokeK += (smokeTo - smokeK) * .02f; if (omen.house) omen.k = std::min(1.f, omen.k + DT / 1.8f);
    if (doomFor > 0 && mode == M_PLAY && (waitFor == W_NEAR || waitFor == W_EXPLORE) && travelT <= 0) { doomT += DT; omen.ripe = std::min(1.f, doomT / doomFor); if (doomT >= doomFor) { doomFor = 0; doomT = 1; vars["late"] = 1; botLate++; if (bot) printf("DOOM late\n"); waitFor = W_NONE; exitAt = {}; hintT = 0; hintEn.clear(); hintFr.clear(); rules.clear(); gates.clear(); } }
    if (omen.birds && omen.real) for (; omen.heard < FLOCK && now - omen.birdsAt > omen.heard * APART + FALLS; omen.heard++) { const Fall& b = BIRDS[omen.heard]; const float pan = clamp((b.x - w.p.x) / 8, -1, 1); synthSfx(SFX_HIT, .45f, pan, .7f); synthSfx(SFX_FLAME, .35f, pan, 1.4f); burst({b.x, .2f, b.z}, 16, {2.6f, 1.0f, .25f, 0}, 2.4f, 0, 2.2f); burst({b.x, .3f, b.z}, 5, {.30f, .34f, .46f, .8f}, 1.2f, 1, 2.0f); }
    const bool near = (omen.burns && omen.house) || !blazes.empty() || smokeK > .05f; if (near && mode == M_PLAY && (int)(now * HZ) % 23 == 0) { const float n = hash2((int)(now * 60), 5); synthSfx(SFX_FLAME, .10f + .16f * n, n * 2 - 1, .8f + n); if (n > .55f) synthSfx(SFX_JOINT, .8f, n - .5f, .8f); } }   // it crackles

void Director::omenDraw(Frame& f) {
    const float t = (float)now; const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}, up{0, 1, 0}; auto quad = [&](V3 c, V3 u, V3 v, int kind, V4 col, V4 par = {}) { Fx e; e.c = c; e.u = u; e.v = v; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); }; auto flat = [&](V3 c, float r, int kind, V4 col, V4 par = {}) { quad(c, {r, 0, 0}, {0, 0, r}, kind, col, par); };
    auto flame = [&](V3 foot, float s, V4 col, float seed, bool only) { quad(foot + up * (s * .95f), right * (s * .62f), up * s, FX_FLAME, col, {seed, only ? 1.f : 0.f, 1.5f, 0}); if (!only) quad(foot + up * (s * .8f), right * (s * 1.3f), up * (s * 1.3f), FX_GLOW, V4{col.x * .5f, col.y * .36f, col.z * .3f, 0} * .34f); };
    if (omen.birds) for (int j = 0; j < FLOCK; j++) { const Fall& b = BIRDS[j]; const float s = (float)(now - omen.birdsAt) - j * APART; if (s < 0) continue; const float u = std::min(1.f, s / FALLS), left = 1 - u; const V3 p{b.x + 3.4f * left, HIGH * (1 - u * u) + .10f, b.z - 2.2f * left}; const bool lies = u >= 1; const float a = lies ? 1.571f : t * 7 + j * 2; if (!omen.real && s > FALLS + VISION_LIES) continue;
        const V4 tint = omen.real ? V4{.75f, .62f, .55f, 0} : SURE * 1.f; const M4 m = translate(p) * rotY(j * 1.9f + (lies ? 0 : t * 3)) * rotX(lies ? .15f : 1.1f) * rotZ(lies ? 2.6f : a) * scale({1.5f, 1.5f, 1.5f}); const float fl = lies ? .25f : .9f * std::sin(t * 31 + j * 2);   // it no longer flies: it struggles
        f.draws.push_back({thingMesh(TM_BIRD), m, tint}); f.draws.push_back({thingMesh(TM_BIRDWING), m * rotZ(fl), tint}); f.draws.push_back({thingMesh(TM_BIRDWING), m * scale({-1, 1, 1}) * rotZ(fl), tint});
        if (!omen.real) { const float k = lies ? clamp(1 - (s - FALLS) / VISION_LIES, 0, 1) : 1; if (!lies) quad(p + V3{1.1f * left + .3f, 1.3f, -.7f * left}, right * .10f + up * .02f, norm(V3{.55f, 1, -.35f}) * 1.5f, FX_THREAD, V4{1.7f, .85f, .25f, 0} * .8f); flame(p + V3{0, -.05f, 0}, .5f * k + .02f, SURE, j * 3.1f, true); flat({b.x, .045f, b.z}, .55f, FX_RING, V4{1.8f, .85f, .25f, 0} * (lies ? k : u * .7f), {.10f, 9, 2, 0}); continue; }
        const float k = lies ? clamp(1 - (s - FALLS) / BIRD_BURNS, 0, 1) : 1; if (!lies) for (int q = 0; q < 4; q++) flame(p + V3{.32f * q, .55f * q - .1f, -.2f * q}, .62f - .11f * q, FIRE, j * 3.1f + q, false); else if (k > 0) { flame(p + V3{.05f, -.1f, 0}, .30f + .28f * k, FIRE * (.35f + .65f * k), j * 3.1f, false); quad(p + V3{.2f, 1.1f, 0}, right * .5f, up * .9f, FX_SMOKE, {.03f, .03f, .045f, .5f * k}, {j * 2.f, t * .3f, 0, 0}); }
        flat({b.x, .03f, b.z}, .62f, FX_BLOB, {.004f, .003f, .003f, lies ? .8f : .5f * u}); if (k > 0) f.lights.push_back({p + V3{0, .4f, .2f}, V3{3.0f, 1.15f, .35f} * k, lies ? 3.0f : 4.5f, .10f, false}); }
    if (omen.house) { const bool only = !omen.burns; const float k = sm(omen.k), c = std::cos(omen.yaw), s = std::sin(omen.yaw), S = omen.s, W = 2.2f * S, H = 2.3f * S + .35f, D = 1.8f * S; const V4 col = only ? omenCol() : FIRE; auto at = [&](float x, float y, float z) { return V3{omen.x + c * x + s * z, y, omen.z - s * x + c * z}; };
        const float top = omen.ruin ? .55f : 1; for (int q = -1; q <= 1; q += 2) for (int j = 0; j < 5; j++) { const float z = -D + j * D * .5f, u = .30f + .40f * hash2(j, q + 3); flame(at(q * W * u, H + W * .95f * (1 - u) * top - .15f, z), (.75f + .55f * hash2(j, q + 9)) * k * (omen.ruin ? .55f : 1), col, j * 2.7f + q, only); }
        for (int j = 0; j < 3; j++) flame(at(-W * .62f + j * W * .62f, 1.55f, D * 1.02f), (.42f + .16f * (j & 1)) * k, col, j * 5.3f + 1, only);   // out of the windows
        if (only) { quad(at(0, 1.7f, D + .4f), right * 2.7f, up * 2.4f, FX_GLOW, V4{col.x, col.y, col.z, 0} * (.16f * k)); f.lights.push_back({at(0, 1.4f, D + 1.2f), V3{col.x, col.y, col.z} * (1.1f * k), 5.5f, 0, false}); }
        else { for (int j = 0; j < 5; j++) { const float u = std::fmod(t * .16f + j * .2f, 1.f); quad(at(-.4f + .5f * std::sin(j * 2.f), H + 1.8f + 5.5f * u, 0) + V3{1.6f * u, 0, 0}, right * (1.0f + 2.0f * u), up * (1.0f + 1.7f * u), FX_SMOKE, V4{.030f, .024f, .030f, .75f} * (k * std::sin(PI * u)), {j * 3.f, 0, 0, 0}); } f.lights.push_back({at(0, H + .4f, D + .8f), V3{5.2f, 2.0f, .55f} * k, 10.5f, .10f, false}); f.lights.push_back({at(0, 1.4f, D + 1.0f), V3{3.4f, 1.3f, .4f} * k, 5.5f, .14f, false}); if ((int)(t * HZ) % 5 == 0 && mode == M_PLAY) { const float r = hash2((int)(t * 60), 3); burst(at(W * (r - .5f), H + .8f, 0), 1, {2.6f, 1.0f, .25f, 0}, .7f, 0, 2.4f); } } }
    if (const float u = (float)(now - omen.shadeAt) / SHADE_T; u >= 0 && u < 1) { const float x = 11 - 22 * u, z = -2 - 6 * u; for (int j = 0; j < 9; j++) { const float r = (j == 0 ? .8f : 1.35f - .11f * j); quad({x + j * 1.05f, .05f, z + j * .30f + .5f * std::sin(j * .7f + t * 3)}, {r, 0, 0}, {0, 0, r}, FX_BLOB, {.002f, .002f, .006f, .85f}); } const float fl = 1 + .25f * std::sin(t * 6); for (int q = -1; q <= 1; q += 2) for (int j = 1; j <= 3; j++) quad({x + 2.8f + .3f * j, .05f, z + .8f + q * 1.35f * j * fl}, {1.0f, 0, 0}, {0, 0, 1.1f}, FX_BLOB, {.002f, .002f, .006f, .8f}); }   // it goes over the square: a long body, two wings
    if (wheel.on) { if (wheel.lit) wheel.k = std::min(1.f, wheel.k + 1.f / 40); const float u = wheel.secs > 0 ? clamp((float)(now - wheel.at) / wheel.secs, 0, 1) : 0, dx = wheel.x1 - wheel.x, dz = wheel.z1 - wheel.z, L = std::hypot(dx, dz) * (wheel.secs > 0); fireWheel(f, {wheel.x + dx * u * (L > 0), 0, wheel.z + dz * u * (L > 0)}, wheel.yaw, L * u / 1.35f, 1, wheel.k, wheel.seen); }
    for (const Blaze& b : blazes) { if (b.seen) { const float s = b.s * (.9f + .1f * std::sin(t * 2.3f + b.x)); flame({b.x, -.05f, b.z}, s, V4{.35f, 1.0f, 2.6f, 1}, b.x * 3 + b.z, true); f.lights.push_back({{b.x, .9f * s, b.z + .3f}, V3{.4f, 1.1f, 2.4f}, 3.2f, .05f, false}); continue; } const float s = b.s * (.9f + .1f * std::sin(t * 2.3f + b.x)); flame({b.x, -.05f, b.z}, s, FIRE, b.x * 3 + b.z, false); flame({b.x + right.x * .35f * s, -.05f, b.z + right.z * .35f * s}, s * .7f, FIRE, b.x * 5 + 1, false); if (s > .6f) f.lights.push_back({{b.x, .9f * s, b.z + .3f}, V3{3.4f, 1.3f, .38f} * std::min(1.f, s), 3.2f + 1.6f * s, .10f, false}); }
    if (smokeK > .02f) { const V3 o{w.p.x, 0, w.p.z}; for (int j = 0; j < 12; j++) { const float a = j * 2.4f, r = 1.2f + 3.2f * hash2(j, 4), u = std::fmod(t * .05f + hash2(j, 6), 1.f); quad(o + V3{std::sin(a) * r + 1.4f * (u - .5f), 2.0f + .9f * hash2(j, 8) + .5f * u, std::cos(a) * r}, right * 1.9f, up * 1.1f, FX_SMOKE, V4{.035f, .026f, .028f, .80f} * (smokeK * std::sin(PI * u)), {a, 0, 0, 0}); } if ((int)(t * HZ) % 7 == 0 && mode == M_PLAY) { const float a = hash2((int)(t * 60), 7) * 6.28f; burst(o + V3{std::sin(a) * 3, .3f, std::cos(a) * 3}, 1, {2.4f, .9f, .22f, 0}, .6f, 0, 2.2f); } } }
}  // namespace sol
