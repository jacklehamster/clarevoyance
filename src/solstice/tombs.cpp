// tombs.cpp — the old tombs under the city (end of chapter 6, after the bear; the user: "plus d'obstacles puzzles qui s'ouvrent avec des bombes").
//
// Commands:
//   rock VAR x z                 a heap of fallen stones: a bomb clears it (a `crack` that nobody has mended)
//   pit x0 z0 x1 z1              a hole that nobody leaps over
//   tray VAR x0 z0 x1 z1 EVERY LX LZ   a tray that goes to and fro over a pit, once in EVERY ticks. A bomb thrown at it lies on it and travels; what stands
//                                at (LX, LZ) is a crank: a bomb that bursts beside it sets VAR. The gold ring shows where the tray will be in one second
//   grate VAR x z                bars across the way, up once VAR is set
//   portal good|bad|last x z [yaw]     a dark opening. The light of a bomb shows for a moment who is behind it: nobody, or the jaws of a wolf, close up, that fill the hole. Through a
//                                `bad` one the wolf rushes out and throws her off the gangway (nobody fights there): she falls, down to the place named by `under`. `last`: seen in the light, he
//                                ends the `explore` with VAR lastlit = 1; whoever walks in without looking ends it with 0
//   under PLACE                  a few storeys down: where one lands
//   creep X Z SPEED              the great wolf comes out, slowly, while everybody is held
//   knock N                      Clare is thrown backwards, and loses N knots as the fight begins (never the last one)
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "../stage/build.h"
#include "director.h"
#include "regions.h"
#include "sprite_index.h"
#include "waits.h"
using namespace st;
namespace sol {
namespace {
const float DT = 1.f / HZ;
const float LIT_NEAR = 4.4f, LIT_T = 1.25f, DOOR_IN = .95f, DOOR_OUT = .55f;    // how near a bomb must burst to light a door, for how long; how near one goes in
const float IN_ARCH = .5f;      // how near its middle somebody still stands in a door
const float CRANK_R = 2.4f, TRAY_REACH = 6.6f, PIT_R = .45f, GRATE_R = .5f;
const float RUSH_T = .30f, FALLS_T = 1.15f, FALL_G = 15.f, THROWN = 3.4f;   // after a wrong door: how long before he is upon her; how long she falls, how fast; how far from the gangway
const float DARK_IN = 3.2f, DARK_OUT = 2.2f, BLAZE_T = .8f, EYE_UP = 1.95f;
const V4    SURE{1.75f, .98f, .30f, 0};
enum { P_ARCH, P_RUBBLE, P_PIT, P_TRAY, P_RAIL, P_CRANK, P_HANDLE, P_GRATE, P_COUNT };
Mat rough(uint32_t c) { return {hex(c), M_STONE, 0, 0, 0}; }
Mat plain(uint32_t c, float glow = 0) { return {hex(c), M_PLAIN, glow, 0, 0}; }
Mat wood(uint32_t c) { return {hex(c), M_WOOD, 0, 0, 0}; }
int part(int which) {
    static int M[P_COUNT]; static bool ready = false; if (!ready) { ready = true; std::fill(M, M + P_COUNT, -1); } if (M[which] >= 0) return M[which]; Builder b; const Mat black = plain(0x010103), iron = plain(0x4a4e5c, .04f);
    switch (which) {
    case P_ARCH: { b.box({0, 1.45f, -.12f}, {1.16f, 1.45f, .03f}, black); b.box({0, .012f, .22f}, {1.0f, .012f, .34f}, black); for (int q = -1; q <= 1; q += 2) for (int j = 0; j < 4; j++) b.box({q * (1.24f + .03f * hash2(j, q + 3)), .25f + j * .48f, .22f}, {.25f, .232f, .42f + .03f * hash2(j, q + 5)}, rough(j & 1 ? 0x8c8494 : 0x777080), .03f * (hash2(j, q + 7) - .5f));
        for (int j = 0; j < 9; j++) { const float a = PI * (j + .5f) / 9; b.xf = translate({1.22f * std::cos(a), 1.92f + 1.06f * std::sin(a), .22f}) * rotZ(a - PI / 2); b.box({0, 0, 0}, {.235f, .23f, j == 4 ? .52f : .44f}, rough(j == 4 ? 0x9a90a2 : j & 1 ? 0x857d8e : 0x716a7a)); b.xf = M4(); } break; }
    case P_RUBBLE: for (int j = 0; j < 26; j++) { const float a = hash2(j, 1) * 2 * PI, r = 1.55f * std::sqrt(hash2(j, 2)), s = .22f + .30f * hash2(j, 3), y = std::max(0.f, 1.15f * (1 - r / 1.8f)) * hash2(j, 4); b.xf = translate({std::cos(a) * r, y + s * .5f, std::sin(a) * r * .62f}) * rotY(a * 3) * rotZ((hash2(j, 5) - .5f) * 1.7f); b.box({0, 0, 0}, {s, s * (.5f + .4f * hash2(j, 6)), s * .8f}, rough(j % 3 ? j & 1 ? 0x8a8292 : 0x6e6778 : 0x9c94a4)); b.xf = M4(); } break;
    case P_PIT: {   // one metre square, scaled: nothing in it but, far down, the wall of the other side
        b.box({0, .010f, 0}, {.5f, .008f, .5f}, black); for (int j = 0; j < 5; j++) b.box({0, .020f, -.5f + .035f * (j + .5f)}, {.5f, .003f, .017f}, plain((0x2a2634 >> j) & (0x3f3f3f >> (j / 2)))); break; }
    case P_TRAY: { for (int j = -2; j <= 2; j++) b.box({j * .27f, .10f, 0}, {.128f, .05f, .66f}, wood(j & 1 ? 0x7a5840 : 0x684a36)); for (int q = -1; q <= 1; q += 2) { b.box({0, .16f, q * .60f}, {.70f, .035f, .05f}, iron); b.box({q * .64f, .17f, 0}, {.05f, .07f, .66f}, iron); b.tube({q * .64f, .2f, -.6f}, {0, 2.6f, 0}, .018f, .018f, 4, iron); b.tube({q * .64f, .2f, .6f}, {0, 2.6f, 0}, .018f, .018f, 4, iron); } b.tube({0, 2.6f, -.10f}, {0, 2.6f, .10f}, .16f, .16f, 14, iron); break; }
    case P_RAIL: b.tube({0, 0, 0}, {1, 0, 0}, .035f, .035f, 6, iron); break;
    case P_CRANK: { const Mat br = plain(0xa87a44, .06f); b.box({0, .22f, 0}, {.42f, .22f, .42f}, rough(0x857d8e)); b.box({0, .95f, 0}, {.14f, .55f, .14f}, iron); for (int j = 0; j < 12; j++) { const float a = j * PI / 6; b.box({std::cos(a) * .52f, 1.45f + std::sin(a) * .52f, .20f}, {.075f, .10f, .07f}, br, 0, 0, a - PI / 2); } b.tube({0, 1.45f, .13f}, {0, 1.45f, .27f}, .47f, .47f, 22, br); break; }
    case P_HANDLE: { const Mat br = plain(0xe0b060, .12f); b.box({0, .42f, 0}, {.05f, .46f, .05f}, br); b.ball({0, .92f, 0}, {.12f, .12f, .12f}, 10, plain(0xc83040, .25f)); b.ball({0, 0, 0}, {.13f, .13f, .10f}, 10, br); break; }
    case P_GRATE: for (int j = -4; j <= 4; j++) { b.tube({j * .46f, 0, 0}, {j * .46f, 2.7f, 0}, .055f, .055f, 6, iron); b.tube({j * .46f, 0, 0}, {j * .46f, -.22f, 0}, .055f, .01f, 6, iron); } for (int j = 0; j < 3; j++) b.box({0, .5f + j * .95f, 0}, {1.95f, .055f, .05f}, iron); break;
    default: break; }
    return M[which] = gfxMesh(b.v, b.i); }
float tide(float t, int every) { return .5f - .5f * std::cos(2 * PI * t / every); }
}  // namespace

V3 Director::trayAt(float t) const { const float u = tide(t, std::max(1, tomb.every)); return {tomb.x0 + (tomb.x1 - tomb.x0) * u, 0, tomb.z0 + (tomb.z1 - tomb.z0) * u}; }

bool Director::tombCmd(const Cmd& c) {
    const std::string& o = c.op; auto n = [&](size_t i, float d = 0) { return i < c.a.size() ? (float)atof(c.a[i].c_str()) : d; }; auto a = [&](size_t i) { return i < c.a.size() ? c.a[i] : std::string(); };
    auto solid = [&](float x, float z, float r) { set.solids.push_back({x, z, r}); w.b.solids = set.solids.data(); w.b.n = (int)set.solids.size(); };
    if (o == "pit") { const float x0 = n(0), z0 = n(1), x1 = n(2), z1 = n(3); tomb.pits.push_back({x0, z0, x1, z1}); const int I = (int)std::ceil((x1 - x0) / .7f), J = (int)std::ceil((z1 - z0) / .7f); for (int i = 0; i <= I; i++) for (int j = 0; j <= J; j++) solid(x0 + PIT_R + (x1 - x0 - 2 * PIT_R) * i / I, z0 + PIT_R + (z1 - z0 - 2 * PIT_R) * j / J, PIT_R); }
    else if (o == "tray") { tomb.tray = a(0); tomb.x0 = n(1); tomb.z0 = n(2); tomb.x1 = n(3); tomb.z1 = n(4); tomb.every = (int)n(5, 180); tomb.lx = n(6); tomb.lz = n(7); tomb.turned = var(tomb.tray) ? 1.f : 0.f; }
    else if (o == "grate") { tomb.grate = a(0); tomb.gx = n(1); tomb.gz = n(2); tomb.up = var(tomb.grate) ? 1.f : 0.f; tomb.bars = -1; if (tomb.up < 1) { tomb.bars = (int)set.solids.size(); for (int k = -2; k <= 2; k++) solid(tomb.gx + k * .8f, tomb.gz, GRATE_R); } }
    else if (o == "portal") { TombDoor d; d.kind = a(0) == "bad" ? 1 : a(0) == "last" ? 2 : 0; d.x = n(1); d.z = n(2); d.yaw = n(3) * PI / 180; for (int q = -1; q <= 1; q += 2) solid(d.x + std::cos(d.yaw) * q * 1.3f, d.z - std::sin(d.yaw) * q * 1.3f, .42f); if (d.kind) gfxNeedSheet(d.kind == 2 ? SH_MAW : SH_WOLF, d.kind == 2 ? "maw" : "wolf"); if (d.kind == 2) vars["lastlit"] = 0; tomb.doors.push_back(d); }
    else if (o == "under") tomb.under = a(0);
    else if (o == "creep") { tomb.cx = n(0); tomb.cz = n(1); tomb.cv = n(2, 1); }
    else if (o == "knock") { tomb.owe = (int)n(0, 1); Player& p = w.p; p.st = P_HURT; p.t = 0; p.fell = 1; p.inv = 60; p.yaw = PI; p.dx = 0; p.dz = -1; p.vx = 0; p.vz = 9.5f / HZ; shake = std::max(shake, .8f); synthSfx(SFX_HURT); synthSfx(SFX_SLAM, .9f); burst({p.x, 1, p.z}, 40, {1.9f, .5f, .4f, 0}, 4, 1, 2.6f); }
    else return false;
    return true; }

void Director::tombEvent(const Ev& e) {
    if (e.k == EV_THROW && !tomb.tray.empty()) for (int i = 0; i < (int)(sizeof w.o / sizeof *w.o); i++) { Bomb& b = w.o[i]; if (!b.on || b.t < HORIZON - 1) continue; tomb.rides &= ~(1u << i); const V3 q = trayAt(w.wtick + BOMB_FLY); const float dx = q.x - w.p.x, dz = q.z - w.p.z, d = std::hypot(dx, dz); if (d < TRAY_REACH && w.p.dx * dx + w.p.dz * dz > .25f * d) { tomb.rides |= 1u << i; b.x = q.x; b.z = q.z; } }
    if (e.k == EV_TRIP && e.a == K_MAW) { tomb.blaze = BLAZE_T; synthSfx(SFX_SHRIEK, .8f, 0, .45f); }
    if (e.k != EV_BURST) return;
    if (!tomb.tray.empty() && !var(tomb.tray) && std::hypot(e.x - tomb.lx, e.z - tomb.lz) < CRANK_R) { synthSfx(SFX_CLANG, .9f, 0, .5f); solved(tomb.tray); }
    bool face = false; for (TombDoor& d : tomb.doors) if ((d.kind < 2 || waitFor == W_EXPLORE) && std::hypot(e.x - d.x, e.z - d.z) < LIT_NEAR) { d.lit = LIT_T; d.known = true; face |= d.kind > 0; if (d.kind == 2 && waitFor == W_EXPLORE && !tomb.st) { vars["lastlit"] = 1; tomb.st = 9; tomb.t = 0; } }
    if (face) synthSfx(SFX_LAUGH, .45f, 0, .42f); }

void Director::tombTick() {
    if (mode != M_PLAY) { if (tomb.st) { tomb.st = 0; tomb.t = 0; } tomb.drop = tomb.ox = tomb.oz = 0; return; }
    for (TombDoor& d : tomb.doors) d.lit = std::max(0.f, d.lit - DT); tomb.blaze = std::max(0.f, tomb.blaze - DT);
    // the tray, and what lies on it
    if (!tomb.tray.empty()) { tomb.turned += clamp((var(tomb.tray) ? 1.f : 0.f) - tomb.turned, 0, DT * 1.4f); for (int i = 0; i < (int)(sizeof w.o / sizeof *w.o); i++) { Bomb& b = w.o[i]; if (!(tomb.rides >> i & 1)) continue; if (!b.on || b.t <= 0) { tomb.rides &= ~(1u << i); continue; } const V3 q = trayAt((float)w.wtick + std::max(0, b.t - (HORIZON - BOMB_FLY))); b.x = q.x; b.z = q.z; } }
    if (!tomb.grate.empty() && var(tomb.grate) && tomb.up < 1) { if (tomb.up <= 0) synthSfx(SFX_CHAIN, .8f, 0, .7f); tomb.up = std::min(1.f, tomb.up + DT * .8f); if (tomb.bars >= 0) { for (int k = 0; k < 5; k++) set.solids[tomb.bars + k] = {9e3f, 9e3f, 0, false}; tomb.bars = -1; } }
    // the great wolf
    Enemy* maw = nullptr; for (Enemy& e : w.e) if (e.on && e.kind == K_MAW) maw = &e; const bool dark = maw && maw->var && maw->st != E_DEAD; if (maw || tomb.dark > 0) lampsTo = dark ? 0.f : 1.f; if (dark && tomb.dark <= 0) synthSfx(SFX_DOUSE); tomb.dark = clamp(tomb.dark + (dark ? DARK_IN : -DARK_OUT) * DT, 0, 1);
    if (tomb.cv > 0) { if (!maw || maw->st != E_IDLE) tomb.cv = 0; else { const float dx = tomb.cx - maw->x, dz = tomb.cz - maw->z, d = std::hypot(dx, dz), s = tomb.cv * DT; if (d <= s) tomb.cv = 0; else { maw->x += dx / d * s; maw->z += dz / d * s; maw->yaw = std::atan2(dx, dz); } } }
    if (tomb.owe && waitFor == W_FIGHT) { w.p.hp = (int16_t)std::max(1, w.p.hp - tomb.owe); tomb.owe = 0; }
    // the doors
    if (tomb.st == 9) { if ((tomb.t += DT) > .5f) { exitAt = {w.p.x, 1, w.p.z}; tomb.st = 10; } return; }
    if (!tomb.st) { if (waitFor == W_EXPLORE && !inRule && w.p.st != P_DEAD) for (const TombDoor& d : tomb.doors) if (d.kind == 1 && std::hypot(w.p.x - d.x - std::sin(d.yaw) * DOOR_OUT, w.p.z - d.z - std::cos(d.yaw) * DOOR_OUT) < DOOR_IN) {
            const float dx = std::sin(d.yaw), dz = std::cos(d.yaw), off = (w.p.x - d.x) * dz - (w.p.z - d.z) * dx, side = off >= 0 ? 1.f : -1.f; tomb.st = 1; tomb.t = 0; tomb.wx = d.x + dx * .2f; tomb.wz = d.z + dz * .2f; tomb.wyaw = d.yaw; tomb.sx = dz * side * .86f + dx * .5f; tomb.sz = -dx * side * .86f + dz * .5f; tomb.hx = w.p.x + dx * .5f; tomb.hz = w.p.z + dz * .5f;
            vars["wrongdoors"]++; if (bot) tells("WRONG DOOR in %s\n", place.c_str()); synthSfx(SFX_ROAR, 1, 0, 1.15f); synthSfx(SFX_BITE, .8f, 0, .7f); shake = std::max(shake, .5f); hintT = 0; thinkT = 0; break; } return; }
    if (tomb.st > 3) { if (waitFor != W_EXPLORE) tomb.st = 0; return; } tomb.t += DT;
    if (tomb.st == 1) { w.p.vx = w.p.vz = 0; w.p.yaw = std::atan2(-std::sin(tomb.wyaw), -std::cos(tomb.wyaw)); if (tomb.t < RUSH_T) return; tomb.st = 3; tomb.t = 0; shake = 1; synthSfx(SFX_HURT); synthSfx(SFX_SLAM, 1, 0, .8f); burst({w.p.x, 1, w.p.z}, 40, {1.4f, .5f, .5f, .3f}, 4, 1, 2.4f); tomb.hx = w.p.x; tomb.hz = w.p.z; fadeTo = {0, 0, 0, 1}; fadeSpeed = 1 / (FALLS_T * .9f); }
    else if (tomb.st == 3) { { Player& p = w.p; p.vx = p.vz = 0; p.x = tomb.hx; p.z = tomb.hz; p.st = P_HURT; p.t = 4; p.fell = 1; p.inv = 30; } const float u = tomb.t / FALLS_T, go = THROWN * (1 - (1 - u) * (1 - u)); tomb.ox = tomb.sx * go; tomb.oz = tomb.sz * go; tomb.drop = FALL_G * .5f * tomb.t * tomb.t - 2.2f * tomb.t; if (tomb.t < FALLS_T) return;
        const std::string to = tomb.under; size_t at = cmds.size(); for (size_t i = chapterAt(chapter); i < pc; i++) if (cmds[i].op == "place" && !cmds[i].a.empty() && cmds[i].a[0] == to) at = i; if (at == cmds.size()) { fprintf(stderr, "story: no place '%s' to fall back to\n", to.c_str()); tomb = Tomb(); return; }
        tomb = Tomb(); exitAt = {}; canRewind = false; hintEn.clear(); hintFr.clear(); hintT = 0; gates.clear(); rules.clear(); note("fell"); waitFor = W_NONE; pc = at; fade = {0, 0, 0, 1}; fadeTo = {0, 0, 0, 0}; fadeSpeed = 1.6f; } }

bool Director::tombBusy() const { return tomb.st >= 1 && tomb.st <= 3; }

// The visitor of the tests: the tray, when the ghost says so; a light at the last door (whoever only hammers does not look); `trywrong` sends it through a wrong door, once.
bool Director::tombBot(Keys& k) {
    if (tomb.st) { k.in = Input(); return true; } bool dash = false; auto aim = [&](float x, float z) { const float dx = x - w.p.x, dz = z - w.p.z, d = std::max(.01f, std::hypot(dx, dz)); k.in = Input(); k.in.mx = dx / d * .2f; k.in.mz = dz / d * .2f; botHeld = Input(); return w.p.dx * dx + w.p.dz * dz > .95f * d; }; auto go = [&](float x, float z, float r) { const bool y = route(x, z, r, k.in, dash); k.in.dash = dash; botHeld = k.in; return y; };
    if (w.canBomb) for (const Thing& q : things) if (q.kind == TH_CRACK && q.v && !var(q.name)) { const float dx = w.p.x - q.x, dz = w.p.z - q.z, d = std::max(.01f, std::hypot(dx, dz)), sx = q.x + (std::fabs(dx) > std::fabs(dz) ? (dx > 0 ? 3.f : -3.f) : 0), sz = q.z + (std::fabs(dx) > std::fabs(dz) ? 0 : (dz > 0 ? 3.f : -3.f)); if (d < 4 ? false : !route(sx, sz, .6f, k.in, dash)) continue; if (d >= 4) { k.in.dash = dash; botHeld = k.in; return true; } if (d < 2.4f) return go(sx, sz, .5f); k.in.bomb = false; if (aim(q.x, q.z)) k.in.bomb = w.p.bombCd <= 0; return true; }   // fallen stones on the way
    if (!tomb.tray.empty() && !var(tomb.tray) && w.canBomb) { const float dx = tomb.x0 - tomb.lx, dz = tomb.z0 - tomb.lz, d = std::hypot(dx, dz), sx = tomb.x0 + dx / d * 1.7f, sz = tomb.z0 + dz / d * 1.7f; if (std::hypot(sx - w.p.x, sz - w.p.z) > .5f) return go(sx, sz, .4f); const V3 q = trayAt(w.wtick + HORIZON + 1), l = trayAt(w.wtick + BOMB_FLY); if (aim(tomb.lx, tomb.lz) && std::hypot(l.x - w.p.x, l.z - w.p.z) < TRAY_REACH - .4f) k.in.bomb = std::hypot(q.x - tomb.lx, q.z - tomb.lz) < CRANK_R - .3f && w.p.bombCd <= 0; return true; }
    for (const TombDoor& d : tomb.doors) { if (d.kind == 1 && var("trywrong")) { if (std::hypot(w.p.x - d.x, w.p.z - d.z) < 1.8f) vars["trywrong"] = 0; return go(d.x + std::sin(d.yaw) * .7f, d.z + std::cos(d.yaw) * .7f, .4f); }
        if (d.kind == 2 && !d.known && !masher && w.canBomb) { const float x = d.x + std::sin(d.yaw) * 4, z = d.z + std::cos(d.yaw) * 4; if (std::hypot(w.p.x - x, w.p.z - z) > .7f) return go(x, z, .5f); k.in.bomb = false; if (aim(d.x, d.z)) k.in.bomb = w.p.bombCd <= 0; return true; } }
    return false; }

void Director::tombRock(Frame& f, const Thing& q) const { f.draws.push_back({part(P_RUBBLE), translate({q.x, 0, q.z}) * rotY(q.x1 > 0 ? PI / 2 : q.x * 3 > 1 ? PI : 0) * scale({1.12f, 1, 1.25f}), {1, 1, 1, 0}}); }

// Whoever stands in a dark door is seen through its arch only: nothing of him over the stones (the user saw the wolf's hair come out).
void Director::looksOut(Sprite& s) const { for (const TombDoor& d : tomb.doors) if (std::hypot(s.pos.x - d.x, s.pos.z - d.z) < IN_ARCH) { s.hole = 2; s.vel = V3{std::sin(d.yaw), 0, std::cos(d.yaw)} * .02f; } }

void Director::tombDraw(Frame& f) const {
    if (tomb.doors.empty() && tomb.pits.empty() && tomb.grate.empty() && tomb.dark <= 0 && tomb.blaze <= 0) return; const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}; const float t = (float)now;
    auto put = [&](int mesh, const M4& at) { f.draws.push_back({part(mesh), at, {1, 1, 1, 0}}); }; auto glow = [&](V3 c, float sx, float sy, V4 col) { Fx e; e.c = c; e.u = right * sx; e.v = {0, sy, 0}; e.kind = FX_GLOW; e.col = col; f.fx.push_back(e); }; auto flat = [&](float x, float z, float s, int kind, V4 col, V4 par, float y = .05f) { Fx e; e.c = {x, y, z}; e.u = {s, 0, 0}; e.v = {0, 0, s}; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); };
    for (const V4& q : tomb.pits) put(P_PIT, translate({(q.x + q.z) * .5f, 0, (q.y + q.w) * .5f}) * scale({q.z - q.x, 1, q.w - q.y}));
    if (!tomb.tray.empty()) { const float now1 = w.wtick + B.k; const V3 q = trayAt(now1), g = trayAt(now1 + HORIZON); const float dx = tomb.x1 - tomb.x0, dz = tomb.z1 - tomb.z0, L = std::hypot(dx, dz), yaw = std::atan2(-dz, dx); put(P_RAIL, translate({tomb.x0 - dx / L * .6f, 2.72f, tomb.z0 - dz / L * .6f}) * rotY(yaw) * scale({L + 1.2f, 1, 1})); put(P_TRAY, translate(q) * rotY(yaw));
        if (!var(tomb.tray)) { flat(g.x, g.z, .82f, FX_RING, SURE * .9f, {.09f, 12, 0, 0}, .12f); }
        put(P_CRANK, translate({tomb.lx, 0, tomb.lz}) * rotY(.5f)); put(P_HANDLE, translate({tomb.lx, 0, tomb.lz}) * rotY(.5f) * translate({0, 1.45f, .34f}) * rotZ(-.9f + 2.1f * tomb.turned)); f.lights.push_back({{tomb.lx + .8f, 1.9f, tomb.lz + .6f}, V3{2.0f, 1.2f, .6f}, 4.2f, .1f, false}); }
    if (!tomb.grate.empty()) put(P_GRATE, translate({tomb.gx, 2.75f * tomb.up * tomb.up * (3 - 2 * tomb.up), tomb.gz}));
    for (const TombDoor& d : tomb.doors) { put(P_ARCH, translate({d.x, 0, d.z}) * rotY(d.yaw)); if (d.lit <= 0) continue; const float in = clamp((LIT_T - d.lit) * 9, 0, 1), k = in * clamp(d.lit / .55f, 0, 1) * (.86f + .14f * std::sin(t * 47)); const V3 o{std::sin(d.yaw), 0, std::cos(d.yaw)}, c{d.x, 0, d.z};
        if (!d.kind) { glow(c + o * .05f + V3{0, 1.2f, 0}, 1.1f, 1.3f, V4{.30f, .42f, .62f, 0} * k); f.lights.push_back({c + o * .7f + V3{0, 1.6f, 0}, V3{1.0f, 1.3f, 1.9f} * k, 5, 0, false}); continue; }
        glow(c + o * .02f + V3{0, 1.35f, 0}, 1.25f, 1.6f, V4{1.5f, .62f, .22f, 0} * k); f.lights.push_back({c + o * .9f + V3{0, .9f, 0}, V3{4.2f, 2.0f, .8f} * k, 5.5f, 0, false});
        const int sh = d.kind == 2 ? SH_MAW : SH_WOLF; Sprite s; s.sheet = sh; s.pos = c + o * .28f; s.yaw = d.yaw; looksOut(s); s.scale = SHEETS[sh].scale; s.shadow = 0; s.tint = {1, 1, 1, clamp(k * 1.25f, 0, 1)}; s.anim = clipAnim(sh, "grin", now, LIT_T - d.lit, -4, &s.loop); f.sprites.push_back(s); }
    if (tomb.st == 1 || tomb.st == 3) { const float u = tomb.st == 3 ? 1.f : tomb.t / RUSH_T, far = 1.35f * u + (tomb.st == 3 ? .55f * std::min(1.f, tomb.t * 4) : 0); Sprite s; s.sheet = SH_WOLF; s.pos = {tomb.wx + std::sin(tomb.wyaw) * far, .30f * std::sin(PI * std::min(1.f, u)), tomb.wz + std::cos(tomb.wyaw) * far}; s.yaw = tomb.wyaw; s.scale = SHEETS[SH_WOLF].scale; s.shadow = 1; const bool past = tomb.st == 3 && tomb.t > .28f; s.anim = clipAnim(SH_WOLF, past ? "idle" : "strike", now, tomb.st == 3 ? .5f : tomb.t, past ? 6 : -4, &s.loop); f.sprites.push_back(s); f.lights.push_back({s.pos + V3{0, 1.6f, .6f}, V3{1.9f, 1.4f, 1.3f}, 4.5f, 0, false}); }   // he shoves her, then he looks at her falling
    if (tomb.dark > 0) for (int i = 0; i < MAX_E; i++) { const SoftEnemy& e = B.e[i]; if (!e.on || e.kind != K_MAW || e.st == E_DEAD) continue; const float blink = std::sin(t * 1.9f) > .93f ? .1f : 1.f; for (int q = -1; q <= 1; q += 2) glow(V3{e.x, EYE_UP, e.z} + right * (q * .17f), .10f, .055f, V4{1.6f, 1.5f, 1.1f, 0} * (tomb.dark * blink)); }   // nothing of him but his eyes
    if (tomb.blaze > 0) { const float k = tomb.blaze / BLAZE_T; for (const Enemy& e : w.e) if (e.on && e.kind == K_MAW) { glow({e.x, 1.3f, e.z}, 4.5f, 3.4f, V4{1.6f, 1.3f, .9f, 0} * k * k); f.lights.push_back({{e.x, 2.2f, e.z}, V3{7, 5.6f, 4} * k, 13, 0, false}); } } }
}  // namespace sol
