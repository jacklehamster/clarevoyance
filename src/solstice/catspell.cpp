// catspell.cpp — THE GAME OF THE CAT (the user's idea; docs/specs/the-cat.md): the player is Mochi, and Clare fights by herself. The rules, as plain deterministic state (World::cat).
//   {strike}   FIRE. It never comes out of the cat: it falls from the sky on the enemy he faces, or on the nearest one ahead of him, FIRE_FALLS ticks later
//   {dash}     he leaps, as Clare does
//   {bomb}     THE PUSH: whoever is near falls on their back, away from the cat. (It is what threw Clare away from Darius, in the other game.)
// He never raises a paw: he sits upright and his eyes twinkle.
// NOBODY MUST SUSPECT THE CAT. A spell has an EXCUSE when it can pass for Clare's own doing: she has struck a moment ago and it falls where she fights, or one of her bombs has just burst
// there. Without an excuse it is only noticed if somebody is looking his way. They look at him first (they turn their heads: `eyesOn`, that is all the player is told), then one of them comes for him.
// That one believes that the cat is the dangerous one: for as long as it lasts he is stepped with the cat in Clare's place (`asTheCat`), so whatever he can do to her he does to him.
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sol {
namespace {
const float WALKS = 5.0f / HZ, EASY = 1.35f, LEAP_V = 14.5f / HZ, LEAP_TOP = .85f, THROWN = 5.4f / HZ;        // how fast he goes, and with nobody to fight; a leap; how a blow throws him
const int   LEAP_T = 16, LEAP_REST = 14, CASTS_T = 16, HURT_LONG = 34, SPARED = 130;                         // ticks: a leap, before the next one; how long he sits there; on his back; how long nobody can touch him then
const float FIRE_FAR = 8.5f, FIRE_ASIDE = .35f, FIRE_BLIND = 3.2f, FIRE_WIDE = 1.15f;                         // how far he can make it fall; how much aside (cosine); with nobody there, so far ahead; how wide
const int   FIRE_FALLS = 38, FIRE_REST = 96, PUSH_REST = 170, PUSH_LONG = 13, PUSH_DOWN = 78;                // ticks: from his eyes to the ground; before the next one; the same for the push; how long they fly, how long they lie there
const float PUSH_WIDE = 3.0f, PUSH_V = .15f;
const float EXCUSED = 6, SEEN = 52, FADES = 7.5f / HZ, FULL = 100, AFTER = 30; const int  JUST_NOW = 55;     // suspicion: what a spell with an excuse costs, one without; how it fades; when somebody comes; what is left afterwards. How long a cut of hers is an excuse
const float SHE_FIGHTS = 3.3f, BLAST_NEAR = 2.6f, NOTICES = 11, FACING = .15f, CLOSE = 1.6f;                 // how near her the spell must fall; or her bomb; from how far they see him, and in front of them (cosine); nearer than that, always
const int   HUNTS = 300;                                                                                    // ticks: then they think of something else
const int   SHE_SEES = 30;                                                                                  // of a hundred blows that she could leap over
const float BODY = .24f, LEASH = 8.5f, GONE = 14;                                                          // how thick he is; he never goes farther from Clare; farther than that he is simply there again
float hyp(float a, float b) { return std::sqrt(a * a + b * b); }
void tell(std::vector<Ev>* ev, int a, float x, float z) { if (ev) ev->push_back({(uint8_t)EV_CAT, x, z, a}); }
bool lives(const Enemy& e) { return e.on && !e.lie && !e.friendly() && !e.nobody() && !e.knelt && e.st != E_DEAD && e.st != E_IDLE; }
bool heavy(const Enemy& e) { return e.kind >= K_HIRI && !small(e.kind); }
// Could this be Clare?
bool excuse(const World& w, float x, float z) {
    if (w.cat.since < JUST_NOW && hyp(w.p.x - x, w.p.z - z) < SHE_FIGHTS) return true;
    for (const Bomb& b : w.o) if (b.on && b.t < 12 && hyp(b.x - x, b.z - z) < BLAST_NEAR) return true; return false; }
bool watched(const World& w) {
    for (const Enemy& e : w.e) if (lives(e) && !e.dazed() && e.st != E_STUN) { const float dx = w.cat.x - e.x, dz = w.cat.z - e.z, d = std::max(.01f, hyp(dx, dz)); if (d < CLOSE || (d < NOTICES && (dx * e.dx + dz * e.dz) / d > FACING)) return true; } return false; }
void suspects(World& w, bool excused, bool seen, std::vector<Ev>* ev) {
    CatMe& c = w.cat; if (!excused && !seen) return; const float was = c.sus; c.sus += excused ? EXCUSED : SEEN; if (was < CAT_LOOKS && c.sus >= CAT_LOOKS) tell(ev, CE_LOOKS, c.x, c.z); if (c.sus < FULL || c.hunt > 0) return;
    int best = -1; float bd = 99; for (int i = 0; i < MAX_E; i++) if (const Enemy& e = w.e[i]; lives(e) && !e.dazed()) { const float d = hyp(e.x - c.x, e.z - c.z); if (d < bd) { bd = d; best = i; } }
    if (best < 0) { c.sus = FULL - 1; return; } c.sus = AFTER; c.hunter = (uint8_t)best; c.hunt = HUNTS; c.struck = 0; w.e[best].cd = std::min<int16_t>(w.e[best].cd, 10); tell(ev, CE_HUNTED, w.e[best].x, w.e[best].z); }
}  // namespace

float CatMe::height() const { if (st != CAT_LEAP) return 0; const float u = t / (float)LEAP_T; return u < 1 ? LEAP_TOP * 4 * u * (1 - u) : 0; }
bool eyesOn(const World& w, const Enemy& e) { return w.cat.on && lives(e) && (e.st == E_MOVE || e.st == E_ENTER) && !e.dazed() && (w.cat.sus >= CAT_LOOKS || (w.cat.hunt > 0 && &e == &w.e[w.cat.hunter])); }
bool hunts(const World& w, int i) { return w.cat.on && w.cat.hunt > 0 && w.cat.hunter == i; }
Player asTheCat(const World& w) { Player q; q.x = w.cat.x; q.z = w.cat.z; q.yaw = w.cat.yaw; q.vx = q.hx = w.cat.vx; q.vz = q.hz = w.cat.vz; q.dx = w.cat.dx; q.dz = w.cat.dz; q.hp = PLAYER_HP; if (w.cat.st == CAT_LEAP) q.st = P_DASH; return q; }

bool hurtCat(World& w, float fx, float fz, std::vector<Ev>* ev) {
    CatMe& c = w.cat; if (!c.on || w.truce || c.inv > 0) return false; if (c.st == CAT_LEAP) { tell(ev, CE_SLIPS, c.x, c.z); c.hunt = 0; return false; }
    float dx = c.x - fx, dz = c.z - fz, d = hyp(dx, dz); if (d < .01f) { dx = 0; dz = 1; d = 1; } c.st = CAT_HURT; c.t = 0; c.inv = SPARED; c.vx = dx / d * THROWN; c.vz = dz / d * THROWN; c.hunt = 0; c.sus = 0; c.lost++; tell(ev, CE_HURT, c.x, c.z); return true; }

void catBeside(World& w) { CatMe& c = w.cat; const float s = std::sin(w.p.yaw), k = std::cos(w.p.yaw); c.x = w.p.x - s * .5f + k * 1.1f; c.z = w.p.z - k * .5f - s * 1.1f; standIn(w.b, c.x, c.z); c.vx = c.vz = 0; c.yaw = w.p.yaw; c.dx = s; c.dz = k; c.st = CAT_FREE; c.t = 0; }

// What the fire does once it is there. To a creature, or to somebody great, it is worth one of her bombs; it kills soldiers, slowly.
void catFire(World& w, Haz& q, std::vector<Ev>* ev) {
    if (q.t < -26) { q.on = 0; return; } if (q.t) return; if (ev) ev->push_back({(uint8_t)EV_SLAM, q.x, q.z, H_FIRE}); bool any = false;
    for (Enemy& e : w.e) if (lives(e) && hyp(e.x - q.x, e.z - q.z) < q.r + (giant(e.kind) ? 1.2f : .3f)) { any = true; if (heavy(e)) bombFoe(w, e, q.x, q.z, ev); else { strikeFoe(w, e, 1, q.x, q.z, ev); if (e.st != E_DEAD && !fiery(e.kind)) { e.st = E_HURT; e.t = -20; } } }
    if (any || w.foes()) suspects(w, excuse(w, q.x, q.z), w.cat.saw, ev); }

void catStep(World& w, const Input& in, std::vector<Ev>* ev) {
    CatMe& c = w.cat; if (!c.on) return; c.t++; if (c.fire > 0) c.fire--; if (c.push > 0) c.push--; if (c.inv > 0) c.inv--; if (c.rest > 0) c.rest--; if (w.p.st == P_STRIKE) c.since = 0; else if (c.since < 999) c.since++; c.sus = std::max(0.f, c.sus - FADES);
    if (!w.foes()) { c.sus = 0; c.hunt = 0; }
    if (c.hunt > 0) { const Enemy& e = w.e[c.hunter]; c.hunt--; if (!lives(e) || e.dazed()) c.hunt = 0; else { if (e.st == E_STRIKE) c.struck = 1; if (c.struck && e.st == E_RECOVER) c.hunt = 0; } if (!c.hunt) tell(ev, CE_CALM, c.x, c.z); }
    // what the hunter has thrown at him
    for (Shot& q : w.s) if (q.on && c.last == q.from + 1 && hyp(q.x - c.x, q.z - c.z) < .30f + BODY && hurtCat(w, q.x - q.vx * 9, q.z - q.vz * 9, ev)) q.on = 0;
    for (const Haz& q : w.h) if (q.on && q.t == 0 && c.last == q.from + 1 && q.kind != H_EMBER && q.kind != H_RING && hyp(q.x - c.x, q.z - c.z) < q.r + BODY) hurtCat(w, q.x, q.z, ev);
    if (c.hunt > 0) { c.last = (uint8_t)(c.hunter + 1); c.lastT = 110; } else if (c.lastT > 0 && !--c.lastT) c.last = 0;
    if (c.shove > 0) { c.shove--; for (int i = 0; i < MAX_E; i++) if (c.shoved >> i & 1) { Enemy& e = w.e[i]; const float dx = e.x - c.px, dz = e.z - c.pz, d = std::max(.01f, hyp(dx, dz)); e.x += dx / d * PUSH_V; e.z += dz / d * PUSH_V; standIn(w.b, e.x, e.z); e.dx = -dx / d; e.dz = -dz / d; e.yaw = std::atan2(e.dx, e.dz); } }   // on their back: they face him as they fall
    const float m = hyp(in.mx, in.mz), mx = m > .01f ? in.mx / std::max(1.f, m) : 0, mz = m > .01f ? in.mz / std::max(1.f, m) : 0; const bool free = c.st == CAT_FREE;
    if (free && m > .1f) { c.dx = mx / m * std::max(1.f, m); c.dz = mz / m * std::max(1.f, m); const float q = hyp(c.dx, c.dz); c.dx /= q; c.dz /= q; c.yaw = std::atan2(c.dx, c.dz); }
    if (free && in.dash && !c.rest) { c.st = CAT_LEAP; c.t = 0; tell(ev, CE_LEAPS, c.x, c.z); }
    else if (free && in.strike && !c.fire && w.ally) {
        int best = -1; float bs = 99; for (int i = 0; i < MAX_E; i++) if (const Enemy& e = w.e[i]; lives(e)) { const float dx = e.x - c.x, dz = e.z - c.z, d = std::max(.01f, hyp(dx, dz)), f = (dx * c.dx + dz * c.dz) / d; if (d > FIRE_FAR || f < FIRE_ASIDE) continue; const float s = d - 3 * f; if (s < bs) { bs = s; best = i; } }
        float x = c.x + c.dx * FIRE_BLIND, z = c.z + c.dz * FIRE_BLIND; if (best >= 0) { x = w.e[best].x; z = w.e[best].z; } for (Haz& q : w.h) if (!q.on) { q = Haz(); q.on = 1; q.x = x; q.z = z; q.r = FIRE_WIDE; q.t = FIRE_FALLS; q.kind = H_FIRE; q.from = FROM_CAT; break; }
        c.st = CAT_CASTS; c.spell = 1; c.t = 0; c.fire = FIRE_REST; c.saw = watched(w); tell(ev, CE_FIRE, x, z); }
    else if (free && in.bomb && !c.push && w.ally) {
        c.st = CAT_CASTS; c.spell = 2; c.t = 0; c.push = PUSH_REST; c.px = c.x; c.pz = c.z; c.shoved = 0; bool any = false, good = false; const bool seen = watched(w); tell(ev, CE_PUSH, c.x, c.z);
        for (int i = 0; i < MAX_E; i++) if (Enemy& e = w.e[i]; lives(e) && hyp(e.x - c.x, e.z - c.z) < PUSH_WIDE + (giant(e.kind) ? 1.f : 0)) { any = true; good |= excuse(w, e.x, e.z); if (giant(e.kind) || e.swings() || w.grand) continue; if (heavy(e)) { if (e.st == E_WIND) { e.st = E_RECOVER; e.t = 0; } continue; } e.st = E_HURT; e.t = -PUSH_DOWN; c.shoved |= 1u << i; }
        c.shove = PUSH_LONG; if (any) suspects(w, good, seen, ev); }
    if (c.st == CAT_FREE) { const float sp = WALKS * (w.foes() ? 1 : EASY); c.vx += (mx * sp - c.vx) * .3f; c.vz += (mz * sp - c.vz) * .3f; }
    else if (c.st == CAT_LEAP) { c.vx = c.dx * LEAP_V; c.vz = c.dz * LEAP_V; if (c.t >= LEAP_T) { c.st = CAT_FREE; c.t = 0; c.rest = LEAP_REST; c.vx *= .35f; c.vz *= .35f; } }
    else if (c.st == CAT_CASTS) { c.vx = c.vz = 0; if (c.t >= CASTS_T) { c.st = CAT_FREE; c.t = 0; } }
    else { c.vx *= .88f; c.vz *= .88f; if (c.t >= HURT_LONG) { c.st = CAT_FREE; c.t = 0; } }
    c.x += c.vx; c.z += c.vz; if (c.st != CAT_LEAP && !(w.b.nLava && laneDist(w.b.lava, w.b.nLava, c.x, c.z) < 0)) standIn(w.b, c.x, c.z);   // lava does nothing to him: his prints are in that rock (chapter 3)
    const float dx = c.x - w.p.x, dz = c.z - w.p.z, d = hyp(dx, dz); if (d > GONE) catBeside(w); else if (d > LEASH && c.st != CAT_LEAP) { c.x = w.p.x + dx / d * LEASH; c.z = w.p.z + dz / d * LEASH; } }

// Clare, when nobody plays her. She misses some of what is coming, so that she needs somebody.
Input clareAlone(World& w, const Vision& v) {
    Input in = botPlay(w, v); CatMe& c = w.cat; if (in.dash && !c.leapt) c.saw2 = (int)(((uint32_t)(w.tick / 7 + 11) * 2654435761u >> 16) % 100) < SHE_SEES; c.leapt = in.dash; return in.dash && !c.saw2 ? mashPlay(w) : in; }

// The robot that plays him in the tests: he stays behind Clare, helps when nobody can tell, and leaps when somebody comes for him.
Input catPlay(const World& w) {
    Input in; const CatMe& c = w.cat; const Enemy* near = nullptr; float bd = 99; for (const Enemy& e : w.e) if (lives(e)) { const float d = hyp(e.x - c.x, e.z - c.z); if (d < bd) { bd = d; near = &e; } }
    float gx = w.p.x - w.p.dx * 1.6f + w.p.dz * .8f, gz = w.p.z - w.p.dz * 1.6f - w.p.dx * .8f; if (near && c.hunt > 0) { const Enemy& e = w.e[c.hunter]; if ((e.st == E_STRIKE || (e.st == E_WIND && e.t > phaseLen(e) - 8)) && hyp(e.x - c.x, e.z - c.z) < 5) { in.dash = true; const float d = std::max(.1f, hyp(e.x - c.x, e.z - c.z)); in.mx = (e.z - c.z) / d; in.mz = -(e.x - c.x) / d; return in; } }
    const float dx = gx - c.x, dz = gz - c.z, d = hyp(dx, dz); if (d > .8f) { in.mx = dx / d; in.mz = dz / d; } if (!near) return in;
    if (c.since < 20 && hyp(near->x - w.p.x, near->z - w.p.z) < 2.6f && !near->dazed()) { const float q = std::max(.1f, hyp(near->x - c.x, near->z - c.z)); if (!c.push && bd < PUSH_WIDE - .3f) in.bomb = true; else if (!c.fire && bd < FIRE_FAR - 1) { in.mx = (near->x - c.x) / q * .3f; in.mz = (near->z - c.z) / q * .3f; in.strike = true; } } return in; }
}  // namespace sol
