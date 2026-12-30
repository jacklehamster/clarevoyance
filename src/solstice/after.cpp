// after.cpp — what becomes of those she has beaten (the user asked for it: some of them only vanished).
//
// Picture and sound only, for the scenes of story.txt that follow a fight:
//   cleared [guests]         the bodies of the fight are gone (while the picture is black): actors play what follows; `guests`: the old guards of the King stay
//   hush                     the old guards lower their swords, leave the middle and stand in a ring: they only look on, until the crown falls (World::hush).
//   dismiss                  they fall to pieces, all of them: the crown is on the ground
//                            From `hush` on the King (`boss king`) is quicker, and Clare sees half as far
//   iced NAME HEIGHT [s]     the ice of Desiris climbs round that actor, up to HEIGHT metres, in so many seconds (0: it lets go).
//                            From STILL metres on, the body no longer moves
//   sunk NAME DEPTH [s]      that actor goes down through a hole in the ice, so many metres
//   vision NAME [K]          that actor is a gold ghost: what is certain to happen (K under 1: it is faint)
//   ride NAME                that actor sits in the machine of the Doctor (`walker X Z YAW high`: up on its legs; `walker falls`)
//   toss NAME X Z HEIGHT s   that actor is thrown there, in an arc, and comes down
//   lastflake X Z [s]        one single snowflake falls there, very slowly; lastflake off
//   crown                    the King's crown falls from his head, rings on the stones, rolls towards Clare and turns until it lies still (the user's
//                            idea). He stays where he is, bareheaded from there on (bodies: Director::draw; face: showBust), and has one blow left
//   crown at X Z | crown on NAME   it lies there already; that actor has it: on the ground as they stoop, in their hands, then on their head (after the credits)
//   rise NAME                a heap of bones (`pose NAME die`) gets up
//   crown gone               he comes undone; the crown stays
//   puppets up|cut 0|cut 1|off   the two giants of the bridge, hanging from the hands of the twins; the threads of one are let go
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include "director.h"
#include "sprite_index.h"
#include "../stage/synth.h"
using namespace st;
namespace sol {
namespace {
const float DT = 1.f / HZ, STILL = 1.5f;                       // at that height the ice has won
const int CRYSTALS = 14; const float CAGE = .50f;              // the pieces of the ice round a body, how far from it
const float HOLE_R = 1.05f, HOLE_IN = .35f, DROWNED = 3.2f, FAST = 8;                    // the hole a body goes through; it opens in the first metres, and the ice shuts over whoever has gone so deep. Faster than that, somebody leaves a trail
const float FLAKE_TOP = 2.9f, FLAKE_LOW = 1.42f, FLAKE_BIG = .20f, FLAKE_FINE = .030f, FLAKE_SWAYS = .16f;   // the one he looks at: from where to where, its size, how it swings
const float GIANT_X = 5.7f, GIANT_Z = -9.0f, GIANT_Y = -2.5f, GIANT_TALL = 3.6f, GIANT_G = 7.5f, GIANT_GONE = 11, HANGS = .10f;   // the giants: beside the bridge, beyond its end; how they fall once nobody holds them
const float THREAD_W = .018f; const V4 THREAD{1.5f, .42f, .40f, 0};   // the threads that hold them: red
const int BLINK = 14; const float TOSS_G = 1;
// The crown: it falls, bounces twice, rolls, then turns on its rim, faster and faster and lower and lower, as a coin does.
const float CROWN_R = .20f, HEAD_Y = 1.30f, CROWN_G = .44f, HOP1 = .34f, HOP2 = .22f, HOP1_Y = .30f, HOP2_Y = .09f, ROLLS = 1.15f, SPINS = 2.3f, LEAN = 1.32f, TURNS = 9.5f, ASIDE = .55f;   // metres and seconds; how far it leans as it begins to turn, how many turns it makes; nearer to us than the line between them
struct Lies { V3 p; float yaw, lean, spin; };
Lies crownAt(V3 a, V3 b, float t) {
    const V3 way = b - a; const float yaw = std::atan2(way.x, way.z), t1 = CROWN_G, t2 = t1 + HOP1, t3 = t2 + HOP2, t4 = t3 + ROLLS; const float whole = PI / 2 + 2 * PI; Lies q{a, yaw, 0, 0};
    if (t < t3) { const float u = t / t3; q.p = a + way * (.34f * u); q.p.y = t < t1 ? HEAD_Y * (1 - t * t / (t1 * t1)) : t < t2 ? 4 * HOP1_Y * ((t - t1) / HOP1) * (1 - (t - t1) / HOP1) : 4 * HOP2_Y * ((t - t2) / HOP2) * (1 - (t - t2) / HOP2); q.lean = whole * (1 - (1 - u) * (1 - u)); }
    else if (t < t4) { const float u = (t - t3) / ROLLS, go = u * (2 - u) * .92f + .08f * u; q.p = a + way * (.34f + .66f * go); q.p.x += std::sin(u * PI) * .16f; q.lean = whole - (PI / 2 - LEAN) * u * u; q.spin = .66f * go * std::hypot(way.x, way.z) / CROWN_R; }
    else { const float u = clamp((t - t4) / SPINS, 0, 1); q.p = b; q.lean = LEAN * std::pow(1 - u, .62f); q.yaw = yaw + 2 * PI * TURNS * (.18f * u + .82f * u * u * u); q.spin = .66f * std::hypot(way.x, way.z) / CROWN_R - 2 * PI * TURNS * (.18f * u + .82f * u * u * u) * .93f; }
    q.p.y += CROWN_R * std::fabs(std::sin(q.lean)); return q; }
// Where the crown is, in the hands of somebody who picks it up and puts it on: it follows what they do.
const float CROWN_TAKES = .16f;                                // how fast it goes from the one place to the next, a step
V3 crownOf(const Actor& a) { const bool down = a.clip == "stoop", hands = a.clip == "hold", up = a.clip == "puts"; const float ahead = down ? .44f : hands ? .30f : up ? .10f : .09f, y = down ? .16f : hands ? .76f : up ? 1.62f : 1.60f; return {a.x + std::sin(a.yaw) * ahead, y, a.z + std::cos(a.yaw) * ahead}; }
float at(const Cmd& c, size_t i, float d = 0) { return i < c.a.size() ? (float)atof(c.a[i].c_str()) : d; }
}  // namespace

bool Director::afterCmd(const Cmd& c) {
    const std::string& o = c.op; const std::string who = c.a.empty() ? "" : c.a[0]; Actor* a = actor(who);
    if (o == "cleared") { for (Enemy& e : w.e) if (e.on && !e.friendly() && !(who == "guests" && e.kind == K_BONE)) e.on = 0; return true; }
    if (o == "dismiss") { w.last = 0; int n = 0; for (Enemy& e : w.e) if (e.on && e.kind == K_BONE) { e.var = 0; e.st = E_DEAD; e.t = 0; burst({e.x, .5f, e.z}, 12, {1.3f, 1.2f, 1.0f, 0}, 1.4f, 1, 1.6f); if (n < 7) synthSfx(SFX_JOINT, 1, (n - 3) * .25f, .7f + .16f * n); n++; } return true; }   // their oath was to the crown, and it is on the ground
    if (o == "hush") { w.hush(); for (int k = 0; k < 5; k++) synthSfx(SFX_JOINT, .8f, (k - 2) * .35f, .8f + .13f * k); return true; }
    if (o == "iced") { if (a) { a->iceTo = at(c, 1); a->iceV = std::max(.01f, std::fabs(a->iceTo - a->ice)) / std::max(.05f, at(c, 2, 1)); if (a->iceTo > a->ice) synthSfx(SFX_ICE, .9f, 0, .7f); else { synthSfx(SFX_SHATTER, .8f); burst({a->x, 1, a->z}, 40, {.8f, 1.5f, 2.2f, 0}, 3.2f, 0, 2.6f); } } return true; }
    if (o == "sunk") { if (a) { a->sinkTo = at(c, 1); a->sinkV = std::max(.01f, std::fabs(a->sinkTo - a->sink)) / std::max(.05f, at(c, 2, .3f)); if (a->sink <= 0) { synthSfx(SFX_SHATTER, 1, 0, .7f); synthSfx(SFX_DOUSE, .8f, 0, .8f); shake = std::max(shake, .6f); burst({a->x, .2f, a->z}, 46, {.8f, 1.4f, 2.0f, 0}, 3.4f, 0, 3.6f); } } return true; }
    if (o == "vision") { if (a) { a->vision = true; a->alphaTo = at(c, 1, 1); } return true; }
    if (o == "ride") { if (a) a->rides = true; return true; }
    if (o == "toss") { if (a) { a->rides = false; a->fromX = a->x; a->fromZ = a->z; a->fromY = a->lift; a->tossX = at(c, 1); a->tossZ = at(c, 2); a->tossH = at(c, 3, 1); a->tossT = std::max(.1f, at(c, 4, .7f)); a->tossed = 0; } return true; }
    if (o == "rise") { if (a) { a->rises = 0; synthSfx(SFX_JOINT, .8f, clamp(a->x / 4, -.8f, .8f), .8f + .1f * std::fabs(a->x)); } return true; }
    if (o == "crown") {
        if (who == "at") { crown = Crown(); crown.on = true; crown.t = 99; crown.from = {at(c, 1) - 1, 0, at(c, 2)}; crown.to = {at(c, 1), 0, at(c, 2)}; return true; }
        if (who == "on") { crown.who = c.a.size() > 1 ? c.a[1] : ""; crown.at = crown.to + V3{0, .05f, 0}; return true; }
        if (who == "gone") { bust[1].on = false; for (Enemy& e : w.e) if (e.on && e.kind == K_KING && !e.lie) { Actor k; k.name = "king"; k.sheet = SH_KING; k.x = k.tx = e.x; k.z = k.tz = e.z; k.yaw = e.yaw; k.clip = "bare"; k.clipAt = now; k.alphaTo = 0; actors.push_back(k); burst({e.x, 1, e.z}, 50, {1.8f, 1.2f, .5f, 0}, 2, 1, 2); e.on = 0; } return true; }
        for (const Enemy& e : w.e) if (e.on && e.kind == K_KING && !e.lie) { const float s = w.p.x < e.x ? -1.f : 1.f; crown = Crown(); crown.on = true; crown.from = {e.x + s * .12f, 0, e.z + .05f}; crown.to = {(e.x + w.p.x) * .5f, 0, std::max(e.z, w.p.z) + ASIDE}; synthSfx(SFX_SWING, .3f, 0, 1.6f); camMode = 1; camFix = {(e.x + w.p.x) * .5f, .75f, (e.z + w.p.z) * .5f}; break; }   // he stays: he has one blow left, and gives it bareheaded (bareClip)
        return true; }
    if (o == "lastflake") { fell = who == "off" ? -1 : 0; if (fell == 0) { fellAt = {at(c, 0), 0, at(c, 1)}; fellFor = std::max(.5f, at(c, 2, 5)); } return true; }
    if (o == "puppets") {
        if (who == "up") { gfxNeedSheet(SH_GIANTR, "giantr"); gfxNeedSheet(SH_GIANTB, "giantb"); puppets = true; dropped[0] = dropped[1] = -1; } else if (who == "off") puppets = false;
        else { const int q = at(c, 1) > 0; dropped[q] = 0; crashed[q] = false; synthSfx(SFX_SWING, .8f, q ? .4f : -.4f, .6f); }
        return true; }
    return false; }

void Director::afterTick() {
    for (Actor& a : actors) {
        a.ice += clamp(a.iceTo - a.ice, -a.iceV * DT, a.iceV * DT); a.sink += clamp(a.sinkTo - a.sink, -a.sinkV * DT, a.sinkV * DT);
        if (a.rides && crab.on) { a.x = a.tx = crab.x; a.z = a.tz = crab.z; a.lift = walkerY(crab.up * STAND_T) + WALKER_SEAT; a.shadow = 0; }
        if (a.tossed >= 0) { a.tossed += DT; const float u = std::min(1.f, a.tossed / a.tossT); a.x = a.tx = a.fromX + (a.tossX - a.fromX) * u; a.z = a.tz = a.fromZ + (a.tossZ - a.fromZ) * u; a.lift = a.fromY * (1 - u * u) + 4 * a.tossH * TOSS_G * u * (1 - u); if (u >= 1) { a.tossed = -1; a.lift = 0; a.shadow = 1; thud(a); } } }
    actors.erase(std::remove_if(actors.begin(), actors.end(), [](const Actor& a) { return a.sink >= DROWNED - .01f; }), actors.end());
    for (Actor& a : actors) if (a.rises >= 0 && (a.rises += DT) > RISING) { a.rises = -1; a.clip = "idle"; a.clipAt = now; }
    if (!crown.who.empty()) if (const Actor* a = actor(crown.who)) crown.at = crown.at + (crownOf(*a) - crown.at) * CROWN_TAKES;
    if (fell >= 0) fell += DT;
    if (crown.on) { crown.t += DT; const float t1 = CROWN_G, t2 = t1 + HOP1, t3 = t2 + HOP2, t4 = t3 + ROLLS, was = crown.t - DT, pan = clamp((crown.to.x - w.p.x) / 6, -.5f, .5f); int k = 0; for (float at_ : {t1, t2, t3}) { if (was < at_ && crown.t >= at_) { synthSfx(SFX_CLANG, k ? .55f - .2f * k : .9f, pan, 2.1f + .25f * k); synthSfx(SFX_BELL, k ? .25f : .5f, pan, 2.6f + .3f * k); if (!k) { shake = std::max(shake, .25f); burst(crownAt(crown.from, crown.to, t1).p, 12, {2.6f, 1.7f, .5f, 0}, 2.2f, 1, 1.6f); } } k++; }
        if (crown.t > t3 && crown.t < t4 && (int)(crown.t * 7) != (int)(was * 7)) synthSfx(SFX_CLANG, .12f, pan, 2.9f);
        if (crown.t > t4 && crown.t < t4 + SPINS) { const float u = (crown.t - t4) / SPINS; const int n = (int)(2 * TURNS * (.18f * u + .82f * u * u * u)); if (n != crown.rung) { crown.rung = n; synthSfx(SFX_CLANG, .34f * (1 - .55f * u), pan, 2.2f + 1.1f * u); } } }
    for (int q = 0; q < 2; q++) if (puppets && dropped[q] >= 0) { dropped[q] += DT; if (!crashed[q] && .5f * GIANT_G * dropped[q] * dropped[q] > GIANT_TALL) { crashed[q] = true; const float s = q ? 1.f : -1.f; shake = std::max(shake, 1.1f); synthSfx(SFX_SLAM, 1.1f, s * .4f, .5f); synthSfx(SFX_CLANG, .35f, s * .4f, .5f); for (int i = 0; i < 6; i++) burst({s * (GIANT_X - 2.6f), .1f, puppetZ() + 3.f - i}, 9, {.75f, .55f, .55f, .2f}, 2.6f, 1, 3.4f); } } }

float Director::puppetZ() const { return (camMode == 1 ? camFix.z : w.p.z) + GIANT_Z; }

// The body itself: how deep it stands, how blue it is, whether it is only what will be.
void Director::afterBody(const Actor& a, Sprite& s) const {
    if (a.sink > 0) { s.pos.y -= a.sink; s.shadow = 0; }
    if (a.ice > 0) { const float k = clamp(a.ice / STILL, 0, 1); s.tint.x *= 1 - .55f * k; s.tint.y *= 1 - .10f * k; s.tint.z *= 1 + .60f * k; if (k >= 1) { s.live = 0; s.anim = {s.anim.x, 1, 1, 0}; s.loop = 0; } }
    if (a.vision) { s.ghost = .7f * s.tint.w; s.certain = 1; s.tint = {1.75f, .98f, .30f, 1}; s.shadow = 0; if (omen.house && !omen.burns) { s.tint = omenCol(); s.certain = s.tint.x > s.tint.z; } } }

void Director::afterDraw(Frame& f) {
    if (crown.on) { Lies q = crownAt(crown.from, crown.to, crown.t); if (!crown.who.empty()) if (const Actor* a = actor(crown.who)) q = {crown.at, a->yaw, 0, 0}; f.draws.push_back({thingMesh(TM_CROWN), translate(q.p) * rotY(q.yaw) * rotZ(q.lean) * rotY(q.spin) * scale({CROWN_R, CROWN_R, CROWN_R}), {1, 1, 1, 0}}); f.lights.push_back(epilogue ? Light{q.p + V3{0, .16f, .30f}, V3{1.0f, .66f, .24f}, 2.4f, 0, false} : Light{q.p + V3{0, .5f, .4f}, V3{1.5f, 1.05f, .4f}, 2.6f, 0, false});   /* alone in the dark, it is the only light, and a low one */ Fx e; e.c = {q.p.x, .012f, q.p.z}; e.u = {CROWN_R * 1.5f, 0, 0}; e.v = {0, 0, CROWN_R * 1.5f}; e.kind = FX_BLOB; e.col = {.002f, .003f, .012f, .7f * clamp(1.2f - q.p.y, 0, 1)}; f.fx.push_back(e); }
    const float t = (float)now; const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}, up{0, 1, 0}, fwd = norm(V3{f.at.x - f.eye.x, 0, f.at.z - f.eye.z});
    auto quad = [&](V3 c, V3 u, V3 v, int kind, V4 col, V4 par = {}) { Fx e; e.c = c; e.u = u; e.v = v; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); }; auto flat = [&](V3 c, float r, int kind, V4 col, V4 par = {}) { quad(c, {r, 0, 0}, {0, 0, r}, kind, col, par); };
    for (const Actor& a : actors) {
        if (a.sheet == SH_SPIROLO && a.speed > FAST && a.clip == "run") for (int k = 1; k <= 6; k++) { Sprite g; g.sheet = a.sheet; g.scale = SHEETS[a.sheet].scale; g.pos = {a.x - std::sin(a.yaw) * .75f * k, 0, a.z - std::cos(a.yaw) * .75f * k}; g.yaw = a.yaw; for (int i = 0; i < SHEETS[a.sheet].nclips; i++) if (!strcmp(SHEETS[a.sheet].clips[i].name, "strike")) g.anim = {(float)SHEETS[a.sheet].clips[i].first, 1, 1, 0}; g.ghost = .8f - k * .12f; g.tint = {.6f, 1.5f, 1.6f, 1}; g.shadow = 0; f.sprites.push_back(g); }
        if (a.sink > 0) { const float k = clamp(a.sink / HOLE_IN, 0, 1) * a.alpha * clamp((DROWNED - a.sink) * 1.6f, 0, 1), r = HOLE_R * k; flat({a.x, .012f, a.z}, r * 1.35f, FX_BLOB, {.001f, .006f, .016f, 1}); flat({a.x, .03f, a.z}, r * 1.7f, FX_CRACK, V4{.6f, 1.1f, 1.5f, 0} * k, {9, a.x * 3 + a.z, 0, 0}); flat({a.x, .034f, a.z}, r, FX_RING, V4{.35f, .8f, 1.1f, 0} * k, {.07f, 0, 0, 0}); }
        if (a.ice > .02f) { const float k = clamp(a.ice / STILL, 0, 1), base = -std::max(0.f, a.sink - .55f);   /* it stands on the water, until everything goes down */
            for (int j = 0; j < CRYSTALS; j++) { const float an = j * 2 * PI / CRYSTALS + .35f, s1 = std::sin(an), c1 = std::cos(an); const bool front = c1 < -.25f; const float H = a.ice * (front ? .15f + .04f * (j % 3) : .34f + .08f * (j * 5 % 4)), R = CAGE * (1 + .25f * (j % 2)); const V3 o = right * (s1 * R) + fwd * (c1 * R);
                Fx e; e.c = V3{a.x, base + H, a.z} + o; e.u = right * (.15f + .035f * (j % 3)); e.v = front ? up * H + right * (s1 * .10f) : V3{o.x * .40f, H, o.z * .40f}; e.kind = FX_STONE; e.col = V4{.55f, 1.05f, 1.6f, front ? .55f : .88f} * a.alpha; e.par = {an, 0, 0, 0}; f.fx.push_back(e); }
            quad({a.x, base + .9f, a.z}, right * 1.5f, up * 1.5f, FX_GLOW, V4{.12f, .34f, .62f, 0} * (k * a.alpha)); f.lights.push_back({{a.x + fwd.x * -.8f, base + 1.1f, a.z + fwd.z * -.8f}, V3{.45f, 1.1f, 1.9f} * (k * a.alpha), 4.2f, 0, false});
            if (a.sheet == SH_MAD && k >= 1) { const float on = (int)(t * HZ) / BLINK & 1 ? .15f : 1.f; quad({a.x + right.x * .22f - fwd.x * .5f, .95f, a.z + right.z * .22f - fwd.z * .5f}, right * .34f, up * .34f, FX_GLOW, V4{2.4f, .22f, .10f, 0} * on); f.lights.push_back({{a.x - fwd.x * .7f, .9f, a.z - fwd.z * .7f}, V3{2.2f, .25f, .12f} * on, 2.8f, 0, false}); } } }   // his last button still rings in there
    if (fell >= 0) { const float u = clamp(fell / fellFor, 0, 1), y = FLAKE_TOP + (FLAKE_LOW - FLAKE_TOP) * u, sw = FLAKE_SWAYS * std::sin(t * 1.3f) * (1 - .8f * u), in = clamp(fell * 1.5f, 0, 1); const V3 c = fellAt + right * sw + V3{0, y, 0} - fwd * .75f;
        quad(c, right * .42f, up * .42f, FX_GLOW, V4{.40f, .62f, 1.05f, 0} * in);
        for (int k = 0; k < 3; k++) { const float an = t * .45f + k * PI / 3; const V3 along = right * std::cos(an) + up * std::sin(an), across = right * -std::sin(an) + up * std::cos(an); quad(c, across * FLAKE_FINE, along * FLAKE_BIG, FX_SHARD, V4{1.0f, 1.25f, 1.7f, 0} * in); for (int s = -1; s <= 1; s += 2) quad(c + along * (FLAKE_BIG * .55f * s), across * (FLAKE_BIG * .30f), along * (FLAKE_FINE * .55f), FX_SHARD, V4{.8f, 1.05f, 1.5f, 0} * in); }   // six arms, and a bar across each
        f.lights.push_back({c, V3{.45f, .75f, 1.3f} * in, 3.2f, 0, false}); }
    if (puppets) for (int q = 0; q < 2; q++) {
        const float s1 = q ? 1.f : -1.f, d = dropped[q], falls = d < 0 ? 0 : .5f * GIANT_G * d * d; if (falls > GIANT_GONE) continue; const float z = puppetZ(), y = GIANT_Y + HANGS * std::sin(t * 1.4f + q) - falls;
        Sprite s; s.sheet = q ? SH_GIANTB : SH_GIANTR; s.scale = GIANT_TALL; s.shadow = 0; s.glow = 1.6f; s.pos = {s1 * GIANT_X, y, z}; s.yaw = -s1 * .30f; int first = 0, n = 1; for (int i = 0; i < SHEETS[s.sheet].nclips; i++) if (!strcmp(SHEETS[s.sheet].clips[i].name, "reach")) { first = SHEETS[s.sheet].clips[i].first; n = SHEETS[s.sheet].clips[i].count; } s.anim = {(float)(first + (d < 0 ? std::min(2, n - 1) : n - 1)), 1, 1, 0}; s.loop = 0; f.sprites.push_back(s);
        if (falls < GIANT_TALL) f.lights.push_back({{s1 * GIANT_X * .72f, 3.6f - falls, z + 4}, q ? V3{3.6f, 1.9f, 1.8f} : V3{3.0f, 1.3f, 1.0f}, 12, .05f, false});
        const Actor* h = nullptr; for (const Actor& a : actors) if (a.sheet == (q ? SH_DOLLB : SH_DOLLR)) h = &a; if (!h || d > 1.2f) continue;
        for (int k = 0; k < 4; k++) { const V3 a{h->x + (k & 1 ? .26f : -.26f), 1.45f, h->z}, b{s1 * GIANT_X + (k - 1.5f) * 1.1f, y + 9.2f + falls + (d > 0 ? 6 * d : 0), z}; const V3 e = d < 0 ? b - a : (b - a) * std::max(0.f, 1 - d / 1.2f), m = a + e * .5f; quad(m, norm(cross(e, norm(f.eye - m))) * THREAD_W, e * .5f, FX_THREAD, THREAD * (d < 0 ? 1.f : 1 - d / 1.2f)); } } }
}  // namespace sol
