// sim.h — the fight, as pure deterministic state.
//
// The rule of the whole game: Clare hits who stands in front of her, at once, like
// anybody would. What only she has is the next second: she sees each blow HORIZON
// ticks before it falls, because foresee() copies this World and steps the copy
// forward with Clare standing still. Dodge it, or rush through it, then strike.
// Her other weapon does live one second late: a bomb bursts HORIZON ticks after the
// throw. So the sword is for the man, and the bomb is for his ghost.
//
// World is plain data: copy it, step the copy, throw it away. No SDL, no GL,
// no wall clock, no rand(): same inputs, same fight, on every platform.
#pragma once
#include <cstdint>
#include <vector>
namespace sol {
const int   HZ = 60, HORIZON = 60;             // one second ahead
const float PEACE_WALK = .50f;                 // while she looks at the great lake
const float SIGHT_WALK = .72f;                 // how fast she walks among slow things (GF_QUICK: as ever)
const int   SIGHT_SLOW = 7;                    // in the Sight the world moves 1 tick in 7
const int   MAX_E = 20, MAX_CUT = 28, MAX_SHOT = 28, MAX_HAZ = 96;
const int   PLAYER_HP = 5;
const int   BOMB_DMG = 2;                       // knots a bomb takes from what is not alive (the Seamstress, straw men, reflections). It hurts nobody else: it only stuns
const int   DAZE_T = 84, DAZE_GREAT = 54, WARY_T = 170;   // ticks: how long a bomb stuns a soldier, a great one; and how long a great one then shrugs off the next bombs
const int   CUT_T = 6;                         // from the press to the blade: a tenth of a second
const int   COMBO = 3;                         // cuts in a row; the last one is wide, and leaves her open
const int   MAX_BOMB = 8, BOMB_CD = 105, BOMB_FLY = 22;   // ticks before the next bomb; ticks in the air
const float BOMB_R = 1.75f, BOMB_FAR = 5.5f;    // how wide it bursts; how far she throws
const int   THREAD_CLOCK = 97, THREAD_LONG = 100;   // Haz::from of the thread of the dungeon: the hand of a clock, one single thread that turns for ever, always the same way (the user: each turn used to begin somewhere else, "en plein milieu le trait rouge il reset"); so many half turns before its count is wound up again, which nobody can see
const int   THREAD_WAIT = 45, THREAD_TURN = 75; // the Seamstress pulls her thread taut, then it makes half a turn
const int   FROZEN = 104;                       // ticks: how long the ice of Desiris holds the machine of the Doctor
const int   STAND_T = 16, STRIDE_T = 30;        // the walking machine of the Doctor: ticks to stand up or to sit down (Enemy::evade counts them for him: 0, it sits); ticks of the long stride that takes him away from a blade
const int   CAPT_UP = 16, CAPT_FLY = 94, WHIRL_T = 78; const float CHAIN_L = 5.0f, CHAIN_W = .30f, CAPT_HIGH = 3.6f;   // the Captain: ticks before the chain lifts him, before he comes down again (longer than a fuse burns: the ghost says where, and a bomb has time); one sweep of the chain along the ground, how far it reaches, half its width; how high he swings
const int   FROST_T = 170;                     // how long a circle of frost waits for the King
const int   EDGE_T = 150;                      // after a rush through a blow, the next cut is sharp for this long

// What Clare may become: at the end of a chapter three threads hang in the dark, and she takes one (block `threads`
// in story.txt). Each changes one thing only, once, and by a lot: there are no levels. Player::gifts holds them, a bit each.
enum Gift { GF_STRIDE, GF_FAR, GF_AGAIN, GF_REACH, GF_FORCE, GF_BLAST, GF_VOLLEY, GF_ECHO, GF_HEART, GF_VEIL, GF_LONG, GF_SOON, GF_EYE, GF_QUICK, GF_FIRST, GF_SHEATH, GIFTS };
const float STRIDE_K = 2, FAR_K = 1.6f, REACH_K = 1.5f, BLAST_K = 1.7f, LONG_K = 2, SOON_K = 2;
// THE THREE DIAMONDS (the user: "dès qu'on a 3 losanges, le prochain coup enlève plus de points de vie, la victime se retrouve à terre, mais immédiatement lance une incantation"). Every plain cut that wounds a great one lights a diamond; nothing is ever parried. They go out as soon as she breathes; but once
// the three are lit they wait for FULL_T, and the next plain cut in that time is THE BIG ONE: BIG_K times as much, the great one is thrown on the ground (World::fellT), nobody can touch them there, and they get up casting: their next great technique, or, for those who have none, a rage (King, Captain). The Seamstress does not fall: she is a machine, and nothing may change her pattern.
const int   ROW_MOST = 3, BREATH = 48, FULL_T = 150, BIG_K = 7;   // BREATH: longer than what her third cut costs her anyway (35), or nobody would ever light them all
const int   FELL_T = 46, FELL_FLY = 16, FELL_UP = 35, RAGE = 3; const float FELL_FAR = 2.3f;   // thrown to the ground: until they stand again, in the air, before they begin to get up; how many blows without a rest the King answers with; how far they fly
// THE FIRST CUT (the user: "le premier coup doit être vraiment plus fort"): most of the time her sword is in its sheath. The cut that draws it is worth FIRST_K plain ones and goes through any guard (GF_FIRST: FIRST_MORE; so is the one that follows such a rest, below);
// then it stays out for the rest of the fight. It goes back when the place changes, when she talks to somebody, when nobody is left (Director::sheathe), or (GF_SHEATH) once she has stood quite still for STILL_T ticks in the middle of a fight.
const int   FIRST_K = 2, FIRST_MORE = 5, STILL_T = 120;
const int   TOUGH = 18, TOUGH_FROM = 2;   // the great ones of the later chapters are ready for her: each thread of MIGHT she holds past the second makes them this much (%) harder to wear down. Common soldiers are not
const uint32_t MIGHT = 1u << GF_STRIDE | 1u << GF_AGAIN | 1u << GF_REACH | 1u << GF_FORCE | 1u << GF_VOLLEY | 1u << GF_ECHO | 1u << GF_FIRST | 1u << GF_SHEATH;   // those that make her stronger; the others never make a duel longer
const int   CIRCLE_OUT = 135; const float CIRCLE_R = 2.1f, PUSH_R = 3.0f;    // round Darius nothing reaches the cat; how far he throws back whoever comes too near
const int   PUSH_SHOWN = 50;                   // from the finger he lifts to the end of the blow
const int   PIN_WARN = 84, PIN_LIES = 16;   // the doll of Clare: seen so long before it is done; how much longer than after a blow she then lies there (one second and a little in all)
const int   HURT_T = 18, FALL_T = 48;          // a blow, and one that throws her on her back
const int   FORCE_K = 2, VOLLEY_K = 2, ECHO_T = HORIZON + 20, MAX_ECHO = 3, HEART_HP = 3, VEIL_T = 132, EYE_K = 2;

enum Kind : uint8_t { K_GUARD, K_LANCER, K_ARCHER, K_BRUTE, K_HIRI, K_HELPER, K_SPIROLO, K_DOLLR, K_DOLLB, K_AMBLICO, K_KING, K_SEAM, K_DESIRIS, K_MAD, K_MAN, K_MOCHI, K_BOAR, K_SCRAP, K_BEAR, K_CAPT, K_BONE, K_MATCH, K_GRUB, K_MITE, K_LAMP, K_MAW, K_GLUT, K_WALTZ, K_COWARD, K_SPOUSE, K_CONSORT, K_IRON, K_KITE, K_VEIL, K_NEEDLE, K_DUMMY, K_COUNT };   // K_BOAR: the first of the creatures, a thing that fell off the loom; K_SCRAP: what falls out of it; K_BEAR: the second, one head sleeps while the other fights; K_CAPT: the Captain of the patrols, and the dragon at the end of his chain
// THE STRAYS (strays.cpp; the user: "un peu plus de variété d'ennemis, genre qui volent, invisibles, téléportent"): soldiers of another kind, one thing each.
// The KITE circles out of reach and dives along a line: its beak stays in the ground, and then one strikes. The VEILED ONE is an empty sheet: nobody sees him as he is now, only where he WILL be (his ghost, and his hem that trails in the dust). The NEEDLE
// goes into the cloth and comes out where a circle says, one second later; then it quivers, and one strikes. And the RANKS: archers who stand in a line and loose by halves (Enemy::nth 1 or 2), until she is upon them.
inline bool stray(int kind) { return kind == K_KITE || kind == K_VEIL || kind == K_NEEDLE; }
const int   NEEDLE_SINKS = 18, NEEDLE_THERE = 44, RANK_EVERY = 150;   // ticks: it is gone; it is already under the other place; between two volleys of the same half
enum StrayEv { STRAY_TRAILS = 101, STRAY_FLAPS, STRAY_SINKS, STRAY_LANDS };   // Ev::a of EV_STEP and EV_SLAM
const float KITE_HIGH = 2.05f, KITE_LOW = .50f, RANK_BREAKS = 2.7f;
inline bool giant(int kind) { return kind == K_BOAR || kind == K_BEAR || kind == K_MAW; }       // the size of a cart: she cannot walk through it, and its hide turns a plain cut unless it is out of breath
enum ESt : uint8_t { E_ENTER, E_MOVE, E_WIND, E_STRIKE, E_RECOVER, E_HURT, E_STUN, E_DEAD, E_IDLE };
enum PSt : uint8_t { P_FREE, P_STRIKE, P_DASH, P_HURT, P_DEAD, P_ICE };   // P_DASH: the leap, nothing touches her; P_ICE: held in the ice of Desiris (iced)

struct Enemy {
    uint8_t kind = 0, st = E_IDLE, on = 0, hidden = 0, lie = 0, atk = 0, seen = 0, var = 0, knelt = 0;   // knelt: a soldier on his knees, who will never strike again (`spawn … 2`)
    int16_t t = 0, hp = 1, hpMax = 1, part = 0, cd = 0, flash = 0, evade = 0, combo = 0, cdSide = 0, x0 = 0, wary = 0, fear = 0; int8_t arc = 0; uint8_t nth = 0, fork = 0; float arcYaw = 0;   /* fork: 1 he shows three blows (FORK_A apart, round arcYaw), 2 he has chosen */   /* the King: his blow bends, to one side or the other; how many he has struck; the way it was meant */   // x0: where a straw man is in his swing; fear: how long the cat will remember that somebody struck at him
    float x = 0, z = 0, yaw = 0, dx = 0, dz = 1, tx = 0, tz = 0, ox = 0, oz = 0;   // ox, oz: where the Captain left the ground
    bool carried() const { return kind == K_MOCHI && var; }                    // in the arms of the man: nothing reaches him there
    bool friendly() const { return kind == K_DESIRIS && var; }                 // Desiris, on the last night: she fights beside Clare
    bool nobody() const { return kind == K_MAN || carried() || friendly() || watches(); } bool watches() const { return kind == K_BONE && var; } bool alone() const { return kind == K_KING && var; }   // not somebody one can fight
    bool swings() const { return kind == K_CAPT && atk == 1 && st == E_WIND && t > CAPT_UP; }   // the Captain, at the end of the chain that his dragon carries off
    bool beyond() const { return (kind == K_KITE && (st == E_ENTER || st == E_MOVE || st == E_WIND)) || (kind == K_NEEDLE && st == E_WIND && t > NEEDLE_SINKS); }   /* in the air, or under the cloth */ bool ranked() const { return kind == K_ARCHER && nth; }
    bool aloft() const { return swings() || beyond() || (kind == K_MAD && st != E_STUN && evade > STAND_T / 2); }   // the Doctor on the long legs of his machine: nothing on the ground reaches him. He has to sit down to cast
    bool pricks() const { return (kind == K_DOLLR || kind == K_DOLLB) && atk == 4 && st == E_WIND; }   /* she holds the doll of Clare: her hands are full */ bool ropes() const { return (kind == K_DOLLR || kind == K_DOLLB) && atk == 5 && (st == E_WIND || st == E_STRIKE); } bool unseen() const { return hidden && seen <= 0 && st != E_DEAD; }   // nobody can tell he is there
    bool dazed() const { return st == E_HURT && t < 0; }                       // by a bomb: he stands there and sees nothing, until t = 0
    bool committed() const { return st == E_WIND || st == E_STRIKE || st == E_RECOVER || st == E_HURT || st == E_STUN; }
};
struct Cut { float x = 0, z = 0, yaw = 0; int16_t t = 0; uint8_t on = 0, foe = 0, side = 0, sharp = 0, first = 0; uint32_t hit = 0; };   // t counts down; ≤0 = landing; hit: whom it has touched; first: 1, it draws the sword, 2, and it is worth FIRST_MORE
struct Echo { float x = 0, z = 0, yaw = 0; int16_t t = 0; uint8_t on = 0; };   // GF_ECHO: a cut given to a ghost; it waits there for whoever comes (on 1), then lands (on 2: only drawn)
struct Bomb { float x0 = 0, z0 = 0, x = 0, z = 0; int16_t t = 0; uint8_t on = 0; };   // from her hand (x0,z0) to (x,z); bursts at t = 0
struct Shot { float x = 0, z = 0, vx = 0, vz = 0; int16_t life = 0; uint8_t on = 0, kind = 0, from = 0; };   // kind 0 arrow, 1 shard/needle, 3 the ice of Desiris, for the Doctor alone, 4 a ball of fire (it lights the other matches), 5 a dish, 6 a crown that comes back (the long gallery)
enum HazKind : uint8_t { H_DISC, H_HOLE, H_HAND, H_FIST, H_NEEDLE, H_THREAD, H_SPIKE, H_FLASK, H_FIRE, H_PAW, H_FROST, H_RING, H_PUSH, H_HOOF, H_ICE, H_BLADE, H_EMBER };   // H_BLADE: the one true sword among the ten of Amblico (never drawn as a circle: that would tell)
                                                                                                                                                                                                     // H_FIST: where an unseen helper will strike; H_THREAD: a taut thread turning about the origin; x = first angle, z = which way, r = reach; H_SPIKE: ice that comes up; H_FLASK: thrown by the Doctor; H_FIRE: falls from the sky; H_PAW: a step of a cat too big to be seen; H_FROST: Desiris's, for the King alone; H_RING: the ground gives under a great weight, and the wave goes out from there: one leaps over it (ringAt); H_PUSH: whoever stands too near Darius is thrown on her back
struct Haz { float x = 0, z = 0, r = 1; int16_t t = 0; uint8_t on = 0, kind = 0, from = 0; };
struct Player {
    float x = 0, z = 0, yaw = 3.14159f, vx = 0, vz = 0, dx = 0, dz = -1, hx = 0, hz = 0;  // hx,hz: habit (smoothed velocity)
    uint8_t st = P_FREE, swing = 0, sight = 0; uint8_t air = 0, fell = 0, hasty = 0, pinned = 0, stone = 0, burnt = 0;   /* stone: the one she stands on, counted from 1; burnt: she has fallen into the lava */    /* pinned: so many ticks more on her back (the doll of the twins) */   /* hasty: this leap came with no pause after the last one (GF_AGAIN): it saves her, but sharpens nothing */ int16_t t = 0, hp = PLAYER_HP, top = PLAYER_HP /* as many as she can have: throwing a great one to the ground gives her one back */, inv = 0, dashCd = 0, buffer = 0, slipT = 0, edge = 0, combo = 0, comboT = 0, bombCd = 0;
    float meter = 0;                            // the Sight, 0..1
    int8_t lvl = 0, lvlTo = -1;                 // the storey she stands on; the one where this leap will land (-1: she is not leaping)
    uint32_t gifts = 0; bool has(int g) const { return gifts >> g & 1; }
    float blast() const { return BOMB_R * (has(GF_BLAST) ? BLAST_K : 1); }   // how wide her bombs burst
    int16_t iced = 0, tug = 0, wish = 0; uint8_t tries = 0; bool held() const { return st == P_ICE; }   // how long the ice holds her; tug: she pulls at it (tries: 0 to walk, 1 to strike, 2 to leap, 3 to throw), and the picture must show it; wish: a leap asked for just before it gives
    uint8_t drawn = 1, rested = 0; int16_t still = 0;       // is the sword in her hand? rested: GF_SHEATH put it back, the next cut is worth FIRST_MORE; still: how long she has not moved (GF_SHEATH)
    // fell: that blow has thrown her on her back, and it takes her a while to get up
    float leap = 1;                             // how long this leap is, against the usual one. air: something is under her, she lands on the other side
    float height() const;                       // of her feet, in metres
};
struct Input { float mx = 0, mz = 0; bool strike = false, dash = false, bomb = false; };   // strike/dash/bomb are presses

enum EvKind : uint8_t { EV_SWING, EV_LAND, EV_HIT, EV_KILL, EV_HURT, EV_DEATH, EV_DASH, EV_SLIP, EV_WIND, EV_STRIKE, EV_SHOOT, EV_SLAM, EV_STEP, EV_SHATTER, EV_HOLE, EV_TRIP, EV_EVADE, EV_CLANG, EV_SIGHT_ON, EV_SIGHT_OFF, EV_CLASH, EV_CLINK, EV_TICK, EV_THROW, EV_FLARE /* a match man has caught fire */, EV_HATCH, EV_BURST, EV_ICE, EV_TUG, EV_THAW, EV_SLAP, EV_GLIDE, EV_DOWN, EV_SPAR, EV_POPPET, EV_PINNED, EV_RISE, EV_DRAW, EV_SHEATHE, EV_FULL /* the three diamonds are lit */, EV_FELL /* the big one: a, whom */, EV_MEND, EV_STONE /* a stone begins to give under her: a, which */, EV_LAVA /* she falls into it */, EV_ROPE /* the rope of the twins passes: a, how many times already, and 100 more for the rope of light; -1: it is taut */, EV_CAT /* the cat that the player leads: a, a CatEv */ };   // EV_POPPET: the doll is taken out (a: pin + 4 * who), or dropped (a: 0); EV_PINNED: it is done, and Clare falls
   // EV_SPAR: Desiris and the Doctor, at each other (a: 0 he parries, 1 her ice breaks on him, 2 her hand on the ice that holds him)
struct Ev { uint8_t k; float x, z; int a; };

struct Lane { float x0 = 0, z0 = 0, x1 = 0, z1 = 0, r = 2; };   // a ribbon of ground one can walk on: everything within r of a segment
struct Bounds { float x0 = -8, x1 = 8, z0 = -8, z1 = 8, round = 0; const struct Solid* solids = nullptr; int n = 0; const Lane* lanes = nullptr; int nl = 0; const Lane* lava = nullptr; int nLava = 0; };   // with lanes, their union is the ground, and the rectangle only frames it
float laneDist(const Lane* l, int n, float x, float z, float* nx = nullptr, float* nz = nullptr);   // metres outside the union (negative inside); the middle of the nearest ribbon

// THE LAKE OF LAVA (the user's idea; lava.cpp): stones to leap on, that sink under whoever stands on them. A leap towards a stone lands on its middle;
// a leap where there is none ends in the lava, and time goes back to the shore. They are part of the World, so they come back with it.
// PLATFORMS (docs/specs/platforms.md, decks.cpp): round, one above the other. A leap goes up ONE storey; one comes down by walking off the edge.
const int MAX_DECK = 14; const float STOREY = 1.0f;
struct Deck { float x = 0, z = 0, r = 1; int8_t h = 1; };
struct Stone { float x = 0, z = 0, r = 1; int16_t hold = 90, every = 0, at = 0, t = 0; };   // hold: ticks it bears her. every: it goes down and comes up in its own time, whoever stands on it; t: ticks since her foot touched it
const int MAX_STONE = 24, STONE_GRACE = 10, STONE_SINKS = 34, STONE_UNDER = 170, STONE_RISES = 46;   // it still bears her for a moment as it goes; how long it takes to go under, stays there, comes back
const float STONE_DEEP = 1.15f;                // how deep it goes
int   stoneClock(const Stone& s, uint32_t wtick);   // ticks since it began to be in danger; -1: nothing is happening to it
float stoneDown(const Stone& s, float clock);       // 0: up, 1: under the lava
bool  bears(const Stone& s, uint32_t wtick);

// What somebody has built to keep others out: machines that strike in their own time and look at nobody. Everything they do is
// told LEAD ticks before (gold, on the ground), and it is a function of the world's clock only.
enum TrapKind : uint8_t { TR_NEEDLES, TR_ARROW, TR_SHEARS, TR_SPOOL, TR_THREAD, TR_STRIDE, TR_BEAM, TR_BELT, TR_SPIT, TR_COUNT };   // a row of needles; an arrow from a wall; a pair of shears lying across the way; a great spool that rolls down it; a taut thread that turns about the origin; one of the Tall Ones, who walks by without ever looking down; a beam of a burning roof, that falls and goes on burning (v: so many ticks)
struct Trap { uint8_t kind = 0; float x0 = 0, z0 = 0, x1 = 0, z1 = 0; int16_t every = 180, at = 0; float v = 0; };   // from (x0,z0) to (x1,z1); every: ticks between two blows; at: how late it is; v: a speed, or how unequally the needles fall
const float ICE_R = 1.0f, ICE_BIG = 1.75f; const int TUG_T = 14, HELD_FAST = 9999, FOR_HER = 98;   /* Haz::from of the big piece that is thrown at her */   // H_ICE: what the great flake throws. The small ones hold her just until she can still leap over the next blow, the few big ones until it has fallen on her
const int   TRAP_LEAD = 60, SNIP_T = 7;        // the warning; how long the shears stay shut
const float TRAP_FAR = 19, SPOOL_R = 1.0f, SNIP_R = .42f, BEAM_R = .34f, NEEDLE_R = .60f;   // beyond this they are asleep; the spool; half the width of the blades
int  trapClock(const Trap& t, uint32_t wtick);   // ticks since its warning began
const float JET_R = .46f;                      // half the width of a jet of flame (TR_SPIT, and the floating heads)
const float BELT_R = 1.25f;                    // half the width of a moving floor (TR_BELT; v: metres a second). It wounds nobody; whoever leaps is not carried
const float HOOF_R = 1.5f, HOOF_SIDE = 2.3f; const int HOOF_BEAT = 44, HOOFS = 4;   // the foot of a Tall One; how far apart its left and its right feet are (half); ticks between two of its steps
void hoofAt(const Trap& t, int n, float& x, float& z);   // where its nth step falls: ticks TRAP_LEAD + n * HOOF_BEAT of its walk
float spoolAt(const Trap& t, float clock);         // how far the spool has rolled, 0..1; under 0: not yet; over 1: it is gone

// The old guards under the flagstones (chapter 12). One of them if the player has never lost to the King, then more after every defeat. The more
// there are, the less it is an army: only BONES_FIGHT of them fight at a time, some lose their way or quarrel, and the last ones have better things to do.
enum BoneRole : uint8_t { B_FIGHT, B_LOST, B_QUARREL, B_DICE, B_HARP, B_COURT, B_COY, B_SLEEP };
const float FORK_A = .52f; const int LAST_SEES = 36, WATCHERS = 10;   // ticks: a little more than half a second; how many of the old guards look on, at least   // between the three blows that the King shows
const int BONES_MOST = 18, BONES_FIGHT = 3;   // "et plus de 3, ils font n'importe quoi" (the user).   // nothing is ever foreseen of them (the user: "les squelettes on les fait sans prédictions, sinon y'a trop d'UI"): one looks at their swords
int bonesFor(int defeats); BoneRole boneRole(int nth); inline bool fiery(int kind) { return kind >= K_MATCH && kind <= K_LAMP; } const float LAID_R = .95f, LAID_SAFE = .75f;   // how much room Desiris takes on the ground; what no blow may touch
inline bool crowned(int kind) { return kind >= K_GLUT && kind <= K_IRON; } inline bool small(int kind) { return kind == K_SCRAP || kind == K_BONE || fiery(kind) || stray(kind) || (crowned(kind) && kind != K_IRON); }   // numbered above the great ones, but only soldiers
// The burnt wood, before Darius (chapter 3; all three are the user's idea, `embers.cpp` draws them). MATCH MEN keep away and throw balls of fire; the first
// touch does not wound them, it LIGHTS them (Enemy::fear: ticks left to burn), and then they throw themselves at Clare until they have burnt out.
// The FIRE CATERPILLAR leaves flames behind it (H_EMBER), out of which burning insects hatch: they fly straight at her and live a few seconds; each cut
// takes one ring off it and it runs away (fear). The FLOATING HEADS spit fire along a line, stop, and spit again. One caterpillar at a time (World::wormX).
const int   WORM = 6, EMBER_LIFE = 200, MATCH_BURNS = 9 * HZ, MITE_LIVES = 5 * HZ, MITES = 3;
const float EMBER_R = .38f, WORM_STEP = .46f, JET_L = 5.0f, JET_GROWS = .40f;   // JET_GROWS: metres a tick
inline int rings(const Enemy& e) { return e.hp <= 0 ? 0 : 1 + (e.hp - 1) * WORM / (e.hpMax > 0 ? e.hpMax : 1); }   // how many the caterpillar still has
float jetAt(const Enemy& e);                    // how far his fire reaches now; 0: he is not spitting
// THE WOLF IN THE WALL (chapter 6, behind the last door of the old tombs). A black wolf as large as a cart; patchwork hide, like every creature: a cut goes in when he is out of breath.
// He bites straight ahead; below half his life he also lets himself fall (H_RING, one leaps over it); and every third time he PUTS THE LIGHTS OUT (Enemy::var): he goes round her in the dark and bites, and bites again.
// He cannot bear the light: a bomb that bursts near him in the dark, MAW_SHY metres or less, lays him open. The gold on the ground is seen in the dark as well.
const float MAW_SHY = 4.6f, MAW_BITE = 5.0f;   // MAW_BITE: how far one bite carries him
// THE GAME OF THE CAT (catspell.cpp): the player is Mochi, and Clare fights by herself. Fire that falls from the sky, a leap, a push; and nobody must suspect the cat.
enum CatSt : uint8_t { CAT_FREE, CAT_LEAP, CAT_CASTS, CAT_HURT };
enum CatEv : uint8_t { CE_LEAPS, CE_FIRE, CE_PUSH, CE_HURT, CE_SLIPS, CE_LOOKS, CE_HUNTED, CE_CALM };   // Ev::a of EV_CAT
const int FROM_CAT = 96; const float CAT_LOOKS = 42;   // Haz::from of his fire; from so much suspicion on, they turn their heads to him
struct CatMe {   // sus: how much they suspect him; since: ticks since Clare struck; hunter, hunt: who comes for him, for how long; struck: he has struck; last: whose shots may still reach him; shoved: whom he has just thrown on their back; saw: somebody looked at him as he cast; lost: how often he has been hit
    float x = 0, z = 0, yaw = 0, vx = 0, vz = 0, dx = 0, dz = -1, sus = 0, px = 0, pz = 0; int16_t t = 0, fire = 0, push = 0, inv = 0, rest = 0, hunt = 0, since = 999, shove = 0, lastT = 0, lost = 0; uint32_t shoved = 0; uint8_t on = 0, st = 0, spell = 0, hunter = 0, struck = 0, saw = 0, last = 0, leapt = 0, saw2 = 1; float height() const; };   // leapt, saw2: Clare's own mind (clareAlone)
struct World {
    uint32_t tick = 0, wtick = 0, rng = 1;
    Player p; Enemy e[MAX_E]; Cut c[MAX_CUT]; Bomb o[MAX_BOMB]; Echo waits[MAX_ECHO]; Shot s[MAX_SHOT]; Haz h[MAX_HAZ];
    CatMe cat; Input paws; uint8_t decoy = 0;   /* what the player asks of the cat; is somebody being stepped who takes him for the dangerous one? */
    Bounds b; const Trap* traps = nullptr; int nTraps = 0; Stone stones[MAX_STONE]; uint8_t nStones = 0; Deck decks[MAX_DECK]; uint8_t nDecks = 0; float chair = 0;   /* she pushes somebody in a chair with wheels, so far ahead of her: they turn about the CHAIR (the user), and she walks round behind it */ float storey() const;   /* how high her feet are, on the platforms */
    uint8_t ice = 0, sightOk = 0, canStrike = 1, canDash = 1, canBomb = 1, mercy = 0, ally = 0, lies = 0, chase = 0, truce = 0, help = 0, peace = 0, scorned = 0, spared = 0; int16_t calm = 0, rests = 0; float knotX = 0, knotZ = 0;   /* the peace with the cat (catpeace.cpp): scorned, he has been wounded, and it will never come in this fight; calm, ticks for which she has not moved at all; spared, it is made; rests, for how long his red thread has been lying beside her; knot, about what it turns (the middle of the orchard, unless she stands there) */   // peace: she looks at the great lake, and everything is as slow as in the Sight (tarn.cpp); help: Desiris breaks the ice for her, or freezes the Doctor, after too many defeats; truce: nobody attacks; ally: Clare is the player's to move; mercy: the King, Desiris, Mochi or the Seamstress stops there, at that many knots; lies: false Amblicos to keep up
    uint8_t gem = 0, gemN = 0; float gemX = 0, gemZ = 0;   // the Sight is a thing on the ground (a blue ball of thread): it lies there once her meter is full and there is somebody to fight, and walking over it slows the world. No button
    uint8_t grand = 0, grandVar = 0; int16_t grandT = 0; int16_t slapT = 0; float slapV = 0;   uint8_t bitten = 0;   /* how many times her ice has bitten his machine since he struck his button */ float iceX = 0, iceZ = 0;   /* where the flake burst: the pieces come from there */   /* a big piece holds Clare: Desiris walks up to her, slowly, and slaps her; ticks since, and how fast she walks */ float grandX = 0, grandZ = 0;   // a great technique is under way: the kind of whoever casts it, since when, from where
    float chaseZ = 0; /* chase 1: the bridge of the twins, hands that fall; 2: the ground only, but it runs; 3: they clap; 4: hands, and the ground runs */ int16_t chaseT = 0, claps = 0; uint8_t pin = 0, pinBy = 0; int16_t pinT = 0, pinEvery = 0;   /* the doll of Clare in the hands of the twins. pin: 1 a needle, 2 she is squeezed; by the red one or the black one; ticks before it is done; on the bridge, ticks between two of them */ int16_t bossHp = 0, bossMax = 0; int16_t hurtsTaken = 0, cutsHit = 0; int16_t row = 0, breath = 0;   /* the diamonds: cuts in a row; ticks before they go out */ int16_t fellT = 0; uint8_t fellE = 0, rage = 0; float fellX = 0, fellZ = 0;   /* a great one on the ground: ticks left, who, which way; blows still owed */

    Enemy* spawn(int kind, float x, float z, int hp = 0);
    Enemy* dummy(float x, float z, float dx, float dz, float reach, float speed);   // a straw man on a rail: slides about (x,z), never strikes
    Enemy* join(float x, float z);              // Desiris comes to fight beside Clare
    int16_t herT = 0; uint8_t herN = 0, blowN = 0;   // a blow meant for Desiris, not for Clare: ticks before it lands; how many there have been; how many blows since the last
    float wormX[WORM] = {0}, wormZ[WORM] = {0}, wormHX = 0, wormHZ = 0;   // the rings of the caterpillar, each behind the last; where it lives (it never goes far from there)
    uint8_t bones = 0, bonesUp = 0; int16_t boneT = 0;   // the old guards that the King wakes when Desiris comes: how many are to stand (it depends on how often one has lost: BONES), how many have been woken, ticks before the next
    uint8_t laid = 0; float laidX = 0, laidZ = 0;   // where Desiris lies: nobody walks or leaps over her, and none of the King's blows comes near (the user)
    uint8_t least = 0;     // nobody has less life than that (the one who plays on television never beats anybody: relay.cpp)
    uint8_t last = 0;      // the last quarter of the King (the user's idea): Desiris lies on the ground, the old guards have lowered their swords and look on; he is quicker, and Clare sees less far (LAST_SEES)
    void hush();            // it begins: the old guards leave the middle and stand in a ring
    bool broken = false;   // the Seamstress has gone wrong: she keeps her last and quickest pattern to the end
    float lieX = 0, lieZ = 0, lieCX = 0, lieCZ = 0, lieA = 0; uint8_t lieTrue = 0;   // the garden of lies: where the ten swords cross, the middle of the ring, its first angle, which of the ten is him
    void getUp(std::vector<Ev>* ev);             // the one who was thrown to the ground stands again, and answers
    void startGrand(int kind, int var = 0);      // `var`: which of his great patterns (Hiri has three)                  // everybody holds still while the great pattern of `kind` falls; then he is out of breath
    bool circleOut(const Enemy& cat) const; bool catHides() const;   // a bomb has put the circle of Darius out for CIRCLE_OUT ticks
    bool sheltered(const Enemy& e) const;       // the cat, in the circle of his man: nothing reaches him there
    int  foes() const;                          // living enemies that count
    void step(const Input& in, std::vector<Ev>* ev);          // one player tick (and maybe a world tick)
    void stepWorld(std::vector<Ev>* ev);                      // one world tick, Clare inert
    bool worldTicks() const { return (!p.sight && !peace) || tick % SIGHT_SLOW == 0; }
    float rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (rng & 0xffffff) / 16777216.f; }
};

// What Clare sees: the world HORIZON ticks from now, and every blow on the way.
struct Blow { float x, z, r, yaw; int in; uint8_t kind; float len; int who = -1; };   // kind 0 disc, 1 lane; +8 a lie; +16 certain, whatever Clare does; +32 a piece of a bend; +64 one of three, he has not chosen yet; who strikes it
struct Vision { World at[4]; int when[4]; int n = 0, far = HORIZON; /* how far she sees */ std::vector<Blow> blows; };
bool stopsCuts(const Enemy& e);                    // one of those who stop a plain cut
// THE PEACE WITH THE CAT (catpeace.cpp; the user's secret, chapter 3; nothing anywhere may tell it). Whoever does not move at all, and has never wounded him, is missed by everything after CALM_FROM; the slightest move and it begins again from nothing.
const int   CALM_FROM = 3 * HZ, CALM_RAIN = 13 * HZ, CALM_END = 27 * HZ, CALM_CD = 34, CALM_PUSH = 80;   // ticks: from then on they fall beside her; the great rain; Darius cannot go on; between two spells, and between two blows of Darius, meanwhile
void catStep(World& w, const Input& in, std::vector<Ev>* ev); void catFire(World& w, Haz& q, std::vector<Ev>* ev); bool hurtCat(World& w, float fx, float fz, std::vector<Ev>* ev); void catBeside(World& w); Player asTheCat(const World& w); bool hunts(const World& w, int i); bool eyesOn(const World& w, const Enemy& e); Input catPlay(const World& w);   // catspell.cpp
void strikeFoe(World& w, Enemy& e, int dmg, float x, float z, std::vector<Ev>* ev); void bombFoe(World& w, Enemy& e, float x, float z, std::vector<Ev>* ev);   // sim.cpp, for his spells
bool atPeace(const World& w);                    // they fall beside her
void calmTick(World& w);    // one world tick without a move
void fallBeside(World& w, float& x, float& z, float r);   // where that blow falls instead: very near
bool threadStops(World& w, int i, float way);    // his red thread, whoever stands still: it starts beside her, turns nearly half a turn, and stops just before it touches her (the user's picture). False: she has moved, or she stands in the very middle
void threadRests(World& w, Haz& q);
void train(Enemy& e, int drill);   // a soldier who has just come: how well trained
float royalHeight(const Enemy& e, float t);   // the long gallery: how high they are in the air
int deckAt(const World& w, float x, float z, int most = 99);   // the highest storey there, but no higher than that; 0: the ground
bool guarded(int kind);   // the great ones: whoever has the three diamonds
float opening(const World& w, const Enemy& e);   // 0: her cut would be stopped; else how much is left of the moment in which it goes in, 1..0
int phaseLen(const Enemy& e);                    // ticks the current wind-up / strike / recovery lasts
Input botPlay(World& w, const Vision& v);         // a decent player, for tests and the attract mode
Input clareAlone(World& w, const Vision& v);     // Clare in the game of the cat (catspell.cpp): she sees most blows, not all of them
Input mashPlay(World& w);                         // runs at the nearest foe and hammers the sword: the player the fights must refuse
bool aimBomb(const World& now, const World& later, float& x, float& z);   // where a bomb thrown now would go; true if on a ghost
void standIn(const Bounds& b, float& x, float& z);   // back to where Clare can stand
float ringAt(const Haz& h, float t); inline float ringAt(const Haz& h) { return ringAt(h, h.t); } bool icy(const World& w, const Haz& h);   /* the wave is of ice: it is Desiris' answer to the Doctor's */                      // how far the wave has gone (H_RING); under 0: she has not fallen yet
float whirlAt(const Enemy& e, float t); float flightAt(float t);        // which way the chain of the Captain points, t ticks into its sweep; how far he is along his swing (it draws back first)
// THE SKIPPING ROPE (the user's idea): the twins hold a thread between them, and whoever crosses it is cut; then they walk slowly up to Clare and turn it, as for a game. As a great technique (K_DOLLR, var SKIPS) two giants turn a rope of light in the sky.
const int   A_ROPE = 5, ROPE_TAUT = 62, ROPE_READY = 34, ROPE_T = 68, ROPE_TURNS = 4, SKIPS = 3, SKIP_N = 8; const float ROPE_HALF = 2.6f, ROPE_RAD = 1.15f, ROPE_LOW = .34f, ROPE_W = .13f, SKIP_HOP = .06f, SKIP_APART = 3.6f;   // which of their attacks; ticks to take their places, before it is taut; one turn; how many; half its length, how far it swings, below what height it cuts, how thick
extern const int SKIP_AT[SKIP_N];                                        // when the rope of light passes under everybody
inline float ropeTurn(int t) { return t * 6.28318f / ROPE_T; }           // 0: on the ground
float skipTurn(float t);                                                 // the same, for the giants
int   skipNext(int t);                                                   // ticks before it passes, 999: never again
inline bool threadLive(const Haz& h, float t) { return h.from == THREAD_CLOCK || t <= THREAD_TURN; }                             // does it cut now, or is it only being pulled taut
float threadAngle(const Haz& h, float t); inline float threadAngle(const Haz& h) { return threadAngle(h, h.t); }                  // where the turning thread points now (H_THREAD)
void foresee(const World& now, Vision& out, bool deep);
// The garden of lies: ten of him in a ring around Clare, ten swords one after the other, and one of them is real: his body has a shadow, and so has his sword.
const int   LIARS = 10, LIE_WAVES = 5, LIE_SHOW = 54, LIE_FLY = 16, LIE_AFTER = 26, LIE_SEEN = 24, LIE_HURT = 3; const float LIE_RING = 5.0f;
struct LieWave { int k, r, gap, len; };                                // which wave, ticks since it began, ticks from one sword to the next
LieWave lieWave(int t);                                                // k < 0: over
struct LieBody { float x, z, dx, dz; int at; bool real; };             // where he stands, which way his sword goes, when (in ticks of the wave) it leaves
LieBody lieBody(const World& w, int i, int gap);
}  // namespace sol
