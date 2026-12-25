// sim.h — the fight, as pure deterministic state.
//
// The rule of the whole game: Clare's blade cuts late. A stroke hangs in the
// air and lands HORIZON world-ticks after it was made. The visions she sees are
// the same HORIZON ahead: they come from copying this World and stepping the
// copy forward with Clare standing still. So striking a vision hits the enemy
// it belongs to — unless something changes the future in between.
//
// World is plain data: copy it, step the copy, throw it away. No SDL, no GL,
// no wall clock, no rand(): same inputs, same fight, on every platform.
#pragma once
#include <cstdint>
#include <vector>
namespace sol {
const int   HZ = 60, HORIZON = 60;             // one second ahead
const int   SIGHT_SLOW = 7;                    // in the Sight the world moves 1 tick in 7
const int   MAX_E = 12, MAX_CUT = 28, MAX_SHOT = 28, MAX_HAZ = 28;
const int   PLAYER_HP = 5;
const int   HANG = 2, HANG_ICE = 3, HANG_SIGHT = 5;   // how many of Clare's cuts may hang in the air at once
const int   THREAD_WAIT = 45, THREAD_TURN = 75; // the Seamstress pulls her thread taut, then it makes half a turn
const int   EDGE_T = 150;                      // after a rush through a blow, the next cut is sharp for this long

enum Kind : uint8_t { K_GUARD, K_LANCER, K_ARCHER, K_BRUTE, K_HIRI, K_HELPER, K_SPIROLO, K_DOLLR, K_DOLLB, K_AMBLICO, K_KING, K_SEAM, K_COUNT };
enum ESt : uint8_t { E_ENTER, E_MOVE, E_WIND, E_STRIKE, E_RECOVER, E_HURT, E_STUN, E_DEAD, E_IDLE };
enum PSt : uint8_t { P_FREE, P_STRIKE, P_DASH, P_HURT, P_DEAD, P_FUMBLE };   // P_DASH: the rush, nothing touches her; P_FUMBLE: one cut too many, the sword drags

struct Enemy {
    uint8_t kind = 0, st = E_IDLE, on = 0, hidden = 0, lie = 0, atk = 0, seen = 0, var = 0;
    int16_t t = 0, hp = 1, hpMax = 1, cd = 0, flash = 0, evade = 0, combo = 0, cdSide = 0;
    float x = 0, z = 0, yaw = 0, dx = 0, dz = 1, tx = 0, tz = 0;
    bool committed() const { return st == E_WIND || st == E_STRIKE || st == E_RECOVER || st == E_HURT || st == E_STUN; }
};
struct Cut { float x = 0, z = 0, yaw = 0; int16_t t = 0; uint8_t on = 0, foe = 0, side = 0, hit = 0, sharp = 0; };   // t counts down; ≤0 = landing
struct Shot { float x = 0, z = 0, vx = 0, vz = 0; int16_t life = 0; uint8_t on = 0, kind = 0, from = 0; };   // kind 0 arrow, 1 shard/needle
enum HazKind : uint8_t { H_DISC, H_HOLE, H_HAND, H_ROCK, H_NEEDLE, H_THREAD };   // H_THREAD: a taut thread turning about the origin; x = first angle, z = which way, r = reach
struct Haz { float x = 0, z = 0, r = 1; int16_t t = 0; uint8_t on = 0, kind = 0, from = 0; };
struct Player {
    float x = 0, z = 0, yaw = 3.14159f, vx = 0, vz = 0, dx = 0, dz = -1, hx = 0, hz = 0;  // hx,hz: habit (smoothed velocity)
    uint8_t st = P_FREE, swing = 0, sight = 0; int16_t t = 0, hp = PLAYER_HP, inv = 0, dashCd = 0, buffer = 0, slipT = 0, edge = 0;
    float meter = 0;                            // the Sight, 0..1
};
struct Input { float mx = 0, mz = 0; bool strike = false, dash = false, sight = false; };   // strike/dash are presses

enum EvKind : uint8_t { EV_SWING, EV_LAND, EV_HIT, EV_KILL, EV_HURT, EV_DEATH, EV_DASH, EV_SLIP, EV_WIND, EV_STRIKE, EV_SHOOT, EV_SLAM, EV_STEP, EV_SHATTER, EV_HOLE, EV_TRIP, EV_EVADE, EV_CLANG, EV_SIGHT_ON, EV_SIGHT_OFF, EV_CLASH, EV_CLINK, EV_FUMBLE, EV_TICK };
struct Ev { uint8_t k; float x, z; int a; };

struct Bounds { float x0 = -8, x1 = 8, z0 = -8, z1 = 8, round = 0; const struct Solid* solids = nullptr; int n = 0; };

struct World {
    uint32_t tick = 0, wtick = 0, rng = 1;
    Player p; Enemy e[MAX_E]; Cut c[MAX_CUT]; Shot s[MAX_SHOT]; Haz h[MAX_HAZ];
    Bounds b;
    uint8_t ice = 0, sightOk = 0, canStrike = 1, canDash = 1, mercy = 0, ally = 0, lies = 0, chase = 0, truce = 0;   // truce: nobody attacks; ally: Clare is the player's to move; mercy: the King stops at one breath; lies: false Amblicos to keep up
    float chaseZ = 0; int16_t chaseT = 0; int16_t bossHp = 0, bossMax = 0; int16_t hurtsTaken = 0, cutsHit = 0;

    Enemy* spawn(int kind, float x, float z, int hp = 0);
    int  hanging() const;                       // Clare's cuts still in the air
    int  foes() const;                          // living enemies that count
    void step(const Input& in, std::vector<Ev>* ev);          // one player tick (and maybe a world tick)
    void stepWorld(std::vector<Ev>* ev);                      // one world tick, Clare inert
    bool worldTicks() const { return !p.sight || tick % SIGHT_SLOW == 0; }
    float rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (rng & 0xffffff) / 16777216.f; }
};

// What Clare sees: the world HORIZON ticks from now, and every blow on the way.
struct Blow { float x, z, r, yaw; int in; uint8_t kind; float len; };   // kind 0 disc, 1 lane; +8 a lie; +16 certain, whatever Clare does
struct Vision { World at[4]; int when[4]; int n = 0; std::vector<Blow> blows; };
int phaseLen(const Enemy& e);                    // ticks the current wind-up / strike / recovery lasts
Input botPlay(World& w, const Vision& v);         // a decent player, for tests and the attract mode
Input mashPlay(World& w);                         // runs at the nearest foe and hammers the sword: the player the fights must refuse
float threadAngle(const Haz& h);                  // where the turning thread points now (H_THREAD)
void foresee(const World& now, Vision& out, bool deep);
}  // namespace sol
