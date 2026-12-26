// director.h — runs the story file: places the cast, speaks the lines, starts the
// fights, and turns the World into a picture (st::Frame) and sounds.
#pragma once
#include <string>
#include <vector>
#include "sets.h"
#include "sim.h"
#include "../stage/synth.h"
namespace sol {
struct Cmd { std::string op; std::vector<std::string> a; std::string en, fr, whoEn, whoFr, face, react; int cond = 0; };   // cond: 1 north ending, 2 home ending
struct Actor { std::string name; int sheet = 0; float x = 0, z = 0, yaw = 0, tx = 0, tz = 0, speed = 0; std::string clip = "idle"; double clipAt = 0; float alpha = 1, alphaTo = 1, flash = 0; };
struct Part { st::V3 p, v; float life, max, size; st::V4 col; int kind; };
struct Keys { Input in; bool ok = false, back = false, turnL = false, turnR = false, up = false, down = false, lang = false; };

class Director {
public:
    bool load(const char* path);
    void title();
    void startChapter(int n);
    void escape();                               // once: pause; again: leave for the title
    void resumePlay() { paused = false; }
    void tick(const Keys& k);                    // 1/60 s
    void compose(st::Frame& f, int w, int h);
    bool french = false; bool bot = false, masher = false, slowBot = false, botHome = false, botStraight = false; Input slowIn; int unlocked = 0, resume = 0;   // resume: the chapter the title offers first
    int  chapterNow() const { return chapter; }
    bool onTitle() const { return mode == M_TITLE; }
    bool paused = false;
    int  refused = 0; bool finished = false;
    std::string status() const;
private:
    enum Mode { M_TITLE, M_PLAY, M_DYING, M_REWIND, M_CREDITS };
    std::vector<Cmd> cmds; size_t pc = 0; int mode = M_TITLE; int chapter = 0, menu = 0; double now = 0; float modeT = 0;
    World w; Vision vis, alt; Set set; int setId = -1; int meshA = -1, handMesh = -1, gearMesh = -1; std::vector<Actor> actors; std::vector<Ev> evs; std::vector<Part> parts;
    // waiting
    float stillT = 0, barMax = 0; double foughtAt = -9; float waitT = 0; int waitFor = 0; float reachZ = 0; int fightLeft = 0; float nearX = 0, nearZ = 0, nearR = 0; float walkX = 0, walkZ = 0; double lineAt = 0; bool lineDone = false; int curLine = -1; bool struck = false; int slips = 0, rushes = 0; double fightSince = 0;
    // picture
    float camDist = 12, camDistTo = 12, camPitch = .5f, camPitchTo = .5f, camYaw = 0; int camQ = 0; int camMode = 0; st::V3 camAt, camFix; float bars = 0, barsTo = 0, sewn = 1, sewTo = 1, sewSpeed = 1; st::V4 fade, fadeTo; float fadeSpeed = 1; float shake = 0, sightK = 0, rewindK = 0, hitstop = 0; float boundsBack[4] = {0, 0, 0, 0}; float cardT = -1; float aberr = 0;
    std::string hintEn, hintFr, hint2En, hint2Fr, barkEn, barkFr, barkWhoEn, barkWhoFr, bossEn, bossFr, thinkEn, thinkFr; float hintT = 0, barkT = 0, thinkT = 0; double lastBlip = 0; std::string tagEn[2], tagFr[2];   // 0 over the nearest foe, 1 over his ghost
    struct Bust { int id = -1, expr = 0, tex = -1; float in = 0, lit = 0; bool on = false; }; Bust bust[2]; void showBust(int side, const std::string& who, const std::string& expr);   // 0 Clare, 1 whoever she talks to
    struct HpBark { int hp; int cmd; bool done; }; std::vector<HpBark> hpBarks;
    struct Land { st::V3 p; float yaw; double at; bool foe; uint8_t side; }; std::vector<Land> lands;
    struct Mark { float x, z, yaw; }; std::vector<Mark> marks;
    // time
    std::vector<World> past; World save; size_t savePc = 0; bool canRewind = false; float rewindPos = 0; int deathsHere = 0; int hpMax = PLAYER_HP; std::vector<HpBark> saveBarks;
    // the dream, recorded, and the last cut
    struct Rec { float x, z, yaw; uint8_t st; int16_t t; }; std::vector<Rec> rec; bool recording = false; float recCutX = 0, recCutZ = 0; int finaleT = -1; bool giants = false, fork = false, holdFoes = false, ending = false; int north = 0; float giantZ = 0; st::V3 lastStep; int stepSide = 0; double deathAt = 0;

    void run(); bool exec(const Cmd& c); void waitStep(const Keys& k, const Input& in); void enterWait(int kind, float t = 0); void useSet(int id, bool dream);
    void checkpoint(); void die(); void restore(); void events(); void finaleTick(); Actor* actor(const std::string& n); bool speaker(const std::string& n, st::V3& p) const; void bark(const Cmd& c); void mistake();
    void burst(st::V3 p, int n, st::V4 col, float sp, int kind, float up = 2); void drawWorld(st::Frame& f, const World& w, bool visions); void ui(st::Frame& f); const std::string& tr(const std::string& en, const std::string& fr) const { return french ? fr : en; }
    float text(st::Frame& f, int face, float size, float x, float y, const std::string& s, st::V4 col, int align = 0, int maxChars = -1); std::vector<std::string> wrap(int face, float size, const std::string& s, float width);
};
}  // namespace sol
