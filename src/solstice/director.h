// director.h — runs the story file: places the cast, speaks the lines, starts the
// fights, and turns the World into a picture (st::Frame) and sounds.
#pragma once
#include <map>
#include <string>
#include <vector>
#include <memory>
#include "prompts.h"
#include "regions.h"
#include "sets.h"
#include "between.h"
#include "sim.h"
#include "../stage/synth.h"
namespace sol {
void tells(const char* what, ...);            // one line for the tests. The Director whose game is on television (relay.cpp) says nothing
struct Cmd { std::string op; std::vector<std::string> a; std::string en, fr, whoEn, whoFr, face, react; int cond = 0; std::vector<std::string> when; };   // cond: 1 north ending, 2 home ending; when: ?var !var ?var>=n
const float PUSH_GAP = .69f;                 // from Clare to the chair she pushes: the handles are in her hands
struct Actor { std::string name; float sewing = 1.1f; int sheet = 0; float x = 0, z = 0, yaw = 0, tx = 0, tz = 0, speed = 0; std::string clip = "idle", still = "idle"; double clipAt = 0; float alpha = 1, alphaTo = 1, flash = 0; float scale = 1, lift = 0, shadow = 1, roam = 0, homeX = 0, homeZ = 0, flyT = 40; double flyAt = -1; float viaX = 0, viaZ = 0, lift0 = 0, lift1 = 0, bank = 0; bool curve = false, slides = false; bool fly = false; int turns = 1, turn = 0; /* walks by once in so many rounds */ double roamAt = 0; float wasX = 0, wasZ = 0, trod = 0; double held = 0; /* seconds a passer-by has lost, talking */
    float ice = 0, iceTo = 0, iceV = 1, sink = 0, sinkTo = 0, sinkV = 1; bool vision = false, rides = false; float rises = -1; /* a heap of bones that gets up */ float tossed = -1, tossT = 1, tossX = 0, tossZ = 0, tossH = 0, fromX = 0, fromY = 0, fromZ = 0; };   // after.cpp: the ice round them, how deep in the water they are, a ghost, in the machine, thrown
const float RISING = .9f;   // seconds for a heap of bones to get up
struct Stop { float x, z, pause; std::string clip; };
struct Stroll { std::string who; int every = 1, at = 0; std::vector<Stop> stops; int hurts = 0; };   // zen.cpp: somebody who goes the same way for ever
struct Bud { float x = 0, z = 0, at = 0, yaw = 0, size = 0, k = 0; int key = 0, voice = 0; };   // seep.cpp: a flower that sleeps; at: how far along the way she wakes it; key: its note, 0: it says nothing
struct Queen { bool on = false; std::string var; float x = 0, z = 0, s = 4, k = 0; };
struct Rush { st::V3 a, b; double at = 0; bool round = false; float from = 0, pan = 0; int said = 0; }; struct Fallen { int id; double at; };   // rime.cpp: somebody who goes by; the flakes that she has touched
struct Treat { bool on = false; double at = 0; std::string seller, child; float x = 0, z = 0; };   // treat.cpp: somebody is served at a cart
struct Gaze { bool on = false; float x = 0, z = 0, cone = 1, k = 0, at = 2; double note = 0, lost = 0; int n = 0; uint32_t heard = 0; };   // tarn.cpp: the heart of the lake; k: how long she has been looking; lost: seconds that the slowed world is late
struct TombDoor { float x = 0, z = 0, yaw = 0, lit = 0; int kind = 0; bool known = false; };
struct Tomb { std::vector<TombDoor> doors; std::vector<st::V4> pits; std::string tray, grate, under; float x0 = 0, z0 = 0, x1 = 0, z1 = 0, lx = 0, lz = 0, turned = 0, gx = 0, gz = 0, up = 0; int every = 180, bars = -1, owe = 0, st = 0; unsigned rides = 0; float t = 0, wx = 0, wz = 0, wyaw = 0, sx = 0, sz = 0, hx = 0, hz = 0, ox = 0, oz = 0, drop = 0, dark = 0, blaze = 0, cx = 0, cz = 0, cv = 0; };   // tombs.cpp
struct Part { st::V3 p, v; float life, max, size; st::V4 col; int kind; };
// --- off the main road (places.cpp)
enum ThingKind { TH_THREAD, TH_BELL, TH_SLAB, TH_CRACK, TH_CURTAIN, TH_ITEM, TH_GIFT, TH_SEAM, TH_BLOOM, TH_RIVER, TH_REST, TH_LOG, TH_RIP, TH_WIRE, TH_DYE, TH_WAY, TH_SLEEPER };
// powder.cpp: her father's games with bombs (chapter 0)
struct Keg { float x = 0, z = 0, t = -1, t0 = 1, gone = -1; int from = -1, by = -1, solid = -1; };   // t: the spark that comes; gone: seconds since it burst
struct Drawbridge { std::string var; float x0 = 0, z0 = 0, x1 = 0, z1 = 0, t = -1; };
struct Reel { float x = 0, z = 0, tx = 0, tz = 0, yaw = 0, roll = 0, sunk = 0, shakes = 0; int solid = -1; bool home = false, gap = false; std::vector<st::V3> way; };
struct Nest { std::string var; float x = 0, z = 0; bool gap = false; };
struct Flight { bool on = false; float v = 14, x = 0, y = 0, z = 0, vx = 0, mx = 0, mz = 0, to = 0; };   // flight.cpp
struct Goat { float x = 0, z = 0, yaw = 0, s = 1.6f, nods = 0; int trap = -1; };
struct Marble { bool on = false, heard = false; float x = 0, z = 0, x1 = 0, z1 = 0, t = -1; };   // crag.cpp
struct Powder { std::vector<Keg> kegs; std::vector<Drawbridge> doors; std::vector<Reel> reels; std::vector<Nest> nests; std::vector<st::V4> rails; std::vector<st::V3> isles; std::vector<float> isleR; st::V3 look; float lookT = 0, lookK = 0; int heard = 0; };
const float KNOT_SEEN = 4.5f;   // from how far "mend" is written over a knot, for whoever has lives to mend
struct Thing { int kind = 0; std::string name; float x = 0, z = 0, x1 = 0, z1 = 0, v = 0, lit = 0; int solid = -1, solids = 0; bool done = false; int tries = 0;   /* the bot, towards a knot */ };
struct Gate { std::vector<std::string> when; float x = 0, z = 0, yaw = 0; std::string to, en, fr; bool armed = true, secret = false, door = false; };   // door: a real door (or a hoist) stands there: no arch before it, only its name
struct Rule { std::vector<std::string> when; bool talk = false, in = false, fired = false; std::string who, look; float x = 0, z = 0, r = 2; size_t pc = 0; double since = 0; };   // look: something to look at (details.cpp), and what remembers that she has
enum GameKind { G_NONE, G_RACE, G_ROPE, G_STATUES, G_TARGETS };
struct Game { int kind = G_NONE, goal = 1, score = 0, t = 0, turn = 0, wait = 60, leg = 0, mine = 1, since = 0;   // race: the point the other runs to, and hers
    std::string who; float speed = 5, time = 60, x = 0, z = 0, r = 6; bool looking = false, turning = false, hurt = false; };
struct Stash { bool on = false; World w; std::vector<Actor> actors; std::vector<Rule> rules; std::vector<Gate> gates; std::vector<Thing> low, knots; size_t pc = 0; float reachZ = 0, sewR = 0; int setId = 0, tune = 0, dress = 0; st::V3 cam; std::string left, pushed, beside; };   // the main road, while she is away
const int LESSONS = 1;        // the last chapter that teaches the keys: only there may a fight have something to read in it (advice.cpp)
struct Keys { Input in; bool ok = false, back = false, turnL = false, turnR = false, up = false, down = false, lang = false, holding = false; int turning = 0; };   // turning: the key that turns the camera is still pressed (1: the left one, -1: the right one); holding: the sword or the leap is still pressed

const float WALKER_SAT = .26f, WALKER_UP = 2.45f, WALKER_SEAT = .34f; float walkerY(float evade);   // the belly of the Doctor's machine, sitting and standing; how high he stands in it
struct Machine { bool on = false, wreck = false, high = false, staged = false; float x = 0, z = 0, yaw = 0, vx = 0, vz = 0, up = 0, tilt = 0; struct Foot { st::V3 from, to; float u = 1; } foot[6]; };
struct Dragon { static const int N = 23, COLLAR = 3, WINGS = 7; enum Way { HOVER, TO, ROUND, FAR }; enum Chain { NO_CHAIN, HELD, PEG, CUT }; bool on = false, looks = false; int way = HOVER, chain = NO_CHAIN; st::V3 p[N], vel, goal, from, look, peg, spitTo, head{0, 0, 1}; float size = 1, r = 9, a = 0, u = 0, secs = 1, jaw = 0, flap = 0, spit = 0, roars = 0; std::string who, carries; };   // dragon.cpp
void royalClip(const Enemy& e, float t, float her, st::Sprite& s, const char*& c, float& fps, float& age); int kindNamed(const std::string& s); float captHeight(const Enemy& e, float t); const char* captClip(const Enemy& e); void boneClip(const Enemy& e, double now, const char*& c, float& fps, float& age); void emberClip(const Enemy& e, double now, st::Sprite& s, const char*& c, float& fps, float& age); st::V4 clipAnim(int sheet, const char* name, double now, float age, float fps, float* loop);   // how high the Captain hangs from his chain; what he is doing
const float DYING_TIME = 1.15f;   // seconds between her fall and the moment when time goes back
class Director {
public:
    std::vector<std::string> earned; void feats(); bool mayTell() const;   // the achievements (feats.h)
    bool botEats = false, botReads = false; std::vector<std::string> journal; std::string build;   // what main.cpp keeps on this machine (Director::note); when this program was made
    std::string gallery;   // two portraits to look at, for tests: name:expression,name:expression
    bool load(const char* path);
    void title();
    void startChapter(int n, bool fresh = true);
    std::string bookmark() const; void bookmark(const std::string& s); bool canGoOn() const; void goOn(); bool poses() const; int photo = -1;   // where she was (bookmark.cpp): main.cpp keeps it
    bool hisGame() const; std::string his(const char* what) const; void catResumes(const std::string& memory_, const std::string& mark_);   // the game of the cat keeps its own (catgame.cpp)
    bool choosing() const { return mode == M_TITLE || paused; }   // the arrows choose
    void escape();                               // once: pause; again: go on
    void resumePlay() { paused = false; }
    bool canQuit = false, quits = false; void askToQuit(); void lookAway();   // an installed game: ESC on the title asks whether to leave it; the window is no longer in front: a pause
    void unplugged();                            // the pad in use is gone: wait for her
    int  device = D_KEYS; bool silent = false; std::string speed;   // speed: written in the corner (SOL_FPS). What the player holds (prompts.h); the browser still holds the sound back
    void tick(const Keys& k);                    // 1/60 s
    void compose(st::Frame& f, int w, int h);
    bool french = false; bool bot = false, masher = false, slowBot = false, stillBot = false, hastyBot = false, botHome = false, botStraight = false; Input slowIn; uint32_t luck = 0; bool hastyWas = false, hastySees = false; int unlocked = 0, resume = 0;   // resume: the chapter the title offers first
    int  chapterNow() const { return chapter; }
    bool onTitle() const { return mode == M_TITLE; }
    std::string where() const { return onTitle() ? "title" : (place.empty() ? std::string("road") : place) + " ch=" + std::to_string(chapter); }   // for the journal
    bool paused = false; int turned = 0;   // in eighths: how each place opens, to film it aslant (SOL_TURN)
    bool lowDuels = false;   // the fights seen from near the ground: a trial
    int  refused = 0, learns = 0, lives = 0;   /* SOL_LEARN, SOL_LIVES */  bool finished = false, clean = false;   /* SOL_CLEAN */  bool demo = false; int lastChapter() const;   // demo.cpp
    double now = 0, keysAt = -99;                // TAB: when the keys were changed, so that the screen says so
    void pace(bool last = false);   // pace.cpp: what happens to her, for scripts/pacing.py
    std::string status() const;
    std::string memory() const; void forgetAll() { vars.clear(); } void remember(const std::string& s); void dates(); void goesBack(int n); void forgetsPuzzles(); static const int UNDATED = -1;   // what she has found and done, for good
    void visit(const std::string& place);        // tests: straight into a place
    bool botSide = false;                        // the bot looks behind every gate of the road, and comes back
private:
    enum Mode { M_TITLE, M_PLAY, M_DYING, M_REWIND, M_OVER, M_CREDITS };
    std::vector<Cmd> cmds; size_t pc = 0; int mode = M_TITLE; int chapter = 0, menu = 0; float modeT = 0;
    World w; Vision vis, alt; Between B, ghosts[4];   /* what is drawn of the world, and of its futures */ Set set; int setId = -1; int meshA = -1, handMesh = -1, gearMesh = -1; std::vector<Actor> actors; std::vector<Ev> evs; std::vector<Part> parts; struct Chunk { st::V3 p, v; float a = 0, s = .1f; double at = 0; }; std::vector<Chunk> chunks;   // of the ice that held her
    bool real() const { return set.look.real && sewn > REAL_ENDS; } static constexpr float REAL_ENDS = .5f;   // the other world (chapter 8), until it comes undone: printed letters, no music, only noises
    int din = -1; void noises();                               // and those are made here
    struct Bookmark { int chapter = 0; std::string op; int nth = 0; bool done = false, placed = false; int north = 0; float x = 0, z = 0; std::string at, left; size_t pc = 0; } mark; enum { P_STAY, P_LEAVE, P_AGAIN, P_QUIT, P_PICKS }; int picks() const { return canQuit ? P_PICKS : P_QUIT; }   /* the last one only in an installed game */ int pick = P_STAY; bool sure = false, leaving = false; size_t storyEnd = 0; size_t chapterAt(int n) const; void passes(size_t at); void stands(); void seek(size_t to); void unsay();   // done: the fight is won, the walk is over; at: a place off the road, entered by `left`
    // waiting
    float stillT = 0, barMax = 0, lastPaw = 0; double foughtAt = -9; float waitT = 0; int waitFor = 0; float reachZ = 0; int fightLeft = 0; float nearX = 0, nearZ = 0, nearR = 0; float shineX = 0, shineZ = 0, shineK = 0; bool shine = false, shineGreen = false;   /* a small light where she is expected (`shine X Z`) */ float walkX = 0, walkZ = 0; double lineAt = 0; bool lineDone = false; int curLine = -1; bool struck = false; int slips = 0, rushes = 0; double fightSince = 0;
    // picture
    int turnKey = 0, turnFor = 0, spin = 0;   /* the key that turns, since when, and which way the camera goes on turning */ struct Glide { st::V3 v{0, 0, 0}; float d = 0, yaw = 0, turn = 0; } glide;   /* the short films only */ float camDist = 12, camDistTo = 12, camPitch = .5f, camPitchTo = .5f, camYaw = 0, camUp = 0, camUpTo = 0; int camQ = 0;   /* camQ: in eighths of a turn (CAM_STEP); turned: how each place opens, to film it aslant (SOL_TURN) */ int camMode = 0; st::V3 camAt, camFix; float bars = 0, barsTo = 0, sewn = 1, sewTo = 1, sewSpeed = 1; st::V4 fade, fadeTo; float fadeSpeed = 1; float shake = 0, sightK = 0, rewindK = 0, hitstop = 0; float boundsBack[4] = {0, 0, 0, 0}; float cardT = -1; float aberr = 0;
    std::string hintEn, hintFr, barkEn, barkFr, barkWhoEn, barkWhoFr, bossEn, bossFr, thinkEn, thinkFr; float hintT = 0, barkT = 0, thinkT = 0; double lastBlip = 0; std::string tagEn[2], tagFr[2];   // 0 over the nearest foe, 1 over his ghost
    struct Bust { int id = -1, expr = 0, tex = -1, back = -1, map = -1, cell = 0, was = 0; float in = 0, lit = 0, talk = 0; double turned = -9; float turn = .1f; bool on = false; }; Bust bust[2], peep[4]; struct Close { bool on = false; float s = 1, x = 0, y = 0, lit = 1, drift = 0, t = 0; } closer[2]; bool closeCut = false; bool closeCommand(const Cmd& c);   /* `close`: a face from very near, for a film (tools/steam/teasers) */ void showBust(int side, const std::string& who, const std::string& expr);   // 0 Clare, 1 whoever she talks to
    std::vector<std::pair<std::string, std::string>> nextHints; int missed = 0; struct Advice { std::string en, fr; float t = 0, left = 0; bool on = false, cat = false; int late = -1, told = 0; std::vector<int> toldLate; } advice; bool wordless() const; int hintPc = -1; bool hintOurs = false; bool ours() const; bool adviceTick(Keys& k); void adviceUi(st::Frame& f);   /* advice.cpp: nothing to read in a fight; after a defeat the world waits while one is told */   // each mistake shows the next one; cuts wasted on Hiri
    struct HpBark { int hp; int cmd; bool done; }; std::vector<HpBark> hpBarks;
    std::vector<int> downs; size_t downsUsed = 0; std::vector<int> helds; size_t heldsUsed = 0;   // and what the Doctor cries when the ice shuts on him (barkheld, each in turn, again and again)
    bool panics(const Enemy& e) const { return e.kind == K_MAD && (e.st == E_STUN || (w.grand == K_MAD && w.bitten)); }
      // what she says when Desiris is thrown on her back (barkdown)
    std::vector<int> fallNow, fallNext; size_t fallUsed = 0;   // what is said after a defeat, in this fight and in the next one (barkfall)
    bool flake = false; float flakeIn = 0, flakeTalk = 0; st::V3 flakeP;   // the snowflake of Desiris, near Clare's shoulder
    struct Land { st::V3 p; float yaw; double at; bool foe; uint8_t side; }; std::vector<Land> lands;
    struct Mark { float x, z, yaw; }; std::vector<Mark> marks;
    struct Wake { int sheet; st::V3 p, v; float burst; double at; }; std::vector<Wake> wakes; void trail(st::Frame& f); void busts(st::Frame& f);   // how each body was moving: its hair and cloak follow
    // time
    std::vector<World> past; World save; size_t savePc = 0; bool canRewind = false; float rewindPos = 0; int deathsHere = 0; int wounds[MAX_E] = {0}, twinsLeft = 0; int hpMax = PLAYER_HP; std::vector<HpBark> saveBarks; std::string saveHint[2]; std::vector<std::pair<std::string, std::string>> saveNext;   /* the lesson of a fight starts again with the fight */
    // the dream, recorded, and the last cut
    struct Rec { float x, z, yaw; uint8_t st; int16_t t; }; std::vector<Rec> rec; bool recording = false; float recCutX = 0, recCutZ = 0; int finaleT = -1, throwT = 0; bool giants = false, unlit = false, fork = false, holdFoes = false, ending = false; int north = 0; struct Colossus { float z = 0, from = 0, to = 0, hand = 999, over = 0; int beat = -1; bool landed = true; } colossus[2]; double peepTill[4] = {-9, -9, -9, -9}, peepAt = 0; int peepNext = 0; void liesTick(); void liesDraw(st::Frame& f); int liesAt = -1;   // the ten swords of Amblico: lies.cpp
    std::vector<int> fells; size_t fellsUsed = 0; Bust yell; double yellAt = -99; bool yelled = false; bool shouts(); void shoutUi(st::Frame& f);   // shout.cpp: what is said by whoever is thrown to the ground and has no great technique (barkfell)
    int overs = 0; bool overNow = false; struct Lost { size_t pc = 0; int n = 0; } lost; void fightAgain(); bool greatFight() const; int lastAt() const; bool lastChance() const; int livesLeft() const; float dyingFor(float usual) const; float goesBackTo() const; bool snaps(); void overTick(const Keys& k); void overLook(st::Frame& f); void overAlone(st::Frame& f); void overUi(st::Frame& f); bool overWords(st::Frame& f);   // over.cpp: the last chance, and the game over
    struct Late { bool on = false; int seen = 0, said = -1; float saidAt = 0, trod = 0; Set set; std::vector<int> kept; } late; std::vector<Cmd> lateSays; bool lateNow() const; float lateAsks() const; void lateBegin(); void lateEnd(); void lateTick(const Keys& k); void lateFrame(st::Frame& f); void lateUi(st::Frame& f);   // late.cpp: the game over after the White City
    float skyK = 0; bool skipping() const; void skipTick(); void ropeEv(const Ev& e, st::V3 p); void ropeDraw(st::Frame& f); void skipLook(st::Frame& f); void skipUi(st::Frame& f);   // skip.cpp: the skipping rope
    void giantsCome(); void giantsTick(); void giantsDraw(st::Frame& f); void giantsLaugh(st::Frame& f); void laugh(int q, float secs, bool sly = false); struct Poppet { double at = -99, in = -99, off = -99; int by = 0, kind = 0; } doll; std::vector<int> pins; size_t pinsUsed = 0; void poppetEv(const Ev& e, st::V3 at); void poppetDraw(st::Frame& f); void openings(st::Frame& f); void guardUi(st::Frame& f); double fullAt = -9; bool fellCasts();   /* guard.cpp */  bool dolled() const, laughs() const; int grinOf(int id) const;   /* the doll of Clare; what is said when it is taken out (barkdoll, each once) */    // the bridge: giants.cpp
    st::V3 lastStep; int stepSide = 0; double deathAt = 0;

    // the places (places.cpp)
    std::map<std::string, int> vars; std::string place, theme, placeEn, placeFr, travelTo, slabVar; std::vector<Lane> lanes; std::vector<Prop> props; std::vector<Gate> gates; std::vector<Rule> rules; std::vector<Thing> things; std::vector<std::string> melody; std::vector<st::V3> course; std::vector<Cmd> straw; std::string ruleWho; Stash stash; Game game; std::vector<Trap> traps; std::string onEn, onFr; st::V3 exitAt;   /* the machines of a dungeon (dungeon.cpp); what is written on the next way on */
    float travelT = 0; double placeAt = -99, sightAt = 0; int tuneStep = -1, heard = 0, tune = 0; std::string pushed, beside, heeds, stance; st::V3 lookTo; bool looks = false; float headK = 0; /* whom they look at while the chair stays where it is; how far the head has turned */ double stanceAt = 0; int dress = 0; float rolled = 0, rollX = 0, rollZ = 0, jolt = 0, ledX = 0, ledZ = 0;   // what she pushes, what she wears
    bool inRule = false, ruleTalked = false; uint8_t hers[4] = {1, 1, 1, 1};   /* what she can do, given back after a rule: sword, bombs, leap, Sight */ std::string slipEn, slipFr; size_t explorePc = 0; st::V3 ruleCam; Input botHeld; int botLeg = 0, botStill = 0, botBack = 0, jam = 0, jamLives = 0; st::V3 botFrom, jamAt; std::vector<std::string> botBeen, botLost;
    float keenK = 0; float keen() const;   // the great moments of the fight against the Doctor are seen from lower down and nearer (walker.cpp)
    Machine crab; bool walkerCmd(const Cmd& c); void walkerTick(); void drawWalker(st::Frame& f); void drawBolts(st::Frame& f); double criedAt = -9; void cries(st::V3 at);   /* the Doctor loses his head */ double zapped = -9;   /* when his lightning threw Desiris */   // walker.cpp: the machine of the Doctor
    Dragon drake; bool dragonCmd(const Cmd& c); void dragonTick(); void drawDragon(st::Frame& f); void links(st::Frame& f, st::V3 a, st::V3 b, float slack, float ground) const; st::V3 captFist(float x, float y, float z, float yaw, const char* clip) const;   // dragon.cpp
    struct Omen { double birdsAt = -99; bool birds = false, real = false, down = false; int heard = 0; bool house = false, burns = false, ruin = false; float x = 0, z = 0, yaw = 0, s = 1, k = 0, ripe = 0; double shadeAt = -99; } omen; struct Blaze { float x, z, s; bool seen; }; std::vector<Blaze> blazes; struct Wheel { bool on = false, lit = false, seen = false; float x = 0, z = 0, yaw = 0, x1 = 0, z1 = 0, secs = 0, k = 0; double at = 0; } wheel; void fireWheel(st::Frame& f, st::V3 p, float yaw, float roll, float in, float lit, bool seen); float doomT = 0, doomFor = 0, saveDoom = 0, smokeK = 0, smokeTo = 0; int botLate = 0, links_ = 0; bool omenCmd(const Cmd& c); void omenTick(); void omenDraw(st::Frame& f); st::V4 omenCol() const;   // omens.cpp: what Clare sees that is not a blow
    std::vector<Bud> buds; Queen queen; bool seepCmd(const Cmd& c); void seepTick(); void seepDraw(st::Frame& f) const;   // seep.cpp: the flowers under the city
    double thawAt = -1; std::vector<Rush> rushes_; std::vector<Fallen> snowDown; bool rimeCmd(const Cmd& c); void rimeTick(); void rimeDraw(st::Frame& f) const; void spikesDraw(st::Frame& f) const; bool iceWave(st::Frame& f, const Soft<Haz>& h) const;   /* spikes.cpp: what stands in a hole of the ice */   // rime.cpp: the road to the lake
    struct Salute { bool waits = false, on = false; float x = 0, z = 0; double lit = -1, up = -1; int heard = 0; } salute; bool saluteCmd(const Cmd& c); void saluteTick(); void saluteDraw(st::Frame& f);   // salute.cpp: the last bomb of her father
    struct Scare { double at = -99, taken = -99; float turn = 0, wake = 0; bool moved = false; } scare; bool scareCmd(const Cmd& c); void scareTick(); void scareDraw(st::Frame& f);   // scarecrow.cpp: he lifts his sickle
    void maizeEvent(const Ev& e); struct Field { std::vector<st::V3> flats, mown; st::V3 pup[2], to, from, trodden{0, 0, 99}, rustled{0, 0, 99}; bool pups = false, fleeing = false, dollGone = false; double giggled = -9, flushAt = -99; float rise = 0; } field; void maizeLook(float& d, float& pitch, float& up, st::V3& at); bool maizeCmd(const Cmd& c); void maizeTick(); void maizeDraw(st::Frame& f) const;   // maize.cpp: the great field
    Treat treat; bool treatCmd(const Cmd& c); bool treatStops(const Actor&) const; void treatTick(); void treatDraw(st::Frame& f) const;   // treat.cpp
    Gaze gaze; bool tarnCmd(const Cmd& c); void tarnTick(); void tarnLook(float& d, float& pitch, float& yaw, float& up) const; bool tarnTrap(st::Frame& f, const Trap& q, float k) const; void tarnDraw(st::Frame& f) const;   // tarn.cpp
    void catTick(); bool catStill() const; bool catOwn = false; struct Notes { std::vector<int> lines; int told = 0, hp = -1; float idle = 0; bool spoke = false, seated = false; } notes; bool catLooksOn() const; void catSits(Actor& c); bool catSays(); void catNotices(); std::vector<int> chats; int chatted = 0; void catSpeaks(int cmd, float from); bool catChat(const Keys& k); void forgetSheet(int s); struct Mend { bool on = false; double since = 0, last = 0; float x = 0, z = 0; int sewn = 0; } mend; bool fresh = true; bool mends() const; int livesAtPause() const; Thing* knotNear(float within = 0); void mendTick(Keys& k); bool mendBot(Keys& k); void mendDraws(st::Sprite& s) const; float restHeight(const Thing& t) const;   /* mend.cpp */   /* catsees.cpp */
    // the game of the cat (catgame.cpp)
    struct Ninth { bool on = false; float t = 0; } ninth; std::string kept[2], finger; bool hisAgain = false, comes_ = false; int herJam = 0; float waited_ = 0, looks_[MAX_E] = {0}; double bellTaken = -99, pushedAt = -99;
    bool alone() const, catDeaf(const Cmd& c) const, catFirst(const Keys& k), catUi(st::Frame& f, float hud); int catCmd(const Cmd& c); void catBegins(), catLeaves(), catJoins(), catLoses(const char* why), catDrives(Keys& k), catWaits(Input& in), catEv(const Ev& e, st::V3 p), catDraw(st::Frame& f), ninthLook(st::Frame& f); Input herFight(); st::V3 catLook(st::V3 want) const; float eyes(int i, float yaw);
   // cat.cpp: Mochi, when he goes with her
    Flight flight; bool flightCmd(const Cmd& c); void flightSteer(Input& k); void flightTick(); void flightDraw(st::Frame& f) const; st::V3 onBack(float u, float side, float* y = nullptr) const;   // flight.cpp: on the back of the whale
    std::vector<Goat> herd; Marble marble; uint32_t cragHeard = 0; bool cragCmd(const Cmd& c); void cragTick(); bool cragTrap(st::Frame& f, const Trap& q, float k) const; void cragDraw(st::Frame& f) const;   // crag.cpp: the striped mountain
    Powder powder; bool powderCmd(const Cmd& c); float powderUp(float x, float z) const; void powderEvent(const Ev& e); void powderTick(); void powderDraw(st::Frame& f) const; bool powderBot(Keys& k); st::V3 powderLook(st::V3 want); void bang(Keg& k); void blastAt(float x, float z); void bridged(Drawbridge& d); void nested(Reel& r, const Nest& q);   // powder.cpp: what bombs are for
    Tomb tomb; bool tombCmd(const Cmd& c); void looksOut(st::Sprite& s) const; void tombEvent(const Ev& e); void tombTick(); bool tombBusy() const; bool tombBot(Keys& k); st::V3 trayAt(float t) const; void tombRock(st::Frame& f, const Thing& q) const; void tombDraw(st::Frame& f) const;   // tombs.cpp: under the city
    std::vector<Stroll> strolls; bool zenSaid = false; uint32_t zenHeard = 0; bool strollCmd(const Cmd& c); void zenTick(); void zenProof() const; bool zenTrap(st::Frame& f, const Trap& q, float k) const; void zenDraw(st::Frame& f) const;   // zen.cpp: the monks
    void royalShots(st::Frame& f) const;   // kings.cpp
    struct Grind { bool on = false; float v = 0, turn = 0; int heard = 0; } grind; bool millCmd(const Cmd& c); void millTick(); void millDraw(st::Frame& f) const;   // mill.cpp: the mill at the end of the field
    std::vector<float> row; uint32_t workHeard = 0; bool worksCmd(const Cmd& c); void worksTick(); bool worksTrap(st::Frame& f, const Trap& q, float k) const; void worksDraw(st::Frame& f) const;   // works.cpp: the workshop
    bool emberTrap(st::Frame& f, const Trap& q, float k) const; void emberDraw(st::Frame& f) const; void emberEv(const Ev& e, st::V3 p, float pan);   // embers.cpp: the burnt wood
    bool strayLook(const SoftEnemy& e, st::Sprite& s) const; void strayDraw(st::Frame& f) const; void strayEv(const Ev& e, st::V3 p, float pan); void rank(float x0, float z0, float x1, float z1, int n, float yaw);   // strays.cpp: what flies, what is not seen, what is somewhere else
    struct Hops { std::string who; std::vector<int> path; size_t at = 0; float t = 0; st::V3 from; }; std::vector<Hops> hops; struct Romp { bool on = false; std::string a, b; float x = 0, z = 0, r = 2, t = 0, turn = 0; } romp; float deckY = 0; bool deckCmd(const Cmd& c); void layDecks(); void deckTick(); bool deckRoute(float gx, float gz, Input& in, bool& dash); bool routeFlat(float gx, float gz, float r, Input& in, bool& dash);   // decks.cpp: platforms
    std::vector<Lane> pools; bool lavaCmd(const Cmd& c); void lavaEv(const Ev& e, st::V3 p, float pan); bool lavaTrap(st::Frame& f, const Trap& q, float k) const; void lavaDraw(st::Frame& f) const; float lavaLate() const; float lavaUnder(const World& W) const; bool rash() const; bool hop(Input& in, bool& dash);   // lava.cpp: the mountain that burns
    float leanK = 0; st::V3 leanAt; void detailTick(); void detailDraw(st::Frame& f) const; st::V3 leanTo(float& d) const;   // details.cpp: what there is to look at on the way
    bool aloud = false; double aloudAt = 0; bool mouthNow(float& open, float& wide) const;   // whoever is talking is also heard: the lips follow the voice (voice.cpp)
    void voice(const Cmd& c);   // voice.cpp: a few words said aloud, in the White City; and all that the kind man says, on the lake already
    bool atNine() const; bool supperCmd(const Cmd& c); bool catchTick(); void catchBot(Input& in); struct Falling { int what = 0; float x = 0, z = 0, at = 0, lead = 1; bool blind = false; int st = 0; float t = 0; }; std::vector<Falling> falls; float fallT = 0, doorK = 0; int streak = 0, caught = 0, broken = 0; bool atDoor = false; void supperTick(); void supperPace(Input& in) const; float supperGait() const; void supperDraw(st::Frame& f); void supperSizes(st::Frame& f) const;   // supper.cpp: Clare at nine, three evenings
    float iceK = .08f; bool swordKept = false; int calm = 0; double firstAt = -9; bool firstGreat = false; struct Crit { st::V3 p; double at; float big; }; std::vector<Crit> crits; static constexpr double FIRST_LANDS = .35; float critical(st::V3 p); void flashDraw(st::Frame& f); /* flash.cpp: how the first cut is seen */ void sheathe(bool heard = true); int robe(const Player& p, int st) const;   // most of the time her sword is in its sheath (sim.h, FIRST_K); swordKept: `sword out`, a scene in which it stays in her hand; calm: how long nobody has been left to fight
    bool puppets = false, crashed[2] = {false, false}; float dropped[2] = {-1, -1}, fell = -1, fellFor = 5; st::V3 fellAt; float puppetZ() const; float mendFrom = -1; double mendAt = -1; struct Crown { bool on = false; float t = 0; int rung = 0; st::V3 from, to; std::string who; st::V3 at; } crown; double endAt = -1; /* when the last word was written */ bool epilogue = false; /* after the credits */ void leaveCredits(); public: void startEpilogue(); private: bool afterCmd(const Cmd& c); void afterTick(); void afterBody(const Actor& a, st::Sprite& s) const; void afterDraw(st::Frame& f);   // after.cpp: what becomes of those she has beaten
    bool trapCmd(const Cmd& c); void drawTraps(st::Frame& f); void restTick(Thing& t); Input careful(Input in) const;   // dungeon.cpp
    int aged(int sheet) const; int var(const std::string& n) const; bool holds(const std::vector<std::string>& w1) const; int baseHp() const; uint32_t giftsNow() const; Thing* giftNear(float r); Thing* giftInReach(); void takeGift(Thing& t); int shown = -1; int drawer() const; void hangGift(float x, float z, bool all); std::string giftName(int g) const; bool placeCmd(const Cmd& c, bool& go); void install(uint32_t seed); void leave(const std::string& to); void travel(); void fire(Rule& r); int listener() const; void solved(const std::string& v); void wander(Actor& a);
    double fallAt = -1; int fallen = 0; void townDraw(st::Frame& f); void townTick(); int townDin(bool indoor) const; float atHome() const; std::string towards() const, todays(const std::string& to) const; static std::string usual(const std::string& at);   // city.cpp
    struct Drop { st::V3 p, v; float life, max, size; int kind; }; struct Ripple { st::V3 p; double at; float k; }; std::vector<Drop> drops; std::vector<Ripple> ripples; unsigned drip = 0; double swish = -9;   // puddles.cpp: water thrown up by a wheel (kind 1: mist), rings on a puddle
    void splash(float x, float z, float way, float v, float dt, double& swish); void puddles(float dt); void puddlesDraw(st::Frame& f);
    std::vector<Car> cars; bool red = false, walkNow = false; double redAt = -99; float hush = 1, doorsK = 0; std::string stayFor; void traffic(); void trafficDraw(st::Frame& f); void partyDraw(st::Frame& f); void partyShade(st::Frame& f); struct Flock { double upAt = -1, downAt = -1; int turn = 0, heard = 0; } flock; void pigeonsDraw(st::Frame& f); void bonesHeard(st::Frame& f); float harpAt = -1; /* pigeons.cpp */ std::vector<int> heckles; size_t hecklesUsed = 0; double inBeam = -1, heckledAt = -99; /* somebody walks in front of the film */ double reelAt = 0; float filmT = 0; int filmStep = 0; /* the film of party.cpp */ bool across(float x) const;   // the cars of the street and the lamp they obey; the doors of the clinic; what Clare still has to do before she leaves (`stay VAR`)
    struct GlassFace { int cell = 0, was = 0; double at = -9, until = 0; std::string want = "calm"; };   // somebody in a drawing of their face, with an expression that lasts for a while
    struct Relay { bool on = false, lit = false; float k = 0, t = 0, warm = 0, snow = 0, dim = .9f; int phase = 0, tries = 0, plan = 0, duel = 0, hp = 0, foe = 0, hurts = 0; bool cast = false, iced = false, low = false; double since = 0, saidAt = -99, askAt = -99, chatAt = 0; std::vector<int> kept, count, aside; std::vector<std::string> told; int remark = -1, saying = -1; double remarkEnd = 0, sayingEnd = 0; struct Line { int who, cmd; double at; }; std::vector<Line> chat; uint32_t seed = 11; GlassFace him, me, her; std::shared_ptr<Director> air; std::shared_ptr<st::Frame> picture; } relay;   // the game that somebody plays on the television of the hifi shop (relay.cpp)
    void startRelay(); void leaveRelay(bool back = true); bool relayTick(Keys& k); void relayBegins(); void relayTry(); void relayRoad(); void relayDuel(); void relayWatches(); void relayEvent(const char* what, bool surely = false); void relaySays(const char* what, bool surely); void relayChats(const char* what, int n = 1); void relayFrame(st::Frame& f); void relayStream(st::Frame& f); bool faceUp(st::Portrait& p, GlassFace& g, const char* name, bool talks, bool heard); void wears(GlassFace& g, const std::string& e, float secs); float relayRandom();
    struct Cab { bool on = false; int game = 0; float k = 0; double since = 0; std::string left; } cab; void startArcade(const std::string& name); void leaveArcade(); bool arcadeTick(Keys& k); void arcadeUi(st::Frame& f);   // a machine she plays on (arcade.cpp)
    struct Bag { bool open = false, near = false; int at = 0; float k = 0; double since = -9, eaten = -9; int bites = 0; } bag; size_t mealOf(const std::string& what) const; std::vector<const Cmd*> carried() const; bool bagTick(Keys& k); void bagUi(st::Frame& f);   // what they carry, over there (bag.cpp)
    void exploreTick(Keys& k); void thingsTick(); void showsIt(Actor& m); void hurdle(int kind, float x0, float z0, float x1, float z1); float over(float x, float z) const; float herGround(float x, float z) const { return set.look.real && theme == "square" ? over(x, z) : deckY + powderUp(x, z); }   /* the ramp of the museum: on the sand she is already drawn where she stands */ bool aloft = false; void thingEvent(const Ev& e); void startGame(const Cmd& c); void endGame(bool won); void gameTick(); void drawPlace(st::Frame& f); void placeUi(st::Frame& f); void streetUi(st::Frame& f); void besideHer(); bool route(float gx, float gz, float r, Input& in, bool& dash); void placeBot(Keys& k); void nearBot(Keys& k);

    // the great techniques (arcana.cpp)
    st::V3 walkFrom; int walkStill = 0; bool walkLeap = false;   // W_WALK: where she last made headway, and for how long she has not
    struct Show { bool on = false; float aside = 0; int cmd = -1, who[2] = {-1, -1}, grand = -1, var = 0; char join = 0; bool second = false; int stage = 0; float t = 0; st::V3 at; } show;   // join: '+' two together, '>' the second one breaks the first, '/' the second one straight after the first (`second`: it is her turn)
    float lowK = 0, waveT = -1; st::V3 waveAt, waveCol;   // how low the camera is; the ring that runs over the ground afterwards
    void startArcana(const std::string& names, int cmd, bool grand); void foreseesArcana(const std::string& called); void standAside(); void arcanaTick(const Keys& k); void arcanaLook(st::Frame& f); void arcanaBodies(st::Frame& f); void arcanaUi(st::Frame& f); bool caster(int who, st::V3& p) const;

    // a scene looked at from the ground (arcana.cpp), for as long as the story wants
    struct Lens { bool on = false; st::V3 at, to; float d = 4, dTo = 4, h = 1, hTo = 1, k = 0; } lens; bool slapLow = false; void lensLook(st::Frame& f); void thud(const Actor& a);

    struct Page { std::string name; bool on = false, cut = false; float k = 0, t = 0; } page; void creditsUi(st::Frame& f); void demoUi(st::Frame& f, float u, float out); void goesOn(st::Frame& f); void pageUi(st::Frame& f);   // a drawing over the whole screen, still and silent (`page NAME`)

    // the journal: how each fight went, for whoever balances the game. main.cpp keeps it on this machine, and it is sent to nobody
    struct Tally { int hurts = 0, cuts = 0, refused = 0, leaps = 0, slips = 0, bombs = 0, sights = 0, arcanas = 0; double since = 0; } tally; void note(const char* what); void tell(const Ev& e); void theyStay(); std::string vigil; float vigilT = 0, vigilSecs = 0; size_t vigilPc = 0; bool stared() const { if (vigil.empty()) return false; for (const Enemy& e : w.e) if (e.on && e.knelt) return true; return vigilT < vigilSecs; }   // soldiers who only look (`vigil`)
    int drill = 0;   // how well the soldiers of this chapter are trained (Enemy::var)

    // what the night hides (dread.cpp): only the picture and the sound
    float dreadK = 0, pool = 8, boughK = 0, watchK = 0, hudK = 0, walkedT = 0, lampsK = 1, lampsTo = 1, snowK = 1, snowTo = 1, snowLate = 0; double hudAt = -9, echoAt = 0; bool could[3] = {false, false, false}; int hadHp = -1;   // how black, how far her light goes, the branches, the eyes, the knots of life on the screen
    struct Twin { bool on = false; int lamp = -1; st::V3 p; double out = -99, next = 0; } twin;   // the one who stands under a lamp
    void dreadTick(); void dreadLook(st::Frame& f); bool woods() const; bool hidden(float x, float z) const; float ground(float x, float z) const;

    // the fights from near the ground (duel.cpp): only the picture
    struct Thrown { float dx = 0, dz = 0; double at = -9; bool last = false; }; Thrown duelThrown[MAX_E]; int duelHp[MAX_E] = {0}, duelHurts = 0; float duelK = 0, duelWide = 0, duelHit = 0, duelTop = 0, duelZoom = 0, duelEase = 0, duelMid = 0, duelFront = 0, duelSpan = 0;   // how low, how far back for a spell, for a blow; where the fighters are
    st::V3 duelCast, duelFell;   // who is casting; where the one she struck falls
    void duelTick(); void duelLook(st::Frame& f); void duelSky(st::Frame& f) const; st::V3 thrown(int i) const; float sheFlies(const Player& p) const;

    void run(); bool exec(const Cmd& c); void waitStep(const Keys& k, const Input& in); void enterWait(int kind, float t = 0); void useSet(int id, bool dream);
    void checkpoint(); void die(); void restore(); void events(); void finaleTick(); Actor* actor(const std::string& n); bool speaker(const std::string& n, st::V3& p) const; void bark(const Cmd& c); void mistake(); void relearn();
    void burst(st::V3 p, int n, st::V4 col, float sp, int kind, float up = 2); void drawWorld(st::Frame& f, const World& w, bool visions); void ui(st::Frame& f); const Cmd* goalOf(const Cmd* chapter) const; std::string tr(const std::string& en, const std::string& fr) const { return spell(french ? fr : en, device, french); }
    float text(st::Frame& f, int face, float size, float x, float y, const std::string& s, st::V4 col, int align = 0, int maxChars = -1); std::vector<std::string> wrap(int face, float size, const std::string& s, float width);
};
}  // namespace sol
