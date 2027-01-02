// places.cpp — the Director off the main road: gates, rules, puzzles and games.
//
// Commands (src/levels/solstice/world.txt; the last ones also serve in story.txt):
//   place NAME THEME TITLE       begins a place; its lines run when Clare walks in
//   room x0 z0 x1 z1             a rectangle of it, x0 < x1, z0 < z1
//   path x0 z0 x1 z1 r           a ribbon of ground       prop KIND x z [yaw size]   (kinds: PROPS in regions.cpp)
//   build                        sews what the lines above describe
//   gate x z yaw PLACE : TITLE   a slit in the cloth; yaw: which way one comes out. PLACE "back": the main road
//                                +VAR : the `explore` ends, and VAR is 1 (the mill of chapter 9)
//   thread NAME x z              a loose end to pick up, once
//   when talk NAME | near x z r  ... end     what happens then. Conditions before "when" are read at that moment
//   let VAR N    add VAR N       remembered for good, from one game to the next
//   bell NAME x z pitch          melody VAR BELL BELL...   strike them in this order (the Sight plays it): VAR = 1
//   slab x z                     slabs VAR    all pressed at once, by Clare or by a bomb: VAR = 1
//   crack VAR x z                a mended wall; a bomb undoes it: VAR = 1
//   rock VAR x z [1]             the same, a heap of fallen stones (1: across a way that goes from left to right) (the other machines of the old tombs: top of tombs.cpp)
//   curtain x0 z0 x1 z1          threads that only a leap goes through
//   seam VAR x0 z0 x1 z1         a way sewn shut with thick thread: SEAM_CUTS strokes of the sword undo it: VAR = 1
//   item sword|bomb x z          what she has not got yet: hers once she has walked to it (var found_sword, found_bomb)
//   way x z                      a way out of that room that nobody points out: she leaves with nothing, and the next three things are others
//   gift x z [1]                 an object on its stand ({strike} takes it; 1: only to be looked at): one of the things Clare may become (GIFT_TEXT), drawn by chance among those
//                                she is not yet. She takes one by walking into it, the others come undone, and the next `explore` ends
//   leap log|rip|wire x0 z0 x1 z1   a fallen trunk, a hole in the cloth, a taut thread: only a leap goes over (in story.txt: just after `set`)
//   leap dye x0 z0 x1 z1         the same, a gutter of dye          river VAR x0 z0 x1 z1   twice as wide: nobody leaps over it; it runs dry once VAR = 1
//   bloom x z [size]             a flower that follows Clare with its head (and turns its back to what is going to hurt her)
//   ring R                       a fight inside a circle about the origin, until the next explore
//   roam NAME r speed            size NAME k      lift NAME y      noshadow NAME      fly NAME x0 z0 x1 z1 y seconds [turn N K] (walks by once in N rounds, the Kth: the others are for other people) or [once [VIAX VIAZ y1]] (with these: on a curve, drawn by that point, and leaning into it)
//   course x z x z ...           the way of a race
//   game race NAME speed | rope N | statues NAME | targets N seconds      then VAR won is 1 or 0
//   arcade moths|roofs|claw|ice   a machine of the arcade, played for good (arcade.cpp); then `won` and `points`; `waited`: the seconds Deborah has spent behind her
//   telly   the television of the hifi shop, from near: somebody plays this very game (relay.cpp). remark WHEN [face] EN | FR: what he says; chatter WHEN EN | FR: what is written to him; asideme, asideher WHEN [face>the other's] EN | FR: what the two of them say
//   murmur SECONDS [face] EN | FR   what Deborah says meanwhile, once she has waited so long
//   reel S                       (place party) the film on the wall is at that second
//   heckle NAME WHO : EN | FR    (place party) what somebody says when she stands in front of the film: each in turn, and again
//   dummy x z dx dz reach speed  a straw man on a rail (before game targets); he is stood up again when he falls
//   explore [Z [X | secret]]     Clare walks where she likes (until she is north of Z; X: where the arch stands). secret: nothing says that the way goes on there
//   explore at X Z YAW [secret]  the same, but the way on is an arch at (X, Z), wherever that is
//   item NAME EN | FR            something that they can carry in the other world (bag.cpp): its name; its picture is arc_NAME
//   about NAME EN | FR           what Clare thinks of it, when she looks at it in the bag
//   meal NAME ... end            it can be eaten, from the bag; what is said then, wherever they are
//   take NAME                    they carry it from now on
//   go PLACE                     somewhere else, with no door to open (they have slept)      named EN | FR   another title for this place, this time
//   ?var==n                      a condition: exactly n
//   stay VAR                     the next `explore` does not end before VAR is set: nothing is shut, somebody calls her back (the clinic: the lady at the till)
//   onward TITLE                 what is written on the next of those arches
//   trap KIND x0 z0 x1 z1 every at [v]   a machine that strikes in its own time (sim.h, TrapKind; dungeon.cpp): needles|arrow|shears|spool|thread; ticks
//   rest x z                     a knot of her father's blue thread: whoever dies comes back to the last one she has touched
// A place may also be written inside story.txt: `explore Z` then leads on, and `allow` after `build` says what she already has.
// Any line may begin with conditions: ?var  !var  ?var>=n
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <queue>
#include "director.h"
#include "modern.h"
#include "regions.h"
#include "sprite_index.h"
#include "waits.h"
using namespace st;
namespace sol {
namespace {
const float BOT_MOVED = .5f, BOT_SQUARE = 1.6f; const int BOT_STILL = 20;   // the test visitor has not moved this far in so many of her turns: she leaps the low thing nearer than BOT_SQUARE straight on
const int BOT_WEDGED = 150, BOT_BACKS = 50;   // ticks
const float BOT_ASIDE = 1.25f;                // the test visitor stands this far behind whoever she wants to talk to, when two people are side by side
const float DT = 1.f / HZ;
const float TALK_R = 2.1f, GATE_R = .85f, GATE_OUT = 1.7f, PICK_R = 1.0f, BELL_R = 2.1f, SLAB_R = 1.15f, CRACK_R = 1.05f, CRACK_BLAST = 2.9f, CURTAIN_STEP = .42f, CURTAIN_R = .26f;
const float DOOR_CREAK = .55f, DOOR_BELL = .30f, DOOR_SEEN = 5.5f;   // the other world: the bell of a shop, and from how far its name is told
const float TRAVEL_T = .55f;                  // the cloth is unpicked, then the next place is sewn
const char* const GIFT_TEXT[GIFTS][6] = {   // name, what it does in one line, and what the Haberdasher says of it
    {"THE LONG STRIDE", "LE GRAND PAS", "You walk twice as fast", "Tu marches deux fois plus vite",
        "They have walked your road already. Faster than you did.", "Elles ont déjà fait ta route. Plus vite que toi."},
    {"THE HARE", "LE LIÈVRE", "You leap much farther", "Tu bondis beaucoup plus loin",
        "A hare wore them. It never looked down.", "Un lièvre les portait. Il ne regardait jamais en bas."},
    {"THE FLEA", "LA PUCE", "You leap again without waiting", "Tu bondis à nouveau sans attendre",
        "They do not like the ground. Do not let them rest.", "Elles n'aiment pas le sol. Ne les laisse pas se reposer."},
    {"THE LONG BLADE", "LA LONGUE LAME", "Your sword reaches much farther", "Ton épée touche bien plus loin",
        "Keep your distance. It will do the rest.", "Garde tes distances. Elle fera le reste."},
    {"THE HEAVY HAND", "LA MAIN LOURDE", "Your sword hits twice as hard", "Ton épée frappe deux fois plus fort",
        "It weighs nothing, until it comes down.", "Elle ne pèse rien. Sauf quand elle tombe."},
    {"THE GREAT NOISE", "LE GRAND FRACAS", "Your bombs burst much wider", "Tes bombes éclatent bien plus large",
        "Cover your ears. I speak from experience.", "Bouche-toi les oreilles. Je parle d'expérience."},
    {"FULL POCKETS", "LES POCHES PLEINES", "Bombs, twice as often", "Des bombes, deux fois plus souvent",
        "I sewed the pockets myself. They have no bottom.", "J'ai cousu les poches moi-même. Elles n'ont pas de fond."},
    {"THE CLOCK HAND", "L'AIGUILLE", "Strike a ghost: the blow waits for him there (half as hard)", "Frappe un fantôme : le coup l'attend là (à moitié de sa force)",
        "It came off my clock. It always ran ahead.", "Elle vient de mon horloge. Elle a toujours avancé."},
    {"THREE KNOTS", "LES TROIS NŒUDS", "Three more lives", "Trois vies de plus",
        "Three knots. You will take longer to come undone.", "Trois nœuds. Tu mettras plus de temps à te défaire."},
    {"THICK CLOTH", "LE DRAP ÉPAIS", "Once hurt, you are safe for twice as long", "Blessée, tu es à l'abri deux fois plus longtemps",
        "The first blow goes in. The next one does not.", "Le premier coup passe. Pas le suivant."},
    {"THE SLOW THREAD", "LE FIL LENT", "The slowed world lasts twice as long", "Le monde ralenti dure deux fois plus",
        "Pull it gently. The world has plenty of time.", "Tire doucement. Le monde a tout son temps."},
    {"THE BLUE THREAD", "LE FIL BLEU", "The blue ball comes twice as fast", "La pelote bleue vient deux fois plus vite",
        "This one looks for you. I have to tie it down.", "Celui-ci te cherche. Je suis obligée de l'attacher."},
    {"THE SECOND SIGHT", "LA SECONDE VUE", "You see blows two seconds ahead", "Tu vois les coups deux secondes avant",
        "That is the one I began with.", "C'est par celui-là que j'ai commencé."},
    {"QUICKSILVER", "LE VIF-ARGENT", "The world slows down, and you do not", "Le monde ralentit, et toi non",
        "Let the world drag its feet. Not yours.", "Le monde peut traîner les pieds. Pas toi."},
    {"THE FIRST WORD", "LE PREMIER MOT", "The cut that draws your sword hits more than twice as hard", "Le coup qui sort ton épée frappe plus de deux fois plus fort",
        "Say it once. Say it well.", "Dis-le une fois. Dis-le bien."},
    {"THE SHEATH", "LE FOURREAU", "Stand still for 2 seconds in a fight: the sword goes back in, and the next cut is worth five", "Reste immobile 2 secondes en plein combat : l'épée rentre, et le coup suivant en vaut cinq",
        "They will all run at you. Do not move.", "Ils vont tous courir vers toi. Ne bouge pas."}};
const int GIFT_MESH[GIFTS] = {TM_BOOTS, TM_BOOTS, TM_BOOTS, TM_SWORD, TM_SWORD, TM_BOMBS, TM_BOMBS, TM_HAND, TM_HEART, TM_HEART, -1, -1, TM_EYE, TM_BOOTS, TM_SWORD, TM_SWORD};   // -1: the blue ball of thread
const float SLAB_HOLD = 4;                    // how long a burst keeps a slab down: enough to run to the other one without hurrying (the user found it complicated). Its ring closes meanwhile
const int   DRAWER_ENDS = 4; const uint32_t RARE = 1u << GF_ECHO | 1u << GF_QUICK | 1u << GF_EYE | 1u << GF_FORCE | 1u << GF_AGAIN | 1u << GF_REACH | 1u << GF_SHEATH;   // what is kept in the drawer: the things that change the way one fights
const int   THREADS = 20, KNOT = 6, KNOTS = 2;   // loose ends in the whole world; how many make one more knot of life; at most
const float GONE = 9999;                      // where the obstacles of an opened way go: one of no width would still stop her
const float SHOW_R = 3.4f, SHOW_SIDE = 1.0f, TAKE_R = 1.6f, SPEAK_R = 2.2f, SPEAK_T = 5.f, BOT_LISTENS = 1.6f, WAY_R = 1.0f;    // from how near she shows a thing; how far to the side it must be for one hand only
const float SEAM_R = 2.1f; const int SEAM_CUTS = 3;   // how near the sword must be to a way sewn shut
const int   ROPE_GAP = 26, ROPE_TIME = 75;    // ticks between two turns of the thread; seconds before the children tire
const float STATUE_MOVE = .7f; const int STATUE_GRACE = 11, STATUE_LIVES = 3;   // m/s that count as moving
const int   GAME_BOMB_CD = 34, STRAW_BACK = 50;   // ticks before a straw man is stood up again
const float COURSE_R = 3.2f;                  // how near one must pass to each point of a race
const float EXIT_ROOM = 1.6f;   // the way on is never past the end of the ground
const float ROOM_R = .8f;   // how round the corners of a `room` are
const char* const ONWARD = "onward"; const float ONWARD_GAP = .5f,  ONWARD_SEEN = 16.f;   // the arch where the main road goes on: crossing reachZ is what counts, not the arch
const float GATE_FACE = .80f;                 // an arch on the side of the road is turned a little towards the eye: never a mere post
const float CARD_T = 4.2f;                    // seconds the name of a place stays up
const float RIVER_R = .95f, BLOOM_TURN = .022f, BLOOM_LATE = .55f;   // half the width of a river of dye; how fast a flower turns its head, and how unequally they do it
const V4 BLUE{.34f, .82f, 1.55f, 1};
float num(const Cmd& c, size_t i, float d = 0) { return i < c.a.size() ? (float)atof(c.a[i].c_str()) : d; }
}  // namespace

// ---------------------------------------------------------------- what is remembered
int Director::var(const std::string& n) const { if (n == "flake" && flake) return 1;
    if (n == "doors") { int d = 0; for (int c = 0; c < chapter; c++) d += var("no" + std::to_string(c)); return d; }   // how many times she has left the room with nothing
    if (n == "untouched") return giftsNow() == 0 && var("no11");                                                       // to the very end
    auto i = vars.find(n); return i == vars.end() ? 0 : i->second; }
bool Director::holds(const std::vector<std::string>& w1) const {
    for (const std::string& s : w1) { std::string n = s.substr(1); int want = 1; size_t p = n.find("=="); if (p != std::string::npos) { if ((var(n.substr(0, p)) == atoi(n.c_str() + p + 2)) != (s[0] == '?')) return false; continue; } p = n.find(">="); if (p != std::string::npos) { want = atoi(n.c_str() + p + 2); n = n.substr(0, p); } if ((var(n) >= want) != (s[0] == '?')) return false; }
    return true; }
// Each thing remembers in which chapter it happened (`@name`): whoever plays a chapter again goes back to before it, and people meet her for the first time. What is hers stays hers: the loose ends, and what the Haberdasher gave.
static bool hersForGood(const std::string& v) { return v.compare(0, 2, "t_") == 0 || v == "threads" || v.compare(0, 4, "gift") == 0 || v == "left" || v == "bell" /* the small door of the dungeon (cat.cpp) */ || v == "iscat" || v == "catlost" || (v.compare(0, 2, "no") == 0 && v.size() > 2 && isdigit((unsigned char)v[2])); }
static bool aGame(const std::string& v) { return v == "raced" || v == "targets" || v == "rope" || v == "statues"; }   // an old save does not say when: at least the games tell their rules again
static bool aPuzzle(const std::string& v) { return v == "slabs" || v == "bells" || v == "glade"; }   // the hidden ways of the side places
void Director::forgetsPuzzles() { for (const char* v : {"slabs", "bells", "glade"}) { const auto d = vars.find(std::string("@") + v); if (d != vars.end() && d->second == UNDATED) { vars.erase(v); vars.erase(d); } } }   // solved in an old save that does not say when: she finds them whole again (the user came to one that was already solved)
void Director::dates() { std::vector<std::string> fresh; for (auto& v : vars) if (v.first[0] != '@' && v.second && v.first != "won" && !hersForGood(v.first) && !vars.count("@" + v.first)) fresh.push_back(v.first); for (const std::string& v : fresh) vars["@" + v] = chapter + 1; }
void Director::goesBack(int n) { dates(); for (auto i = vars.begin(); i != vars.end();) { if (i->first[0] == '@') { ++i; continue; } const auto d = vars.find("@" + i->first); if (d == vars.end() ? false : d->second == UNDATED ? n == 0 || aGame(i->first) || aPuzzle(i->first) : d->second > n) { if (d != vars.end()) vars.erase(d); i = vars.erase(i); } else ++i; } }
std::string Director::memory() const { std::string s; for (auto& v : vars) if (v.second && v.first != "won") s += v.first + "=" + std::to_string(v.second) + ";"; return s; }
void Director::remember(const std::string& s) { vars.clear(); size_t i = 0; while (i < s.size()) { size_t e = s.find('=', i), q = s.find(';', i); if (e == std::string::npos || q == std::string::npos || e > q) break; vars[s.substr(i, e - i)] = atoi(s.c_str() + e + 1); i = q + 1; }
    std::vector<std::string> old; for (auto& v : vars) if (v.first[0] != '@' && !hersForGood(v.first) && !vars.count("@" + v.first)) old.push_back(v.first); for (const std::string& v : old) vars["@" + v] = UNDATED; }
int Director::baseHp() const { return PLAYER_HP + std::min(KNOTS, var("threads") / KNOT) + (giftsNow() >> GF_HEART & 1 ? HEART_HP : 0); }

// ---------------------------------------------------------------- what she becomes
// One thread for each chapter she has finished (var gift<chapter>), so that a chapter played again may give another one, and
// a new story begins with none. Which three hang there is chance; the fights themselves never are.
uint32_t Director::giftsNow() const {
    uint32_t g = (uint32_t)var("gifts"); if (set.look.real) return 0;   // (`gifts`: a hook for the tests). In the other world she is nobody special
    for (int c = 0; c < chapter; c++) if (const int k = var("gift" + std::to_string(c))) g |= 1u << (k - 1); return g; }
std::string Director::giftName(int g) const { return tr(GIFT_TEXT[g][0], GIFT_TEXT[g][1]); }
// The drawer of the rare things. It has a price: to have left once with nothing, or to have brought back DRAWER_ENDS loose ends. Each rare thing she takes is one price paid.
int Director::drawer() const { int paid = var("threads") / DRAWER_ENDS; for (int c = 0; c < chapter; c++) { const std::string n = std::to_string(c); paid += var("no" + n) > 0; const int k = var("gift" + n); if (k && (RARE >> (k - 1) & 1)) paid--; } return std::max(0, paid); }
void Director::hangGift(float x, float z, bool all) {   // what she has just refused does not come back at once: the next three are others
    const bool open = !all && drawer() > 0; uint32_t taken = all ? 0 : (uint32_t)var("gifts") | (uint32_t)var("left"); if (!all) for (int c = 0; c < chapter; c++) if (const int k = var("gift" + std::to_string(c))) taken |= 1u << (k - 1); for (const Thing& t : things) if (t.kind == TH_GIFT) taken |= 1u << (int)t.v;
    std::vector<int> left; for (int i = 0; i < GIFTS; i++) if (!(taken >> i & 1)) left.push_back(i); if (left.empty()) return;
    if (!all) { std::vector<int> kept; for (int i : left) if ((RARE >> i & 1) == (open ? 1u : 0u)) kept.push_back(i); if (!kept.empty()) left = kept; bool first = true; for (const Thing& t : things) first &= t.kind != TH_GIFT; if (first) vars["drawer"] = 0; if (open && !kept.empty()) vars["drawer"] = 1; }
    const int k = left[std::min(left.size() - 1, (size_t)(hash2((int)(now * HZ), (int)things.size() * 31 + chapter * 7) * left.size()))]; Thing t{TH_GIFT, "gift" + std::to_string(k), x, z}; t.v = (float)k; things.push_back(t); if (bot && all) tells("SHOWS %s\n", GIFT_TEXT[k][0]); else if (bot) tells("GIFT ch=%d %s\n", chapter, GIFT_TEXT[k][0]); }

// Something low across the way. Everybody but Clare steps over it without a thought; she has to leap.
void Director::hurdle(int kind, float x0, float z0, float x1, float z1) {
    Thing t{kind, "", x0, z0}; t.x1 = x1; t.z1 = z1; const float dx = x1 - x0, dz = z1 - z0, L = std::hypot(dx, dz), r = kind == TH_RIP || kind == TH_DYE ? .52f : kind == TH_LOG ? .34f : .16f; const int n = std::max(1, (int)std::ceil(L / (r * 1.1f))); t.solid = (int)set.solids.size(); t.solids = n + 1;
    for (int k = 0; k <= n; k++) { const float x = x0 + dx * k / n, z = z0 + dz * k / n; set.solids.push_back({x, z, r, true}); if (kind == TH_RIP && set.snow) gfxStampSnow({x, 0, z}, .8f, 1, 0, 1.2f); } things.push_back(t); w.b.solids = set.solids.data(); w.b.n = (int)set.solids.size(); }
float Director::over(float x, float z) const { if (set.look.real) return standsAt(theme, x, z);   // how high the others step there
    if (w.nDecks) if (const int up = deckAt(w, x, z)) return up * STOREY;
    float h = 0; for (int i = 0; i < w.b.n; i++) if (w.b.solids[i].low) { const float d = std::hypot(x - w.b.solids[i].x, z - w.b.solids[i].z), R = w.b.solids[i].r + .75f; if (d < R) h = std::max(h, .8f * smooth(1 - d / R)); } return h; }

// ---------------------------------------------------------------- the commands
bool Director::placeCmd(const Cmd& c, bool& go) {   // true: it was one of ours. go = false: the script waits
    const std::string& o = c.op; auto a = [&](size_t i) { return i < c.a.size() ? c.a[i] : std::string(); }; go = true;
    if (o == "place") { place = a(0); theme = a(1); placeEn = c.en; placeFr = c.fr; lanes.clear(); props.clear(); if (!knownTheme(theme)) fprintf(stderr, "world: no theme '%s'\n", theme.c_str()); }
    else if (o == "path") lanes.push_back({num(c, 0), num(c, 1), num(c, 2), num(c, 3), num(c, 4, 2.4f)});
    else if (o == "room") {   // four straight walls: ribbons side by side
        const float x0 = num(c, 0) + ROOM_R, z0 = num(c, 1) + ROOM_R, x1 = num(c, 2) - ROOM_R, z1 = num(c, 3) - ROOM_R; const int n = std::max(1, (int)std::ceil((z1 - z0) / ROOM_R)); for (int k = 0; k <= n; k++) lanes.push_back({x0, z0 + (z1 - z0) * k / n, x1, z0 + (z1 - z0) * k / n, ROOM_R}); lanes.push_back({x0, z0, x0, z1, ROOM_R}); lanes.push_back({x1, z0, x1, z1, ROOM_R}); }
    else if (o == "prop") { if (!knownProp(a(0))) fprintf(stderr, "world: no prop '%s'\n", a(0).c_str()); props.push_back({a(0), num(c, 1), num(c, 2), num(c, 3) * PI / 180, num(c, 4, 1)}); }
    else if (o == "build") { pools.clear(); for (const Prop& q : props) if (q.kind == "lava") pools.push_back({q.x, q.z, q.x, q.z, q.s}); uint32_t h = 11; for (char q : place) h = h * 31 + (uint8_t)q; set = buildRegion(theme, lanes, props, (int)(h % 9973), meshA); setId = SET_COUNT; set.look.sewR = set.look.farZ > Frame().farZ ? set.look.farZ : 20; install(h);   /* a view is seen whole */ w.canStrike = w.canBomb = w.canDash = w.sightOk = set.look.real ? 0 : 1; w.p.meter = 1; placeAt = now; layDecks(); }
    else if (o == "gate") gates.push_back({c.when, num(c, 0), num(c, 1), num(c, 2) * PI / 180, a(3), c.en, c.fr, true, false, a(4) == "door"});
    else if (o == "thread") { if (!var("t_" + a(0))) things.push_back({TH_THREAD, a(0), num(c, 1), num(c, 2)}); }
    else if (o == "bell") { Thing t{TH_BELL, a(0), num(c, 1), num(c, 2)}; t.v = num(c, 3, 1); set.solids.push_back({t.x, t.z, .5f}); things.push_back(t); }
    else if (o == "melody") { melody = c.a; heard = 0; }
    else if (o == "slab") things.push_back({TH_SLAB, "", num(c, 0), num(c, 1)});
    else if (o == "slabs") slabVar = a(0);
    else if (o == "crack" || o == "rock") { Thing t{TH_CRACK, a(0), num(c, 1), num(c, 2)}; t.v = o == "rock"; t.x1 = num(c, 3); if (!var(t.name)) { t.solid = (int)set.solids.size(); t.solids = 3; for (int k = -1; k <= 1; k++) set.solids.push_back({t.x + (t.x1 > 0 ? 0 : k * .8f), t.z + (t.x1 > 0 ? k * .8f : 0), CRACK_R}); things.push_back(t); w.b.solids = set.solids.data(); w.b.n = (int)set.solids.size(); } }
    else if (o == "leap") { hurdle(a(0) == "log" ? TH_LOG : a(0) == "rip" ? TH_RIP : a(0) == "dye" ? TH_DYE : TH_WIRE, num(c, 1), num(c, 2), num(c, 3), num(c, 4)); }
    else if (o == "curtain") { Thing t{TH_CURTAIN, "", num(c, 0), num(c, 1)}; t.x1 = num(c, 2); t.z1 = num(c, 3); float dx = t.x1 - t.x, dz = t.z1 - t.z, L = std::hypot(dx, dz); int n = (int)(L / CURTAIN_STEP) + 1; t.solid = (int)set.solids.size(); t.solids = n + 1; for (int k = 0; k <= n; k++) set.solids.push_back({t.x + dx * k / n, t.z + dz * k / n, CURTAIN_R}); things.push_back(t); }
    else if (o == "seam") { Thing t{TH_SEAM, a(0), num(c, 1), num(c, 2)}; if (!var(t.name)) { t.x1 = num(c, 3); t.z1 = num(c, 4); t.v = SEAM_CUTS; const float dx = t.x1 - t.x, dz = t.z1 - t.z; const int n = (int)(std::hypot(dx, dz) / CURTAIN_STEP) + 1; t.solid = (int)set.solids.size(); t.solids = n + 1; for (int k = 0; k <= n; k++) set.solids.push_back({t.x + dx * k / n, t.z + dz * k / n, CURTAIN_R}); things.push_back(t); } }
    else if (o == "bloom") { Thing t{TH_BLOOM, "", num(c, 0), num(c, 1)}; t.v = num(c, 2, 1); t.lit = 6.28f * hash2((int)things.size(), 77); things.push_back(t); }
    else if (o == "sleeper") { Thing t{TH_SLEEPER, a(0), num(c, 1), num(c, 2)}; t.x1 = num(c, 3) * PI / 180; t.v = num(c, 4, 1); for (int k = -4; k <= 4; k++) set.solids.push_back({t.x + std::cos(t.x1) * k * 1.15f * t.v, t.z - std::sin(t.x1) * k * 1.15f * t.v, 1.9f * t.v}); set.solids.push_back({t.x + std::sin(t.x1) * 1.2f * t.v, t.z + std::cos(t.x1) * 1.2f * t.v, 1.7f * t.v}); things.push_back(t); w.b.solids = set.solids.data(); w.b.n = (int)set.solids.size(); }
    else if (o == "river") { Thing t{TH_RIVER, a(0), num(c, 1), num(c, 2)}; t.x1 = num(c, 3); t.z1 = num(c, 4); if (!var(t.name)) { t.lit = 1; const float dx = t.x1 - t.x, dz = t.z1 - t.z; const int n = (int)(std::hypot(dx, dz) / .8f) + 1; t.solid = (int)set.solids.size(); t.solids = n + 1; for (int k = 0; k <= n; k++) set.solids.push_back({t.x + dx * k / n, t.z + dz * k / n, RIVER_R}); w.b.solids = set.solids.data(); w.b.n = (int)set.solids.size(); } things.push_back(t); }
    else if (o == "ring") { w.b.nl = 0; w.b.lanes = nullptr; w.b.round = num(c, 0, 7); }
    else if (o == "item") things.push_back({TH_ITEM, a(0), num(c, 1), num(c, 2)});
    else if (o == "gift") hangGift(num(c, 0), num(c, 1), num(c, 2) > 0);
    else if (o == "onward") { onEn = c.en; onFr = c.fr; }
    else if (o == "trap" || o == "rest") return trapCmd(c); else if (lavaCmd(c) || deckCmd(c)) {}
    else if (o == "way") things.push_back({TH_WAY, "way", num(c, 0), num(c, 1)});
    else if (o == "detail") { Rule r; r.look = a(0); r.when = c.when; r.when.push_back("!" + r.look); r.x = num(c, 1); r.z = num(c, 2); r.r = num(c, 3, 1.6f); r.fired = var(r.look); r.pc = pc; rules.push_back(r); while (pc < cmds.size() && cmds[pc].op != "end") pc++; pc++; }
    else if (o == "when") { Rule r; r.when = c.when; r.talk = a(0) == "talk"; if (r.talk) r.who = a(1); else { r.x = num(c, 1); r.z = num(c, 2); r.r = num(c, 3, 2); } r.pc = pc; rules.push_back(r); while (pc < cmds.size() && cmds[pc].op != "end") pc++; pc++; }
    else if (o == "end") { if (inRule) { if (real() && ruleCam.z == 1) fprintf(stderr, "story: %s: the camera was left standing by a rule\n", place.c_str()); inRule = false; pc = explorePc; if (ruleTalked) { barsTo = 0; bust[0].on = bust[1].on = false; } camDistTo = ruleCam.x; camPitchTo = ruleCam.y; camMode = (int)ruleCam.z; w.ally = 1; w.canStrike = hers[0]; w.canBomb = hers[1]; w.canDash = hers[2]; w.sightOk = hers[3]; enterWait(W_EXPLORE); go = false; } }
    else if (o == "stay") stayFor = a(0);
    else if (o == "take") { vars["has_" + a(0)] = 1; synthSfx(SFX_UI, .7f, 0, .8f); if (!var("bagknown")) { vars["bagknown"] = 1; hintEn = "{dash} or {bomb}: look at what you carry"; hintFr = "{dash} ou {bomb} : regarder ce que tu portes"; hintT = 11; } }
    else if (o == "item" || o == "about" || o == "meal") {}   /* read by bag.cpp */
    else if (o == "let") { vars[a(0)] = (int)num(c, 1, 1); if (a(0) == "sees") for (Actor& t : actors) if (aged(t.sheet) != t.sheet && t.clip != "empty") { t.sheet = aged(t.sheet); gfxNeedSheet(t.sheet, SHEETS[t.sheet].name); } }   /* her glasses: on, or off; an empty chair stays as it is (one drawing less: they are counted) */
    else if (o == "turn") camQ = (int)std::lround(2 * num(c, 0));   // the story counts in quarters; .5: halfway
    else if (o == "collapse") { fallAt = now; fallen = 0; }
    else if (o == "go") { travelTo = a(0); travelT = TRAVEL_T; w.ally = 0; fadeTo = {0, 0, 0, 1}; fadeSpeed = 1.2f / TRAVEL_T; go = false; }   // somewhere else, at once: after a night, for example
    else if (o == "snows") set.look.snowfall = num(c, 0);
    else if (o == "named") { placeEn = c.en; placeFr = c.fr; }
    else if (o == "cross") {   // the main road goes on from here: whatever was waiting there is over
        if (!stash.on || chapter == 1) { tells("PLACE %s crossed\n", place.c_str()); finished = true; return true; } pc = stash.pc; stash.on = false; place.clear(); inRule = false; pushed.clear(); gates.clear(); rules.clear(); hintEn.clear(); hintFr.clear(); hintT = 0; }
    else if (o == "add") vars[a(0)] += (int)num(c, 1, 1);
    else if (o == "roam") { if (Actor* t = actor(a(0))) { t->roam = num(c, 1, 2); t->speed = num(c, 2, 1); t->homeX = t->x; t->homeZ = t->z; } }
    else if (o == "size") { if (Actor* t = actor(a(0))) t->scale = num(c, 1, 1); }
    else if (o == "lift") { if (Actor* t = actor(a(0))) t->lift = num(c, 1); }
    else if (o == "noshadow") { if (Actor* t = actor(a(0))) t->shadow = 0; }
    else if (o == "fly") { if (Actor* t = actor(a(0))) { t->fly = true; t->homeX = num(c, 1); t->homeZ = num(c, 2); t->tx = num(c, 3); t->tz = num(c, 4); t->lift = num(c, 5, 6); t->flyT = num(c, 6, 40); t->flyAt = c.a.size() > 7 && c.a[7] == "once" ? now : -1; t->shadow = 0; if (c.a.size() > 9 && c.a[7] == "turn") { t->turns = std::max(1, (int)num(c, 8)); t->turn = (int)num(c, 9); } t->curve = c.a.size() > 10; if (t->curve) { t->viaX = num(c, 8); t->viaZ = num(c, 9); t->lift0 = t->lift; t->lift1 = num(c, 10); } } }
    else if (o == "course") { course.clear(); for (size_t i = 0; i + 1 < c.a.size(); i += 2) course.push_back({num(c, i), 0, num(c, i + 1)}); }
    else if (o == "dummy") { gfxNeedSheet(SH_GUARD, "guard"); straw.push_back(c); }
    else if (o == "game") { startGame(c); go = false; } else if (o == "telly") { startRelay(); go = false; } else if (o == "arcade") { startArcade(a(0)); go = false; } else if (o == "reel") reelAt = now - num(c, 0); else if (o == "murmur" || o == "remark" || o == "chatter" || o == "asideme" || o == "asideher") {}   /* read by arcade.cpp */
    else if (o == "explore") { exitAt = {}; if (a(0) == "at") { exitAt = {num(c, 1), 1, num(c, 2)}; gates.push_back({{}, num(c, 1), num(c, 2), num(c, 3) * PI / 180, ONWARD, onEn.empty() ? "The road goes on" : onEn, onFr.empty() ? "La route continue" : onFr, true, a(4) == "secret", a(4) == "door"}); }
        reachZ = a(0) == "at" ? -1e9f : c.a.empty() ? -1e9f : num(c, 0); if (setId == SET_ROAD) reachZ = std::max(std::min(reachZ, w.p.z - 3.f), set.z0 + EXIT_ROOM);   // wherever the fight ended, there is a moment to look around
        if (!c.a.empty() && a(0) != "at") gates.push_back({{}, a(1) == "secret" ? 0 : num(c, 1), reachZ - ONWARD_GAP, 0, ONWARD, onEn.empty() ? "The road goes on" : onEn, onFr.empty() ? "La route continue" : onFr, true, a(1) == "secret"});   // the way out is seen like the others
        explorePc = pc; w.b.solids = set.solids.data(); w.b.n = (int)set.solids.size(); w.b.lanes = set.lanes.data(); w.b.nl = (int)set.lanes.size(); w.ally = 1; enterWait(W_EXPLORE); go = false; }
    else return false;
    return true; }

// ---------------------------------------------------------------- from one place to another
void Director::leave(const std::string& to) { if (to[0] == '+') { vars[to.substr(1)] = 1; reachZ = 1e9f; bool door = false; for (const Gate& g : gates) door |= g.to == to && g.door; synthSfx(door ? SFX_JOINT : SFX_SEW, .7f, 0, door ? DOOR_CREAK : 1.3f); return; }   /* this arch goes on with the story, by another way */ travelTo = to; travelT = TRAVEL_T; w.ally = 0; if (set.look.real) { fadeTo = {0, 0, 0, 1}; fadeSpeed = 1.2f / TRAVEL_T; synthSfx(SFX_BELL, DOOR_BELL, .2f, 2.3f); return; }   /* a door, and the little bell over it */ sewTo = 0; sewSpeed = 2.3f; synthSfx(SFX_SEW, .9f, 0, 1.3f); }
// A WHOLE LIFE (life.txt; the user: "on sort, on est dans l'immeuble, on joue comme on joue le jeu normal, c'est tout"): the whole town is open every morning, by its ordinary doors. Whoever comes
// to the place where something is waiting for them that day (`life`) finds it there (`dayN`) until the evening (`eve`); their home is `morning`, and the road out of town `roadout`, until the last day.
static const struct { int life; const char* at; const char* day; } DAYS[] = {{1, "stalls", "day1"}, {2, "square", "day2"}, {3, "dojo", "day3"}, {4, "pier", "day4"}, {5, "beach", "day5"}, {7, "lobby", "day7"}, {8, "outskirts", "day8"}};
std::string Director::todays(const std::string& to) const {
    const int n = var("life"); if (n < 1) return to; if (to == "flat") return "morning"; if (!var("eve")) for (const auto& d : DAYS) if (d.life == n && to == d.at) return d.day; return to == "outskirts" ? "roadout" : to; }
std::string Director::usual(const std::string& at) { if (at == "morning") return "flat"; if (at == "roadout") return "outskirts"; for (const auto& d : DAYS) if (at == d.day) return d.at; return at; }   // the name that the doors give to it
void Director::travel() {
    std::string from = usual(place), to = todays(travelTo); travelTo.clear(); travelT = 0; const float whole = sewn; if (bot && var("life")) tells("DOOR %s life=%d eve=%d\n", to.c_str(), var("life"), var("eve")); const int hadLives = w.p.hp;
    if (to == "back") { if (!stash.on) return; Stash k = stash; stash.on = false; place.clear(); set = buildSet(k.setId, false, meshA); setId = k.setId; set.look.sewR = 20; install(1); set.look.sewR = k.sewR; w = k.w; w.b.solids = set.solids.data(); w.b.n = (int)set.solids.size(); w.b.lanes = nullptr; w.b.nl = 0; for (const Thing& t : k.low) hurdle(t.kind, t.x, t.z, t.x1, t.z1); for (const Thing& t : k.knots) things.push_back(t); actors = k.actors; for (const Actor& a : actors) gfxNeedSheet(a.sheet, SHEETS[a.sheet].name); for (Actor& a : actors) { const int s = aged(a.sheet); if (s != a.sheet) gfxNeedSheet(a.sheet = s, SHEETS[s].name); }   /* some time has gone by since she left the street */ dress = aged(k.dress); gfxNeedSheet(dress, SHEETS[dress].name); pushed = k.pushed; beside = k.beside; rules = k.rules; gates = k.gates; pc = explorePc = k.pc; reachZ = k.reachZ; camDistTo = camDist = k.cam.x; camPitchTo = camPitch = k.cam.y; camMode = (int)k.cam.z; camUpTo = 0; synthMusic(tune = k.tune); waitFor = W_NONE; enterWait(W_EXPLORE); from = k.left; if (real() && var("life") == 2) set.look.snowfall = .8f; }
    else {
        size_t i = 0; while (i < cmds.size() && !(cmds[i].op == "place" && cmds[i].a[0] == to)) i++; if (i == cmds.size()) { fprintf(stderr, "world: no place '%s'\n", to.c_str()); w.ally = 1; sewTo = 1; return; }
        if (!stash.on && place.empty()) { stash.on = true; stash.w = w; stash.actors = actors; stash.rules = rules; stash.gates = gates; stash.low.clear(); stash.knots.clear(); for (const Thing& t : things) if (t.kind == TH_REST) stash.knots.push_back(t); for (const Thing& t : things) if (t.kind >= TH_LOG && t.kind != TH_REST) stash.low.push_back(t); stash.pc = explorePc; stash.reachZ = reachZ; stash.setId = setId; stash.sewR = set.look.sewR; stash.cam = {camDistTo, camPitchTo, (float)camMode}; stash.tune = tune; stash.dress = dress; stash.pushed = pushed; stash.beside = beside; from = "back"; stash.left = usual(to); }
        w.p.x = w.p.z = 0; pc = i; waitFor = W_NONE; mode = M_PLAY; camDistTo = 11.5f; camPitchTo = .47f; camMode = 0; camUpTo = 0; run(); vars["seen_" + to] = 1; placeAt = now; }
    w.ally = 1; w.p.vx = w.p.vz = 0; for (Gate& g : gates) if (g.to == from) { float s = std::sin(g.yaw), c = std::cos(g.yaw); w.p.x = g.x + s * GATE_OUT; w.p.z = g.z + c * GATE_OUT; w.p.yaw = g.yaw; w.p.dx = s; w.p.dz = c; g.armed = false; }
    w.p.st = P_FREE; w.p.hp = (int16_t)std::min(mends() ? hadLives : 99, hpMax = baseHp()); camAt = {w.p.x, 1, w.p.z}; lastStep = {w.p.x, 0, w.p.z}; sewn = 0; sewTo = 1; sewSpeed = .75f; bars = barsTo = 0; canRewind = false; hintEn.clear(); hintFr.clear(); hintT = 0;
    if (set.look.real) { sewn = sewTo = whole > REAL_ENDS ? whole : 1; besideHer(); fade = {0, 0, 0, 1}; fadeTo = {0, 0, 0, 0}; fadeSpeed = 1.6f; return; }   /* nothing is sewn here: one opens a door */
    if (place.empty()) { hintEn = "North: the road goes on"; hintFr = "Au nord, la route continue"; hintT = 11; }
    else for (const Gate& g : gates) if (g.to == from) { hintEn = "To go back: the arch called \"" + g.en + "\""; hintFr = "Pour repartir : l'arche « " + g.fr + " »"; } }   // read by whoever stands still; on the main road, at once: which way was it?

void Director::visit(const std::string& to) { mode = M_PLAY; useSet(SET_ROAD, false); chapter = 1; waitFor = W_NONE; barsTo = 0; fade = fadeTo = {0, 0, 0, 0}; cardT = -1; travelTo = to; travel(); }

// ---------------------------------------------------------------- walking about
void Director::besideHer() { if (Actor* t = pushed.empty() ? nullptr : actor(pushed)) { t->x = t->tx = w.p.x + w.p.dx * PUSH_GAP; t->z = t->tz = w.p.z + w.p.dz * PUSH_GAP; t->yaw = w.p.yaw; } for (Actor& a : actors) { a.wasX = a.x; a.wasZ = a.z; } }
static void curved(Actor& a, float u) {   // `fly … once VIAX VIAZ LIFT1`: she turns as she comes, and leans into it
    const float v = 1 - u; a.x = v * v * a.homeX + 2 * v * u * a.viaX + u * u * a.tx; a.z = v * v * a.homeZ + 2 * v * u * a.viaZ + u * u * a.tz; a.lift = a.lift0 + (a.lift1 - a.lift0) * u * u * (3 - 2 * u);
    auto dir = [&](float q) { return std::atan2((1 - q) * (a.viaX - a.homeX) + q * (a.tx - a.viaX), (1 - q) * (a.viaZ - a.homeZ) + q * (a.tz - a.viaZ)); }; a.yaw = dir(u); a.bank = clamp(std::remainder(dir(u + .01f) - dir(u - .01f), 2 * PI) * 6, -.45f, .45f); }
const float OUT_OF_TOWN = 900;            // metres: where a passer-by waits for their turn
void Director::wander(Actor& a) {   // those who live here do not stand still
    if (a.fly && inRule && a.name == ruleWho) { a.held += 1. / HZ; a.clip = "idle"; a.yaw = std::atan2(w.p.x - a.x, w.p.z - a.z); return; }   // a passer-by who has been spoken to
    if (a.fly && a.turns > 1 && a.flyAt < 0 && (int)std::floor((now - a.held) / a.flyT) % a.turns != a.turn) { a.alpha = 0; a.x = a.homeX; a.z = OUT_OF_TOWN; return; }   // it is somebody else who goes by: one does not meet the same person at every step (the user: "elle est 3 fois sur le trottoir")
    if (a.fly && a.lift <= 0 && treatStops(a)) { a.held += 1. / HZ; a.clip = "idle"; a.yaw = std::atan2(treat.x - a.x, treat.z - a.z); return; }
    if (a.fly) { if (a.lift <= 0 && real()) a.clip = "run";   /* they have legs */ float u = a.flyAt < 0 ? std::fmod((float)(now - a.held) / a.flyT, 1.f) : std::min(1.f, (float)(now - a.flyAt) / a.flyT), dx = a.tx - a.homeX, dz = a.tz - a.homeZ; a.x = a.homeX + dx * u; a.z = a.homeZ + dz * u; a.yaw = std::atan2(dx, dz); if (a.curve) curved(a, u); a.alpha = std::max(.02f, std::min(1.f, std::min(u, 1 - u) * 9)); return; }
    if (a.roam <= 0 || inRule || waitFor == W_GAME || std::hypot(a.tx - a.x, a.tz - a.z) > .05f) return; if (a.roamAt == 0) a.roamAt = now + 1 + std::fmod(std::fabs(a.homeX * 7 + a.homeZ * 3), 4.f); if (now < a.roamAt) return;
    int s = (int)(a.roamAt * 10); float t = hash2(s, (int)(a.homeX * 5)) * 2 * PI, r = a.roam * std::sqrt(hash2(s, 8)), x = a.homeX + std::sin(t) * r, z = a.homeZ + std::cos(t) * r; if (set.lanes.empty() || laneDist(set.lanes.data(), (int)set.lanes.size(), x, z) < -.4f) { a.tx = x; a.tz = z; } a.roamAt = now + 2 + 5 * hash2(s, 9); }
void Director::fire(Rule& r) { if (!r.look.empty()) { vars[r.look] = 1; r.since = now; synthSfx(SFX_SLIP, .22f, 0, 1.7f); } ruleWho = r.talk ? r.who : std::string(); ruleTalked = false; inRule = true; hers[0] = w.canStrike; hers[1] = w.canBomb; hers[2] = w.canDash; hers[3] = w.sightOk; w.ally = 0; w.p.vx = w.p.vz = 0; ruleCam = {camDistTo, camPitchTo, (float)camMode}; r.fired = true; pc = r.pc; waitFor = W_NONE; if (r.talk) if (Actor* t = actor(r.who)) { t->tx = t->x; t->tz = t->z; t->clip = "idle"; if (!t->fly) t->yaw = std::atan2(w.p.x - t->x, w.p.z - t->z); } }
int Director::listener() const {   // the rule SPACE would start now, or -1. Between somebody and an object, the button is for the nearer one
    /* with the chair, it is the chair that one brings near somebody (the user), not Clare behind it; she who sits in it comes last */
    const Actor* seat = nullptr; if (!pushed.empty()) for (const Actor& a : actors) if (a.name == pushed) seat = &a; const float hx = seat ? seat->x : w.p.x, hz = seat ? seat->z : w.p.z;
    int best = -1; float bd = TALK_R; for (size_t i = 0; i < rules.size(); i++) if (rules[i].talk && holds(rules[i].when)) for (const Actor& a : actors) if (a.name == rules[i].who && a.alphaTo > 0) { float d = &a == seat ? TALK_R - .05f : std::hypot(a.x - hx, a.z - hz) - .5f * (a.scale - 1); if (d < bd - .01f) { bd = d; best = (int)i; } } for (const Thing& t : things) if (t.kind == TH_GIFT && !t.done && std::hypot(w.p.x - t.x, w.p.z - t.z) < std::min(bd, TAKE_R)) return -1;
    if (best >= 0 && !cab.left.empty() && rules[best].who == cab.left) return -1;   // the machine that she has just let go of: she has to walk away from it first (arcade.cpp)
    return best; }
void Director::solved(const std::string& v) { vars[v] = 1; hintEn.clear(); hintFr.clear(); hintT = std::min(hintT, .4f); synthSfx(SFX_BELL, .9f, 0, 1.5f); synthSfx(SFX_SEW, .8f); aberr = .5f; shake = std::max(shake, .3f); }

void Director::exploreTick(Keys& k) {
    if (tombBusy()) { k.in = Input(); return; }   // the floor gives way
    if (bag.open) return;   // they look into the bag: nobody talks to them meanwhile
    if (travelT > 0) { k.in = Input(); if ((travelT -= DT) <= 0) travel(); return; }
    if (!place.empty()) w.p.meter = std::min(1.f, w.p.meter + DT * .14f);
    if (k.ok) if (Thing* t = giftInReach()) { k.in.strike = false; takeGift(*t); return; }
    if (k.ok) { int i = listener(); if (i >= 0) { k.in.strike = false; synthSfx(SFX_UI, .8f); fire(rules[i]); return; } }
    for (size_t i = 0; i < rules.size(); i++) if (!rules[i].talk) { Rule& r = rules[i]; bool in = std::hypot(w.p.x - r.x, w.p.z - r.z) < r.r, was = r.in; r.in = in; if (in && !was) { if (holds(r.when)) { fire(r); return; } } }
    for (Gate& g : gates) { float d = std::hypot(w.p.x - g.x, w.p.z - g.z); if (d > GATE_OUT * .8f) g.armed = true; if (d < GATE_R && g.armed && g.to != ONWARD && holds(g.when)) { if (botSide && place.empty()) { botBeen.push_back(g.to); tells("SIDE %s\n", g.to.c_str()); } leave(g.to); return; } } }

Thing* Director::giftNear(float r) { Thing* best = nullptr; for (Thing& t : things) if (t.kind == TH_GIFT && !t.done) { const float d = std::hypot(w.p.x - t.x, w.p.z - t.z); if (d < r) { r = d; best = &t; } } return best; }
Thing* Director::giftInReach() { return listener() >= 0 ? nullptr : giftNear(TAKE_R); }
void Director::takeGift(Thing& t) {
    const int g = (int)t.v; vars["gift" + std::to_string(chapter)] = g + 1; vars["no" + std::to_string(chapter)] = 0; vars["left"] = 0; reachZ = 1e9f; barkT = 0; if (bot) tells("TAKES %s\n", GIFT_TEXT[g][0]); note((std::string("takes ") + GIFT_TEXT[g][0]).c_str()); for (Thing& o : things) if (o.kind == TH_GIFT) { o.done = true; burst({o.x, 1.f, o.z}, &o == &t ? 90 : 26, &o == &t ? V4{.9f, 1.6f, 2.6f, 0} : V4{.5f, .55f, .7f, .6f}, &o == &t ? 3.8f : 1.4f, 1, &o == &t ? 3.4f : 1.6f); }
    synthSfx(SFX_BELL, 1, 0, 1.5f); synthSfx(SFX_SLIP, .9f, 0, 1.1f); synthSfx(SFX_SEW, .8f); aberr = .5f; shake = std::max(shake, .3f); thinkEn = GIFT_TEXT[g][2]; thinkFr = GIFT_TEXT[g][3]; thinkT = 3.5f; }
// The Haberdasher holds out a hand towards whatever Clare walks to, and says a word about it; once it is taken, she bows.
void Director::showsIt(Actor& m) {
    const Thing* best = giftNear(SHOW_R); bool taken = false; for (const Thing& t : things) taken |= t.kind == TH_GIFT && t.done;
    if (waitFor != W_EXPLORE && !taken) return; const float dx = best ? best->x - m.x : 0; const std::string c = taken ? "bow" : !best ? "idle" : dx < -SHOW_SIDE ? "showr" : dx > SHOW_SIDE ? "showl" : "offer"; if (c != m.clip) { m.clip = c; m.clipAt = now; }
    if (taken) return; if (!best) { shown = -1; return; } if (const Thing* t = giftNear(SPEAK_R)) if ((int)t->v != shown) { shown = (int)t->v; barkEn = GIFT_TEXT[shown][4]; barkFr = GIFT_TEXT[shown][5]; barkWhoEn = "THE HABERDASHER"; barkWhoFr = "LA MERCIÈRE"; barkT = SPEAK_T; hintEn.clear(); hintFr.clear(); hintT = 0; synthSfx(SFX_UI, .5f, 0, .6f); } }
void Director::thingsTick() {   // runs whatever Clare is doing
    if (things.empty()) return; const Player& p = w.p; if (Actor* m = actor("mercer")) showsIt(*m); bool all = !slabVar.empty(), any = false;
    for (Thing& t : things) switch (t.kind) {
        case TH_THREAD: if (std::hypot(p.x - t.x, p.z - t.z) < PICK_R && !t.done) { t.done = true; vars["t_" + t.name] = 1; int n = ++vars["threads"]; synthSfx(SFX_BELL, .7f, 0, 2); synthSfx(SFX_SLIP, .8f, 0, 1.2f); burst({t.x, .5f, t.z}, 26, {.5f, 1.3f, 2.4f, 0}, 2.2f, 1, 3); bool up = n % KNOT == 0 && n <= KNOT * KNOTS; if (up) w.p.hp = (int16_t)(hpMax = baseHp()); thinkEn = up ? "Another loose end. Knotted together, they hold: ONE MORE LIFE." : n >= THREADS ? "The last one. They all run the same way: to the other side of the cloth." : "A loose end of my father's blue thread. " + std::to_string(n) + " of " + std::to_string(THREADS) + ". " + (n < KNOT * KNOTS ? std::to_string(KNOT - n % KNOT) + " more, and I have one more life." : "The Haberdasher takes four for a RARE thing."); thinkFr = up ? "Encore un bout de fil. Noués ensemble, ils tiennent : UNE VIE DE PLUS." : n >= THREADS ? "Le dernier. Ils partent tous du même côté : vers l'envers de l'étoffe." : "Un bout du fil bleu de mon père. " + std::to_string(n) + " sur " + std::to_string(THREADS) + ". " + (n < KNOT * KNOTS ? "Encore " + std::to_string(KNOT - n % KNOT) + ", et j'ai une vie de plus." : "La Mercière en échange quatre contre une chose RARE."); thinkT = 5; } break;
        case TH_REST: restTick(t); break;
        case TH_BELL: case TH_SEAM: t.lit = std::max(0.f, t.lit - DT * 1.4f); break;
        case TH_ITEM: if (std::hypot(p.x - t.x, p.z - t.z) < PICK_R && !t.done) { t.done = true; vars["found_" + t.name] = 1; if (t.name == "sword") { w.canStrike = hers[0] = 1; dress = SH_CLARE; } else w.canBomb = hers[1] = 1; synthSfx(SFX_BELL, .9f, 0, 1.5f); synthSfx(SFX_SLIP, .9f, 0, 1.1f); burst({t.x, .8f, t.z}, 60, {.9f, 1.6f, 2.6f, 0}, 3.4f, 1, 3.4f); aberr = .4f; } break;
        case TH_WAY: if (!t.done && waitFor == W_EXPLORE && reachZ < 1e8f && std::hypot(p.x - t.x, p.z - t.z) < WAY_R) {   // out by the door, with nothing: nobody tells her that she may
            const std::string c = std::to_string(chapter); int left = 0; for (const Thing& o : things) if (o.kind == TH_GIFT) left |= 1 << (int)o.v; t.done = true; reachZ = 1e9f; vars["gift" + c] = 0; vars["no" + c] = 1; vars["left"] = left; barkT = 0; if (bot) tells("LEAVES with nothing\n"); synthSfx(SFX_SLIP, .7f, 0, .7f); } break;
        case TH_SLAB: { t.v = std::max(0.f, t.v - DT); bool down = t.v > 0 || std::hypot(p.x - t.x, p.z - t.z) < SLAB_R || (w.cat.on && std::hypot(w.cat.x - t.x, w.cat.z - t.z) < SLAB_R);   /* he is heavy enough */ if (down && !t.done) synthSfx(SFX_LAND, .7f, 0, .6f); t.done = down; t.lit += ((down || var(slabVar) ? 1.f : 0.f) - t.lit) * .2f; all &= down; any = true; break; }
        case TH_RIVER: if (var(t.name)) { if (!t.done) { t.done = true; for (int i = 0; i < t.solids; i++) set.solids[t.solid + i] = {GONE, GONE, 0, false}; } t.lit = std::max(0.f, t.lit - DT * .7f); } break;
        case TH_SLEEPER: t.lit += clamp((var(t.name) ? 1.f : 0.f) - t.lit, -DT * .8f, DT * .5f); break;   // an eye opens (`let NAME`), and closes again
        case TH_BLOOM: {   // it looks at her. When something here is about to hurt her, it would rather not see
            float want = std::atan2(p.x - t.x, p.z - t.z); const Enemy* foe = nullptr; float fd = 1e9f; for (const Enemy& e : w.e) if (e.on && e.st != E_DEAD && !e.friendly() && !w.truce) { const float d = std::hypot(e.x - t.x, e.z - t.z); if (d < fd) { fd = d; foe = &e; } } if (foe) want = std::atan2(t.x - foe->x, t.z - foe->z); else if (var("dread")) want = std::atan2(t.x - p.x, t.z - p.z);   // nor what is coming to her (`let dread`)
           
            t.lit += std::remainder(want - t.lit, 2 * PI) * BLOOM_TURN * (1 - BLOOM_LATE * hash2((int)(t.x * 31), (int)(t.z * 17))); break; }
        case TH_CURTAIN: { bool rush = p.st == P_DASH; if (rush != t.done) { t.done = rush; for (int i = 0; i < t.solids; i++) set.solids[t.solid + i].r = rush ? 0 : CURTAIN_R; } break; }
        default: break; }
    if (all && any && !var(slabVar)) solved(slabVar);
    things.erase(std::remove_if(things.begin(), things.end(), [](const Thing& t) { return t.done && (t.kind == TH_THREAD || t.kind == TH_CRACK || t.kind == TH_ITEM || t.kind == TH_GIFT || t.kind == TH_WAY || t.kind == TH_SEAM); }), things.end());
    if (melody.size() > 1 && w.p.sight && !var(melody[0])) { int n = (int)melody.size() - 1, i = (int)((now - sightAt) * 1.7); int q = i % (n + 2); if (i != tuneStep) { tuneStep = i; if (q < n) for (Thing& t : things) if (t.kind == TH_BELL && t.name == melody[q + 1]) { t.lit = 1; synthSfx(SFX_BELL, .55f, 0, t.v); } } } else { sightAt = now; tuneStep = -1; } }

void Director::thingEvent(const Ev& e) {
    if (e.k == EV_SWING) for (Thing& t : things) if (t.kind == TH_SEAM && !t.done) {
        const float dx = t.x1 - t.x, dz = t.z1 - t.z, u = clamp(((e.x - t.x) * dx + (e.z - t.z) * dz) / std::max(.01f, dx * dx + dz * dz), 0, 1), x = t.x + dx * u, z = t.z + dz * u; if (std::hypot(e.x - x, e.z - z) > SEAM_R) continue;
        t.v -= 1; t.lit = 1; shake = std::max(shake, .22f); synthSfx(SFX_STRIKE, .8f, 0, 1.2f); burst({x, 1.1f, z}, 26, {1.8f, .45f, .55f, .3f}, 3.4f, 1, 2.4f); if (t.v < .5f) { t.done = true; for (int i = 0; i < t.solids; i++) set.solids[t.solid + i] = {GONE, GONE, 0, false}; for (int k = 0; k < 5; k++) burst({t.x + dx * k / 4, 1, t.z + dz * k / 4}, 18, {1.6f, .4f, .5f, .4f}, 3, 1, 2.6f); solved(t.name); } }
    if (e.k == EV_SWING) { Thing* b = nullptr; float bd = BELL_R; for (Thing& t : things) if (t.kind == TH_BELL) { float d = std::hypot(t.x - e.x, t.z - e.z); if (d < bd) { bd = d; b = &t; } } if (b) { b->lit = 1; synthSfx(SFX_BELL, 1, 0, b->v); shake = std::max(shake, .15f); if (melody.size() > 1 && !var(melody[0])) { if (b->name == melody[heard + 1]) heard++; else heard = b->name == melody[1] ? 1 : 0; if (heard + 1 == (int)melody.size()) solved(melody[0]); } } }
    if (e.k == EV_BURST) for (Thing& t : things) { float d = std::hypot(t.x - e.x, t.z - e.z); if (t.kind == TH_SLAB && d < SLAB_R + w.p.blast() * .5f) t.v = SLAB_HOLD; if (t.kind == TH_CRACK && d < CRACK_BLAST && !t.done) { t.done = true; for (int i = 0; i < t.solids; i++) set.solids[t.solid + i] = {GONE, GONE, 0, false}; burst({t.x, .8f, t.z}, 60, {.7f, .7f, .8f, .8f}, 4.5f, 1, 3); solved(t.name); } }
    if (e.k == EV_KILL && e.a == K_DUMMY) { game.score++; synthSfx(SFX_BELL, .5f, 0, 1.2f); }
    if (e.k == EV_HURT) game.hurt = true; }

// ---------------------------------------------------------------- the games: nothing to learn, only the verbs she has
void Director::startGame(const Cmd& c) {
    game = Game(); const std::string k = c.a.empty() ? "" : c.a[0]; game.kind = k == "race" ? G_RACE : k == "rope" ? G_ROPE : k == "statues" ? G_STATUES : G_TARGETS; if (c.a.size() > 1) game.who = c.a[1]; game.speed = num(c, 2, 5); game.goal = game.kind == G_ROPE || game.kind == G_TARGETS ? (int)num(c, 1, 3) : 1; game.time = game.kind == G_ROPE ? ROPE_TIME : num(c, 2, 40); vars["won"] = 0; barsTo = 0; bust[0].on = bust[1].on = false; camDistTo = 13; camPitchTo = .56f; camMode = 0; game.x = w.p.x; game.z = w.p.z; w.ally = game.kind != G_RACE;
    if (game.kind == G_RACE && course.size() > 1) { V3 d = norm(course[1] - course[0]); w.p.x = course[0].x - d.z * .8f; w.p.z = course[0].z + d.x * .8f; w.p.vx = w.p.vz = 0; w.p.dx = d.x; w.p.dz = d.z; w.p.yaw = std::atan2(d.x, d.z); if (Actor* h = actor(game.who)) { h->x = h->tx = course[0].x + d.z * .8f; h->z = h->tz = course[0].z - d.x * .8f; h->roam = 0; h->yaw = w.p.yaw; } camAt = {w.p.x, 1, w.p.z}; }
    enterWait(W_GAME); }
void Director::endGame(bool won) {
    if (bot) tells("GAME %s place=%s %.1f s\n", won ? "won" : "lost", place.c_str(), now - lineAt); vars["won"] = won; for (Enemy& e : w.e) if (e.kind == K_DUMMY) e.on = 0; for (Haz& h : w.h) h.on = 0; for (Bomb& b : w.o) b.on = 0; w.p.hp = (int16_t)hpMax; synthSfx(won ? SFX_BELL : SFX_EVADE, .9f, 0, won ? 1.7f : .7f); if (won) burst({w.p.x, 1.4f, w.p.z}, 50, {1.f, 1.6f, 2.4f, 0}, 4, 0, 4); if (Actor* a = actor(game.who)) { a->tx = a->x; a->tz = a->z; } hintEn.clear(); hintFr.clear(); hintT = 0; game.kind = G_NONE; w.ally = 0; barsTo = ruleTalked ? 1.f : 0.f; waitFor = W_NONE; }
void Director::gameTick() {
    game.t++; const Player& p = w.p; Actor* who = actor(game.who); if (w.p.hp < 2) w.p.hp = 2;
    switch (game.kind) {
    case G_RACE: { const int START = 126; if (game.t <= START) { if (game.t % 42 == 0) synthSfx(SFX_BELL, .7f, 0, game.t == START ? 2.f : 1.f); if (game.t == START) w.ally = 1; break; } if (!who || course.size() < 2) { endGame(false); break; }
        if (game.leg < (int)course.size()) { V3 g = course[game.leg ? game.leg : 1]; if (!game.leg) game.leg = 1; float s = std::hypot(p.x - who->x, p.z - who->z) > 9 ? game.speed * .93f : game.speed; who->speed = s; who->tx = g.x; who->tz = g.z; if (std::hypot(g.x - who->x, g.z - who->z) < .3f) game.leg++; } V3 f = course[game.mine]; bool lastOne = game.mine + 1 == (int)course.size(); if (std::hypot(p.x - f.x, p.z - f.z) < (lastOne ? 1.7f : COURSE_R)) { if (lastOne) { endGame(true); break; } game.mine++; synthSfx(SFX_UI, .8f, 0, 1.3f); } if (game.leg >= (int)course.size()) endGame(false); break; }
    case G_ROPE: { bool on = false; for (const Haz& h : w.h) if (h.on) on = true; if (!on) { if (game.turning) { game.turning = false; bool in = std::hypot(p.x, p.z) < game.r; if (game.hurt) { game.score = 0; synthSfx(SFX_CLANG, .5f, 0, .6f); } else if (in) { game.score++; synthSfx(SFX_BELL, .6f, 0, 1 + .15f * game.score); } game.wait = ROPE_GAP; if (game.score >= game.goal) { endGame(true); break; } } if (--game.wait <= 0) { game.turning = true; game.hurt = false; game.turn++; Haz h; h.on = 1; h.kind = H_THREAD; h.from = 99; h.r = game.r; h.x = PI * hash2(game.turn, 5); h.z = game.turn & 1 ? 1.f : -1.f; h.t = THREAD_WAIT + THREAD_TURN; w.h[0] = h; } } if (game.t > game.time * HZ) endGame(false); break; }
    case G_STATUES: { if (!who) { endGame(false); break; } float home = std::atan2(p.x - who->x, p.z - who->z); if (game.wait <= 0) { game.looking = !game.looking; game.turn++; game.wait = game.looking ? 62 + (int)(40 * hash2(game.turn, 7)) : 96 + (int)(100 * hash2(game.turn, 9)); if (game.looking) synthSfx(SFX_CLANG, .35f, 0, 2.2f); game.since = 0; } game.wait--; game.since++; who->yaw = game.looking ? home : home + PI;
        if (game.looking && game.since > STATUE_GRACE && std::hypot(p.vx, p.vz) * HZ > STATUE_MOVE) { game.score++; synthSfx(SFX_REWIND, .7f); aberr = 1; burst({p.x, 1, p.z}, 30, {1.4f, .4f, .5f, 0}, 3, 1); if (game.score >= STATUE_LIVES) { endGame(false); break; } w.p.x = game.x; w.p.z = game.z; w.p.vx = w.p.vz = 0; w.p.st = P_FREE; game.looking = false; game.wait = 90; } if (std::hypot(p.x - who->x, p.z - who->z) < 1.9f) { who->yaw = home; endGame(true); } break; }
    case G_TARGETS: for (size_t i = 0; i < straw.size(); i++) { const Cmd& c = straw[i]; bool up = false; for (const Enemy& e : w.e) if (e.on && e.kind == K_DUMMY && e.tx == num(c, 0) && e.tz == num(c, 1) && (e.st != E_DEAD || e.t < STRAW_BACK)) up = true; if (!up) w.dummy(num(c, 0), num(c, 1), num(c, 2, 1), num(c, 3), num(c, 4, 2), num(c, 5, 2)); }
        w.p.bombCd = std::min<int16_t>(w.p.bombCd, GAME_BOMB_CD); if (game.score >= game.goal) endGame(true); else if (game.t > game.time * HZ) endGame(false); break;
    default: waitFor = W_NONE; } }

// ---------------------------------------------------------------- the picture
void Director::drawPlace(Frame& f) {
    float t = (float)now; const Player& p = w.p; V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}, up = cross(right, norm(f.at - f.eye)); auto face = [&](V3 c, float sx, float sy, int kind, V4 col, V4 par = {}) { Fx e; e.c = c; e.u = right * sx; e.v = up * sy; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); }; auto flat = [&](float x, float z, float yaw, float s, int kind, V4 col, V4 par = {}) { Fx e; e.c = {x, .04f, z}; e.u = V3{std::cos(yaw), 0, -std::sin(yaw)} * s; e.v = V3{std::sin(yaw), 0, std::cos(yaw)} * s; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); };
    if (!set.look.real) for (const Gate& g : gates) { if (clean || g.secret || g.door || !holds(g.when)) continue; float yaw = std::remainder(g.yaw, 2 * PI); if (std::fabs(yaw) > GATE_FACE && std::fabs(yaw) < PI - GATE_FACE) yaw = std::copysign(std::fabs(yaw) < PI * .56f ? GATE_FACE : PI - GATE_FACE, yaw); float s = std::sin(yaw), c = std::cos(yaw); f.draws.push_back({thingMesh(TM_GATE), translate({g.x, 0, g.z}) * rotY(yaw), {1, 1, 1, 0}}); for (int k = 0; k < 9; k++) { float u = (k - 4) * .18f, h = 1.05f * std::sqrt(std::max(0.f, 1 - u * u)), sw = .05f * std::sin(t * 1.7f + k * 1.3f); Fx e; e.c = {g.x + c * (u + sw), h, g.z - s * (u + sw)}; e.u = V3{c, 0, -s} * .018f; e.v = V3{0, h, 0}; e.kind = FX_THREAD; e.col = {.50f, .85f, 1.5f, 0}; f.fx.push_back(e); } face({g.x, 1.15f, g.z}, 1.0f, 1.35f, FX_GLOW, {.10f, .22f, .48f, 0}); f.lights.push_back({{g.x + s * .5f, 1.4f, g.z + c * .5f}, {.7f, 1.2f, 2.2f}, 4.6f, .05f, false}); }
    for (const Thing& q : things) switch (q.kind) {
        case TH_THREAD: { float y = .35f + .10f * std::sin(t * 2.2f + q.x); f.draws.push_back({thingMesh(TM_THREAD), translate({q.x, y, q.z}) * rotY(t * 1.3f), {1, 1, 1, 0}}); face({q.x, y + .2f, q.z}, .75f, .75f, FX_GLOW, {.18f, .50f, 1.0f, 0}); f.lights.push_back({{q.x, y + .5f, q.z}, {.5f, 1.3f, 2.4f}, 3.6f, 0, false}); break; }
        case TH_BELL: { bool rest = melody.size() > 1 && var(melody[0]); float a = std::sin(t * 13) * .30f * q.lit; f.draws.push_back({thingMesh(TM_BELL), translate({q.x, 0, q.z}) * translate({0, 1.9f, 0}) * rotX(a * .3f) * translate({0, -1.9f, 0}), {1, 1, 1, 0}}); float l = std::max(q.lit, rest ? .35f : 0.f); if (l > .02f) { face({q.x, 1.25f, q.z}, .9f, .9f, FX_GLOW, V4{.4f, .9f, 1.7f, 0} * l); flat(q.x, q.z, t, .7f + .7f * (1 - q.lit), FX_RING, V4{.45f, .95f, 1.8f, 0} * l, {.09f, 0, 0, 0}); f.lights.push_back({{q.x, 1.5f, q.z}, V3{.6f, 1.4f, 2.6f} * l, 5, 0, false}); } break; }
        case TH_SLAB: f.draws.push_back({thingMesh(TM_SLAB), translate({q.x, -.03f * q.lit, q.z}), {1, 1, 1, 0}}); if (q.lit > .03f) { flat(q.x, q.z, t * .5f, q.v > 0 && !var(slabVar) ? .35f + .70f * q.v / SLAB_HOLD : 1.05f, FX_RING, V4{.45f, .95f, 1.8f, 0} * q.lit, {.10f, 0, 0, 0}); f.lights.push_back({{q.x, .8f, q.z}, V3{.5f, 1.2f, 2.2f} * q.lit, 4, 0, false}); } break;
        case TH_CRACK: if (q.v > 0) { tombRock(f, q); break; } f.draws.push_back({thingMesh(TM_CRACK), translate({q.x, 0, q.z}), {1, 1, 1, 0}}); break;
        case TH_CURTAIN: { float dx = q.x1 - q.x, dz = q.z1 - q.z, L = std::hypot(dx, dz); int n = (int)(L / .16f); for (int k = 0; k <= n; k++) { float u = k / (float)n, x = q.x + dx * u, z = q.z + dz * u, near = clamp(1.6f - std::hypot(x - p.x, z - p.z), 0, 1), sw = (.05f + .25f * near * (p.st == P_DASH)) * std::sin(t * (2 + 9 * near) + k * .9f); Fx e; e.c = {x + sw, 1.25f, z + sw * .5f}; e.u = right * .026f; e.v = {sw * .4f, 1.25f, 0}; e.kind = FX_THREAD; e.col = k % 3 ? V4{.85f, .30f, .42f, .7f} : V4{.62f, .42f, .85f, .7f}; f.fx.push_back(e); } break; }
        case TH_GIFT: {   // it floats just over its stand, and turns. The nearest one is brighter
            const int g = (int)q.v, m = GIFT_MESH[g]; const float d = std::hypot(q.x - w.p.x, q.z - w.p.z), warm = clamp(1.6f - d * .22f, .55f, 1.3f), y = REEL_H + .10f + .05f * std::sin(t * 1.7f + q.x), beat = (.85f + .15f * std::sin(t * 2.4f + q.x)) * warm; const V3 c{q.x, y + .55f, q.z};
            if (m >= 0) f.draws.push_back({thingMesh(m), translate({q.x, y, q.z}) * rotY(.5f * std::sin(t * .8f + q.x)) * scale(V3{1, 1, 1} * (m == TM_SWORD ? .8f : 1.15f)), {1, 1, 1, 0}}); else face(c, .46f, .46f, FX_BALL, V4{.10f, .55f, 2.6f, 1}, {t * 1.6f, 0, 0, 0});
            const bool rare = RARE >> g & 1;   // what comes out of the other drawer is lit in violet, with a second ring that turns the other way
            face(c, 1.7f, 1.7f, FX_GLOW, (rare ? V4{.46f, .18f, .80f, 0} : V4{.14f, .34f, .74f, 0}) * beat); const V4 ring = rare ? V4{1.2f, .55f, 1.9f, 0} : V4{.45f, .95f, 1.8f, 0}; flat(q.x, q.z, t * .5f, 1.0f, FX_RING, ring * (.7f * beat), {.07f, 0, 0, 0}); if (rare) flat(q.x, q.z, -t * .8f, 1.35f, FX_RING, ring * (.5f * beat), {.05f, 12, 1, 0});
            f.lights.push_back({{q.x, 1.7f, q.z + .7f}, (rare ? V3{2.1f, 1.3f, 2.7f} : V3{1.3f, 1.8f, 2.6f}) * beat, 5.5f, 0, false}); break; }
        case TH_ITEM: { const bool blade = q.name == "sword"; f.draws.push_back({thingMesh(blade ? TM_SWORD : TM_BOMBS), translate({q.x, 0, q.z}) * rotY(blade ? .35f : t * .15f) * rotZ(blade ? .13f : 0), {1, 1, 1, 0}}); const float beat = .8f + .2f * std::sin(t * 2.4f); face({q.x, .8f, q.z}, 1.2f, 1.4f, FX_GLOW, V4{.16f, .40f, .80f, 0} * beat); flat(q.x, q.z, t * .5f, .95f, FX_RING, V4{.45f, .95f, 1.8f, 0} * (.6f * beat), {.07f, 0, 0, 0}); f.lights.push_back({{q.x, 1.5f, q.z + .5f}, V3{1.1f, 1.8f, 2.8f} * beat, 5.5f, 0, false}); break; }
        case TH_SEAM: {   // the way is sewn shut: big crossed stitches between two posts; those that are cut hang down
            const float dx = q.x1 - q.x, dz = q.z1 - q.z, L = std::hypot(dx, dz), yaw = std::atan2(-dz, dx), H = 2.1f; for (int k = 0; k < 2; k++) f.draws.push_back({thingMesh(TM_WIRE), translate({k ? q.x1 : q.x, 0, k ? q.z1 : q.z}) * scale({2.2f, 3.7f, 2.2f}), {1, 1, 1, 0}}); const int n = std::max(3, (int)std::lround(L / .9f)), cut = (int)std::lround((SEAM_CUTS - q.v) / SEAM_CUTS * n);
            for (int k = 0; k < n; k++) for (int s = -1; s <= 1; s += 2) { const bool gone = (k * 2 + 1) % n < cut; const float u = (k + .5f) / n, W = L / n * 1.18f, tw = q.lit * .06f * std::sin(t * 47 + k * 2), len = std::hypot(W, H) * (gone ? .45f : 1.f), an = gone ? s * (1.42f + .05f * std::sin(t * 2 + k)) : s * std::atan2(H, W) + tw; const float y = gone ? (s > 0 ? .35f : 2.0f) : .22f + H * .5f; f.draws.push_back({thingMesh(TM_CORD), translate({q.x + dx * u + (gone ? s * W * .4f : 0) * dx / L, y, q.z + dz * u + s * .05f}) * rotY(yaw) * rotZ(an) * scale({len, 1, 1}), {1, 1, 1, 0}}); }
            f.lights.push_back({{(q.x + q.x1) / 2, 1.8f, (q.z + q.z1) / 2 + 1.2f}, V3{1.5f, .75f, .80f} * (1 + q.lit), 4.6f, .05f, false}); break; }
        case TH_BLOOM: f.draws.push_back({thingMesh(TM_BLOOM), translate({q.x, 0, q.z}) * rotY(q.lit) * rotX(.05f * std::sin(t * 1.1f + q.x * 3)) * scale({q.v, q.v, q.v}), {1, 1, 1, 0}}); break;
        case TH_DYE: case TH_RIVER: { const float dx = q.x1 - q.x, dz = q.z1 - q.z, L = std::hypot(dx, dz), yaw = std::atan2(-dz, dx), wide = q.kind == TH_RIVER ? 1.9f : 1.f, full = q.kind == TH_RIVER ? q.lit : 1.f, sunk = -.05f * (1 - full); const int n = std::max(1, (int)std::lround(L)); for (int k = 0; k < n; k++) { const float u = (k + .5f) / n; f.draws.push_back({thingMesh(TM_DYE), translate({q.x + dx * u, sunk, q.z + dz * u}) * rotY(yaw + (k % 2 ? PI : 0)) * scale({1, 1, wide}), {1, 1, 1, 0}}); }
            if (full > .05f) { for (int k = 0; k < n * 3; k++) { const float u = std::fmod(k / (n * 3.f) + t * .55f / L, 1.f), side = (hash2(k, 5) - .5f) * .82f * wide; Fx e; e.c = {q.x + dx * u - dz / L * side, .055f, q.z + dz * u + dx / L * side}; e.u = V3{-dz / L, 0, dx / L} * .012f; e.v = V3{dx / L, 0, dz / L} * (.16f + .14f * hash2(k, 6)); e.kind = FX_THREAD; const float a = full * std::sin(u * PI); e.col = V4{1.5f, .28f, .46f, .25f} * a; f.fx.push_back(e); } f.lights.push_back({{(q.x + q.x1) / 2, .6f, (q.z + q.z1) / 2}, V3{1.5f, .22f, .42f} * full, 2.f + L * .5f, .04f, false}); } break; }
        case TH_LOG: case TH_RIP: { const float dx = q.x1 - q.x, dz = q.z1 - q.z, L = std::hypot(dx, dz), yaw = std::atan2(-dz, dx); const int n = std::max(1, (int)std::lround(L)); for (int k = 0; k < n; k++) { const float u = (k + .5f) / n; f.draws.push_back({thingMesh(q.kind == TH_LOG ? TM_LOG : TM_RIP), translate({q.x + dx * u, 0, q.z + dz * u}) * rotY(yaw + (k % 2 ? PI : 0)), {1, 1, 1, 0}}); } break; }
        case TH_WIRE: { const float dx = q.x1 - q.x, dz = q.z1 - q.z, L = std::hypot(dx, dz), y = .42f, beat = .75f + .25f * std::sin(t * 7 + q.x); for (int k = 0; k < 2; k++) f.draws.push_back({thingMesh(TM_WIRE), translate({k ? q.x1 : q.x, 0, k ? q.z1 : q.z}), {1, 1, 1, 0}}); for (int k = 0; k < 2; k++) { Fx e; e.c = {(q.x + q.x1) / 2, y + .012f * std::sin(t * 31 + k), (q.z + q.z1) / 2}; e.u = V3{dx, 0, dz} * .5f; e.v = up * (k ? .014f : .075f); e.kind = k ? FX_STONE : FX_LINE; e.col = V4{2.6f, .55f, .30f, 0} * (k ? 1.f : .45f * beat); e.par = {1, 0, 0, 0}; if (!k) f.fx.push_back(e); else { e.kind = FX_THREAD; std::swap(e.u, e.v); f.fx.push_back(e); } } f.lights.push_back({{(q.x + q.x1) / 2, .7f, (q.z + q.z1) / 2}, V3{2.4f, .5f, .3f} * beat, 1.5f + L * .6f, .1f, false}); break; }
        default: break; }
    if (game.kind == G_RACE && !course.empty()) { V3 e = course[game.mine]; f.draws.push_back({thingMesh(TM_FLAG), translate(e), {1, 1, 1, 0}}); flat(e.x, e.z, t, 1.7f, FX_RING, {.45f, .95f, 1.8f, 0}, {.06f, 0, 0, 0}); }
    if (game.kind == G_STATUES) if (const Actor* a = actor(game.who)) { bool soon = !game.looking && game.wait < HORIZON; if (soon) { Sprite g; g.sheet = a->sheet; g.pos = {a->x, 0, a->z}; g.yaw = a->yaw + PI; g.scale = SHEETS[a->sheet].scale * a->scale * 1.03f; g.ghost = .9f; g.shadow = 0; g.tint = BLUE; g.anim = {0, 1, 0, 0}; f.sprites.push_back(g); } if (game.looking) f.lights.push_back({{(a->x + p.x) * .5f, 2.f, (a->z + p.z) * .5f}, {3.f, .6f, .5f}, 9, 0, false}); } }

// In the other world: no arch, no ribbon; what is written on a door, and who would answer, in the letters of a film.
void Director::streetUi(Frame& f) {
    if (waitFor != W_EXPLORE || travelT > 0 || bars > .1f) return; const M4 vp = perspective(f.fovY, 1280.f / 720, .3f, f.farZ) * lookAt(f.eye, f.at, V3{0, 1, 0});
    auto say = [&](V3 o, const std::string& s) { const float* m = vp.m; const float cw = m[3] * o.x + m[7] * o.y + m[11] * o.z + m[15]; if (cw < .1f) return; const float x = clamp(640 + 640 * (m[0] * o.x + m[4] * o.y + m[8] * o.z + m[12]) / cw, 130, 1150), y = clamp(360 - 360 * (m[1] * o.x + m[5] * o.y + m[9] * o.z + m[13]) / cw, 50, 600); text(f, 0, 21, x + 1.5f, y + 1.5f, s, {0, 0, 0, .75f}, 1); text(f, 0, 21, x, y, s, {1, 1, 1, .95f}, 1); };
    const int i = listener(); if (i >= 0) { for (const Actor& a : actors) if (a.name == rules[i].who) { const bool thing = a.alphaTo < .01f; say({a.x, thing ? 1.55f : a.name == pushed ? 1.75f : 2.25f, a.z}, thing ? tr("{strike} - look", "{strike} - regarder") : tr("{strike} - talk", "{strike} - parler")); }   /* nobody is there: it is a thing */ }
    else for (const Gate& g : gates) if (g.to != ONWARD && holds(g.when) && std::hypot(g.x - w.p.x, g.z - w.p.z) < DOOR_SEEN) say({g.x, 2.5f, g.z}, tr(g.en, g.fr)); }
void Director::placeUi(Frame& f) {
    const V4 GOLDT{.93f, .72f, .38f, 1}, PALE{.95f, .94f, .90f, 1}, SKY{.55f, .85f, 1, 1}, INK{.012f, .020f, .065f, .86f}; auto rect = [&](float x, float y, float w1, float h, V4 c, float kind = 6, float par = 0) { f.ui.push_back({x, y, w1, h, 0, 0, 1, 1, c, kind, par}); };
    M4 vp = perspective(f.fovY, 1280.f / 720, .3f, f.farZ) * lookAt(f.eye, f.at, V3{0, 1, 0}); auto label = [&](V3 o, const std::string& s, V4 col, float size) { const float* m = vp.m; float cw = m[3] * o.x + m[7] * o.y + m[11] * o.z + m[15]; if (cw < .1f) return; float sx = 640 + 640 * (m[0] * o.x + m[4] * o.y + m[8] * o.z + m[12]) / cw, y = 360 - 360 * (m[1] * o.x + m[5] * o.y + m[9] * o.z + m[13]) / cw + 3 * std::sin((float)now * 4), wd = text(f, 0, size, 0, 0, s, {0, 0, 0, 0}); sx = clamp(sx, wd / 2 + 24, 1256 - wd / 2); y = clamp(y, 40, 620); rect(sx - wd / 2 - 12, y - size * 1.05f, wd + 24, size * 1.5f, INK); rect(sx - wd / 2 - 10, y - size * .95f, wd + 20, size * 1.3f, col, 6, 1.4f); text(f, 0, size, sx, y, s, PALE, 1); };
    if (!clean) if (const Thing* t = knotNear(KNOT_SEEN)) label({t->x, 2.1f + restHeight(*t), t->z}, tr("{strike} - mend", "{strike} - recoudre"), SKY, 20);
    if (waitFor == W_EXPLORE && travelT <= 0) { int i = listener(); if (i >= 0) { for (const Actor& a : actors) if (a.name == rules[i].who) label({a.x, 1.f + 1.25f * a.scale * (a.sheet == SH_KNOT || a.sheet == SH_HARE || a.sheet == SH_CAT || a.sheet == SH_SNAIL ? .35f : 1.f), a.z}, a.alphaTo < .01f ? tr("{strike} - look", "{strike} - regarder") : tr("{strike} - talk", "{strike} - parler"), SKY, 20); } if (!clean && bars < .1f && (place.empty() || now - placeAt > CARD_T)) for (const Gate& g : gates) if (!g.secret && holds(g.when) && std::hypot(g.x - w.p.x, g.z - w.p.z) < (g.to == ONWARD ? ONWARD_SEEN : g.z > w.p.z + 1.5f ? 3.6f : 5.5f)) label({g.x, 3.35f, g.z}, tr(g.en, g.fr), GOLDT, 20); }
    if (waitFor == W_EXPLORE) for (const Thing& q : things) if (q.kind == TH_GIFT) {   // two lines under each: its name, and what it does
        const float* m = vp.m; const V3 o{q.x, 2.15f, q.z}; const bool mine = giftInReach() == &q, told = giftNear(SPEAK_R) == &q; /* from afar, only its name */ const float cw = m[3] * o.x + m[7] * o.y + m[11] * o.z + m[15]; if (cw < .1f) continue; float sx = 640 + 640 * (m[0] * o.x + m[4] * o.y + m[8] * o.z + m[12]) / cw, y = clamp(360 - 360 * (m[1] * o.x + m[5] * o.y + m[9] * o.z + m[13]) / cw, 160, 600) - (mine ? 92 : told ? 62 : 36); const char* const* T = GIFT_TEXT[(int)q.v]; const std::string n = tr(T[0], T[1]), e = tr(T[2], T[3]);
        const float wd = std::max(text(f, 2, 22, 0, 0, n, {0, 0, 0, 0}), told ? text(f, 0, 20, 0, 0, e, {0, 0, 0, 0}) : 0.f), near = clamp(1.7f - std::hypot(q.x - w.p.x, q.z - w.p.z) * .25f, .62f, 1); sx = clamp(sx, wd / 2 + 24, 1256 - wd / 2); V4 a = GOLDT, b = PALE; a.w = b.w = near; rect(sx - wd / 2 - 14, y, wd + 28, mine ? 92 : told ? 62 : 36, {.008f, .014f, .045f, .78f}, 6); if (mine) text(f, 0, 20, sx, y + 80, tr("{strike} - take it", "{strike} - prendre"), {.62f, .86f, 1, 1}, 1); text(f, 2, 22, sx, y + 25, n, a, 1); if (told) text(f, 0, 20, sx, y + 50, e, b, 1); }
    if (!place.empty() && !placeEn.empty()) { float a = clamp((float)(now - placeAt) * 1.2f - .4f, 0, 1) * clamp(CARD_T - (float)(now - placeAt), 0, 1) * clamp(1 - bars * 2, 0, 1); if (a > 0) { V4 c = PALE; c.w = a; text(f, 2, 46, 640, 190, tr(placeEn, placeFr), c, 1); rect(480, 208, 320, 3, {.93f, .72f, .38f, a}, 3); } }
    if (var("threads") > 0 && (!place.empty() || waitFor == W_EXPLORE) && bars < .5f) { std::string s = std::to_string(var("threads")) + " / " + std::to_string(THREADS); float wd = text(f, 0, 22, 0, 0, s, {0, 0, 0, 0}); rect(1280 - wd - 82, 22, wd + 58, 36, {.008f, .014f, .045f, .62f}); rect(1280 - wd - 70, 32, 16, 16, {.40f, .78f, 1, 1}, 4); text(f, 0, 22, 1280 - wd - 44, 47, s, PALE); }
    if (waitFor == W_GAME) { std::string s; float left = game.time - game.t / (float)HZ; if (game.kind == G_ROPE || game.kind == G_TARGETS) s = std::to_string(game.score) + " / " + std::to_string(game.goal) + "     " + std::to_string((int)std::max(0.f, std::ceil(left))) + " s"; else if (game.kind == G_STATUES) s = tr("Caught: ", "Repérée : ") + std::to_string(game.score) + " / " + std::to_string(STATUE_LIVES); else if (game.t <= 126) s = std::to_string(3 - std::min(2, (game.t - 1) / 42)); if (!s.empty()) { float wd = text(f, 0, 30, 0, 0, s, {0, 0, 0, 0}); rect(640 - wd / 2 - 24, 26, wd + 48, 48, {.008f, .014f, .045f, .66f}); text(f, 0, 30, 640, 60, s, GOLDT, 1); } } }

// ---------------------------------------------------------------- a visitor who tries everything (tests)
// Walks over a grid of the ground, so that it finds out what cannot be reached.
bool Director::route(float gx, float gz, float r, Input& in, bool& dash) { return deckRoute(gx, gz, in, dash) || routeFlat(gx, gz, r, in, dash); }
bool Director::routeFlat(float gx, float gz, float r, Input& in, bool& dash) {
    const float C = .30f; struct { float x0, x1, z0, z1; } q{set.x0, set.x1, set.z0, set.z1}; if (set.lanes.empty()) q = {w.b.x0, w.b.x1, w.b.z0, w.b.z1}; if (set.round > 0) { q.x0 = q.z0 = -set.round; q.x1 = q.z1 = set.round; } const int W = (int)((q.x1 - q.x0) / C) + 3, H = (int)((q.z1 - q.z0) / C) + 3; auto cell = [&](float x, float z) { return std::pair<int, int>((int)std::floor((x - q.x0) / C) + 1, (int)std::floor((z - q.z0) / C) + 1); };
    std::vector<uint8_t> ok(W * H, 0); std::vector<uint8_t> soft(set.solids.size(), 0); for (const Thing& t : things) if (t.kind == TH_CURTAIN) for (int i = 0; i < t.solids; i++) soft[t.solid + i] = 1; for (size_t s = 0; s < soft.size(); s++) if (set.solids[s].low) soft[s] = 1;
    for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) { float x = q.x0 + (i - .5f) * C, z = q.z0 + (j - .5f) * C; bool g = set.lanes.empty() ? (set.round > 0 ? std::hypot(x, z) < set.round - .35f : x > q.x0 + .3f && x < q.x1 - .3f && z > q.z0 + .3f && z < q.z1 - .3f) : laneDist(set.lanes.data(), (int)set.lanes.size(), x, z) < -.34f; for (size_t s = 0; g && s < set.solids.size(); s++) if (!soft[s] && std::hypot(x - set.solids[s].x, z - set.solids[s].z) < set.solids[s].r + .34f) g = false; for (int q = 0; g && q < w.nDecks; q++) if (w.decks[q].h > w.p.lvl && std::hypot(x - w.decks[q].x, z - w.decks[q].z) < w.decks[q].r + .3f) g = false; ok[j * W + i] = g; }
    std::vector<int> dist(W * H, -1); std::queue<int> Q; for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) { float x = q.x0 + (i - .5f) * C, z = q.z0 + (j - .5f) * C; if (ok[j * W + i] && std::hypot(x - gx, z - gz) < r) { dist[j * W + i] = 0; Q.push(j * W + i); } }
    static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DZ[8] = {0, 0, 1, -1, 1, -1, 1, -1}; while (!Q.empty()) { int c = Q.front(); Q.pop(); int i = c % W, j = c / W; for (int k = 0; k < 8; k++) { int a = i + DX[k], b = j + DZ[k]; if (a < 0 || b < 0 || a >= W || b >= H || !ok[b * W + a] || dist[b * W + a] >= 0) continue; if (k > 3 && (!ok[j * W + a] || !ok[b * W + i])) continue; dist[b * W + a] = dist[c] + 1; Q.push(b * W + a); } }
    auto me = cell(w.p.x, w.p.z); int best = -1, bd = 1 << 30; for (int b = -2; b <= 2; b++) for (int a = -2; a <= 2; a++) { int i = me.first + a, j = me.second + b; if (i < 0 || j < 0 || i >= W || j >= H || dist[j * W + i] < 0) continue; int d = dist[j * W + i] * 3 + a * a + b * b; if (d < bd) { bd = d; best = j * W + i; } } if (best < 0) return false;
    int c = best; for (int s = 0; s < 3 && dist[c] > 0; s++) { int i = c % W, j = c / W, n = c; for (int k = 0; k < 8; k++) { int a = i + DX[k], b = j + DZ[k]; if (a >= 0 && b >= 0 && a < W && b < H && dist[b * W + a] >= 0 && dist[b * W + a] < dist[n]) n = b * W + a; } c = n; }
    float x = q.x0 + (c % W - .5f) * C, z = q.z0 + (c / W - .5f) * C, dx = x - w.p.x, dz = z - w.p.z, d = std::max(.01f, std::hypot(dx, dz)); in.mx = dx / d; in.mz = dz / d; dash = false; for (size_t s = 0; s < set.solids.size(); s++) if (soft[s] && std::hypot(set.solids[s].x - w.p.x - in.mx * .7f, set.solids[s].z - w.p.z - in.mz * .7f) < .75f) dash = true; return true; }

// Where she is waited for (`near`): round the walls, through what a bomb opens, over what burns. With SOL_LATE it lets time run out.
void Director::nearBot(Keys& k) {
    k.in = Input(); static const int most = [] { const char* v = std::getenv("SOL_LATE"); return v ? atoi(v) : 0; }(); if (doomFor > 0 && botLate < most) return;
    if (place.empty()) { k.in.mx = clamp(nearX - w.p.x, -1, 1); k.in.mz = clamp(nearZ - w.p.z, -1, 1); return; } if (w.tick % 4) { k.in = botHeld; k.in.dash = k.in.bomb = k.in.strike = false; return; } bool dash = false;
    if (!route(nearX, nearZ, std::max(.35f, nearR * .7f), k.in, dash)) for (Thing& t : things) if (t.kind == TH_CRACK && w.canBomb) { const float dx = t.x - w.p.x, dz = t.z - w.p.z, d = std::hypot(dx, dz); if (d < 3.6f) { k.in.mx = dx / d * .3f; k.in.mz = dz / d * .3f; k.in.bomb = w.p.dx * dx + w.p.dz * dz > .9f * d; botHeld = Input(); return; } route(t.x, t.z, 3.3f, k.in, dash); }
    k.in.dash = dash; botHeld = k.in; if (!traps.empty()) k.in = careful(k.in); }

void Director::placeBot(Keys& k) {
    k.in = Input(); k.ok = false; if (travelT > 0) return; bool dash = false; if (w.tick % 4) { k.in = botHeld; k.in.strike = k.in.dash = k.in.bomb = false; return; }
    if (std::hypot(w.p.x - botFrom.x, w.p.z - botFrom.z) > BOT_MOVED) { botFrom = {w.p.x, 0, w.p.z}; botStill = 0; } else botStill++;
    if (w.chair > 0 && waitFor == W_EXPLORE && (botBack > 0 || botStill > BOT_WEDGED)) {   // the chair is held against something round: back, and aside, as anybody would
        if (botBack <= 0) { botBack = BOT_BACKS; botStill = 0; const float cx = w.p.x + w.p.dx * w.chair, cz = w.p.z + w.p.dz * w.chair; float best = 99, ax = -w.p.dx, az = -w.p.dz; for (const Solid& s : set.solids) { const float ox = cx - s.x, oz = cz - s.z, d = std::hypot(ox, oz); if (!s.low && d > .01f && d - s.r < best) { best = d - s.r; ax = ox / d; az = oz / d; } } botHeld = Input(); botHeld.mx = ax * .7f + az * .7f; botHeld.mz = az * .7f - ax * .7f; }
        botBack--; k.in = botHeld; return; }
    auto square = [&] { int near = -1; float nd = BOT_SQUARE; for (size_t s = 0; s < set.solids.size(); s++) if (set.solids[s].low) { const float d = std::hypot(set.solids[s].x - w.p.x, set.solids[s].z - w.p.z); if (d < nd) { nd = d; near = (int)s; } } if (near >= 0) { k.in.mx = (set.solids[near].x - w.p.x) / std::max(nd, .01f); k.in.mz = (set.solids[near].z - w.p.z) / std::max(nd, .01f); } };   // held back along a trunk or a rip, with something in the way of a slanting leap: she faces it squarely
    auto go = [&](float x, float z, float r) { if (across(x) && !walkNow) { x = w.p.x < town::ROAD_MID ? -3.4f : 6.5f; z = town::CROSS_Z; r = .5f; }   /* the lamp first */ bool y = route(x, z, r, k.in, dash) || hop(k.in, dash); if (y && dash && botStill > BOT_STILL) square(); k.in.dash = dash; botHeld = k.in; return y; }; auto lost = [&](const std::string& what) { if (std::find(botLost.begin(), botLost.end(), what) == botLost.end()) { botLost.push_back(what); tells("PLACE %s: cannot reach %s\n", place.c_str(), what.c_str()); } };
    if (waitFor == W_GAME) {
        const Player& p = w.p; if (game.kind == G_RACE) { if (game.leg == 0 && botLeg > 1) botLeg = 1; botLeg = std::max(1, botLeg); V3 g = course[std::min<size_t>(botLeg, course.size() - 1)]; if (std::hypot(p.x - g.x, p.z - g.z) < 1.4f && botLeg + 1 < (int)course.size()) botLeg++; go(g.x, g.z, .8f); k.in.dash = p.dashCd <= 0; }
        else if (game.kind == G_ROPE) { float d = std::hypot(p.x, p.z); if (d > 3.4f || d < 1.6f) { float s = d > 3.4f ? -1.f : 1.f; k.in.mx = p.x / std::max(d, .1f) * s; k.in.mz = p.z / std::max(d, .1f) * s; } for (const Haz& h : w.h) if (h.on && h.kind == H_THREAD) { Haz q = h; for (int i = 0; i <= 7 && q.t > 1; i++, q.t--) { if (q.t > THREAD_TURN) continue; float a = threadAngle(q), off = p.x * std::cos(a) - p.z * std::sin(a); if (std::fabs(off) < .5f) { a = threadAngle(h); off = p.x * std::cos(a) - p.z * std::sin(a); float g = off > 0 ? -1.f : 1.f; k.in.mx = std::cos(a) * g; k.in.mz = -std::sin(a) * g; k.in.dash = true; break; } } } botHeld = k.in; }
        else if (game.kind == G_STATUES) { if (Actor* a = actor(game.who)) if (!game.looking && game.wait > 14) go(a->x, a->z, 1.6f); if (game.looking || game.wait <= 14) botHeld = k.in = Input(); }
        else k.in.bomb = p.bombCd <= 0; return; }
    if (waitFor != W_EXPLORE) return;
    for (Thing& t : things) if (t.kind == TH_WAY && var("refuse") && chapter < 32) { if (!var("asked")) for (Rule& r : rules) if (r.talk && !r.fired && holds(r.when)) if (Actor* a = actor(r.who)) { const int l = listener(); if (l >= 0) { k.ok = true; botHeld = Input(); } else if (!go(a->x, a->z, 1.7f)) lost("talk " + r.who); return; }   /* she has a word with her first */ if (!go(t.x, t.z, .5f)) lost("the door"); return; }   // (`refuse`: a hook for the tests)
    if (var("tryarch") && !place.empty()) for (Rule& r : rules) if (r.talk && !r.fired && holds(r.when)) if (Actor* t = actor(r.who)) { const int l = listener(); if (l >= 0 && rules[l].who == r.who) { k.ok = true; botHeld = Input(); } else if (!go(t->x, t->z, 1.9f)) lost("talk " + r.who); return; }
    if (var("tryarch")) for (Gate& g : gates) if (g.to[0] == '+' && holds(g.when)) { if (!go(g.x, g.z, .5f)) lost("gate " + g.to); return; }   // (`tryarch`: a hook for the tests)
    for (Thing& t : things) if (t.kind == TH_GIFT) { if (giftInReach()) k.ok = barkT < SPEAK_T - BOT_LISTENS; else if (!go(t.x, t.z, 1.2f)) lost("gift"); return; }
    if (!place.empty() && botSide && stash.on && !botBeen.empty() && std::count(botBeen.begin(), botBeen.end(), botBeen.back()) < 2) {   /* the second time, she goes on */ for (Gate& g : gates) if (g.to == "back") go(g.x, g.z, .5f); return; }
    if (place.empty() && !stayFor.empty() && !var(stayFor)) { for (Rule& r : rules) if (!r.talk && !r.fired && !r.when.empty() && holds(r.when)) { if (!go(r.x, r.z, r.r * .6f)) { lost("where they are called back"); r.fired = true; } return; }   /* out first, like anybody */ for (Rule& r : rules) if (r.talk && !r.fired && holds(r.when) && !r.when.empty()) if (Actor* a = actor(r.who)) { const int l = listener(); if (l >= 0 && rules[l].who == r.who) { k.ok = true; botHeld = Input(); } else if (!go(a->x, a->z, 1.7f)) lost("talk " + r.who); return; } lost("whoever calls them back"); return; }
    if (place.empty()) { if (botSide) for (Gate& g : gates) if (g.to != ONWARD && holds(g.when) && std::find(botBeen.begin(), botBeen.end(), g.to) == botBeen.end()) { if (!go(g.x, g.z, .5f)) { lost("gate " + g.to); botBeen.push_back(g.to); } return; } for (Gate& g : gates) if (g.to == ONWARD) { go(g.x, g.z - .5f, .9f); return; } const std::string on = towards(); if (!on.empty()) { for (Gate& g : gates) if (g.to == on) { if (!go(g.x, g.z, .5f)) lost("gate " + on); return; } } lost("the way on"); return; }   // by the arch, as a player would
    if (var("longlife") && stash.on && (place == "flat" || place == "morning" || place.compare(0, 3, "day") == 0)) {   // (`longlife`: a hook for the tests) she stays: the bed every evening
        if (place == "flat" || (place == "morning" && var("eve"))) for (Rule& r : rules) if (r.talk && !r.fired && r.who == "bed" && holds(r.when)) if (Actor* a = actor(r.who)) { const int l = listener(); if (l >= 0 && rules[l].who == r.who) { k.ok = true; botHeld = Input(); } else if (!go(a->x, a->z, 1.2f)) lost("the bed"); return; }
        if (place != "morning") for (Rule& r : rules) if (!r.fired && holds(r.when) && !r.talk) { if (!go(r.x, r.z, r.r * .6f)) lost("the scene of the day"); return; } else if (!r.fired && holds(r.when) && !r.when.empty() && r.when[0] == "!eve") if (Actor* a = actor(r.who)) { const int l = listener(); if (l >= 0 && rules[l].who == r.who) { k.ok = true; botHeld = Input(); } else if (!go(a->x, a->z, 1.7f)) lost("talk " + r.who); return; }
    }
    if (stash.on && chapter != 1) if (const std::string on = towards(); !on.empty()) { for (Gate& g : gates) if (g.to == on) { if (!go(g.x, g.z, .5f)) lost("gate " + on); return; } }   // on her way out of the town
    for (Thing& t : things) { std::string id = "thing " + t.name + std::to_string(t.kind); if (std::find(botLost.begin(), botLost.end(), id) != botLost.end()) continue; if (t.kind == TH_THREAD || t.kind == TH_ITEM || (t.kind == TH_REST && t.v == 0)) { if (go(t.x, t.z, .6f)) return; } if (t.kind == TH_SEAM && w.canStrike) { const float mx = (t.x + t.x1) / 2, mz = (t.z + t.z1) / 2; if (std::hypot(mx - w.p.x, mz - w.p.z) < 1.6f) { k.in.strike = w.p.st == P_FREE; botHeld = Input(); return; } if (go(mx, mz, 1.5f)) return; } }
    if (melody.size() > 1 && !var(melody[0])) for (Thing& t : things) if (t.kind == TH_BELL && t.name == melody[heard + 1]) { if (std::hypot(t.x - w.p.x, t.z - w.p.z) < 1.5f) { k.in.strike = w.p.st == P_FREE; return; } if (go(t.x, t.z, 1.2f)) return; }
    if (tombBot(k) || powderBot(k)) return;
    for (Thing& t : things) if (t.kind == TH_CRACK && w.canBomb) { float dx = t.x - w.p.x, dz = t.z - w.p.z, d = std::hypot(dx, dz); if (d < 3.6f) { k.in.mx = dx / d * .3f; k.in.mz = dz / d * .3f; k.in.bomb = w.p.dx * dx + w.p.dz * dz > .9f * d; botHeld = Input(); return; } if (go(t.x, t.z, 3.3f)) return; }
    if (!slabVar.empty() && !var(slabVar)) { std::vector<Thing*> S; for (Thing& t : things) if (t.kind == TH_SLAB) S.push_back(&t); if (S.size() == 2) { bool out = false; for (const Bomb& b : w.o) if (b.on && b.t > 0) out = true; Thing &A = *S[0], &B = *S[1]; if (out) { go(B.x, B.z, .5f); return; } float dx = B.x - A.x, dz = B.z - A.z, L = std::hypot(dx, dz), sx = A.x + dx / L * 2.4f, sz = A.z + dz / L * 2.4f; if (std::hypot(sx - w.p.x, sz - w.p.z) > .35f) { if (go(sx, sz, .3f)) return; } float ax = A.x - w.p.x, az = A.z - w.p.z, a = std::hypot(ax, az); k.in.mx = ax / a * .2f; k.in.mz = az / a * .2f; k.in.bomb = w.p.dx * ax + w.p.dz * az > .95f * a; botHeld = Input(); return; } }
    int left = 0; for (Rule& r : rules) { if (r.fired || !holds(r.when)) continue; if (r.talk && std::any_of(rules.data(), &r, [&](const Rule& q) { return q.talk && q.who == r.who && holds(q.when); })) continue;   /* they have something else to say first, and it is all they will say today */ float x = r.x, z = r.z, d = r.r * .7f; std::string id = r.talk ? "talk " + r.who : "near " + std::to_string((int)r.x) + "," + std::to_string((int)r.z); if (r.talk) { Actor* a = actor(r.who); if (!a) { lost(id); r.fired = true; continue; } x = a->x; z = a->z; d = a->alphaTo < .01f ? 1.25f : 1.7f; if (cab.left == r.who) { if (gates.empty() || !go(gates[0].x, gates[0].z, GATE_R * 1.5f)) lost("away from " + r.who); return; } /* away from it first, like anybody */ int l = listener(); if (l >= 0 && &rules[l] == &r) { k.ok = true; botHeld = Input(); return; }
            if (l >= 0) if (Actor* o = actor(rules[l].who)) if (o != a) { const float ux = a->x - o->x, uz = a->z - o->z, u = std::max(.01f, std::hypot(ux, uz)); const float sx = a->x + ux / u * BOT_ASIDE, sz = a->z + uz / u * BOT_ASIDE; Input try_; bool leap = false; if (route(sx, sz, .35f, try_, leap)) { x = sx; z = sz; d = .35f; } else if (a->alphaTo < .01f) d *= .7f; } }   /* somebody else stands nearer: go round to the far side of the one she wants */ left++; if (go(x, z, d)) return; if (!w.canStrike || !w.canBomb) continue;   /* she has not got everything yet: later */ lost(id); r.fired = true; }
    if (left) return; for (Gate& g : gates) if (g.to == ONWARD) { if (!go(g.x, g.z - .5f, .9f)) lost("the way on"); return; }
    for (Gate& g : gates) if (holds(g.when) && !route(g.x, g.z, .5f, k.in, dash)) lost("gate " + g.to); int dead = 0; for (Rule& r : rules) dead += !r.fired; for (Gate& g : gates) dead += !holds(g.when); k.in = Input(); tells("PLACE %s done: %zu rules, %zu gates, %zu things left, %d not open, %zu lost\n", place.c_str(), rules.size(), gates.size(), things.size(), dead, botLost.size()); finished = true; }
}  // namespace sol
