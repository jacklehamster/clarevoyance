// test_solstice.cpp — the fight of Clarevoyance: Solstice (src/solstice/sim).
// The two promises the whole game stands on: the same inputs give the same
// fight, and what the Sight shows is what happens if Clare does nothing.
#include "test_harness.h"

#include "../src/solstice/prompts.h"
#include "../src/solstice/sim.h"
#include "../src/solstice/stuck.h"
#include "../src/solstice/between.h"
#include "../src/solstice/fit.h"
#include "../src/solstice/sets.h"
#include "../src/solstice/face_index.h"
#include "../src/stage/songs.h"
#include "../src/stage/midi.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <algorithm>
#include <string>
#include <vector>

using namespace sol;

namespace {

World arena(uint32_t seed) {
    World w;
    std::memset(static_cast<void*>(&w), 0, sizeof w);   // no stray padding: worlds are compared byte by byte
    w = World();
    w.rng = seed;
    w.sightOk = 1;
    w.p.z = 4;
    w.spawn(K_GUARD, -3, -3);
    w.spawn(K_LANCER, 3, -4);
    w.spawn(K_ARCHER, 0, -6);
    return w;
}

Input scripted(int i) {
    Input in;
    in.mx = std::sin(i * 0.05f);
    in.mz = std::cos(i * 0.031f);
    in.strike = i % 41 == 7;
    in.dash = i % 97 == 50;
    in.bomb = i % 130 == 20;
    return in;
}

bool sameFight(const World& a, const World& b) {
    if (a.rng != b.rng || a.p.hp != b.p.hp || a.p.x != b.p.x || a.p.z != b.p.z) return false;
    for (int i = 0; i < MAX_E; i++)
        if (a.e[i].x != b.e[i].x || a.e[i].z != b.e[i].z || a.e[i].st != b.e[i].st || a.e[i].hp != b.e[i].hp) return false;
    return true;
}

void replay() {
    for (uint32_t seed = 1; seed <= 6; seed++) {
        World a = arena(seed), b = arena(seed);
        Vision v;
        for (int i = 0; i < 1500; i++) {
            a.step(scripted(i), nullptr);
            foresee(b, v, true);                        // looking ahead must not disturb the present
            b.step(scripted(i), nullptr);
        }
        CHECK(sameFight(a, b));
    }
}

void visionsComeTrue() {
    int checked = 0;
    for (uint32_t seed = 1; seed <= 8; seed++) {
        World w = arena(seed);
        for (int i = 0; i < 90; i++) w.step(Input(), nullptr);
        w.p.vx = w.p.vz = 0;
        Vision v;
        foresee(w, v, false);
        for (int i = 0; i < HORIZON; i++) w.step(Input(), nullptr);
        for (int q = 0; q < v.n; q++) {
            if (v.when[q] != HORIZON) continue;
            for (int i = 0; i < MAX_E; i++) {
                if (!w.e[i].on) continue;
                checked++;
                CHECK(std::fabs(v.at[q].e[i].x - w.e[i].x) < 1e-4f && std::fabs(v.at[q].e[i].z - w.e[i].z) < 1e-4f);
            }
        }
    }
    CHECK(checked > 0);
}

// A dummy: a guard who stands still in front of Clare.
World dummy(float z) {
    World w;
    w.p.x = 0; w.p.z = 0; w.p.dx = 0; w.p.dz = -1; w.p.yaw = 3.14159f;
    w.spawn(K_GUARD, 0, z, 9)->st = E_IDLE;
    return w;
}

// The sword hits the one she sees, at once.
void theSwordIsNow() {
    World w = dummy(-1.1f);
    const int hp = w.e[0].hp;
    Input hit; hit.strike = true;
    w.step(hit, nullptr);
    int landed = -1;
    for (int i = 1; i < HORIZON && landed < 0; i++) { w.step(Input(), nullptr); if (w.e[0].hp < hp) landed = i; }
    CHECK(landed >= 0 && landed <= CUT_T + 2);
}

// The bomb stuns whoever stands there one second later, and nobody before. It opens, the sword finishes: nobody dies of it.
void theBombIsLate() {
    World w = dummy(-3.0f);
    const int hp = w.e[0].hp;
    std::vector<Ev> ev;
    Input in; in.bomb = true;
    w.step(in, &ev);
    int landed = -1, burst = -1;
    for (int i = 1; i < HORIZON * 2; i++) {
        ev.clear(); w.step(Input(), &ev);
        for (const Ev& x : ev) if (x.k == EV_BURST && burst < 0) burst = i;
        if (w.e[0].dazed() && landed < 0) landed = i;
    }
    CHECK(burst >= HORIZON - 2 && burst <= HORIZON + 2);
    CHECK(landed == burst && w.e[0].hp == hp);
    { World k; k.p.z = 4; k.spawn(K_GUARD, 0, 0); int asleep = 0; for (int i = 0; i < 30 * HZ; i++) { k.p.hp = PLAYER_HP; for (Bomb& q : k.o) if (!q.on && i % 20 == 0) { q = Bomb(); q.on = 1; q.x = k.e[0].x; q.z = k.e[0].z; q.t = 1; break; } k.step(Input(), nullptr); asleep += k.e[0].dazed(); } CHECK(k.foes() == 1 && k.e[0].hp == k.e[0].hpMax); CHECK(asleep > 20 * HZ); }
    { World k; k.b.round = 9; k.p.z = 4; k.spawn(K_KING, 0, -4); int asleep = 0, up = 0; for (int i = 0; i < 30 * HZ; i++) { k.p.hp = PLAYER_HP; if (i % 20 == 0) for (Bomb& q : k.o) if (!q.on) { q = Bomb(); q.on = 1; q.x = k.e[0].x; q.z = k.e[0].z; q.t = 1; break; } k.step(Input(), nullptr); asleep += k.e[0].dazed(); up += k.e[0].st == E_WIND; } CHECK(k.e[0].hp == k.e[0].hpMax); CHECK(asleep > 5 * HZ && asleep < 15 * HZ); CHECK(up > 2 * HZ); }   // a great one cannot be kept asleep
}

// Thrown at a man who walks away, it goes to his ghost and still catches him.
void theBombFindsTheGhost() {
    int hit = 0, thrown = 0;
    for (int seed = 1; seed <= 12; seed++) {
        World w; w.rng = (uint32_t)seed; w.p.z = 4; w.p.dz = -1; w.p.yaw = 3.14159f; w.sightOk = 1;
        w.spawn(K_GUARD, (seed % 5) - 2.0f, -2.0f, 9);
        for (int i = 0; i < 30 + seed * 3; i++) w.step(Input(), nullptr);
        Input in; in.bomb = true;
        w.step(in, nullptr); thrown++;
        for (int i = 0; i < HORIZON + 3; i++) w.step(Input(), nullptr);
        hit += w.e[0].dazed();
    }
    std::printf("solstice: %d bombs thrown at a ghost, %d hit the man\n", thrown, hit);
    CHECK(hit >= 10);
}

// A guard one lunge away, already winding up: his blow is on its way.
World duel(int foeHp) {
    World w;
    w.p.x = 0; w.p.z = 0; w.p.dx = 0; w.p.dz = -1; w.p.yaw = 3.14159f;
    Enemy* e = w.spawn(K_GUARD, 0, -2.0f, foeHp);
    e->st = E_WIND; e->t = 0; e->dx = 0; e->dz = 1; e->yaw = 0;
    return w;
}

void theRushGoesThrough() {
    World stand = duel(9), rush = duel(9);
    bool rushed = false, slipped = false;
    std::vector<Ev> ev;
    for (int i = 0; i < 70; i++) {
        stand.step(Input(), nullptr);
        Input in; in.mz = -1;
        if (!rushed && rush.e[0].st == E_STRIKE) in.dash = rushed = true; else in.mz = 0;
        ev.clear();
        rush.step(in, &ev);
        for (const Ev& x : ev) slipped |= x.k == EV_SLIP;
    }
    CHECK(stand.p.hp == PLAYER_HP - 1);                 // standing still, the blow lands
    CHECK(rushed && slipped && rush.p.hp == PLAYER_HP); // rushing through it, it does not
    CHECK(rush.p.edge > 0);                             // and the next cut is sharp
}

// How one kind of player does against a given crowd: fights won out of `n`, and blows taken.
struct Score { int won = 0, hurts = 0, dealt = 0; };
template <class Crowd> Score fights(int n, bool reads, Crowd crowd, int secs = 60) {
    Score s;
    for (int seed = 1; seed <= n; seed++) {
        World w;
        w.rng = (uint32_t)seed; w.p.z = 1 + seed * .3f; w.p.x = (seed % 5) * .8f - 1.6f; w.sightOk = 1;
        crowd(w);
        Vision v;
        for (int i = 0; i < secs * HZ && w.foes() && w.p.st != P_DEAD; i++) {
            foresee(w, v, false);
            w.step(reads ? botPlay(w, v) : mashPlay(w), nullptr);
        }
        s.won += !w.foes(); s.hurts += w.hurtsTaken; s.dealt += w.cutsHit;
    }
    return s;
}

// Hammering the sword gets through soldiers, but it costs blood. A brute with archers behind him asks for more.
void hammeringCosts() {
    auto soldiers = [](World& w) { w.spawn(K_GUARD, -4, -3); w.spawn(K_GUARD, 4, -3); w.spawn(K_GUARD, -2, -5); w.spawn(K_GUARD, 2, -5); w.spawn(K_LANCER, 0, -7); };
    auto brute = [](World& w) { w.spawn(K_BRUTE, 0, -3); w.spawn(K_ARCHER, -5, -6); w.spawn(K_ARCHER, 5, -6); };
    Score hs = fights(12, false, soldiers), rs = fights(12, true, soldiers), hb = fights(12, false, brute), rb = fights(12, true, brute);
    std::printf("solstice: 12 fights, hammering / reading. soldiers: %d / %d won, %d / %d blows taken. brute and archers: %d / %d won\n", hs.won, rs.won, hs.hurts, rs.hurts, hb.won, rb.won);
    // The same five, better trained as the story goes: hammering costs more and more, reading still wins.
    Score hd[3], rd[3]; for (int k = 0; k < 3; k++) { auto troop = [&](World& w) { soldiers(w); for (Enemy& e : w.e) if (e.on) train(e, k); }; hd[k] = fights(12, false, troop); rd[k] = fights(12, true, troop); std::printf("solstice: soldiers drilled %d, hammering / reading: %d / %d won, %d / %d blows taken\n", k, hd[k].won, rd[k].won, hd[k].hurts, rd[k].hurts); }
    CHECK(rd[1].won >= 11 && rd[2].won >= 11); CHECK(hd[2].hurts > hd[0].hurts && hd[2].won < 12);
    CHECK(rs.won == 12);
    CHECK(hs.hurts >= 12 && rs.hurts * 4 <= hs.hurts);
    CHECK(rb.won >= 11);
    CHECK(hb.won <= 8);
}

// The great ones cannot be hammered down: one plain cut, and they guard.
void theGreatOnesAreRead() {
    auto king = [](World& w) { w.b.round = 9; w.canBomb = w.canDash = 1; w.spawn(K_KING, 0, -4, 54); };
    auto friendOfOld = [](World& w) { w.b.round = 9; w.canBomb = w.canDash = 1; w.lies = 2; w.spawn(K_AMBLICO, 0, -4, 36); };
    Score hk = fights(12, false, king), rk = fights(12, true, king, 180), ha = fights(12, false, friendOfOld), ra = fights(12, true, friendOfOld, 180);
    std::printf("solstice: 12 duels, hammering / reading. King: %d / %d won. Amblico: %d / %d won\n", hk.won, rk.won, ha.won, ra.won);
    CHECK(hk.won == 0 && rk.won >= 7);   // twelve duels, and another libm plays twelve others: leave room
    CHECK(ha.won == 0 && ra.won >= 7);
}

// The three diamonds. In a hurry or not, no cut is ever stopped; whoever strikes three times in a row and then once more throws the great one to the ground, and pays for it: they get up casting. The machine alone stays on her feet.
void theBigOneFellsThem() {
    enum { CALM, HASTY }; for (int kind : {(int)K_AMBLICO, (int)K_KING, (int)K_DESIRIS, (int)K_CAPT, (int)K_DOLLR, (int)K_SEAM}) { int lost[2] = {0, 0}, stopped[2] = {0, 0}, fell[2] = {0, 0}, cast = 0, touched = 0; const int LIFE = 2000;
        for (int how = 0; how < 2; how++) { World w; w.b.round = 9; w.p.z = 4; w.spawn(kind, 0, kind == K_SEAM ? -5.6f : -3, LIFE); if (kind == K_DOLLR) { w.spawn(K_DOLLB, 1.5f, -3); w.bossHp = w.bossMax = LIFE; } auto life = [&] { return kind == K_DOLLR ? w.bossHp : w.e[0].hp; };
            for (int i = 0; i < 60 * HZ; i++) { w.p.hp = PLAYER_HP; w.p.inv = 9; const Enemy& e = w.e[0]; w.p.x = e.x; w.p.z = e.z + .9f; w.p.dx = 0; w.p.dz = -1; if (w.p.st != P_STRIKE) w.p.st = P_FREE; w.p.meter = 0; Input q; q.strike = how == HASTY ? i % 4 == 0 : i % 60 == 0; const bool down = w.fellT > 0; const int hp = life(); std::vector<Ev> ev; w.step(q, &ev); touched += down && life() != hp;
                for (const Ev& v : ev) { fell[how] += v.k == EV_FELL; if (!w.grand) stopped[how] += (v.k == EV_CLINK || v.k == EV_CLANG) && v.a != 99; } if (down && !w.fellT) cast += w.grand || w.e[0].fear; }
            lost[how] = LIFE - life(); }
        std::printf("solstice: one minute of cuts at %d: calm %d go in, %d stopped, %d big ones; in a hurry %d go in, %d stopped, %d big ones, %d answered\n", kind, lost[CALM], stopped[CALM], fell[CALM], lost[HASTY], stopped[HASTY], fell[HASTY], cast);
        CHECK(stopped[CALM] == 0 && lost[CALM] > 20 && fell[CALM] == 0); CHECK((stopped[HASTY] == 0 || kind == K_CAPT /* while he hangs from his chain */) && fell[HASTY] >= 2 && touched == 0); CHECK(kind == K_SEAM ? !cast : cast >= fell[HASTY] - 1); }
    // Three, then a moment, then the last one: it waits for her, but not for ever.
    for (int late : {40, 120, 200}) { World w; w.b.round = 9; w.p.z = -2.1f; w.p.dx = 0; w.p.dz = -1; w.spawn(K_AMBLICO, 0, -3, 90); w.p.drawn = 1; w.row = ROW_MOST; w.breath = FULL_T; bool fell = false; for (int i = 0; i < late + 20; i++) { w.p.inv = 9; w.p.x = w.e[0].x; w.p.z = w.e[0].z + .9f; w.p.dx = 0; w.p.dz = -1; Input q; q.strike = i == late; std::vector<Ev> ev; w.step(q, &ev); for (const Ev& v : ev) fell |= v.k == EV_FELL; } CHECK(fell == (late < FULL_T)); } }

// One blow of the King in three bends. It must end where the ghost of its lane ends, and somebody in the way of the bend is hit, somebody inside it is not.
void theKingsBlowBends() {
    int seen = 0, sides[2] = {0, 0}; float off = 0, bow = 0; World w; w.b.round = 12; w.p.z = 4; w.spawn(K_KING, 0, 0, 200); Vision v; std::vector<Blow> lane; float x0 = 0, z0 = 0, yaw = 0, far = 0;
    for (int i = 0; i < 90 * HZ; i++) { w.p.hp = PLAYER_HP; w.p.inv = 9; w.p.x = 0; w.p.z = 4; const int st = w.e[0].st; foresee(w, v, false); if (st == E_WIND && w.e[0].arc && v.blows.size() > 1) lane = v.blows; w.step(Input(), nullptr); const Enemy& e = w.e[0];
        if (st == E_WIND && e.st == E_STRIKE && e.arc) { x0 = e.x; z0 = e.z; yaw = e.yaw; far = 0; sides[e.arc > 0]++; } if (e.arc && e.st == E_STRIKE) far = std::fmax(far, std::fabs((e.x - x0) * std::cos(yaw) - (e.z - z0) * std::sin(yaw)));
        if (st == E_STRIKE && e.st == E_RECOVER && e.arc && !lane.empty()) { const Blow& b = lane.back(); const float L = b.len - .6f; off = std::fmax(off, std::hypot(b.x + std::sin(b.yaw) * L - e.x, b.z + std::cos(b.yaw) * L - e.z)); bow = std::fmax(bow, far); seen++; lane.clear(); } }
    std::printf("solstice: %d blows of the King bent (%d to one side, %d to the other), %.2f m out of the straight line, ending %.2f m from the ghost at most\n", seen, sides[0], sides[1], bow, off); CHECK(seen > 5 && sides[0] && sides[1]); CHECK(bow > 1.2f && off < .35f); }

// Three ways are shown; he takes the one she is in when he chooses, and once he has chosen he does not change his mind.
// The one who plays on the television of the hifi shop (relay.cpp) never beats Desiris, however long he hammers, and though he hits her.
void nobodyIsBeatenOnTelevision() {
    int low = 99; for (int kind : {(int)K_DESIRIS, (int)K_CAPT}) for (uint32_t gifts : {0u, 1u << GF_FORCE | 1u << GF_FIRST}) { World w; w.rng = 7919; w.b.round = 7.4f; w.canStrike = w.canBomb = w.canDash = 1; w.p.z = 2; w.p.gifts = gifts; w.least = 15; w.spawn(kind, 0, -1, 36); int had = 36; for (int i = 0; i < 120 * HZ; i++) { w.p.hp = PLAYER_HP; w.step(mashPlay(w), nullptr); CHECK(w.e[0].on && w.e[0].hp >= 15); had = std::min<int>(had, w.e[0].hp); } low = std::min(low, had); CHECK(had < 36); }
    std::printf("solstice: on television the great ones never have less than %d\n", low); }

void theKingShowsThreeBlows() {
    int seen = 0, lured = 0, side[3] = {0, 0, 0}, hurt = 0;
    for (int seed = 1; seed <= 6; seed++) { World w; w.rng = seed * 7919; w.b.round = 12; w.p.z = 3; w.spawn(K_KING, 0, 0, 200); Vision v; float to = 0; bool open = false, chosen = false;
        for (int i = 0; i < 60 * HZ; i++) { Enemy& e = w.e[0]; w.p.hp = PLAYER_HP; if (e.st != E_WIND || !e.fork) { e.x = e.z = 0; w.p.x = 0; w.p.z = 3; } foresee(w, v, false); int three = 0; for (const Blow& b : v.blows) three += (b.kind & 64) != 0;
            if (e.fork == 1 && e.st == E_WIND) { const int q = seen % 3 - 1; const float a = e.arcYaw + q * FORK_A; w.p.x = e.x + std::sin(a) * 3; w.p.z = e.z + std::cos(a) * 3; open |= three == 3; CHECK(three == 0 || three == 3); }
            if (e.fork == 2 && e.st == E_WIND) { if (!chosen) { chosen = true; to = e.yaw; const int q = seen % 3 - 1; lured += std::fabs(std::remainder(to - e.arcYaw - q * FORK_A, 6.2831853f)) < .01f; side[q + 1]++; } CHECK(three == 0 && e.yaw == to); w.p.x = e.x + std::cos(to) * 2.2f; w.p.z = e.z - std::sin(to) * 2.2f; }
            const int had = w.hurtsTaken; w.step(Input(), nullptr); if (chosen && w.e[0].st == E_STRIKE) hurt += w.hurtsTaken - had; if (chosen && w.e[0].st == E_RECOVER) { CHECK(open); seen++; chosen = open = false; } } }
    std::printf("solstice: the King showed three blows %d times, and took the one she was in %d times (%d, %d, %d); beside it she was touched %d times\n", seen, lured, side[0], side[1], side[2], hurt); CHECK(seen >= 9 && lured == seen && side[0] && side[1] && side[2] && !hurt); }

// The Captain (chapter 2): carried off by his dragon he comes down exactly where the ghost said, whatever Clare does, and a bomb thrown there finds him.
void theCaptainComesDownWhereSheSaw() {
    auto capt = [](World& w) { w.b.round = 7.4f; w.canBomb = w.canDash = 1; w.p.z = 3.5f; w.spawn(K_CAPT, 0, -3, 42); }; Score h = fights(12, false, capt), r = fights(12, true, capt, 150);
    int swung = 0, there = 0, caught = 0, lines = 0, leapt = 0, swept = 0; for (int seed = 1; seed <= 12; seed++) { World w; w.rng = seed * 7919; capt(w); Vision v; float sx = 0, sz = 0; bool said = false; for (int i = 0; i < 90 * HZ && w.foes() && w.p.st != P_DEAD; i++) { const Enemy was = w.e[0]; w.p.hp = PLAYER_HP; std::vector<Ev> ev; foresee(w, v, false); if (was.swings() && v.at[0].e[0].st == E_RECOVER && !said) { said = true; sx = v.at[0].e[0].x; sz = v.at[0].e[0].z; }
            const int slip = w.p.slipT; w.step(botPlay(w, v), &ev); const Enemy& e = w.e[0]; if (was.st == E_WIND && was.atk == 1 && e.st == E_STRIKE) { swung++; there += said && std::hypot(e.x - sx, e.z - sz) < .05f; said = false; } if (w.fellT) said = false; if (was.swings()) CHECK(e.hp == was.hp); caught += was.atk == 1 && was.st != E_STUN && e.st == E_STUN; swept += was.st == E_WIND && was.atk == 2 && e.st == E_STRIKE; leapt += e.atk == 2 && e.st == E_STRIKE && !slip && w.p.slipT; for (const Ev& q : ev) lines += q.k == EV_SHOOT; } }
    std::printf("solstice: 12 duels with the Captain: hammering wins %d, reading wins %d (%d blows taken); he swung %d times, %d where she had seen him, %d onto a bomb; the chain swept %d times, she leapt over it %d times; %d lines of fire\n", h.won, r.won, r.hurts, swung, there, caught, swept, leapt, lines);
    CHECK(h.won <= 2 && r.won >= 11); CHECK(swung > 12 && there == swung && caught > 0); CHECK(swept > 6 && leapt > 2 && lines > 6); }

// Hiri cannot be touched; the two who strike for her can, once one looks where the blows fall.
void nobodyTouchesHiri() {
    auto hands = [](World& w) { w.b.round = 9; w.p.z = 0; w.spawn(K_HIRI, 0, -3); w.spawn(K_HELPER, -3, -3)->var = 0; w.spawn(K_HELPER, 3, -3)->var = 1; };
    int won[2] = {0, 0}, hurts[2] = {0, 0}, leaps = 0; float nearest = 99;
    for (int reads = 0; reads < 2; reads++) for (int seed = 1; seed <= 12; seed++) { World w; w.rng = seed * 7919; hands(w); Vision v;
        for (int i = 0; i < 90 * HZ && w.foes() > 1 && w.p.st != P_DEAD; i++) { std::vector<Ev> ev; foresee(w, v, false); w.step(reads ? botPlay(w, v) : mashPlay(w), &ev);
            for (const Blow& b : v.blows) CHECK(w.e[b.who].kind != K_HELPER);                    // the ghosts never tell where they come from
            for (const Ev& q : ev) if (q.k == EV_EVADE && q.a == -K_HIRI) { leaps++; nearest = std::fmin(nearest, std::hypot(q.x - w.p.x, q.z - w.p.z)); }
            if (w.foes() > 1) CHECK(w.e[0].hp == w.e[0].hpMax); }
        won[reads] += w.foes() <= 1; hurts[reads] += w.hurtsTaken; }
    std::printf("solstice: 12 duels with Hiri: chasing her wins %d, watching the blows wins %d (%d blows taken); she leapt %d times, never nearer than %.1f m\n", won[0], won[1], hurts[1], leaps, nearest);
    CHECK(won[0] <= 2); CHECK(won[1] >= 11); CHECK(leaps > 12); CHECK(nearest > 2.5f);
}

// Desiris wears ice and the Doctor is always behind another machine: she is open only while she catches her breath, he only while his machine sits; or after a bomb.
void theWitchAndTheDoctor() {
    for (int kind : {(int)K_DESIRIS, (int)K_MAD}) { int won[2] = {0, 0}, hurts[2] = {0, 0}; float secs[2] = {0, 0};
        for (int reads = 0; reads < 2; reads++) for (int seed = 1; seed <= 36; seed++) { World w; w.rng = seed * 7919; w.b.round = 9; w.p.z = 3 + seed * .15f; w.p.x = (seed * 7 % 12 - 6) * .16f; /* neither rolls a die before the first blow: without this, twelve times the same duel */ w.mercy = kind == K_DESIRIS; w.spawn(kind, 0, -4, kind == K_DESIRIS ? 36 : 0); if (kind == K_MAD) w.join(-4, -2); Vision v; int i = 0;
            for (; i < 240 * HZ && w.foes() && !w.truce && w.p.st != P_DEAD; i++) { std::vector<Ev> ev; int hp = w.e[0].hp; foresee(w, v, false); w.step(reads ? botPlay(w, v) : mashPlay(w), &ev); const bool high = w.e[0].aloft(); if (kind == K_MAD && w.e[0].hp < hp) CHECK(!high || w.e[0].st == E_STUN); }   // high on his machine nothing reaches the Doctor
            won[reads] += !w.foes() || w.truce; if (kind == K_DESIRIS && w.truce) CHECK(w.e[0].hp == 1 && w.e[0].st == E_STUN); hurts[reads] += w.hurtsTaken; secs[reads] += i / (float)HZ / 36; }
        std::printf("solstice: 36 duels with %s: hammering wins %d (%.0f s), reading wins %d (%.0f s, %d blows taken)\n", kind == K_MAD ? "Dr. Mad" : "Desiris", won[0], secs[0], won[1], secs[1], hurts[1]);
        CHECK(won[0] <= (kind == K_DESIRIS ? 0 : 9)); CHECK(won[1] >= (kind == K_DESIRIS ? 3 : 27)); }   /* out of 120, whoever reads wins 98 against the Doctor since her ice holds longer (it was 110) */   // she is meant to be very hard: the user went through her without a single thread
}

// The machine of Dr. Mad strolls about on its long legs, and nothing reaches him there; it sits down each time he casts, whatever Clare does. Struck, it strides straight away from her and does not look where:
// whoever drives it onto the frost of Desiris has him, with the sword alone.
void theDoctorIsDrivenIntoTheCold() {
    { World w; w.b.round = 8; w.p.z = 4; w.spawn(K_MAD, 0, -3); w.join(-4, -2); int sits = 0, high = 0, tried = 0; bool was = false; for (int i = 0; i < 60 * HZ; i++) { w.p.hp = PLAYER_HP; std::vector<Ev> ev; w.step(Input(), &ev); const Enemy& m = w.e[0]; const bool up = m.aloft(); high += up; sits += was && !up; was = up; if (m.st == E_WIND && m.t > STAND_T) CHECK(!up); if (up) { World f = w; for (int k = 0; k < MAX_E; k++) if (!f.e[k].friendly()) f.p.x = m.x + 1.2f, f.p.z = m.z; Input in; in.mx = -.3f; in.strike = true; const int hp = m.hp; for (int k = 0; k < 6; k++) { f.step(in, nullptr); if (!f.e[0].aloft()) break; CHECK(f.e[0].hp == hp); } } for (const Ev& e : ev) tried += e.k == EV_SPAR && up; }
        std::printf("solstice: in a minute the machine sits %d times and walks %d s; Desiris strikes at it %d times up there\n", sits, high / HZ, tried); CHECK(sits >= 12 && high > 15 * HZ && tried >= 8);
      World u; u.b.round = 8; u.spawn(K_MAD, 0, -3); int down = 0; for (int i = 0; i < 20 * HZ; i++) { u.p.hp = PLAYER_HP; u.p.inv = 99; u.p.st = P_FREE; u.p.x = u.e[0].x; u.p.z = u.e[0].z; const bool up = u.e[0].aloft(); u.step(Input(), nullptr); down += up && !u.e[0].aloft(); } CHECK(down >= 3); }   // whoever stays under its belly does not keep it from sitting down
    int driven = 0; for (int seed = 1; seed <= 12; seed++) { World w; w.rng = seed * 7919; w.b.round = 9; w.p.z = 4; w.spawn(K_MAD, 0, -3); w.join(-4, -2); bool got = false;
        for (int i = 0; i < 60 * HZ && !got; i++) { w.p.hp = PLAYER_HP; const Enemy& m = w.e[0]; const Haz* c = nullptr; for (const Haz& h : w.h) if (h.on && h.kind == H_FROST) c = &h; Input in; float gx = m.x, gz = m.z; if (c) { float dx = m.x - c->x, dz = m.z - c->z, d = std::max(.1f, std::hypot(dx, dz)); gx += dx / d * 1.3f; gz += dz / d * 1.3f; } float dx = gx - w.p.x, dz = gz - w.p.z, d = std::hypot(dx, dz); if (d > .2f) { in.mx = dx / d; in.mz = dz / d; }
            if (c && c->t < 0 && d < .5f) { float ex = m.x - w.p.x, ez = m.z - w.p.z, q = std::hypot(ex, ez); in.mx = ex / q; in.mz = ez / q; in.strike = true; } const int hp = m.hp, st = m.st; w.step(in, nullptr); if (st != E_STUN) CHECK(w.e[0].hp >= hp - 2); got = w.e[0].st == E_STUN; } driven += got; }
    std::printf("solstice: the Doctor, driven into the frost: %d of 12\n", driven); CHECK(driven >= 10);
    // The wave that breaks the ice: Desiris answers it with one of her own, which holds Clare and wounds nobody; and one in three throws her on her back. His comes first, wherever Clare stands; two leaps, and neither touches her.
    int thrown = 0, answers = 0, both = 0, held = 0, wounds = 0, over = 0, rattled = 0, cut = 0; for (int seed = 1; seed <= 12; seed++) for (int leaps = 0; leaps < 3; leaps++) { World w; w.rng = seed * 7919; w.b.round = 9; w.p.z = 6; w.spawn(K_MAD, 0, -3); w.join(-4, -2); for (int i = 0; i < HZ; i++) w.step(Input(), nullptr);
        for (int n = 0; n < 3; n++) { for (int i = 0; i < MAX_E; i++) w.e[i].wary = 0; w.e[0].st = E_STUN; w.e[0].t = 0; w.p.st = P_FREE; w.p.inv = 0; w.p.dashCd = 0; w.p.x = std::sin(seed * .9f) * 5; w.p.z = std::cos(seed * .9f) * 5; bool down = false, his = false, hers = false, late = false, ice = false, hurt = false; int since = 0;
            for (int i = 0; i < 5 * HZ; i++) { w.p.hp = PLAYER_HP; Input in; bool wave = false, near = false; for (Haz& h : w.h) if (h.on) { if (h.kind != H_RING && h.kind != H_DISC) { h.on = 0; continue; } wave |= h.kind == H_RING || h.kind == H_DISC; if (h.kind != H_RING || ringAt(h) < 0) continue; const float gap = std::hypot(w.p.x - h.x, w.p.z - h.z) - ringAt(h); if (gap > -.2f && gap < 1.05f) { near = true; in.mx = (h.x - w.p.x) / (gap + ringAt(h)); in.mz = (h.z - w.p.z) / (gap + ringAt(h)); } const bool now = gap < .06f; if (icy(w, h)) hers |= now; else { since += hers; late |= now && !his && since > 12 && leaps < 2; /* pushed back by it, she may meet it twice */ his |= now; } }
                for (Shot& q : w.s) if (q.kind != 3) q.on = 0; in.dash = leaps == 2 && near; if (!in.dash) in.mx = in.mz = 0; if (leaps == 1) w.p.inv = 0; std::vector<Ev> ev; w.step(in, &ev); for (const Ev& e : ev) { down |= e.k == EV_DOWN && wave; ice |= e.k == EV_ICE; hurt |= e.k == EV_HURT; rattled += e.k == EV_SPAR && e.a == 2 && w.e[0].st != E_STUN; answers += e.k == EV_SLAM && e.a == H_RING + 100; } }
            thrown += down; CHECK(!late); both += his && hers; if (leaps < 2) { held += ice; wounds += hurt; } else { over += !ice && !hurt; cut += hurt; } } CHECK(w.e[1].on && w.e[1].st != E_DEAD); }
    std::printf("solstice: of 108 waves of the Doctor, Desiris answers %d and %d throw her; standing still Clare is wounded %d times and held %d times out of 72; leaping, nothing touches her %d times out of 36 (wounded %d); %d times he is rattled\n", answers, thrown, wounds, held, over, cut, rattled);
    CHECK(thrown >= 24); CHECK(answers >= 60); CHECK(wounds > 60); CHECK(held > 20); CHECK(over >= 24); CHECK(cut <= 2); CHECK(rattled >= 40); (void)both; }

// This fight is hers: whatever Desiris is doing, and all through the great technique, she looks at the Doctor and never at Clare. (Only while she flies backwards she does not turn in the air.)
void sheNeverLooksAway() {
    int seen = 0, grand = 0, floor = 0; for (int seed = 1; seed <= 6; seed++) { World w; w.rng = seed * 7919; w.b.round = 9; w.p.z = 4; w.spawn(K_MAD, 0, -3); w.join(-4, -2);
        for (int i = 0; i < 90 * HZ; i++) { if (i % (30 * HZ) == 8 * HZ) w.startGrand(K_MAD, i > 40 * HZ); w.p.hp = PLAYER_HP; w.e[0].hp = w.e[0].hpMax; w.step(mashPlay(w), nullptr); const Enemy &m = w.e[0], &e = w.e[1]; if (e.st == E_HURT && e.t < 30) continue; seen++; grand += w.grand != 0; floor += e.st == E_HURT;
            CHECK(std::fabs(std::remainder(e.yaw - std::atan2(m.x - e.x, m.z - e.z), 6.2831853f)) < .2f); } }
    std::printf("solstice: Desiris looks at the Doctor for %d ticks, %d of them in the great technique, %d on the ground\n", seen, grand, floor); CHECK(grand > 3000 && floor > 1000); }

// Darius and his cat. The man is not the wizard: struck at, he draws back (he runs, he never vanishes) and the ground throws Clare on her back. The cat strolls about as long as nobody minds him;
// struck, he stays near his man, and nothing reaches him in that circle.
const int CAT_LIFE = 34;   // as in story.txt
void theCatIsTheWizard() {
    { World w; w.b.round = 10; w.p.z = 4; w.spawn(K_MAN, 0, -3); w.spawn(K_MOCHI, 0, -3, 60); int away = 0, falls = 0; CHECK(w.foes() == 1);      // whoever runs after the man gets nowhere
        for (int i = 0; i < 60 * HZ; i++) { const Enemy m = w.e[0]; Input in; float dx = m.x - w.p.x, dz = m.z - w.p.z, d = std::hypot(dx, dz); in.mx = dx / d; in.mz = dz / d; in.strike = d < 1.8f && i % 9 == 0; std::vector<Ev> ev; w.p.hp = PLAYER_HP; const int hp = w.e[1].hp; const bool safe = w.sheltered(w.e[1]); w.step(in, &ev); for (const Ev& e : ev) { away += e.k == EV_EVADE && e.a == K_MAN; falls += e.k == EV_HURT && w.p.fell; }
            CHECK(w.e[0].st != E_WIND && w.e[0].st != E_STRIKE); CHECK(std::hypot(w.e[0].x - m.x, w.e[0].z - m.z) < .2f); if (safe) CHECK(w.e[1].hp == hp); }
        CHECK(away >= 3); CHECK(falls >= 2); CHECK(w.e[0].on && w.foes() == 1); }
    { float calm = 0, wary = 0; int n = 0, m = 0, out = 0; for (int seed = 1; seed <= 12; seed++) for (int struck = 0; struck < 2; struck++) { World w; w.rng = seed * 7919; w.b.round = 10; w.p.z = 4; w.spawn(K_MAN, 0, -3); w.spawn(K_MOCHI, 0, -3);      // left alone he goes everywhere; struck at, he remembers it
            for (int i = 0; i < 40 * HZ; i++) { w.p.hp = PLAYER_HP; w.p.inv = 99; if (struck) w.e[1].fear = 200; w.step(Input(), nullptr); if (i < 3 * HZ) continue; const float d = std::hypot(w.e[1].x - w.e[0].x, w.e[1].z - w.e[0].z); if (struck) { wary += d; m++; } else { calm += d; n++; out += !w.sheltered(w.e[1]); } } }
        std::printf("solstice: the cat is %.1f m from Darius when nobody minds him (out of the circle %d %% of the time), %.1f m when he is wary\n", calm / n, 100 * out / n, wary / m); CHECK(calm / n > 1.8f * wary / m); CHECK(out > n / 2); }
    { int walks = 0, n = 0, near = 0, fights = 0; for (int seed = 1; seed <= 12; seed++) { World w; w.rng = seed * 7919; w.b.round = 10; w.p.z = 4; w.spawn(K_MAN, 0, -3); w.spawn(K_MOCHI, 0, -3);      // nobody has struck at him: he watches, and makes room for them
            for (int i = 0; i < 40 * HZ; i++) { const Enemy m = w.e[0], c = w.e[1]; Input in; const float dx = m.x - w.p.x, dz = m.z - w.p.z, d = std::hypot(dx, dz); if (d > 1.2f) { in.mx = dx / d; in.mz = dz / d; } w.p.hp = PLAYER_HP; w.p.inv = 99; w.step(in, nullptr); if (i < 3 * HZ || w.e[1].fear) continue;
                n++; walks += std::hypot(w.e[1].x - c.x, w.e[1].z - c.z) > .004f; if (d < 4) { fights++; near += std::hypot((m.x + w.p.x) / 2 - c.x, (m.z + w.p.z) / 2 - c.z) < 2; } } }
        std::printf("solstice: before anybody strikes at him the cat walks %d %% of the time, and is under their feet %d %% of the fight\n", 100 * walks / n, 100 * near / std::max(1, fights)); CHECK(walks > n / 20); CHECK(walks < n * 45 / 100); CHECK(near < fights / 6); }
    { World w; w.b.round = 10; w.p.x = 5; w.spawn(K_MAN, -5, 0); w.spawn(K_MOCHI, 5, 1.1f, 60); for (int i = 0; i < 90; i++) { w.p.inv = 9; w.step(Input(), nullptr); } Enemy& c = w.e[1]; int cuts = 0, refused = 0; bool full = false, fell = false;   // outside the circle he refuses nothing, three cuts light the three diamonds, and the next one throws him down
        for (int i = 0; i < 6 * HZ && !fell; i++) { w.e[0].x = -8; w.e[0].z = 0; c.x = w.p.x; c.z = w.p.z + 1.0f; w.p.hp = 3; w.p.inv = 9; Input in; in.mz = .1f; in.strike = i % 9 == 0; std::vector<Ev> ev; w.step(in, &ev); for (const Ev& e : ev) { cuts += e.k == EV_HIT; refused += e.k == EV_CLINK; full |= e.k == EV_FULL; fell |= e.k == EV_FELL; } } CHECK(refused == 0); CHECK(cuts >= 4); CHECK(full); CHECK(fell); CHECK(w.p.hp > 3); }
    { World w; w.b.round = 10; w.p.z = 6; w.spawn(K_MAN, 0, 0); w.spawn(K_MOCHI, 0, 0, 60); for (int i = 0; i < 60; i++) w.step(Input(), nullptr); w.e[1].x = .6f; w.e[1].z = 0; w.e[0].x = w.e[0].z = 0; CHECK(w.sheltered(w.e[1])); Bomb& q = w.o[0]; q.on = 1; q.x = .6f; q.z = 0; q.t = 1; w.step(Input(), nullptr); CHECK(w.e[1].dazed()); CHECK(!w.sheltered(w.e[1])); int out = 0; for (int i = 0; i < 4 * HZ && !w.sheltered(w.e[1]); i++) { w.e[1].x = w.e[0].x + .6f; w.e[1].z = w.e[0].z; w.step(Input(), nullptr); out++; } CHECK(out > CIRCLE_OUT - 5); CHECK(out < 4 * HZ); }   // a bomb puts the circle out, for a time
    for (int side = -1; side <= 1; side += 2) { World w; w.b.round = 10; w.p.z = 1.2f; w.spawn(K_MAN, 0, 0); w.spawn(K_MOCHI, 0, 0, 60); for (int i = 0; i < 60; i++) { w.p.inv = 9; w.step(Input(), nullptr); } w.e[0].x = w.e[0].z = 0; w.p.x = 0; w.p.z = 1.2f; w.p.inv = 0; w.e[1].x = 4.f * side; w.e[1].z = 1.2f; w.h[0] = Haz(); w.h[0].on = 1; w.h[0].kind = H_PUSH; w.h[0].r = PUSH_R; w.h[0].from = 99; w.h[0].t = 1; w.step(Input(), nullptr); CHECK(w.p.fell); CHECK(w.p.vx * side < 0); CHECK(std::fabs(w.p.vz) < std::fabs(w.p.vx) * .2f); }   // whoever is thrown on her back falls away from the cat
    int won[2] = {0, 0}, hurts[2] = {0, 0}; float secs[2] = {0, 0};
    for (int reads = 0; reads < 2; reads++) for (int seed = 1; seed <= 12; seed++) { World w; w.rng = seed * 7919; w.b.round = 10; w.p.z = 4; w.mercy = 1; w.spawn(K_MAN, 0, -3); w.spawn(K_MOCHI, 0, -3, CAT_LIFE); Vision v; int i = 0;
        for (; i < 180 * HZ && !w.truce && w.p.st != P_DEAD; i++) { foresee(w, v, false); w.step(reads ? botPlay(w, v) : mashPlay(w), nullptr); }
        won[reads] += w.truce; if (w.truce) CHECK(w.e[1].hp == 1 && w.e[1].st == E_STUN); hurts[reads] += w.hurtsTaken; secs[reads] += i / (float)HZ / 12; }
    std::printf("solstice: 12 duels with Mochi: hammering wins %d (%.0f s), reading wins %d (%.0f s, %d blows taken)\n", won[0], secs[0], won[1], secs[1], hurts[1]);
    CHECK(won[0] <= 4); CHECK(won[1] >= 10);
}

// The secret of the cat (catpeace.cpp): whoever does not move at all is missed by everything, very near, until Darius has no breath left; one move, and it begins again from nothing and they aim at her again; the cat wounded once, even stunned by a bomb, and there is no peace in that fight.
void whoeverStandsStill() {
    int near = 0, falls = 0, peace = 0, stops = 0, fewest = 99; float closest = 9, turned = 9;
    for (int seed = 1; seed <= 12; seed++) { auto make = [&] { World w; w.rng = seed * 7919; w.b.round = 10; w.p.x = (seed % 5 - 2) * 1.5f; w.p.z = seed % 3 * 2.f; w.mercy = 1; w.canBomb = 1; w.spawn(K_MAN, 0, -3); w.spawn(K_MOCHI, 0, -3, 20); return w; };
        { World w = make(); int i = 0, hp = 0; bool rain = false; const int was = stops; float from = 0; for (; i < 60 * HZ && !w.truce; i++) { w.p.hp = std::max<int16_t>(w.p.hp, 3); const int blows = w.hurtsTaken; const uint8_t st = w.p.st; if (w.calm == CALM_FROM + 60) hp = w.hurtsTaken; if (w.calm >= CALM_RAIN && !rain) { rain = true; w.startGrand(K_MOCHI); }
                std::vector<Ev> ev; w.step(Input(), &ev); if (w.calm > CALM_FROM + THREAD_WAIT + THREAD_TURN) { CHECK(w.hurtsTaken == blows); CHECK(!(w.p.st == P_HURT && st != P_HURT)); }
                for (const Haz& h : w.h) if (h.on && h.kind == H_THREAD && std::fabs(h.z) < 1 && w.calm) { const float a = threadAngle(h), off = std::fabs((w.p.x - w.knotX) * std::cos(a) - (w.p.z - w.knotZ) * std::sin(a)); if (h.t == THREAD_TURN + 1) from = a; CHECK(off > .4f); if (h.t == 1 && w.rests == 1) { stops++; turned = std::min(turned, std::fabs(a - from)); CHECK(off < .75f); } }   // the red thread lies just beside her
                for (const Ev& e : ev) if (e.k == EV_SLAM && w.calm > CALM_FROM + 60) { const float r = e.a == H_FIRE ? 1.1f : e.a == H_PAW ? .8f : PUSH_R, d = std::hypot(e.x - w.p.x, e.z - w.p.z) - r; falls++; near += d < .5f; closest = std::min(closest, d); CHECK(d > .1f); } }
            fewest = std::min(fewest, stops - was); (void)hp; peace += w.spared && w.truce && w.e[1].hp == w.e[1].hpMax; CHECK(i < 60 * HZ); }
        { World w = make(); for (int i = 0; i < 15 * HZ; i++) { w.p.hp = PLAYER_HP; w.step(Input(), nullptr); } CHECK(w.calm > CALM_FROM); Input one; one.mx = .6f; w.step(one, nullptr); CHECK(w.calm <= 1);   // one step
          int hit = 0; for (int i = 0; i < 40 * HZ; i++) { Input in; if (i % (2 * HZ) == 0) in.strike = true; w.p.hp = PLAYER_HP; const int n = w.hurtsTaken; const bool up = w.p.st != P_HURT; w.step(in, nullptr); hit += w.hurtsTaken > n || (up && w.p.st == P_HURT); } CHECK(hit > 0); CHECK(!w.truce && !w.spared); }
        { World w = make(); w.p.x = 0; w.p.z = 6; bool lies = false; for (int i = 0; i < 25 * HZ && !lies; i++) { w.p.hp = PLAYER_HP; w.step(Input(), nullptr); for (const Haz& h : w.h) lies |= h.on && h.kind == H_THREAD && std::fabs(h.z) < 1 && h.t == 1; } CHECK(lies);   // it lies there: one step, and it goes on
          Input one; one.mx = .2f; const int n = w.hurtsTaken; w.step(one, nullptr); for (int i = 0; i < THREAD_TURN + 4 && w.hurtsTaken == n; i++) { w.p.hp = PLAYER_HP; w.step(Input(), nullptr); } CHECK(w.hurtsTaken > n); }
        for (int how = 0; how < 2; how++) { World w = make(); for (int i = 0; i < 10 * HZ; i++) { w.p.hp = PLAYER_HP; w.step(Input(), nullptr); } CHECK(!w.scorned);   // a bomb, or a cut
          for (int k = 0; k < 20 * HZ && !w.scorned; k++) { w.p.hp = PLAYER_HP; Enemy& c = w.e[1]; w.e[0].x = 8; w.e[0].z = 0; if (how) { w.p.x = c.x; w.p.z = c.z + 1; w.p.dx = 0; w.p.dz = -1; } else if (!w.o[0].on) { w.o[0] = Bomb(); w.o[0].on = 1; w.o[0].t = 2; w.o[0].x = c.x; w.o[0].z = c.z; } Input in; in.strike = how && k % 20 == 0; w.step(in, nullptr); } CHECK(w.scorned);
          for (int i = 0; i < 60 * HZ; i++) { w.p.hp = PLAYER_HP; w.step(Input(), nullptr); CHECK(w.calm == 0); } CHECK(!w.truce && !w.spared); } }
    { World w; w.b.round = 10; w.p.z = 3; w.spawn(K_MAN, 0, -3); w.spawn(K_MOCHI, 0, -3, 20); for (int i = 0; i < 20 * HZ; i++) { w.p.hp = PLAYER_HP; Input in; const float dx = w.e[0].x - w.p.x, dz = w.e[0].z - w.p.z, d = std::hypot(dx, dz); in.mx = dx / d; in.mz = dz / d; in.strike = d < 1.8f && i % 9 == 0; w.step(in, nullptr); } if (w.e[1].hp == w.e[1].hpMax) CHECK(!w.scorned);   // Darius may be struck at: it changes nothing
      for (int i = 0; i < 60 * HZ && !w.truce; i++) { w.p.hp = PLAYER_HP; w.step(Input(), nullptr); } if (!w.scorned) CHECK(w.spared); }
    std::printf("solstice: she stands still: %d of 12 make peace; %d blows, %d %% within half a metre of her, the nearest at %.2f m; the red thread stops beside her %d times (%d at least), after %.0f degrees at least\n", peace, falls, 100 * near / std::max(1, falls), closest, stops, fewest, turned * 57.3f); CHECK(fewest >= 2); CHECK(turned * 57.3f > 165); CHECK(peace == 12); CHECK(near > falls / 5);
}

// The game of the cat (catspell.cpp): fire falls from the sky on whoever he faces, the push throws them away from him; what passes for Clare's own doing is not noticed, and whoever casts in full view, far from her, is struck.
void nobodySuspectsTheCat() {
    auto alone = [](float gx, float gz) { World w; w.b.round = 11; w.p.x = -8; w.p.z = 6; w.ally = 1; w.cat.on = 1; w.cat.x = 4; w.cat.z = 0; w.cat.dx = 0; w.cat.dz = -1; w.spawn(K_GUARD, gx, gz); w.e[0].st = E_MOVE; w.p.inv = 9999; return w; };
    { World w = alone(4, -4); const int hp = w.e[0].hp; w.paws.strike = true; std::vector<Ev> ev; w.step(Input(), &ev); w.paws = Input(); CHECK(w.cat.st == CAT_CASTS); int falls = 0; for (const Haz& h : w.h) if (h.on && h.from == FROM_CAT) { falls++; CHECK(std::hypot(h.x - w.e[0].x, h.z - w.e[0].z) < .3f); } CHECK(falls == 1); CHECK(w.e[0].hp == hp);
      w.e[0].st = E_IDLE; w.e[0].st = E_MOVE; for (int i = 0; i < 60; i++) { w.e[0].x = 4; w.e[0].z = -4; w.step(Input(), nullptr); } CHECK(w.e[0].hp < hp || w.e[0].st == E_DEAD || !w.e[0].on); }
    { World w = alone(4, -1.6f); w.paws.bomb = true; w.step(Input(), nullptr); w.paws = Input(); for (int i = 0; i < 30; i++) w.step(Input(), nullptr); CHECK(w.e[0].st == E_HURT); CHECK(w.e[0].z < -2.8f); CHECK(std::fabs(w.e[0].x - 4) < .4f); }   // straight away from him
    { World w = alone(4, -4); w.cat.st = CAT_LEAP; w.cat.t = 4; CHECK(!hurtCat(w, 4, -4, nullptr)); w.cat.st = CAT_FREE; CHECK(hurtCat(w, 4, -4, nullptr)); CHECK(w.cat.lost == 1 && !hurtCat(w, 4, -4, nullptr)); }
    int lost[3] = {0, 0, 0}, came[3] = {0, 0, 0}, won[3] = {0, 0, 0}, spells[3] = {0, 0, 0}, hurts[3] = {0, 0, 0}; float secs[3] = {0, 0, 0};   // 0: he only watches; 1: he casts when nobody can tell; 2: he casts whenever he can
    for (int how = 0; how < 3; how++) for (int seed = 1; seed <= 12; seed++) { auto play = [&](bool count) { World w; w.rng = seed * 7919; w.b.round = 10; w.p.z = 4; w.canBomb = 1; w.ally = 1; w.cat.on = 1; catBeside(w); w.spawn(K_GUARD, -4, -5); w.spawn(K_GUARD, 4, -5); w.spawn(K_GUARD, 0, -7); w.spawn(K_LANCER, 6, 0); w.spawn(K_GUARD, -6, 0); w.spawn(K_BRUTE, 0, -8); for (Enemy& e : w.e) if (e.on) train(e, 2); Vision v; int i = 0;
            for (; i < 90 * HZ && w.foes() && w.p.st != P_DEAD; i++) { foresee(w, v, false); w.paws = how ? catPlay(w) : Input(); if (how == 2) { w.paws.dash = false; w.paws.strike = i % 5 == 0; w.paws.bomb = i % 7 == 0; } std::vector<Ev> ev; w.step(clareAlone(w, v), &ev); if (count) for (const Ev& e : ev) if (e.k == EV_CAT) { came[how] += e.a == CE_HUNTED; spells[how] += e.a == CE_FIRE || e.a == CE_PUSH; } }
            if (count) { hurts[how] += w.hurtsTaken; lost[how] += w.cat.lost; won[how] += !w.foes(); secs[how] += i / (float)HZ / 12; } return w; };
        const World a = play(true), b = play(false); CHECK(sameFight(a, b)); CHECK(a.cat.x == b.cat.x && a.cat.sus == b.cat.sus && a.cat.lost == b.cat.lost); }
    for (int h = 0; h < 3; h++) std::printf("solstice: 12 fights beside the cat, who %s: %d won in %.0f s, she is hurt %d times, %d spells, somebody comes for him %d times, he is struck %d times\n", h == 0 ? "only watches" : h == 1 ? "is discreet" : "casts whenever he can", won[h], secs[h], hurts[h], spells[h], came[h], lost[h]);
    CHECK(lost[0] == 0 && came[0] == 0); CHECK(came[1] * 3 < came[2]); CHECK(lost[2] >= 3 && lost[1] * 3 < lost[2]); CHECK(won[1] >= 11 && won[1] >= won[0] && won[1] > won[2]);
}

// The Unsewn One cannot stop: it runs until the edge of the world stops it, and only then does a plain cut go in. What falls out of it dies with it.
void theBoarBreaksItself() {
    auto make = [](int seed) { World w; w.rng = seed * 7919; w.b.x0 = -6.2f; w.b.x1 = 6.2f; w.b.z0 = -8; w.b.z1 = 7; w.p.z = 5; w.canBomb = true; w.spawn(K_BOAR, 0, -5, 26); return w; };
    { World w = make(1); bool dazed = false, scraps = false; int hp = w.e[0].hp; for (int i = 0; i < 20 * HZ && !dazed; i++) { w.p.hp = PLAYER_HP; Input in; in.mx = w.e[0].st == E_STRIKE ? 1.f : 0.f; w.step(in, nullptr); dazed = w.e[0].st == E_STUN; } for (const Enemy& e : w.e) scraps |= e.on && e.kind == K_SCRAP; CHECK(dazed); CHECK(scraps); CHECK(w.e[0].hp == hp);
        const Enemy& b = w.e[0]; CHECK(b.x < w.b.x0 + 1.6f || b.x > w.b.x1 - 1.6f || b.z < w.b.z0 + 1.6f || b.z > w.b.z1 - 1.6f);   // it is the edge that did it
        w.e[0].hp = 1; std::vector<Ev> ev; for (int i = 0; i < 6 * HZ && w.e[0].on && w.e[0].st != E_DEAD; i++) { w.p.hp = PLAYER_HP; Input in; const float dx = w.e[0].x - w.p.x, dz = w.e[0].z - w.p.z, d = std::hypot(dx, dz); in.mx = dx / d; in.mz = dz / d; in.strike = d < 2.4f && i % 9 == 0; if (w.e[0].st == E_MOVE) { w.e[0].st = E_STUN; w.e[0].t = 0; } w.step(in, &ev); } CHECK(w.e[0].st == E_DEAD || !w.e[0].on); CHECK(w.foes() == 0); }
    int won[2] = {0, 0}, hurts[2] = {0, 0}; float secs[2] = {0, 0};
    for (int reads = 0; reads < 2; reads++) for (int seed = 1; seed <= 12; seed++) { World w = make(seed); Vision v; int i = 0; for (; i < 120 * HZ && w.foes() && w.p.st != P_DEAD; i++) { foresee(w, v, false); w.step(reads ? botPlay(w, v) : mashPlay(w), nullptr); } won[reads] += !w.foes(); hurts[reads] += w.hurtsTaken; secs[reads] += i / (float)HZ / 12; }
    std::printf("solstice: 12 fights with the Unsewn One: hammering wins %d (%.0f s), reading wins %d (%.0f s, %d blows taken)\n", won[0], secs[0], won[1], secs[1], hurts[1]);
    CHECK(won[0] <= 5); CHECK(won[1] >= 10);
}

// The Half-Sleeper: one head after the other. Her hide turns the blade except when her paws are stuck or her breath is spent; a bomb swallowed while she breathes in chokes her;
// she is put to sleep, never killed.
// Behind the last door of the old tombs. He puts the lights out, and he cannot bear them: a bomb in the dark lays him open; in the light it does nothing. Hammering loses, reading wins, with bombs or without.
void theWolfFearsTheLight() {
    auto make = [](int seed) { World w; w.rng = seed * 7919; w.b.round = 7.6f; w.p.z = 5; w.canBomb = true; w.spawn(K_MAW, 0, -3, 24); return w; };
    int lit = 0, blind = 0; for (int dark = 0; dark < 2; dark++) for (int seed = 1; seed <= 8; seed++) { World w = make(seed); for (int i = 0; i < 40 * HZ; i++) { w.p.hp = PLAYER_HP; Enemy& e = w.e[0]; if ((int)e.var == dark && e.st == (dark ? E_MOVE : E_WIND) && e.t == 6) { Bomb& q = w.o[0]; q = Bomb(); q.on = 1; q.x = e.x + (dark ? 2.4f : .4f); q.z = e.z; q.t = 3; for (int k = 0; k < 6; k++) w.step(Input(), nullptr); (dark ? lit : blind) += w.e[0].st == E_STUN; break; } w.step(Input(), nullptr); } }
    CHECK(lit == 8); CHECK(blind == 0);
    int won[3] = {0, 0, 0}, hurts[3] = {0, 0, 0}; float secs[3] = {0, 0, 0};
    for (int how = 0; how < 3; how++) for (int seed = 1; seed <= 12; seed++) { World w = make(seed); w.canBomb = how < 2; Vision v; int i = 0; for (; i < 120 * HZ && w.foes() && w.p.st != P_DEAD; i++) { foresee(w, v, false); w.step(how ? botPlay(w, v) : mashPlay(w), nullptr); } won[how] += !w.foes(); hurts[how] += w.hurtsTaken; secs[how] += i / (float)HZ / 12; }
    std::printf("solstice: 12 fights with the One Who Smiles: hammering wins %d (%.0f s, %d blows), reading %d (%.0f s, %d), reading without bombs %d (%.0f s, %d)\n", won[0], secs[0], hurts[0], won[1], secs[1], hurts[1], won[2], secs[2], hurts[2]);
    CHECK(won[0] <= 5); CHECK(won[1] >= 10); CHECK(won[2] >= 9);
}

void theBearSleepsByHalves() {
    auto make = [](int seed) { World w; w.rng = seed * 7919; w.b.round = 7.4f; w.p.z = 5; w.canBomb = true; w.mercy = 1; w.spawn(K_BEAR, 0, -2.4f, 30); return w; };
    { World w = make(1); int blows[8], n = 0; bool in = false; for (int i = 0; i < 60 * HZ && n < 8; i++) { w.p.hp = PLAYER_HP; w.step(Input(), nullptr); const Enemy& b = w.e[0]; if (b.st == E_WIND && !in) blows[n++] = b.atk; in = b.st == E_WIND; } CHECK(n == 8); for (int i = 1; i < n; i++) CHECK(blows[i] != blows[i - 1]); }   // one head, then the other, for ever
    { World w = make(2); bool choked = false; for (int i = 0; i < 60 * HZ && !choked; i++) { w.p.hp = PLAYER_HP; Enemy& b = w.e[0]; if (b.st == E_WIND && b.atk && b.t == 2) for (Bomb& q : w.o) if (!q.on) { q = Bomb(); q.on = 1; q.x = b.x; q.z = b.z; q.t = 20; break; } w.step(Input(), nullptr); choked = w.e[0].st == E_STUN; } CHECK(choked); }
    int swallowed = 0, thrown = 0; for (int late = 1; late <= 25; late += 6) for (int seed = 1; seed <= 6; seed++) { World w = make(seed); bool in = false; for (int i = 0; i < 30 * HZ; i++) { w.p.hp = PLAYER_HP; w.p.bombCd = in ? w.p.bombCd : 0; const Enemy& b = w.e[0]; Input k; if (b.st == E_WIND && b.atk && b.t == late && !in) { k.bomb = true; in = true; thrown++; } w.step(k, nullptr); if (in && w.e[0].st == E_STUN) { swallowed++; break; } } }
    std::printf("solstice: bombs thrown as she breathes in: %d, swallowed: %d\n", thrown, swallowed); CHECK(thrown == 30); CHECK(swallowed >= 27);   // what the hint says can be done
    { int shown = 0, fell = 0; for (int first = 0; first < 2; first++) for (int seed = 1; seed <= 6; seed++) { World w = make(seed); w.e[0].hp = 12; w.e[0].var = (uint8_t)first; bool was[MAX_HAZ] = {false}; for (int i = 0; i < 30 * HZ; i++) { w.p.hp = PLAYER_HP; w.step(Input(), nullptr); for (int k = 0; k < MAX_HAZ; k++) { const Haz& q = w.h[k]; const bool up = q.on && q.t > 0 && q.kind == H_DISC; if (up && !was[k]) shown++; if (was[k] && q.on && q.t == 0) fell++; was[k] = up; } } for (int k = 0; k < MAX_HAZ; k++) shown -= was[k]; } CHECK(shown > 60); CHECK(fell == shown); }   // gold is certain, whichever head begins
    { int falls = 0, caught = 0, over = 0; for (int leaps = 0; leaps < 2; leaps++) for (int seed = 1; seed <= 6; seed++) { World w = make(seed); w.e[0].hp = 14; w.p.z = 5.5f; bool fell = false; for (int i = 0; i < 12 * HZ && !fell; i++) { Input k; bool wave = false; for (const Haz& q : w.h) wave |= q.on && q.kind == H_RING; if (!wave) { w.p.hp = PLAYER_HP; w.p.inv = 0; } for (const Haz& q : w.h) if (q.on && q.kind == H_RING) { const float R = ringAt(q), d = std::hypot(w.p.x - q.x, w.p.z - q.z), away = leaps ? -1.f : 1.f; if (R > 0 && (!leaps || d - R < .9f)) { k.mx = (w.p.x - q.x) / d * away; k.mz = (w.p.z - q.z) / d * away; k.dash = leaps; } if (q.t == 1) fell = true; } const int before = w.hurtsTaken; std::vector<Ev> ev; w.step(k, &ev); for (const Haz& q : w.h) if (q.on && q.kind == H_RING && ringAt(q) > 0) { if (!leaps) caught += w.hurtsTaken - before; else { CHECK(w.hurtsTaken == before); for (const Ev& v : ev) over += v.k == EV_SLIP; } } } falls += fell; }
      std::printf("solstice: she lets herself fall: %d waves, running away is caught %d times of 6, leaping over it works %d times of 6\n", falls, caught, over); CHECK(falls == 12); CHECK(caught == 6); CHECK(over == 6); }
    { int won = 0; for (int seed = 1; seed <= 12; seed++) { World w = make(seed); for (int i = 0; i < 60 * HZ && !w.truce && w.p.st != P_DEAD; i++) { const Enemy& b = w.e[0]; const float ax = b.x - b.dx * 2.1f, az = b.z - b.dz * 2.1f, side = (w.p.x - b.x) * b.dz - (w.p.z - b.z) * b.dx, front = (w.p.x - b.x) * b.dx + (w.p.z - b.z) * b.dz; float gx = ax - w.p.x, gz = az - w.p.z; if (front > -.6f) { const float s = side >= 0 ? 1.f : -1.f; gx = b.x + b.dz * s * 2.4f - b.dx * .8f - w.p.x; gz = b.z - b.dx * s * 2.4f - b.dz * .8f - w.p.z; } const float g = std::hypot(gx, gz); Input k; const bool open = b.st == E_RECOVER || b.st == E_STUN; if (open) { gx = b.x - w.p.x; gz = b.z - w.p.z; } const float n = std::hypot(gx, gz); if (n > .15f) { k.mx = gx / n; k.mz = gz / n; } k.strike = open && i % 9 == 0; (void)g; w.step(k, nullptr); } won += w.truce; }
      std::printf("solstice: 12 fights with the Half-Sleeper, always in her back, never a leap: %d won\n", won); CHECK(won <= 5); }
    int won[2] = {0, 0}, hurts[2] = {0, 0}; float secs[2] = {0, 0};
    for (int reads = 0; reads < 2; reads++) for (int seed = 1; seed <= 12; seed++) { World w = make(seed); Vision v; int i = 0; for (; i < 120 * HZ && !w.truce && w.p.st != P_DEAD; i++) { foresee(w, v, false); w.step(reads ? botPlay(w, v) : mashPlay(w), nullptr); CHECK(w.e[0].on && w.e[0].st != E_DEAD); } won[reads] += w.truce; hurts[reads] += w.hurtsTaken; secs[reads] += i / (float)HZ / 12; }
    std::printf("solstice: 12 fights with the Half-Sleeper: hammering wins %d (%.0f s, %d blows), reading wins %d (%.0f s, %d blows taken)\n", won[0], secs[0], hurts[0], won[1], secs[1], hurts[1]);
    CHECK(won[0] <= 5); CHECK(won[1] >= 10);
}

// The great techniques fall where they were going to fall, whatever she does; they can be walked through, and whoever cast one is out of breath afterwards.
void theGreatPatternsAreCertain() {
    for (int pick : {(int)K_HIRI, (int)K_HIRI + 100, (int)K_HIRI + 200, (int)K_DESIRIS, (int)K_DESIRIS + 200, (int)K_DOLLR, (int)K_DOLLR + 100, (int)K_DOLLR + 200, (int)K_DOLLR + 300, (int)K_MOCHI, (int)K_SEAM, (int)K_MAD, (int)K_KING, (int)K_KING + 100}) { const int kind = pick % 100, var = pick / 100;   // Hiri has three
        auto make = [&](int seed) { World w; w.rng = seed; if (kind == K_DOLLR) { w.b.x0 = -5.6f; w.b.x1 = 5.6f; w.b.z0 = -5.6f; w.b.z1 = 5.6f; } else w.b.round = 10; w.p.z = 4; w.spawn(kind, 0, -4); if (kind == K_DOLLR) w.spawn(K_DOLLB, 1, -4); if (kind == K_HIRI) { w.spawn(K_HELPER, -3, -3); w.spawn(K_HELPER, 3, -3); } if (kind == K_MAD) w.join(-4, 2); w.startGrand(kind, var); return w; };
        { World a = make(1), b = make(2); for (int i = 0; i < 20 * HZ && a.grand; i++) { a.p.hp = b.p.hp = PLAYER_HP; if (kind == K_DESIRIS) a.p.inv = b.p.inv = 2; Input ia, ib; ib.mx = std::sin(i * .05f); ib.mz = std::cos(i * .05f); ib.strike = i % 20 == 0; a.step(ia, nullptr); b.step(ib, nullptr); bool same = a.grand == b.grand && a.grandT == b.grandT; for (int k = 0; k < MAX_HAZ; k++) if (a.h[k].kind != H_PUSH && b.h[k].kind != H_PUSH && a.h[k].from != FOR_HER && b.h[k].from != FOR_HER) /* her own blow, and the big pieces that are for Clare, are the only things that look at Clare */ same = same && a.h[k].on == b.h[k].on && a.h[k].x == b.h[k].x && a.h[k].z == b.h[k].z && a.h[k].t == b.h[k].t; if (!same) { CHECK(same); break; } }
          CHECK(!a.grand); if (kind != K_HIRI) { if (kind == K_SEAM) CHECK(a.broken && a.e[0].var == 2 && a.e[0].st != E_STUN); else CHECK(a.e[0].st == (kind == K_DESIRIS || kind == K_DOLLR ? E_RECOVER : E_STUN)); } }   // Desiris is hardly out of breath
        if (kind == K_MAD) { World w = make(3); w.p.x = 9; w.p.z = 0; int at = 0, thrown = 0, iced = 0; bool bolt = false, ice = false, both = true; for (int i = 0; i < 20 * HZ && w.grand; i++) { w.p.hp = PLAYER_HP; w.step(Input(), nullptr); at++; int b = 0, c = 0; for (const Haz& h : w.h) if (h.on) { b += h.kind == H_FLASK; c += h.kind == H_ICE; } if (b && !bolt) both &= c > 0; bolt |= b > 0; ice |= c > 0; if (!thrown && w.e[1].st == E_HURT) thrown = at; if (!iced && w.e[0].st == E_STUN) iced = at; } CHECK(bolt && ice && both && thrown && iced && thrown == iced); }   // each of them is struck by what the other one has done, at the same moment
        int hurts = 0, dead = 0, most = 0; for (int seed = 1; seed <= 12; seed++) { World w = make(seed); w.p.x = std::sin(seed * 1.f) * 4; w.p.z = std::cos(seed * 1.f) * 4; Vision v; for (int i = 0; i < 20 * HZ && w.grand && w.p.st != P_DEAD; i++) { foresee(w, v, false); w.step(botPlay(w, v), nullptr); int n = 0; for (const Haz& q : w.h) n += q.on; most = std::max(most, n); } dead += w.p.st == P_DEAD; hurts += w.hurtsTaken; }
        std::printf("solstice: great pattern %d.%d: read 12 times, %d blows taken, %d deaths, %d circles at most\n", kind, var, hurts, dead, most); CHECK(dead == 0); CHECK(hurts <= 14); CHECK(most < MAX_HAZ); }
}

// The skipping rope of the twins: whoever stands still is cut once a turn at most, whoever leaps as it passes is not; whoever crosses it when it is taut is cut. The rope of light wounds everybody who is on the ground, and nobody in the air.
void theRopeIsLeaptOver() {
    int still = 0, leapt = 0, ropes = 0, taut = 0; for (int seed = 1; seed <= 8; seed++) for (int how = 0; how < 2; how++) { World w; w.rng = seed * 7919; w.b.round = 7.4f; w.canDash = 1; w.p.x = std::sin(seed * 1.3f) * 3; w.p.z = std::cos(seed * 1.3f) * 3; w.spawn(K_DOLLR, -1, -3); w.spawn(K_DOLLB, 1, -3); w.bossHp = w.bossMax = 90; w.e[0].combo = 3; w.e[0].st = w.e[1].st = E_MOVE; w.e[0].cd = 1; bool began = false;
        for (int i = 0; i < 8 * HZ; i++) { w.p.hp = PLAYER_HP; const bool on = w.e[0].ropes(); if (began && !on) break; if (!began && on) { began = true; ropes++; } const int was = w.hurtsTaken; Input q; if (how && on) { Vision v; foresee(w, v, false); q = botPlay(w, v); q.strike = q.bomb = false; if (!q.dash) q.mx = q.mz = 0; } w.step(q, nullptr); (how ? leapt : still) += w.hurtsTaken - was; } CHECK(began); }
    for (int across = 0; across < 2; across++) { World w; w.b.round = 7.4f; w.p.z = 3; w.spawn(K_DOLLR, -1, -3); w.spawn(K_DOLLB, 1, -3); w.bossHp = w.bossMax = 90; w.e[0].combo = 3; w.e[0].st = w.e[1].st = E_MOVE; w.e[0].cd = 1; for (int i = 0; i < ROPE_TAUT; i++) { Input q; if (i > ROPE_READY + 4 && across) q.mz = -1; if (i == ROPE_READY + 2 && across) w.p.z = w.e[1].tz + .8f; w.step(q, nullptr); } if (across) taut = w.hurtsTaken; else CHECK(w.hurtsTaken == 0); }
    std::printf("solstice: %d skipping ropes: standing still, %d cuts; leaping, %d; walking through it when it is taut, %d\n", ropes, still, leapt, taut); CHECK(still >= 8); CHECK(leapt <= 2); CHECK(taut == 1);
    for (int late : {-20, -8, 3}) { World w; w.b.round = 7.4f; w.canDash = 1; w.spawn(K_DOLLR, -1, -3); w.spawn(K_DOLLB, 1, -3); w.bossHp = w.bossMax = 90; w.startGrand(K_DOLLR, SKIPS); for (int i = 0; i < 16 * HZ && w.grand; i++) { w.p.hp = PLAYER_HP; w.p.inv = 0; Input q; for (int at : SKIP_AT) q.dash |= w.grandT == at + late; w.step(q, nullptr); } CHECK(w.hurtsTaken == (late == -8 ? 0 : SKIP_N)); } }

// The garden of lies: ten swords go through the place where she was, and nine of them are nothing.
void onlyOneSwordIsTrue() {
    int hurts = 0, dead = 0, stood = 0, waves = 0, turns = 0; auto make = [](int seed) { World w; w.rng = seed * 7919; w.b.round = 10; w.p.z = 4; w.spawn(K_AMBLICO, 0, -4); w.startGrand(K_AMBLICO); return w; };
    for (int seed = 1; seed <= 12; seed++) {
        { World w = make(seed), c = w; int lines = 0; bool same = true; for (int i = 0; i < 40 * HZ && w.grand; i++) { w.p.hp = PLAYER_HP; const int was = w.hurtsTaken; w.step(Input(), nullptr); c.p.hp = PLAYER_HP; c.step(Input(), nullptr); same = same && w.lieTrue == c.lieTrue && w.p.hp == c.p.hp; const LieWave v = lieWave(w.grandT); if (v.k >= 0 && v.r == 1) { waves++; lines = 0; int n = 0; for (int q = 0; q < LIARS; q++) { const LieBody b = lieBody(w, q, v.gap); n += b.real; if (b.real) turns += (b.at - LIE_SHOW) / v.gap; CHECK(std::hypot(b.x, b.z) < 10); } CHECK(n == 1); } if (w.hurtsTaken > was) { stood++; CHECK(++lines == 1); const LieBody b = lieBody(w, w.lieTrue, v.gap); CHECK(v.r >= b.at && v.r <= b.at + LIE_FLY + 3); } } CHECK(same); CHECK(!w.grand); CHECK(w.e[0].st == E_STUN); }   // whoever does not move is struck once a wave, by the true one, when it flies
        World w = make(seed); Vision v; for (int i = 0; i < 40 * HZ && w.grand && w.p.st != P_DEAD; i++) { foresee(w, v, false); w.step(botPlay(w, v), nullptr); } hurts += w.hurtsTaken; dead += w.p.st == P_DEAD; }
    { World w = make(3); std::vector<Ev> ev; int broke = 0, cut = 0; bool struck = false; const int hp = w.e[0].hp; for (int i = 0; i < 40 * HZ && w.grand && !broke; i++) { w.p.hp = PLAYER_HP; w.p.inv = 9; const LieWave v = lieWave(w.grandT); Input in; if (v.k == 0 && v.r == LIE_SEEN + 6) { const LieBody b = lieBody(w, w.lieTrue, v.gap); w.p.st = P_FREE; w.p.x = b.x + b.dx * 1.0f; w.p.z = b.z + b.dz * 1.0f; in.mx = -b.dx; in.mz = -b.dz; in.strike = struck = true; } ev.clear(); w.step(in, &ev); for (const Ev& e : ev) broke += e.k == EV_SHATTER; cut = hp - w.e[0].hp; }
      const LieWave v = lieWave(w.grandT); CHECK(struck); CHECK(broke == LIARS); CHECK(cut == LIE_HURT); CHECK(v.k == 0 || v.k == 1); for (const Haz& h : w.h) CHECK(!(h.on && h.kind == H_BLADE && h.t < LIE_SHOW)); }   // whoever strikes the one who has a shadow wounds him, and his ring is over
    std::printf("solstice: the garden of lies: %d waves, %d blows for whoever stands still, %d for whoever looks at the shadow, %d deaths\n", waves, stood, hurts, dead); CHECK(waves == 12 * LIE_WAVES); CHECK(stood >= waves * 3 / 4); CHECK(hurts <= 6); CHECK(!dead);
}

// The last night: Desiris lays frost on the King's way, and he, who foresees Clare, walks into it. Nobody can hurt her, and she never hurts Clare.
void theTwoOfThemAgainstTheKing() {
    int won[2] = {0, 0}, frozen[2] = {0, 0}, hurts[2] = {0, 0}, down = 0, aside = 0; bool wasDown = false, wasAside = false; float secs[2] = {0, 0};   // he strikes at her too: she glides aside, or falls and gets up
    for (int two = 0; two < 2; two++) for (int seed = 1; seed <= (two ? 24 : 12); seed++) { World w; w.rng = seed * 7919; w.b.round = 10; w.p.z = 4; w.mercy = 1; w.spawn(K_KING, 0, -4, 38); if (two) w.join(3, 0); CHECK(w.foes() == 1); Vision v; int i = 0;
        for (; i < 120 * HZ && !w.truce && w.p.st != P_DEAD; i++) { const int st = w.e[0].st; foresee(w, v, false); w.step(botPlay(w, v), nullptr); if (st != E_STUN && w.e[0].st == E_STUN && !w.truce) frozen[two]++; if (two) { CHECK(w.e[1].on && w.e[1].st != E_DEAD && w.foes() <= 1); const bool d = w.e[1].st == E_HURT, g = w.e[1].evade > 0; down += d && !wasDown; aside += g && !wasAside; wasDown = d; wasAside = g; } }
        won[two] += w.truce; hurts[two] += w.hurtsTaken; secs[two] += i / (float)HZ / 12; }
    std::printf("solstice: 12 duels with the King: alone %d (%.0f s, %d blows), with Desiris %d (%.0f s, %d blows, frozen %d times)\n", won[0], secs[0], hurts[0], won[1], secs[1], hurts[1], frozen[1]);
    std::printf("solstice: he struck at Desiris: %d times aside, %d on her back\n", aside, down);
    CHECK(won[1] >= 21); CHECK(frozen[1] >= 8); CHECK(aside >= 5); CHECK(down >= 3);
}

// The old guards that the King wakes: one if she has never lost, then more; few of them fight, nobody comes out of the ground under her feet, and once he is beaten they are dismissed.
// The burnt wood, before Darius (all three are the user's idea).
void keepAlive(World& w) { w.p.hp = PLAYER_HP; if (w.p.st == P_DEAD) w.p.st = P_FREE; }
World hearth(float r = 9) { World w; w.b.round = r; w.p.z = 4; w.canDash = w.canBomb = 1; return w; }
void aMatchBurnsAtTheFirstTouch() {
    World w = hearth(); Enemy* m = w.spawn(K_MATCH, 0, -2); int shots = 0; for (int i = 0; i < 6 * HZ; i++) { w.p.hp = PLAYER_HP; w.step(Input(), nullptr); CHECK(std::hypot(m->x - w.p.x, m->z - w.p.z) > 3); for (const Shot& s : w.s) shots += s.on && s.kind == 4 && s.life == 109; } CHECK(shots >= 2 && m->fear == 0);      // it keeps away, and throws
    w.p.x = m->x; w.p.z = m->z + 1.3f; w.p.dx = 0; w.p.dz = -1; keepAlive(w); Input cut; cut.strike = true; w.step(cut, nullptr); for (int i = 0; i < 12; i++) w.step(Input(), nullptr); CHECK(m->on && m->st != E_DEAD && m->fear > 0); int lunges = 0, was = 0;      // the first cut does not kill it
    int i = 0; for (; i < 12 * HZ && m->on && m->st != E_DEAD; i++) { keepAlive(w); w.step(Input(), nullptr); lunges += m->st == E_STRIKE && was != E_STRIKE; was = m->st; } CHECK(lunges >= 3 && w.hurtsTaken > 0 && i <= MATCH_BURNS + 40); CHECK(w.foes() == 0);      // it comes, and comes again, and burns out by itself
    World g = hearth(); g.p.z = 8; Enemy *a = g.spawn(K_MATCH, 0, 0), *b = g.spawn(K_MATCH, 0, -2); for (int k = 0; k < 30; k++) g.step(Input(), nullptr); a->x = 0; a->z = 2; b->x = 0; b->z = -1; Shot q; q.on = 1; q.kind = 4; q.x = 0; q.z = -.2f; q.vz = .1f; q.life = 90; q.from = (uint8_t)(b - g.e); g.s[0] = q; for (int k = 0; k < 40; k++) g.step(Input(), nullptr); CHECK(a->fear > 0 && b->fear == 0); }      // a ball of fire lights the others
void theCaterpillarLeavesFire() {
    World w = hearth(); Enemy* g = w.spawn(K_GRUB, 0, -4); int embers = 0, mites = 0, oldest = 0, seen = 0; for (int i = 0; i < 25 * HZ; i++) { keepAlive(w); w.p.x = w.p.z = 0; w.step(Input(), nullptr); int e = 0, m = 0; for (const Haz& h : w.h) e += h.on && h.kind == H_EMBER; for (const Enemy& x : w.e) if (x.on && x.kind == K_MITE && x.st != E_DEAD) { m++; seen++; oldest = std::max(oldest, MITE_LIVES - x.fear); } embers = std::max(embers, e); mites = std::max(mites, m); CHECK(m <= MITES && w.foes() == 1);
        for (int k = 1; k < WORM; k++) CHECK(std::hypot(w.wormX[k] - w.wormX[k - 1], w.wormZ[k] - w.wormZ[k - 1]) < WORM_STEP + .02f); }
    CHECK(embers > 15 && embers < 60 && mites >= 1 && seen > 0 && oldest <= MITE_LIVES);
    World f = hearth(); f.h[0].on = 1; f.h[0].kind = H_EMBER; f.h[0].r = EMBER_R; f.h[0].t = 200; f.h[0].z = 2; World l = f; Input up; up.mz = -1; for (int i = 0; i < HZ; i++) f.step(up, nullptr); CHECK(f.hurtsTaken == 1); for (int i = 0; i < HZ; i++) { Input in = up; in.dash = l.p.z < 3.1f; l.step(in, nullptr); } CHECK(l.hurtsTaken == 0 && l.p.z < 2);      // whoever walks on it is burnt, whoever leaps is not
    for (Enemy& x : w.e) if (x.on && x.kind == K_GRUB) x.hp = 1; g->st = E_MOVE; w.p.x = g->x; w.p.z = g->z + 1.2f; w.p.st = P_FREE; w.p.dz = -1; w.p.dx = 0; Input cut; cut.strike = true; for (int i = 0; i < 90 && w.foes(); i++) { keepAlive(w); w.p.x = g->x; w.p.z = g->z + 1.1f; w.step(cut, nullptr); } CHECK(w.foes() == 0); for (int i = 0; i < 30; i++) w.step(Input(), nullptr); for (const Haz& h : w.h) CHECK(!(h.on && h.kind == H_EMBER)); for (const Enemy& x : w.e) CHECK(!(x.on && x.kind == K_MITE && x.st != E_DEAD)); }      // her fire goes out with her
void theHeadsStopAndGoOn() {
    World w = hearth(); w.p.z = 0; Enemy* e = w.spawn(K_LAMP, 0, -3.7f); int puffs = 0, was = 0, longest = 0, spits = 0; for (int i = 0; i < 14 * HZ; i++) { keepAlive(w); w.step(Input(), nullptr); puffs += e->st == E_STRIKE && was != E_STRIKE; spits = e->st == E_STRIKE ? spits + 1 : 0; longest = std::max(longest, spits); was = e->st; } CHECK(puffs >= 4 && longest < 70 && w.hurtsTaken > 0);
    World b = hearth(); b.p.z = 0; Enemy* o = b.spawn(K_LAMP, 0, -3.7f); int hurt = 0; for (int i = 0; i < 14 * HZ; i++) { keepAlive(b); if (o->st == E_STRIKE || o->st == E_WIND) { b.p.x = o->x + o->dz * 1.4f; b.p.z = o->z - o->dx * 1.4f; } b.step(Input(), nullptr); hurt = b.hurtsTaken; } CHECK(hurt == 0); }      // beside the jet nothing burns
void theBurntWoodIsRead() {      // reading wins every time; whoever only hammers pays for it
    struct { const char* what; int kind[4]; } M[3] = {{"three matches", {K_MATCH, K_MATCH, K_MATCH, -1}}, {"the caterpillar", {K_GRUB, -1, -1, -1}}, {"two heads and a match", {K_LAMP, K_LAMP, K_MATCH, -1}}};
    for (auto& m : M) { int won[2] = {0, 0}, hurts[2] = {0, 0}, secs[2] = {0, 0}; for (int seed = 1; seed <= 12; seed++) for (int b = 0; b < 2; b++) { World w = hearth(7.5f); w.rng = seed * 7919; for (int k = 0; k < 4 && m.kind[k] >= 0; k++) w.spawn(m.kind[k], -3.f + 3 * k, -4 + .4f * seed / 12); Vision v; int i = 0; for (; i < 90 * HZ && w.foes() && w.p.st != P_DEAD; i++) { if (!b) foresee(w, v, false); w.step(b ? mashPlay(w) : botPlay(w, v), nullptr); } won[b] += !w.foes() && w.p.st != P_DEAD; hurts[b] += w.hurtsTaken; secs[b] += i / HZ; }
        std::printf("solstice: 12 times %s: reading wins %d (%d wounds, %d s), hammering %d (%d wounds, %d s)\n", m.what, won[0], hurts[0], secs[0] / 12, won[1], hurts[1], secs[1] / 12); CHECK(won[0] >= 10); } }

// The strays: one flies, one is not seen, one is somewhere else, and the archers of a rank loose by halves.
void theKiteMustComeDown() {
    World w = hearth(); Enemy* k = w.spawn(K_KITE, 0, -5); int dives = 0, was = 0, open = 0; for (int i = 0; i < 20 * HZ; i++) { keepAlive(w); w.step(Input(), nullptr); dives += k->st == E_STRIKE && was != E_STRIKE; open += k->st == E_RECOVER; was = k->st; if (k->st == E_MOVE || k->st == E_WIND) CHECK(k->aloft()); } CHECK(dives >= 3 && open >= 3 * 80 && w.hurtsTaken > 0);      // whoever stands there is hit
    World a = hearth(); Enemy* g = a.spawn(K_KITE, 0, -5); Input cut; cut.strike = true; for (int i = 0; i < 3 * HZ; i++) { keepAlive(a); if (g->st != E_MOVE || g->t < 20) { a.step(Input(), nullptr); continue; } a.p.x = g->x; a.p.z = g->z + .9f; a.step(cut, nullptr); } CHECK(g->hp == g->hpMax);      // no blade reaches it up there
    for (int i = 0; i < 10 * HZ && g->on && g->st != E_DEAD; i++) { keepAlive(a); if (g->st == E_RECOVER) { a.p.x = g->x - g->dx * 1.0f; a.p.z = g->z - g->dz * 1.0f; a.p.dx = g->dx; a.p.dz = g->dz; a.step(cut, nullptr); } else a.step(Input(), nullptr); } CHECK(g->hp <= 0);      // two cuts, once its beak is in the ground
    World s = hearth(); Enemy* q = s.spawn(K_KITE, 0, -5); s.p.z = 0; for (int i = 0; i < 12 * HZ; i++) { keepAlive(s); if (q->st == E_WIND || q->st == E_STRIKE) { s.p.x = q->ox + q->dx * 3 + q->dz * 1.3f; s.p.z = q->oz + q->dz * 3 - q->dx * 1.3f; } s.step(Input(), nullptr); } CHECK(s.hurtsTaken == 0); }      // beside its line, nothing
void theVeiledOneIsOnlyForeseen() {
    World w = hearth(); Enemy* v = w.spawn(K_VEIL, 0, -4); Vision o; int told = 0, blows = 0, was = 0; for (int i = 0; i < 15 * HZ; i++) { keepAlive(w); foresee(w, o, false); int line = 0; for (const Blow& b : o.blows) line += b.who == (int)(v - w.e); w.step(Input(), nullptr); if (v->st == E_STRIKE && was != E_STRIKE) { blows++; told += line > 0; } was = v->st; } CHECK(blows >= 3 && told == blows);      // his blow is told like any other
    World b = hearth(); Enemy* g = b.spawn(K_VEIL, 0, -2); for (int i = 0; i < 70; i++) { keepAlive(b); b.step(Input(), nullptr); } World f = b; f.p.sight = 0; for (int k = 0; k < HORIZON; k++) f.stepWorld(nullptr); float x, z; CHECK(aimBomb(b, f, x, z) && std::hypot(x - f.e[0].x, z - f.e[0].z) < .6f); (void)g; }      // and a bomb goes to his ghost
void theNeedleComesOutInItsCircle() {
    World w = hearth(); Enemy* n = w.spawn(K_NEEDLE, 0, -5); int up = 0, was = 0; float cx = 0, cz = 0; int seen = 0; for (int i = 0; i < 18 * HZ; i++) { keepAlive(w); w.p.x = 2 * std::sin(i * .01f); w.step(Input(), nullptr); if (n->st == E_WIND && n->t == 2) { seen = 0; for (const Haz& h : w.h) if (h.on && h.kind == H_DISC) { cx = h.x; cz = h.z; seen = h.t; } CHECK(seen >= HORIZON); } if (n->st == E_STRIKE && was != E_STRIKE) { up++; CHECK(std::hypot(n->x - cx, n->z - cz) < .05f); } was = n->st; } CHECK(up >= 4);
    World c = hearth(); Enemy* g = c.spawn(K_NEEDLE, 0, 2); Input cut; cut.strike = true; int gone = 0; for (int i = 0; i < 6 * HZ && g->hp == g->hpMax; i++) { keepAlive(c); if (g->st == E_WIND && g->t > NEEDLE_SINKS) { gone++; CHECK(g->aloft()); } if (g->st == E_RECOVER) { c.p.x = g->x; c.p.z = g->z + 1.1f; c.p.dx = 0; c.p.dz = -1; c.step(cut, nullptr); } else c.step(Input(), nullptr); } CHECK(gone > 30 && g->hp == g->hpMax - 1); for (int i = 0; i < 40; i++) { keepAlive(c); c.step(Input(), nullptr); } CHECK(g->st == E_WIND); }      // touched, it is gone again
void theRanksLooseByHalves() {
    auto line = [](World& w) { for (int i = 0; i < 6; i++) { Enemy* e = w.spawn(K_ARCHER, -3.75f + 1.5f * i, -7); e->nth = (uint8_t)(1 + (i & 1)); e->arcYaw = 0; } };
    World w = hearth(12); w.b.round = 0; w.b.x0 = -6; w.b.x1 = 6; w.b.z0 = -9; w.b.z1 = 9; w.p.x = 20; line(w); w.p.x = 5.6f; int volleys[2] = {0, 0}; for (int i = 0; i < 10 * HZ; i++) { keepAlive(w); w.step(Input(), nullptr); int half[2] = {0, 0}; for (int j = 0; j < 6; j++) half[j & 1] += w.e[j].st == E_WIND; CHECK(!(half[0] && half[1])); for (int j = 0; j < 2; j++) { CHECK(half[j] == 0 || half[j] == 3); volleys[j] += half[j] && w.e[j].t == 1; } for (int j = 0; j < 6; j++) CHECK(std::fabs(w.e[j].z + 7) < .01f); } CHECK(volleys[0] >= 3 && volleys[1] >= 3);
    int won[2] = {0, 0}, hurts[2] = {0, 0}; for (int seed = 1; seed <= 12; seed++) for (int b = 0; b < 2; b++) { World g = w; for (Shot& s : g.s) s.on = 0; for (Enemy& e : g.e) e.on = 0; line(g); g.rng = seed * 7919; g.wtick = seed * 13; g.hurtsTaken = 0; g.p = Player(); g.p.x = -2.f + seed * .33f; g.p.z = 8; Vision v; for (int i = 0; i < 60 * HZ && g.foes() && g.p.st != P_DEAD; i++) { if (!b) foresee(g, v, false); g.step(b ? mashPlay(g) : botPlay(g, v), nullptr); } won[b] += !g.foes() && g.p.st != P_DEAD; hurts[b] += g.hurtsTaken; }
    std::printf("solstice: 12 times a rank of six archers: reading wins %d (%d wounds), hammering %d (%d wounds)\n", won[0], hurts[0], won[1], hurts[1]); CHECK(won[0] >= 11); }
void theStraysAreRead() {
    struct { const char* what; int kind[4]; } M[4] = {{"two kites and a guard", {K_KITE, K_KITE, K_GUARD, -1}}, {"three veiled ones", {K_VEIL, K_VEIL, K_VEIL, -1}}, {"two needles and a lancer", {K_NEEDLE, K_NEEDLE, K_LANCER, -1}}, {"one of each", {K_KITE, K_VEIL, K_NEEDLE, K_ARCHER}}};
    for (auto& m : M) { int won[2] = {0, 0}, hurts[2] = {0, 0}, secs[2] = {0, 0}; for (int seed = 1; seed <= 12; seed++) for (int b = 0; b < 2; b++) { World w = hearth(7.5f); w.rng = seed * 7919; for (int k = 0; k < 4 && m.kind[k] >= 0; k++) train(*w.spawn(m.kind[k], -3.f + 2.2f * k, -4 + .4f * seed / 12), 1); Vision v; int i = 0; for (; i < 90 * HZ && w.foes() && w.p.st != P_DEAD; i++) { if (!b) foresee(w, v, false); w.step(b ? mashPlay(w) : botPlay(w, v), nullptr); } won[b] += !w.foes() && w.p.st != P_DEAD; hurts[b] += w.hurtsTaken; secs[b] += i / HZ; }
        std::printf("solstice: 12 times %s: reading wins %d (%d wounds, %d s), hammering %d (%d wounds, %d s)\n", m.what, won[0], hurts[0], secs[0] / 12, won[1], hurts[1], secs[1] / 12); CHECK(won[0] >= 11 && hurts[1] > hurts[0]); } }

void theOldGuardIsNoArmy() {
    CHECK(bonesFor(0) == 1); for (int n = 1; n < 12; n++) CHECK(bonesFor(n) >= bonesFor(n - 1) && bonesFor(n) <= BONES_MOST); CHECK(bonesFor(50) == BONES_MOST && K_DUMMY + 1 == K_COUNT && MAX_E >= BONES_MOST + 2); for (int n = 0; n < BONES_MOST; n++) CHECK((boneRole(n) == B_FIGHT) == (n < BONES_FIGHT));
    int won[3] = {0, 0, 0}, most = 0; const int LOST[3] = {0, 4, 7};
    for (int k = 0; k < 3; k++) for (int seed = 1; seed <= 12; seed++) { World w; w.rng = seed * 7919; w.b.round = 10; w.p.z = 4; w.mercy = 1; w.spawn(K_KING, 0, -4, 38); w.join(3, 0); w.bones = (uint8_t)bonesFor(LOST[k]); w.boneT = 90; Vision v; int i = 0;
        for (; i < 120 * HZ && !w.truce && w.p.st != P_DEAD; i++) { foresee(w, v, false); for (const Blow& b : v.blows) CHECK(b.who < 0 || w.e[b.who].kind != K_BONE); w.step(botPlay(w, v), nullptr); int n = 0, at = 0; for (const Enemy& e : w.e) if (e.on && e.kind == K_BONE) { n++; at += boneRole(e.nth) == B_FIGHT && (e.st == E_WIND || e.st == E_STRIKE); if (e.st == E_ENTER && e.t == 0) CHECK(std::hypot(e.x - w.p.x, e.z - w.p.z) > 1); } CHECK(n <= w.bones && at <= 3); most = std::max(most, n); }
        won[k] += w.truce; if (w.truce) { for (int j = 0; j < 100; j++) w.step(Input(), nullptr); for (const Enemy& e : w.e) CHECK(!(e.on && e.kind == K_BONE)); } }
    std::printf("solstice: 12 duels with the King and his old guards, by reading: %d won against one, %d against seven, %d against eighteen (at most %d stood together)\n", won[0], won[1], won[2], most); CHECK(won[0] >= 10 && won[1] >= 8 && won[2] >= 8 && most > 10);
}

// The last quarter: the old guards stand in a ring and only look on, nobody can touch them; the King is quicker, and what Clare sees of him is nearer. Whoever reads wins all the same.
void theLastQuarterIsTheirs() {
    int won[2] = {0, 0}, hurt = 0, plain = 0; const float R = 10;
    for (int mode = 0; mode < 2; mode++) for (int seed = 1; seed <= 12; seed++) { World w; w.rng = seed * 104729; w.b.round = R; w.p.z = 4; w.mercy = 1; for (int k = 0; k < 4; k++) w.spawn(K_BONE, k * 1.5f - 2, 2); w.hush(); Enemy* king = w.spawn(K_KING, 0, -4, 23); king->var = 1; Vision v; int i = 0;
        for (; i < 90 * HZ && !w.truce && w.p.st != P_DEAD; i++) { foresee(w, v, false); CHECK(v.far == LAST_SEES); for (const Blow& b : v.blows) { CHECK((b.kind & 32) || b.in <= LAST_SEES); CHECK(b.who < 0 || w.e[b.who].kind == K_KING); } const int hp = w.p.hp; w.step(mode ? mashPlay(w) : botPlay(w, v), nullptr); if (!mode) hurt += w.p.hp < hp; CHECK(!king->fork);
            int n = 0; for (const Enemy& e : w.e) if (e.on && e.kind == K_BONE) { n++; CHECK(e.watches() && e.st != E_WIND && e.st != E_STRIKE && e.st != E_DEAD); if (i > 12 * HZ) CHECK(std::hypot(e.x, e.z) > R * .85f); } CHECK(n >= WATCHERS); }
        won[mode] += w.truce; }
    { World a; a.spawn(K_KING, 0, 0)->var = 1; World b; b.spawn(K_KING, 0, 0); a.e[0].st = b.e[0].st = E_WIND; plain = phaseLen(b.e[0]) - phaseLen(a.e[0]); }
    std::printf("solstice: 12 times alone with the King: reading wins %d (%d wounds), hammering %d; his blow comes %d ticks sooner\n", won[0], hurt, won[1], plain); CHECK(won[0] >= 9 && won[1] < won[0] && plain > 0);
}

// Desiris lies in the middle of the last fight: nobody walks or leaps over her, and none of his blows comes near her. Whoever reads wins all the same.
void nobodyTouchesHerOnTheGround() {
    int won = 0, blows = 0, bends = 0, blades = 0, swords = 0; float near = 99, his = 99;
    for (int mode = 0; mode < 3; mode++) for (int seed = 1; seed <= 12; seed++) { World w; w.rng = seed * 7907; w.b.round = 10; w.laid = 1; w.laidX = .95f; w.laidZ = -1; w.p.x = 2.4f; w.p.z = 1.5f; w.mercy = 1; w.hush(); Enemy* k = w.spawn(K_KING, -3.4f, -1.6f, 23); k->var = 1; Vision v; if (mode == 2) w.startGrand(K_KING, 1);
        for (int i = 0; i < (mode ? 40 : 90) * HZ && !w.truce && w.p.st != P_DEAD; i++) { Input in; foresee(w, v, false); if (!mode) in = botPlay(w, v); else { w.p.hp = PLAYER_HP; w.canStrike = w.canBomb = 0; const float a = i * .013f + seed; in.mx = w.laidX + std::sin(a) * 1.0f - w.p.x; in.mz = w.laidZ + std::cos(a) * 1.0f - w.p.z; const float d = std::max(.01f, std::hypot(in.mx, in.mz)); in.mx /= d; in.mz /= d; in.dash = i % 70 == seed; }   // she always tries to walk, and to leap, over her
            const int was = k->st; w.step(in, nullptr); near = std::min(near, std::hypot(w.p.x - w.laidX, w.p.z - w.laidZ)); his = std::min(his, std::hypot(k->x - w.laidX, k->z - w.laidZ));
            if (k->st == E_STRIKE && !k->atk) { if (was != E_STRIKE) { blows++; bends += k->arc != 0; } CHECK(std::hypot(k->x + k->dx * .55f - w.laidX, k->z + k->dz * .55f - w.laidZ) > LAID_SAFE); }
            for (const Cut& q : w.c) if (q.on && q.foe) { blades++; CHECK(std::hypot(q.x - w.laidX, q.z - w.laidZ) > .95f + LAID_SAFE - .01f); } for (const Haz& h : w.h) if (h.on && h.kind == H_NEEDLE) { swords++; CHECK(std::hypot(h.x - w.laidX, h.z - w.laidZ) > h.r + LAID_SAFE - .3f); } }
        won += !mode && w.truce; }
    CHECK(near > LAID_R + .1f && his > LAID_R + .1f && blows > 100 && blades > 100 && swords > 100 && won >= 9); std::printf("solstice: Desiris on the ground: %d blows went round her (%d bent), Clare never nearer than %.2f m, the King %.2f; reading wins %d of 12\n", blows, bends, near, his, won);
}

// The long gallery: each of the old kings and queens is beaten by whoever reads, and each has one thing that needs no sword to be seen.
void theKingsBeforeHim() {
    struct Duel { const char* who; int a, b, hp; } D[] = {{"Oswin", K_GLUT, -1, 14}, {"Isaure", K_WALTZ, -1, 12}, {"Anselm", K_COWARD, -1, 7}, {"Bruno and Berthe", K_SPOUSE, K_CONSORT, 12}, {"Hilde", K_IRON, -1, 41}};
    auto hall = [](const Duel& d, int seed) { World w; w.rng = seed * 7919; w.b.x0 = -3.5f; w.b.x1 = 3.5f; w.b.z0 = -9; w.b.z1 = 9; w.p.z = 4; w.p.drawn = 1; if (d.a == K_IRON) w.mercy = 1; w.spawn((Kind)d.a, d.b < 0 ? 0 : -1.5f, -2, d.hp); if (d.b >= 0) w.spawn((Kind)d.b, 1.5f, -2, d.hp); return w; };
    for (const Duel& d : D) { int won[2] = {0, 0}, hurts[2] = {0, 0}, secs = 0; for (int mash = 0; mash < 2; mash++) for (int seed = 1; seed <= 12; seed++) { World w = hall(d, seed); Vision v; int i = 0; for (; i < 120 * HZ && w.foes() && !w.truce && w.p.st != P_DEAD; i++) { foresee(w, v, false); w.step(mash ? mashPlay(w) : botPlay(w, v), nullptr); } const bool ok = w.p.st != P_DEAD && (w.truce || !w.foes()); won[mash] += ok; hurts[mash] += w.hurtsTaken; if (!mash) secs += i / HZ; }
        std::printf("solstice: %s: reading wins %d of 12 (%d wounds, %d s), hammering %d (%d wounds)\n", d.who, won[0], hurts[0], secs / 12, won[1], hurts[1]); CHECK(won[0] >= 11 && hurts[0] < hurts[1]); CHECK(hurts[1] >= 24 && hurts[1] > 3 * hurts[0]); }
    for (const Duel& d : D) { World w = hall(d, 3); w.canStrike = w.canBomb = 0; Vision v; int hp = 0, stuck = 0, curtsy = 0, trips = 0, lands = 0; for (int i = 0; i < 40 * HZ; i++) { w.p.hp = PLAYER_HP; foresee(w, v, false); w.step(botPlay(w, v), nullptr); for (const Enemy& e : w.e) if (e.on && e.st == E_RECOVER && e.t == 1) { stuck += e.kind == K_GLUT && e.atk; curtsy += e.kind == K_WALTZ; trips += e.kind == K_COWARD && e.atk; lands += e.kind == K_IRON && e.atk; if (e.atk || e.kind == K_WALTZ) CHECK(phaseLen(e) >= HZ); } }
        for (const Enemy& e : w.e) if (e.on) hp += e.hp; if (d.a == K_GLUT) CHECK(stuck >= 2); if (d.a == K_WALTZ) CHECK(curtsy >= 4); if (d.a == K_COWARD) CHECK(trips >= 2); if (d.a == K_IRON) CHECK(lands >= 2); if (d.a == K_SPOUSE) CHECK(hp < 2 * d.hp); }   // she never strikes: they do it to themselves
}

// The Seamstress is a machine: nothing Clare does changes what she will do.
void theMachineNeverChangesHerMind() {
    World a; a.b.round = 8; a.p.z = 4; a.spawn(K_SEAM, 0, -5.6f);
    World b = a; b.p.x = -5; b.p.z = -1;
    for (int i = 0; i < 40 * HZ; i++) {
        a.p.hp = b.p.hp = PLAYER_HP;
        Input ia, ib; ib.mx = std::sin(i * .03f); ib.mz = std::cos(i * .05f); ib.dash = i % 50 == 0;
        a.step(ia, nullptr); b.step(ib, nullptr);
        bool same = a.e[0].x == b.e[0].x && a.e[0].z == b.e[0].z && a.e[0].st == b.e[0].st && a.e[0].t == b.e[0].t;
        for (int k = 0; k < MAX_HAZ; k++) same = same && a.h[k].on == b.h[k].on && a.h[k].t == b.h[k].t && a.h[k].x == b.h[k].x;
        if (!same) { CHECK(same); return; }
    }
    CHECK(a.e[0].st != E_DEAD);
}

// Strength is no use against her. Reading is.
void onlyReadingBeatsTheMachine() {
    auto seam = [](World& w) { w.b.round = 8; w.spawn(K_SEAM, 0, -5.6f, 32); };
    Score h = fights(12, false, seam), r = fights(12, true, seam, 120);
    std::printf("solstice: 12 duels with the Seamstress: hammering wins %d and lands %d cuts, reading the future wins %d\n", h.won, h.dealt, r.won);
    CHECK(h.won == 0);
    CHECK(h.dealt <= 12 * 32 / 2);   // a cut wounds her now, but whoever only hammers is far from enough
    CHECK(r.won >= 9);
}

// After too many defeats Desiris opens the ice on Spirolo's line, never under Clare; before that she does not.
// The great flake does not wound. A small piece holds Clare until just before the blow, a big one until it has fallen on her, and then the ice breaks and she is on her back.
const float WALKS = 4.3f / 60, P_WIDE = .15f;   // half of Clare, as the ice counts her
void theIceHolds() {
    auto held = [](bool big, bool leaps, int& hp, bool& broke, bool& fell, int& tugs) { World w; w.b.round = 10; w.p.z = 4; w.spawn(K_DESIRIS, 0, -4); w.startGrand(K_DESIRIS, 0); broke = fell = false; tugs = 0; int since = -1; const int start = w.p.hp;
        for (int i = 0; i < (big ? 420 : 200); i++) { std::vector<Ev> ev; if (i > 92 && big && !w.slapT) break; if (i == 90) { for (Haz& h : w.h) h.on = 0; Haz& h = w.h[0]; h = Haz(); h.on = 1; h.kind = H_ICE; h.x = w.p.x; h.z = w.p.z; h.r = big ? ICE_BIG : ICE_R; h.t = 1; } if (i < 90) w.p.inv = 2; if (i == 90) w.p.inv = 0; Input in; in.dash = leaps && i > 90 && i % 5 == 0; const float x = w.p.x, z = w.p.z; const bool was = w.p.held(); w.step(in, &ev); if (was && w.p.held()) CHECK(w.p.x == x && w.p.z == z);
            for (const Ev& q : ev) { broke |= q.k == EV_THAW && q.a; tugs += q.k == EV_TUG; if (q.k == EV_ICE) since = i; } fell |= w.p.st == P_HURT && w.p.fell; if (since == i) CHECK(w.p.hp == start); } hp = start - w.p.hp; CHECK(since > 0); };
    {   // a big one: she walks up to Clare, never in a hurry, and slaps her. Nothing else touches Clare before, and it is over soon after
        World w; w.b.round = 10; w.p.z = 6; Enemy* e = w.spawn(K_DESIRIS, 0, -7); w.startGrand(K_DESIRIS, 0); w.p.inv = 0; for (int i = 0; i < 3; i++) w.step(Input(), nullptr); Haz& h = w.h[0]; h = Haz(); h.on = 1; h.kind = H_ICE; h.x = w.p.x; h.z = w.p.z; h.r = ICE_BIG; h.t = 1; const int start = w.p.hp; int slap = -1, over = -1; float fast = 0, near = 99;
        for (int i = 0; i < 60 * 8 && over < 0; i++) { std::vector<Ev> ev; const float x = e->x, z = e->z; const bool was = w.p.held(); w.step(Input(), &ev); if (was && w.slapT > 2) fast = std::fmax(fast, std::hypot(e->x - x, e->z - z) * 60); for (const Ev& q : ev) if (q.k == EV_SLAP) { slap = i; near = std::hypot(e->x - w.p.x, e->z - w.p.z); } if (slap < 0) CHECK(w.p.hp == start); if (slap >= 0 && !w.slapT) over = i; }
        CHECK(slap > 60 * 3 && slap < 60 * 7 && over > slap && over < slap + 90); CHECK(fast > .5f && fast < 1.5f); CHECK(near < 1.3f); CHECK(w.p.hp == start - 1); }
    {   // the big pieces that are for her: one on the very place where she stands, then others where she is likely to go. Whoever stays is slapped, whoever runs straight on often is; whoever looks at the ground is not
        enum { STAYS, RUNS, LATE, LOOKS, HOWS }; int slapped[HOWS] = {0, 0, 0, 0}; for (int how = 0; how < HOWS; how++) for (int seed = 1; seed <= 24; seed++) { World w; w.rng = seed; w.b.round = 10; w.canDash = 1; w.p.x = std::sin(seed * 1.f) * 5; w.p.z = 3 + std::cos(seed * 1.f); w.spawn(K_DESIRIS, 0, -4); w.startGrand(K_DESIRIS, 0); bool slap = false; int seen = -1; const float way = seed * .7854f;
            for (int i = 0; i < 132; i++) { if (i < 48) w.p.inv = 2; if (i == 48) w.p.inv = 0; Input in; for (Haz& h : w.h) if (h.on && (h.kind == H_ICE || h.kind == H_PUSH)) { if (h.from != FOR_HER) h.on = 0; else if (seen < 0) seen = i; }
                if (how == RUNS) { in.mx = std::sin(way); in.mz = std::cos(way); }
                if (how == LATE && seen >= 0 && i >= seen + 46) in.mx = 1;
                if (how == LOOKS && seen >= 0 && i >= seen + 14) {   // the nearest place where nothing will come down on her, now or on the way
                    auto fine = [&](float a, float d) { const float ex = w.p.x + std::sin(a) * d, ez = w.p.z + std::cos(a) * d; if (std::hypot(ex, ez) > 9.4f) return false; for (const Haz& h : w.h) if (h.on && h.kind == H_ICE && h.t >= 0) { const float u = std::fmin(d, std::fmax(0.f, h.t - 3.f) * WALKS); if (std::hypot(w.p.x + std::sin(a) * u - h.x, w.p.z + std::cos(a) * u - h.z) < h.r + P_WIDE + .1f ) return false; } return true; };
                    if (!fine(0, 0)) { bool found = false; for (float d = .25f; d <= 6 && !found; d += .25f) for (int q = 0; q < 24 && !found; q++) if (fine(q * .2618f, d)) { in.mx = std::sin(q * .2618f); in.mz = std::cos(q * .2618f); found = true; } } }
                w.step(in, nullptr); slap |= w.slapT > 0; } slapped[how] += slap; CHECK(seen > 0); }
        std::printf("solstice: the big pieces are for her, 24 times: stands still %d, runs straight on %d, leaves too late %d, looks at the ground (no leap) %d\n", slapped[STAYS], slapped[RUNS], slapped[LATE], slapped[LOOKS]); CHECK(slapped[STAYS] == 24); CHECK(slapped[LATE] == 24); CHECK(slapped[RUNS] >= 8); CHECK(slapped[LOOKS] <= 2); }
    int lost, tugs; bool broke, fell; held(true, true, lost, broke, fell, tugs); CHECK(lost == 1 && broke && fell && tugs > 3); held(false, true, lost, broke, fell, tugs); CHECK(lost == 0 && !broke && !fell); held(false, false, lost, broke, fell, tugs); CHECK(lost == 1 && !broke && fell);
}
// Once he has fallen, Spirolo runs where there is no hole; one that opens after he has chosen, he does not see.
void spiroloLearns() {
    auto run = [](bool wary, int when) { World w; w.ice = 1; w.b.round = 10; w.p.z = 5; w.p.hp = 99; Enemy* e = w.spawn(K_SPIROLO, 0, -4); e->var = wary; e->hp = 9; int winds = 0, trips = 0, aim = -1;
        for (int i = 0; i < 60 * 20 && !trips; i++) { std::vector<Ev> ev; w.p.inv = 999; auto open = [&](float x, float z) { for (Haz& h : w.h) if (!h.on) { h = Haz(); h.on = 1; h.kind = H_HOLE; h.x = x; h.z = z; h.r = 1.15f; h.t = 600; break; } };
            if (when == 0 && i % 500 == 0) { for (Haz& h : w.h) h.on = 0; open(0, 2.6f); } if (aim >= 0 && --aim == 0) open(e->x + e->dx * 3.5f, e->z + e->dz * 3.5f);
            w.step(Input(), &ev); for (const Ev& q : ev) { if (q.k == EV_WIND) { winds++; if (when == 1 && !e->atk) aim = 70; } trips += q.k == EV_TRIP; } }
        CHECK(winds > 0); return trips; };
    CHECK(run(false, 0) > 0); CHECK(run(true, 0) == 0); CHECK(run(true, 1) > 0);
}
// A bomb leaves a hole in the ice of the lake, in the duel with Desiris too: it stuns her all the same, but the hole is in the way of Clare alone (the user wants it so).
void theHolesAreForClareAlone() {
    { World w; w.ice = 1; w.b.round = 10; w.p.x = 6; w.p.z = 6; w.spawn(K_DESIRIS, 0, -6); Haz& h = w.h[0]; h = Haz(); h.on = 1; h.kind = H_HOLE; h.x = 6; h.z = 6; h.r = 1.15f; h.t = 600; w.step(Input(), nullptr); CHECK(w.hurtsTaken == 1); }
    { World w; w.ice = 1; w.b.round = 10; w.p.z = 6; Enemy* e = w.spawn(K_DESIRIS, 0, -3, 36); CHECK(e != nullptr); const int hp = e->hp; int held = 0; for (int i = 0; i < 60 * 12; i++) { w.p.inv = 999; Haz& h = w.h[0]; h = Haz(); h.on = 1; h.kind = H_HOLE; h.x = e->x; h.z = e->z; h.r = 1.15f; h.t = 500; w.step(Input(), nullptr); held += e->st == E_STUN; } CHECK(held == 0 && e->hp == hp); }
    { World w; w.ice = 1; w.b.round = 10; w.p.z = 6; Enemy* e = w.spawn(K_DESIRIS, 0, -3, 36); for (int i = 0; i < 40; i++) w.step(Input(), nullptr); Bomb& q = w.o[0]; q = Bomb(); q.on = 1; q.x = e->x; q.z = e->z; q.t = 1; w.step(Input(), nullptr); bool hole = false; for (const Haz& h : w.h) hole |= h.on && h.kind == H_HOLE; CHECK(hole); CHECK(e->st == E_STUN || e->dazed()); }
}
void desirisHelpsWhoeverInsists() {
    for (int help = 0; help < 2; help++) { World w; w.ice = 1; w.help = (uint8_t)help; w.p.x = 0; w.p.z = 5; w.p.hp = 99; Enemy* e = w.spawn(K_SPIROLO, 0, -4); CHECK(e != nullptr); int holes = 0, trips = 0; bool under = false;
        for (int i = 0; i < 60 * 30; i++) { std::vector<Ev> ev; w.p.inv = 999; w.step(Input(), &ev); for (const Ev& q : ev) { if (q.k == EV_HOLE) { holes++; under |= std::hypot(q.x - w.p.x, q.z - w.p.z) < 1.4f; } trips += q.k == EV_TRIP; } }
        CHECK(!under); if (help) { CHECK(holes > 0); CHECK(trips > 0); } else { CHECK(holes == 0); CHECK(trips == 0); } }
}

// Off the road, the ground is a union of ribbons: one never leaves it, and passes from one to the next.
void theRibbonsHold() {
    const Lane L[3] = {{0, 5, 0, -5, 2}, {0, -5, 9, -5, 1.5f}, {9, -5, 9, -5, 3}};
    World w; w.ally = w.canDash = 1; w.b.lanes = L; w.b.nl = 3; w.p.x = 0; w.p.z = 4; uint32_t r = 7; float far = -9; bool crossed = false;
    for (int i = 0; i < 60 * 240; i++) { Input in; if (i % 40 == 0) r = r * 1664525u + 1013904223u; in.mx = ((r >> 8) % 201) / 100.f - 1; in.mz = ((r >> 16) % 201) / 100.f - 1; in.dash = i % 97 == 0; w.step(in, nullptr); if (w.p.st != P_DASH) far = std::fmax(far, laneDist(L, 3, w.p.x, w.p.z)); if (w.p.x > 8) crossed = true; }
    CHECK(far < 0);
    CHECK(crossed);
    CHECK(laneDist(L, 3, 0, 0) < -1.9f && laneDist(L, 3, 5, 0) > 2.9f);
}

// A straw man keeps his rail, and the future Clare sees of him is certain: a bomb thrown at it lands.
void theStrawManIsWhereSheSaw() {
    World w; w.ally = w.canBomb = 1; w.p.x = 0; w.p.z = 3; w.p.dz = -1; w.p.dx = 0; CHECK(w.dummy(0, 0, 1, 0, 3, 3) != nullptr);
    for (int i = 0; i < 50; i++) w.step(Input(), nullptr); World f = w; for (int i = 0; i < HORIZON; i++) f.stepWorld(nullptr);
    float seen = f.e[0].x; Input in; in.bomb = true; w.step(in, nullptr); for (int i = 1; i < HORIZON - 1; i++) w.step(Input(), nullptr);
    CHECK(std::fabs(w.e[0].x - seen) < .15f); CHECK(std::fabs(w.e[0].x) <= 3.01f && w.e[0].z == 0);
    for (int i = 0; i < 6; i++) w.step(Input(), nullptr); CHECK(w.foes() == 0); CHECK(w.p.hp == PLAYER_HP);
}

// The screen speaks of what the player holds: no text names a key by itself, and every control has its word on every device.
void theScreenNamesTheRightButton() {
    CHECK(spell("{strike} - talk", D_KEYS, true) == "ESPACE - talk"); CHECK(spell("{dash}, then {bomb}", D_XBOX, false) == "B, then Y"); CHECK(spell("{bomb} {dash}", D_KEYS, true) == "Z X"); CHECK(spell("{sight}", D_KEYS, false) == "{sight}");   /* the Sight has no button any more */ CHECK(spell("{dash}", D_PS, true) == "ROND"); CHECK(spell("{strike}", D_SWITCH, false) == "B"); CHECK(spell("{full}", D_KEYS, true) == "F"); CHECK(spell("{full}", D_PS, false) == "R3");
    KEYSET = 1; CHECK(spell("{walk}: {strike}, {bomb}, {dash}", D_KEYS, false) == "WASD: SPACE, P, O"); CHECK(spell("{strike}", D_XBOX, false) == "A"); KEYSET = 0; CHECK(spell("{walk}", D_KEYS, true) == "FLÈCHES");   // whoever walks with WASD has O and P beside each other
    // Q and E turn; TAB goes from the arrows to WASD, to ZQSD, and back; whoever types on an AZERTY keyboard is recognised
    CHECK(spell("{turn}", D_KEYS, false) == "Q / E"); nextKeys(); CHECK(spell("{walk} {turn}", D_KEYS, true) == "WASD Q / E"); nextKeys(); CHECK(spell("{walk} {turn} {dash} {bomb}", D_KEYS, true) == "ZQSD A / E O P"); nextKeys(); CHECK(spell("{walk} {turn}", D_KEYS, false) == "ARROWS Q / E");
    learned('A', 'Q'); CHECK(LAYOUT == 2 && spell("{turn} {bomb}", D_KEYS, true) == "A / E W"); learned('W', 'W'); CHECK(LAYOUT == 1 && spell("{turn} {bomb}", D_KEYS, true) == "Q / E Z"); LAYOUT = 0;
    CHECK(spell("{strike} {bomb} {dash}", D_REMOTE, true) == "OK PLAY >>"); CHECK(spell("{walk}", D_REMOTE, true) == "FLÈCHES");   // the remote of a television
    CHECK(spell("no key", D_PS, false) == "no key"); CHECK(spell("{nothing} {", D_PS, false) == "{nothing} {");
    CHECK(padNamed("Xbox 360 Controller (XInput STANDARD GAMEPAD)") == D_XBOX); CHECK(padNamed("Xbox Wireless Controller") == D_XBOX); CHECK(padNamed("Wireless Controller (STANDARD GAMEPAD Vendor: 054c Product: 0ce6)") == D_PS); CHECK(padNamed("057e-2009-Pro Controller") == D_SWITCH); CHECK(padNamed(nullptr) == D_XBOX);
    int controls = 0;
    for (const char* file : {"src/levels/solstice/story.txt", "src/levels/solstice/world.txt"}) { std::ifstream f(file); CHECK(f.good()); std::string l;
        while (std::getline(f, l)) { if (l.empty() || l[0] == '#') continue; controls += l.find('{') != std::string::npos;
            for (int d = 0; d < D_COUNT; d++) for (bool fr : {false, true}) CHECK(spell(l, d, fr).find('{') == std::string::npos);
            for (const char* key : {"SPACE", "ESPACE", "SHIFT", "MAJ ", "MAJ)", "WASD", "ZQSD", " X:", " X :", "Hold E", "Maintiens E", "right click", "clic droit"}) CHECK(l.find(key) == std::string::npos); } }
    CHECK(controls >= 15);
}

// The songs are the composer's own files: every note on the sixteenth, every band has something to play, and every drum is known.
void theSongsAreTheComposers() {
    const size_t NOTES[st::SONG_COUNT] = {2162, 1307, 1588, 782, 768, 1265, 287};
    for (int q = 0; q < st::SONG_COUNT; q++) { const st::Song& song = st::SONGS[q];
        std::ifstream f(song.file, std::ios::binary); CHECK(f.good()); std::vector<unsigned char> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        std::vector<st::MidiNote> n; int ticks = 0; CHECK(st::readMidi(d.data(), d.size(), n, ticks)); CHECK(ticks == 96); CHECK(n.size() == NOTES[q]);
        int voice[st::V_COUNT + 1] = {0}, last = 0; const int bar = ticks * song.beats;
        for (const st::MidiNote& m : n) { CHECK(m.track >= 1 && m.track <= st::V_COUNT); CHECK(m.len > 0); CHECK(m.at * st::BEAT_STEPS % ticks == 0); voice[m.track]++; last = std::max(last, m.at / bar);
            if (m.track == song.drums) { bool known = false; for (const st::Hit& h : song.kit) known |= h.what && h.key == m.key; CHECK(known); } }
        if (q == st::SONG_KNIGHTS) { for (int v = 1; v <= st::V_COUNT; v++) CHECK(voice[v] > 50); const int opening[] = {60, 64, 67, 55, 59, 62, 57, 60, 64}; int k = 0; for (const st::MidiNote& m : n) if (m.track == st::V_ARP + 1 && k < 9) CHECK(m.key == opening[k++]); }   // C E G, G B D, A C E
        for (const st::Band& b : st::BANDS) if (b.song == q) { CHECK(b.start >= 0 && b.from < b.to && b.start < b.to && b.to <= last + 2); for (int v = 0; v < st::V_COUNT; v++) if (v + 1 != song.drums) CHECK((b.part[v].who == st::PL_NONE) == (voice[v + 1] == 0) || q == st::SONG_KNIGHTS);
            if (!song.drums && b.drum > 0) { CHECK(std::strlen(b.skin) == (size_t)song.beats * st::BEAT_STEPS); CHECK(std::strlen(b.tick) == (size_t)song.beats * st::BEAT_STEPS); } }
        CHECK(!st::readMidi(d.data(), 40, n, ticks)); CHECK(!st::readMidi(d.data(), 0, n, ticks)); }   // a broken file is refused, not played
    for (const st::Take& t : st::TAKES) { std::ifstream f(t.file, std::ios::binary); CHECK(f.good()); CHECK(t.speed > .5f && t.speed < 2 && t.gain > 0); }
}

// Whoever speaks has the face that the text asks for (a passer-by of the white city once took the name, and so the face, of Darius).
void everyFaceIsTheirOwn() {
    int asked = 0; for (const char* file : {"src/levels/solstice/story.txt", "src/levels/solstice/world.txt"}) { std::ifstream f(file); CHECK(f.good()); std::string l;
        while (std::getline(f, l)) { size_t a = l.find("say "); if (a == std::string::npos || (a && l[a - 1] != ' ') || l[0] == '#') continue; a += 4; const size_t b = l.find(' ', a); if (b == std::string::npos || b + 1 >= l.size() || l[b + 1] != '[') continue;
            const std::string who = l.substr(a, b - a), expr = l.substr(b + 2, l.find_first_of(">]", b) - b - 2); for (const sol::FaceDef& d : sol::FACES) if (who == d.name) { asked++; bool has = false; for (int i = 0; i < d.n; i++) has |= expr == d.expr[i]; if (who == "desiris") for (const sol::FaceDef& g : sol::FACES) if (!std::strcmp(g.name, "wheel")) for (int i = 0; i < g.n; i++) has |= expr == g.expr[i];   /* in the white city she has another face */ if (!has) std::printf("%s: %s has no face '%s'\n", file, who.c_str(), expr.c_str()); CHECK(has); } } }
    std::printf("solstice: %d expressions asked for\n", asked); CHECK(asked > 200);
}

}  // namespace

// The rush is a leap: over what is low and over holes when there is ground behind, never through a wall.
static void sheLeaps() {
    auto after = [](std::vector<Solid> S, bool leap, float x1) {
        World w; w.b.x0 = -9; w.b.x1 = x1; w.b.solids = S.data(); w.b.n = (int)S.size(); w.canDash = 1; w.p.x = w.p.z = 0; float top = 0;
        for (int i = 0; i < 40; i++) { Input in; in.mx = i < 20 ? 1.f : 0.f; in.dash = leap && i == 2; w.step(in, nullptr); top = std::fmax(top, w.p.height()); }
        CHECK(leap ? top > .9f : top == 0); return w.p.x; };
    std::vector<Solid> low, wall; for (int k = -8; k <= 8; k++) { low.push_back({1.4f, k * .4f, .34f, true}); wall.push_back({1.4f, k * .4f, .34f}); }
    CHECK(after(low, false, 9) < 1.4f); CHECK(after(low, true, 9) > 1.8f);   // she walks into it; she leaps over it
    CHECK(after(wall, true, 9) < 1.4f);                                       // not over a wall
    CHECK(after(low, true, 1.9f) < 1.4f);                                     // nor where there is nowhere to land
    const Lane L[2] = {{-3, 0, 1, 0, 1}, {4.2f, 0, 8, 0, 1}}; World w; w.b.lanes = L; w.b.nl = 2; w.canDash = 1; w.p.x = 1.2f; w.p.z = 0; w.p.dx = 1; w.p.dz = 0;
    for (int i = 0; i < 30; i++) { Input in; in.mx = i < 16 ? 1.f : 0.f; in.dash = i == 1; w.step(in, nullptr); }
    CHECK(w.p.x > 3.2f);                                                      // from one ribbon to the next
}

// What she takes between two chapters: each changes one thing, by a lot, and nothing else.
void eachThreadIsOneThing() {
    const char* WHAT[13] = {"walk", "leap", "leaps", "reach", "cut", "blast", "bombs", "early", "spared", "sight", "gain", "ahead", "slowed"};
    const int OF[13] = {GF_STRIDE, GF_FAR, GF_AGAIN, GF_REACH, GF_FORCE, GF_BLAST, GF_VOLLEY, GF_ECHO, GF_VEIL, GF_LONG, GF_SOON, GF_EYE, GF_QUICK};
    auto measure = [](uint32_t gifts, float* m) {
        auto bare = [&] { World w; w.b.x0 = w.b.z0 = -90; w.b.x1 = w.b.z1 = 90; w.p.gifts = gifts; w.p.x = w.p.z = 0; w.p.dx = 0; w.p.dz = -1; w.canDash = w.canBomb = w.canStrike = 1; return w; };
        auto foe = [&](float z, int hp) { World w = bare(); Enemy* e = w.spawn(K_BRUTE, 0, z, hp); e->st = E_IDLE; return w; }; auto still = [](World& w) { w.e[0].st = E_IDLE; w.e[0].t = 0; };
        { World w = bare(); Input in; in.mx = 1; for (int i = 0; i < 60; i++) w.step(in, nullptr); m[0] = w.p.x; }
        { World w = bare(); w.sightOk = 1; w.p.meter = 1; w.p.sight = 1; Input in; in.mx = 1; for (int i = 0; i < 60; i++) w.step(in, nullptr); CHECK(w.p.sight); m[12] = w.p.x / m[0]; }   // how fast she walks among slow things
        { World w = bare(); Input in; in.mx = 1; in.dash = true; w.step(in, nullptr); const float x = w.p.x; while (w.p.st == P_DASH) w.step(Input(), nullptr); m[1] = w.p.x - x; }
        { World w = bare(); int n = 0; std::vector<Ev> ev; Input in; in.dash = true; for (int i = 0; i < 6 * HZ; i++) { ev.clear(); w.step(in, &ev); for (const Ev& q : ev) n += q.k == EV_DASH; } m[2] = (float)n; }
        m[3] = 0; for (float z = 1; z < 7; z += .05f) { World w = foe(-z, 90); Input in; in.strike = true; for (int i = 0; i < 14; i++) { still(w); w.step(i ? Input() : in, nullptr); } if (w.e[0].hp < 90) m[3] = z; }
        { World w = foe(-1.4f, 90); const float was = w.p.meter; Input in; in.strike = true; for (int i = 0; i < 14; i++) { still(w); w.step(i ? Input() : in, nullptr); } m[4] = 90.f - w.e[0].hp; m[10] = w.p.meter - was; }
        m[5] = 0; for (float d = .1f; d < 6; d += .05f) { World w = foe(-40, 90); w.o[0].on = 1; w.o[0].t = 1; w.o[0].x = 9; w.o[0].z = 0; w.e[0].x = 9 + d; w.e[0].z = 0; still(w); w.step(Input(), nullptr); if (w.e[0].dazed()) m[5] = d; }
        { World w = foe(-9, 90); Input in; in.strike = true; for (int i = 0; i < 2 * CUT_T + 20; i++) { still(w); w.step(i ? Input() : in, nullptr); } w.e[0].x = w.waits[0].x; w.e[0].z = -1.2f; for (int i = 0; i < 4; i++) { still(w); w.step(Input(), nullptr); } m[7] = 1.f + (90 - w.e[0].hp) + w.e[0].part / 100.f; }   // she struck where nobody was yet: whoever comes there is hit, half as hard
        { World w = bare(); int n = 0; Input in; in.bomb = true; for (int i = 0; i < 12 * HZ; i++) { const int was = w.p.bombCd; w.step(in, nullptr); n += w.p.bombCd > was; } m[6] = (float)n; }
        { World w = bare(); w.h[0].on = 1; w.h[0].kind = H_NEEDLE; w.h[0].t = 1; w.h[0].r = 2; int n = 0; for (int i = 0; i < 6 * HZ; i++) { w.step(Input(), nullptr); n += w.p.inv > 0; } CHECK(w.p.hp == PLAYER_HP - 1); m[8] = (float)n; }
        { World w = bare(); w.sightOk = 1; w.p.meter = 1; w.p.sight = 1; int n = 0; while (w.p.sight && n < 60 * HZ) { w.step(Input(), nullptr); n++; } m[9] = (float)n; }
        { World w = bare(); w.b.x0 = w.b.z0 = -9; w.b.x1 = w.b.z1 = 9; w.p.z = 4; w.spawn(K_LANCER, 0, -1); int far = 0; Vision v; for (int i = 0; i < 9 * HZ; i++) { w.p.hp = PLAYER_HP; foresee(w, v, false); for (const Blow& b : v.blows) far = std::max(far, b.in); w.step(Input(), nullptr); } m[11] = (float)far; } };
    float plain[13], m[13]; measure(0, plain);
    for (int g = 0; g < 13; g++) { measure(1u << OF[g], m); for (int k = 0; k < 13; k++) { const float r = m[k] / plain[k]; if (k == g) { std::printf("solstice: thread %-6s x%.2f\n", WHAT[k], r); CHECK(r >= 1.35f); } else { if (std::fabs(r - 1) > .02f) std::printf("solstice: %s also changes %s: %.2f\n", WHAT[g], WHAT[k], r); CHECK(std::fabs(r - 1) <= .02f); } } }
}

// The last soldier of the first road is on his knees: he never strikes, a bomb does not kill him, one cut does.
void theOneOnHisKnees() {
    auto world = [] { World w; w.b.x0 = w.b.z0 = -20; w.b.x1 = w.b.z1 = 20; w.p.x = w.p.z = 0; w.p.dx = 0; w.p.dz = -1; Enemy* e = w.spawn(K_GUARD, 0, -1.3f, 1); e->knelt = 1; e->st = E_IDLE; return w; };
    { World w = world(); const int hp = w.p.hp; for (int i = 0; i < 1200; i++) w.step(Input(), nullptr); CHECK(w.e[0].on && w.e[0].st == E_IDLE && w.p.hp == hp); }
    { World w = world(); Input in; in.bomb = true; for (int i = 0; i < 600; i++) w.step(i ? Input() : in, nullptr); CHECK(w.e[0].on && w.e[0].st == E_IDLE); }
    { World w = world(); Input in; in.strike = true; for (int i = 0; i < 40; i++) w.step(i ? Input() : in, nullptr); CHECK(w.foes() == 0); } }

// The chair with wheels turns on the spot, and whoever pushes it walks round behind it (the user: "faut tourner autour de la chaise, pas autour de Clare").
void theChairTurnsOnTheSpot() {
    World w; w.b.x0 = w.b.z0 = -20; w.b.x1 = w.b.z1 = 20; w.chair = .7f; w.p.dx = 0; w.p.dz = -1; const float cx = w.p.x + w.p.dx * w.chair, cz = w.p.z + w.p.dz * w.chair; Input back; back.mz = 1; back.mx = .02f; float far = 0; int turned = 0;
    for (int i = 0; i < 60 && !turned; i++) { w.step(back, nullptr); if (w.p.dz < -.2f) far = std::max(far, std::hypot(w.p.x + w.p.dx * w.chair - cx, w.p.z + w.p.dz * w.chair - cz)); if (w.p.dz > .99f) turned = i; } CHECK(far < .02f); CHECK(turned > 15 && turned < 50);
    for (int i = 0; i < 60; i++) w.step(back, nullptr); CHECK(w.p.z > cz + 1);   // then it rolls
    const Solid wall[1] = {{w.p.x, w.p.z + 4, .5f, false}}; w.b.solids = wall; w.b.n = 1; for (int i = 0; i < 200; i++) { w.step(back, nullptr); CHECK(std::hypot(w.p.x + w.p.dx * w.chair - wall[0].x, w.p.z + w.p.dz * w.chair - wall[0].z) > .5f + .30f); } }

// The platforms: a leap goes up one storey and lands on the table; two storeys are a wall; over the edge one comes down, unhurt.
void aLeapGoesUpOneStorey() {
    World w; w.b.x0 = w.b.z0 = -20; w.b.x1 = w.b.z1 = 20; w.canDash = 1; w.nDecks = 2; w.decks[0] = {0, 0, 1.2f, 1}; w.decks[1] = {0, -3.6f, 1.2f, 2}; w.p.z = 3; w.p.dx = 0; w.p.dz = -1; const int hp = w.p.hp;
    Input go; go.mz = -1; for (int i = 0; i < 90; i++) w.step(go, nullptr); CHECK(w.p.lvl == 0 && w.p.z > 1.2f);   // on foot, it is a wall
    auto leap = [&] { Input in; in.mz = -.2f; in.dash = true; w.step(in, nullptr); for (int i = 0; i < 45; i++) w.step(Input(), nullptr); };
    leap(); CHECK(w.p.lvl == 1 && std::hypot(w.p.x, w.p.z) < 1.2f); leap(); CHECK(w.p.lvl == 2 && std::hypot(w.p.x, w.p.z + 3.6f) < 1.2f); CHECK(w.storey() == 2 * STOREY);
    Input side; side.mx = 1; for (int i = 0; i < 60; i++) w.step(side, nullptr); CHECK(w.p.lvl == 0 && w.p.hp == hp);
    World v = w; v.p = Player(); v.p.x = 0; v.p.z = -.5f - 6.5f; v.p.dx = 0; v.p.dz = 1; v.p.lvl = 0; Input up; up.mz = .2f; up.dash = true; v.step(up, nullptr); for (int i = 0; i < 45; i++) v.step(Input(), nullptr); CHECK(v.p.lvl == 0);   // from the ground, nobody reaches the second storey
    for (int fast = 0; fast < 2; fast++) { World r; r.b.x0 = r.b.z0 = -20; r.b.x1 = r.b.z1 = 20; r.canDash = 1; r.nDecks = 1; r.decks[0] = {0, 0, 1.3f, 1}; r.p.z = 3; if (fast) r.p.gifts |= 1u << GF_STRIDE;   // running against it, at twice her speed too: she goes up
        Input run; run.mz = -1; for (int i = 0; i < 90; i++) r.step(run, nullptr); run.dash = true; r.step(run, nullptr); for (int i = 0; i < 45; i++) r.step(Input(), nullptr); CHECK(r.p.lvl == 1); } }

// The lake of lava: a leap towards a stone lands on it, the stone gives under her, and a leap where there is none is the last one.
void theStonesGiveWay() {
    static const Lane banks[2] = {{0, 4, 0, 0, 2}, {0, -11, 0, -16, 2}}, lava[1] = {{0, -5.5f, 0, -5.5f, 7}};
    auto world = [] { World w; w.b.x0 = w.b.z0 = -20; w.b.x1 = w.b.z1 = 20; w.b.lanes = banks; w.b.nl = 2; w.b.lava = lava; w.b.nLava = 1; w.p.z = -1.6f; w.p.dx = 0; w.p.dz = -1; w.nStones = 2; w.stones[0] = {.6f, -4.6f, 1, 60}; w.stones[1] = {-.4f, -7.6f, 1, 60}; return w; };
    auto run = [](World& w, float mx, float mz, bool dash, int n) { Input in; in.mx = mx; in.mz = mz; in.dash = dash; for (int i = 0; i < n; i++) { w.step(in, nullptr); in = Input(); } };
    { World w = world(); Input in; in.mz = -1; for (int i = 0; i < 120; i++) w.step(in, nullptr); CHECK(w.p.st == P_FREE && w.p.z > -1.75f); }        // nobody walks into it
    { World w = world(); run(w, 0, -1, true, 36); CHECK(w.p.stone == 1); run(w, 0, -1, true, 36); CHECK(w.p.stone == 2); run(w, 0, -1, true, 36); CHECK(!w.p.stone && w.p.st == P_FREE && w.p.z < -9); }
    { World w = world(); run(w, 0, -1, true, 36); run(w, 0, 0, false, 80); CHECK(w.p.burnt && w.p.st == P_DEAD && w.p.hp == 0); }                    // she has stood there too long
    { World w = world(); run(w, 0, -1, true, 36); run(w, 1, 0, true, 30); CHECK(w.p.burnt); }                                                          // nothing on that side
    { World w = world(); run(w, 0, -1, true, 36); run(w, 0, 1, true, 330); CHECK(w.p.st == P_FREE && bears(w.stones[0], w.wtick) && !w.stones[0].t); }   // back on the bank, and the stone comes up again
}

// The cut that draws her sword is worth many, and goes through a guard; those that follow are the usual ones. THE SHEATH puts it back once she has stood still long enough, in a fight only.
void theFirstCutIsTheOne() {
    auto cut = [](World& w) { const int was = w.e[0].hp; Input in; in.strike = true; for (int i = 0; i < 60; i++) { w.e[0].st = E_MOVE; w.e[0].t = 0; w.e[0].x = 0; w.e[0].z = -1.3f; w.p.x = w.p.z = 0; w.p.hp = 5; w.step(i ? Input() : in, nullptr); } return was - w.e[0].hp; };
    auto world = [](uint32_t gifts, int kind) { World w; w.b.x0 = w.b.z0 = -20; w.b.x1 = w.b.z1 = 20; w.p.x = w.p.z = 0; w.p.dx = 0; w.p.dz = -1; w.p.gifts = gifts; w.p.drawn = 0; w.spawn(kind, 0, -1.3f, 90); return w; };
    { World w = world(0, K_GUARD); CHECK(cut(w) == FIRST_K); CHECK(w.p.drawn == 1); CHECK(cut(w) == 1); }
    { World w = world(1u << GF_FIRST, K_GUARD); CHECK(cut(w) == FIRST_MORE); CHECK(cut(w) == 1); }
    { World w = world(0, K_KING); w.row = ROW_MOST; w.breath = 60; CHECK(cut(w) == FIRST_K * BIG_K); }                     // and with the three diamonds lit
    for (int has = 0; has < 2; has++) { World w = world(has ? 1u << GF_SHEATH : 0, K_BRUTE); w.p.drawn = 1; auto wait = [&](int n, bool move) { for (int i = 0; i < n; i++) { w.e[0].st = E_MOVE; w.e[0].t = 0; w.e[0].x = 0; w.e[0].z = -9; w.p.hp = 5; Input in; in.mx = move ? .5f : 0; w.step(in, nullptr); } };
        wait(STILL_T - 5, false); CHECK(w.p.drawn == 1); wait(1, true); wait(STILL_T - 5, false); CHECK(w.p.drawn == 1);   // one step, and she has to begin again
        wait(10, false); CHECK(w.p.drawn == !has); CHECK(cut(w) == (has ? FIRST_MORE : 1)); CHECK(!w.p.rested && w.p.drawn); }   // and that rest is worth one great cut
    { World w = world(1u << GF_SHEATH, K_GUARD); w.e[0].on = 0; w.p.drawn = 1; for (int i = 0; i < STILL_T * 2; i++) w.step(Input(), nullptr); CHECK(w.p.drawn == 1); }   // nobody to fight: it is not the thread that puts it back
}

// Fewer pixels, never fewer frames; and two bad seconds (a busy computer) must not switch that off for the rest of the game, nor leave the picture blurred.
void aSlowMachineGetsFewerPixels() {
    const float top = .8f, low = .45f; int changes = 0; double shown = 0;
    // `cost`: seconds for a whole picture; `screen`: the least time between two
    auto play = [&](Fit& f, double secs, double cost, double screen) { int n = 0; changes = 0; for (double t = 0; t < secs; n++) { const double dt = std::max(screen, cost * f.quality * f.quality / (top * top)); changes += f.feed(dt, top, low); t += dt; } shown = n / secs; };
    Fit fast; fast.full(top); play(fast, 60, .009, 1 / 60.); CHECK(changes == 0 && fast.quality == top);
    Fit weak; weak.full(top); play(weak, 10, .026, 1 / 60.); play(weak, 10, .026, 1 / 60.); CHECK(shown > 55 && weak.quality < top && weak.quality >= low);
    Fit busy; busy.full(top); play(busy, 6, 0, 1 / 30.); CHECK(busy.quality == top);                                        // pixels were not to blame: given back
    play(busy, 40, .026, 1 / 60.); play(busy, 10, .026, 1 / 60.); CHECK(shown > 55 && busy.quality < top);                  // and it still helps in a heavy place
    for (int k = 0; k < 6; k++) { busy.again(top); play(busy, 5, .009, 1 / 60.); } CHECK(busy.quality == top);              // sharp again a few places later
    Fit slow; slow.full(top); play(slow, 1200, 0, 1 / 30.); CHECK_MSG(changes <= 24, "a slow screen: the picture must not keep changing"); CHECK(slow.quality == top);
}

// The Sight slows the world, never the picture: whoever walks is drawn a little further in every one of them, and no clock ever jumps.
void theSlowWorldIsSmooth() {
    World w; w.b.x0 = w.b.z0 = -20; w.b.x1 = w.b.z1 = 20; w.p.z = 9; w.canStrike = w.canDash = w.canBomb = 1; w.sightOk = 1; w.spawn(K_GUARD, -3, -8); w.spawn(K_LANCER, 3, -8); for (int i = 0; i < 70; i++) w.step(Input(), nullptr); w.p.sight = 1; w.p.meter = 1;
    Between was, is; int still = 0, moved = 0; float most = 0, tick = 0; was.set(w, (w.tick % SIGHT_SLOW) / (float)SIGHT_SLOW);
    for (int i = 0; i < 120; i++) { const World before = w; w.step(Input(), nullptr); is.set(w, (w.tick % SIGHT_SLOW) / (float)SIGHT_SLOW); if (!w.p.sight) break;
        for (int q = 0; q < 2; q++) { const float d = std::hypot(is.e[q].x - was.e[q].x, is.e[q].z - was.e[q].z), step = std::hypot(w.e[q].x - before.e[q].x, w.e[q].z - before.e[q].z); tick = std::max(tick, step); most = std::max(most, d); if (w.e[q].st == E_MOVE && before.e[q].st == E_MOVE) (d > 1e-5f ? moved : still)++; if (is.e[q].st == was.e[q].st) CHECK(is.e[q].t - was.e[q].t > -.01f && is.e[q].t - was.e[q].t < .3f); }
        was = is; }
    CHECK(moved > 60 && still * 10 < moved); CHECK(most < tick / SIGHT_SLOW * 1.6f); std::printf("solstice: slowed, they move in %d pictures of %d, %.4f m at most (a step of the world: %.4f m)\n", moved, moved + still, most, tick); }

// What her father built: each machine warns for a second, strikes whoever still stands there, and nobody else. It looks at nobody.
// A moving floor wounds nobody: it carries whoever stands on it, and only there; a leap is not carried.
void theFloorCarriesHer() {
    Trap t{TR_BELT, 0, -8, 0, 8, 60, 0, 2}; auto room = [&](float x) { World w; w.b.x0 = w.b.z0 = -40; w.b.x1 = w.b.z1 = 40; w.p.x = x; w.p.z = 0; w.traps = &t; w.nTraps = 1; w.canDash = 1; return w; };
    World w = room(0), far = room(BELT_R + .5f); for (int i = 0; i < 2 * HZ; i++) { w.step(Input(), nullptr); far.step(Input(), nullptr); } CHECK(std::fabs(w.p.z - 4) < .2f); CHECK(std::fabs(far.p.z) < .01f); CHECK(w.hurtsTaken == 0);
    World a = room(0); Input up; up.mz = -1; for (int i = 0; i < HZ; i++) a.step(up, nullptr); CHECK(a.p.z < -.5f); }   // and she can walk against it
void theMachinesWarnFirst() {
    struct { const char* what; Trap t; float x, z, aside; } M[] = {
        {"needles", {TR_NEEDLES, -2, 0, 2, 0, 150, 0, 0}, 0, 0, 1.6f}, {"an arrow", {TR_ARROW, -3, 0, 3, 0, 150, 0, 13}, 0, 0, 1.6f},
        {"shears", {TR_SHEARS, -2, 0, 2, 0, 170, 0, 0}, 0, 0, 1.6f}, {"a spool", {TR_SPOOL, 0, -9, 0, 9, 300, 0, 7}, 0, 0, 2.2f}, {"a Tall One", {TR_STRIDE, -20, 0, 20, 0, 1000, 0, 3.4f}, 0, 0, 0}};
    for (int n = 0; n < 40; n++) { float x, z; hoofAt(M[4].t, n, x, z); if (std::fabs(x) < 4) { M[4].x = x; M[4].z = z; M[4].aside = z > 0 ? 4.f : -4.f; break; } }   // she stands where a foot will fall
    for (auto& m : M) {
        auto room = [&](float x, float z) { World w; w.b.x0 = w.b.z0 = -40; w.b.x1 = w.b.z1 = 40; w.p.x = x; w.p.z = z; w.traps = &m.t; w.nTraps = 1; w.canDash = 1; return w; };
        World w = room(m.x, m.z); int at = -1, clock = -1, told = -1; for (int i = 0; i < 2 * m.t.every && at < 0; i++) { if (told < 0) { World f = w; for (int k = 0; k < HORIZON; k++) f.stepWorld(nullptr); if (f.hurtsTaken) told = i; } w.step(Input(), nullptr); if (w.hurtsTaken) { at = i; clock = trapClock(m.t, w.wtick); } }
        CHECK(at >= 0 && clock >= TRAP_LEAD - 1); CHECK(told >= 0 && at - told <= HORIZON && at - told >= HORIZON - 1);      // seen a second ahead, to the tick
        World q = room(m.x + (m.t.kind == TR_SPOOL ? m.aside : 0), m.z + (m.t.kind == TR_SPOOL ? 0 : m.aside)); for (int i = 0; i < 10 * HZ; i++) q.step(Input(), nullptr); CHECK(q.hurtsTaken == 0);
        int over = 0; for (int early = 1; early <= 12; early++) { World l = room(m.x, m.z); for (int i = 0; i <= at + 30; i++) { Input in; if (i == at - early) { in.dash = true; if (m.t.kind == TR_SPOOL) in.mz = -1; else in.mx = 1; } l.step(in, nullptr); } over += l.hurtsTaken == 0; } CHECK(over >= 4);   // and a leap at the right moment goes over it
        std::printf("solstice: %s strikes %d ticks after the warning; %d of 12 leaps go over\n", m.what, clock, over); }
}

// A key that nobody holds any more is let go; one that is held never is; and a keyboard that never answers takes nothing away.
void nobodyHoldsThatKey() {
    unsigned char s[Stuck::KEYS] = {0}; const int DOWN = 81; Stuck q; auto turn = [&](int real, int n) { for (int i = 0; i < n; i++) q.check(s, DOWN, [&](int) { return real; }); };
    s[DOWN] = 1; q.said(DOWN); turn(1, 60); CHECK(q.down(s, DOWN)); turn(0, 3); CHECK(q.down(s, DOWN)); turn(0, 20); CHECK(!q.down(s, DOWN));      // the event was lost
    q.said(DOWN); CHECK(q.down(s, DOWN)); turn(1, 5); CHECK(q.down(s, DOWN)); q.all(s); CHECK(!q.down(s, DOWN)); q.said(DOWN); CHECK(q.down(s, DOWN));   // CMD, then the key repeats itself
    Stuck mute; for (int i = 0; i < 600; i++) mute.check(s, DOWN, [](int) { return 0; }); CHECK(mute.down(s, DOWN)); for (int i = 0; i < 600; i++) mute.check(s, DOWN, [](int) { return -1; }); CHECK(mute.down(s, DOWN));
}

// The turning thread of the dungeon is the hand of a clock: one single line, never gone, never anywhere else, always the same way; and one can leap over it.
void theHandOfTheClock() {
    Trap t{TR_THREAD, 0, 0, 0, 0, 120, 0, 6.2f}; auto room = [&](float x, float z) { World w; w.b.x0 = w.b.z0 = -40; w.b.x1 = w.b.z1 = 40; w.p.x = x; w.p.z = z; w.traps = &t; w.nTraps = 1; w.canDash = 1; return w; };
    World w = room(0, 20); float was = 0; const float step = 3.14159265f / t.every; int bad = 0; for (int i = 0; i < 2 * t.every * THREAD_LONG; i++) { w.step(Input(), nullptr); int n = 0; float a = 0; for (const Haz& h : w.h) if (h.on && h.kind == H_THREAD) { n++; a = threadAngle(h); } if (n != 1 || (i && std::fabs(std::remainder(a - was - step, 3.14159265f)) > .004f)) bad++; was = a; } CHECK(bad == 0);
    int over = 0, stood = 0, wait = 0, longest = 0; for (int from = 0; from < t.every; from += 5) { World q = room(0, 5); q.wtick = (uint32_t)from; for (int i = 0; i < t.every; i++) q.step(Input(), nullptr); stood += q.hurtsTaken > 0; bool ok = false; for (int at = 0; at < t.every && !ok; at += 2) { World l = room(0, 9); l.wtick = (uint32_t)from; for (int i = 0; i < 6 * HZ && l.p.z > -7; i++) { Input in; in.mz = -1; for (int k = 0; k < 8; k++) if (i == at + k * 34) in.dash = true; l.step(in, nullptr); } ok = !l.hurtsTaken && l.p.z <= -7; } over += ok; wait = ok ? 0 : wait + 5; longest = std::max(longest, wait); }
    CHECK(stood == t.every / 5); CHECK(longest <= HZ / 2);   // outside the circle one may wait for the right moment: never more than half a second of it
    std::printf("solstice: the red thread is one line that never stops; %d of %d moments to run in, %d ticks to wait at most\n", over, t.every / 5, longest);
}

// A blow that waits (THE CLOCK HAND): it takes whoever walks into it, half as hard, and only once.
void theBlowThatWaits() {
    World w; w.b.x0 = w.b.z0 = -30; w.b.x1 = w.b.z1 = 30; w.canStrike = w.canDash = w.canBomb = 1; w.p.gifts = 1u << GF_ECHO; w.p.dz = -1; w.p.dx = 0; w.spawn(K_BRUTE, 0, -12, 40); auto still = [&] { w.e[0].st = E_IDLE; w.e[0].t = 0; };
    Input cut; cut.strike = true; for (int i = 0; i < CUT_T + 8; i++) { still(); w.step(i ? Input() : cut, nullptr); } CHECK(w.waits[0].on == 1 && w.e[0].hp == 40);
    w.p.x = 9; int hits = 0, hp = 40; for (int i = 0; i < 50; i++) { w.e[0].x = w.waits[0].x; w.e[0].z = w.waits[0].z - 2.5f + i * .1f; still(); w.step(Input(), nullptr); if (w.e[0].hp != hp || w.e[0].part) hits++, hp = w.e[0].hp; if (w.waits[0].on != 1) break; }
    CHECK(hits == 1 && w.waits[0].on != 1); CHECK((40 - w.e[0].hp) * 100 + w.e[0].part <= 100);
}

// Even with all of them at once: strength is still no use against the machine, and hammering does not win the great duels.
void threadsAreNoShortcut() {
    static const uint32_t CAT_GIFTS = 1u << GF_FORCE | 1u << GF_FIRST; const int CAT_FALLS = 8;   // he is met in chapter 3: two rooms at most before him, so two threads, the two that cut deepest
    const uint32_t ALL = (1u << GIFTS) - 1; auto lives = [](World& w) { w.p.hp = PLAYER_HP + HEART_HP; };
    { World a; a.b.round = 8; a.p.z = 4; a.spawn(K_SEAM, 0, -5.6f); World b = a; b.p.gifts = ALL; bool same = true; for (int i = 0; i < 40 * HZ && same; i++) { a.p.hp = b.p.hp = PLAYER_HP; Input in; in.mx = std::sin(i * .03f); in.mz = std::cos(i * .05f); in.dash = i % 50 == 0; a.step(Input(), nullptr); b.step(in, nullptr); same = a.e[0].x == b.e[0].x && a.e[0].z == b.e[0].z && a.e[0].st == b.e[0].st && a.e[0].t == b.e[0].t; } CHECK(same); }
    struct { const char* who; void (*set)(World&); } D[] = {
        {"the Seamstress", [](World& w) { w.b.round = 8; w.spawn(K_SEAM, 0, -5.6f, 32); }},
        {"Mochi", [](World& w) { w.b.round = 10; w.mercy = 1; w.p.gifts = CAT_GIFTS; w.p.hp = PLAYER_HP; w.spawn(K_MAN, 0, -3); w.spawn(K_MOCHI, 0, -3, CAT_LIFE); }},
        {"the King", [](World& w) { w.b.round = 9; w.canBomb = w.canDash = 1; w.spawn(K_KING, 0, -4, 54); }}};
    for (auto& d : D) { int won[2] = {0, 0}; float secs[2] = {0, 0}; for (int reads = 0; reads < 2; reads++) for (int seed = 1; seed <= 12; seed++) { World w; w.rng = seed * 7919; w.p.z = 4; w.p.gifts = ALL; lives(w); d.set(w); Vision v; int i = 0; for (; i < 180 * HZ && w.foes() && !w.truce && w.p.st != P_DEAD; i++) { foresee(w, v, false); w.step(reads ? botPlay(w, v) : mashPlay(w), nullptr); } won[reads] += w.p.st != P_DEAD && i < 180 * HZ; secs[reads] += i / (float)HZ / 12; }
        std::printf("solstice: 12 duels with %s, every thread taken: hammering wins %d (%.0f s), reading wins %d (%.0f s)\n", d.who, won[0], secs[0], won[1], secs[1]); CHECK(won[1] >= 9); CHECK(won[0] <= (d.set == D[1].set ? CAT_FALLS : 0)); }
}

// THE FLEA leaps with no pause. Leaping blindly at them and cutting whenever the blade happens to be sharp must not win; it did.
void theFleaMustStillRead() {
    struct { const char* who; void (*set)(World&); } D[] = {
        {"the King", [](World& w) { w.spawn(K_KING, 0, -4); }}, {"Desiris", [](World& w) { w.mercy = 1; w.spawn(K_DESIRIS, 0, -4); }},
        {"the twins", [](World& w) { w.spawn(K_DOLLR, -1.1f, -3); w.spawn(K_DOLLB, 1.1f, -3); w.bossHp = w.bossMax = 56; }}, {"the bear", [](World& w) { w.mercy = 1; w.spawn(K_BEAR, 0, -4); }}};
    for (auto& d : D) { int won[2] = {0, 0}; for (int flea = 0; flea < 2; flea++) for (int seed = 1; seed <= 12; seed++) { World w; w.rng = seed * 7919; w.p.z = 4; w.b.round = 9; w.canBomb = w.canDash = 1; w.p.gifts = flea ? 1u << GF_AGAIN : 0; d.set(w); int i = 0;
            for (; i < 150 * HZ && w.foes() && !w.truce && w.p.st != P_DEAD; i++) { Input in = mashPlay(w); in.strike = w.p.edge > 0; in.dash = !in.strike && i % 8 == 0; w.step(in, nullptr); } won[flea] += w.p.st != P_DEAD && i < 150 * HZ; }
        std::printf("solstice: 12 duels with %s, leaping blindly: wins %d, with THE FLEA %d\n", d.who, won[0], won[1]); CHECK(won[1] <= 3); } }

// A servant of Hiri caught behind a brazier goes round it: he struck no more, and the duel never ended.
void noServantStaysWedged() {
    World w; w.b.round = 0; w.b.x0 = -9; w.b.x1 = 9; w.b.z0 = -9; w.b.z1 = 9; static const Solid fire[1] = {{7.9f, 7.4f, .62f}}; w.b.solids = fire; w.b.n = 1; w.p.x = -4; w.p.z = -4; w.spawn(K_HIRI, 0, -7); Enemy* e = w.spawn(K_HELPER, 8.4f, 8.1f); bool struck = false;
    for (int i = 0; i < 20 * HZ && !struck; i++) { w.p.hp = PLAYER_HP; w.step(Input(), nullptr); struck = e->st == E_WIND; } CHECK(struck); }

// They do not depend on one another. SOL_PART=k/n runs one in n of them (`make test-unit` runs all the parts, side by side); SOL_ONLY=word only those whose name has it.
void test_solstice() {
    struct { const char* name; void (*run)(); } const ALL[] = {
        {"sheLeaps", sheLeaps},
        {"theSongsAreTheComposers", theSongsAreTheComposers},
        {"everyFaceIsTheirOwn", everyFaceIsTheirOwn},
        {"theScreenNamesTheRightButton", theScreenNamesTheRightButton},
        {"desirisHelpsWhoeverInsists", desirisHelpsWhoeverInsists},
        {"theIceHolds", theIceHolds},
        {"spiroloLearns", spiroloLearns},
        {"theHolesAreForClareAlone", theHolesAreForClareAlone},
        {"theRibbonsHold", theRibbonsHold},
        {"theStrawManIsWhereSheSaw", theStrawManIsWhereSheSaw},
        {"theRushGoesThrough", theRushGoesThrough},
        {"theSwordIsNow", theSwordIsNow},
        {"theBombIsLate", theBombIsLate},
        {"theBombFindsTheGhost", theBombFindsTheGhost},
        {"hammeringCosts", hammeringCosts},
        {"theGreatOnesAreRead", theGreatOnesAreRead},
        {"theBigOneFellsThem", theBigOneFellsThem},
        {"theKingsBeforeHim", theKingsBeforeHim},
        {"nobodyTouchesHerOnTheGround", nobodyTouchesHerOnTheGround},
        {"theKingsBlowBends", theKingsBlowBends}, {"theKingShowsThreeBlows", theKingShowsThreeBlows}, {"nobodyIsBeatenOnTelevision", nobodyIsBeatenOnTelevision},
        {"nobodyTouchesHiri", nobodyTouchesHiri},
        {"theWitchAndTheDoctor", theWitchAndTheDoctor},
        {"theDoctorIsDrivenIntoTheCold", theDoctorIsDrivenIntoTheCold},
        {"sheNeverLooksAway", sheNeverLooksAway},
        {"theCatIsTheWizard", theCatIsTheWizard}, {"whoeverStandsStill", whoeverStandsStill}, {"nobodySuspectsTheCat", nobodySuspectsTheCat},
        {"theBoarBreaksItself", theBoarBreaksItself},
        {"theBearSleepsByHalves", theBearSleepsByHalves}, {"theWolfFearsTheLight", theWolfFearsTheLight},
        {"theCaptainComesDownWhereSheSaw", theCaptainComesDownWhereSheSaw},
        {"theMachineNeverChangesHerMind", theMachineNeverChangesHerMind},
        {"theGreatPatternsAreCertain", theGreatPatternsAreCertain},
        {"theRopeIsLeaptOver", theRopeIsLeaptOver},
        {"onlyOneSwordIsTrue", onlyOneSwordIsTrue},
        {"theTwoOfThemAgainstTheKing", theTwoOfThemAgainstTheKing},
        {"theOldGuardIsNoArmy", theOldGuardIsNoArmy}, {"theLastQuarterIsTheirs", theLastQuarterIsTheirs}, {"aMatchBurnsAtTheFirstTouch", aMatchBurnsAtTheFirstTouch}, {"theCaterpillarLeavesFire", theCaterpillarLeavesFire}, {"theHeadsStopAndGoOn", theHeadsStopAndGoOn}, {"theBurntWoodIsRead", theBurntWoodIsRead}, {"theKiteMustComeDown", theKiteMustComeDown}, {"theVeiledOneIsOnlyForeseen", theVeiledOneIsOnlyForeseen}, {"theNeedleComesOutInItsCircle", theNeedleComesOutInItsCircle}, {"theRanksLooseByHalves", theRanksLooseByHalves}, {"theStraysAreRead", theStraysAreRead},
        {"onlyReadingBeatsTheMachine", onlyReadingBeatsTheMachine},
        {"theMachinesWarnFirst", theMachinesWarnFirst},
        {"theHandOfTheClock", theHandOfTheClock}, {"nobodyHoldsThatKey", nobodyHoldsThatKey},
        {"theFloorCarriesHer", theFloorCarriesHer},
        {"theBlowThatWaits", theBlowThatWaits},
        {"eachThreadIsOneThing", eachThreadIsOneThing},
        {"theOneOnHisKnees", theOneOnHisKnees},
        {"theStonesGiveWay", theStonesGiveWay}, {"aLeapGoesUpOneStorey", aLeapGoesUpOneStorey}, {"theChairTurnsOnTheSpot", theChairTurnsOnTheSpot},
        {"theFirstCutIsTheOne", theFirstCutIsTheOne},
        {"theSlowWorldIsSmooth", theSlowWorldIsSmooth}, {"aSlowMachineGetsFewerPixels", aSlowMachineGetsFewerPixels},
        {"threadsAreNoShortcut", threadsAreNoShortcut},
        {"theFleaMustStillRead", theFleaMustStillRead},
        {"noServantStaysWedged", noServantStaysWedged},
        {"replay", replay},
        {"visionsComeTrue", visionsComeTrue},
    };
    const char *part = std::getenv("SOL_PART"), *only = std::getenv("SOL_ONLY"); int k = 0, n = 1; if (part) std::sscanf(part, "%d/%d", &k, &n);
    int i = 0; for (const auto& t : ALL) { if (only ? std::strstr(t.name, only) != nullptr : i % n == k) t.run(); i++; }
}
