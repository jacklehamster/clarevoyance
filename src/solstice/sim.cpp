// sim.cpp — see sim.h. Distances in metres, times in ticks (60 per second).
#include "sim.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "sets.h"
namespace sol {
// the old guards of chapter 12
const int BONES[] = {1, 2, 3, 5, 7, 10, 14, 18}, BONE_FIRST = 70, BONE_NEXT = 26, BONE_AGAIN = 420, BONE_RISES = 44, BONE_ATTACKS = 2, QUARREL_WIND = 34, QUARREL_REST = 70, QUARREL_FALLS = 4;   // how many stand, by number of defeats; ticks: before the first one, between two of them, before one that has fallen gets up again; how many strike at once; one quarrel in QUARREL_FALLS ends with somebody on the ground
int bonesFor(int defeats) { const int n = (int)(sizeof BONES / sizeof *BONES); return BONES[std::min(std::max(defeats, 0), n - 1)]; }
BoneRole boneRole(int nth) { static const BoneRole R[BONES_MOST] = {B_FIGHT, B_FIGHT, B_FIGHT, B_HARP, B_DICE, B_DICE, B_COURT, B_COY, B_SLEEP, B_QUARREL, B_QUARREL, B_LOST, B_DICE, B_DICE, B_LOST, B_SLEEP, B_LOST, B_SLEEP}; return R[nth % BONES_MOST]; }
namespace {
const float TRAVEL = 1.35f;   // with nobody to fight, Clare does not dawdle
const float P_SPEED = 4.3f / HZ, P_R = .30f, E_R = .38f, DASH_SPEED = 15.5f / HZ;
const int   DASH_T = 15, DASH_FULL = 11, DASH_CD = 20, SWING_T = 15, FINISH_T = 34, COMBO_T = 34, INV_T = 66;
const int   HEAVY = 2;                          // knots of life a heavy blow undoes (lance, hammer, rock, King)
const float HELP_NEAR = 1.5f;                   // Desiris never opens the ice nearer than this to Clare
const int WAVE_HOLDS = 80, FLAKE_HOLDS = 60, FLAKE_BIG = 100, RATTLED = 40;   // ticks: how long Desiris' wave holds Clare, and a small or a big piece of her flake, when she fights the Doctor (long enough for his next blow to find her there: the user wants it to be a real danger); how much later the Doctor casts once it has reached him
const float FALL_R = .45f;                      // this near the middle of a hole in the ice, Clare falls in too
const float PROVOKED = 6.f;                     // a cut that lands on nobody calls the nearest foe within this many metres
const float ECHO_R = .95f;                    // how near a waiting blow one must pass (GF_ECHO)
const float AIRCUT_R = .95f, CUT_FWD = .85f, CUT_R = 1.12f, LEAN = 2.7f, LEAN_ECHO = 2.0f; const int CUT_ACTIVE = 5;
const int   BOMB_CD_SIGHT = 34;   // in the Sight she can lay several, before the world has moved
const float GEM_LOST = 8;   // further from her than this, the Sight is lost and falls again
const float GEM_R = .75f, GEM_FAR = 3.2f, GEM_TURN = 2.39996f, SIGHT_SECS = 4.2f;   // how near she picks the Sight up; how far from her it falls, turning each time; how long a full one lasts
const float LAST_RUN = 2.5f, HANDS_RUN = 1.75f; const int CLAP_EVERY = 52, CLAP_REST = 40, CLAPS = 6; const float CLAP_X = 1.70f, CLAP_SIDE = .95f, CLAP_MID = 1.05f;   // the bridge of the twins: how fast it comes undone; their clapping game: both sides, the middle, both sides...
const float CHASE_RUN = 3.1f;                   // m/s: how fast the ground comes undone behind her, under the house
const float SIGHT_CUT = .11f, LONG_CUT = .33f;                   // each cut in the Sight burns this much of it
const int   MAX_ATTACKERS = 2;
// Common soldiers are DRILLED as the story goes (Enemy::var, set where they are spawned; the user: the bosses are fine, everybody else is easy).
// 1: they strike where she is going, come three at a time and rest less. 2: the guards and the lancers strike twice in a row, the second time faster. The ghosts say all of it.
const int   DRILLED_LIFE = 2, DRILLED_ATTACKERS = 3, SECOND_WIND = 25, DRILLED_HURT = 14; const float DRILLED_LEAD = .30f * HZ, DRILLED_REST = .35f, DRILLED_PACE = 1.25f;   // at once; the wind-up of the second blow; how soon they stand up to a cut; how far ahead of her they aim; what is left of their rest; how much faster they walk
bool soldier(int kind) { return kind <= K_BRUTE || small(kind); }
int drilled(const Enemy& e) { return soldier(e.kind) ? e.var : 0; }
// "Les attaques du roi, au lieu de partir droites, de temps en temps ça part en courbe" (the user): one plain blow in ARC_EVERY leaves to one side and comes round to where she was going. Its ghost bends too. Inside the bend nothing touches her.
const int ARC_EVERY = 3, ARC_T = 23, ARC_BITS = 7; const float ARC_L = 7.6f, ARC_A = 1.42f;   // ticks; pieces of the drawn lane; how long it is; how far it turns away from the straight line
// "Il balance 3 prédictions, il ne suit que celle qui a le plus de chance d'attaquer Clare" (the user), from time to time: three ways are shown, in blue; FORK_CHOOSES ticks before he goes he takes the one she is in, or is walking to, and that one is certain. So one may lead him into it, and leave.
const int FORK_EVERY = 5, FORK_AT = 2, FORK_CHOOSES = 26, FORK_WIND = 66;   // never once Desiris is there: too much on the ground (the user)
float arcAt(float yaw, int side, float u) { return yaw + side * ARC_A * (1 - 2 * u); }      // where it points, u: 0..1 along the way

const float HIRI_FAR = 5.2f; const int HIRI_BLUR = 16;   // Hiri is never touched: how far she leaps from Clare; how long the blur of it lasts
const float FIST_R = 1.0f, FIST_BIG = 1.4f, FIST_STOP = .7f, FIST_LEAD = .35f * HZ;   // the two helpers' blows; how short of the impact he stops; the big one aims where she is going
const int FIST_ACTIVE = 4, HELPER_SEEN = 40, HELPER_WEDGED = 240;    // once struck, he is seen for this long, and then he slips away
const float HELPER_FLEE = 4.4f;
const float FLEE = 7.5f, FAN = .25f; const int FLEE_T = 30, SPIKES = 8, RING = 10, SHOCK_WARN = 34, SHOCK_LATE = 20, ALLY_CD = 130; const float FROST_R = 1.45f, MAD_LEAP = 4.6f, SHOCK_R = 1.9f;   // Desiris leaves once she is hurt; her shards, her rows of ice, her cage; how long the Doctor stays frozen
const int CLASH_STUN = 100, CLASH_CUT = 34;  // the twins ran into each other; and how much sooner each cut wakes them
const int TWIN_REST[3] = {40, 28, 16}, TWIN_HASTE[3] = {0, 4, 8}, TWIN_HAND = 12, PIN_TURN = 4;   // the twins, as their life goes down by thirds: before the next blow; how much sooner it comes. From the second third on they strike again in the same breath, once, then twice, and a hand of the giants falls
const int RIPOSTE = 26, RIPOSTE_CD = 26;     // the rage of whoever has been thrown to the ground (King, Captain): ticks before each blow of it lands; then before the next ordinary one
const int KING_FROZEN = 84;                // in the frost of Desiris: time for a whole combo
struct Tune { float speed, range, lunge, width; int16_t hp, wind, strike, recover, cd; };
//                 speed  range lunge  width hp wind strk rec  cd
const Tune T[K_COUNT] = {
    /* guard   */ {2.7f, 2.5f, 2.7f, .85f, 2, 36, 10, 44, 50},
    /* lancer  */ {2.5f, 6.0f, 7.2f, .62f, 2, 44, 16, 52, 80},
    /* archer  */ {2.3f, 8.0f, 0.0f, .30f, 1, 50,  4, 40, 90},
    /* brute   */ {1.7f, 2.6f, 0.4f, 2.0f, 6, 58,  6, 74, 60},
    /* hiri    */ {1.2f, 9.0f, 0.0f, .00f, 1, 40, 10, 40, 70},
    /* helper  */ {3.6f, 4.6f, 0.0f, .80f, 10, 38, 11, 50, 46},
    /* spirolo */ {3.4f, 99.f, 99.f, .80f, 12, 26,  9,  6, 74},
    /* dollr   */ {4.2f, 4.6f, 4.3f, .75f, 1, 40, 12, 26, 60},
    /* dollb   */ {4.2f, 4.6f, 4.3f, .75f, 1, 40, 12, 26, 60},
    /* amblico */ {3.0f, 4.2f, 5.0f, .80f, 14, 40, 11, 46, 60},
    /* king    */ {2.8f, 3.4f, 3.4f, .90f, 16, 38, 11, 44, 56},
    /* seam    */ {0.0f, 99.f, 10.35f, .80f, 7, 45, 12, 3, 0},
    /* desiris */ {4.2f, 6.6f, 0.0f, .30f, 20, 36, 10, 44, 24},
    /* mad     */ {2.6f, 6.6f, 0.0f, .30f, 20, 34, 10, 66, 50},
    /* man     */ {1.7f, 0.0f, 0.0f, .50f, 1, 40, 10, 40, 60},
    /* mochi   */ {6.6f, 0.0f, 0.0f, .30f, 13, 44, 8, 64, 46},
    /* boar    */ {1.9f, 99.f, 0.0f, 1.45f, 22, 62, 84, 46, 64},
    /* scrap   */ {4.3f, 2.3f, 2.5f, .55f, 1, 30, 9, 44, 70},
    /* bear    */ {1.7f, 99.f, 0.0f, .34f, 28, 54, 8, 96, 46},
    /* captain */ {3.0f, 2.9f, 2.7f, .85f, 10, 36, 10, 54, 46},
    /* bone    */ {2.1f, 2.3f, 2.1f, .70f, 1, 50, 10, 60, 90},
    /* match   */ {2.6f, 9.5f, 3.4f, .62f, 1, 48, 12, 34, 96},
    /* grub    */ {2.7f, 99.f, 0.0f, .42f, 11, 40, 10, 40, 60},
    /* mite    */ {4.0f, 99.f, 0.0f, .24f, 1, 40, 10, 40, 60},
    /* lamp    */ {1.7f, 5.0f, 0.0f, .46f, 2, 46, 58, 104, 50},
    /* maw     */ {2.3f, 99.f, 0.0f, 1.30f, 24, 50, 32, 84, 40},
    /* glut    */ {1.9f, 8.5f, 0.0f, .30f, 19, 42, 8, 40, 44},
    /* waltz   */ {3.6f, 4.3f, 3.5f, .66f, 17, 40, 11, 92, 50},
    /* coward  */ {4.7f, 99.f, 0.0f, .30f, 12, 42, 8, 26, 30},
    /* spouse  */ {2.7f, 2.7f, 2.5f, .75f, 14, 40, 10, 46, 52},
    /* consort */ {3.1f, 2.7f, 2.5f, .75f, 14, 36, 10, 46, 46},
    /* iron    */ {3.3f, 3.0f, 2.9f, .85f, 46, 36, 10, 50, 40},
    /* kite    */ {4.6f, 9.0f, 0.0f, .55f, 2, 56, 17, 88, 76},
    /* veil    */ {2.9f, 3.0f, 3.1f, .78f, 3, 44, 10, 58, 56},
    /* needle  */ {0.0f, 12.f, 0.0f, 1.0f, 3, 66,  8, 74, 44},
    /* dummy   */ {0.0f, 0.0f, 0.0f, .50f, 1, 40, 10, 40, 60}};
const int ALONE_BLADE = 46;   // ticks before his blades come down, instead of a whole second
const Tune ALONE = {3.7f, 3.5f, 3.5f, .90f, 16, 33, 10, 40, 34};   // the King, once nobody fights for him any more: nobody is in his way either
const Tune& tuneOf(const Enemy& e) { return e.alone() ? ALONE : T[e.kind]; }
const int   LIT_WIND = 26, LIT_REST = 24, LIT_CD = 6, FLARE_T = 20, FIRE_ATTACKERS = 2;   // a match that burns: before it throws itself, on the ground after it, before the next time; how long it is thrown back as it catches fire; how many of a kind strike at once
const float LIT_PACE = 4.5f, LIT_FROM = 2.7f, FLARE_V = 8.5f, FIREBALL = 7.2f, MATCH_LEAD = .30f * HZ;                      // m/s; how near it comes first
const int   PUFFS = 3, PUFF_AGAIN = 34;                                                    // the heads: they spit, stop, and spit again, so many times; ticks between two of them
const float LAMP_FAR = 3.7f;
const float KITE_ROUND = 3.8f, KITE_TURNS = .95f, KITE_PAST = 1.1f, KITE_LEAD = .34f * HZ, NEEDLE_LEAD = .40f * HZ; const int KITE_TEARS = 13, STRAY_ATTACKERS = 2, VEIL_TRAILS = 9;   // how far from her it circles, radians a second, how far behind her its beak comes down; how far ahead of her they aim; how many of a kind strike at once; ticks between two marks of a hem
const int   EMBER_EVERY = 9, HATCH_EVERY = 175, HATCH_T = 36, WORM_RUNS = 74; const float WORM_HOME = 5.6f, WORM_RUN = 5.4f, WORM_TURN = 1.75f, MITE_TURN = 2.7f;   // the caterpillar

const float WALKER_R = .85f;   // the belly of the Doctor's machine
// The creatures are no riddle: they are BIG. The Unsewn Boar paws the ground, then runs straight on until something
// stops it, and what stops it is the edge of the cloth (or a post): it stays there, dazed, and a few scraps fall out of
// its burst seam. Near, it sweeps its tusks, once, then charges again. Its hide turns a plain cut unless it is dazed or out of breath; a cut
// sharpened by a leap over its charge, and a bomb, always go through.
const float BOAR_R = 1.35f, BOAR_RUN = 13.f, BOAR_NEAR = 3.7f, BOAR_IN = .8f, TUSK_R = 2.4f, TUSK_FWD = 2.1f;   // its body; how fast it charges; nearer than this it uses its tusks; how far inside its body she can stand; the sweep
const int   BOAR_DAZED = 140, BOAR_AGAIN = 38, TUSK_WIND = 46, TUSK_T = 8, SCRAPS = 3, SHED = 2;                // how long it stays dazed; the wind-up of a second charge; the sweep; scraps alive at most, and how many fall at once
// The Half-Sleeper has two heads and never uses both at once: while one fights, the other sleeps. The first rears up and
// brings both paws down where Clare is going; they stick in the mud. The second draws in all the air of the place, and
// Clare with it, then breathes out fans of dye; after that it has no breath left. Those are the two openings. Below half her life nobody
// sleeps any more: one blow follows the other, and the ground cracks in front of her paws. A bomb she swallows while she draws breath chokes her.
const float BEAR_R = 1.45f, SLAM_R = 2.1f, SLAM_NEAR = 1.9f, SLAM_FAR = 3.7f, SLAM_LEAD = .30f * HZ, CRACK_R = 1.15f, CRACK_GAP = 2.0f, PULL = 1.9f, DYE_SPEED = 7.2f, DYE_FAN = .30f;   // her body; the paws, how near and how far they fall, and how much ahead of Clare; the cracks; how fast she draws Clare in (m/s); the breath
const int   BEAR_DAZED = 130, BEAR_WAITS = 100, INHALE = 80, VOLLEYS = 2, VOLLEY_GAP = 24, DYE_SIDE = 3, CRACKS = 3, CRACK_LATE = 11;   // she breathes in for longer than a fuse burns (HORIZON): a bomb thrown when it begins is swallowed; she does not wait longer than that for Clare to come near; volleys in one breath, shots on each side of the middle one
const float RING_FROM = 1.6f, RING_FAR = 15.f, RING_SPEED = 6.f, RING_W = .30f, FLOP_R = 2.5f; const int RING_T = (int)((RING_FAR - RING_FROM) / RING_SPEED * HZ), FLOP_WIND = 66, FLOP_EVERY = 2;   // both heads awake: she lets her whole weight fall. The wave is faster than Clare: no running from it. So many pairs of blows between two falls
int  bearWind(const Enemy& e) { return e.atk == 1 ? INHALE : e.atk == 2 ? FLOP_WIND : T[K_BEAR].wind; }
const float HIPS = 1.5f, HIPS_R = 1.8f; const int HIPS_T = 40;   // whoever stands behind her when she has struck is sat upon
int  exhale(const Enemy& e) { return (VOLLEYS + (e.hp * 2 <= e.hpMax ? 1 : 0)) * VOLLEY_GAP; }
const float MAW_R = 1.35f, MAW_NEAR = 3.4f, MAW_ROUND = 3.1f, MAW_PROWL = 5.2f; const int MAW_AGAIN = 40, MAW_BITES = 3, MAW_HIDES = 46, MAW_TIRED = 104, MAW_DAZED = 150;   // his body; how near he comes; in the dark: how far round her he goes, how fast, ticks before a bite, how many bites, before the first; how long he then lies there, and how long the light holds him
int  mawWind(const Enemy& e) { return e.atk ? FLOP_WIND : e.var ? MAW_AGAIN : T[K_MAW].wind; }
float girth(const Enemy& e) { if (e.kind == K_MAW) return MAW_R; return e.kind == K_MAD ? WALKER_R : e.kind == K_BOAR ? BOAR_R : e.kind == K_BEAR ? BEAR_R : .38f; }                                        // how thick somebody is, for a blade or a bomb (.38: E_R)

// The cat does everything, the man (Darius) decides nothing. Mochi strolls all over the orchard as long as nobody minds him, and casts from wherever he is; struck at, he remembers it for a while and stays near his man, in whose circle nothing reaches him.
const int   FIRES = 3, PAWS = 9, PAW_WAIT = 40, PAW_GAP = 6; const float FIRE_R = 1.1f, PAW_R = .8f, PAW_STEP = 1.15f;
const int   FEAR_T = 445, SCARE_T = 200, CAT_DOWN = 16, CAT_REST = 50, CAT_WAY = 240, CAT_CALM = 110, CAT_BREATH = 300;   // how long he remembers a cut, or one that missed him; out of the arms; how long he sits; one walk at most; between two spells when he is at ease (his own cd otherwise)
const float CAT_STROLL = 1.7f, CAT_WARY = 2.6f, CAT_NEAR = 3.2f, CAT_ROUND = 1.45f, CAT_THERE = .2f, CAT_FAR = 6.5f;   // his pace; near his man; a missed cut that he hears; how far round his man he goes when he is afraid, in circles; there; how far from Clare his walks take him

// The long gallery (chapter 12; the user's idea): those who wore the crown before Donovan step out of their pictures. Each has ONE thing.
//   the hungry one   throws three dishes; every third time he lets his belly fall: a circle, then a wave (leap). Then he lies there like a turtle
//   the dancer       three lunges, each soon after the other, then she curtsies: that is when
//   the coward       runs away, throws his crown (it comes back) and trips over his own cloak
//   husband and wife one blow in two is for the other one
//   the iron one     three blows, or a leap that comes down in a circle; the only great one of them: three diamonds, and a rage
const float GLUT_R = 1.9f, GLUT_HOP = 2.6f, DISH_FAN = .30f, DISH_V = 6.6f, CROWN_V = 8.2f, FLEES = 6.4f, FLEE_X = 2.0f, FLEE_Z = 7.5f, FLEE_THERE = .5f, SQUABBLE = 2.3f, IRON_R = 1.6f, IRON_LEAD = .30f * HZ, IRON_FAR = 7.f;   // his belly; how far he throws himself; the dishes; the crown; nearer than that he runs; where to, about the place where he came out; how near they come to strike each other; where she lands
const int   GLUT_WIND = 64, GLUT_STUCK = 128, GLUT_NTH = 3, WALTZ_NEXT = 27, WALTZ_BLOWS = 3, COWARD_THROWS = 2, COWARD_RUNS = 34, COWARD_TRIPS = 96, CROWN_TURNS = 46, CROWN_LIFE = 96, IRON_NEXT = 27, IRON_FLY = 66, IRON_LANDS = 62, ROYAL_DAZED = 110;   // ticks
const char* const IRON_DOES = "bbsbs";   // b: blows, s: the leap
int royalWind(const Enemy& e) { return e.kind == K_GLUT && e.atk ? GLUT_WIND : e.kind == K_IRON && e.atk ? IRON_FLY : e.x0 && e.kind == K_WALTZ ? WALTZ_NEXT : e.x0 && e.kind == K_IRON ? IRON_NEXT : T[e.kind].wind; }
int royalOpen(const Enemy& e) { return e.kind == K_GLUT && e.atk ? GLUT_STUCK : e.kind == K_COWARD && e.atk ? COWARD_TRIPS : e.kind == K_IRON && e.atk ? IRON_LANDS : T[e.kind].recover; }
bool royalThrows(const Enemy& e) { return e.kind == K_GLUT || e.kind == K_COWARD || (e.kind == K_IRON && e.atk); }   // no blow of the hand comes: nothing to foresee along a line

// The Seamstress is a machine. She never looks at Clare: she sews her pattern, one
// stitch after another, and starts it again. L: a running stitch across the hoop,
// N: a row of needles, T: the taut thread, alone; t: the thread while she goes on
// sewing, O: the spring is spent, her heart is open. One pattern per third of life.
const char* PATTERN[3] = {"LLTLO", "LNLtLLO", "tLLNLtLLO"};
const int   SEAM_WIND[3] = {45, 33, 27}, SEAM_OPEN[3] = {80, 66, 54}, SEAM_REST = 3, NEEDLES = 7, NEEDLE_WAIT = 45, NEEDLE_GAP = 7;
const float SEAM_R = 5.6f, SEAM_TURN = 2.35619f, THREAD_R = .12f;   // she goes from point to point of an eight-pointed star

const float PI = 3.14159265f;
inline float hyp(float a, float b) { return std::sqrt(a * a + b * b); }
const float LEAP_H = 1.05f, LEAP_L = DASH_SPEED * (DASH_FULL + (DASH_T - DASH_FULL) * .55f);   // the top of a leap; how far it goes
// Is there something to leap over that way, and ground behind it? Then she flies over it. Otherwise she slides along, as when she walks.
// Over the lava: to the stone she leaps at (or the bank), and if there is none, into it. True: this leap is one of those.
const float STONE_NEAR = 1.3f, STONE_FAR = 4.75f, STONE_AIM = .47f, STONE_EDGE = .14f;   // how far a stone may be; how much the leap turns by itself towards it (radians: eight ways to run must be enough); how near its rim she may stand
bool overLava(World& w) {
    const Bounds& b = w.b; Player& p = w.p; if (!b.nLava) return false; const float yaw = std::atan2(p.dx, p.dz); auto ground = [&](float x, float z) { return laneDist(b.lanes, b.nl, x, z) <= -P_R - .02f; }; auto hot = [&](float x, float z) { return laneDist(b.lava, b.nLava, x, z) < 0 && laneDist(b.lanes, b.nl, x, z) > 0; };
    auto crosses = [&](float dx, float dz, float L) { for (int i = 1; i < 12; i++) if (hot(p.x + dx * L * i / 12, p.z + dz * L * i / 12)) return true; return false; };
    if (ground(p.x + p.dx * LEAP_L, p.z + p.dz * LEAP_L) && !crosses(p.dx, p.dz, LEAP_L)) return false;   // a plain leap, on the ground
    float best = 9, L = 0, dx = p.dx, dz = p.dz; for (int i = 0; i < w.nStones; i++) { const Stone& s = w.stones[i]; if (p.stone == i + 1 || !bears(s, w.wtick)) continue; const float ax = s.x - p.x, az = s.z - p.z, a = hyp(ax, az); if (a < STONE_NEAR || a > STONE_FAR) continue; const float off = std::fabs(std::remainder(std::atan2(ax, az) - yaw, 2 * PI)), score = off + .06f * std::fabs(a - LEAP_L); if (off < STONE_AIM && score < best) { best = score; L = a; dx = ax / a; dz = az / a; } }
    static const float K[6] = {1, 1.12f, .9f, 1.25f, .8f, 1.38f}, TURN[5] = {0, .2f, -.2f, .42f, -.42f}; for (float t : TURN) for (float k : K) { const float gx = std::sin(yaw + t), gz = std::cos(yaw + t), l = LEAP_L * k, score = std::fabs(t) + .06f * std::fabs(l - LEAP_L); if (score < best && ground(p.x + gx * l, p.z + gz * l) && crosses(gx, gz, l)) { best = score; L = l; dx = gx; dz = gz; } }
    if (L > 0) { p.dx = dx; p.dz = dz; p.yaw = std::atan2(dx, dz); p.leap = L / LEAP_L; p.air = 1; p.stone = 0; return true; }
    if (!hot(p.x + p.dx * LEAP_L, p.z + p.dz * LEAP_L) && !hot(p.x + p.dx * LEAP_L * .6f, p.z + p.dz * LEAP_L * .6f)) return false;   // a wall of rock: she slides along it
    p.leap = 1; p.air = 1; p.stone = 0; return true; }
// The platforms. She leaps at the table she faces, one storey higher at most, and lands on it; if there is none, it is a plain leap, and she may land lower.
const float DECK_AIM = .62f, DECK_FAR = 4.3f, DECK_EDGE = .34f, DECK_UP = .5f;   // how much the leap turns by itself; how long it may be; how far inside the rim she lands; how much rather up than down
bool deckLeap(World& w) {
    if (!w.nDecks) return false; Player& p = w.p; const float yaw = std::atan2(p.dx, p.dz); float best = 9, L = 0, dx = 0, dz = 0; int to = 0;
    for (int i = 0; i < w.nDecks; i++) { const Deck& d = w.decks[i]; const float ax = d.x - p.x, az = d.z - p.z, a = hyp(ax, az); if (d.h > p.lvl + 1 || a < .01f || (a < d.r && d.h <= p.lvl)) continue;   /* the one she stands on. Whoever walks fast (GF_STRIDE) is for an instant a little way INSIDE the wall of a higher one: that one is still to be leapt at */
        const float in = std::fmax(0.f, d.r - DECK_EDGE), l = std::fmin(a + in, std::fmax(a - in, LEAP_L)), off = std::fabs(std::remainder(std::atan2(ax, az) - yaw, 2 * PI)); if (l > DECK_FAR || off > DECK_AIM) continue;
        const float score = off + .08f * std::fabs(l - LEAP_L) - (d.h > p.lvl ? DECK_UP : 0); if (score < best) { best = score; L = l; dx = ax / a; dz = az / a; to = d.h; } }
    if (L <= 0) { p.lvlTo = (int8_t)deckAt(w, p.x + p.dx * LEAP_L, p.z + p.dz * LEAP_L, p.lvl); return false; }
    p.dx = dx; p.dz = dz; p.yaw = std::atan2(dx, dz); p.leap = L / LEAP_L; p.air = 1; p.lvlTo = (int8_t)to; return true; }
void deckHold(World& w) {   // what is higher than she can go is a wall; where there is nothing left under her she comes down
    Player& p = w.p; if (p.st != P_DASH) { if (p.lvlTo >= 0) { p.lvl = (int8_t)deckAt(w, p.x, p.z, p.lvl > p.lvlTo ? p.lvl : p.lvlTo); p.lvlTo = -1; } else p.lvl = (int8_t)deckAt(w, p.x, p.z, p.lvl); }
    const int top = p.lvlTo > p.lvl ? p.lvlTo : p.lvl; for (int i = 0; i < w.nDecks; i++) { const Deck& d = w.decks[i]; if (d.h <= top) continue; const float ax = p.x - d.x, az = p.z - d.z, a = hyp(ax, az), m = d.r + P_R * .5f; if (a < m && a > 1e-3f) { p.x = d.x + ax / a * m; p.z = d.z + az / a * m; } } }
void takeOff(World& w) {
    const Bounds& b = w.b; Player& p = w.p; if (overLava(w) || deckLeap(w)) return;
    const float usual = p.has(GF_FAR) ? FAR_K : 1; p.leap = usual; p.air = 0; auto ground = [&](float x, float z) { if (b.nl) return laneDist(b.lanes, b.nl, x, z) <= -P_R; if (b.round > 0) return hyp(x, z) <= b.round - P_R; return x >= b.x0 + P_R && x <= b.x1 - P_R && z >= b.z0 + P_R && z <= b.z1 - P_R; };
    auto hit = [&](float x, float z, bool low) { for (int i = 0; i < b.n; i++) if (b.solids[i].low == low && hyp(x - b.solids[i].x, z - b.solids[i].z) < b.solids[i].r + P_R) return true; return false; };
    static const float K[7] = {1, 1.12f, .9f, 1.25f, .8f, 1.38f, .7f}; const int STEPS = 14;
    if (p.has(GF_FAR)) { const float L = LEAP_L * usual, x = p.x + p.dx * L, z = p.z + p.dz * L; bool gap = false, wall = false, over = false; for (int i = 1; i < 2 * STEPS; i++) { const float qx = p.x + p.dx * L * i / (2 * STEPS), qz = p.z + p.dz * L * i / (2 * STEPS); gap |= !ground(qx, qz); wall |= hit(qx, qz, false); over |= hit(qx, qz, true); } if (ground(x, z) && !hit(x, z, true) && !hit(x, z, false) && !gap && !wall) { p.air = over; return; } }   // farther, but never from one path to another that no usual leap reaches
    for (float k : K) { const float L = LEAP_L * k; float x = p.x + p.dx * L, z = p.z + p.dz * L; if (!ground(x, z) || hit(x, z, true) || hit(x, z, false)) continue; bool over = false, wall = false; for (int i = 1; i < STEPS; i++) { x = p.x + p.dx * L * i / STEPS; z = p.z + p.dz * L * i / STEPS; wall |= hit(x, z, false); over |= hit(x, z, true) || (b.nl && !ground(x, z) && laneDist(b.lanes, b.nl, x, z) > 0); } if (wall) continue; if (over) { p.air = 1; p.leap = k; } return; } }
void emit(std::vector<Ev>* ev, int k, float x, float z, int a = 0) { if (ev) ev->push_back({(uint8_t)k, x, z, a}); }
void keepIn(const Bounds& b, float& x, float& z, float r, bool props = true, bool low = false) {   // low: she stumbles on what is low, too (nobody else does)
    if (b.nl) { float nx, nz, d = laneDist(b.lanes, b.nl, x, z, &nx, &nz); if (d > -r) { float ax = x - nx, az = z - nz, a = hyp(ax, az), m = a - (d + r); if (a > 1e-4f) { x = nx + ax / a * m; z = nz + az / a * m; } } }
    else if (b.round > 0) { float d = hyp(x, z), m = b.round - r; if (d > m) { x *= m / d; z *= m / d; } }
    else { if (x < b.x0 + r) x = b.x0 + r; if (x > b.x1 - r) x = b.x1 - r; if (z < b.z0 + r) z = b.z0 + r; if (z > b.z1 - r) z = b.z1 - r; }
    if (props) for (int i = 0; i < b.n; i++) { const Solid& s = b.solids[i]; if (s.low && !low) continue; float dx = x - s.x, dz = z - s.z, d = hyp(dx, dz), m = s.r + r; if (d < m) { if (d < 1e-4f) { dx = 1; dz = 0; d = 1; } x = s.x + dx / d * m; z = s.z + dz / d * m; } } }
// What she stands on, over the lava. False: ordinary ground.
bool foothold(World& w, std::vector<Ev>* ev) {
    Player& p = w.p; const Bounds& b = w.b; if (!b.nLava) return false; if (p.burnt) return true; if (p.st == P_DEAD) return false;
    if (!p.stone) { if (laneDist(b.lanes, b.nl, p.x, p.z) < .12f || laneDist(b.lava, b.nLava, p.x, p.z) > 0) return false; for (int i = 0; i < w.nStones && !p.stone; i++) if (hyp(p.x - w.stones[i].x, p.z - w.stones[i].z) < w.stones[i].r + .1f && bears(w.stones[i], w.wtick)) { p.stone = (uint8_t)(i + 1); p.vx = p.vz = 0; } }
    if (p.stone) { Stone& s = w.stones[p.stone - 1]; if (bears(s, w.wtick)) { if (!s.every && !s.t) { s.t = 1; emit(ev, EV_STONE, s.x, s.z, p.stone - 1); } const float dx = p.x - s.x, dz = p.z - s.z, d = hyp(dx, dz), m = s.r - STONE_EDGE; if (d > m) { p.x = s.x + dx / d * m; p.z = s.z + dz / d * m; } return true; } }
    p.burnt = 1; p.stone = 0; p.hp = 0; p.st = P_DEAD; p.t = 0; p.vx = p.vz = 0; w.hurtsTaken++; emit(ev, EV_LAVA, p.x, p.z, 0); emit(ev, EV_DEATH, p.x, p.z, 0); return true; }
void spare(const World& w, float& x, float& z, float r) { if (!w.laid) return; float dx = x - w.laidX, dz = z - w.laidZ, d = hyp(dx, dz); const float m = LAID_R + r; if (d >= m) return; if (d < 1e-3f) { dx = 0; dz = 1; d = 1; } x = w.laidX + dx / d * m; z = w.laidZ + dz / d * m; }   // round her, never over her
Shot* shoot(World& w, float x, float z, float dx, float dz, float sp, int kind, int from) { for (Shot& s : w.s) if (!s.on) { s = Shot(); s.on = 1; s.x = x; s.z = z; s.vx = dx * sp / HZ; s.vz = dz * sp / HZ; s.life = 110; s.kind = (uint8_t)kind; s.from = (uint8_t)from; return &s; } return nullptr; }
Haz* hazard(World& w, float x, float z, float r, int t, int kind, int from) { if (kind != H_THREAD && kind != H_PUSH && atPeace(w)) fallBeside(w, x, z, r); if (kind == H_DISC || kind == H_NEEDLE) spare(w, x, z, r - LAID_R + LAID_SAFE); for (Haz& h : w.h) if (!h.on) { h = Haz(); h.on = 1; h.x = x; h.z = z; h.r = r; h.t = (int16_t)t; h.kind = (uint8_t)kind; h.from = (uint8_t)from; return &h; } return nullptr; }
Cut* cutAt(World& w, float x, float z, float yaw, int foe) { if (const float r = AIRCUT_R - LAID_R + LAID_SAFE; foe && w.laid && hyp(x - w.laidX, z - w.laidZ) < LAID_R + r) { spare(w, x, z, r); yaw = std::atan2(x - w.laidX, z - w.laidZ) + 1.5708f; }   /* along her side, never across her */ for (Cut& c : w.c) if (!c.on) { c = Cut(); c.on = 1; c.x = x; c.z = z; c.yaw = yaw; c.t = (int16_t)(foe ? HORIZON : CUT_T); c.foe = (uint8_t)foe; return &c; } return nullptr; }

void gain(Player& p, float x) { p.meter = std::fmin(1.f, p.meter + x * (p.has(GF_SOON) ? SOON_K : 1)); }
float cutFwd(const Player& p) { return CUT_FWD * (p.has(GF_REACH) ? REACH_K : 1); }
float cutR(const Player& p) { return CUT_R * (p.has(GF_REACH) ? REACH_K : 1); }
bool hurtPlayer(World& w, float fx, float fz, std::vector<Ev>* ev, int dmg = 1) {
    if (w.decoy) return hurtCat(w, fx, fz, ev);   // this one was for the cat
    Player& p = w.p; if (p.st == P_DEAD || w.truce) return false;
    if (p.st == P_DASH) { if (!p.slipT && !p.hasty) { p.slipT = 24; p.edge = EDGE_T; p.combo = 0; gain(p, .28f); emit(ev, EV_SLIP, p.x, p.z); } return false; }
    if (p.inv > 0 || p.slipT > 0) return false;          // slipT: the blow she rushed through is spent
    if (p.st == P_ICE) emit(ev, EV_THAW, p.x, p.z, 1); p.hp = (int16_t)(p.hp > dmg ? p.hp - dmg : 0); w.hurtsTaken++; p.inv = (int16_t)(p.has(GF_VEIL) ? VEIL_T : INV_T); p.st = P_HURT; p.t = 0; p.fell = p.pinned = 0; float dx = p.x - fx, dz = p.z - fz, d = hyp(dx, dz); if (d < 1e-3f) { dx = 0; dz = 1; d = 1; } p.vx = dx / d * 5.2f / HZ; p.vz = dz / d * 5.2f / HZ; p.sight = 0;
    emit(ev, EV_HURT, p.x, p.z, p.hp); if (p.hp <= 0) { p.st = P_DEAD; p.t = 0; emit(ev, EV_DEATH, p.x, p.z); } return true; }
// The ice of Desiris does not wound. It holds.
void freeze(World& w, int ticks, bool big, std::vector<Ev>* ev) { Player& p = w.p; if (p.st == P_DEAD || p.st == P_DASH || p.inv > 0 || w.truce || ticks < 1 || (p.st == P_ICE && !(big && p.iced < HELD_FAST))) return;   /* whoever is held by a small piece may still get the big one */
    p.st = P_ICE; p.t = 0; p.iced = (int16_t)ticks; p.tug = p.wish = 0; p.vx = p.vz = 0; p.buffer = 0; emit(ev, EV_ICE, p.x, p.z, big); }
const float FALL_V = 9.5f, FALL_K = .93f;
bool throwPlayer(World& w, float fx, float fz, std::vector<Ev>* ev) { if (!hurtPlayer(w, fx, fz, ev)) return false; Player& p = w.p; if (p.st == P_HURT) { p.fell = 1; const float d = hyp(p.vx, p.vz); p.yaw = std::atan2(-p.vx, -p.vz); p.vx *= FALL_V / HZ / d; p.vz *= FALL_V / HZ / d; } return true; }   // backwards, off her feet

// Hiri is not strong, she is quick to leave: whatever reaches her finds nobody there.
// The farthest of eight points around Clare; the first one looked at turns, so nobody repeats himself.
void leap(World& w, Enemy& e, float far) {
    float bx = e.x, bz = e.z, best = -1;
    for (int k = 0; k < 8; k++) { float a = e.combo * 2.4f + k * .7854f, x = w.p.x + std::sin(a) * far, z = w.p.z + std::cos(a) * far; keepIn(w.b, x, z, E_R); float d = std::fmin(hyp(x - w.p.x, z - w.p.z), hyp(x - e.x, z - e.z) + 1.5f); if (d > best + .15f) { best = d; bx = x; bz = z; } }
    e.combo++; e.tx = e.x; e.tz = e.z; e.x = bx; e.z = bz; e.st = E_MOVE; e.t = 0; }
void vanish(World& w, Enemy& e, std::vector<Ev>* ev) { emit(ev, EV_EVADE, e.x, e.z, K_HIRI); leap(w, e, HIRI_FAR); e.evade = HIRI_BLUR; emit(ev, EV_EVADE, e.x, e.z, -K_HIRI); }

void answer(World& w, Enemy& e, std::vector<Ev>* ev);
void recoil(World& w, Enemy& e, std::vector<Ev>* ev);
void rebuff(World& w, Enemy& cat, std::vector<Ev>* ev) { cat.fear = (int16_t)std::max<int>(cat.fear, SCARE_T); for (Enemy& m : w.e) if (m.on && m.kind == K_MAN) recoil(w, m, ev); }   // the blade has met the circle
// Fire takes on a match at the first touch, whoever's: it is thrown back, and then it burns.
void ignite(World& w, Enemy& e, float fx, float fz, bool byFriend, std::vector<Ev>* ev) {
    float dx = e.x - fx, dz = e.z - fz, d = hyp(dx, dz); if (d < .05f) { dx = -e.dx; dz = -e.dz; d = 1; } e.fear = MATCH_BURNS; e.flash = 10; e.cd = 0; e.st = E_HURT; e.t = 0; e.tx = dx / d * FLARE_V; e.tz = dz / d * FLARE_V; if (!byFriend) { w.cutsHit++; if (!w.p.sight) gain(w.p, .07f); } emit(ev, EV_FLARE, e.x, e.z, e.kind); }
// How near (x,z) is to somebody: the caterpillar is long.
float apart(const World& w, const Enemy& e, float x, float z) { float d = hyp(e.x - x, e.z - z); if (e.kind == K_GRUB) for (int k = 0; k < rings(e); k++) d = std::fmin(d, hyp(w.wormX[k] - x, w.wormZ[k] - z)); return d; }
void lights(World& w, float x, float z, std::vector<Ev>* ev) { if (w.row < ROW_MOST && ++w.row == ROW_MOST) { w.breath = FULL_T; emit(ev, EV_FULL, x, z); } else if (w.row < ROW_MOST) w.breath = BREATH; }   // one more diamond
// Damage from a cut (byFriend false) or from another enemy's blow (true).
void hurtEnemy(World& w, Enemy& e, int dmg, float fx, float fz, bool byFriend, std::vector<Ev>* ev, bool sharp = false, bool half = false, bool bomb = false) {
    const bool dazed = e.dazed(), great = e.kind >= K_HIRI && !small(e.kind) && e.kind != K_DUMMY;
    if (!e.on || e.st == E_DEAD || e.carried()) return;
    if (e.friendly() || e.watches() || (w.fellT > 0 && (&e == &w.e[w.fellE] || ((e.kind == K_DOLLR || e.kind == K_DOLLB) && (w.e[w.fellE].kind == K_DOLLR || w.e[w.fellE].kind == K_DOLLB))))) return;   // nobody strikes who is on the ground
    if (e.kind == K_MATCH && !e.fear && !sharp) { ignite(w, e, fx, fz, byFriend, ev); return; }
    if (byFriend && fiery(e.kind)) { if (e.kind != K_MATCH || e.st != E_HURT) return; }   // fire does nothing to fire
    if (w.grand == K_AMBLICO && e.kind == K_AMBLICO && !e.lie && !byFriend && !bomb) if (const LieWave v = lieWave(w.grandT); v.k >= 0 && v.r >= LIE_SEEN) {   // she has found the one who has a shadow: he is wounded, the nine others break, and the swords of this ring never leave (the user's idea). It never kills: that is for the fight itself
        e.hp = (int16_t)std::max(1, e.hp - LIE_HURT); e.flash = 14; emit(ev, EV_HIT, e.x, e.z, e.kind); for (int i = 0; i < LIARS; i++) { const LieBody b = lieBody(w, i, v.gap); emit(ev, EV_SHATTER, b.x, b.z); } for (Haz& q : w.h) if (q.on && q.kind == H_BLADE) q.on = 0; w.grandT = (int16_t)(w.grandT + v.len - v.r - 1); return; }
    if (w.grand && !e.lie) { if (!byFriend) emit(ev, EV_CLINK, e.x, e.z, e.kind); return; }   // nothing goes through a great technique
    if (e.kind == K_MAN) { if (!byFriend) recoil(w, e, ev); return; }
    if (w.sheltered(e)) { if (!byFriend) { emit(ev, EV_CLINK, e.x, e.z, e.kind); rebuff(w, e, ev); } return; }   // the circle, and nothing else: anywhere else every cut goes in
    if (e.lie) { e.st = E_DEAD; e.t = 0; emit(ev, EV_SHATTER, e.x, e.z); if (!byFriend) for (int k = 0; k < 6; k++) { float a = k * 1.0472f + .3f; shoot(w, e.x + std::sin(a) * .5f, e.z + std::cos(a) * .5f, std::sin(a), std::cos(a), 5.2f, 1, 99); } return; }
    if (e.kind == K_HIRI && w.foes() > 1) { vanish(w, e, ev); return; }
    if (e.kind == K_SPIROLO && e.st != E_STUN) { if (!byFriend) emit(ev, EV_EVADE, e.x, e.z); return; }
    const bool doll = e.kind == K_DOLLR || e.kind == K_DOLLB, guard = guarded(e.kind), brass = e.kind == K_SEAM;
    if (guard && byFriend && !dazed && e.st != E_STUN && !(e.st == E_RECOVER && !brass) && !e.pricks() && !(e.kind == K_DESIRIS && w.help > 1) && (brass || e.st != E_HURT)) { if (!brass) emit(ev, EV_CLINK, e.x, e.z, e.kind); return; }   // only her own blade counts
    const bool plain = guard && !byFriend && !half && !bomb && !e.aloft(), big = plain && w.row >= ROW_MOST; if (big) { dmg *= BIG_K; w.row = w.breath = 0; if (w.p.hp > 0 && w.p.hp < w.p.top) { w.p.hp++; emit(ev, EV_MEND, w.p.x, w.p.z); } } else if (plain) { lights(w, e.x, e.z, ev); if (e.kind == K_MOCHI && w.row < ROW_MOST) w.breath = CAT_BREATH; }
    if (e.aloft()) { if (!byFriend && e.kind == K_MAD) emit(ev, EV_CLINK, e.x, e.z, e.kind); return; }   // one only hits a leg
    if (giant(e.kind) && !sharp && e.st != E_STUN && e.st != E_RECOVER) { if (!byFriend) emit(ev, EV_CLINK, e.x, e.z, e.kind); return; }   // a hide of patchwork: wait until it is dazed
    if (e.kind >= K_HIRI && e.kind != K_SEAM && e.kind != K_SPIROLO && !guard && !small(e.kind) && e.st == E_HURT && !dazed && !sharp && !byFriend) { emit(ev, EV_CLINK, e.x, e.z, e.kind); return; }   // one plain cut per opening: the great ones guard at once. A rush or a bomb goes through
    if ((great && w.p.gifts) || half || e.part) { int held = 0; if (great) for (uint32_t g = w.p.gifts & MIGHT; g; g &= g - 1) held++; const int need = 100 + TOUGH * std::max(0, held - TOUGH_FROM); e.part += (int16_t)(dmg * (half ? 50 : 100)); dmg = e.part / need; e.part = (int16_t)(e.part % need); }
    e.hp -= (int16_t)dmg; if (doll) { w.bossHp -= (int16_t)dmg; e.hp = w.bossHp > 0 ? 1 : 0; } if (w.least && e.hp < w.least) e.hp = std::min<int16_t>(w.least, e.hpMax); e.flash = 10; e.seen = HELPER_SEEN; if (e.kind == K_MOCHI) { e.fear = FEAR_T; w.scorned = 1; } if (!byFriend) { w.cutsHit++; if (!w.p.sight) gain(w.p, .07f); }
    float dx = e.x - fx, dz = e.z - fz, d = hyp(dx, dz); if (d < .05f) { dx = -e.dx; dz = -e.dz; d = 1; } float push = e.kind == K_SEAM || giant(e.kind) ? 0.f : e.kind == K_BRUTE ? .08f : .30f; e.x += dx / d * push; e.z += dz / d * push; keepIn(w.b, e.x, e.z, E_R);
    if ((e.kind == K_KING || e.kind == K_DESIRIS || e.kind == K_MOCHI || e.kind == K_SEAM || e.kind == K_BEAR || e.kind == K_CAPT || e.kind == K_IRON) && w.mercy && e.hp <= w.mercy) { e.hp = w.mercy; w.truce = 1; e.st = E_STUN; e.t = 0; emit(ev, EV_KILL, e.x, e.z, 250); return; }
    if (e.hp <= 0) { e.st = E_DEAD; e.t = 0; emit(ev, EV_KILL, e.x, e.z, e.kind); if (doll) for (Enemy& o : w.e) if (o.on && (o.kind == K_DOLLR || o.kind == K_DOLLB) && o.st != E_DEAD) { o.st = E_DEAD; o.t = 0; emit(ev, EV_KILL, o.x, o.z, o.kind); } if (e.kind == K_AMBLICO) for (Enemy& o : w.e) if (o.on && o.lie && o.st != E_DEAD) { o.st = E_DEAD; o.t = 0; emit(ev, EV_SHATTER, o.x, o.z); } if (e.kind == K_BOAR) for (Enemy& o : w.e) if (o.on && o.kind == K_SCRAP && o.st != E_DEAD) { o.st = E_DEAD; o.t = 0; emit(ev, EV_KILL, o.x, o.z, o.kind); } if (e.kind == K_GRUB) { for (Enemy& o : w.e) if (o.on && o.kind == K_MITE && o.st != E_DEAD) { o.st = E_DEAD; o.t = 0; } for (Haz& q : w.h) if (q.on && q.kind == H_EMBER) q.t = (int16_t)std::min<int>(q.t, 24); }   /* her fire goes out with her */ return; }
    if (big) { emit(ev, EV_HIT, e.x, e.z, e.kind); emit(ev, EV_FELL, e.x, e.z, e.kind); if (brass) return; w.fellT = FELL_T; w.fellE = (uint8_t)(&e - w.e); w.fellX = dx / d; w.fellZ = dz / d; w.pin = 0; for (Enemy& o : w.e) if (&o == &e || (doll && o.on && (o.kind == K_DOLLR || o.kind == K_DOLLB))) { o.st = E_HURT; o.t = 0; o.atk = o.evade = 0; o.fear = 0; } return; }
    if (e.kind == K_GRUB) { emit(ev, EV_HIT, e.x, e.z, e.kind); e.st = E_MOVE; e.t = 0; e.fear = WORM_RUNS; e.cdSide = 0; return; }   // one ring less: it runs, and leaves fire everywhere
    emit(ev, EV_HIT, e.x, e.z, e.kind); if (dazed) { if (great) { e.t = 0; if (doll) for (Enemy& o : w.e) if (o.on && o.dazed() && (o.kind == K_DOLLR || o.kind == K_DOLLB)) o.t = 0; } return; }   /* a cut wakes a great one; a soldier sleeps on */ bool heavy = e.kind == K_BRUTE || e.kind == K_SEAM || giant(e.kind) || (e.kind == K_KING && e.st == E_STRIKE); bool certain = !byFriend && !sharp && (guard || drilled(e) > 1 || crowned(e.kind) ? e.st == E_MOVE || e.st == E_WIND || e.st == E_STRIKE || e.st == E_HURT : w.canDash && (e.st == E_WIND || e.st == E_STRIKE));   /* a plain cut wounds a great one, or a soldier drilled twice, and stops him in nothing */ if (e.st == E_STUN) { if (doll) for (Enemy& o : w.e) if (o.on && o.st == E_STUN && (o.kind == K_DOLLR || o.kind == K_DOLLB)) o.t += CLASH_CUT; return; } if (!heavy && !certain) { e.st = E_HURT; e.t = 0; } }

void set(Enemy& e, int st); void face(Enemy& e, float x, float z);
// What a bomb does: it opens, the sword finishes (the user asked for it). Nobody dies of one, except what was never alive.
void stun(World& w, Enemy& e, float x, float z, std::vector<Ev>* ev) {
    if (e.kind == K_SPIROLO && e.st == E_STUN) return;
    if (e.lie || w.grand || e.kind == K_DUMMY || e.kind == K_SEAM || e.kind == K_MAN || e.kind == K_SPIROLO || (e.kind == K_HIRI && w.foes() > 1)) { hurtEnemy(w, e, BOMB_DMG, x, z, false, ev, true, false, true); return; }
    if (!e.on || e.st == E_DEAD || e.carried() || e.friendly() || w.truce) return;
    if (w.sheltered(e) && e.wary > 0) { emit(ev, EV_CLINK, e.x, e.z, e.kind); rebuff(w, e, ev); return; }   // a bomb puts the circle out (circleOut), but not twice in a row
    e.flash = 10; if (e.st == E_STUN || e.wary > 0) return; if (e.kind == K_MOCHI) { e.fear = FEAR_T; w.scorned = 1; } if (!w.p.sight) gain(w.p, .07f);
    if (e.kind == K_BEAR) { if (e.atk == 1 && (e.st == E_WIND || (e.st == E_STRIKE && e.t < VOLLEY_GAP))) { set(e, E_STUN); e.combo = 0; e.var ^= 1; emit(ev, EV_TRIP, e.x, e.z, K_BEAR); } else emit(ev, EV_CLINK, e.x, e.z, e.kind); return; }   // she has to swallow it
    if (e.kind == K_BOAR) { if (e.st == E_WIND || (e.st == E_STRIKE && !e.atk)) { set(e, E_STUN); e.wary = WARY_T; emit(ev, EV_TRIP, e.x, e.z, K_BOAR); } else emit(ev, EV_CLINK, e.x, e.z, e.kind); return; }   // under its feet as it runs: it trips
    if (e.kind == K_MAW) { if (e.var) { e.var = 0; e.combo = 0; set(e, E_STUN); emit(ev, EV_TRIP, e.x, e.z, K_MAW); } else emit(ev, EV_CLINK, e.x, e.z, e.kind); return; }   // the light, when he thought that nobody could see him
    if (e.swings()) return;   // it bursts under him
    if (e.kind == K_CAPT && e.atk == 1 && (e.st == E_STRIKE || e.st == E_RECOVER)) { set(e, E_STUN); e.wary = WARY_T; emit(ev, EV_TRIP, e.x, e.z, K_CAPT); return; }   // it was waiting for him where he comes down: he is tangled in his own chain
    if (e.kind == K_MAD) { e.x0 = 0; set(e, E_STUN); e.wary = WARY_T; for (Enemy& q : w.e) if (q.on && q.friendly()) { face(q, e.x, e.z); q.atk = 0; set(q, E_STRIKE); q.cd = ALLY_CD; } emit(ev, EV_TRIP, e.x, e.z, K_MAD); return; }   // Desiris freezes him where it bursts
    const bool great = e.kind >= K_HIRI && !small(e.kind); for (Enemy& o : w.e) if (&o == &e || (o.on && o.st != E_DEAD && (e.kind == K_DOLLR || e.kind == K_DOLLB) && (o.kind == K_DOLLR || o.kind == K_DOLLB))) { set(o, E_HURT); o.t = (int16_t)-(great ? DAZE_GREAT : DAZE_T); o.wary = (int16_t)(great ? WARY_T : 0); }   // what one of the twins feels, the other feels
    e.seen = (int16_t)std::max<int>(e.seen, DAZE_GREAT + HELPER_SEEN); emit(ev, EV_TRIP, e.x, e.z, e.kind); }

float kiteDives(const Enemy& e) { return hyp(e.tx - e.ox, e.tz - e.oz); }
void face(Enemy& e, float x, float z) { float dx = x - e.x, dz = z - e.z, d = hyp(dx, dz); if (d > 1e-3f) { e.dx = dx / d; e.dz = dz / d; e.yaw = std::atan2(e.dx, e.dz); } }
void go(World& w, Enemy& e, float dx, float dz, float sp) { e.x += dx * sp / HZ; e.z += dz * sp / HZ; if (!e.watches()) spare(w, e.x, e.z, E_R); keepIn(w.b, e.x, e.z, E_R); }
int attackers(const World& w, bool bones = false) { int n = 0; for (const Enemy& e : w.e) if (e.on && !e.lie && (e.kind == K_BONE) == bones && !e.friendly() && e.kind != K_HIRI && !e.ranked() && (e.st == E_WIND || e.st == E_STRIKE)) n++; return n; }
void set(Enemy& e, int st) { e.st = (uint8_t)st; e.t = 0; }

// A wasted cut is an opening: the nearest `n` foes who were waiting their turn stop waiting.
void provoke(World& w, int n) { while (n-- > 0) { int k = -1; float best = PROVOKED; for (int i = 0; i < MAX_E; i++) { Enemy& e = w.e[i]; if (!e.on || e.lie || e.st != E_MOVE || e.kind == K_HIRI || e.kind == K_SEAM || e.nobody() || e.cd <= 0) continue; float d = hyp(e.x - w.p.x, e.z - w.p.z); if (d < best) { best = d; k = i; } } if (k < 0) return; w.e[k].cd = 0; } }

// The damaging part of a lunge: anything in front of the attacker.
void lungeHits(World& w, Enemy& e, int self, float width, std::vector<Ev>* ev) {
    float hx = e.x + e.dx * .55f, hz = e.z + e.dz * .55f; Player& p = w.p; if (hyp(p.x - hx, p.z - hz) < width + P_R) if (!e.lie) hurtPlayer(w, e.x, e.z, ev, e.kind == K_LANCER || e.kind == K_KING ? HEAVY : 1);
    if (!e.lie) for (int i = 0; i < MAX_E; i++) { Enemy& o = w.e[i]; if (i == self || !o.on || o.st == E_DEAD || o.st == E_HURT || o.st == E_STUN || o.lie || o.kind == K_HIRI || o.kind == K_KING || o.kind == K_AMBLICO || giant(o.kind)) continue; bool dolls = e.kind == K_DOLLR || e.kind == K_DOLLB; if (dolls) continue; if (e.kind == K_HELPER || (e.kind == K_BONE && o.kind == K_BONE) || o.watches()) continue; if (hyp(o.x - hx, o.z - hz) < width * .8f + E_R) hurtEnemy(w, o, 1, e.x, e.z, true, ev); } }

void begin(World& w, Enemy& e, std::vector<Ev>* ev, float tx, float tz);
// They do not only look at Clare: one blow in HER_TURN is for Desiris. She glides out of the way, or she is thrown on her back and gets up again; she never leaves the fight. Meanwhile nobody watches Clare.
const int HIS_ROUND = 3, HER_KNEELS_FURIOUS = 84, HER_FALLS = 6;   // the Doctor: one spell in HIS_ROUND is for Clare, the others for Desiris; she gets up faster, and only one spell in HER_FALLS throws her
const int HER_TURN = 2, HER_GLIDE = 15, HER_FLIES = 20, HER_LIES = 78, HER_KNEELS = 104; const float HER_ASIDE = 2.6f, HER_THROWN = 2.4f, HER_NEAR = 2.3f, HE_STRIDES = 5.2f, HER_WITHIN = 7.5f;
Enemy* friendUp(World& w) { for (Enemy& q : w.e) if (q.on && q.friendly()) return q.st == E_MOVE || q.st == E_RECOVER ? &q : nullptr; return nullptr; }
// What is thrown at everybody (a wave, a circle, a blade in the air) does not spare her either: whatever passes where she stands throws her on her back.
void floored(World& w, float x, float z, float reach, float wide, std::vector<Ev>* ev) {   // from (x,z), whatever is at `reach` metres, give or take `wide`
    for (Enemy& q : w.e) if (q.on && q.friendly() && q.st != E_HURT && q.st != E_IDLE && q.st != E_ENTER && q.evade <= 0 && !(q.atk == 3 && (q.st == E_WIND || q.st == E_STRIKE) && q.wary > 0) /* she is answering it */ && !w.truce) { const float dx = q.x - x, dz = q.z - z, d = hyp(dx, dz), v = HER_THROWN * 2 / HER_FLIES; if (std::fabs(d - reach) > wide + E_R) continue;
        for (Haz& h : w.h) if (h.on && h.kind == H_FROST && h.t > 0) h.on = 0;   /* she had not finished */ w.herT = 0; bool mad = false; for (const Enemy& o : w.e) mad |= o.on && o.kind == K_MAD; if (!mad) w.herN |= 1; /* a fall is a fall: she glides aside from his next blow (the Doctor counts otherwise) */ q.tx = d > .05f ? dx / d * v : 0; q.tz = d > .05f ? dz / d * v : v; set(q, E_HURT); emit(ev, EV_DOWN, q.x, q.z); } }
Enemy* herTurn(World& w, const Enemy& e) { Enemy* q = friendUp(w); if (!q || w.herT > 0 || hyp(q->x - e.x, q->z - e.z) > HER_WITHIN || (e.kind == K_MAD ? w.blowN++ % HIS_ROUND == 0 : ++w.blowN < HER_TURN)) return nullptr; if (e.kind != K_MAD) w.blowN = 0; return q; }
// The rage of whoever has been thrown to the ground and has no great technique: blow after blow, each soon. One leaps over it, and that sharpens the next cut.
// None of the King's blows goes over Desiris: if the straight one would, it bends round her, and if both bends would, he strikes beside her.
bool overHer(const World& w, const Enemy& e, float yaw, int arc) {
    const Tune& t = tuneOf(e); const int N = arc ? ARC_T : t.strike; const float L = (arc ? ARC_L : t.lunge) / N; float x = e.x, z = e.z;
    for (int k = 0; k <= N; k++) { const float a = arc ? arcAt(yaw, arc, (k + .5f) / ARC_T) : yaw; if (hyp(x + std::sin(a) * .55f - w.laidX, z + std::cos(a) * .55f - w.laidZ) < LAID_SAFE + t.width || hyp(x - w.laidX, z - w.laidZ) < LAID_R + E_R - .02f) return true; x += std::sin(a) * L; z += std::cos(a) * L; } return false; }
void sparesHer(World& w, Enemy& e) {
    if (!w.laid || e.kind != K_KING || e.atk || !overHer(w, e, e.yaw, e.arc)) return; e.fork = 0; const int side = e.arc ? e.arc : w.wtick & 1 ? 1 : -1;
    for (int k = 0; k < 2; k++) if (!overHer(w, e, e.yaw, k ? -side : side)) { e.arc = (int8_t)(k ? -side : side); return; }
    e.arc = 0; for (int k = 0; k <= 12; k++) for (int q = -1; q <= 1; q += 2) if (const float a = e.yaw + q * k * .25f; !overHer(w, e, a, 0)) { e.yaw = a; e.dx = std::sin(a); e.dz = std::cos(a); return; } }
void answer(World& w, Enemy& e, std::vector<Ev>* ev) { if (w.p.st == P_DEAD) return; if (w.rage) w.rage--; e.atk = 0; e.x0 = 0; e.combo = 1; begin(w, e, ev, w.p.x, w.p.z); e.t = (int16_t)(T[e.kind].wind - RIPOSTE); e.fear = 1; sparesHer(w, e); }
void begin(World& w, Enemy& e, std::vector<Ev>* ev, float tx, float tz) { e.arc = 0; e.fork = 0; face(e, tx, tz); e.tx = tx; e.tz = tz; set(e, E_WIND); emit(ev, EV_WIND, e.x, e.z, e.kind); (void)w; }

// Soldiers, helpers, Amblico and his reflections share one skeleton: close in,
// take a turn, wind up (the direction is fixed there: the future is locked),
// lunge, catch breath.
void brain(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; const Tune& t = tuneOf(e); Player& p = w.p; float dx = p.x - e.x, dz = p.z - e.z, d = hyp(dx, dz); if (d < 1e-3f) d = 1e-3f; dx /= d; dz /= d; e.t++; if (e.cd > 0) e.cd--; if (e.flash > 0) e.flash--; if (e.seen > 0) e.seen--; if (e.evade > 0) e.evade--;
    if (e.kind == K_DUMMY) { if (e.st == E_DEAD) { if (e.t > 80) e.on = 0; return; } e.st = E_IDLE; float u = std::sin((w.wtick + e.x0) * (e.combo / 1000.f)) * (e.var / 10.f); e.x = e.tx + e.dx * u; e.z = e.tz + e.dz * u; return; }
    if (e.knelt && e.st != E_DEAD) { if (!e.dazed()) e.st = E_IDLE; return; }   // he holds his head, and looks at nobody
    bool idleAll = w.truce || p.st == P_DEAD;
    switch (e.st) {
    case E_IDLE: face(e, p.x, p.z); return;
    case E_ENTER: face(e, p.x, p.z); if (e.t > 24) set(e, E_MOVE); return;
    case E_HURT: if (e.kind == K_HELPER) { if (e.t >= HELPER_SEEN) { leap(w, e, HELPER_FLEE); e.cd = 30; } return; }
        if (e.t >= (e.kind == K_KING ? 16 : drilled(e) ? DRILLED_HURT : 26)) { set(e, E_MOVE); e.cd = drilled(e) ? 0 : 8; } return;      // he pays it back
    case E_STUN: if (e.t >= (e.kind == K_KING ? KING_FROZEN : 130)) { set(e, E_MOVE); e.cd = 40; } return;
    case E_DEAD: if (e.t > 80) e.on = 0; return;
    default: break; }

    // Amblico hides among his own reflections, and changes places with them.
    if (e.kind == K_AMBLICO && !e.lie && w.lies && !idleAll) { int n = 0, k0 = -1; for (int k = 0; k < MAX_E; k++) if (w.e[k].on && w.e[k].lie && w.e[k].st != E_DEAD) { n++; if (k0 < 0 || (w.wtick / 60) % 3 == (unsigned)k % 3) k0 = k; }
        if (n < w.lies && w.wtick % 150 == 20) { float a = w.rnd() * 6.283f; float lx = p.x + std::sin(a) * 4.6f, lz = p.z + std::cos(a) * 4.6f; keepIn(w.b, lx, lz, E_R); if (Enemy* q = w.spawn(K_AMBLICO, lx, lz, 1)) { q->lie = 1; q->cd = (int16_t)(40 + w.rnd() * 60); emit(ev, EV_EVADE, lx, lz, 2); } }
        else if (k0 >= 0 && w.wtick % 330 == 200 && e.st == E_MOVE) { Enemy& q = w.e[k0]; std::swap(e.x, q.x); std::swap(e.z, q.z); emit(ev, EV_EVADE, e.x, e.z, 2); emit(ev, EV_EVADE, q.x, q.z, 2); } }

    if (e.st == E_MOVE) {
        face(e, p.x, p.z); if (idleAll) return;
        bool ready = e.cd <= 0 && d < t.range && (e.lie || attackers(w, e.kind == K_BONE) < (e.kind == K_BONE ? BONE_ATTACKS : drilled(e) ? DRILLED_ATTACKERS : MAX_ATTACKERS)); const float lead = drilled(e) ? DRILLED_LEAD : 0; if (ready && soldier(e.kind)) e.atk = 0;
        if (e.kind == K_HELPER && d >= t.range && e.t > HELPER_WEDGED) { leap(w, e, HELPER_FLEE); return; }   // caught behind a stone: he goes round it
        if (e.ranked()) {   // in the ranks: he looks straight ahead and looses with his half, on the clock of the world. They only break when she is upon them
            if (d < RANK_BREAKS) { e.nth = 0; e.cd = 24; return; } e.yaw = e.arcYaw; e.dx = std::sin(e.yaw); e.dz = std::cos(e.yaw); if ((w.wtick + (e.nth == 2 ? RANK_EVERY / 2 : 0)) % RANK_EVERY == 0) begin(w, e, ev, e.x + e.dx * 6, e.z + e.dz * 6); return; }
        switch (e.kind) {
        case K_ARCHER: if (d < 4.2f) go(w, e, -dx, -dz, t.speed); else if (d > 7.4f) go(w, e, dx, dz, t.speed); else go(w, e, dz * (i & 1 ? 1.f : -1.f), -dx * (i & 1 ? 1.f : -1.f), t.speed * .45f); break;
        case K_HIRI: go(w, e, dz * .6f * ((w.wtick / 240) & 1 ? 1.f : -1.f), 0, t.speed); if (w.foes() <= 1) { if (d < 6) go(w, e, -dx, -dz, 3.1f); return; } for (const Enemy& o : w.e) if (o.on && o.kind == K_HELPER && o.st == E_WIND && o.t < 3) { set(e, E_WIND); break; } return;   // she waves her hands when they strike: it looks like her doing
        case K_LANCER: if (drilled(e) && d > 5.4f) go(w, e, dx, dz, t.speed * DRILLED_PACE); else if (d < 3.6f) go(w, e, -dx, -dz, t.speed * .8f); else if (d > 5.4f) go(w, e, dx, dz, t.speed); else go(w, e, dz * (i & 1 ? 1.f : -1.f), -dx * (i & 1 ? 1.f : -1.f), t.speed * .5f); break;
        default: { float want = e.cd > 0 || !ready ? t.range * .92f + (e.cd > 30 ? 1.1f : 0) : t.range * .7f; if (d > want + .2f) go(w, e, dx, dz, t.speed * (drilled(e) ? DRILLED_PACE : 1)); else if (d < want - .5f) go(w, e, -dx, -dz, t.speed * .55f); float s = (i & 1) ? 1.f : -1.f; go(w, e, dz * s, -dx * s, t.speed * .38f); } }
        // keep off one another
        for (int j = 0; j < MAX_E; j++) if (j != i && w.e[j].on && w.e[j].st != E_DEAD) { float ax = e.x - w.e[j].x, az = e.z - w.e[j].z, a = hyp(ax, az); if (a < 1.15f && a > 1e-3f) { e.x += ax / a * .018f; e.z += az / a * .018f; } }
        if (Enemy* her = ready && e.kind == K_KING ? herTurn(w, e) : nullptr) { e.atk = 0; begin(w, e, ev, her->x, her->z); w.herT = (int16_t)(t.wind + 4); return; }
        if (ready) { if (e.kind == K_KING) { float k = .42f * HZ; e.combo = (int16_t)((e.combo + 1) % 4); e.atk = (e.combo == 3 || (e.hp <= e.hpMax / 2 && e.combo == 1)) ? 1 : 0; begin(w, e, ev, p.x + p.hx * k, p.z + p.hz * k); if (!e.atk && ++e.nth % ARC_EVERY == 0) e.arc = e.nth / ARC_EVERY & 1 ? 1 : -1; if (!e.atk && !e.arc && !e.alone() && e.nth % FORK_EVERY == FORK_AT && std::none_of(std::begin(w.e), std::end(w.e), [](const Enemy& q) { return q.on && q.friendly(); })) { e.fork = 1; e.arcYaw = e.yaw; } if (e.atk) for (int k2 = 0; k2 < (e.hp <= e.hpMax / 2 ? 5 : 3); k2++) { int n = e.hp <= e.hpMax / 2 ? 5 : 3; float a = k2 * 6.28318f / n + (w.wtick % 60) * .1f; cutAt(w, p.x + p.hx * k + std::sin(a) * 1.7f, p.z + p.hz * k + std::cos(a) * 1.7f, a + 1.5708f, 1); if (e.alone()) for (Cut& q : w.c) if (q.on && q.foe && q.t == HORIZON) q.t = ALONE_BLADE; } sparesHer(w, e); }
            else if (e.kind == K_HELPER) { float k = e.var ? FIST_LEAD : 0, x = p.x + p.hx * k, z = p.z + p.hz * k; keepIn(w.b, x, z, E_R); begin(w, e, ev, x, z); hazard(w, x, z, e.var ? FIST_BIG : FIST_R, t.wind + t.strike, H_FIST, i); }
            else if (e.kind == K_BRUTE) { begin(w, e, ev, p.x + p.hx * lead, p.z + p.hz * lead); hazard(w, e.x + e.dx * 1.7f, e.z + e.dz * 1.7f, t.width, t.wind, H_DISC, i); }
            else begin(w, e, ev, p.x + p.hx * lead, p.z + p.hz * lead); }
        return; }
    if (e.st == E_WIND) {
        // Donovan never strikes where you are; he waits, reads a dash, and corrects.
        if (e.kind == K_KING && w.herT > 0) if (Enemy* her = friendUp(w)) { const float hx = her->x - e.x, hz = her->z - e.z, q = std::fmax(.01f, hyp(hx, hz)); if (e.t < t.wind - HER_GLIDE) face(e, her->x, her->z); if (q > HER_NEAR) { const float fx = e.dx, fz = e.dz; go(w, e, hx / q, hz / q, HE_STRIDES); e.dx = fx; e.dz = fz; } }   // he strides up to her
        if (e.kind == K_KING && !w.herT && e.hp <= e.hpMax / 2 && e.t == 20 && p.st == P_DASH && !e.atk && !e.fork) { face(e, p.x + p.dx * 1.6f, p.z + p.dz * 1.6f); sparesHer(w, e); }
        if (e.fork == 1 && e.t >= FORK_WIND - FORK_CHOOSES) { const float k = FORK_CHOOSES * .5f / HZ, to = std::atan2(p.x + p.vx * k - e.x, p.z + p.vz * k - e.z); int best = 0; float off = 9; for (int q = -1; q <= 1; q++) { const float a = std::fabs(std::remainder(to - e.arcYaw - q * FORK_A, 6.2831853f)); if (a < off) { off = a; best = q; } } e.fork = 2; e.yaw = e.arcYaw + best * FORK_A; e.dx = std::sin(e.yaw); e.dz = std::cos(e.yaw); emit(ev, EV_WIND, e.x, e.z, e.kind); }
        if (e.t >= (soldier(e.kind) && e.atk ? SECOND_WIND : e.fork ? FORK_WIND : t.wind)) { set(e, E_STRIKE); emit(ev, e.kind == K_ARCHER ? EV_SHOOT : EV_STRIKE, e.x, e.z, e.kind); if (e.kind == K_ARCHER) shoot(w, e.x + e.dx * .6f, e.z + e.dz * .6f, e.dx, e.dz, 13.5f, 0, i); if (e.kind == K_AMBLICO && e.combo++ % 2 == 1 && !e.lie) for (int k = -1; k <= 1; k++) { float a = e.yaw + k * .34f; shoot(w, e.x + std::sin(a) * .6f, e.z + std::cos(a) * .6f, std::sin(a), std::cos(a), 8.5f, 1, i); } }
        return; }
    if (e.st == E_STRIKE) { if (e.kind == K_HELPER) { float ax = e.tx - e.x, az = e.tz - e.z, a = hyp(ax, az), go1 = std::fmax(0.f, a - FIST_STOP) / std::fmax(1, t.strike - e.t); if (a > .01f) go(w, e, ax / a, az / a, go1 * HZ); }   // he lands beside his own blow, and catches his breath there
        else if (e.arc) { if (e.t <= 1) e.arcYaw = e.yaw; e.yaw = arcAt(e.arcYaw, e.arc, (e.t - .5f) / ARC_T); e.dx = std::sin(e.yaw); e.dz = std::cos(e.yaw); go(w, e, e.dx, e.dz, ARC_L / ARC_T * HZ); lungeHits(w, e, i, t.width, ev); if (e.t >= ARC_T) set(e, E_RECOVER); return; }
        else if (e.kind != K_ARCHER && e.kind != K_BRUTE && e.kind != K_HIRI) { go(w, e, e.dx, e.dz, t.lunge / t.strike * HZ); lungeHits(w, e, i, t.width, ev); } if (e.t >= t.strike) { if (drilled(e) > 1 && !e.atk && !idleAll && (e.kind == K_GUARD || e.kind == K_LANCER)) { begin(w, e, ev, p.x + p.hx * DRILLED_LEAD * .5f, p.z + p.hz * DRILLED_LEAD * .5f); e.atk = 1; } else set(e, E_RECOVER); } return; }
    if (e.st == E_RECOVER) { int rec = t.recover; if (e.kind == K_KING && !e.atk && e.hp <= e.hpMax / 2 && e.combo % 2 == 0) rec = 14; if (e.kind == K_KING && e.fear) { e.fear = 0; set(e, E_MOVE); e.cd = RIPOSTE_CD; if (w.rage) answer(w, e, ev); return; } if (e.t >= rec) { set(e, E_MOVE); e.cd = (int16_t)(t.cd * (.75f + .5f * ((i * 37 + w.wtick) % 100) / 100.f)); if (rec == 14) e.cd = 0; if (drilled(e)) e.cd = (int16_t)(e.cd * DRILLED_REST); } }
}

// ---- the burnt wood
int busy(const World& w, int kind) { int n = 0; for (const Enemy& e : w.e) if (e.on && e.kind == kind && (e.st == E_WIND || e.st == E_STRIKE)) n++; return n; }
void spread(World& w, int i, float want) { Enemy& e = w.e[i]; for (int j = 0; j < MAX_E; j++) if (j != i && w.e[j].on && w.e[j].st != E_DEAD) { const float ax = e.x - w.e[j].x, az = e.z - w.e[j].z, a = hyp(ax, az); if (a < want && a > 1e-3f) { e.x += ax / a * .02f; e.z += az / a * .02f; } } }
void turnTo(Enemy& e, float yaw, float most) { const float a = std::remainder(yaw - e.yaw, 2 * PI); e.yaw += std::fmin(most, std::fmax(-most, a)); e.dx = std::sin(e.yaw); e.dz = std::cos(e.yaw); }
bool clocks(Enemy& e) { e.t++; if (e.cd > 0) e.cd--; if (e.flash > 0) e.flash--; if (e.st == E_DEAD && e.t > 80) e.on = 0; return e.st != E_DEAD; }
void match(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; const Tune& t = T[K_MATCH]; Player& p = w.p; if (!clocks(e)) return; const float dx = p.x - e.x, dz = p.z - e.z, d = std::fmax(hyp(dx, dz), 1e-3f), side = i & 1 ? 1.f : -1.f; const bool idle = w.truce || p.st == P_DEAD, lit = e.fear > 0;
    if (lit && !w.truce && !--e.fear) { set(e, E_DEAD); emit(ev, EV_KILL, e.x, e.z, K_MATCH); return; }   // burnt out
    switch (e.st) {
    case E_IDLE: return;
    case E_ENTER: face(e, p.x, p.z); if (e.t > 24) set(e, E_MOVE); return;
    case E_HURT: if (e.t >= 0 && e.t < FLARE_T) { const float k = 1 - e.t / (float)FLARE_T; e.x += e.tx * k / HZ; e.z += e.tz * k / HZ; keepIn(w.b, e.x, e.z, E_R); } if (e.t >= FLARE_T) { set(e, E_MOVE); e.tx = e.tz = 0; } return;
    case E_STUN: if (e.t >= 130) set(e, E_MOVE); return;
    case E_WIND: if (e.t >= (lit ? LIT_WIND : t.wind)) { set(e, E_STRIKE); emit(ev, lit ? EV_STRIKE : EV_SHOOT, e.x, e.z, K_MATCH); if (!lit) shoot(w, e.x + e.dx * .6f, e.z + e.dz * .6f, e.dx, e.dz, FIREBALL, 4, i); } return;
    case E_STRIKE: if (lit) { go(w, e, e.dx, e.dz, t.lunge / t.strike * HZ); lungeHits(w, e, i, t.width, ev); } if (e.t >= t.strike) set(e, E_RECOVER); return;
    case E_RECOVER: if (e.t >= (lit ? LIT_REST : t.recover)) { set(e, E_MOVE); e.cd = (int16_t)(lit ? LIT_CD : t.cd * (.75f + .5f * ((i * 37 + w.wtick) % 100) / 100.f)); } return;
    default: break; }
    face(e, p.x, p.z); if (idle) return; const float ux = dx / d, uz = dz / d; spread(w, i, lit ? 1.0f : 1.6f);
    if (lit) { if (d > LIT_FROM * .8f) go(w, e, ux, uz, LIT_PACE); go(w, e, uz * side, -ux * side, 1.1f); if (e.cd <= 0 && d < LIT_FROM && busy(w, K_MATCH) < FIRE_ATTACKERS + 1) begin(w, e, ev, p.x, p.z); return; }
    if (d < 5.0f) go(w, e, -ux, -uz, t.speed); else if (d > 7.6f) go(w, e, ux, uz, t.speed); go(w, e, uz * side, -ux * side, t.speed * .5f);
    if (e.cd <= 0 && d < t.range && busy(w, K_MATCH) < FIRE_ATTACKERS) begin(w, e, ev, p.x + p.hx * MATCH_LEAD, p.z + p.hz * MATCH_LEAD); }
void grub(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; Player& p = w.p; if (!clocks(e) || e.st == E_IDLE) return; if (e.st == E_ENTER) { if (e.t > 30) { set(e, E_MOVE); e.cdSide = HATCH_EVERY / 2; } return; } if (e.st == E_HURT || e.st == E_STUN) { if (e.t < (e.st == E_STUN ? 130 : 0)) return; set(e, E_MOVE); }
    const bool runs = e.fear > 0; if (runs) e.fear--; const float to = std::atan2(p.x - e.x, p.z - e.z), v = (runs ? WORM_RUN : T[K_GRUB].speed) / HZ;
    turnTo(e, (runs || p.st == P_DEAD || w.truce ? to + PI : to) + .55f * std::sin(w.wtick * .045f), WORM_TURN * (runs ? 1.6f : 1) / HZ); const float ox = e.x, oz = e.z; e.x += e.dx * v; e.z += e.dz * v; keepIn(w.b, e.x, e.z, E_R); { const float hx = e.x - w.wormHX, hz = e.z - w.wormHZ, h = hyp(hx, hz); if (h > WORM_HOME) { e.x = w.wormHX + hx / h * WORM_HOME; e.z = w.wormHZ + hz / h * WORM_HOME; } }
    if (hyp(e.x - ox, e.z - oz) < v * .75f) { const float side = std::remainder(to - e.yaw, 2 * PI) > 0 ? 1.f : -1.f; turnTo(e, e.yaw + side, WORM_TURN * 3 / HZ); }      // the end of the cloth: it turns round
    float hx = e.x, hz = e.z; for (int k = 0; k < WORM; k++) { float ax = w.wormX[k] - hx, az = w.wormZ[k] - hz; const float a = hyp(ax, az); if (a > WORM_STEP) { w.wormX[k] = hx + ax / a * WORM_STEP; w.wormZ[k] = hz + az / a * WORM_STEP; } hx = w.wormX[k]; hz = w.wormZ[k]; }
    if (w.truce) return; const int tail = rings(e) - 1; if (e.t % EMBER_EVERY == 0) hazard(w, w.wormX[tail], w.wormZ[tail], EMBER_R, EMBER_LIFE, H_EMBER, i);
    if (!runs) for (int k = -1; k <= tail; k++) { const float x = k < 0 ? e.x : w.wormX[k], z = k < 0 ? e.z : w.wormZ[k]; if (hyp(p.x - x, p.z - z) < (k < 0 ? .40f : .30f) + P_R * .7f) { hurtPlayer(w, x, z, ev); break; } }
    if (--e.cdSide <= 0) { e.cdSide = HATCH_EVERY; int n = 0; for (const Enemy& o : w.e) n += o.on && o.kind == K_MITE && o.st != E_DEAD; const Haz* from = nullptr; float best = 99; for (const Haz& q : w.h) if (q.on && q.kind == H_EMBER && q.t < EMBER_LIFE - 30 && q.t > HATCH_T) { const float d = std::fabs(hyp(q.x - p.x, q.z - p.z) - 3.5f); if (d < best) { best = d; from = &q; } }
        if (from && n < MITES && p.st != P_DEAD) if (Enemy* m = w.spawn(K_MITE, from->x, from->z)) { m->fear = MITE_LIVES; emit(ev, EV_HATCH, m->x, m->z, K_MITE); } } }
void mite(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; Player& p = w.p; if (!clocks(e)) return; if (e.st == E_ENTER) { face(e, p.x, p.z); if (e.t > HATCH_T) set(e, E_MOVE); return; } if (--e.fear <= 0 || w.truce) { set(e, E_DEAD); return; } if (e.st == E_HURT) { if (e.t >= 0) set(e, E_MOVE); return; }
    turnTo(e, std::atan2(p.x - e.x, p.z - e.z), MITE_TURN / HZ); e.x += e.dx * T[K_MITE].speed / HZ; e.z += e.dz * T[K_MITE].speed / HZ; keepIn(w.b, e.x, e.z, .1f); if (hyp(p.x - e.x, p.z - e.z) < T[K_MITE].width + P_R && hurtPlayer(w, e.x, e.z, ev)) set(e, E_DEAD); }
// Is (x,z) in a jet that leaves (x0,z0) towards `yaw` and is L long?
bool inJet(float x0, float z0, float yaw, float L, float x, float z, float r) { const float s = std::sin(yaw), c = std::cos(yaw), dx = x - x0, dz = z - z0, al = dx * s + dz * c; return al > 0 && al < L && std::fabs(dx * c - dz * s) < r; }
void lamp(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; const Tune& t = T[K_LAMP]; Player& p = w.p; if (!clocks(e)) return; const float dx = p.x - e.x, dz = p.z - e.z, d = std::fmax(hyp(dx, dz), 1e-3f), side = i & 1 ? 1.f : -1.f;
    switch (e.st) {
    case E_IDLE: return;
    case E_ENTER: face(e, p.x, p.z); if (e.t > 30) set(e, E_MOVE); return;
    case E_HURT: if (e.t >= 26) { set(e, E_MOVE); e.cd = 20; } return;
    case E_STUN: if (e.t >= 130) set(e, E_MOVE); return;
    case E_WIND: if (e.t >= phaseLen(e)) { set(e, E_STRIKE); emit(ev, EV_STRIKE, e.x, e.z, K_LAMP); } return;
    case E_STRIKE: if (inJet(e.x, e.z, e.yaw, jetAt(e), p.x, p.z, JET_R + P_R * .5f)) hurtPlayer(w, e.x, e.z, ev); for (Enemy& o : w.e) if (o.on && o.kind == K_MATCH && !o.fear && o.st != E_DEAD && inJet(e.x, e.z, e.yaw, jetAt(e), o.x, o.z, JET_R)) hurtEnemy(w, o, 1, e.x, e.z, true, ev);
        if (e.t >= t.strike) { if (++e.combo < PUFFS && !w.truce && p.st != P_DEAD) begin(w, e, ev, p.x, p.z); else { e.combo = 0; set(e, E_RECOVER); } } return;      // it stops, and then it goes on
    case E_RECOVER: if (e.t >= t.recover) { set(e, E_MOVE); e.cd = t.cd; } return;
    default: break; }
    face(e, p.x, p.z); if (w.truce || p.st == P_DEAD) return; spread(w, i, 2.6f); const float ux = dx / d, uz = dz / d; if (d > LAMP_FAR + .3f) go(w, e, ux, uz, t.speed); else if (d < LAMP_FAR - .8f) go(w, e, -ux, -uz, t.speed * .7f); go(w, e, uz * side, -ux * side, t.speed * .6f); if (e.cd <= 0 && d < t.range && busy(w, K_LAMP) < FIRE_ATTACKERS) { e.combo = 0; begin(w, e, ev, p.x, p.z); } }

// ---- the strays (strays.cpp draws them; the veiled one fights like a guard, in brain(): only he is not seen)
void kite(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; const Tune& t = T[K_KITE]; Player& p = w.p; if (!clocks(e)) return; const float dx = p.x - e.x, dz = p.z - e.z, d = std::fmax(hyp(dx, dz), 1e-3f), side = i & 1 ? 1.f : -1.f; const bool idle = w.truce || p.st == P_DEAD;
    switch (e.st) {
    case E_IDLE: return;
    case E_ENTER: face(e, p.x, p.z); if (e.t > 44) set(e, E_MOVE); return;
    case E_HURT: if (e.t >= KITE_TEARS) { set(e, E_MOVE); e.cd = 30; } return;      // one cut, and it has torn itself free (a bomb holds it down)
    case E_STUN: if (e.t >= 130) set(e, E_MOVE); return;
    case E_WIND: if (e.t >= t.wind) { set(e, E_STRIKE); e.combo = 1; emit(ev, EV_STRIKE, e.x, e.z, K_KITE); } return;
    case E_STRIKE: { const float L = kiteDives(e) / t.strike; e.ox += e.dx * L; e.oz += e.dz * L; e.x = e.ox; e.z = e.oz; if (e.t * 3 >= t.strike) lungeHits(w, e, i, t.width, ev); if (e.t >= t.strike) { set(e, E_RECOVER); emit(ev, EV_SLAM, e.x + e.dx * .5f, e.z + e.dz * .5f, STRAY_LANDS); } return; }
    case E_RECOVER: if (e.t >= t.recover) { set(e, E_MOVE); e.cd = (int16_t)(t.cd * (drilled(e) ? .6f : 1)); } return;      // its beak is in the ground: now
    default: break; }
    face(e, p.x, p.z); if (idle) return; if (ev && e.t % 34 == 1) emit(ev, EV_STEP, e.x, e.z, STRAY_FLAPS);
    const float a = std::atan2(-dx, -dz) + side * KITE_TURNS * .5f, gx = p.x + std::sin(a) * KITE_ROUND - e.x, gz = p.z + std::cos(a) * KITE_ROUND - e.z, g = std::fmax(hyp(gx, gz), .01f), v = std::fmin(t.speed / HZ, g); e.x += gx / g * v; e.z += gz / g * v; spread(w, i, 1.8f);   // over the edge of the cloth as well: it flies
    if (e.cd <= 0 && e.t > 40 && d < t.range && busy(w, K_KITE) < STRAY_ATTACKERS) { float x = p.x + p.hx * KITE_LEAD, z = p.z + p.hz * KITE_LEAD; const float q = std::fmax(hyp(x - e.x, z - e.z), .1f), ux = (x - e.x) / q, uz = (z - e.z) / q; x += ux * KITE_PAST; z += uz * KITE_PAST; keepIn(w.b, x, z, E_R); begin(w, e, ev, x, z); e.ox = e.x; e.oz = e.z; } }
void needle(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; const Tune& t = T[K_NEEDLE]; Player& p = w.p; if (!clocks(e)) return;
    switch (e.st) {
    case E_IDLE: return;
    case E_ENTER: face(e, p.x, p.z); if (e.t > 26) set(e, E_MOVE); return;
    case E_HURT: if (e.t >= 22) { set(e, E_MOVE); e.cd = 0; } return;      // and it is gone again
    case E_STUN: if (e.t >= 130) set(e, E_MOVE); return;
    case E_WIND: if (e.t == NEEDLE_SINKS) emit(ev, EV_STEP, e.x, e.z, STRAY_SINKS); if (e.t == NEEDLE_THERE) { e.x = e.tx; e.z = e.tz; } if (e.t >= t.wind) { set(e, E_STRIKE); emit(ev, EV_STRIKE, e.x, e.z, K_NEEDLE); } return;      // what hurts is the circle (H_DISC)
    case E_STRIKE: if (e.t >= t.strike) set(e, E_RECOVER); return;
    case E_RECOVER: if (e.t >= t.recover) { set(e, E_MOVE); e.cd = (int16_t)(t.cd * (drilled(e) ? .5f : 1)); } return;      // it quivers
    default: break; }
    face(e, p.x, p.z); if (w.truce || p.st == P_DEAD) return; if (e.cd > 0 || busy(w, K_NEEDLE) >= STRAY_ATTACKERS) return;
    float x = p.x + p.hx * NEEDLE_LEAD, z = p.z + p.hz * NEEDLE_LEAD; keepIn(w.b, x, z, E_R); e.ox = e.x; e.oz = e.z; begin(w, e, ev, x, z); hazard(w, x, z, t.width, t.wind, H_DISC, i); }

// ---- the old guards that the King wakes under the flagstones
const float LOST_PACE = .62f, QUARREL_FAR = 1.35f, BONE_EDGE = .90f;
static bool rests(int nth) { return boneRole(nth) >= B_DICE; }
// Where the nth of them comes out of the ground: the fighters round the middle, the others along the edge, two by two if they are a pair, and turned to each other
static void boneBed(const World& w, int nth, float& x, float& z, float& yaw) {
    const Bounds& b = w.b; const float rx = b.round > 0 ? b.round : (b.x1 - b.x0) * .5f, rz = b.round > 0 ? b.round : (b.z1 - b.z0) * .5f, cx = b.round > 0 ? 0 : (b.x0 + b.x1) * .5f, cz = b.round > 0 ? 0 : (b.z0 + b.z1) * .5f;
    static const float EDGE[BONES_MOST] = {0, 0, 0, 2.30f, -1.30f, -1.30f, -2.25f, -2.25f, 1.55f, 0, 0, 0, .75f, .75f, 0, -.62f, 0, 3.05f}; const bool rest = rests(nth); const float a = rest ? EDGE[nth] : nth * 2.399f + .8f, k = rest ? BONE_EDGE : .62f; x = cx + std::sin(a) * rx * k; z = cz - std::cos(a) * rz * k; yaw = std::atan2(cx - x, cz - z);
    const BoneRole r = boneRole(nth); const float side = nth & 1 ? 1.f : -1.f, apart = r == B_DICE ? .62f : r == B_COURT || r == B_COY ? .55f : 0; const bool pair = apart > 0; if (pair) { x += side * apart; yaw = side > 0 ? -1.5708f : 1.5708f; yaw += side * .5f; } keepIn(b, x, z, E_R); }
void wake(World& w, std::vector<Ev>* ev) {
    if (w.last || (w.truce && w.mercy > 1)) return;   // they look on, or he is not beaten yet
    if (w.truce) { for (Enemy& e : w.e) if (e.on && e.kind == K_BONE && e.st != E_DEAD) { e.st = E_DEAD; e.t = 0; emit(ev, EV_KILL, e.x, e.z, K_BONE); } return; }   // the crown is down: they are dismissed, at last
    if (w.boneT > 0 && --w.boneT) return; bool up[BONES_MOST] = {false}; int n = 0; for (const Enemy& e : w.e) if (e.on && e.kind == K_BONE) { up[e.nth % BONES_MOST] = true; n++; }
    const int again = BONE_AGAIN / (1 + w.bones / 5); if (n >= w.bones) { w.boneT = (int16_t)again; return; } int k = w.bonesUp < w.bones ? w.bonesUp : 0; while (k < BONES_MOST - 1 && up[k]) k++;
    float x, z, yaw; boneBed(w, k, x, z, yaw); if (!rests(k)) for (int q = 0; q < 6 && hyp(x - w.p.x, z - w.p.z) < 2.4f; q++) { const float a = q * 1.05f; x = w.p.x + std::sin(a) * 3.6f; z = w.p.z + std::cos(a) * 3.6f; keepIn(w.b, x, z, E_R); }   // never under her feet
    if (Enemy* e = w.spawn(K_BONE, x, z)) { e->nth = (uint8_t)k; e->yaw = yaw; emit(ev, EV_RISE, x, z, k); } if (w.bonesUp < 250) w.bonesUp++; w.boneT = (int16_t)(w.bonesUp < w.bones ? BONE_NEXT : again); }
const float RING_AT = .97f, WATCH_PACE = 1.5f, WATCH_X = 0, WATCH_Z = 0;
void bone(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; const BoneRole role = boneRole(e.nth); const Tune& t = T[K_BONE];
    if (e.st == E_ENTER) { e.t++; if (e.t > BONE_RISES) { set(e, rests(e.nth) ? E_IDLE : E_MOVE); e.cd = 40; } return; }
    if (e.var && e.st != E_DEAD) { e.t++; const float dx = e.tx - e.x, dz = e.tz - e.z, d = hyp(dx, dz); if (d > .15f) { if (e.st != E_MOVE) set(e, E_MOVE); face(e, e.tx, e.tz); go(w, e, dx / d, dz / d, WATCH_PACE); } else { if (e.st != E_IDLE) set(e, E_IDLE); face(e, WATCH_X, WATCH_Z); } return; }   // he looks on
    if (role == B_FIGHT || e.st == E_DEAD || w.p.st == P_DEAD || w.truce) { if (role != B_FIGHT && e.st != E_DEAD) { e.t++; return; } brain(w, i, ev); return; }
    e.t++; if (e.cd > 0) e.cd--; if (e.flash > 0) e.flash--;
    if (e.st == E_HURT || e.st == E_STUN) { if (e.t >= 26) set(e, rests(e.nth) ? E_IDLE : E_MOVE); return; }
    if (rests(e.nth)) return;   // he has something better to do
    Enemy* o = nullptr; if (role == B_QUARREL) for (Enemy& q : w.e) if (&q != &e && q.on && q.kind == K_BONE && boneRole(q.nth) == B_QUARREL && q.st != E_DEAD && q.st != E_ENTER) o = &q;
    if (!o) {   // he has forgotten which way it was
        const int n = (int)(w.wtick / 190) + e.nth * 7; const float a = n * 2.399f, bx = w.b.round > 0 ? w.b.round : (w.b.x1 - w.b.x0) * .5f, bz = w.b.round > 0 ? w.b.round : (w.b.z1 - w.b.z0) * .5f, cx = w.b.round > 0 ? 0 : (w.b.x0 + w.b.x1) * .5f, cz = w.b.round > 0 ? 0 : (w.b.z0 + w.b.z1) * .5f;
        const float tx = cx + std::sin(a) * bx * .7f, tz = cz + std::cos(a) * bz * .7f, dx = tx - e.x, dz = tz - e.z, d = hyp(dx, dz); if (e.st != E_MOVE) set(e, E_MOVE); if (d > .4f) { face(e, tx, tz); go(w, e, dx / d, dz / d, t.speed * LOST_PACE); } return; }
    const float dx = o->x - e.x, dz = o->z - e.z, d = std::fmax(.01f, hyp(dx, dz)); face(e, o->x, o->z);
    if (e.st == E_MOVE) { if (d > QUARREL_FAR) go(w, e, dx / d, dz / d, t.speed); else if (d < QUARREL_FAR * .7f) go(w, e, -dx / d, -dz / d, t.speed * .5f); if (e.cd <= 0 && d <= QUARREL_FAR + .1f && o->st == E_MOVE) set(e, E_WIND); return; }
    if (e.st == E_WIND) { if (e.t >= QUARREL_WIND) { set(e, E_STRIKE); if (o->st != E_HURT && d < QUARREL_FAR + .5f) { emit(ev, EV_CLINK, o->x, o->z, 99); if (++e.combo % QUARREL_FALLS == 0) { o->st = E_DEAD; o->t = 0; emit(ev, EV_KILL, o->x, o->z, K_BONE); } else { set(*o, E_HURT); o->x += dx / d * .3f; o->z += dz / d * .3f; keepIn(w.b, o->x, o->z, E_R); } } } return; }
    if (e.st == E_STRIKE) { if (e.t >= t.strike) set(e, E_RECOVER); return; }
    if (e.st == E_RECOVER && e.t >= 30) { set(e, E_MOVE); e.cd = QUARREL_REST; } }

// Once he has fallen he looks where he runs (var): he chooses a line without a hole, the nearest to Clare. But then he has chosen: a hole that opens after that is one he has not seen.
const int WARY_WIND = 98, WARY_WIND2 = 88, WARY_STUN = 115, SPI_NEXT = 17, SPI_WAITS = 70, SPI_LOOKS = 6; const float SPI_SPREAD = .22f, SPI_SEES = 13.f;   // how long he crouches, then below half his life; stuck; between two runs; how long he circles in search of a straight way; how many lines he tries on each side
int spiroWind(const Enemy& e) { return e.atk ? SPI_NEXT : !e.var ? T[K_SPIROLO].wind : e.hp * 2 <= e.hpMax ? WARY_WIND2 : WARY_WIND; }
bool holeOn(const World& w, const Enemy& e, float a) { const float s = std::sin(a), c = std::cos(a); for (const Haz& h : w.h) if (h.on && h.kind == H_HOLE) { const float dx = h.x - e.x, dz = h.z - e.z, al = dx * s + dz * c; if (al > 0 && al < SPI_SEES && std::fabs(dx * c - dz * s) < h.r + .5f) return true; } return false; }
void chooses(World& w, Enemy& e, std::vector<Ev>* ev) { const Player& p = w.p; const float a0 = std::atan2(p.x - e.x, p.z - e.z), d = hyp(p.x - e.x, p.z - e.z); float a = a0; if (e.var && holeOn(w, e, a0)) for (int k = 1; k <= 2 * SPI_LOOKS; k++) { const float b = a0 + (k + 1) / 2 * SPI_SPREAD * (k & 1 ? 1.f : -1.f); if (!holeOn(w, e, b)) { a = b; break; } } begin(w, e, ev, e.x + std::sin(a) * d, e.z + std::cos(a) * d); }   // holes everywhere: he runs straight, and falls
void spirolo(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; Player& p = w.p; e.t++; if (e.flash > 0) e.flash--; if (e.cd > 0) e.cd--; const Tune& t = T[K_SPIROLO]; if (e.st == E_DEAD) return;
    if (e.st == E_STUN) { if (e.t >= (e.var ? WARY_STUN : 165)) { if (e.hp < e.hpMax) e.var = 1; set(e, E_MOVE); e.cd = 50; } return; }
    if (w.truce || p.st == P_DEAD) { face(e, p.x, p.z); return; }
    switch (e.st) {
    case E_IDLE: face(e, p.x, p.z); return;   // held by the script: she is being talked to
    case E_ENTER: face(e, p.x, p.z); if (e.t > 30) { set(e, E_MOVE); e.cd = 30; } return;
    case E_MOVE: { face(e, p.x, p.z); float d = hyp(e.x, e.z); if (d < 9.2f && d > .1f) go(w, e, e.x / d, e.z / d, t.speed); go(w, e, e.dz, -e.dx, 3.2f); if (e.cd <= 0) { if (e.var && e.x0 < SPI_WAITS && holeOn(w, e, std::atan2(p.x - e.x, p.z - e.z))) { e.x0++; return; } e.x0 = 0; e.combo = (int16_t)(e.hp * 2 <= e.hpMax ? 4 : 3); chooses(w, e, ev); } return; }
    case E_WIND:
        if (w.help && w.ice && e.t == 1) { float d = hyp(p.x - e.x, p.z - e.z) * .5f; bool open = d < HELP_NEAR; for (Haz& h : w.h) open |= h.on && h.kind == H_HOLE; float x = e.x + e.dx * d, z = e.z + e.dz * d; if (!open && hazard(w, x, z, 1.15f, 600, H_HOLE, 99)) emit(ev, EV_HOLE, x, z); }   // half way along his line
        if (e.t >= spiroWind(e)) { set(e, E_STRIKE); emit(ev, EV_STRIKE, e.x, e.z, e.kind); } return;
    case E_STRIKE: for (int k = 0; k < 4; k++) { go(w, e, e.dx, e.dz, 88.f / 4); for (Haz& h : w.h) if (h.on && h.kind == H_HOLE && h.t < 600 - 8 && hyp(e.x - h.x, e.z - h.z) < h.r + .25f) { e.x = h.x; e.z = h.z; set(e, E_STUN); h.t = 175; emit(ev, EV_TRIP, e.x, e.z); return; } lungeHits(w, e, i, t.width, ev); if (e.st != E_STRIKE) return; }
        if (e.t >= t.strike || hyp(e.x, e.z) > w.b.round - .7f) { e.combo--; if (e.combo > 0) { e.atk = 1; chooses(w, e, ev); } else { e.atk = 0; set(e, E_RECOVER); } } return;
    case E_RECOVER: face(e, p.x, p.z); if (e.t > 34) { set(e, E_MOVE); e.cd = t.cd; } return;
    default: if (e.t > 20) set(e, E_MOVE); return; } }

// One step of the charge. True: something stopped it.
bool boarStep(const World& w, Enemy& e) { float x = e.x + e.dx * BOAR_RUN / HZ, z = e.z + e.dz * BOAR_RUN / HZ; e.x = x; e.z = z; keepIn(w.b, e.x, e.z, BOAR_R); return hyp(e.x - x, e.z - z) > .02f; }
float boarRun(const World& w, Enemy e) { float L = 0; for (int k = e.st == E_STRIKE ? e.t : 0; k < T[K_BOAR].strike; k++) { L += BOAR_RUN / HZ; if (boarStep(w, e)) break; } return L; }   // how far the charge will go
void shed(World& w, Enemy& e) { int alive = 0; for (const Enemy& o : w.e) if (o.on && o.kind == K_SCRAP && o.st != E_DEAD) alive++; const int n = e.hp * 2 <= e.hpMax ? SHED + 1 : SHED;
    for (int k = 0; k < n && alive < SCRAPS; k++, alive++) { const float s = k & 1 ? 1.f : -1.f; float x = e.x - e.dx * (.5f + .6f * k) + e.dz * s * 1.6f, z = e.z - e.dz * (.5f + .6f * k) - e.dx * s * 1.6f; keepIn(w.b, x, z, .38f); if (Enemy* q = w.spawn(K_SCRAP, x, z)) q->cd = (int16_t)(70 + 34 * k); } }
void boar(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; const Tune& t = T[K_BOAR]; Player& p = w.p; e.t++; if (e.cd > 0) e.cd--; if (e.flash > 0) e.flash--; if (e.st == E_DEAD) { if (e.t > 80) e.on = 0; return; }
    if (e.st == E_STUN) { if (e.t >= BOAR_DAZED) { set(e, E_MOVE); e.cd = 26; } return; }
    float dx = p.x - e.x, dz = p.z - e.z, d = std::fmax(hyp(dx, dz), 1e-3f);
    if (w.truce || p.st == P_DEAD) { if (e.st != E_IDLE && e.st != E_ENTER) set(e, E_MOVE); face(e, p.x, p.z); return; }
    switch (e.st) {
    case E_IDLE: face(e, p.x, p.z); return;
    case E_ENTER: face(e, p.x, p.z); if (e.t > 40) { set(e, E_MOVE); e.cd = 36; } return;
    case E_MOVE: face(e, p.x, p.z); if (d > BOAR_NEAR - .5f) go(w, e, dx / d, dz / d, t.speed);
        if (e.cd <= 0) { e.var = 0; if (d < BOAR_NEAR && !e.evade) { e.atk = 1; e.evade = 1; begin(w, e, ev, p.x, p.z); hazard(w, e.x + e.dx * TUSK_FWD, e.z + e.dz * TUSK_FWD, TUSK_R, TUSK_WIND, H_DISC, i); } else { e.atk = 0; e.evade = 0; e.combo = (int16_t)(e.hp * 2 <= e.hpMax ? 2 : 1); begin(w, e, ev, p.x, p.z); } } return;   // below half its life it charges twice
    case E_WIND: if (e.t >= (e.atk ? TUSK_WIND : e.var ? BOAR_AGAIN : t.wind)) { set(e, E_STRIKE); emit(ev, EV_STRIKE, e.x, e.z, e.kind); } return;
    case E_STRIKE: { if (e.atk) { if (e.t >= TUSK_T) set(e, E_RECOVER); return; }
        const bool wall = boarStep(w, e); const float hx = e.x + e.dx * .5f, hz = e.z + e.dz * .5f; if (hyp(p.x - hx, p.z - hz) < t.width + P_R) hurtPlayer(w, e.x, e.z, ev, HEAVY);
        for (Enemy& o : w.e) if (o.on && o.kind == K_SCRAP && o.st != E_DEAD && o.st != E_ENTER && hyp(o.x - hx, o.z - hz) < t.width + E_R) hurtEnemy(w, o, 1, e.x, e.z, true, ev);   // it tramples its own
        if (wall || e.t >= t.strike) { if (--e.combo > 0) { e.var = 1; begin(w, e, ev, p.x, p.z); } else if (wall) { set(e, E_STUN); emit(ev, EV_TRIP, e.x, e.z, e.kind); shed(w, e); } else set(e, E_RECOVER); } return; }
    case E_RECOVER: if (e.t >= t.recover) { set(e, E_MOVE); e.cd = t.cd; } return;
    default: set(e, E_MOVE); return; } }

void maw(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; const Tune& t = T[K_MAW]; Player& p = w.p; e.t++; if (e.cd > 0) e.cd--; if (e.flash > 0) e.flash--; if (e.st == E_DEAD) { e.var = 0; if (e.t > 80) e.on = 0; return; }
    if (e.st == E_STUN) { if (e.t >= MAW_DAZED) { set(e, E_MOVE); e.cd = 30; } return; }
    float dx = p.x - e.x, dz = p.z - e.z, d = std::fmax(hyp(dx, dz), 1e-3f); const bool low = e.hp * 2 <= e.hpMax;
    if (w.truce || p.st == P_DEAD) { e.var = 0; if (e.st != E_IDLE && e.st != E_ENTER) set(e, E_MOVE); face(e, p.x, p.z); return; }
    auto bite = [&] { e.atk = 0; begin(w, e, ev, p.x, p.z); };
    switch (e.st) {
    case E_IDLE: face(e, p.x, p.z); return;
    case E_ENTER: face(e, p.x, p.z); if (e.t > 40) { set(e, E_MOVE); e.cd = 30; } return;
    case E_MOVE: face(e, p.x, p.z);
        if (e.var) { const float s = e.evade & 1 ? 1.f : -1.f, in = d > MAW_ROUND + .4f ? .8f : d < MAW_ROUND - .4f ? -.8f : 0; float gx = dx / d * in + dz / d * s, gz = dz / d * in - dx / d * s; const float g = hyp(gx, gz); go(w, e, gx / g, gz / g, MAW_PROWL); keepIn(w.b, e.x, e.z, MAW_R); if (e.cd <= 0) { e.evade++; bite(); } return; }
        if (d > MAW_NEAR) { go(w, e, dx / d, dz / d, t.speed); keepIn(w.b, e.x, e.z, MAW_R); }
        if (e.cd > 0) return; e.nth = (uint8_t)((e.nth + 1) % 3);
        if (e.nth == 0) { e.var = 1; e.combo = (int16_t)(MAW_BITES + (low ? 1 : 0)); e.cd = MAW_HIDES; return; }   // out go the lights
        if (e.nth == 2 && low) { e.atk = 1; begin(w, e, ev, p.x, p.z); hazard(w, e.x, e.z, FLOP_R, FLOP_WIND, H_DISC, i); hazard(w, e.x, e.z, RING_FAR, FLOP_WIND + RING_T, H_RING, i); return; }
        bite(); return;
    case E_WIND: if (e.t >= mawWind(e)) { set(e, E_STRIKE); emit(ev, EV_STRIKE, e.x, e.z, e.kind); } return;
    case E_STRIKE: { if (e.atk) { if (e.t >= 10) set(e, E_RECOVER); return; }
        e.x += e.dx * MAW_BITE / t.strike; e.z += e.dz * MAW_BITE / t.strike; keepIn(w.b, e.x, e.z, MAW_R); const float hx = e.x + e.dx * .5f, hz = e.z + e.dz * .5f; if (hyp(p.x - hx, p.z - hz) < t.width + P_R) hurtPlayer(w, e.x, e.z, ev, HEAVY);
        if (e.t < t.strike) return; if (e.var && --e.combo > 0) { set(e, E_MOVE); e.cd = 24; return; } e.evade = e.var; e.var = 0; set(e, E_RECOVER); return; }
    case E_RECOVER: if (e.t >= (e.evade ? MAW_TIRED : t.recover)) { e.evade = 0; set(e, E_MOVE); e.cd = t.cd; } return;
    default: set(e, E_MOVE); return; } }

void bearBlow(World& w, int i, std::vector<Ev>* ev) {   // whichever head is awake
    Enemy& e = w.e[i]; Player& p = w.p; const Tune& t = T[K_BEAR]; e.atk = e.var & 1; e.evade = 0; if (e.atk) { begin(w, e, ev, p.x, p.z); return; }
    begin(w, e, ev, p.x + p.hx * SLAM_LEAD, p.z + p.hz * SLAM_LEAD); const float d = std::fmin(SLAM_FAR, std::fmax(SLAM_NEAR, hyp(e.tx - e.x, e.tz - e.z))); e.tx = e.x + e.dx * d; e.tz = e.z + e.dz * d; hazard(w, e.tx, e.tz, SLAM_R, t.wind, H_DISC, i);
    if (e.hp * 2 <= e.hpMax) for (int k = 1; k <= CRACKS; k++) { const float r = d + SLAM_R * .55f + CRACK_GAP * k; hazard(w, e.x + e.dx * r, e.z + e.dz * r, CRACK_R, t.wind + CRACK_LATE * k, H_DISC, i); } }
void volley(World& w, const Enemy& e, int i, int n) { const int most = n & 1 ? DYE_SIDE : DYE_SIDE - 1; const float off = n & 1 ? 0 : .5f;   // the even ones leave the middle open
    for (int k = -most - (n & 1 ? 0 : 1); k <= most; k++) { const float a = e.yaw + (k + off) * DYE_FAN; shoot(w, e.x + std::sin(a) * BEAR_R, e.z + std::cos(a) * BEAR_R, std::sin(a), std::cos(a), DYE_SPEED, 2, i); } }
void bear(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; const Tune& t = T[K_BEAR]; Player& p = w.p; e.t++; if (e.cd > 0) e.cd--; if (e.flash > 0) e.flash--; if (e.st == E_DEAD) { if (e.t > 80) e.on = 0; return; }
    if (w.truce) { if (e.st != E_IDLE) set(e, E_IDLE); return; } if (e.st == E_STUN) { if (e.t >= BEAR_DAZED) { set(e, E_MOVE); e.cd = 26; } return; }
    float dx = p.x - e.x, dz = p.z - e.z, d = std::fmax(hyp(dx, dz), 1e-3f); const bool woken = e.hp * 2 <= e.hpMax;
    if (p.st == P_DEAD) { if (e.st != E_IDLE && e.st != E_ENTER) set(e, E_MOVE); face(e, p.x, p.z); return; }
    auto done = [&] { e.var ^= 1; if (--e.combo > 0) { bearBlow(w, i, ev); return; } set(e, E_RECOVER);
        if ((p.x - e.x) * e.dx + (p.z - e.z) * e.dz < 0 && d < HIPS + HIPS_R + P_R) hazard(w, e.x - e.dx * HIPS, e.z - e.dz * HIPS, HIPS_R, HIPS_T, H_DISC, i); };
    switch (e.st) {
    case E_IDLE: return;                  // asleep, both of them: she does not even look
    case E_ENTER: face(e, p.x, p.z); if (e.t > 40) { set(e, E_MOVE); e.cd = 36; } return;
    case E_MOVE: face(e, p.x, p.z); if (d > SLAM_FAR - .5f) { go(w, e, dx / d, dz / d, t.speed * (woken ? 1.35f : 1.f)); keepIn(w.b, e.x, e.z, BEAR_R); }
        if (e.cd <= 0 && ((e.var & 1) || d < SLAM_FAR + 1 || ++e.evade > BEAR_WAITS)) { if (woken && e.cdSide <= 0) { e.cdSide = FLOP_EVERY; e.combo = 1; e.atk = 2; e.evade = 0; begin(w, e, ev, p.x, p.z); hazard(w, e.x, e.z, FLOP_R, FLOP_WIND, H_DISC, i); hazard(w, e.x, e.z, RING_FAR, FLOP_WIND + RING_T, H_RING, i); return; }
            if (woken) e.cdSide--; e.combo = (int16_t)(woken ? 2 : 1); bearBlow(w, i, ev); } return;
    case E_WIND: if (e.atk == 1 && p.st != P_DASH && d > BEAR_R + P_R + .2f) { p.x -= dx / d * PULL / HZ; p.z -= dz / d * PULL / HZ; }
        if (e.t >= bearWind(e)) { set(e, E_STRIKE); emit(ev, e.atk == 1 ? EV_SHOOT : EV_STRIKE, e.x, e.z, e.kind); if (e.atk == 1) volley(w, e, i, 1); } return;
    case E_STRIKE: if (e.atk == 2) { if (e.t >= t.strike) set(e, E_RECOVER); return; } if (!e.atk) { if (e.t >= t.strike) done(); return; }
        if (e.t >= exhale(e)) { done(); return; } if (e.t % VOLLEY_GAP == 0) { emit(ev, EV_SHOOT, e.x, e.z, e.kind); volley(w, e, i, e.t / VOLLEY_GAP + 1); } return;
    case E_RECOVER: if (e.t >= t.recover) { set(e, E_MOVE); e.cd = (int16_t)(woken ? t.cd / 2 : t.cd); } return;
    default: set(e, E_MOVE); return; } }

void seamstress(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; e.t++; if (e.flash > 0) e.flash--; if (e.st == E_DEAD) { if (e.t > 80) e.on = 0; return; } if (e.st == E_IDLE || w.truce || w.p.st == P_DEAD) return;
    auto point = [&](int k, float& x, float& z) { float a = 3.14159f + k * SEAM_TURN; x = std::sin(a) * SEAM_R; z = std::cos(a) * SEAM_R; };
    auto next = [&] {      // the next letter of the pattern
        char c = PATTERN[e.var][e.atk]; e.atk++; float nx, nz; point(e.combo + 1, nx, nz); face(e, nx, nz); set(e, E_MOVE); emit(ev, EV_TICK, e.x, e.z, c);
        if (c == 'L') { begin(w, e, ev, nx, nz); }
        else if (c == 'N') { e.cd = NEEDLE_WAIT + 15; for (int k = 0; k < NEEDLES; k++) { float u = (k + .5f) / NEEDLES; hazard(w, e.x + (nx - e.x) * u, e.z + (nz - e.z) * u, .95f, NEEDLE_WAIT + k * NEEDLE_GAP, H_NEEDLE, i); hazard(w, e.dz * (u - .5f) * 13.f, -e.dx * (u - .5f) * 13.f, .95f, NEEDLE_WAIT + (NEEDLES - k) * NEEDLE_GAP, H_NEEDLE, i); } }
        else if (c == 'O') { set(e, E_STUN); face(e, 0, 0); emit(ev, EV_TRIP, e.x, e.z, K_SEAM); }
        else { e.cd = c == 'T' ? THREAD_WAIT + THREAD_TURN + 8 : 15; e.cdSide = !e.cdSide; if (Haz* h = hazard(w, std::atan2(e.x, e.z), e.cdSide ? 1.f : -1.f, 8, THREAD_WAIT + THREAD_TURN, H_THREAD, i)) (void)h; } };
    switch (e.st) {
    case E_ENTER: if (e.t > 30) { e.atk = 0; next(); } return;
    case E_MOVE: if (e.t >= e.cd) next(); return;
    case E_WIND: if (e.t >= SEAM_WIND[e.var]) { set(e, E_STRIKE); emit(ev, EV_STRIKE, e.x, e.z, e.kind); } return;
    case E_STRIKE: go(w, e, e.dx, e.dz, 2 * SEAM_R * std::sin(SEAM_TURN / 2) / T[K_SEAM].strike * HZ); lungeHits(w, e, i, T[K_SEAM].width, ev); if (e.t >= T[K_SEAM].strike) { e.combo++; point(e.combo, e.x, e.z); set(e, E_RECOVER); } return;
    case E_RECOVER: if (e.t >= SEAM_REST) next(); return;
    case E_STUN: if (e.t >= SEAM_OPEN[e.var]) { e.var = w.broken || e.hp * 3 <= e.hpMax ? 2 : e.hp * 3 <= e.hpMax * 2 ? 1 : 0; e.atk = 0; next(); } return;
    default: set(e, E_MOVE); e.cd = 0; return; } }

// They have a doll of Clare (the user's idea). What is done to it, she feels: she falls, and lies there for a second. It takes no life.
// In a fight, whoever strikes the one who holds it, before it is done, makes her drop it.
static void poppet(World& w, std::vector<Ev>* ev) {
    Player& p = w.p; if (w.truce || p.st == P_DEAD) { w.pin = 0; return; }
    if (!w.pin) { if (w.pinEvery && w.chase && --w.pinT <= 0) { w.pinBy ^= 1; w.pin = w.pinBy ? 2 : 1; w.pinT = PIN_WARN; emit(ev, EV_POPPET, p.x, p.z, w.pin + 4 * w.pinBy); } return; }
    if (!w.chase) { const Enemy* q = nullptr; for (const Enemy& x : w.e) if (x.on && x.kind == (w.pinBy ? K_DOLLB : K_DOLLR)) q = &x; if (!q || q->st != E_WIND) { w.pin = 0; emit(ev, EV_POPPET, q ? q->x : p.x, q ? q->z : p.z, 0); return; } }
    if (w.pinT > 0) w.pinT--; if (w.chase && w.pinT < 30 && w.chaseT < 3) w.chaseT = 3; if (w.pinT > 0 || p.st == P_DASH || p.st == P_HURT || p.held()) return;   // never in the middle of a leap
    p.st = P_HURT; p.t = 0; p.fell = 1; p.pinned = PIN_LIES; p.vx = p.vz = 0; p.sight = 0; p.buffer = 0; emit(ev, EV_PINNED, p.x, p.z, w.pin + 4 * w.pinBy); w.pin = 0; w.pinT = w.pinEvery; if (w.chase) w.chaseT = std::max<int16_t>(w.chaseT, 20); }
// THE THREAD between the twins. They take their places on both sides of a spot in front of Clare, pull it taut (whoever crosses it is cut), then walk up to her, slowly, turning it. It is where it is drawn: it cuts whoever it meets near the ground.
const float ROPE_FAR = 3.3f, ROPE_WALK = 1.35f, ROPE_RUN = 8.f; const int ROPE_EVERY = 4;   // how far in front of her they stop; how fast they walk, run to their places; one attack in so many
static void ropeOn(World& w, Enemy& a, Enemy& c, std::vector<Ev>* ev) {
    const Player& p = w.p; const float mx = w.b.round > 0 ? 0 : (w.b.x0 + w.b.x1) * .5f, mz = w.b.round > 0 ? 0 : (w.b.z0 + w.b.z1) * .5f, d = hyp(mx - p.x, mz - p.z); float ux = 0, uz = -1; if (d > .8f) { ux = (mx - p.x) / d; uz = (mz - p.z) / d; }   // on the side where there is room
    c.tx = p.x + ux * ROPE_FAR; c.tz = p.z + uz * ROPE_FAR; if ((a.x - p.x) * uz - (a.z - p.z) * ux < 0) { ux = -ux; uz = -uz; } a.tx = uz; a.tz = -ux; set(a, E_WIND); set(c, E_WIND); a.atk = c.atk = A_ROPE; emit(ev, EV_WIND, a.x, a.z, a.kind); }
static void rope(World& w, Enemy& a, Enemy& c, std::vector<Ev>* ev) {   // a.tx, a.tz: from the middle towards the red one; c.tx, c.tz: the middle
    Player& p = w.p; const float vx = a.tx, vz = a.tz; const bool turns = a.st == E_STRIKE; if (turns) { const float dx = p.x - c.tx, dz = p.z - c.tz, d = hyp(dx, dz); if (d > .1f) { const float k = std::fmin(ROPE_WALK / HZ, d) / d; c.tx += dx * k; c.tz += dz * k; } }
    for (int k = 0; k < 2; k++) { Enemy& e = k ? c : a; const float s = k ? -1.f : 1.f; float gx = c.tx + vx * s * ROPE_HALF, gz = c.tz + vz * s * ROPE_HALF; keepIn(w.b, gx, gz, E_R); const float dx = gx - e.x, dz = gz - e.z, d = hyp(dx, dz), v = std::fmin(ROPE_RUN / HZ, d * .2f); if (d > .01f) { e.x += dx / d * v; e.z += dz / d * v; } face(e, c.tx, c.tz); }
    if (!turns) { if (a.t == ROPE_READY) emit(ev, EV_ROPE, c.tx, c.tz, -1); if (a.t < ROPE_READY) return; } else if (a.t % ROPE_T == 0) emit(ev, EV_ROPE, c.tx, c.tz, a.t / ROPE_T);
    const float ex = c.x - a.x, ez = c.z - a.z, L = std::fmax(.1f, hyp(ex, ez)), nx = -vz, nz = vx, ph = turns ? ropeTurn(a.t) : 0, high = ROPE_RAD * (1 - std::cos(ph)); if (high < ROPE_LOW) { const float px = p.x - a.x, pz = p.z - a.z, al = (px * ex + pz * ez) / L, mid = std::fmin(1.f, 5.2f * al / L * (1 - al / L)), ac = px * nx + pz * nz - ROPE_RAD * std::sin(ph) * mid; if (al > .3f && al < L - .3f && std::fabs(ac) < ROPE_W + P_R * .8f) hurtPlayer(w, p.x - nx * (ac > 0 ? 1.f : -1.f), p.z - nz * (ac > 0 ? 1.f : -1.f), ev); }
    if (!turns && a.t >= ROPE_TAUT) { set(a, E_STRIKE); set(c, E_STRIKE); emit(ev, EV_STRIKE, a.x, a.z, a.kind); } else if (turns && a.t > ROPE_T * ROPE_TURNS + 8) { set(a, E_RECOVER); set(c, E_RECOVER); a.atk = c.atk = 0; } }
// The twins think together: one plan, two bodies, mirrored about Clare.
static int twinThird(const World& w) { return w.bossHp * 3 <= w.bossMax ? 2 : w.bossHp * 3 <= w.bossMax * 2 ? 1 : 0; }
static bool again(World& w, Enemy& a, Enemy& c, std::vector<Ev>* ev) {   // the same breath, the other figure: no opening between the two
    const int third = twinThird(w); if (a.var >= third) return false; a.var++; const uint8_t next = a.atk == 0 ? 1 : 0; begin(w, a, ev, w.p.x, w.p.z); begin(w, c, nullptr, w.p.x, w.p.z); a.atk = c.atk = next; a.t = c.t = (int16_t)TWIN_HASTE[third]; if (next == 1) c.cd = 20; return true; }
void twins(World& w, int r, int b, std::vector<Ev>* ev) {
    Enemy *E[2] = {&w.e[r], &w.e[b]}; Player& p = w.p; const Tune& t = T[K_DOLLR]; for (Enemy* e : E) { e->t++; if (e->flash > 0) e->flash--; if (e->cd > 0) e->cd--; } Enemy& a = *E[0]; Enemy& c = *E[1]; if (a.st == E_DEAD) return;
    if (a.st == E_STUN || c.st == E_STUN) { if (a.t >= CLASH_STUN) { set(a, E_MOVE); set(c, E_MOVE); a.cd = 50; } return; }
    if (a.st == E_HURT || c.st == E_HURT) { for (Enemy* e : E) { if (e->st != E_HURT) { set(*e, E_HURT); } } if (a.t > 22) { set(a, E_MOVE); set(c, E_MOVE); a.cd = 30; } return; }
    if (w.truce || p.st == P_DEAD) { face(a, p.x, p.z); face(c, p.x, p.z); return; }
    if (a.pricks() || c.pricks()) { face(a, p.x, p.z); face(c, p.x, p.z); if (!w.pin) { set(a, E_MOVE); set(c, E_MOVE); a.atk = c.atk = 0; a.cd = (int16_t)std::max(4, FALL_T + PIN_LIES + 16 - t.wind); a.tx = std::atan2(a.x - p.x, a.z - p.z); } return; }
    if (a.ropes() && c.ropes()) { rope(w, a, c, ev); return; }
    switch (a.st) {
    case E_IDLE: face(a, p.x, p.z); face(c, p.x, p.z); return;
    case E_ENTER: face(a, p.x, p.z); face(c, p.x, p.z); if (a.t > 30) { set(a, E_MOVE); set(c, E_MOVE); a.cd = 40; } return;
    case E_MOVE: { float ang = a.tx + w.wtick * .0f; a.tx += (a.combo & 1 ? -1 : 1) * 1.25f / HZ; ang = a.tx; float R = 4.4f; for (int k = 0; k < 2; k++) { float g = ang + k * 3.14159f; float gx = p.x + std::sin(g) * R, gz = p.z + std::cos(g) * R; keepIn(w.b, gx, gz, E_R); Enemy& e = *E[k]; float dx = gx - e.x, dz = gz - e.z, d = hyp(dx, dz); if (d > .08f) go(w, e, dx / d, dz / d, std::fmin(t.speed * 1.5f, d * HZ * .2f)); face(e, p.x, p.z); }
        if (twinThird(w) && a.cd == TWIN_HAND) { hazard(w, p.x, p.z, 1.45f, 72, H_HAND, 99); if (twinThird(w) > 1) hazard(w, p.x + p.hx * 62, p.z + p.hz * 62, 1.45f, 92, H_HAND, 99); }
        if (a.cd <= 0) { a.combo++; a.var = 0; if (a.combo % PIN_TURN == 2) { w.pinBy ^= 1; w.pin = w.pinBy ? 2 : 1; w.pinT = PIN_WARN; Enemy& q = *E[w.pinBy]; a.atk = c.atk = 0; q.atk = 4; set(q, E_WIND); face(q, p.x, p.z); emit(ev, EV_POPPET, q.x, q.z, w.pin + 4 * w.pinBy); return; } if (a.combo % ROPE_EVERY == 0) { ropeOn(w, a, c, ev); return; } a.atk = c.atk = (uint8_t)(a.combo % 3 == 0 ? 2 : (a.combo % 3 == 2 ? 1 : 0)); begin(w, a, ev, p.x, p.z); begin(w, c, nullptr, p.x, p.z); a.t = c.t = (int16_t)TWIN_HASTE[twinThird(w)]; if (a.atk == 1) c.cd = 20; } return; }
    case E_WIND: { if (a.atk == 1 && c.st == E_WIND && c.cd == 1) { face(c, p.x, p.z); } if (a.t >= t.wind) { if (a.atk == 2) { for (Enemy* e : E) for (int k = -2; k <= 2; k++) { float an = e->yaw + k * .30f; shoot(w, e->x + std::sin(an) * .5f, e->z + std::cos(an) * .5f, std::sin(an), std::cos(an), 7.0f, 1, r); } emit(ev, EV_SHOOT, a.x, a.z, a.kind); set(a, E_RECOVER); set(c, E_RECOVER); return; } set(a, E_STRIKE); emit(ev, EV_STRIKE, a.x, a.z, a.kind); if (a.atk == 0) set(c, E_STRIKE); else { c.t = (int16_t)(t.wind - 22); } } return; }
    case E_STRIKE: { for (int k = 0; k < 2; k++) { Enemy& e = *E[k]; if (e.st != E_STRIKE) continue; go(w, e, e.dx, e.dz, 7.4f / t.strike * HZ * .8f); lungeHits(w, e, k ? b : r, t.width, ev); } if (a.atk == 0 && hyp(a.x - c.x, a.z - c.z) < 1.0f) { set(a, E_STUN); set(c, E_STUN); emit(ev, EV_CLASH, (a.x + c.x) * .5f, (a.z + c.z) * .5f); return; } if (a.t >= t.strike) { if (a.atk == 0 && again(w, a, c, ev)) return; set(a, E_RECOVER); if (a.atk == 0) set(c, E_RECOVER); } return; }
    case E_RECOVER: { if (a.atk == 1) { if (c.st == E_WIND) { if (c.t >= t.wind) { set(c, E_STRIKE); emit(ev, EV_STRIKE, c.x, c.z, c.kind); } a.t = 0; return; } if (c.st == E_STRIKE) { go(w, c, c.dx, c.dz, 7.4f / t.strike * HZ * .8f); lungeHits(w, c, b, t.width, ev); if (c.t >= t.strike) { if (again(w, a, c, ev)) return; set(c, E_RECOVER); } a.t = 0; return; } } if (a.t > t.recover) { set(a, E_MOVE); set(c, E_MOVE); a.cd = (int16_t)TWIN_REST[twinThird(w)]; a.tx = std::atan2(a.x - p.x, a.z - p.z); } return; }
    default: return; } }
// Two who never let the blade come near. A plain cut finds them only while they catch their breath:
// at any other time Desiris wears ice, and the Doctor is already behind another machine.
bool stay(World& w, Enemy& e, float near, float far, float speed) {   // glide about Clare, between `near` and `far`; false: she is too far to act
    Player& p = w.p; float dx = p.x - e.x, dz = p.z - e.z, d = std::fmax(1e-3f, hyp(dx, dz)), s = e.cdSide ? 1.f : -1.f; dx /= d; dz /= d; float out = hyp(e.x, e.z), wall = w.b.round > 0 ? w.b.round - 1.6f : 99.f;
    if (e.evade > 0) { float ax = -dx, az = -dz; if (out > wall) { ax = dz * s - e.x / out * .8f; az = -dx * s - e.z / out * .8f; } float a = std::fmax(.1f, hyp(ax, az)); go(w, e, ax / a, az / a, FLEE); return false; }
    if (d < near) { if (out > wall) go(w, e, dz * s, -dx * s, speed); else go(w, e, -dx, -dz, speed); } else if (d > far) go(w, e, dx, dz, speed); else go(w, e, dz * s, -dx * s, speed * .5f);
    return d < far + 2; }

const int WITCH_TIRED = 3;
int chained(const Enemy& e) { return e.hp * 4 <= e.hpMax ? 2 : e.hp * 10 <= e.hpMax * 7 ? 1 : 0; }   // spells that follow one another before she takes breath: after her first great flake, and at the end
int fanOf(const Enemy& e) { return e.hp * 2 <= e.hpMax ? 4 : 3; }   // shards on each side of the middle one
void desiris(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; const Tune& t = T[K_DESIRIS]; Player& p = w.p; e.t++; if (e.cd > 0) e.cd--; if (e.flash > 0) e.flash--; if (e.evade > 0) e.evade--; bool half = e.hp * 2 <= e.hpMax;
    switch (e.st) {
    case E_IDLE: face(e, p.x, p.z); return;
    case E_ENTER: face(e, p.x, p.z); if (e.t > 30) { set(e, E_MOVE); e.cd = 20; } return;
    case E_HURT: if (e.t >= 20) { set(e, E_MOVE); e.evade = FLEE_T; e.cd = FLEE_T + 6; e.cdSide = !e.cdSide; } return;
    case E_STUN: if (!w.truce && e.t >= 60) set(e, E_MOVE); return;
    case E_DEAD: if (e.t > 80) e.on = 0; return;
    case E_MOVE: { face(e, p.x, p.z); if (w.truce || p.st == P_DEAD) return; if (!stay(w, e, 4.4f, t.range, t.speed) || e.cd > 0) return;
        int k = e.combo++ % 3; e.atk = (uint8_t)k; float lead = e.atk == 1 ? .5f * HZ : 0; begin(w, e, ev, p.x + p.hx * lead, p.z + p.hz * lead);
        if (e.atk == 1) for (int r = half ? -2 : -1; r <= (half ? 2 : 1); r++) for (int q = 0; q < SPIKES; q++) { float a = e.yaw + r * .48f, u = 1.5f + q * 1.3f, x = e.x + std::sin(a) * u, z = e.z + std::cos(a) * u; if (w.b.round > 0 && hyp(x, z) > w.b.round) break; hazard(w, x, z, .85f, 46 + q * 5, H_SPIKE, i); }       // the lake comes up, in a line that ends where she is going
        if (e.atk == 2) { float g = std::atan2(e.x - p.x, e.z - p.z); for (int q = 1; q < RING; q++) { float a = g + q * 6.28318f / RING; hazard(w, p.x + std::sin(a) * 2.1f, p.z + std::cos(a) * 2.1f, .8f, 52, H_SPIKE, i); } hazard(w, p.x, p.z, 1.25f, 78, H_SPIKE, i); }   // a cage: the only way out leads to her
        return; }
    case E_WIND: if (e.t >= t.wind) { set(e, E_STRIKE); emit(ev, e.atk ? EV_STRIKE : EV_SHOOT, e.x, e.z, e.kind); if (!e.atk) { int n = fanOf(e); for (int k = -n; k <= n; k++) { float a = e.yaw + k * FAN; shoot(w, e.x + std::sin(a) * .6f, e.z + std::cos(a) * .6f, std::sin(a), std::cos(a), 8.4f, 1, i); } } } return;
    case E_STRIKE: if (e.t >= t.strike) { if (e.x0 < chained(e) && !w.help) { e.x0++; set(e, E_MOVE); e.cd = 0; } else { e.x0 = 0; set(e, E_RECOVER); } } return;   // her spells come two by two, then three by three
    default: if (e.t >= t.recover * (w.help ? WITCH_TIRED : 1)) { set(e, E_MOVE); e.cd = (int16_t)(half ? t.cd / 2 : t.cd); } return; } }   // help: whoever insists wears her out

// The Doctor sits in a machine that walks (the user's idea). High on its legs he strolls round the room and nothing reaches him; but it has to sit down before he can cast, and then he is within reach.
// One plain cut goes in, and the machine gets up and strides straight away from whoever struck, MAD_LEAP metres, without looking where: it is for Clare to choose the side. If the frost of Desiris is there, its feet are caught and it falls.
const float WALK_R = 4.5f, WALK_AHEAD = .55f, WALK_SPEED = 3.1f, SITS_FAR = 2.3f, FEET_R = .4f; const int HIS_SHORT = 22, HIS_WALK = 46, HELD_T = 150, PATIENT = 130;   // the round he goes; not on top of Clare; how wide its feet are; after a spell at Desiris: his breath, then his walk (`fear`: that is what the last spell was); how long she can hold it down
bool madLands(const World& w, const Enemy& e, float& x, float& z) { const float dx = e.x - w.p.x, dz = e.z - w.p.z, d = std::fmax(.01f, hyp(dx, dz)); x = e.x + dx / d * MAD_LEAP; z = e.z + dz / d * MAD_LEAP; keepIn(w.b, x, z, E_R); return hyp(x - e.x, z - e.z) > MAD_LEAP * .5f; }
void strides(World& w, Enemy& e) { w.bitten = 0; float x, z; if (!madLands(w, e, x, z)) { const float x0 = e.x, z0 = e.z; leap(w, e, 6.f); /* his back is to the wall: anywhere else, over her head if need be */ x = e.x; z = e.z; e.x = x0; e.z = z0; } keepIn(w.b, x, z, E_R); e.tx = x; e.tz = z; set(e, E_MOVE); e.x0 = STRIDE_T; e.cd = STRIDE_T + HIS_WALK / 2; }
bool coldNear(const World& w, const Enemy& m, float r = MAD_LEAP) { for (const Haz& h : w.h) if (h.on && h.kind == H_FROST && hyp(h.x - m.x, h.z - m.z) < r + FROST_R) return true; return false; }
void walks(World& w, Enemy& e) { const float R = w.b.round > 0 ? std::fmin(WALK_R, w.b.round - 3) : WALK_R, a = std::atan2(e.x, e.z) + (e.var & 1 ? WALK_AHEAD : -WALK_AHEAD), dx = std::sin(a) * R - e.x, dz = std::cos(a) * R - e.z, d = std::fmax(.01f, hyp(dx, dz)); go(w, e, dx / d, dz / d, WALK_SPEED); }
void doctor(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; const Tune& t = T[K_MAD]; Player& p = w.p; e.t++; if (e.cd > 0) e.cd--; if (e.flash > 0) e.flash--; bool half = e.hp * 2 <= e.hpMax; const Enemy* she = nullptr; for (const Enemy& q : w.e) if (q.on && q.friendly() && q.st != E_HURT && q.st != E_IDLE) she = &q;
    if ((e.st == E_MOVE || (e.st == E_ENTER && e.t > 14)) && !w.truce && p.st != P_DEAD) { if (e.evade == 0) emit(ev, EV_EVADE, e.x, e.z, K_MAD); if (e.evade < STAND_T) e.evade++; } else if (e.evade > 0) { e.evade = (int16_t)std::max(0, e.evade - (e.st == E_STUN || e.st == E_DEAD ? 3 : 1)); if (e.evade == 0) emit(ev, EV_EVADE, e.x, e.z, -K_MAD); }
    switch (e.st) {
    case E_IDLE: face(e, p.x, p.z); return;
    case E_ENTER: face(e, p.x, p.z); if (e.t > 34) { set(e, E_MOVE); e.cd = HIS_WALK; } return;
    case E_HURT: if (e.t >= 16) strides(w, e); return;
    case E_STUN: if (e.t == FROZEN - SHOCK_WARN) { hazard(w, e.x, e.z, SHOCK_R, SHOCK_WARN, H_DISC, i); hazard(w, e.x, e.z, RING_FAR, SHOCK_WARN + SHOCK_LATE + RING_T, H_RING, i); } if (e.t >= FROZEN) strides(w, e); return;   // his machine breaks the ice: a wave goes out, and one leaps over it
    case E_DEAD: if (e.t > 80) e.on = 0; return;
    case E_MOVE: { face(e, she ? she->x : p.x, she ? she->z : p.z); if (w.truce || p.st == P_DEAD) return; if (e.x0 > 0) { const float q = 1.f / e.x0--; e.x += (e.tx - e.x) * q; e.z += (e.tz - e.z) * q; return; } walks(w, e); if (e.cd > 0 || coldNear(w, e, WALKER_R + FEET_R) || (e.t < PATIENT && hyp(e.x - p.x, e.z - p.z) < SITS_FAR)) return;   /* it is her he looks at. He does not sit on the frost: he sees it; nor on Clare, unless she stays there: then she is pushed aside */
        if (Enemy* her = herTurn(w, e)) { begin(w, e, ev, her->x, her->z); e.atk = 0; e.fear = 1; w.herT = HORIZON; for (int q = 0; q < 3; q++) { const float a = q * 2.0944f + w.wtick % 60 * .1f, r = q ? 1.5f : 0; float x = her->x + std::sin(a) * r, z = her->z + std::cos(a) * r; keepIn(w.b, x, z, E_R); hazard(w, x, z, 1.15f, HORIZON + q * 5, H_FLASK, i); } return; }
        int k = e.var++ % 3; begin(w, e, ev, p.x, p.z); e.atk = (uint8_t)(k == 2); e.fear = 0;
        if (e.atk) hazard(w, e.yaw + 1.5708f, e.var & 1 ? 1.f : -1.f, w.b.round, THREAD_WAIT + THREAD_TURN, H_THREAD, i);                      // his machine makes half a turn
        if (!e.atk || half) for (int q = 0; q < (half ? 5 : 3); q++) { float a = w.rnd() * 6.283f, r = q ? 1.6f + 1.6f * w.rnd() : 0, x = p.x + p.hx * 24 + std::sin(a) * r, z = p.z + p.hz * 24 + std::cos(a) * r; keepIn(w.b, x, z, E_R); hazard(w, x, z, 1.15f, HORIZON + q * 7, H_FLASK, i); }
        return; }
    case E_WIND: if (e.t >= t.wind) { set(e, E_STRIKE); emit(ev, EV_SHOOT, e.x, e.z, e.kind); } return;
    case E_STRIKE: if (e.t >= t.strike) set(e, E_RECOVER); return;
    default: if (w.help && e.t == 2 && !e.fear) { set(e, E_STUN); emit(ev, EV_TRIP, e.x, e.z, K_MAD); return; } if (e.t >= (e.fear ? HIS_SHORT : t.recover) && !(she && coldNear(w, e) && e.t < HELD_T)) { set(e, E_MOVE); e.cd = (int16_t)(e.fear || half ? HIS_WALK : HIS_WALK + 14); }   /* while her frost waits behind it, she holds the machine down */ return; } }   // between two spells at her he hardly takes breath: Clare gets as many as ever

// Darius, the sorcerer who is none. He strides about, stops, stares, and shuts his eyes and lifts a finger whenever fire falls: it is him one looks at, and it is not him.
// He never vanishes: he is only quick on his feet. Whoever strikes at him sees him draw back, facing her, and then the ground throws her on her back.
const float MAN_SPEED = 4.1f, MAN_NEAR = 3.3f, MAN_BAND = 2.4f, MAN_TURN = .9f, MAN_THERE = .15f, MAN_BACK = 8.0f, MAN_GIVES = 3.4f; const int MAN_GO = 58, MAN_STAND = 22, MAN_QUICK = 26, MAN_PATIENCE = 34, PUSH_WAIT = 42, PUSH_CD = 150;   // how fast; how near he passes; how far round her; one stride at most; there; how fast and how far he draws back; how long he stops, draws back, bears somebody inside his circle; from the finger to the blow, and between two of them
void pushes(World& w, Enemy& e) { e.combo = PUSH_SHOWN; e.wary = PUSH_CD; e.part = 0; hazard(w, e.x, e.z, PUSH_R, PUSH_WAIT, H_PUSH, (int)(&e - w.e)); }
void recoil(World& w, Enemy& e, std::vector<Ev>* ev) {
    if (e.evade > 0 || e.combo > 0 || w.truce) return; const Player& p = w.p; float best = -1; e.tx = e.x; e.tz = e.z; const float from = std::atan2(e.x - p.x, e.z - p.z);
    for (int k = 0; k < 7; k++) { const float a = from + (k + 1) / 2 * (k & 1 ? .42f : -.42f); float x = e.x + std::sin(a) * MAN_GIVES, z = e.z + std::cos(a) * MAN_GIVES; keepIn(w.b, x, z, E_R); const float d = hyp(x - p.x, z - p.z); if (d > best + .2f) { best = d; e.tx = x; e.tz = z; } }   // straight back, or round if the edge of the orchard is behind him
    e.evade = MAN_QUICK; emit(ev, EV_EVADE, e.x, e.z, K_MAN); }
void passerby(World& w, Enemy& e) {
    e.t++; e.atk = e.atk > 1 ? 0 : e.atk; const Player& p = w.p; if (e.st == E_IDLE || w.truce || p.st == P_DEAD) { e.atk = 0; e.combo = e.evade = 0; face(e, p.x, p.z); return; } e.st = E_MOVE;
    if (e.combo > 0) { e.combo--; e.atk = 2; e.cd = MAN_STAND; return; }
    if (atPeace(w) && !e.evade && !e.wary && hyp(p.x - e.x, p.z - e.z) > PUSH_R + P_R) { face(e, p.x, p.z); pushes(w, e); e.wary = CALM_PUSH; return; }   // he strikes again and again, and the ground opens at her feet
    if (e.evade > 0) { e.evade--; e.atk = 3; const float dx = e.tx - e.x, dz = e.tz - e.z, d = hyp(dx, dz); if (d > MAN_THERE) go(w, e, dx / d, dz / d, MAN_BACK); else e.evade = 0; face(e, p.x, p.z); if (!e.evade && !e.wary) pushes(w, e); return; }
    for (const Enemy& o : w.e) if (o.on && o.kind == K_MOCHI && !o.var && (o.st == E_WIND || o.st == E_STRIKE)) { e.atk = 2; e.cd = MAN_STAND; face(e, p.x, p.z); return; }   // the cat casts: Darius believes that it is him
    if (hyp(p.x - e.x, p.z - e.z) < CIRCLE_R && !atPeace(w)) { if (++e.part > MAN_PATIENCE && !e.wary) { face(e, p.x, p.z); pushes(w, e); return; } } else if (e.part > 0) e.part--;
    if (e.cd-- <= 0) { e.atk ^= 1; e.cd = e.atk ? MAN_GO : MAN_STAND; if (e.atk) { if (w.rnd() < .4f) e.cdSide = !e.cdSide; const float a = std::atan2(e.x - p.x, e.z - p.z) + (e.cdSide ? 1 : -1) * MAN_TURN * (1 + w.rnd()), r = (atPeace(w) ? PUSH_R + P_R + .15f : MAN_NEAR) + MAN_BAND * w.rnd() * (atPeace(w) ? .3f : 1); e.dx = p.x + std::sin(a) * r; e.dz = p.z + std::cos(a) * r; keepIn(w.b, e.dx, e.dz, E_R); } }
    if (!e.atk) { face(e, p.x, p.z); return; }
    const float dx = e.dx - e.x, dz = e.dz - e.z, d = hyp(dx, dz); if (d < MAN_THERE) { e.cd = 0; return; } const float tx = e.dx, tz = e.dz; face(e, tx, tz); go(w, e, dx / d, dz / d, MAN_SPEED); e.dx = tx; e.dz = tz; }

// As long as nobody has struck at him the cat is only somebody who watches: he sits for a long time, takes a few steps, and when the two of them come and fight beside him he gets up and goes a little farther.
const float WATCH_CLEAR = 3.4f, WATCH_NEAR = 2.2f, WATCH_FIGHT = 4.6f, WATCH_STEP = 1.1f, WATCH_ASIDE = 2.5f; const int WATCH_REST = 300, WATCH_TRIES = 10;   // how far from the fight he likes to sit; too near; how near each other they are when they fight; the shortest walk worth getting up for; his pace when he makes room; how long he sits; places he thinks of
float offFight(const World& w, const Enemy& man, float x, float z) { const float ax = man.x, az = man.z, bx = w.p.x - ax, bz = w.p.z - az, q = bx * bx + bz * bz, k = q > 1e-4f ? std::min(1.f, std::max(0.f, ((x - ax) * bx + (z - az) * bz) / q)) : 0; return hyp(x - ax - bx * k, z - az - bz * k); }   // from the line between Darius and Clare
bool watches(const Enemy& e) { return e.kind == K_MOCHI && e.fear <= 0 && e.hp == e.hpMax; }
void seat(World& w, Enemy& e, const Enemy& man) {   // the nearest place, out of the way, and where she can still see him
    float best = 1e9f; for (int k = 0; k < WATCH_TRIES; k++) { const float a = w.rnd() * 6.283f, u = CAT_FAR * std::sqrt(w.rnd()); float x = w.p.x + std::sin(a) * u, z = w.p.z + std::cos(a) * u; keepIn(w.b, x, z, E_R);
        const float walk = hyp(x - e.x, z - e.z), off = offFight(w, man, x, z), cost = walk + (off < WATCH_CLEAR ? 20 + 5 * (WATCH_CLEAR - off) : 0) + (walk < WATCH_STEP ? 10 : 0); if (cost < best) { best = cost; e.tx = x; e.tz = z; } } }

void mochi(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; const Tune& t = T[K_MOCHI]; Player& p = w.p; e.t++; if (e.cd > 0) e.cd--; if (e.flash > 0) e.flash--; if (e.fear > 0) e.fear--; if (e.evade > 0) e.evade--; const bool half = e.hp * 2 <= e.hpMax; const Enemy* man = nullptr; for (const Enemy& o : w.e) if (o.on && o.kind == K_MAN) man = &o;
    if (e.var && man) { e.x = man->x; e.z = man->z; }
    switch (e.st) {
    case E_IDLE: face(e, p.x, p.z); return;
    case E_ENTER: e.var = man != nullptr; face(e, p.x, p.z); if (e.t > 30) { if (e.var) { e.var = 0; e.evade = CAT_DOWN; e.x += e.x > 0 ? -.6f : .6f; keepIn(w.b, e.x, e.z, E_R); } set(e, E_MOVE); e.cd = CAT_CALM; e.cdSide = CAT_REST; e.x0 = 0; } return;   // down from the arms that carried him
    case E_HURT: if (e.t >= 20) { set(e, E_MOVE); e.x0 = e.cdSide = 0; } return;
    case E_STUN: if (!w.truce && e.t >= 60) { set(e, E_MOVE); e.x0 = e.cdSide = 0; } return;
    case E_DEAD: if (e.t > 80) e.on = 0; return;
    case E_MOVE: {
        const bool afraid = e.fear > 0 && man; const float home = man ? hyp(e.x - man->x, e.z - man->z) : 0;
        if (e.cd <= 0 && !w.truce && p.st != P_DEAD && !(afraid && home > CIRCLE_R * CAT_ROUND)) { face(e, p.x, p.z); e.atk = (uint8_t)(e.combo++ % 3); begin(w, e, ev, p.x, p.z);
            const float lx = p.x + p.hx * 24, lz = p.z + p.hz * 24, x = e.x, z = e.z;
            if (e.atk == 0 || (half && e.atk == 1)) for (int q = 0; q < (e.atk ? 2 : half ? FIRES + 2 : FIRES); q++) { const float a = w.rnd() * 6.283f, r = q ? 1.5f + 1.5f * w.rnd() : 0; float fx = lx + std::sin(a) * r, fz = lz + std::cos(a) * r; keepIn(w.b, fx, fz, E_R); hazard(w, fx, fz, FIRE_R, HORIZON + q * 7, H_FIRE, i); }
            if (e.atk == 1) w.knotX = w.knotZ = 0; if (e.atk == 1 && !threadStops(w, i, e.combo & 1 ? 1.f : -1.f)) hazard(w, std::atan2(p.x, p.z) + 1.5708f, e.combo & 1 ? 1.f : -1.f, w.b.round > 0 ? w.b.round : 12.f, THREAD_WAIT + THREAD_TURN, H_THREAD, i);          // a ball of red wool, unrolled across the whole orchard
            if (e.atk == 2) for (int r = 0; r < (half ? 2 : 1); r++) { const float a = std::atan2(p.x - x, p.z - z) + r * 1.5708f, sx = lx - std::sin(a) * PAW_STEP * 4, sz = lz - std::cos(a) * PAW_STEP * 4; for (int q = 0; q < PAWS; q++) { const float o = q & 1 ? .38f : -.38f, u = q * PAW_STEP, px = sx + std::sin(a) * u + std::cos(a) * o, pz = sz + std::cos(a) * u - std::sin(a) * o; if (w.b.round > 0 && hyp(px, pz) > w.b.round) continue; hazard(w, px, pz, PAW_R, PAW_WAIT + q * PAW_GAP + r * 12, H_PAW, i); } }   // somebody very big walks by
            return; }
        if (w.truce) return;
        const bool calm = man && watches(e), close = calm && hyp(p.x - man->x, p.z - man->z) < WATCH_FIGHT && offFight(w, *man, e.x, e.z) < WATCH_NEAR;
        if (close && (e.x0 <= 0 || offFight(w, *man, e.tx, e.tz) < WATCH_NEAR)) { e.cdSide = 0; seat(w, e, *man); e.x0 = CAT_WAY; }
        if (calm && e.cdSide > 0) face(e, (p.x + man->x) / 2, (p.z + man->z) / 2);                        // he watches them
        if (e.cdSide > 0 && !(afraid && home > CIRCLE_R)) { e.cdSide--; return; }                          // he sits, and looks elsewhere
        if (e.x0 <= 0 || (afraid && hyp(e.tx - man->x, e.tz - man->z) > CIRCLE_R * CAT_ROUND)) { const float a = w.rnd() * 6.283f, u = std::sqrt(w.rnd()); if (afraid) { e.tx = man->x + std::sin(a) * CIRCLE_R * CAT_ROUND * u; e.tz = man->z + std::cos(a) * CIRCLE_R * CAT_ROUND * u; } else if (calm) seat(w, e, *man); else { e.tx = p.x + std::sin(a) * CAT_FAR * u; e.tz = p.z + std::cos(a) * CAT_FAR * u; }   /* anywhere, but where she can see him */ keepIn(w.b, e.tx, e.tz, E_R); e.x0 = CAT_WAY; }
        const float dx = e.tx - e.x, dz = e.tz - e.z, d = hyp(dx, dz); e.x0--; if (d < CAT_THERE) { e.x0 = 0; e.cdSide = (int16_t)((calm ? WATCH_REST : CAT_REST) * (.6f + w.rnd()) * (afraid ? .5f : 1)); return; }
        face(e, e.tx, e.tz); go(w, e, dx / d, dz / d, close ? WATCH_ASIDE : !afraid ? CAT_STROLL : home > CIRCLE_R ? t.speed : CAT_WARY); return; }
    case E_WIND: face(e, p.x, p.z); if (e.t >= t.wind) { set(e, E_STRIKE); emit(ev, EV_STRIKE, e.x, e.z, e.kind); } return;
    case E_STRIKE: if (e.t >= t.strike) set(e, E_RECOVER); return;
    default: if (e.t >= t.recover) { set(e, E_MOVE); e.cd = (int16_t)(atPeace(w) ? CALM_CD : (e.fear ? t.cd : CAT_CALM) / (half ? 2 : 1)); if (!watches(e)) e.x0 = e.cdSide = 0; }   /* nobody minds him: he stays where he sat */ return; } }

// Desiris beside Clare. She keeps out of reach, on the King's flank, and lays a circle of frost on the way from him to Clare.
// He never studied her: he walks into it. It is for Clare to stand where he has to cross it.
const float ALLY_FAR = 4.8f, ALLY_SIDE = 1.35f, ALLY_SPEED = 3.4f, FROST_WAY = .5f; const int ALLY_WIND = 60, ALLY_REST = 40;
// Against the Doctor it is HER fight (the user asked for it): she runs at him, strikes him with her hand, throws her ice at him, and he answers her. None of it wounds him: only what Clare does counts.
// Every FROST_EVERY ticks she lays her frost behind him, and from then on she holds him where he stands: that is Clare's moment.
const float HUNT_SPEED = 5.6f, HUNT_NEAR = 1.55f, HUNT_REACH = 2.3f, HUNT_THROWS = 3.0f, HUNT_ICE = 11, HIS_GLASS = .95f; const int FROST_EVERY = 242, BLOW_WIND = 15, ICE_WIND = 24, BLOW_REST = 14, HUNT_REST = 16, HUNT_FAN = 1;
void spar(World& w, Enemy& e, Enemy& m, int with, std::vector<Ev>* ev) {
    const float dx = m.x - e.x, dz = m.z - e.z, d = std::fmax(.1f, hyp(dx, dz)); if (m.st == E_DEAD) return; if (m.st == E_STUN) { emit(ev, EV_SPAR, m.x, m.z, 2); return; }
    emit(ev, EV_SPAR, m.x - dx / d * WALKER_R, m.z - dz / d * WALKER_R, with);   // when it stands she only reaches a leg, and strikes all the same
    if (m.st == E_MOVE && ++e.combo % 2 == 0) { for (int q = 0; q < MAX_E; q++) if (&w.e[q] == &m) hazard(w, e.x, e.z, HIS_GLASS, HORIZON, H_FLASK, q); emit(ev, EV_SHOOT, m.x, m.z, K_MAD); } }   // and he throws his glass where she stands
void hunts(World& w, int i, Enemy& m, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; const Player& p = w.p; if (e.cdSide > 0) e.cdSide--; const float dx = m.x - e.x, dz = m.z - e.z, d = std::fmax(.1f, hyp(dx, dz));
    switch (e.st) {
    case E_ENTER: face(e, m.x, m.z); if (e.t > 20) { set(e, E_MOVE); e.cdSide = 40; } return;
    case E_MOVE: { const float a = std::atan2(p.x - m.x, p.z - m.z); float bx = e.x, bz = e.z, best = 1e9f; for (int s = -1; s <= 1; s += 2) { float x = m.x + std::sin(a + s * ALLY_SIDE) * HUNT_NEAR, z = m.z + std::cos(a + s * ALLY_SIDE) * HUNT_NEAR; keepIn(w.b, x, z, E_R); const float q = hyp(x - e.x, z - e.z); if (q < best) { best = q; bx = x; bz = z; } }   // from the side: the way between him and Clare stays free
        if (best > .2f) go(w, e, (bx - e.x) / best, (bz - e.z) / best, HUNT_SPEED); face(e, m.x, m.z); if (e.cd > 0) return;
        if (e.cdSide <= 0 && m.st != E_STUN && m.evade == 0) { float x, z; madLands(w, m, x, z); /* where he would leap if Clare struck at him now */ begin(w, e, ev, x, z); e.atk = 0; e.cdSide = FROST_EVERY; hazard(w, x, z, FROST_R, ALLY_WIND, H_FROST, i); return; }
        if (d < HUNT_REACH) { face(e, m.x, m.z); set(e, E_WIND); e.atk = 1; } else if (d > HUNT_THROWS && m.st != E_STUN) { set(e, E_WIND); e.atk = 2; } return; }
    case E_WIND: if (e.atk) face(e, m.x, m.z); if (e.t < (e.atk == 1 ? BLOW_WIND : e.atk ? ICE_WIND : ALLY_WIND)) return; set(e, E_STRIKE); if (!e.atk) { emit(ev, EV_HOLE, e.tx, e.tz); return; }
        if (e.atk == 1) { if (d < HUNT_REACH + .6f) spar(w, e, m, 0, ev); else emit(ev, EV_SWING, e.x, e.z, 0); return; }
        for (int q = -HUNT_FAN; q <= HUNT_FAN; q++) shoot(w, e.x + e.dx * .5f, e.z + e.dz * .5f, std::sin(e.yaw + q * .16f), std::cos(e.yaw + q * .16f), HUNT_ICE, 3, i); emit(ev, EV_SHOOT, e.x, e.z, K_DESIRIS); return;
    case E_STRIKE: if (e.t >= 9) set(e, E_RECOVER); return;
    default: if (e.t >= BLOW_REST) { set(e, E_MOVE); e.cd = HUNT_REST; } return; } }
// It is her ice: she knows when it is about to break, and draws back in time. Then she ANSWERS his wave with one of hers (the user's idea): it leaves her feet as his reaches her, so that wherever Clare stands his comes first
// (the way round by Desiris is never the shorter one) and nobody is held by the ice and then struck by the wave it was meant for. Hers wounds nobody: it holds Clare for a moment (WAVE_HOLDS), and it rattles him (RATTLED): she is on Clare's side,
// and as dangerous for her as he is. One wave in WAVE_FELLS throws her on her back before she can answer.
const float ICE_BREAKS = 3.3f; const int SAME_WAVE = 90, WAVE_FELLS = 3, ANSWERS = 3;   // ANSWERS: `atk`, her arms are up
bool wave(World& w, Enemy& e, const Enemy& m, std::vector<Ev>* ev) {
    const float dx = e.x - m.x, dz = e.z - m.z, d = std::fmax(.1f, hyp(dx, dz));
    if (e.st == E_WIND && e.atk == ANSWERS) { face(e, m.x, m.z); for (const Haz& h : w.h) if (h.on && icy(w, h) && ringAt(h) < 0) return true; set(e, E_STRIKE); emit(ev, EV_SLAM, e.x, e.z, H_RING + 100); return true; }
    if (e.st != E_ENTER && e.wary <= 0) for (const Haz& h : w.h) if (h.on && h.kind == H_RING && !icy(w, h) && ringAt(h) > 0 && h.t > RING_T - SAME_WAVE + 1) { e.wary = SAME_WAVE; if (e.x0++ % WAVE_FELLS == WAVE_FELLS - 1) break;
        const int in = std::max(HER_GLIDE, (int)((hyp(e.x - h.x, e.z - h.z) - ringAt(h) + RING_FROM) / RING_SPEED * HZ));   /* RING_FROM: hers is that wide as it leaves */ face(e, m.x, m.z); set(e, E_WIND); e.atk = ANSWERS; hazard(w, e.x, e.z, RING_FAR, RING_T + in, H_RING, (int)(&e - w.e)); return true; }
    if (m.st != E_STUN || m.t < FROZEN - SHOCK_WARN || e.st == E_ENTER) return false; if (e.st != E_MOVE) set(e, E_MOVE); face(e, m.x, m.z); if (d < ICE_BREAKS) go(w, e, dx / d, dz / d, HUNT_SPEED); return true; }
Enemy* herFoe(World& w) { Enemy* k = nullptr; for (Enemy& o : w.e) if (o.on && !o.lie && !o.nobody() && !o.friendly() && o.st != E_DEAD && o.kind != K_BONE) k = &o; return k; }   // the one whom she fights beside Clare
bool inTheAir(const Enemy& e) { return e.st == E_HURT && e.t < HER_FLIES; }
void fightsOn(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; Player& p = w.p; e.t++; if (e.cd > 0) e.cd--; Enemy* k = herFoe(w); const bool hers = k && k->kind == K_MAD;
    if (e.st == E_IDLE || !k || w.truce || p.st == P_DEAD) { w.herT = 0; e.evade = 0; if (k) face(e, k->x, k->z); if (e.st != E_IDLE) set(e, E_MOVE); return; }
    if (e.st == E_HURT) { if (e.t < HER_FLIES) { const float u = 1 - e.t / (float)HER_FLIES; e.x += e.tx * u; e.z += e.tz * u; keepIn(w.b, e.x, e.z, E_R); } if (e.t >= (hers ? HER_KNEELS_FURIOUS : HER_KNEELS)) { set(e, E_MOVE); e.cd = hers ? 0 : ALLY_REST; } return; }
    if (e.evade > 0) { const float q = 1.f / e.evade--; e.x += (e.tx - e.x) * q; e.z += (e.tz - e.z) * q; face(e, k->x, k->z); return; }
    if (w.herT > 0) { w.herT--; if (k->st == E_STUN || (k->kind == K_KING && k->st != E_WIND && k->st != E_STRIKE)) { w.herT = 0; return; }   // Clare has stopped him in time
        const bool falls = hers ? w.herN % HER_FALLS == 1 : !(w.herN & 1); if (hers && !falls && w.herT > HER_GLIDE) { hunts(w, i, *k, ev); return; }   /* she goes on striking, and glides aside at the last moment */
        const float hx = e.x - k->x, hz = e.z - k->z, d = std::fmax(.1f, hyp(hx, hz)), ux = hx / d, uz = hz / d; face(e, k->x, k->z); if (e.st != E_MOVE) set(e, E_MOVE);
        if (w.herT == HER_GLIDE && !falls) { float best = -1; for (int s = -1; s <= 1; s += 2) { const float in = hers ? -.35f : .3f; /* round him, not away from him */ float x = e.x + (uz * s + ux * in) * HER_ASIDE, z = e.z + (-ux * s + uz * in) * HER_ASIDE; keepIn(w.b, x, z, E_R); const float far = hyp(x - e.x, z - e.z) + .1f * hyp(x - p.x, z - p.z); if (far > best) { best = far; e.tx = x; e.tz = z; } } w.herN++; w.herT = 0; e.evade = HER_GLIDE; e.cd = hers ? 0 : std::max<int16_t>(e.cd, ALLY_REST); emit(ev, EV_GLIDE, e.x, e.z); }
        else if (w.herT == 0) { w.herN++; const float v = HER_THROWN * 2 / HER_FLIES; e.tx = ux * v; e.tz = uz * v; set(e, E_HURT); emit(ev, EV_DOWN, e.x, e.z); }
        return; }
    if (hers) { if (!wave(w, e, *k, ev)) hunts(w, i, *k, ev); return; }
    const float a = std::atan2(p.x - k->x, p.z - k->z);
    switch (e.st) {
    case E_ENTER: face(e, k->x, k->z); if (e.t > 20) { set(e, E_MOVE); e.cd = 20; } return;
    case E_MOVE: { float bx = e.x, bz = e.z, best = 1e9f; for (int s = -1; s <= 1; s += 2) { float x = k->x + std::sin(a + s * ALLY_SIDE) * ALLY_FAR, z = k->z + std::cos(a + s * ALLY_SIDE) * ALLY_FAR; keepIn(w.b, x, z, E_R); const float d = hyp(x - e.x, z - e.z); if (d < best) { best = d; bx = x; bz = z; } }
        if (best > .25f) go(w, e, (bx - e.x) / best, (bz - e.z) / best, ALLY_SPEED); face(e, k->x, k->z); if (e.cd > 0 || k->st == E_STUN) return;
        const float d = hyp(p.x - k->x, p.z - k->z) * FROST_WAY; float x = k->x + std::sin(a) * d, z = k->z + std::cos(a) * d; keepIn(w.b, x, z, E_R); begin(w, e, ev, x, z); hazard(w, x, z, FROST_R, ALLY_WIND, H_FROST, i); return; }
    case E_WIND: if (e.t >= ALLY_WIND) { set(e, E_STRIKE); emit(ev, EV_HOLE, e.tx, e.tz); } return;
    case E_STRIKE: if (e.t >= 12) set(e, E_RECOVER); return;
    default: if (e.t >= ALLY_REST) { set(e, E_MOVE); e.cd = ALLY_CD; } return; } }

void beside(World& w, int i, std::vector<Ev>* ev) { fightsOn(w, i, ev); Enemy& e = w.e[i]; const Enemy* k = herFoe(w); if (k && k->kind == K_MAD && !inTheAir(e)) face(e, k->x, k->z); }   // whatever she is doing, she looks at the Doctor: this fight is hers

// The great techniques: patterns that look at nobody. Whatever Clare does, they fall where they were going to fall: every ghost is golden.
const int READ_TIMES = 7, READ_GAP = 38, READ_FAST = 28, READ_STEPS = 3, READ_LATE = 5; const float READ_R = 1.15f;   // the King: how often he reads her, ticks between, and once he is half beaten; swords along the way she goes, ticks from one to the next
const int GRAND_LEAD = 62, GRAND_REST = 20;    // from the sign on the ground to the blow; from the last blow to his being out of breath
const int HAND_ROWS = 7, HAND_GAP = 17, HAND_COLS = 5; const float HAND_STEP = 2.1f;                        // Hiri: two waves of hands, each row with a hole in it
const int CLAP_BEATS = 6, CLAP_GAP = 46; const float CLAP_R = 1.4f;                                          // her second: applause. Every other square of the floor, then the others
const int LAST_BEATS = 5, LAST_GAP = 54, LAST_WALK[LAST_BEATS][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}}; // her last: the whole floor but one square, and that square walks
const float HAND_ROOM = 3.4f;                                                                                // the walking square stays this far inside the walls
// Desiris: the flake bursts, and its pieces come down all over the lake, twice (the second time while whoever leapt cannot leap again). They do not wound, they hold; then she comes herself, and strikes: whoever is still held is thrown on her back and the ice flies in pieces; whoever leapt over it has her within reach of the sword.
const int ICE_WAVES = 2, ICE_PIECES = 36, ICE_AGAIN = 24, ICE_BIGS = 5, ICE_EVERY = 214, ICE_AIM = 108, ICE_GO = 134, ICE_BLOW = 158, ICE_HIT = 8, ICE_BACK = 192, ICE_FREED = 32, ICE_HERS = 50, ICE_FALLS = 52; const float ICE_WIDE = 1.02f, ICE_SLOW = 1.5f, ICE_BLOW_R = 1.35f, ICE_NEAR = 1.15f;   // waves (one more each time she does it), pieces in each half, one in ICE_BIGS of the second half is big; when the blow is aimed, when she sets off, when it falls, how long it lasts, when she goes back; ticks left to whoever was held by a small piece; when a big one is thrown at the very place where Clare stands, and how long it takes to come down
const int ICE_MORE = 3, ICE_MORE_GAP = 8; const float ICE_AROUND = 3.4f, ICE_ASIDE = 1.75f, ICE_GOES = 1.f / HZ;   // the big ones that follow the first: how many, how many ticks apart, how far from her, how far to the side (radians), from what speed on she is going somewhere
const int DOLL_ROWS = 5, DOLL_GAP = 20, DOLL_FAST = 14, DOLL_COLS = 5;                                                     // the twins: the bridge closes from both ends, then opens from the middle; :1, from the two sides; :2, both, one after the other, and faster
const int HOURS = 30, HOUR_LONG = 7, HOUR_SHORT = 3; const float HOUR_TURN = .5236f, HOUR_STEP = 1.2f; inline int handAt(int k) { int t = 0; for (int i = 0; i < k; i++) t += std::max(12, 26 - i); return t; }   // the Seamstress: a clock hand of needles, one hour after the other; the first hours last, the last ones do not
const int LIE_GAPS[LIE_WAVES] = {11, 9, 8, 6, 5}, LIE_EARLY = 2, LIE_LATE = 8, LIE_ROUNDS = 11; const float BLADE_R = .62f;                      // Amblico: ticks from one sword to the next, faster and faster; the true one is neither among the first nor the last; circles along its way
// The Doctor and Desiris, one straight after the other (the user's idea): his lightning runs out from his machine along TWO_WAYS straight lines, and at the same moment her flake bursts (the user: both of them go off together) and its pieces come down everywhere, as they do on her lake, aimed at nobody; the lines turn by half a step from one time to the next.
// Each of them is struck by what the other one does: at the last wave his lightning throws her on her back while her ice shuts on him.
const int FLURRY = 34, FLURRY_BIG = 7, FLURRY_LATE = 4; const float FLURRY_CLEAR = 1.4f;   // the pieces of her flake, each time; one in so many is big; ticks after his first bolt; none falls on herself
const int TWO_TIMES = 3, TWO_GAP = 104, TWO_WAYS = 6, TWO_KNOTS = 9, BOLT_RUNS = 2, TWO_FLINCH = 10, HER_LIES_T = 26; const float TWO_STEP = 1.5f, TWO_FROM = 2.35f, BOLT_R = .74f, TWO_ROUND = 1.9f, TWO_APART = 5.6f;   // how often; ticks between two times; (HER_LIES_T: she stays on her back until it is over) lines, knots along one; ticks from one knot to the next; metres between two knots, the first one; how wide; the circle round him; how far apart they stand
const int RAIN = 20, RAIN_GAP = 9; const float RAIN_STEP = 1.05f, GOLDEN = 2.39996f;                       // Mochi: fire opens like a sunflower, from the middle
int grandLast(int kind, int var) { switch (kind) { case K_HIRI: return var == 1 ? CLAP_BEATS * CLAP_GAP : var == 2 ? LAST_BEATS * LAST_GAP : 2 * HAND_ROWS * HAND_GAP; case K_DESIRIS: return (ICE_WAVES + var) * ICE_EVERY - GRAND_LEAD; case K_DOLLR: return var == SKIPS ? SKIP_AT[SKIP_N - 1] + 30 - GRAND_LEAD : var == 2 ? 4 * DOLL_ROWS * DOLL_FAST : 2 * DOLL_ROWS * DOLL_GAP; case K_KING: return (READ_TIMES + 2 * var) * (var ? READ_FAST : READ_GAP); case K_SEAM: return handAt(HOURS); case K_AMBLICO: { int n = 0; for (int g : LIE_GAPS) n += LIE_SHOW + (LIARS - 1) * g + LIE_FLY + LIE_AFTER; return n - GRAND_LEAD; } case K_MAD: return (TWO_TIMES - 1 + var) * TWO_GAP + 2 * TWO_KNOTS; case K_MOCHI: return RAIN * RAIN_GAP; default: return 0; } }
int iceHolds(const World& w, bool big) { if (w.grand != K_DESIRIS) return big ? FLAKE_BIG : FLAKE_HOLDS; const int left = ICE_BLOW - w.grandT % ICE_EVERY; return big ? HELD_FAST : left - ICE_FREED; }   // counted from the blow that comes next, wherever she stands; a big one does not let go
// Held by a big piece: nothing else moves on the lake. She walks up to Clare without hurrying, stops, raises her hand, and slaps her. The clock of the pattern waits for her.
const int SLAP_HUSH = 34, SLAP_LONGEST = 260, SLAP_FOOT = 52, SLAP_RAISE = 34, SLAP_HIT = 10, SLAP_LOOKS = 46; const float SLAP_WALK = .85f, SLAP_NEAR = 1.28f, SLAP_V = 1.75f, SLAP_FROM = 4.2f;   // silence; she never takes longer than that to come; a step; her hand goes up, and stays there a moment; then she looks down at her; metres per second; how near; how much farther than another blow it throws; the picture cuts to Clare, and from farther than this she is already on her way
Enemy* witch(World& w) { for (Enemy& q : w.e) if (q.on && q.kind == K_DESIRIS && !q.friendly() && q.st != E_DEAD) return &q; return nullptr; }
bool slapStep(World& w, std::vector<Ev>* ev) {
    if (!w.slapT) return false; Enemy* e = witch(w); if (!e) { w.slapT = 0; w.p.iced = 0; return false; } const int t = w.slapT++; Player& p = w.p; e->t++; const float dx = p.x - e->x, dz = p.z - e->z, d = std::fmax(.01f, hyp(dx, dz));
    if (t == 1 && d > SLAP_FROM) { e->x = p.x + (dx > 0 ? -1.f : 1.f) * SLAP_FROM * .7071f; e->z = p.z + (dz > 0 ? -1.f : 1.f) * SLAP_FROM * .7071f; keepIn(w.b, e->x, e->z, E_R); }   // on a slant, always: she never walks in front of Clare
    const float gx = p.x + (dx > 0 ? -1.f : 1.f) * SLAP_NEAR * .7071f - e->x, gz = p.z + (dz > 0 ? -1.f : 1.f) * SLAP_NEAR * .7071f - e->z, g = hyp(gx, gz);   // she stops beside Clare, across from her: whichever way one looks, neither hides the other
    if (t == 1) { for (Haz& h : w.h) if (h.on && h.kind == H_PUSH) h.on = 0; set(*e, E_IDLE); w.slapV = std::fmax(SLAP_WALK / HZ, g / SLAP_LONGEST); }
    if (e->st == E_MOVE && g > .3f) face(*e, e->x + gx, e->z + gz); else if (e->st != E_STRIKE && e->st != E_RECOVER) face(*e, p.x, p.z);
    if (e->st == E_IDLE && t > SLAP_HUSH) set(*e, E_MOVE);
    if (e->st == E_MOVE) { if (g > .02f) { const float k = std::fmin(w.slapV, g) / g; e->x += gx * k; e->z += gz * k; if (e->t % SLAP_FOOT == 1) emit(ev, EV_STEP, e->x, e->z, 100); } else { set(*e, E_WIND); e->atk = 3; } }
    else if (e->st == E_WIND && e->t >= SLAP_RAISE) { set(*e, E_STRIKE); emit(ev, EV_SLAP, p.x, p.z); if (throwPlayer(w, e->x, e->z, ev) && p.st == P_HURT) { p.vx *= SLAP_V; p.vz *= SLAP_V; } }
    else if (e->st == E_STRIKE && e->t >= SLAP_HIT) set(*e, E_RECOVER);
    else if (e->st == E_RECOVER && e->t >= SLAP_LOOKS) { set(*e, E_MOVE); e->atk = 0; w.slapT = 0; w.grandT = w.grandT / ICE_EVERY * ICE_EVERY + ICE_BACK; }
    return true; }
void iceBlow(World& w, std::vector<Ev>* ev) {   // she has never needed to hurry
    const int r = w.grandT % ICE_EVERY; Enemy* e = witch(w); if (!e) return; e->t++;
    if (r == 0) set(*e, E_MOVE);
    if (r == ICE_HERS && w.p.st != P_DEAD) if (Haz* h = hazard(w, w.p.x, w.p.z, ICE_BIG, ICE_FALLS, H_ICE, 99)) { h->from = FOR_HER; emit(ev, EV_WIND, e->x, e->z, e->kind); }   // whoever does not move, or not in time, will be slapped
    if (const int k = (r - ICE_HERS) / ICE_MORE_GAP; r > ICE_HERS && (r - ICE_HERS) % ICE_MORE_GAP == 0 && k <= ICE_MORE && w.p.st != P_DEAD) {   // and then where she is likely to go: ahead of her, on one side, and ahead again, from wherever she has got to. The other side and the way back stay open: it is all written on the ground
        const float v = hyp(w.p.hx, w.p.hz); const bool goes = v > ICE_GOES; const float a = (goes ? std::atan2(w.p.hx, w.p.hz) : std::atan2(w.p.x - e->x, w.p.z - e->z)) + (k == 2 ? (w.grandT / ICE_EVERY & 1 ? -ICE_ASIDE : ICE_ASIDE) : 0);
        if (k < ICE_MORE || goes) { float x = w.p.x + std::sin(a) * ICE_AROUND, z = w.p.z + std::cos(a) * ICE_AROUND; keepIn(w.b, x, z, E_R); if (Haz* h = hazard(w, x, z, ICE_BIG, ICE_FALLS, H_ICE, 99)) h->from = FOR_HER; } }
    if (r == ICE_AIM && w.p.st != P_DEAD) { const float dx = w.p.x - e->x, dz = w.p.z - e->z, d = std::fmax(.1f, hyp(dx, dz)); e->tx = w.p.x - dx / d * std::fmin(ICE_NEAR, d); e->tz = w.p.z - dz / d * std::fmin(ICE_NEAR, d); set(*e, E_WIND); e->atk = 0; emit(ev, EV_WIND, e->x, e->z, e->kind); if (Haz* h = hazard(w, w.p.x, w.p.z, ICE_BLOW_R, ICE_BLOW - ICE_AIM, H_PUSH, 99)) h->from = (uint8_t)(e - w.e); }
    if (r >= ICE_GO && r < ICE_BLOW && e->st == E_WIND) { const float k = 1.f / (ICE_BLOW - r); e->x += (e->tx - e->x) * k; e->z += (e->tz - e->z) * k; }
    if (r == ICE_BLOW && e->st == E_WIND) { set(*e, E_STRIKE); emit(ev, EV_STRIKE, e->x, e->z, e->kind); }
    if (r == ICE_BLOW + ICE_HIT && e->st == E_STRIKE) set(*e, E_RECOVER);
    if (r >= ICE_BACK) { if (r == ICE_BACK) set(*e, E_MOVE); const float k = 1.f / (ICE_EVERY - r); e->x += (w.grandX - e->x) * k; e->z += (w.grandZ - e->z) * k; } }
// Each wave closes on the place where she is when it begins; after that nothing changes any more.
void lies(World& w) {
    const LieWave v = lieWave(w.grandT); if (v.k < 0) return; Enemy* he = nullptr; for (Enemy& e : w.e) if (e.on && !e.lie && e.kind == K_AMBLICO && e.st != E_DEAD) he = &e; if (!he) return;
    if (v.r == 0) { const float far = w.b.round > 0 ? w.b.round - LIE_RING - .4f : 0; float cx = w.p.x, cz = w.p.z; const float d = hyp(cx, cz); if (w.b.round > 0) { if (d > far) { cx *= far / d; cz *= far / d; } } else { cx = std::fmin(std::fmax(cx, w.b.x0 + LIE_RING), w.b.x1 - LIE_RING); cz = std::fmin(std::fmax(cz, w.b.z0 + LIE_RING), w.b.z1 - LIE_RING); }
        w.lieX = w.p.x; w.lieZ = w.p.z; w.lieCX = cx; w.lieCZ = cz; w.lieA = w.rnd() * 6.28318f; w.lieTrue = (uint8_t)std::min(LIARS - 1, (int)(w.rnd() * LIARS));
        if (w.lieTrue * 3 % LIARS < LIE_EARLY || w.lieTrue * 3 % LIARS > LIE_LATE) w.lieTrue = (uint8_t)((w.lieTrue + 5) % LIARS);   // his turn moves to the middle of the volley
        const LieBody b = lieBody(w, w.lieTrue, v.gap); for (int k = 0; k <= LIE_ROUNDS; k++) { const float u = 2 * LIE_RING * k / LIE_ROUNDS; hazard(w, b.x + b.dx * u, b.z + b.dz * u, BLADE_R, b.at + 1 + k * LIE_FLY / LIE_ROUNDS, H_BLADE, 99); } }
    const LieBody b = lieBody(w, w.lieTrue, v.gap); he->x = b.x; he->z = b.z; }
void grandStep(World& w, std::vector<Ev>* ev) {
    if (w.grand == K_DESIRIS && slapStep(w, ev)) return;
    const int t = w.grandT++, kind = w.grand; for (Enemy& e : w.e) if (e.on) { if (e.flash > 0) e.flash--; if (e.seen > 0) e.seen--; if (e.evade > 0) e.evade--; if (e.st == E_DEAD) { if (++e.t > 80) e.on = 0; } else if (const Enemy* m = e.friendly() ? herFoe(w) : nullptr) { if (!inTheAir(e)) face(e, m->x, m->z); } else face(e, w.p.x, w.p.z); }   // an enemy looks at Clare; Desiris never takes her eyes off whoever she fights (the user)
    if (kind == K_DESIRIS && t < grandLast(kind, w.grandVar) + GRAND_LEAD) iceBlow(w, ev);
    const float cx = w.b.round > 0 ? 0 : (w.b.x0 + w.b.x1) * .5f, cz = w.b.round > 0 ? 0 : (w.b.z0 + w.b.z1) * .5f, hx = w.b.round > 0 ? w.b.round : (w.b.x1 - w.b.x0) * .5f, hz = w.b.round > 0 ? w.b.round : (w.b.z1 - w.b.z0) * .5f;
    if (kind == K_AMBLICO) lies(w);
    if (kind == K_DOLLR && w.grandVar == SKIPS) for (int i = 0; i < SKIP_N; i++) if (t == SKIP_AT[i]) { emit(ev, EV_ROPE, w.p.x, w.p.z, 100 + i); hurtPlayer(w, w.p.x, w.p.z - 1, ev); }
    auto lay = [&](float x, float z, float r, int k) { if (w.b.round > 0 ? hyp(x, z) > w.b.round + .5f : (x < w.b.x0 - .5f || x > w.b.x1 + .5f || z < w.b.z0 - .5f || z > w.b.z1 + .5f)) return; hazard(w, x, z, r, GRAND_LEAD, k, 99); };
    if (t < grandLast(kind, w.grandVar)) switch (kind) {
    case K_HIRI: if (w.grandVar) { const bool last = w.grandVar == 2; const int gap = last ? LAST_GAP : CLAP_GAP; if (t % gap) break; const int n = t / gap, half = HAND_COLS / 2;
            for (int i = -half; i <= half; i++) for (int j = -half; j <= half; j++) if (last ? (i != LAST_WALK[n][0] || j != LAST_WALK[n][1]) : ((i + j + n) & 1) == 0) lay(w.grandX + i * HAND_STEP, w.grandZ + j * HAND_STEP, CLAP_R, H_FIST); break; }
        if (t % HAND_GAP == 0) { const int n = t / HAND_GAP, side = n / HAND_ROWS, k = n % HAND_ROWS, hole = (n * 3 + side) % HAND_COLS; const float u = (k - (HAND_ROWS - 1) * .5f) * HAND_STEP; for (int q = 0; q < HAND_COLS; q++) if (q != hole) { const float v = (q - (HAND_COLS - 1) * .5f) * HAND_STEP; lay(w.grandX + (side ? u : v), w.grandZ + (side ? v : u), FIST_R, H_FIST); } } break;
    case K_DESIRIS: { const int f = t / ICE_EVERY, r = t % ICE_EVERY; const float R = std::fmin(hx, hz) * ICE_WIDE;
        if (r == 0) for (int again = 0; again < 2; again++) for (int q = 0; q < ICE_PIECES; q++) { const float a = q * GOLDEN + f * 1.9f + again * 3.6f, d = R * std::sqrt((q + .5f) / ICE_PIECES), x = cx + std::sin(a) * d, z = cz + std::cos(a) * d; hazard(w, x, z, again && q % ICE_BIGS == 2 ? ICE_BIG : ICE_R, GRAND_LEAD + again * ICE_AGAIN + (int)(ICE_SLOW * hyp(x - w.grandX, z - w.grandZ)), H_ICE, 99); }
break; }   // the pieces look at nobody
    case K_DOLLR: if (w.grandVar == SKIPS) break; if (const int gap = w.grandVar == 2 ? DOLL_FAST : DOLL_GAP; t % gap == 0) { const int beat = t / gap, n = w.grandVar == 2 ? beat / 2 : beat; const bool sides = w.grandVar == 1 || (w.grandVar == 2 && beat % 2); const int k = n < DOLL_ROWS ? n : 2 * DOLL_ROWS - 1 - n, hole = (n * 2 + 1) % DOLL_COLS; const float d = (sides ? hx : hz) * (1 - (k + .5f) / DOLL_ROWS); for (int s = -1; s <= 1; s += 2) for (int q = 0; q < DOLL_COLS; q++) if (q != (s > 0 ? hole : DOLL_COLS - 1 - hole)) { const float across = (q + .5f) * 2 / DOLL_COLS - 1; if (sides) lay(cx + s * d, cz + hz * across, std::fmin(.95f, hz / DOLL_COLS), H_NEEDLE); else lay(cx + hx * across, cz + s * d, std::fmin(.95f, hx / DOLL_COLS), H_NEEDLE); } } break;
    case K_AMBLICO: break;
    case K_KING: { const int gap = w.grandVar ? READ_FAST : READ_GAP; if (t % gap || w.p.st == P_DEAD) break; const float v = hyp(w.p.vx, w.p.vz), far = v > P_SPEED * .3f ? P_SPEED * GRAND_LEAD : 0;   // EACH OF YOUR STEPS: no magic, he has read where she is GOING: here, half way, and where she will be. Whoever changes her mind is somewhere else
        for (int q = 0; q < (far > 0 ? READ_STEPS : 1); q++) { const float d = far * q / (READ_STEPS - 1); float x = w.p.x + (v > 0 ? w.p.vx / v : 0) * d, z = w.p.z + (v > 0 ? w.p.vz / v : 0) * d; const float x0 = x, z0 = z; keepIn(w.b, x, z, E_R); if (q && hyp(x - x0, z - z0) > READ_R) continue; if (Haz* h = hazard(w, x, z, READ_R, GRAND_LEAD + q * READ_LATE, H_NEEDLE, 99)) h->from = FOR_HER; } break; }
    case K_SEAM: for (int k = 0; k < HOURS; k++) if (t == handAt(k)) { const float a = 3.14159f + k * HOUR_TURN; for (int q = 0; q < HOUR_LONG; q++) lay(cx + std::sin(a) * (.9f + q * HOUR_STEP), cz + std::cos(a) * (.9f + q * HOUR_STEP), .80f, H_NEEDLE); if (k > HOURS / 3) for (int q = 0; q < HOUR_SHORT; q++) lay(cx - std::sin(a) * (.9f + q * HOUR_STEP), cz - std::cos(a) * (.9f + q * HOUR_STEP), .80f, H_NEEDLE); emit(ev, EV_TICK, cx, cz, 'L'); } break;   // then the small hand too, on the other side
    case K_MAD: { const int n = t / TWO_GAP; if (t % TWO_GAP) break; const Enemy* she = nullptr; for (const Enemy& q : w.e) if (q.on && q.friendly()) she = &q; const float turn = std::atan2(w.iceX - w.grandX, w.iceZ - w.grandZ) + ((TWO_TIMES - 1 + w.grandVar - n) & 1) * 3.14159f / TWO_WAYS;   // the last time (and every other time) one line goes straight from him to her
        hazard(w, w.grandX, w.grandZ, TWO_ROUND, GRAND_LEAD, H_FLASK, 99); for (int a = 0; a < TWO_WAYS; a++) for (int q = 0; q < TWO_KNOTS; q++) { const float d = TWO_FROM + q * TWO_STEP, an = turn + a * 6.28318f / TWO_WAYS, x = w.grandX + std::sin(an) * d, z = w.grandZ + std::cos(an) * d; if (w.b.round > 0 ? hyp(x, z) > w.b.round : (x < w.b.x0 || x > w.b.x1 || z < w.b.z0 || z > w.b.z1)) continue; hazard(w, x, z, BOLT_R, GRAND_LEAD + 6 + q * BOLT_RUNS, H_FLASK, 99); }
        if (!she) break; const float R = std::fmin(hx, hz) * ICE_WIDE; auto ice = [&](float x, float z, float r) { hazard(w, x, z, r, GRAND_LEAD + FLURRY_LATE + (int)(ICE_SLOW * hyp(x - w.iceX, z - w.iceZ)), H_ICE, 99); };   // hers is the spell of her lake: pieces all over the room, which look at nobody, Clare included
        ice(w.grandX, w.grandZ, ICE_BIG); for (int q = 0; q < FLURRY; q++) { const float a = q * GOLDEN + n * 2.3f, d = R * std::sqrt((q + .5f) / FLURRY), x = cx + std::sin(a) * d, z = cz + std::cos(a) * d; if (hyp(x - w.iceX, z - w.iceZ) > FLURRY_CLEAR && hyp(x - w.grandX, z - w.grandZ) > ICE_BIG) ice(x, z, q % FLURRY_BIG == 3 ? ICE_BIG : ICE_R); } break; }
    case K_MOCHI: if (t % RAIN_GAP == 0) { const int k = t / RAIN_GAP; for (int q = 0; q < 2; q++) { const int m = k * 2 + q; const float a = m * GOLDEN, d = RAIN_STEP * std::sqrt((float)m); lay(w.grandX + std::sin(a) * d, w.grandZ + std::cos(a) * d, FIRE_R, H_FIRE); } } break;
    default: break; }
    if (kind == K_MAD) for (Enemy& e : w.e) if (e.on && (e.friendly() || e.kind == K_MAD)) { const bool her = e.friendly(); const int n = t / TWO_GAP, far = (int)((hyp(w.iceX - w.grandX, w.iceZ - w.grandZ) - TWO_FROM) / TWO_STEP + .5f) * BOLT_RUNS + 6, last = TWO_TIMES - 1 + w.grandVar;   // what the other one has thrown reaches them
        if (e.flash > 0) e.flash--; if (her && e.st == E_HURT) { if (e.t < HER_LIES_T) e.t++; if (e.t < HER_FLIES) { const float u = 1 - e.t / (float)HER_FLIES; e.x += e.tx * u; e.z += e.tz * u; keepIn(w.b, e.x, e.z, E_R); } continue; }
        for (int k = std::max(0, n - 1); k <= std::min(n, last); k++) if ((!her || !((last - k) & 1)) && t == k * TWO_GAP + GRAND_LEAD + far) { e.flash = TWO_FLINCH; if (!her) w.bitten = (uint8_t)(k + 1); if (k < last) emit(ev, EV_SPAR, e.x, e.z, her ? 2 : 1); else if (her) { const float dx = e.x - w.grandX, dz = e.z - w.grandZ, d = std::fmax(.1f, hyp(dx, dz)), v = HER_THROWN * 2 / HER_FLIES; e.tx = dx / d * v; e.tz = dz / d * v; set(e, E_HURT); emit(ev, EV_DOWN, e.x, e.z); } else { set(e, E_STUN); emit(ev, EV_TRIP, e.x, e.z, e.kind); } } }
    if (t < grandLast(kind, w.grandVar) + GRAND_LEAD + GRAND_REST) return;
    if (kind == K_SEAM) { w.broken = true; for (Enemy& e : w.e) if (e.on && e.kind == K_SEAM && e.st != E_DEAD) { e.var = 2; e.atk = 0; e.cd = 20; set(e, E_MOVE); } }   // a machine is never out of breath: she starts again at once, on her quickest pattern, and stays there
    w.grand = 0; for (Enemy& e : w.e) if (e.on && !e.lie && e.st != E_DEAD && (e.kind == kind || (kind == K_DOLLR && e.kind == K_DOLLB)) && kind != K_HIRI && kind != K_SEAM && !(kind == K_MAD && e.st == E_STUN)) { set(e, (kind == K_DESIRIS || kind == K_DOLLR) && !w.help ? E_RECOVER : E_STUN); emit(ev, EV_TRIP, e.x, e.z, e.kind); } }   // Desiris is hardly out of breath: one cut, and she guards
}  // namespace

// The Sight lies a few steps from her, each time on another side: going for it is the choice.
static bool anyUp(const World& w) { for (const Enemy& e : w.e) if (e.on && !e.lie && !e.friendly() && e.st != E_DEAD && e.st != E_IDLE) return true; return false; }
static void dropGem(World& w) { for (int k = 0; k < 8; k++) { const float a = 1 + w.gemN++ * GEM_TURN; float x = w.p.x + std::sin(a) * GEM_FAR, z = w.p.z + std::cos(a) * GEM_FAR; spare(w, x, z, P_R + .25f); keepIn(w.b, x, z, P_R + .25f); if (hyp(x - w.p.x, z - w.p.z) > GEM_FAR * .6f) { w.gem = 1; w.gemX = x; w.gemZ = z; return; } } }
void World::startGrand(int kind, int var) {
    grand = (uint8_t)kind; grandVar = (uint8_t)var; grandT = 0; slapT = 0; bitten = 0; pin = 0; row = breath = fellT = rage = 0; for (Shot& q : s) q.on = 0; for (Haz& q : h) q.on = 0; for (Cut& q : c) if (q.foe) q.on = 0; for (Bomb& q : o) q.on = 0;
    for (Enemy& x : e) if (x.on && x.st != E_DEAD) { x.st = E_MOVE; x.t = 0; x.cd = 60; x.flash = x.seen = 0; if (x.kind == K_MOCHI && x.var) { x.var = 0; x.x += x.x > 0 ? -1.1f : 1.1f; keepIn(b, x.x, x.z, E_R); } if (x.kind == kind) { grandX = iceX = x.x; grandZ = iceZ = x.z; } }
    if (kind == K_MAD) { for (Enemy& x : e) if (x.on && x.kind == K_MAD) { x.evade = 0; x.x0 = 0; const float R = b.round > 0 ? b.round * .42f : 3, d = hyp(x.x, x.z); if (d > R) { x.x *= R / d; x.z *= R / d; } grandX = x.x; grandZ = x.z; }   /* behind the drawings nobody sees them take their places: he near the middle, she across from him */
        const float d = hyp(grandX, grandZ), ux = d > .3f ? -grandX / d : 0, uz = d > .3f ? -grandZ / d : 1; iceX = grandX + ux * TWO_APART; iceZ = grandZ + uz * TWO_APART; keepIn(b, iceX, iceZ, E_R + .6f); for (Enemy& x : e) if (x.on && x.friendly()) { x.x = iceX; x.z = iceZ; x.evade = 0; x.yaw = std::atan2(grandX - iceX, grandZ - iceZ); } herT = 0; }
    if (kind == K_DOLLR && var == SKIPS) { p.x = (b.x0 + b.x1) * .5f; p.z = (b.z0 + b.z1) * .5f; for (Enemy& x : e) if (x.on && x.st != E_DEAD) { x.x = p.x + (x.kind == K_DOLLR ? -1 : 1) * SKIP_APART; x.z = p.z; } }   // she stands under the middle of the rope, and leaps on the spot (SKIP_HOP); they are giants meanwhile, and nobody sees them move
    if (kind == K_HIRI) { grandX = p.x; grandZ = p.z;   // the hands look for nobody, but they fall where the fight is
        if (var) { if (b.round > 0) { const float d = hyp(grandX, grandZ), most = std::fmax(0.f, b.round - HAND_ROOM); if (d > most) { grandX *= most / d; grandZ *= most / d; } } else if (!b.nl) { grandX = std::fmin(std::fmax(grandX, b.x0 + HAND_ROOM), b.x1 - HAND_ROOM); grandZ = std::fmin(std::fmax(grandZ, b.z0 + HAND_ROOM), b.z1 - HAND_ROOM); } } } }   // the square that is spared must be one she can reach
Enemy* World::join(float x, float z) { Enemy* q = spawn(K_DESIRIS, x, z); if (q) q->var = 1; return q; }
// They have seen whom he strikes. They leave the middle and stand along the edge, evenly, whoever is nearest to a place taking it; those who lay in pieces get up for it.
void World::hush() {
    last = 1; bones = 0; int n = 0; for (Enemy& x : e) if (x.on && x.kind == K_BONE) { if (x.st == E_DEAD) x.on = 0; else n++; }
    const float rx = b.round > 0 ? b.round : (b.x1 - b.x0) * .5f, rz = b.round > 0 ? b.round : (b.z1 - b.z0) * .5f, cx = b.round > 0 ? 0 : (b.x0 + b.x1) * .5f, cz = b.round > 0 ? 0 : (b.z0 + b.z1) * .5f; const int all = std::max(n, WATCHERS);
    auto place = [&](int k, float& x, float& z) { const float a = 6.28318f * (k + .5f) / all; x = cx + std::sin(a) * rx * RING_AT; z = cz + std::cos(a) * rz * RING_AT; };
    for (int k = n; k < WATCHERS; k++) { float x, z; place(k, x, z); if (Enemy* q = spawn(K_BONE, x, z)) q->nth = (uint8_t)k; }
    for (int k = 0; k < all; k++) { float x, z; place(k, x, z); Enemy* near = nullptr; float best = 1e9f; for (Enemy& q : e) if (q.on && q.kind == K_BONE && !q.var) { const float d = hyp(q.x - x, q.z - z); if (d < best) { best = d; near = &q; } } if (near) { near->var = 1; near->tx = x; near->tz = z; near->st = near->st == E_ENTER ? E_ENTER : E_MOVE; near->t = 0; near->flash = 0; } } }
Enemy* World::spawn(int kind, float x, float z, int hp) {
    for (Enemy& e : e) if (!e.on) { e = Enemy(); e.on = 1; e.kind = (uint8_t)kind; e.x = x; e.z = z; e.hp = e.hpMax = (int16_t)(hp ? hp : T[kind].hp); e.st = E_ENTER; e.cd = (int16_t)(20 + rnd() * 50); e.yaw = std::atan2(p.x - x, p.z - z); if (kind == K_HELPER) e.hidden = 1; if (kind == K_MOCHI) for (const Enemy& m : this->e) if (m.on && m.kind == K_MAN) e.var = 1; if (kind == K_GRUB) wormHX = x, wormHZ = z; if (kind == K_GRUB) for (int k = 0; k < WORM; k++) { wormX[k] = x - std::sin(e.yaw) * WORM_STEP * (k + 1); wormZ[k] = z - std::cos(e.yaw) * WORM_STEP * (k + 1); } return &e; } return nullptr; }
bool World::circleOut(const Enemy& c) const { return c.st == E_STUN || c.dazed() || c.wary > WARY_T - CIRCLE_OUT; }
bool World::catHides() const { for (const Enemy& c : e) if (c.on && c.st != E_DEAD && sheltered(c)) return true; return false; }   // meanwhile the diamonds wait for him
bool World::sheltered(const Enemy& c) const { if (c.kind != K_MOCHI || c.var || circleOut(c) || truce) return false; for (const Enemy& m : e) if (m.on && m.kind == K_MAN) return hyp(m.x - c.x, m.z - c.z) < CIRCLE_R; return false; }   // when the cat is stunned the circle goes out: it was his
int World::foes() const { int n = 0; for (const Enemy& x : e) if (x.on && !x.lie && x.kind != K_MAN && x.kind != K_MITE && !x.friendly() && x.st != E_DEAD) n++; return n; }
float jetAt(const Enemy& e) { return e.kind == K_LAMP && e.st == E_STRIKE ? std::fmin(JET_L, e.t * JET_GROWS) : 0; }

Enemy* World::dummy(float x, float z, float dx, float dz, float reach, float speed) {
    Enemy* e = spawn(K_DUMMY, x, z, 1); if (!e) return nullptr; e->st = E_IDLE; e->tx = x; e->tz = z; e->dx = dx; e->dz = dz; e->yaw = 0; e->var = (uint8_t)(reach * 10); e->combo = (int16_t)(1000 * speed / std::fmax(.1f, reach) / HZ); e->x0 = (int16_t)(rnd() * 400); return e; }

float laneDist(const Lane* l, int n, float x, float z, float* nx, float* nz) {
    float best = 1e9f; for (int i = 0; i < n; i++) { float ax = l[i].x1 - l[i].x0, az = l[i].z1 - l[i].z0, L = ax * ax + az * az, t = L > 1e-6f ? ((x - l[i].x0) * ax + (z - l[i].z0) * az) / L : 0; t = t < 0 ? 0 : t > 1 ? 1 : t; float cx = l[i].x0 + ax * t, cz = l[i].z0 + az * t, d = hyp(x - cx, z - cz) - l[i].r; if (d < best) { best = d; if (nx) { *nx = cx; *nz = cz; } } }
    return best; }

// The Captain of the patrols has a sword in one hand and in the other a chain, and at the end of the chain there is a dragon. On the ground he is a
// swordsman: he strikes two or three times in a row, and only then is he open. When he pulls on his chain the dragon carries him off: he
// draws back, swings over the square and comes down where Clare was going; that is certain, and longer than a fuse burns. Later he sweeps the
// ground with the chain (one leaps over it), and the dragon spits a line of fire. The dragon is his prisoner: nobody strikes it.
const int   CAPT_NEXT = 26, WHIRL_WIND = 50, CAPT_LANDS = 46, CAPT_TANGLED = 105, CAPT_TIRED = 26, CAPT_WAITS = 170, BREATH_LEAD = 70, BREATH_GAP = 4, BREATHS = 9, BREATH_EVERY = 380, BREATH_SOON = 270; const float LAND_R = 1.45f, BREATH_R = .92f, BREATH_STEP = 1.35f, WHIRL_NEAR = 3.4f, WHIRL_TURNS = 1.15f, CAPT_LEAD = .34f * HZ, FLY_LEAD = .45f * HZ, SWING_BACK = 1.7f;   // the wind-up of the next blow of a row, of the sweep; how long he is open where he comes down, in his chain, and how much longer for whoever insists; the fire: its warning, from one flame to the next, how many, how often
const char* const CAPT_DOES[3] = {"bsbw", "bwbs", "bswbs"};   // b: blows, s: the swing, w: the sweep; for each third of his life
int captWind(const Enemy& e) { return e.atk == 1 ? CAPT_FLY : e.atk == 2 ? WHIRL_WIND : e.x0 ? CAPT_NEXT : T[K_CAPT].wind; }
int captOpen(const Enemy& e) { return e.atk == 1 ? CAPT_LANDS : T[K_CAPT].recover; }
void breath(World& w, std::vector<Ev>* ev) {   // through the place where Clare is going, any way round
    const float a = w.rnd() * PI, s = std::sin(a), c = std::cos(a), x0 = w.p.x + w.p.hx * CAPT_LEAD, z0 = w.p.z + w.p.hz * CAPT_LEAD; int n = 0;
    for (int k = 0; k < BREATHS; k++) { const float r = (k - (BREATHS - 1) * .5f) * BREATH_STEP; float x = x0 + s * r, z = z0 + c * r; const float ax = x, az = z; keepIn(w.b, x, z, .1f, false); if (hyp(x - ax, z - az) < .9f) hazard(w, x, z, BREATH_R, BREATH_LEAD + BREATH_GAP * n++, H_FIRE, 98); }
    emit(ev, EV_SHOOT, x0, z0, K_CAPT); }
void captain(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; const Tune& t = T[K_CAPT]; Player& p = w.p; e.t++; if (e.cd > 0) e.cd--; if (e.flash > 0) e.flash--; if (e.st == E_DEAD) { if (e.t > 80) e.on = 0; return; }
    if (w.truce) return; const float dx = p.x - e.x, dz = p.z - e.z, d = std::fmax(hyp(dx, dz), 1e-3f); const int third = e.hp * 3 <= e.hpMax ? 2 : e.hp * 3 <= e.hpMax * 2 ? 1 : 0;
    if (p.st == P_DEAD) { if (e.st != E_IDLE && e.st != E_ENTER && !e.swings()) { if (e.st != E_MOVE) set(e, E_MOVE); face(e, p.x, p.z); } return; }
    if (third && e.st != E_IDLE && e.st != E_ENTER && --e.cdSide <= 0) { e.cdSide = (int16_t)(third > 1 ? BREATH_SOON : BREATH_EVERY); breath(w, ev); }
    const int tired = w.help ? CAPT_TIRED : 0;
    switch (e.st) {
    case E_IDLE: face(e, p.x, p.z); return;
    case E_ENTER: face(e, p.x, p.z); if (e.t > 40) { set(e, E_MOVE); e.cd = 24; e.cdSide = 60; } return;
    case E_HURT: if (e.t >= 24) { set(e, E_MOVE); e.cd = 10; } return;
    case E_STUN: if (e.t >= CAPT_TANGLED + tired) { set(e, E_MOVE); e.cd = 36; } return;
    case E_MOVE: { face(e, p.x, p.z); const char* does = CAPT_DOES[third]; const char next = e.t > CAPT_WAITS ? 's' : does[e.var % (third > 1 ? 5 : 4)]; const float want = next == 'w' ? WHIRL_NEAR - .6f : e.cd > 0 ? t.range * 1.15f : t.range * .72f;
        if (d > want + .2f) go(w, e, dx / d, dz / d, t.speed); else if (d < want - .6f) go(w, e, -dx / d, -dz / d, t.speed * .6f); go(w, e, dz / d * (e.var & 1 ? 1.f : -1.f), -dx / d * (e.var & 1 ? 1.f : -1.f), t.speed * .42f); face(e, p.x, p.z);
        if (e.cd > 0) return; e.fear = 0;
        if (next == 's') { float x = p.x + p.hx * FLY_LEAD, z = p.z + p.hz * FLY_LEAD; keepIn(w.b, x, z, E_R); e.atk = 1; e.var++; e.ox = e.x; e.oz = e.z; begin(w, e, ev, x, z); hazard(w, x, z, LAND_R, CAPT_FLY, H_DISC, i); return; }
        if (next == 'w' && d < WHIRL_NEAR) { e.atk = 2; e.var++; begin(w, e, ev, p.x, p.z); return; }
        if (next == 'b' && d < t.range) { e.atk = 0; e.x0 = 0; e.combo = (int16_t)(third ? 3 : 2); e.var++; begin(w, e, ev, p.x + p.hx * CAPT_LEAD, p.z + p.hz * CAPT_LEAD); } return; }
    case E_WIND: if (e.swings()) { const float u = flightAt(e.t); e.x = e.ox + (e.tx - e.ox) * u; e.z = e.oz + (e.tz - e.oz) * u; }
        if (e.t >= captWind(e)) { if (e.atk == 1) { e.x = e.tx; e.z = e.tz; keepIn(w.b, e.x, e.z, E_R); } set(e, E_STRIKE); emit(ev, EV_STRIKE, e.x, e.z, K_CAPT); } return;
    case E_STRIKE: if (e.atk == 1) { if (e.t >= 5) set(e, E_RECOVER); return; }
        if (e.atk == 2) { const float a = whirlAt(e, e.t), al = dx * std::sin(a) + dz * std::cos(a), off = dx * std::cos(a) - dz * std::sin(a); if (al > 0 && al < CHAIN_L + P_R && std::fabs(off) < CHAIN_W + P_R * .7f) hurtPlayer(w, e.x, e.z, ev); if (e.t >= WHIRL_T) set(e, E_RECOVER); return; }
        go(w, e, e.dx, e.dz, t.lunge / t.strike * HZ); lungeHits(w, e, i, t.width, ev);
        if (e.t >= t.strike) { if (--e.combo > 0) { e.x0 = 1; begin(w, e, ev, p.x + p.hx * CAPT_LEAD * .5f, p.z + p.hz * CAPT_LEAD * .5f); } else set(e, E_RECOVER); } return;
    default: if (e.fear) { e.fear = 0; set(e, E_MOVE); e.cd = RIPOSTE_CD; return; } if (e.t >= captOpen(e) + tired) { set(e, E_MOVE); e.cd = (int16_t)(third > 1 ? t.cd / 2 : t.cd); } return; } }

// ---------------------------------------------------------------- what is built into the walls
int trapClock(const Trap& t, uint32_t wtick) { const int64_t k = ((int64_t)wtick - t.at) % t.every; return (int)(k < 0 ? k + t.every : k); }
float spoolAt(const Trap& t, float clock) { const float L = hyp(t.x1 - t.x0, t.z1 - t.z0); return (clock - TRAP_LEAD) * t.v / HZ / std::fmax(.1f, L); }
void hoofAt(const Trap& t, int n, float& x, float& z) {   // left and right in turn, the fore foot of one side then the hind foot of the other
    const float dx = t.x1 - t.x0, dz = t.z1 - t.z0, L = std::fmax(.1f, hyp(dx, dz)), ux = dx / L, uz = dz / L, pace = L / t.every, k = (float)(((n % HOOFS) + HOOFS) % HOOFS), side = (k == 0 || k == 3 ? -1.f : 1.f) * HOOF_SIDE, fore = (k == 0 || k == 2 ? 1.f : -1.f) * t.v;
    const float along = pace * (TRAP_LEAD + n * HOOF_BEAT) + fore + pace * HOOF_BEAT * HOOFS * .3f; x = t.x0 + ux * along - uz * side; z = t.z0 + uz * along + ux * side; }
static void trapStep(World& w, std::vector<Ev>* ev) {
    Player& p = w.p; if (w.truce || p.st == P_DEAD) return;
    for (int i = 0; i < w.nTraps; i++) { const Trap& t = w.traps[i]; const float dx = t.x1 - t.x0, dz = t.z1 - t.z0, L = hyp(dx, dz); if (t.kind != TR_THREAD && hyp(p.x - (t.x0 + t.x1) * .5f, p.z - (t.z0 + t.z1) * .5f) > TRAP_FAR + L * .5f) continue; const int k = trapClock(t, w.wtick);
        switch (t.kind) {
        case TR_NEEDLES: if (k == 0) { const int n = std::max(1, (int)std::lround(L / (2 * NEEDLE_R)) + 1); for (int q = 0; q < n; q++) { const float u = n > 1 ? q / (float)(n - 1) : .5f; hazard(w, t.x0 + dx * u, t.z0 + dz * u, NEEDLE_R, TRAP_LEAD + (int)(t.v * q), H_NEEDLE, 99); } } break;
        case TR_ARROW: if (k == TRAP_LEAD) if (Shot* s = shoot(w, t.x0, t.z0, dx / L, dz / L, t.v, 0, 99)) { s->life = (int16_t)(L / t.v * HZ); emit(ev, EV_SHOOT, t.x0, t.z0, 99); } break;
        case TR_SHEARS: { if (k == TRAP_LEAD) emit(ev, EV_CLANG, (t.x0 + t.x1) * .5f, (t.z0 + t.z1) * .5f, 99); if (k < TRAP_LEAD || k >= TRAP_LEAD + SNIP_T) break; const float u = std::fmin(1.f, std::fmax(0.f, ((p.x - t.x0) * dx + (p.z - t.z0) * dz) / (L * L))), x = t.x0 + dx * u, z = t.z0 + dz * u; if (hyp(p.x - x, p.z - z) < SNIP_R + P_R * .5f) hurtPlayer(w, x, z, ev); break; }
        case TR_SPIT: case TR_BEAM: { if (k == TRAP_LEAD) emit(ev, t.kind == TR_SPIT ? EV_STRIKE : EV_SLAM, (t.x0 + t.x1) * .5f, (t.z0 + t.z1) * .5f, t.kind == TR_SPIT ? (int)K_LAMP : (int)H_FIRE); if (k < TRAP_LEAD || k >= TRAP_LEAD + (int)t.v) break; const float u = std::fmin(1.f, std::fmax(0.f, ((p.x - t.x0) * dx + (p.z - t.z0) * dz) / (L * L))), x = t.x0 + dx * u, z = t.z0 + dz * u; if (hyp(p.x - x, p.z - z) < BEAM_R + P_R * .5f) hurtPlayer(w, x, z, ev); break; }
        case TR_SPOOL: { const float u = spoolAt(t, k); if (u < 0 || u > 1) break; const float x = t.x0 + dx * u, z = t.z0 + dz * u; if (hyp(p.x - x, p.z - z) < SPOOL_R + P_R * .5f) hurtPlayer(w, x, z, ev, HEAVY); if (u + t.v / HZ / L > 1) emit(ev, EV_SLAM, x, z, H_DISC); break; }
        case TR_STRIDE: if (k % HOOF_BEAT == 0 && k + TRAP_LEAD <= t.every) { float x, z; hoofAt(t, k / HOOF_BEAT, x, z); hazard(w, x, z, HOOF_R, TRAP_LEAD, H_HOOF, 99); } break;
        case TR_BELT: { if (p.st == P_DASH || L <= 0) break; const float ux = dx / L, uz = dz / L, u = (p.x - t.x0) * ux + (p.z - t.z0) * uz, side = (p.x - t.x0) * uz - (p.z - t.z0) * ux; if (u < 0 || u > L || std::fabs(side) > BELT_R) break; p.x += ux * t.v / HZ; p.z += uz * t.v / HZ; keepIn(w.b, p.x, p.z, P_R); break; }
        case TR_THREAD: { Haz* hand = nullptr; for (Haz& h : w.h) if (h.on && h.kind == H_THREAD && h.from == THREAD_CLOCK) hand = &h; if (!hand) hazard(w, 0, 3.14159265f / t.every, t.v, t.every * THREAD_LONG - k, H_THREAD, THREAD_CLOCK); else if (hand->t <= t.every) hand->t = (int16_t)(hand->t + t.every * (THREAD_LONG - 1)); break; }   // a whole number of half turns: the same line
        default: break; } } }

namespace {
void royal(World& w, int i, std::vector<Ev>* ev) {
    Enemy& e = w.e[i]; const Tune& t = T[e.kind]; Player& p = w.p; e.t++; if (e.cd > 0) e.cd--; if (e.flash > 0) e.flash--; if (e.st == E_DEAD) { if (e.t > 80) e.on = 0; return; }
    if (w.truce) return; const float dx = p.x - e.x, dz = p.z - e.z, d = std::fmax(hyp(dx, dz), 1e-3f), ux = dx / d, uz = dz / d; const bool low = e.hp * 2 <= e.hpMax;
    if (p.st == P_DEAD) { if (e.st != E_IDLE && e.st != E_ENTER && !(e.atk && e.st == E_WIND)) { if (e.st != E_MOVE) set(e, E_MOVE); face(e, p.x, p.z); } return; }
    auto aims = [&](float lead) { begin(w, e, ev, p.x + p.hx * lead, p.z + p.hz * lead); };
    auto flies = [&](float far, float lead, int T1, float r) { float x = p.x + p.hx * lead, z = p.z + p.hz * lead; const float q = hyp(x - e.x, z - e.z); if (q > far) { x = e.x + (x - e.x) * far / q; z = e.z + (z - e.z) * far / q; } keepIn(w.b, x, z, E_R); e.atk = 1; e.ox = e.x; e.oz = e.z; begin(w, e, ev, x, z); hazard(w, x, z, r, T1, H_DISC, i); };
    switch (e.st) {
    case E_IDLE: face(e, p.x, p.z); return;
    case E_ENTER: face(e, p.x, p.z); if (e.t == 1) { e.ox = e.x; e.oz = e.z; } if (e.t > 40) { set(e, E_MOVE); e.cd = 20; e.tx = e.x; e.tz = e.z; } return;
    case E_HURT: if (e.t >= 24) { set(e, E_MOVE); e.cd = 12; } return;
    case E_STUN: if (e.t >= ROYAL_DAZED) { set(e, E_MOVE); e.cd = 30; } return;
    case E_MOVE: {
        if (e.kind == K_COWARD) {   // from one corner to another, always the one that is farthest from her
            const bool there = hyp(e.tx - e.x, e.tz - e.z) < FLEE_THERE || e.t > 150;
            if (e.t == 1 || there) { if (there && e.t > 8) { if (e.nth % (COWARD_THROWS + 1) < COWARD_THROWS) { e.nth++; e.atk = 0; aims(0); return; } }
                float best = -1; for (int k = 0; k < 4; k++) { float x = e.ox + (k & 1 ? FLEE_X : -FLEE_X), z = e.oz + (k & 2 ? FLEE_Z : -FLEE_Z) * (k & 1 ? 1 : .8f); keepIn(w.b, x, z, E_R); const float q = hyp(x - p.x, z - p.z) + .4f * hyp(x - e.x, z - e.z); if (hyp(x - e.x, z - e.z) > 1.5f && q > best) { best = q; e.tx = x; e.tz = z; } } }
            if (d < FLEES || hyp(e.tx - e.x, e.tz - e.z) > FLEE_THERE) { const float ax = e.tx - e.x, az = e.tz - e.z, a = std::fmax(hyp(ax, az), 1e-3f); face(e, e.tx, e.tz); go(w, e, ax / a, az / a, t.speed); }
            if (e.nth % (COWARD_THROWS + 1) == COWARD_THROWS && e.t > COWARD_RUNS) { e.nth++; e.atk = 1; set(e, E_RECOVER); emit(ev, EV_TRIP, e.x, e.z, e.kind); } return; }
        Enemy* other = nullptr; if ((e.kind == K_SPOUSE || e.kind == K_CONSORT) && (e.nth & 1)) for (Enemy& q : w.e) if (q.on && q.st != E_DEAD && q.st != E_ENTER && q.st != E_IDLE && q.kind == (e.kind == K_SPOUSE ? K_CONSORT : K_SPOUSE)) other = &q;
        if (other && e.cd <= 0) { const float ax = other->x - e.x, az = other->z - e.z, a = std::fmax(hyp(ax, az), 1e-3f); face(e, other->x, other->z); if (a > SQUABBLE) go(w, e, ax / a, az / a, t.speed * 1.25f); else { e.nth++; begin(w, e, ev, other->x, other->z); } return; }
        face(e, p.x, p.z); const float side = i & 1 ? 1.f : -1.f; bool ready = e.cd <= 0 && d < t.range && attackers(w) < MAX_ATTACKERS;
        const float want = e.kind == K_GLUT ? 4.6f : e.cd > 0 ? t.range * .95f : t.range * .72f; if (d > want + .3f) go(w, e, ux, uz, t.speed); else if (d < want - .7f) go(w, e, -ux, -uz, t.speed * .6f); go(w, e, uz * side, -ux * side, t.speed * (e.kind == K_WALTZ ? .75f : .35f)); face(e, p.x, p.z);
        for (Enemy& o : w.e) if (&o != &e && o.on && o.st != E_DEAD) { const float ax = e.x - o.x, az = e.z - o.z, a = hyp(ax, az); if (a < 1.2f && a > 1e-3f) { e.x += ax / a * .02f; e.z += az / a * .02f; } }
        if (e.kind == K_IRON) { const char next = IRON_DOES[e.nth % 5]; if (e.cd > 0) return; if (next == 's' || e.t > 170) { e.nth++; flies(IRON_FAR, IRON_LEAD, IRON_FLY, IRON_R); return; } if (ready) { e.nth++; e.atk = 0; e.x0 = 0; e.combo = (int16_t)(low ? 4 : 3); aims(IRON_LEAD * .5f); } return; }
        if (!ready) return; e.nth++; e.atk = 0; e.x0 = 0;
        if (e.kind == K_GLUT && e.nth % GLUT_NTH == 0) { flies(GLUT_HOP, 0, GLUT_WIND, GLUT_R); hazard(w, e.tx, e.tz, RING_FAR, GLUT_WIND + RING_T, H_RING, i); return; }
        if (e.kind == K_WALTZ) e.combo = WALTZ_BLOWS; aims(e.kind == K_GLUT ? 12.f : 0.f); return; }
    case E_WIND: { const int L = royalWind(e); if (e.atk && e.kind != K_COWARD) { const float u = std::fmin(1.f, std::fmax(0.f, (e.t - L * .35f) / (L * .65f))); e.x = e.ox + (e.tx - e.ox) * u; e.z = e.oz + (e.tz - e.oz) * u; }
        if (e.t < L) return; set(e, E_STRIKE); emit(ev, EV_STRIKE, e.x, e.z, e.kind);
        if (e.kind == K_GLUT && !e.atk) for (int k = -1; k <= 1; k++) { const float a = e.yaw + k * DISH_FAN; shoot(w, e.x + std::sin(a) * .6f, e.z + std::cos(a) * .6f, std::sin(a), std::cos(a), DISH_V, 5, i); }
        if (e.kind == K_COWARD) if (Shot* q = shoot(w, e.x + e.dx * .6f, e.z + e.dz * .6f, e.dx, e.dz, CROWN_V, 6, i)) q->life = CROWN_LIFE; return; }
    case E_STRIKE: if (!royalThrows(e)) { go(w, e, e.dx, e.dz, t.lunge / t.strike * HZ); lungeHits(w, e, i, t.width, ev); }
        if (e.t >= t.strike) { if (!e.atk && (e.kind == K_WALTZ || e.kind == K_IRON) && --e.combo > 0) { e.x0 = 1; aims(e.kind == K_IRON ? IRON_LEAD * .4f : 0); } else set(e, E_RECOVER); } return;
    default: if (e.fear) { e.fear = 0; set(e, E_MOVE); e.cd = RIPOSTE_CD; if (w.rage) answer(w, e, ev); return; } if (e.t >= royalOpen(e)) { set(e, E_MOVE); e.cd = (int16_t)(low ? t.cd * 2 / 3 : t.cd); e.tx = e.x; e.tz = e.z; } return; } }
}  // namespace
void strikeFoe(World& w, Enemy& e, int dmg, float x, float z, std::vector<Ev>* ev) { hurtEnemy(w, e, dmg, x, z, true, ev); }
void bombFoe(World& w, Enemy& e, float x, float z, std::vector<Ev>* ev) { stun(w, e, x, z, ev); }
void World::getUp(std::vector<Ev>* ev) {
    Enemy& x = e[fellE]; fellT = 0; if (!x.on || x.st == E_DEAD || truce) return; const bool two = x.kind == K_DOLLR || x.kind == K_DOLLB; for (Enemy& o : e) if (&o == &x || (two && o.on && (o.kind == K_DOLLR || o.kind == K_DOLLB))) { set(o, E_MOVE); o.cd = 30; face(o, p.x, p.z); } if (p.st == P_DEAD) return;
    if (two) startGrand(K_DOLLR, twinThird(*this)); else if (x.kind == K_DESIRIS) startGrand(K_DESIRIS); else if (x.kind == K_AMBLICO) startGrand(K_AMBLICO); else if (x.kind == K_MOCHI) startGrand(K_MOCHI); else if (x.kind == K_KING) startGrand(K_KING, x.hp * 2 <= x.hpMax); else if (x.kind == K_CAPT) { sol::breath(*this, ev); x.cdSide = BREATH_SOON; answer(*this, x, ev); } else if (x.kind == K_IRON) answer(*this, x, ev); }
void World::stepWorld(std::vector<Ev>* ev) {
    for (int i = 0; i < nStones; i++) if (stones[i].t && ++stones[i].t > stones[i].hold + STONE_SINKS + STONE_UNDER + STONE_RISES) stones[i].t = 0;   // it has come back
    if (bones && (!grand || truce)) wake(*this, ev);
    calmTick(*this); wtick++; for (Enemy& x : e) { if (x.wary > 0) x.wary--; } if (nTraps) trapStep(*this, ev); int dr = -1, db = -1; const bool still = grand && p.st != P_DEAD && !truce; if (still) grandStep(*this, ev);
    if (fellT > 0 && !still) { Enemy& x = e[fellE]; const bool two = x.kind == K_DOLLR || x.kind == K_DOLLB; for (Enemy& o : e) if (&o == &x || (two && o.on && (o.kind == K_DOLLR || o.kind == K_DOLLB))) { o.t++; if (o.flash > 0) o.flash--; } const int t0 = FELL_T - fellT; if (t0 < FELL_FLY) { x.x += fellX * FELL_FAR / FELL_FLY; x.z += fellZ * FELL_FAR / FELL_FLY; keepIn(b, x.x, x.z, E_R); } if (!--fellT) getUp(ev); }
    for (int i = 0; i < MAX_E && !still; i++) { Enemy& x = e[i]; if (!x.on || (fellT > 0 && i == fellE)) continue; if (x.kind == K_DOLLR) { dr = i; continue; } if (x.kind == K_DOLLB) { db = i; continue; } const bool his = hunts(*this, i); const Player she = p; if (his) { p = asTheCat(*this); decoy = 1; } if (x.kind == K_SPIROLO) spirolo(*this, i, ev); else if (x.kind == K_SEAM) seamstress(*this, i, ev); else if (x.friendly()) beside(*this, i, ev); else if (x.kind == K_DESIRIS) desiris(*this, i, ev); else if (x.kind == K_MAD) doctor(*this, i, ev); else if (x.kind == K_MOCHI) mochi(*this, i, ev); else if (x.kind == K_MAN) passerby(*this, x); else if (x.kind == K_BOAR) boar(*this, i, ev); else if (x.kind == K_BEAR) bear(*this, i, ev); else if (x.kind == K_MAW) maw(*this, i, ev); else if (x.kind == K_CAPT) captain(*this, i, ev); else if (x.kind == K_BONE) bone(*this, i, ev); else if (x.kind == K_MATCH) match(*this, i, ev); else if (x.kind == K_GRUB) grub(*this, i, ev); else if (x.kind == K_MITE) mite(*this, i, ev); else if (x.kind == K_LAMP) lamp(*this, i, ev); else if (x.kind == K_KITE) kite(*this, i, ev); else if (x.kind == K_NEEDLE) needle(*this, i, ev); else if (crowned(x.kind)) royal(*this, i, ev); else brain(*this, i, ev); if (ev && x.hidden && x.hp < x.hpMax && x.st == E_MOVE && wtick % 15 == (unsigned)(i * 5 % 15)) emit(ev, EV_STEP, x.x, x.z, i); if (x.kind == K_VEIL && x.st == E_WIND) x.combo = 1;   /* he has been seen: he fades, next time */ if (ev && x.kind == K_VEIL && x.st == E_MOVE && !truce && (wtick + i * 4) % VEIL_TRAILS == 0) emit(ev, EV_STEP, x.x, x.z, STRAY_TRAILS); if (his) { p = she; decoy = 0; } }
    poppet(*this, ev); if (fellT <= 0 && dr >= 0 && db >= 0) twins(*this, dr, db, ev);
    for (Echo& q : waits) if (q.on) { if (--q.t <= (q.on == 1 ? 0 : -CUT_T - 13)) { q.on = 0; continue; } for (int i = 0; q.on == 1 && i < MAX_E; i++) { Enemy& x = e[i]; if (!x.on || x.lie || x.st == E_DEAD || x.st == E_ENTER || x.nobody() || (x.st == E_HURT && !x.dazed()) || ((x.kind == K_SEAM || x.kind == K_SPIROLO) && x.st != E_STUN) || (x.kind == K_HIRI && foes() > 1) || hyp(x.x - q.x, x.z - q.z) > ECHO_R + girth(x)) continue; q.on = 2; q.t = 0; hurtEnemy(*this, x, p.has(GF_FORCE) ? FORCE_K : 1, q.x - std::sin(q.yaw) * CUT_FWD, q.z - std::cos(q.yaw) * CUT_FWD, false, ev, true, true); } }   // she struck where he was going to be
    for (Cut& k : c) if (k.on && k.foe) { k.t--; if (k.t == 0) { emit(ev, EV_LAND, k.x, k.z, 1); floored(*this, k.x, k.z, 0, AIRCUT_R, ev); } if (k.t <= 0 && k.t > -CUT_ACTIVE && !k.hit && hyp(p.x - k.x, p.z - k.z) < AIRCUT_R + P_R && hurtPlayer(*this, k.x, k.z, ev)) k.hit = 1; if (k.t < -22) k.on = 0; }
    for (Bomb& q : o) if (q.on) { if (--q.t == 0) { emit(ev, EV_BURST, q.x, q.z);
            for (int i = 0; i < MAX_E; i++) if (e[i].on && e[i].st != E_DEAD && apart(*this, e[i], q.x, q.z) < (e[i].kind == K_MAW && e[i].var ? MAW_SHY : p.blast() + girth(e[i]))) stun(*this, e[i], q.x, q.z, ev);
            if (ice) { bool near = false; for (Haz& g : h) if (g.on && g.kind == H_HOLE && hyp(g.x - q.x, g.z - q.z) < .8f) { near = true; if (g.t < 420) g.t = 420; } if (!near && hazard(*this, q.x, q.z, 1.15f, 600, H_HOLE, 99)) emit(ev, EV_HOLE, q.x, q.z); } }
        if (q.t < -26) q.on = 0; }
    for (Shot& q : s) if (q.on) { q.x += q.vx; q.z += q.vz; if (--q.life <= 0) { q.on = 0; continue; } if (q.kind == 6 && q.life == CROWN_LIFE - CROWN_TURNS) { q.vx = -q.vx; q.vz = -q.vz; } if (q.kind == 3) { for (Enemy& x : e) if (x.on && x.kind == K_MAD && x.st != E_DEAD && hyp(x.x - q.x, x.z - q.z) < WALKER_R) { emit(ev, EV_SPAR, q.x, q.z, 1); q.on = 0; break; } if (q.on && b.round > 0 && hyp(q.x, q.z) > b.round + 1) q.on = 0; continue; }   // for him alone; it does not wound him
        float r = q.kind ? .34f : .32f; if (hyp(p.x - q.x, p.z - q.z) < r + P_R) { bool h2 = p.st == P_DASH; if (hurtPlayer(*this, q.x - q.vx * 9, q.z - q.vz * 9, ev) || !h2) { q.on = 0; continue; } }
            if (!q.kind) for (int i = 0; i < MAX_E; i++) if (i != q.from && e[i].on && !e[i].lie && e[i].st != E_DEAD && hyp(e[i].x - q.x, e[i].z - q.z) < E_R + .15f) { hurtEnemy(*this, e[i], 1, q.x - q.vx * 9, q.z - q.vz * 9, true, ev); q.on = 0; break; }
            if (q.kind == 4) for (int i = 0; i < MAX_E; i++) if (i != q.from && e[i].on && e[i].kind == K_MATCH && !e[i].fear && e[i].st != E_DEAD && hyp(e[i].x - q.x, e[i].z - q.z) < E_R + .2f) { hurtEnemy(*this, e[i], 1, q.x - q.vx * 9, q.z - q.vz * 9, true, ev); q.on = 0; break; }
            for (int i = 0; q.on && i < b.n; i++) if (!b.solids[i].low && hyp(q.x - b.solids[i].x, q.z - b.solids[i].z) < b.solids[i].r) q.on = 0; if (b.nl ? laneDist(b.lanes, b.nl, q.x, q.z) > 2 : b.round > 0 ? hyp(q.x, q.z) > b.round + 2 : (q.x < b.x0 - 2 || q.x > b.x1 + 2 || q.z < b.z0 - 2 || q.z > b.z1 + 2)) q.on = 0; }
    for (Haz& q : h) if (q.on) { q.t--; if (q.from == FROM_CAT && q.kind == H_FIRE) { catFire(*this, q, ev); continue; } if (q.kind == H_THREAD) { threadRests(*this, q); if (q.t <= 0 || (q.from < MAX_E && (!e[q.from].on || e[q.from].st == E_DEAD))) { q.on = 0; continue; } if (threadLive(q, q.t)) { const bool his = q.from < MAX_E && e[q.from].kind == K_MOCHI; const float kx = p.x - (his ? knotX : 0), kz = p.z - (his ? knotZ : 0); float a = threadAngle(q), off = kx * std::cos(a) - kz * std::sin(a); if (std::fabs(off) < THREAD_R + P_R * .8f && ((q.from < MAX_E && !his) || hyp(kx, kz) < q.r + (his ? P_R : 0))) hurtPlayer(*this, p.x - std::cos(a) * off, p.z + std::sin(a) * off, ev); } continue; }
        if (q.kind == H_EMBER) { if (q.t <= 0) { q.on = 0; continue; } if (hyp(p.x - q.x, p.z - q.z) < q.r + P_R * .35f) hurtPlayer(*this, q.x, q.z, ev); for (Enemy& x : e) if (x.on && x.kind == K_MATCH && !x.fear && x.st != E_DEAD && x.st != E_IDLE && hyp(x.x - q.x, x.z - q.z) < q.r) hurtEnemy(*this, x, 1, q.x, q.z, true, ev); continue; }
        if (q.kind == H_FROST) { if (q.t < -FROST_T) { q.on = 0; continue; } if (q.t <= 0) for (Enemy& x : e) if (x.on && !x.lie && !x.nobody() && x.kind != K_BONE /* they have nothing left to be cold with */ && x.st != E_DEAD && x.st != E_STUN && !(x.kind == K_MAD && x.evade > 0 && x.x0 != 1) /* he steps over it, unless he was driven there */ && hyp(x.x - q.x, x.z - q.z) < q.r + (x.kind == K_MAD ? FEET_R : 0)) { x.st = E_STUN; x.t = 0; if (x.kind != K_MAD) x.evade = 0; x.x0 = 0; q.on = 0; emit(ev, EV_TRIP, x.x, x.z, x.kind); break; } continue; }
        if (q.kind == H_HOLE) { if (q.t <= 0) q.on = 0; else if (ice && p.st != P_DASH && hyp(p.x - q.x, p.z - q.z) < FALL_R) hurtPlayer(*this, q.x, q.z, ev); continue; }
        if (q.kind == H_RING && icy(*this, q)) { const float R = ringAt(q), was = ringAt(q, q.t + 1.f); if (q.t <= 0 || truce || (R < 0 && (e[q.from].st != E_WIND || e[q.from].atk != ANSWERS))) { q.on = 0; continue; } if (R < 0) continue; if (std::fabs(hyp(p.x - q.x, p.z - q.z) - R) < RING_W + P_R * .5f) freeze(*this, WAVE_HOLDS, false, ev);
            for (Enemy& x : e) if (x.on && x.kind == K_MAD && x.st != E_DEAD && x.st != E_STUN) { const float d = hyp(x.x - q.x, x.z - q.z); if (d <= R && d > was) { x.cd = (int16_t)(std::max<int>(x.cd, 0) + RATTLED); emit(ev, EV_SPAR, x.x, x.z, 2); } } continue; }
        if (q.kind == H_RING) { const float R = ringAt(q); if (q.t <= 0 || truce || (R < 0 && (q.from >= MAX_E || !e[q.from].on || (e[q.from].st != E_WIND && e[q.from].kind != K_MAD)))) { q.on = 0; continue; } if (R > 0 && std::fabs(hyp(p.x - q.x, p.z - q.z) - R) < RING_W + P_R * .5f) hurtPlayer(*this, q.x, q.z, ev); if (R > 0) floored(*this, q.x, q.z, R, RING_W * .5f, ev); continue; }
        if (q.from < MAX_E && (q.kind == H_DISC || q.kind == H_FIST) && q.t > 0 && (!e[q.from].on || (e[q.from].kind == K_BEAR ? e[q.from].st == E_STUN || e[q.from].st == E_IDLE || e[q.from].st == E_DEAD : e[q.from].kind == K_MAD ? e[q.from].st == E_DEAD : e[q.from].st != E_WIND && e[q.from].st != E_STRIKE))) { q.on = 0; continue; }     // the blow was interrupted (the cracks the bear makes still open while she catches her breath)
        if (q.kind == H_ICE) { if (q.t == 0) { const bool big = q.r > ICE_R; emit(ev, EV_SLAM, q.x, q.z, big ? H_ICE + 100 : H_ICE); if (hyp(p.x - q.x, p.z - q.z) < q.r + P_R * .5f) { freeze(*this, iceHolds(*this, big), big, ev); if (big && grand == K_DESIRIS && !slapT && p.held()) slapT = 1; } } if (q.t < -26) q.on = 0; continue; }
        if (q.kind == H_PUSH) { if (q.t == 0) { emit(ev, EV_SLAM, q.x, q.z, q.kind); float fx = q.x, fz = q.z; for (const Enemy& c : e) if (c.on && c.kind == K_MOCHI && !c.carried() && c.st != E_DEAD) { fx = c.x; fz = c.z; }   /* everybody believes that it is Darius: but one always falls AWAY FROM THE CAT (the user's idea), and nobody says so */ if (hyp(p.x - q.x, p.z - q.z) < q.r + P_R * .5f) throwPlayer(*this, fx, fz, ev); } if (q.t < -26) q.on = 0; continue; }
        if (q.kind == H_FIST) { if (q.t == 0) emit(ev, EV_SLAM, q.x, q.z, q.kind); if (q.t <= 0 && q.t > -FIST_ACTIVE && hyp(p.x - q.x, p.z - q.z) < q.r + P_R * .5f) hurtPlayer(*this, q.x, q.z, ev, q.r > FIST_R && q.from < MAX_E ? HEAVY : 1); if (q.t < -26) q.on = 0; continue; }
        if (q.t == 0) { emit(ev, EV_SLAM, q.x, q.z, q.kind); if (grand != K_MAD) floored(*this, q.x, q.z, 0, q.r - E_R * .5f, ev); if (hyp(p.x - q.x, p.z - q.z) < q.r + P_R * .5f) q.kind == H_PAW || q.kind == H_HOOF ? throwPlayer(*this, q.x, q.z, ev) : hurtPlayer(*this, q.x, q.z, ev, q.kind == H_HAND || q.kind == H_NEEDLE || q.kind == H_SPIKE || q.kind == H_FLASK || q.kind == H_FIRE ? 1 : HEAVY); if (q.kind != H_HAND) for (int i = 0; i < MAX_E; i++) if (i != q.from && e[i].on && !e[i].lie && e[i].kind != K_HIRI && e[i].kind != K_HELPER && e[i].st != E_DEAD && hyp(e[i].x - q.x, e[i].z - q.z) < q.r + .2f) hurtEnemy(*this, e[i], 2, q.x, q.z, true, ev); }
        if (q.t < -26) q.on = 0; }
    // The Bridge: two giants play with whoever crosses.
    if (chase && !truce && p.st != P_DEAD) { chaseT--; if (!p.pinned) chaseZ -= (chase == 2 ? CHASE_RUN : chase == 4 ? LAST_RUN : HANDS_RUN) / HZ;
        if (chaseT <= 0 && chase == 3) { const float z = p.z + p.hz * 62; if (claps % 2 == 0) for (int q = -1; q <= 1; q += 2) hazard(*this, q * CLAP_X, z, CLAP_SIDE, 72, H_HAND, 99); else hazard(*this, 0, z, CLAP_MID, 72, H_HAND, 98 + claps / 2 % 2); claps++; chaseT = (int16_t)(CLAP_EVERY + (claps % CLAPS ? 0 : CLAP_REST)); }
        if (chaseT <= 0 && (chase == 1 || chase == 4)) { static const float side[6] = {0, -1.1f, 1.1f, 0, 1.3f, -1.3f}; int k = (int)(rnd() * 6) % 6; float lead = p.hz * 62; hazard(*this, k % 3 == 0 ? p.x : side[k], p.z + lead, 1.45f, 72, H_HAND, 99); if (rnd() < .38f) hazard(*this, -side[k] * 1.1f, p.z + lead - 3.2f, 1.45f, 92, H_HAND, 99); chaseT = (int16_t)(54 + rnd() * 28); } if (p.z > chaseZ + .2f) { p.inv = 0; if (p.st == P_DASH) p.st = P_FREE; hurtPlayer(*this, p.x, p.z + 1, ev); p.inv = 40; p.vz = -9.f / HZ; } }
}

// A bomb goes to where somebody will be when it bursts: the nearest ghost she faces.
void throwBomb(World& w, std::vector<Ev>* ev) {
    Bomb* b = nullptr; for (Bomb& k : w.o) if (!k.on) { b = &k; break; } if (!b) return; Player& p = w.p;
    World f = w; f.p.sight = 0; for (int k = 0; k < HORIZON; k++) f.stepWorld(nullptr); float tx, tz; aimBomb(w, f, tx, tz); *b = Bomb(); b->on = 1; b->x0 = p.x; b->z0 = p.z; b->x = tx; b->z = tz; b->t = HORIZON; p.bombCd = (int16_t)((p.sight ? BOMB_CD_SIGHT : BOMB_CD) / (p.has(GF_VOLLEY) ? VOLLEY_K : 1)); if (p.sight) p.meter -= p.has(GF_LONG) ? SIGHT_CUT * LONG_CUT : SIGHT_CUT;
    float ax = tx - p.x, az = tz - p.z, a = hyp(ax, az); if (a > .1f) { p.dx = ax / a; p.dz = az / a; p.yaw = std::atan2(ax, az); } p.st = P_STRIKE; p.t = 0; p.swing ^= 1; p.combo = 0; emit(ev, EV_THROW, tx, tz); }

// Clare's own blade keeps her time, not the world's: in the Sight it is quick among slow things.
void swings(World& w, std::vector<Ev>* ev) {
    for (Cut& k : w.c) if (k.on && !k.foe) { k.t--; if (k.t == 0) emit(ev, EV_LAND, k.x, k.z, 0); if (k.t <= 0 && k.t > -CUT_ACTIVE) { float cx = k.x + std::sin(k.yaw) * cutFwd(w.p), cz = k.z + std::cos(k.yaw) * cutFwd(w.p);
            for (int i = 0; i < MAX_E; i++) { Enemy& e = w.e[i]; if (e.on && e.st != E_DEAD && !e.carried() && !(k.hit & (1u << i)) && apart(w, e, cx, cz) < cutR(w.p) + girth(e)) { if (e.friendly()) continue; if (e.kind == K_MAN) { recoil(w, e, ev); continue; } if (e.kind == K_HIRI && w.foes() > 1) { vanish(w, e, ev); continue; } /* a cut wasted on her is a miss */ k.hit |= 1u << i; hurtEnemy(w, e, ((k.first > 1 ? FIRST_MORE : k.first ? FIRST_K : 1) + (k.sharp ? 1 : 0)) * (w.p.has(GF_FORCE) ? FORCE_K : 1), k.x, k.z, false, ev, k.sharp || k.first); } }
        }
        if (k.t == -CUT_ACTIVE && !k.hit && w.p.has(GF_ECHO) && w.foes()) { Echo* o = &w.waits[0]; for (Echo& q : w.waits) if (q.on != 1) { o = &q; break; } else if (q.t < o->t) o = &q; *o = Echo(); o->on = 1; o->t = ECHO_T; o->x = k.x + std::sin(k.yaw) * cutFwd(w.p); o->z = k.z + std::cos(k.yaw) * cutFwd(w.p); o->yaw = k.yaw; }   // nobody there yet: the blow waits
        else if (k.t == -CUT_ACTIVE && !k.hit && !w.ice && w.canDash && !w.p.sight) provoke(w, 1);   // a miss is an opening
        if (k.t == -CUT_ACTIVE && !k.hit) for (Enemy& e : w.e) if (e.on && e.kind == K_MOCHI && !e.var && hyp(e.x - k.x, e.z - k.z) < CAT_NEAR) e.fear = (int16_t)std::max<int>(e.fear, SCARE_T);   // that one was for him, and he heard it
        if (k.t < -14) k.on = 0; } }

// A chair with wheels is what turns, on the spot; whoever pushes it walks round behind it (the user: "faut tourner autour de la chaise, pas autour de Clare"). It only rolls the way it faces.
const float WHEEL_TURN = .105f, WHEEL_EASE = .22f, WHEEL_R = .34f;   // radians a tick, at most; how gently the last of a turn is made
void wheels(World& w, float mx, float mz, float sp) {
    Player& p = w.p; const float m = hyp(mx, mz); float yaw = std::atan2(p.dx, p.dz), go = 0; const float cx = p.x + p.dx * w.chair, cz = p.z + p.dz * w.chair;
    if (m > .1f) { const float off = std::remainder(std::atan2(mx, mz) - yaw, 2 * PI), most = WHEEL_TURN * std::fmin(1.f, m * 1.5f); yaw += std::fmax(-most, std::fmin(most, off * WHEEL_EASE)); go = std::fmax(0.f, std::cos(off)) * m * sp; }
    const float was = p.vx * p.dx + p.vz * p.dz, v = was + (go - was) * .28f; p.dx = std::sin(yaw); p.dz = std::cos(yaw); p.yaw = yaw; p.vx = p.dx * v; p.vz = p.dz * v; p.x = cx - p.dx * w.chair + p.vx; p.z = cz - p.dz * w.chair + p.vz;
    for (int i = 0; i < w.b.n; i++) if (const Solid& s = w.b.solids[i]; !s.low) { const float ax = p.x + p.dx * w.chair - s.x, az = p.z + p.dz * w.chair - s.z, a = hyp(ax, az), out = s.r + WHEEL_R; if (a < out && a > .01f) { const float k = out / a - 1; p.x += ax * k; p.z += az * k; } } }   // its wheels go through nothing, and she stops with it
void World::step(const Input& in, std::vector<Ev>* ev) {
    if (in.strike || in.dash || in.bomb || hyp(in.mx, in.mz) > .1f) calm = 0;
    tick++; if (breath > 0 && !(row && catHides()) && !--breath) row = 0; if (p.inv > 0) p.inv--; if (p.dashCd > 0) p.dashCd--; if (p.bombCd > 0) p.bombCd--; if (in.bomb && canBomb && p.bombCd <= 0 && (p.st == P_FREE || p.st == P_STRIKE)) throwBomb(*this, ev); if (p.slipT > 0) p.slipT--; if (p.edge > 0) p.edge--; if (p.comboT > 0 && --p.comboT == 0) p.combo = 0; if (p.buffer > 0) p.buffer--; p.t++;
    float ox = p.x, oz = p.z; float m = hyp(in.mx, in.mz); float mx = m > .01f ? in.mx / std::fmax(1.f, m) : 0, mz = m > .01f ? in.mz / std::fmax(1.f, m) : 0; if (in.strike && canStrike) p.buffer = 9;
    if (!sightOk || p.st == P_DEAD || (!(foes() && anyUp(*this)) && !p.sight)) gem = 0; /* only where there is somebody to fight */ else if (!p.sight) { if (gem && hyp(p.x - gemX, p.z - gemZ) > GEM_LOST) gem = 0;   /* left behind on the road: it comes back beside her */ if (!gem && p.meter >= 1) dropGem(*this); if (gem && p.st != P_HURT && hyp(p.x - gemX, p.z - gemZ) < GEM_R) { gem = 0; p.sight = 1; emit(ev, EV_SIGHT_ON, p.x, p.z); } }
    if (p.sight) { p.meter -= 1.f / (SIGHT_SECS * (p.has(GF_LONG) ? LONG_K : 1) * HZ); if (p.meter <= 0 || p.st == P_DEAD) { p.sight = 0; p.meter = 0; emit(ev, EV_SIGHT_OFF, p.x, p.z); } }
    if (p.tug > 0) p.tug--; if (p.wish > 0) p.wish--;
    auto dash = [&] { if ((!in.dash && !p.wish) || !canDash || p.dashCd > (p.has(GF_AGAIN) ? DASH_CD : 0)) return false; p.hasty = p.dashCd > 0; p.wish = 0; p.st = P_DASH; p.t = 0; p.dashCd = DASH_T + DASH_CD; if (m > .1f) { p.dx = mx / std::fmax(m, .001f) * (m > 1 ? m : 1); p.dz = mz / std::fmax(m, .001f) * (m > 1 ? m : 1); float q = hyp(p.dx, p.dz); p.dx /= q; p.dz /= q; } p.yaw = std::atan2(p.dx, p.dz); takeOff(*this); emit(ev, EV_DASH, p.x, p.z); return true; };
    switch (p.st) {
    case P_FREE: { float sp = P_SPEED * (p.has(GF_STRIDE) && !p.lvl ? STRIDE_K : 1)   /* not up on a table: she would be over the edge in a fifth of a second */
        * (peace ? PEACE_WALK : p.sight ? (p.has(GF_QUICK) ? 1 : SIGHT_WALK) : !chase && foes() == 0 ? TRAVEL : 1); float hole = 1; for (Haz& q : h) if (q.on && q.kind == H_HOLE && hyp(p.x - q.x, p.z - q.z) < q.r) hole = .45f; if (chair > 0) { wheels(*this, mx, mz, sp); break; } p.vx += (mx * sp * hole - p.vx) * .28f; p.vz += (mz * sp * hole - p.vz) * .28f; p.x += p.vx; p.z += p.vz; if (m > .1f) { p.dx = mx / hyp(mx, mz); p.dz = mz / hyp(mx, mz); p.yaw = std::atan2(p.dx, p.dz); } if (dash()) break;
        if (p.buffer > 0) { p.buffer = 0; p.st = P_STRIKE; p.t = 0; p.swing ^= 1; p.combo = (int16_t)(p.combo >= COMBO ? 1 : p.combo + 1); p.comboT = COMBO_T; if (p.sight) { p.meter -= p.has(GF_LONG) ? SIGHT_CUT * LONG_CUT : SIGHT_CUT; p.combo = 1; } float yaw = std::atan2(p.dx, p.dz); /* turn to whoever is near, best in front */ float best = 9; for (const Enemy& x : e) if (x.on && x.st != E_DEAD && !x.nobody() && !x.beyond() && !(x.unseen() && x.st != E_RECOVER)) { float ax = x.x - p.x, az = x.z - p.z, a = hyp(ax, az); if (a > (p.has(GF_ECHO) ? LEAN_ECHO : LEAN) * (p.has(GF_REACH) ? REACH_K : 1)) continue;   /* a blow that is to wait goes where she faces */
             float dt = a > .05f ? (ax * p.dx + az * p.dz) / a : 1; float score = a - dt * 1.2f; if (dt < -.3f && a > 1.8f) continue; if (score < best) { best = score; if (a > .05f) yaw = std::atan2(ax, az); } } p.yaw = yaw; p.dx = std::sin(yaw); p.dz = std::cos(yaw); if (Cut* k = cutAt(*this, p.x, p.z, yaw, 0)) { k->side = p.swing; k->sharp = p.edge > 0; p.edge = 0; k->first = p.drawn ? 0 : p.has(GF_FIRST) || p.rested ? 2 : 1; if (k->first) emit(ev, EV_DRAW, p.x, p.z, k->first); p.drawn = 1; p.rested = 0; } emit(ev, EV_SWING, p.x, p.z, p.swing); } break; }
    case P_STRIKE: p.vx = mx * P_SPEED * .35f + p.dx * (p.t < 5 ? .035f : 0); p.vz = mz * P_SPEED * .35f + p.dz * (p.t < 5 ? .035f : 0); p.x += p.vx; p.z += p.vz; if (dash()) break; if (p.t >= (p.combo >= COMBO ? FINISH_T : SWING_T)) p.st = P_FREE; break;
    case P_DASH: { float k = DASH_SPEED * p.leap * (grand == K_DOLLR && grandVar == SKIPS ? SKIP_HOP : 1) * (p.t <= DASH_FULL ? 1.f : .55f); p.vx = p.dx * k; p.vz = p.dz * k; p.x += p.vx; p.z += p.vz; if (p.t >= DASH_T) { p.st = P_FREE; p.vx *= .4f; p.vz *= .4f; } break; }
    case P_HURT: p.x += p.vx; p.z += p.vz; { const float k = p.fell ? FALL_K : .86f; p.vx *= k; p.vz *= k; } if (p.t >= (p.fell ? FALL_T + p.pinned : HURT_T)) { p.st = P_FREE; p.fell = p.pinned = 0; } break;
    case P_DEAD: p.x += p.vx; p.z += p.vz; p.vx *= .86f; p.vz *= .86f; break;
    case P_ICE: p.vx = p.vz = 0; if (in.strike || in.dash || in.bomb) { p.tug = TUG_T; p.tries = in.dash ? 2 : in.bomb ? 3 : 1; if (in.dash) p.wish = TUG_T; emit(ev, EV_TUG, p.x, p.z, p.tries); } else if (m > .1f && p.tug < 3) { if (!p.tug) emit(ev, EV_TUG, p.x, p.z, 0); p.tug = 3; p.tries = 0; } if (p.t >= p.iced) { p.st = P_FREE; p.tug = 0; emit(ev, EV_THAW, p.x, p.z); } break; }
    if (p.st != P_DASH) for (const Enemy& x : e) if (x.on && (giant(x.kind) || (x.kind == K_MAD && !x.aloft())) && x.st != E_DEAD) { const float ax = p.x - x.x, az = p.z - x.z, a = hyp(ax, az), m = girth(x) * BOAR_IN + P_R; if (a < m && a > 1e-3f) { p.x = x.x + ax / a * m; p.z = x.z + az / a * m; } }   // nobody walks through that
    spare(*this, p.x, p.z, P_R); if (p.st != P_DASH || !p.air) { p.air = 0; if (!foothold(*this, ev)) keepIn(b, p.x, p.z, P_R, true, true); } if (nDecks) deckHold(*this); p.hx += ((p.x - ox) - p.hx) * .06f; p.hz += ((p.z - oz) - p.hz) * .06f;
    if (p.has(GF_SHEATH) && p.drawn && foes() && anyUp(*this) && p.st == P_FREE && m < .1f && !in.strike && !in.bomb) { if (++p.still >= STILL_T) { p.still = 0; p.drawn = 0; p.rested = 1; emit(ev, EV_SHEATHE, p.x, p.z, 1); } } else p.still = 0;
    swings(*this, ev); if (worldTicks()) stepWorld(ev); if (cat.on) catStep(*this, paws, ev);
}

bool aimBomb(const World& w, const World& f, float& tx, float& tz) {
    const Player& p = w.p; tx = p.x + p.dx * 2.4f; tz = p.z + p.dz * 2.4f; float best = 99;
    for (int i = 0; i < MAX_E; i++) { const Enemy& x = f.e[i]; if (!x.on || !w.e[i].on || x.st == E_DEAD || x.swings() || x.beyond() || x.nobody() || w.e[i].unseen() || (x.kind == K_SPIROLO && x.st != E_STUN)) continue; float ax = x.x - p.x, az = x.z - p.z, a = hyp(ax, az); if (a > BOMB_FAR) continue; float dt = a > .05f ? (ax * p.dx + az * p.dz) / a : 1, score = a - dt * 3.f; if (score < best) { best = score; tx = x.x; tz = x.z; } }
    for (const Haz& q : w.h) if (q.on && q.kind == H_FIST && q.t > 0) { float ax = q.x - p.x, az = q.z - p.z, a = hyp(ax, az), dt = a > .05f ? (ax * p.dx + az * p.dz) / a : 1, score = a - dt * 3.f - 2; if (a < BOMB_FAR && score < best) { best = score; tx = q.x; tz = q.z; } }   // whoever strikes there will still be there when it bursts
    keepIn(w.b, tx, tz, E_R, false); return best < 99; }
int deckAt(const World& w, float x, float z, int most) { int h = 0; for (int i = 0; i < w.nDecks; i++) if (w.decks[i].h <= most && w.decks[i].h > h && hyp(x - w.decks[i].x, z - w.decks[i].z) < w.decks[i].r) h = w.decks[i].h; return h; }
float World::storey() const { if (p.st != P_DASH || p.lvlTo < 0) return p.lvl * STOREY; const float u = std::fmin(1.f, p.t / (float)DASH_T); return (p.lvl + (p.lvlTo - p.lvl) * u * u * (3 - 2 * u)) * STOREY; }
float Player::height() const { if (st != P_DASH) return 0; const float u = t / (float)DASH_T; return u < 1 ? LEAP_H * 4 * u * (1 - u) : 0; }
int stoneClock(const Stone& s, uint32_t wtick) { if (!s.every) return s.t ? s.t : -1; const int64_t k = ((int64_t)wtick - s.at) % s.every; return (int)(k < 0 ? k + s.every : k); }
float stoneDown(const Stone& s, float k) { if (k < s.hold) return 0; const float up = s.every ? s.every - STONE_RISES : s.hold + STONE_SINKS + STONE_UNDER; if (k > up) { const float u = std::fmin(1.f, (k - up) / STONE_RISES); return 1 - u * u * (3 - 2 * u); } const float u = std::fmin(1.f, (k - s.hold) / STONE_SINKS); return u * u; }
bool bears(const Stone& s, uint32_t wtick) { const int k = stoneClock(s, wtick); return k < s.hold + STONE_GRACE || (s.every && k > s.every - STONE_RISES / 3); }
void standIn(const Bounds& b, float& x, float& z) { keepIn(b, x, z, P_R); }
bool icy(const World& w, const Haz& h) { return h.kind == H_RING && h.from < MAX_E && w.e[h.from].on && w.e[h.from].kind == K_DESIRIS; }
float ringAt(const Haz&, float t) { return t > RING_T ? -1.f : RING_FROM + (RING_T - t) * RING_SPEED / HZ; }
// The rope of light: it passes under everybody at the same moment, faster and faster. Where one stands changes nothing: one leaps.
const int SKIP_AT[SKIP_N] = {150, 234, 318, 394, 466, 530, 590, 640};
float skipTurn(float t) { if (t < SKIP_AT[0]) return 6.28318f * std::fmax(-.5f, (t - SKIP_AT[0]) / (float)(SKIP_AT[1] - SKIP_AT[0])); for (int i = 1; i < SKIP_N; i++) if (t < SKIP_AT[i]) return 6.28318f * (t - SKIP_AT[i - 1]) / (float)(SKIP_AT[i] - SKIP_AT[i - 1]); return 6.28318f * std::fmin(.5f, (t - SKIP_AT[SKIP_N - 1]) / 60.f); }
int skipNext(int t) { for (int q : SKIP_AT) if (q >= t) return q - t; return 999; }
float threadAngle(const Haz& h, float t) { if (h.from == THREAD_CLOCK) return h.x - h.z * t; float u = t > THREAD_TURN ? 0.f : 1.f - t / (float)THREAD_TURN; return h.x + h.z * 3.14159f * u; }
LieWave lieWave(int t) { for (int k = 0; k < LIE_WAVES; k++) { const int len = LIE_SHOW + (LIARS - 1) * LIE_GAPS[k] + LIE_FLY + LIE_AFTER; if (t < len) return {k, t, LIE_GAPS[k], len}; t -= len; } return {-1, 0, 1, 1}; }
LieBody lieBody(const World& w, int i, int gap) { const float a = w.lieA + i * 6.28318f / LIARS; LieBody b; b.x = w.lieCX + std::sin(a) * LIE_RING; b.z = w.lieCZ + std::cos(a) * LIE_RING; b.dx = w.lieX - b.x; b.dz = w.lieZ - b.z; const float d = std::fmax(.1f, hyp(b.dx, b.dz)); b.dx /= d; b.dz /= d; b.at = LIE_SHOW + i * 3 % LIARS * gap; b.real = i == w.lieTrue; return b; }
float royalHeight(const Enemy& e, float t) { if (!e.atk || e.st != E_WIND || (e.kind != K_GLUT && e.kind != K_IRON)) return 0; const float L = (float)royalWind(e), u = std::fmin(1.f, std::fmax(0.f, (t - L * .35f) / (L * .65f))); return (e.kind == K_IRON ? 2.6f : 1.25f) * 4 * u * (1 - u); }   // the long gallery
float whirlAt(const Enemy& e, float t) { return e.yaw + PI + 2 * PI * WHIRL_TURNS * t / WHIRL_T; }   // it starts behind him
float flightAt(float t) { const float u = std::fmin(1.f, std::fmax(0.f, (t - CAPT_UP) / (CAPT_FLY - CAPT_UP))); return u * u * ((SWING_BACK + 1) * u - SWING_BACK); }
// The user: "des fois c'est bloqué, des fois ça touche". What hurtEnemy decides about a plain cut, said in one place for the picture (guard.cpp).
bool stopsCuts(const Enemy& e) { return e.on && !e.lie && !e.friendly() && !e.nobody() && e.st != E_DEAD && (e.kind == K_DOLLR || e.kind == K_DOLLB || e.kind == K_DESIRIS || e.kind == K_AMBLICO || e.kind == K_KING || e.kind == K_CAPT || e.kind == K_IRON || e.kind == K_MAD || e.kind == K_SEAM || giant(e.kind)); }
void train(Enemy& e, int drill) { e.var = (uint8_t)drill; if (drill > 1 && (e.kind == K_GUARD || e.kind == K_LANCER || e.kind == K_BRUTE)) e.hp = e.hpMax = (int16_t)(e.hpMax + DRILLED_LIFE); }   // never a parry: they only last longer, and nothing stops their blow
bool guarded(int k) { return k == K_MOCHI || k == K_DOLLR || k == K_DOLLB || k == K_DESIRIS || k == K_AMBLICO || k == K_KING || k == K_CAPT || k == K_SEAM || k == K_IRON; }
float opening(const World& w, const Enemy& e) {
    if (!stopsCuts(e) || w.grand || w.truce || e.aloft() || e.st == E_IDLE || e.st == E_ENTER) return 0; const float edge = w.p.edge / (float)EDGE_T; if (e.pricks()) return std::fmax(.05f, w.pinT / (float)PIN_WARN);
    float left = 0; if (e.st == E_STUN || (e.st == E_RECOVER && e.kind != K_SEAM) || (e.st == E_HURT && (guarded(e.kind) ? e.dazed() : !giant(e.kind)))) { const int len = e.st == E_HURT ? 22 : (e.kind == K_DOLLR || e.kind == K_DOLLB) && e.st == E_STUN ? CLASH_STUN : phaseLen(e); left = e.dazed() ? -e.t / (float)DAZE_GREAT : 1 - e.t / (float)std::max(1, len); left = std::fmin(1.f, std::fmax(.05f, left)); }
    if (e.kind != K_SEAM) left = std::fmax(left, edge); return left; }
int phaseLen(const Enemy& e) { const Tune& t = tuneOf(e); if (crowned(e.kind)) return e.st == E_WIND ? royalWind(e) : e.st == E_STRIKE ? t.strike : e.st == E_RECOVER ? royalOpen(e) : e.st == E_STUN ? ROYAL_DAZED : 26; if (e.fork && e.st == E_WIND) return FORK_WIND; if (e.ropes()) return e.st == E_WIND ? ROPE_TAUT : ROPE_T * ROPE_TURNS; if (e.kind == K_MATCH && e.fear > 0 && (e.st == E_WIND || e.st == E_RECOVER)) return e.st == E_WIND ? LIT_WIND : LIT_REST; if (e.kind == K_LAMP && e.st == E_WIND && e.combo) return PUFF_AGAIN; if (e.kind == K_SEAM) return e.st == E_WIND ? SEAM_WIND[e.var] : e.st == E_STUN ? SEAM_OPEN[e.var] : e.st == E_STRIKE ? t.strike : 26; if (e.kind == K_MAW) return e.st == E_WIND ? mawWind(e) : e.st == E_STRIKE ? (e.atk ? 10 : t.strike) : e.st == E_STUN ? MAW_DAZED : e.st == E_RECOVER ? (e.evade ? MAW_TIRED : t.recover) : 26; if (e.kind == K_BEAR) return e.st == E_WIND ? bearWind(e) : e.st == E_STRIKE ? (e.atk == 1 ? exhale(e) : t.strike) : e.st == E_STUN ? BEAR_DAZED : e.st == E_RECOVER ? t.recover : 26; if (e.kind == K_CAPT) return e.st == E_WIND ? captWind(e) : e.st == E_STRIKE ? (e.atk == 1 ? 5 : e.atk ? WHIRL_T : t.strike) : e.st == E_STUN ? CAPT_TANGLED : e.st == E_RECOVER ? captOpen(e) : 26; if (e.kind == K_BOAR) return e.st == E_WIND ? (e.atk ? TUSK_WIND : e.var ? BOAR_AGAIN : t.wind) : e.st == E_STRIKE ? (e.atk ? TUSK_T : t.strike) : e.st == E_STUN ? BOAR_DAZED : e.st == E_RECOVER ? t.recover : 26; switch (e.st) { case E_WIND: if (soldier(e.kind) && e.atk) return SECOND_WIND; return e.kind == K_SPIROLO ? spiroWind(e) : t.wind; case E_STRIKE: return e.arc ? ARC_T : t.strike; case E_RECOVER: return t.recover; default: return 26; } }

// Sidestep what will hurt, dash if it is too late to walk, else go and cut the nearest future.
Input botPlay(World& w, const Vision& v) {
 Input in; if (!v.n) return in; const World& f=v.at[0]; Player&p=w.p; float ax=0,az=0; bool danger=false; int soon=99;
 { auto bent=[&](float x,float z,int*when){ bool hit=false; for(const Blow&b:v.blows) if((b.kind&32)&&b.in<=HORIZON){ const float dx=x-b.x,dz=z-b.z,s=std::sin(b.yaw),c=std::cos(b.yaw),al=dx*s+dz*c; if(al>-.4f&&al<b.len+.4f&&std::fabs(dx*c-dz*s)<b.r+P_R+.2f){ hit=true; if(when&&b.in<*when) *when=b.in; } } return hit; };
   if(bent(p.x,p.z,&soon)){ danger=true; for(float r=.3f;r<4&&!ax&&!az;r+=.3f) for(int k=0;k<16;k++){ const float a=k*.3927f,x=p.x+std::sin(a)*r,z=p.z+std::cos(a)*r; float qx=x,qz=z; keepIn(w.b,qx,qz,P_R); if(qx!=x||qz!=z||bent(x,z,nullptr)) continue; ax=std::sin(a)*2; az=std::cos(a)*2; break; } } }   /* a bend: the nearest place that it does not cross */
 for(auto&b:v.blows){ if((b.kind&40)||!(b.kind&7)||b.in>HORIZON) continue; float dx=p.x-b.x,dz=p.z-b.z,s=std::sin(b.yaw),c=std::cos(b.yaw); float al=dx*s+dz*c, si=dx*c-dz*s; if(al>-.6f&&al<b.len+.6f&&std::fabs(si)<b.r+.75f){ float k=si>=0?1:-1; ax+=c*k*2; az+=-s*k*2; danger=true; if(b.in<soon)soon=b.in; } }
 for(auto&h:w.h) if(h.on&&h.kind==H_THREAD&&h.t>0){ Haz q=h; for(int k=1;k<=10&&q.t>1;k++){ q.t--; if(!threadLive(q,q.t)) continue; const float kx=p.x-w.knotX,kz=p.z-w.knotZ; float a=threadAngle(q), off=kx*std::cos(a)-kz*std::sin(a); if(std::fabs(off)<THREAD_R+P_R+.1f){ a=threadAngle(h); off=kx*std::cos(a)-kz*std::sin(a); float g=off>0?-1.f:1.f; in.mx=std::cos(a)*g; in.mz=-std::sin(a)*g; in.dash=true; return in; } } }
 if(w.grand==K_DOLLR&&w.grandVar==SKIPS){ const int n=skipNext(w.grandT); if(n<=6) in.dash=true; return in; }
 for(const Enemy&e:w.e) if(e.on&&e.kind==K_DOLLR&&e.ropes()){ const Enemy*o=nullptr; for(const Enemy&q:w.e) if(q.on&&q.kind==K_DOLLB) o=&q; if(!o) break; const float nx=-e.tz,nz=e.tx,ac=(p.x-e.x)*nx+(p.z-e.z)*nz; if(e.st==E_WIND){ if(std::fabs(ac)<1.f){ const float s=ac>0?1.f:-1.f; in.mx=nx*s; in.mz=nz*s; return in; } break; }
  for(int k=1;k<=6;k++){ const float ph=ropeTurn(e.t+k); if(ROPE_RAD*(1-std::cos(ph))<ROPE_LOW&&std::fabs(ac-ROPE_RAD*std::sin(ph))<ROPE_W+P_R+.12f){ in.mx=-nx; in.mz=-nz; in.dash=true; return in; } } }   /* against the way it comes */
 for(const Enemy&e:w.e) if(e.on&&e.kind==K_CAPT&&e.st==E_STRIKE&&e.atk==2){ const float dx=p.x-e.x,dz=p.z-e.z; if(hyp(dx,dz)<CHAIN_L+.5f) for(int k=1;k<=7&&e.t+k<=WHIRL_T;k++){ const float a=whirlAt(e,e.t+k), al=dx*std::sin(a)+dz*std::cos(a), off=dx*std::cos(a)-dz*std::sin(a); if(al>0&&std::fabs(off)<CHAIN_W+P_R+.1f){ in.mx=-std::cos(a); in.mz=std::sin(a); in.dash=true; return in; } } }   /* over the chain, against its way */
 for(auto&h:w.h) if(h.on&&h.kind==H_RING){ const float R=ringAt(h),dx=p.x-h.x,dz=p.z-h.z,d=hyp(dx,dz); if(R>0&&d>R-.2f&&(d-R-RING_W-P_R)*HZ/RING_SPEED<5&&d>.1f){ in.mx=-dx/d; in.mz=-dz/d; in.dash=true; return in; } }
 for(auto&h:w.h) if(h.on&&h.kind==H_EMBER){ const float dx=p.x-h.x,dz=p.z-h.z,d=hyp(dx,dz); if(d<h.r+P_R*.35f+.16f){ ax+=dx/std::fmax(d,.05f); az+=dz/std::fmax(d,.05f); danger=true; soon=std::min(soon,8); } }
 for(auto&h:w.h) if(h.on&&h.t>0&&h.kind!=H_THREAD&&h.kind!=H_FROST&&h.kind!=H_RING&&h.kind!=H_EMBER){ float dx=p.x-h.x,dz=p.z-h.z,d=hyp(dx,dz); if(h.kind==H_ICE&&h.r<=ICE_R){ if(d<h.r+.2f&&h.t<5&&!p.dashCd&&p.st==P_FREE){ danger=true; if(h.t<soon)soon=h.t; } continue; }   /* the small ones only hold her for a while */ if(h.kind==H_HOLE){ if(d<1.05f&&d>.01f){ ax+=dx/d*1.5f;az+=dz/d*1.5f;danger=true; } continue; } if(d<h.r+.7f){ if(d<.05f){dx=1;d=1;} ax+=dx/d*2;az+=dz/d*2;danger=true; if(h.t<soon)soon=h.t; } }
 for(const Enemy&e:w.e) if(e.on&&e.kind==K_LAMP&&e.st==E_STRIKE&&inJet(e.x,e.z,e.yaw,JET_L+.3f,p.x,p.z,JET_R+P_R+.25f)){ const float s=std::sin(e.yaw),c=std::cos(e.yaw),k=(p.x-e.x)*c-(p.z-e.z)*s>=0?1.f:-1.f; ax+=c*k*2; az-=s*k*2; danger=true; soon=std::min(soon,6); }
 for(auto&s:w.s) if(s.on){ float dx=p.x-s.x,dz=p.z-s.z,sp=hyp(s.vx,s.vz); float al=(dx*s.vx+dz*s.vz)/sp, si=(dx*s.vz-dz*s.vx)/sp; if(al>0&&al<5&&std::fabs(si)<.9f){ float k=si>=0?1:-1; ax+=s.vz/sp*k*2; az+=-s.vx/sp*k*2; danger=true; if(al/sp<soon)soon=(int)(al/sp); } }
 for(auto&c:w.c) if(c.on&&c.foe&&c.t>0){ float dx=p.x-c.x,dz=p.z-c.z,d=hyp(dx,dz); if(d<1.7f){ if(d<.05f){dx=1;d=1;} ax+=dx/d*2;az+=dz/d*2;danger=true; if(c.t<soon)soon=c.t; } }
 if(w.grand==K_HIRI&&w.grandVar){ int first=9999; for(auto&h:w.h) if(h.on&&h.kind==H_FIST&&h.t>0&&h.t<first) first=h.t; auto hit=[&](float x,float z){ for(auto&h:w.h) if(h.on&&h.kind==H_FIST&&((h.t>0&&h.t<=first+6)||(h.t<=0&&h.t>-FIST_ACTIVE))&&hyp(x-h.x,z-h.z)<h.r+P_R*.5f+.2f) return true; return false; };
  Input go; if(first==9999||!hit(p.x,p.z)) return go; for(float r=.25f;r<4.5f;r+=.25f) for(int k=0;k<32;k++){ float a=k*.19635f,x=p.x+std::sin(a)*r,z=p.z+std::cos(a)*r,qx=x,qz=z; keepIn(w.b,qx,qz,P_R); if(qx!=x||qz!=z||hit(x,z)) continue; go.mx=std::sin(a);go.mz=std::cos(a); go.dash=r>P_SPEED*first; return go; } return go; }
 if(w.chase==3){ int first=999; for(auto&h:w.h) if(h.on&&h.kind==H_HAND&&h.t>-3&&h.t<first) first=h.t; if(first<999){ auto hit=[&](float x,float z){ for(auto&h:w.h) if(h.on&&h.kind==H_HAND&&h.t<=first+3&&h.t>-3&&hyp(x-h.x,z-h.z)<h.r+P_R*.5f+.15f) return true; return false; };
  const float far=P_SPEED*std::max(first,2); float best=99,gx=0,gz=0; for(float x=-1.95f;x<2;x+=.15f) for(float z=0;z<=4.5f;z+=.3f){ const float d=hyp(x-p.x,z); if(d>far+.05f||hit(x,p.z-z)) continue; const float cost=-z+.3f*std::fabs(x-p.x); if(cost<best){ best=cost; gx=x-p.x; gz=-z; } }
  if(best<99){ const float d=hyp(gx,gz); if(d>.06f){ in.mx=gx/d; in.mz=gz/d; } } else { in.mz=-1; in.dash=true; } return in; } }   /* the clapping game: the farthest place ahead that is free when the hands come down */
 if(w.canBomb&&w.ice&&p.bombCd<=0&&(p.st==P_FREE||p.st==P_STRIKE)&&!p.sight) for(const Enemy&e:w.e) if(e.on&&e.kind==K_SPIROLO&&e.var&&e.st==E_WIND&&!e.atk&&spiroWind(e)-e.t>HORIZON+9){ const float dx=e.x-p.x,dz=e.z-p.z,d=std::fmax(.1f,hyp(dx,dz)); if(p.dx*dx/d+p.dz*dz/d>.99f) in.bomb=true; else { in.mx=dx/d*.2f; in.mz=dz/d*.2f; } return in; }   /* he has chosen his line: now */
 float bd=99,bx=0,bz=0; bool open=false; (void)f; for(const auto&e:w.e) if(e.on&&!e.lie&&!e.nobody()&&!e.beyond()&&e.st!=E_DEAD&&!(e.unseen()&&e.st!=E_RECOVER)&&!(e.kind==K_HIRI&&w.foes()>1)){ float d=hyp(e.x-p.x,e.z-p.z); if(e.kind==K_SPIROLO&&e.st!=E_STUN) d+=20; if(e.pricks()) d-=9; if(d<bd){bd=d;bx=e.x-p.x;bz=e.z-p.z;open=!(((giant(e.kind)&&e.st!=E_HURT))&&!p.edge&&!e.pricks()&&e.st!=E_STUN&&e.st!=E_RECOVER); if(e.kind==K_MOCHI) open=!w.sheltered(e)&&(e.st!=E_HURT||e.dazed());} }
 const Enemy* man=nullptr; bool cover=false; for(const auto&e:w.e) if(e.on){ if(e.kind==K_MAN) man=&e; else if(e.kind==K_MOCHI) cover=w.sheltered(e); }
 if(man&&!danger){ const float dx=p.x-man->x,dz=p.z-man->z,d=hyp(dx,dz); if(d<PUSH_R+.3f&&(cover||d<CIRCLE_R)&&d>.05f){ in.mx=dx/d; in.mz=dz/d; return in; } if(cover) return in; }   /* she waits for him to come out of the circle */
 for(int i=0;i<MAX_E;i++) if(w.e[i].on&&w.e[i].kind==K_SEAM&&w.e[i].st!=E_DEAD){ World g=w; g.p.st=P_FREE; g.p.inv=9999; g.p.hp=PLAYER_HP; int at=-1; float lx=w.e[i].dx,lz=w.e[i].dz; for(int k=0;k<=320&&at<0;k++){ if(k) g.stepWorld(nullptr); if(g.e[i].st==E_STRIKE){lx=g.e[i].dx;lz=g.e[i].dz;} if(g.e[i].st==E_STUN){at=k;bx=g.e[i].x;bz=g.e[i].z;} }   // where her heart will next open
  { const float sx=w.e[i].x-p.x,sz=w.e[i].z-p.z,sd=std::fmax(.1f,hyp(sx,sz)); if(!danger&&at&&p.st==P_FREE&&sd<1.8f){ in.mx=sx/sd*.3f;in.mz=sz/sd*.3f;in.strike=true; return in; } }   /* her brass feels a cut now and then */
  if(at<0) break; float side=lz*bx-lx*bz>0?-1.f:1.f; float gx=bx-lx*.2f+lz*side*1.75f,gz=bz-lz*.2f-lx*side*1.75f;   /* beside her last seam, towards the middle */ bx-=p.x;bz-=p.z; float d=hyp(bx,bz); if(danger&&soon<14) break; if(at==HORIZON&&w.canBomb&&p.bombCd<=0&&d<BOMB_FAR-.3f){ in.bomb=true; return in; } if(at==0&&d<2.1f){ in.mx=bx/d*.3f;in.mz=bz/d*.3f;in.strike=true; return in; } if(danger) break; float qx=gx-p.x,qz=gz-p.z,qd=hyp(qx,qz); if(qd>.25f){in.mx=qx/qd;in.mz=qz/qd;} return in; }
 for(int i=0;i<MAX_E;i++) if(w.e[i].on&&w.e[i].kind==K_SEAM) bd=99;
 for(const Enemy&e:w.e) if(e.on&&e.kind==K_MAD&&e.st!=E_STUN&&e.st!=E_DEAD&&!p.edge&&!w.help){ if(danger) break; const Haz* c=nullptr; for(const Haz&h:w.h) if(h.on&&h.kind==H_FROST&&hyp(h.x-e.x,h.z-e.z)<MAD_LEAP+1.5f) c=&h; float dx=p.x-e.x,dz=p.z-e.z,d=std::fmax(.1f,hyp(dx,dz)),gx=dx/d,gz=dz/d;   /* the Doctor: as soon as his machine sits, and from the other side of the frost if there is any; or a bomb */
  if(c){ gx=e.x-c->x; gz=e.z-c->z; const float q=std::fmax(.1f,hyp(gx,gz)); gx/=q; gz/=q; if(c->t<0&&d<1.9f&&(dx*gx+dz*gz)/d>.94f){ in.mx=-dx/d; in.mz=-dz/d; in.strike=true; return in; } } if(!c&&!e.aloft()&&d<2.f&&p.st==P_FREE){ in.mx=-dx/d*.3f; in.mz=-dz/d*.3f; in.strike=true; return in; } const float far=c?1.4f:e.aloft()?2.9f:1.3f,tx=e.x+gx*far-p.x,tz=e.z+gz*far-p.z,q=hyp(tx,tz); if(q>.3f){ in.mx=tx/q; in.mz=tz/q; } for(const Enemy&g:f.e) if(!c&&g.on&&g.kind==K_MAD&&w.canBomb&&p.bombCd<=0&&p.st==P_FREE&&!p.sight&&hyp(g.x-p.x,g.z-p.z)<BOMB_FAR-.4f) in.bomb=true; return in; }
 if(!danger&&w.canBomb&&p.bombCd<=0&&p.st==P_FREE&&!p.sight) for(int i=0;i<MAX_E;i++){ const Enemy&g=f.e[i]; if(g.on&&!(f.sheltered(g)&&g.wary>0)&&!g.lie&&!g.beyond()&&!g.nobody()&&g.st!=E_DEAD&&!w.e[i].unseen()&&!(g.kind==K_HIRI&&f.foes()>1)&&(g.kind==K_SPIROLO?!w.e[i].var&&w.wtick%50==0:hyp(g.x-p.x,g.z-p.z)<BOMB_FAR-.4f)){ in.bomb=true; break; } }
 if(w.canBomb&&p.bombCd<=0&&p.st==P_FREE&&!p.sight) for(const Haz&h:w.h) if(h.on&&h.kind==H_FIST&&h.t>0&&hyp(h.x-p.x,h.z-p.z)<BOMB_FAR) in.bomb=true;
 if(danger){ in.mx=ax;in.mz=az; if(soon<9) in.dash=true; }
 else if(bd<90){ if(bd>20){ in.mx=-p.x;in.mz=-p.z; } else if(bd>1.7f){in.mx=bx/bd;in.mz=bz/bd;} else if(open&&p.st==P_FREE&&(p.combo<COMBO-1||p.edge)){ in.mx=bx/std::fmax(bd,.01f)*.3f;in.mz=bz/std::fmax(bd,.01f)*.3f; in.strike=true; } }
 if(!in.dash&&!in.strike&&p.st==P_FREE&&w.b.n){ const float m=hyp(in.mx,in.mz); if(m>.1f) for(int i=0;i<w.b.n;i++) if(w.b.solids[i].low&&hyp(w.b.solids[i].x-p.x-in.mx/m*.7f,w.b.solids[i].z-p.z-in.mz/m*.7f)<w.b.solids[i].r+.35f){ in.dash=true; break; } }   /* a trunk between them: she leaps */
 if(!in.dash&&p.st==P_FREE&&!p.dashCd){ const float m=hyp(in.mx,in.mz); if(m>.1f) for(const Haz&h:w.h) if(h.on&&h.kind==H_EMBER&&hyp(h.x-p.x-in.mx/m*.45f,h.z-p.z-in.mz/m*.45f)<h.r+.18f){ in.dash=true; break; } }   /* flames across her way */
 return in; }

Input mashPlay(World& w) {
    Input in; float bd = 99; for (const Enemy& e : w.e) if (e.on && e.st != E_DEAD && !e.unseen()) { float dx = e.x - w.p.x, dz = e.z - w.p.z, d = hyp(dx, dz); if (d < bd) { bd = d; in.mx = dx / std::fmax(d, .01f); in.mz = dz / std::fmax(d, .01f); } }
    in.strike = w.tick % 9 == 0; return in; }

static const Tune& t0(const Enemy& e) { return tuneOf(e); }
void foresee(const World& now, Vision& o, bool deep) {
    o.n = 0; o.blows.clear(); World f = now; f.p.sight = 0; static const int marks[2][4] = {{HORIZON, 0, 0, 0}, {HORIZON / 3, HORIZON * 2 / 3, HORIZON, HORIZON * 3 / 2}}; const int sees = now.last ? LAST_SEES : HORIZON; o.far = sees; int want = deep ? 4 : 1, far = now.p.has(GF_EYE) ? sees * EYE_K : sees, last = std::max(far, deep ? sees * 3 / 2 : sees);
    for (int k = 1; k <= last; k++) { uint8_t was[MAX_E]; for (int i = 0; i < MAX_E; i++) was[i] = f.e[i].st; f.p.hp = PLAYER_HP; f.p.st = P_FREE; f.p.inv = 9999; f.stepWorld(nullptr);
        if (k <= far) for (int i = 0; i < MAX_E; i++) { const Enemy& e = f.e[i]; if (e.on && !e.friendly() && was[i] == E_WIND && e.st == E_STRIKE && !e.ropes() && e.kind != K_BONE && e.kind != K_NEEDLE && e.kind != K_BRUTE && e.kind != K_HIRI && e.kind != K_HELPER && e.kind != K_MAD && e.kind != K_MOCHI && e.kind != K_BEAR && !(crowned(e.kind) && royalThrows(e)) && !((e.kind == K_BOAR || e.kind == K_CAPT || e.kind == K_MAW) && e.atk)) { if (e.kind == K_MAW) { o.blows.push_back({e.x, e.z, t0(e).width, e.yaw, k, 1, MAW_BITE + MAW_R, i}); continue; } if (e.kind == K_BOAR) { o.blows.push_back({e.x, e.z, t0(e).width, e.yaw, k, 1, boarRun(f, e) + BOAR_R, i}); continue; } if (e.kind == K_DESIRIS) { int n = e.atk || f.grand ? -1 : fanOf(e); for (int q = -n; q <= n; q++) o.blows.push_back({e.x, e.z, .20f, e.yaw + q * FAN, k, 1, 9.f, i}); continue; } if (e.arc) { float x = e.x, z = e.z; const float step = ARC_L / ARC_BITS; for (int q = 0; q < ARC_BITS; q++) { const float a = arcAt(e.yaw, e.arc, (q + .5f) / ARC_BITS); o.blows.push_back({x, z, T[e.kind].width, a, k + q * ARC_T / ARC_BITS, 33, step + (q == ARC_BITS - 1 ? .6f : .1f), i}); x += std::sin(a) * step; z += std::cos(a) * step; } continue; }
            if (e.kind == K_KITE) { float L = kiteDives(e), from = 0; for (float u = L; u > 0; u -= .3f) { float x = e.x + e.dx * u, z = e.z + e.dz * u; const float x0 = x, z0 = z; keepIn(f.b, x, z, 0, false); if (hyp(x - x0, z - z0) > .05f && u < L - .5f) { from = u; break; } } o.blows.push_back({e.x + e.dx * from, e.z + e.dz * from, t0(e).width, e.yaw, k, 1, L - from + .6f, i}); continue; }   // the line begins where the ground does
            const Tune& t = tuneOf(e); float L = e.ranked() ? 15.f : e.kind == K_ARCHER ? 11.f : e.kind == K_MATCH && !e.fear ? 10.f : e.kind == K_LAMP ? JET_L : e.kind == K_SPIROLO ? 13.f : (e.kind == K_DOLLR || e.kind == K_DOLLB) ? 5.9f : t.lunge + .6f; o.blows.push_back({e.x, e.z, e.kind == K_ARCHER ? .22f : e.kind == K_MATCH && !e.fear ? .28f : t.width, e.yaw, k, (uint8_t)(1 + (e.lie ? 8 : 0) + (e.kind == K_SEAM ? 16 : 0)), L, i}); if (now.e[i].fork == 1 && now.e[i].st == E_WIND) { Blow& one = o.blows.back(); one.kind |= 64; one.yaw = e.arcYaw - FORK_A; for (int q = 0; q < 2; q++) { Blow b = o.blows.back(); b.yaw += FORK_A; o.blows.push_back(b); } } } }
        if (k <= far) for (int i = 0; i < MAX_E; i++) { const Enemy& e = f.e[i]; if (!e.on || e.kind != K_BEAR || e.atk != 1 || e.st != E_STRIKE || e.t % VOLLEY_GAP || (was[i] == E_STRIKE && k > VOLLEY_GAP)) continue;   // the next fan she breathes, and that one only
            const int n = e.t / VOLLEY_GAP + 1, most = n & 1 ? DYE_SIDE : DYE_SIDE - 1; for (int q = -most - (n & 1 ? 0 : 1); q <= most; q++) { const float a = e.yaw + (q + (n & 1 ? 0 : .5f)) * DYE_FAN; o.blows.push_back({e.x + std::sin(a) * BEAR_R, e.z + std::cos(a) * BEAR_R, T[K_BEAR].width, a, k, 1, 9.f, i}); } }
        if (far > sees && k <= far) for (int i = 0; i < MAX_HAZ; i++) { const Haz& q = f.h[i]; if (!q.on || q.t || q.kind == H_THREAD || q.kind == H_HOLE || q.kind == H_FROST || q.kind == H_RING || q.kind == H_BLADE || (now.h[i].on && now.h[i].kind == q.kind && now.h[i].t == k)) continue; o.blows.push_back({q.x, q.z, q.r, 0, k, 0, 0, q.from < MAX_E ? q.from : -1}); }   // the second sight: circles that nobody has drawn yet
        if (k == 1) for (int i = 0; i < MAX_E; i++) { const Enemy& e = now.e[i]; if (e.on && e.kind == K_SPIROLO && e.st == E_WIND && spiroWind(e) - e.t > far) o.blows.push_back({e.x, e.z, T[K_SPIROLO].width, e.yaw, far, 1, SPI_SEES, i}); }   // he has chosen, long before he goes
        if (k == 1) for (int i = 0; i < MAX_E; i++) { const Enemy& e = f.e[i]; if (e.on && e.kind == K_BOAR && e.st == E_STRIKE && !e.atk && was[i] == E_STRIKE) o.blows.push_back({e.x, e.z, t0(e).width, e.yaw, 1, 1, boarRun(f, e) + BOAR_R, i}); }   // it is still coming
        if (k == 1) for (int i = 0; i < MAX_E; i++) { const Enemy& e = f.e[i]; if (e.on && e.kind == K_MAW && e.st == E_STRIKE && !e.atk && was[i] == E_STRIKE) o.blows.push_back({e.x, e.z, t0(e).width, e.yaw, 1, 1, MAW_BITE * (1 - e.t / (float)t0(e).strike) + MAW_R, i}); }
        if (o.n < want && k == marks[deep][o.n] * sees / HORIZON) { o.when[o.n] = k; o.at[o.n++] = f; } }
}
}  // namespace sol
