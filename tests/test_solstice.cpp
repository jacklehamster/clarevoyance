// test_solstice.cpp — the fight of Clarevoyance: Solstice (src/solstice/sim).
// The two promises the whole game stands on: the same inputs give the same
// fight, and what the Sight shows is what happens if Clare does nothing.
#include "test_harness.h"

#include "../src/solstice/sim.h"

#include <cmath>
#include <cstring>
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
    in.sight = i % 300 > 240;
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

void theBladeIsLate() {
    World w;
    w.p.x = 0; w.p.z = 0; w.p.dx = 0; w.p.dz = -1; w.p.yaw = 3.14159f;
    Enemy* e = w.spawn(K_GUARD, 0, -1.1f, 3);
    CHECK(e != nullptr);
    e->st = E_IDLE;                                     // a dummy: it stands still
    const int hp = e->hp;
    Input hit; hit.strike = true;
    w.step(hit, nullptr);
    int landed = -1;
    for (int i = 1; i < HORIZON * 2 && landed < 0; i++) { w.step(Input(), nullptr); if (w.e[0].hp < hp) landed = i; }
    CHECK(landed >= HORIZON - 2 && landed <= HORIZON + 12);
}

}  // namespace

void test_solstice() {
    replay();
    visionsComeTrue();
    theBladeIsLate();
}
