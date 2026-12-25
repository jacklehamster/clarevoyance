// director.cpp — see director.h.
//
// Story commands (src/levels/solstice/story.txt), x/z in metres, yaw in degrees:
//   chapter N title      set NAME [dream]     music NAME          card
//   clare x z yaw        actor NAME SHEET x z yaw                 pose NAME CLIP
//   move NAME x z speed  gone NAME            goneboss            face yaw     walk x z
//   camera DIST PITCH follow|boss|x z         bars 0|1            fade r g b a seconds
//   sew 0|1 [seconds]    line / think / hint TEXT                 say|bark NAME WHO : TEXT
//   stand D (Clare walks to D metres beside the boss)
//   allow [move strike dash sight]            meter 0..1          hold 0|1 (foes stand still)
//   spawn KIND x z [1=idle]                   boss KIND x z       helper x z variant
//   lies N   ice 0|1   mercy 1   arena x z halfsize   giants 0|1  chase 0|1    fork 1
//   bossbar NAME         barkhp HP NAME WHO : TEXT
//   waits: wait s, reach z, near x z r, struck, fight [survivors], finale, ending, credits
//   A line starting with "north" or "home" only runs in that ending.
#include "director.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include "sprite_index.h"
using namespace st;
namespace sol {
namespace {
enum Wait { W_NONE, W_TIME, W_LINE, W_REACH, W_FIGHT, W_NEAR, W_STRUCK, W_WALK, W_FINALE, W_ENDING };
const float DT = 1.f / HZ, TYPE_CPS = 46, REWIND_TIME = 1.7f, DYING_TIME = 1.15f; const size_t PAST_MAX = 2600; const int PAST_EVERY = 2;
const V4 BLUE{.34f, .82f, 1.55f, 1}, GOLD{1.75f, .98f, .30f, 1};
const char* KINDS[K_COUNT] = {"guard", "lancer", "archer", "brute", "hiri", "helper", "spirolo", "dollr", "dollb", "amblico", "king"};
const int KIND_SHEET[K_COUNT] = {SH_GUARD, SH_LANCER, SH_ARCHER, SH_BRUTE, SH_HIRI, SH_HELPER, SH_SPIROLO, SH_DOLLR, SH_DOLLB, SH_AMBLICO, SH_KING};
const char* SETS[SET_COUNT] = {"plaza", "road", "court", "lake", "bridge", "mirrors", "north"}; const float SEW_R[SET_COUNT] = {31, 14.5f, 19, 19, 16, 17, 19};
const char* TUNES[TUNE_COUNT] = {"none", "dream", "road", "court", "lake", "bridge", "mirror", "king", "home"};
const char* ROMAN[8] = {"", "I", "II", "III", "IV", "V", "VI", "VII"};
int kindOf(const std::string& s) { for (int i = 0; i < K_COUNT; i++) if (s == KINDS[i]) return i; return -1; }
int sheetOf(const std::string& s) { for (int i = 0; i < SH_COUNT; i++) if (s == SHEETS[i].name) return i; return SH_CLARE; }
std::string trim(const std::string& s) { size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r"); return a == std::string::npos ? "" : s.substr(a, b - a + 1); }
float ease(float a, float b, float k) { return a + (b - a) * k; }
float num(const Cmd& c, size_t i, float d = 0) { return i < c.a.size() ? (float)atof(c.a[i].c_str()) : d; }
std::vector<uint32_t> utf8(const std::string& s) { std::vector<uint32_t> o; for (size_t i = 0; i < s.size();) { unsigned char c = s[i]; int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; uint32_t u = n == 1 ? c : c & (0xFF >> (n + 1)); for (int k = 1; k < n && i + k < s.size(); k++) u = (u << 6) | (s[i + k] & 0x3F); o.push_back(u); i += n; } return o; }
V4 clipAnim(int sheet, const char* name, double now, float age, float fps, float* loop) {   // the shader picks the frame; we only say when the clip began
    const SheetDef& s = SHEETS[sheet]; for (int i = 0; i < s.nclips; i++) if (!strcmp(s.clips[i].name, name)) { *loop = fps > 0; float f = std::fabs(fps); return {(float)s.clips[i].first, (float)s.clips[i].count, f, (float)(now - age)}; } *loop = 1; return {0, (float)s.clips[0].count, 5, 0}; }
}  // namespace

bool Director::load(const char* path) {
    std::ifstream f(path); if (!f) { fprintf(stderr, "story missing: %s\n", path); return false; } std::string l;
    while (std::getline(f, l)) { l = trim(l); if (l.empty() || l[0] == '#') continue; Cmd c; auto word = [&] { size_t p = l.find(' '); std::string w0 = l.substr(0, p); l = p == std::string::npos ? "" : trim(l.substr(p)); return w0; }; c.op = word(); if (c.op == "north" || c.op == "home") { c.cond = c.op == "north" ? 1 : 2; c.op = word(); }
        static const char* TEXT[] = {"line", "think", "hint", "bossbar", "chapter", "say", "bark", "barkhp"}; bool txt = false; for (const char* t : TEXT) txt |= c.op == t;
        if (txt) { if (c.op == "chapter" || c.op == "say" || c.op == "bark" || c.op == "barkhp") c.a.push_back(word()); if (c.op == "barkhp") c.a.push_back(word()); bool who = c.op == "say" || c.op == "bark" || c.op == "barkhp"; auto cut = [](const std::string& s, std::string& a, std::string& b) { size_t p = s.find(" | "); a = trim(p == std::string::npos ? s : s.substr(0, p)); b = trim(p == std::string::npos ? s : s.substr(p + 3)); }; if (who) { size_t p = l.find(" : "); cut(l.substr(0, p), c.whoEn, c.whoFr); cut(l.substr(p + 3), c.en, c.fr); } else cut(l, c.en, c.fr); }
        else { std::istringstream is(l); std::string t; while (is >> t) c.a.push_back(t); }
        cmds.push_back(c); }
    { Builder b; Mat p{hex(0xf4ece4), M_PLAIN, .10f, 0, 0}, sl{hex(0xa01828), M_CLOTH, 0, 0, 0}, g{hex(0xe0a840), M_PLAIN, .2f, 0, 0}; b.box({0, .28f, 0}, {.95f, .26f, .85f}, p); for (int k = 0; k < 4; k++) { b.box({-.72f + k * .48f, .22f, -1.35f}, {.20f, .20f, .62f}, p, 0, .12f); b.ball({-.72f + k * .48f, .16f, -1.95f}, {.20f, .17f, .22f}, 8, p); } b.box({1.15f, .22f, -.25f}, {.42f, .19f, .20f}, p, .7f); b.tube({0, .5f, .4f}, {0, 5.5f, 3.6f}, .62f, 2.1f, 14, sl, false); b.tube({0, .62f, .5f}, {0, 1.0f, .75f}, .74f, .80f, 14, g, false); handMesh = gfxMesh(b.v, b.i); }
    return true; }

// ---------------------------------------------------------------- the script
void Director::useSet(int id, bool dream) {
    set = buildSet(id, dream, meshA); meshA = set.mesh; setId = id; set.look.sewR = SEW_R[id]; gfxClearSnow(); actors.clear(); parts.clear(); lands.clear(); marks.clear(); hpBarks.clear(); bossEn.clear(); giants = fork = holdFoes = false; barkT = hintT = thinkT = 0; camQ = 0; camYaw = 0; canRewind = false; past.clear();
    uint32_t seed = 977u * (id + 3) + 13; w = World(); w.rng = seed; w.b = Bounds(); w.b.x0 = set.x0; w.b.x1 = set.x1; w.b.z0 = set.z0; w.b.z1 = set.z1; w.b.round = set.round; w.b.solids = set.solids.data(); w.b.n = (int)set.solids.size(); w.p.hp = hpMax = PLAYER_HP; w.canStrike = w.canDash = w.sightOk = 0; vis.n = 0; vis.blows.clear();
    gfxDropSheets(); gfxNeedSheet(SH_CLARE, "clare"); }
Actor* Director::actor(const std::string& n) { for (Actor& a : actors) if (a.name == n) return &a; return nullptr; }
bool Director::speaker(const std::string& n, V3& p) const { for (const Actor& a : actors) if (a.name == n) { p = {a.x, 0, a.z}; return true; } int k = kindOf(n); for (const Enemy& e : w.e) if (e.on && !e.lie && e.kind == k) { p = {e.x, 0, e.z}; return true; } return false; }
void Director::bark(const Cmd& c) { barkEn = c.en; barkFr = c.fr; barkWhoEn = c.whoEn; barkWhoFr = c.whoFr; barkT = 2.2f + .045f * c.en.size(); }
void Director::enterWait(int k, float t) { waitFor = k; waitT = t; lineAt = now; lineDone = false; }
void Director::startChapter(int n) {
    mode = M_PLAY; waitFor = 0; chapter = n; finaleT = -1; past.clear(); deathsHere = 0; fade = fadeTo = {0, 0, 0, 0}; sewn = 0; sewTo = 0; barsTo = 0; cardT = -1; ending = false; north = 0; curLine = -1; actors.clear(); if (n == 0) { refused = 0; rec.clear(); }
    if (n > 0 && rec.empty()) {   // the dream was skipped: dream a plain one, so that the last night still has its answer
        recCutX = 1.2f; recCutZ = -3.1f; recCutYaw = PI; for (int i = 0; i < 240; i++) { float u = std::min(1.f, i / 200.f); rec.push_back({1.6f - .4f * u, 6 - 9.1f * u, PI, P_FREE, 0}); } }
    for (size_t i = 0; i < cmds.size(); i++) if (cmds[i].op == "chapter" && atoi(cmds[i].a[0].c_str()) == n) { pc = i; break; } unlocked = std::max(unlocked, n); run(); }
void Director::title() { useSet(SET_ROAD, false); mode = M_TITLE; modeT = 0; menu = unlocked; w.p.x = 0; w.p.z = 1; w.p.yaw = -.42f; sewn = 0; sewTo = 1; sewSpeed = .22f; bars = barsTo = 0; fade = {0, 0, 0, 1}; fadeTo = {0, 0, 0, 0}; fadeSpeed = .8f; camDist = camDistTo = 8.2f; camPitch = camPitchTo = .16f; camMode = 1; camFix = camAt = {-1.9f, 1.75f, .2f}; synthMusic(TUNE_HOME); }
void Director::run() { while (waitFor == W_NONE && pc < cmds.size() && mode == M_PLAY) { const Cmd& c = cmds[pc++]; if (c.cond && c.cond != north) continue; if (!exec(c)) break; } }
bool Director::exec(const Cmd& c) {
    const std::string& o = c.op; auto a = [&](size_t i) { return i < c.a.size() ? c.a[i] : std::string(); };
    if (o == "chapter") { chapter = atoi(a(0).c_str()); unlocked = std::max(unlocked, chapter); curLine = (int)pc - 1; }
    else if (o == "set") { for (int i = 0; i < SET_COUNT; i++) if (a(0) == SETS[i]) useSet(i, a(1) == "dream"); fade = fadeTo = {0, 0, 0, 0}; }
    else if (o == "music") { for (int i = 0; i < TUNE_COUNT; i++) if (a(0) == TUNES[i]) synthMusic(i); }
    else if (o == "card") cardT = 0;
    else if (o == "clare") { w.p.x = num(c, 0); w.p.z = num(c, 1); w.p.yaw = num(c, 2) * PI / 180; w.p.dx = std::sin(w.p.yaw); w.p.dz = std::cos(w.p.yaw); w.p.vx = w.p.vz = 0; camAt = {w.p.x, 1, w.p.z}; }
    else if (o == "actor") { Actor t; t.name = a(0); t.sheet = sheetOf(a(1)); t.x = t.tx = num(c, 2); t.z = t.tz = num(c, 3); t.yaw = num(c, 4) * PI / 180; t.clipAt = now; gfxNeedSheet(t.sheet, SHEETS[t.sheet].name); if (Actor* e = actor(t.name)) *e = t; else actors.push_back(t); }
    else if (o == "pose") { if (Actor* t = actor(a(0))) { t->clip = a(1); t->clipAt = now; } else { int k = kindOf(a(0)); for (Enemy& e : w.e) if (e.on && e.kind == k && !e.lie) { Actor t; t.name = a(0); t.sheet = KIND_SHEET[k]; t.x = t.tx = e.x; t.z = t.tz = e.z; t.yaw = e.yaw; t.clip = a(1); t.clipAt = now; e.on = 0; actors.push_back(t); break; } } }
    else if (o == "move") { if (Actor* t = actor(a(0))) { t->tx = num(c, 1); t->tz = num(c, 2); t->speed = num(c, 3, 2); } }
    else if (o == "gone") { if (Actor* t = actor(a(0))) { t->alphaTo = 0; burst({t->x, 1, t->z}, 26, {1.2f, 1.1f, 1.3f, 0}, 1.6f, 1, 1.5f); } }
    else if (o == "goneboss") { for (Enemy& e : w.e) if (e.on && !e.lie) { Actor t; t.name = "ex"; t.sheet = KIND_SHEET[e.kind]; t.x = t.tx = e.x; t.z = t.tz = e.z; t.yaw = e.yaw; t.clip = e.kind == K_KING ? "kneel" : "hurt"; t.alphaTo = 0; t.clipAt = now; actors.push_back(t); burst({e.x, 1, e.z}, 50, {1.8f, 1.2f, .5f, 0}, 2, 1, 2); e.on = 0; } }
    else if (o == "flash") { if (Actor* t = actor(a(0))) { t->flash = 1; shake = .4f; burst({t->x, 1.1f, t->z}, 30, {2, 1.8f, 1.5f, 0}, 4, 0); } }
    else if (o == "face") { w.p.yaw = num(c, 0) * PI / 180; w.p.dx = std::sin(w.p.yaw); w.p.dz = std::cos(w.p.yaw); }
    else if (o == "camera") { camDistTo = num(c, 0); camPitchTo = num(c, 1); if (a(2) == "follow") camMode = 0; else if (a(2) == "boss") camMode = 2; else { camMode = 1; camFix = {num(c, 2), 1, num(c, 3)}; } if (sewn < .02f) { camDist = camDistTo + 3; camPitch = camPitchTo; if (camMode == 1) camAt = camFix; } }
    else if (o == "bars") barsTo = num(c, 0);
    else if (o == "fade") { fadeTo = {num(c, 0), num(c, 1), num(c, 2), num(c, 3)}; fadeSpeed = 1 / std::max(.02f, num(c, 4, 1)); }
    else if (o == "sew") { sewTo = num(c, 0); float t = num(c, 1, 0); if (t <= 0) sewn = sewTo; else sewSpeed = 1 / t; if (t > 0) synthSfx(SFX_SEW, .8f); }
    else if (o == "sfx") { static const struct { const char* n; int s; } S[] = {{"bell", SFX_BELL}, {"land", SFX_LAND}, {"rewind", SFX_REWIND}, {"slam", SFX_SLAM}, {"strike", SFX_STRIKE}, {"sew", SFX_SEW}}; for (auto& s : S) if (a(0) == s.n) synthSfx(s.s); }
    else if (o == "line" || o == "say") { curLine = (int)pc - 1; enterWait(W_LINE); V3 p; if (o == "say" && speaker(a(0), p)) { float d = std::hypot(p.x - w.p.x, p.z - w.p.z); if (d > .4f && d < 9) { w.p.yaw = std::atan2(p.x - w.p.x, p.z - w.p.z); w.p.dx = std::sin(w.p.yaw); w.p.dz = std::cos(w.p.yaw); } } return false; }
    else if (o == "think") { thinkEn = c.en; thinkFr = c.fr; thinkT = 3.2f + .04f * c.en.size(); }
    else if (o == "hint") { hintEn = c.en; hintFr = c.fr; hintT = 11; }
    else if (o == "bark") bark(c);
    else if (o == "barkhp") hpBarks.push_back({atoi(a(0).c_str()), (int)pc - 1, false});
    else if (o == "bossbar") { bossEn = c.en; bossFr = c.fr; }
    else if (o == "allow") { w.canStrike = w.canDash = w.sightOk = 0; w.ally = 0; for (const std::string& s : c.a) { if (s == "move") w.ally = 1; if (s == "strike") w.canStrike = 1; if (s == "dash") w.canDash = 1; if (s == "sight") w.sightOk = 1; } if (!w.sightOk) w.p.sight = 0; }
    else if (o == "meter") w.p.meter = std::max(w.p.meter, num(c, 0));
    else if (o == "hold") { holdFoes = num(c, 0) > 0; for (Enemy& e : w.e) if (e.on && e.st != E_DEAD) { e.st = holdFoes ? E_IDLE : E_ENTER; e.t = 0; } }
    else if (o == "spawn" || o == "boss" || o == "helper") { int k = o == "helper" ? (int)K_HELPER : kindOf(a(0)); int i = o == "helper" ? 0 : 1; gfxNeedSheet(KIND_SHEET[k], SHEETS[KIND_SHEET[k]].name); if (Enemy* e = w.spawn(k, num(c, i), num(c, i + 1))) { if (o == "helper") e->var = (uint8_t)num(c, 2); if (holdFoes || (o == "spawn" && num(c, 3) > 0)) e->st = E_IDLE; if (k == K_DOLLR) w.bossHp = w.bossMax = 10; if (k < K_HIRI) { burst({e->x, 1, e->z}, 14, {1.6f, 1, .4f, 0}, 1.6f, 1); synthSfx(SFX_EVADE, .4f); } } }
    else if (o == "lies") { w.lies = (uint8_t)num(c, 0); }
    else if (o == "ice") w.ice = num(c, 0) > 0;
    else if (o == "mercy") w.mercy = 1;
    else if (o == "arena") { float h = num(c, 2) * .76f; w.b.x0 = num(c, 0) - h; w.b.x1 = num(c, 0) + h; w.b.z0 = num(c, 1) - h; w.b.z1 = num(c, 1) + h; }
    else if (o == "giants") { giants = num(c, 0) > 0; if (giants) { gfxNeedSheet(SH_DOLLR, "dollr"); gfxNeedSheet(SH_DOLLB, "dollb"); shake = 1; } }
    else if (o == "chase") { w.chase = num(c, 0) > 0; if (w.chase) { w.chaseZ = w.p.z + 7; w.chaseT = 60; checkpoint(); } else { canRewind = false; for (Haz& h : w.h) h.on = 0; } }
    else if (o == "fork") fork = num(c, 0) > 0;
    else if (o == "wait") { enterWait(W_TIME, num(c, 0)); return false; }
    else if (o == "reach") { reachZ = num(c, 0); enterWait(W_REACH); return false; }
    else if (o == "near") { nearX = num(c, 0); nearZ = num(c, 1); nearR = num(c, 2); enterWait(W_NEAR); return false; }
    else if (o == "struck") { struck = false; enterWait(W_STRUCK); return false; }
    else if (o == "walk") { walkX = num(c, 0); walkZ = num(c, 1); enterWait(W_WALK, 6); return false; }
    else if (o == "stand") { walkX = w.p.x; walkZ = w.p.z; for (Enemy& e : w.e) if (e.on && !e.lie && e.st != E_DEAD) { float d = num(c, 0, 2); walkX = e.x + (w.p.x < e.x ? -d : d); if (walkX > w.b.x1) walkX = e.x - d; if (walkX < w.b.x0) walkX = e.x + d; walkZ = e.z + .5f; e.yaw = std::atan2(walkX - e.x, .5f); } enterWait(W_WALK, 6); return false; }
    else if (o == "record") { recording = num(c, 0) > 0; if (recording) rec.clear(); }
    else if (o == "fight") { fightLeft = (int)num(c, 0, 0); enterWait(W_FIGHT); if (setId == SET_ROAD) { boundsBack[0] = w.b.z0; boundsBack[1] = w.b.z1; w.b.z0 = std::max(set.z0, w.p.z - 17); w.b.z1 = std::min(set.z1, w.p.z + 5); } checkpoint(); return false; }
    else if (o == "finale") { finaleT = 0; enterWait(W_FINALE); checkpoint(); return false; }
    else if (o == "ending") { enterWait(W_ENDING); return false; }
    else if (o == "credits") { mode = M_CREDITS; modeT = 0; finished = true; synthMusic(TUNE_DREAM); return false; }
    else fprintf(stderr, "story: unknown command '%s'\n", o.c_str());
    return true; }

// ---------------------------------------------------------------- refusing a future
void Director::checkpoint() { save = w; save.p.hp = (int16_t)hpMax; save.p.st = P_FREE; savePc = pc; past.clear(); canRewind = true; deathsHere = 0; saveBarks = hpBarks; w.p.hp = (int16_t)hpMax; }
void Director::die() { mode = M_DYING; modeT = 0; refused++; deathsHere++; deathAt = now; marks.push_back({w.p.x, w.p.z, w.p.yaw}); synthMood(0, .9f); }
void Director::restore() { float m = std::max(save.p.meter, .5f); w = save; w.p.meter = m; w.p.hp = (int16_t)(hpMax = std::min(PLAYER_HP + 3, PLAYER_HP + deathsHere / 2)); w.rng = save.rng + 7919u * deathsHere; pc = savePc; hpBarks = saveBarks; parts.clear(); lands.clear(); past.clear(); if (finaleT >= 0) finaleT = 0; mode = M_PLAY; }

void Director::burst(V3 p, int n, V4 col, float sp, int kind, float up) { static uint32_t r = 99; auto R = [&] { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (r & 0xffffff) / 8388608.f - 1; }; for (int i = 0; i < n && parts.size() < 420; i++) { Part q; q.p = p + V3{R() * .25f, R() * .5f, R() * .25f}; q.v = V3{R() * sp, up + R() * sp * .7f, R() * sp}; q.max = q.life = .5f + .5f * std::fabs(R()); q.size = kind == 1 ? .30f + .25f * std::fabs(R()) : .05f + .07f * std::fabs(R()); q.col = col; q.kind = kind; parts.push_back(q); } }

void Director::events() {
    for (const Ev& e : evs) { V3 p{e.x, 0, e.z}; float cs = std::cos(camYaw), sn = std::sin(camYaw); float pan = ((e.x - camAt.x) * cs - (e.z - camAt.z) * sn) / 9; float slow = w.p.sight ? .55f : 1;
        switch (e.k) {
        case EV_SWING: synthSfx(SFX_SWING, .8f, pan, e.a ? 1.12f : 1); struck = true; if (recording) { recCutX = w.p.x; recCutZ = w.p.z; recCutYaw = w.p.yaw; } break;
        case EV_LAND: synthSfx(e.a ? SFX_STRIKE : SFX_LAND, .75f, pan, slow); lands.push_back({p + V3{0, .95f, 0}, 0, now, e.a != 0, 0}); shake = std::max(shake, .12f); break;
        case EV_HIT: synthSfx(SFX_HIT, 1, pan, slow); hitstop = 4; shake = std::max(shake, .35f); burst(p + V3{0, 1.1f, 0}, 16, {2.2f, 1.7f, .8f, 0}, 3.5f, 0); burst(p + V3{0, 1.1f, 0}, 8, {1.2f, .3f, .3f, .6f}, 2.6f, 1); break;
        case EV_KILL: synthSfx(SFX_KILL, 1, pan, slow); hitstop = 8; shake = std::max(shake, .6f); burst(p + V3{0, 1.1f, 0}, 34, {2.4f, 1.5f, .5f, 0}, 4.5f, 0, 3); burst(p + V3{0, 1.1f, 0}, 26, {.9f, .5f, .35f, .8f}, 2.8f, 1, 2.5f); break;
        case EV_HURT: synthSfx(SFX_HURT, 1, pan); hitstop = 7; shake = 1; aberr = 1; burst(p + V3{0, 1.1f, 0}, 20, {2, .3f, .3f, 0}, 3.4f, 1); break;
        case EV_DEATH: if (canRewind) die(); else { w.p.hp = (int16_t)hpMax; w.p.st = P_FREE; } break;
        case EV_DASH: synthSfx(SFX_DASH, .9f, pan); burst(p + V3{0, .2f, 0}, 8, {.8f, .9f, 1.2f, 0}, 1.4f, 0, .8f); break;
        case EV_SLIP: synthSfx(SFX_SLIP, 1, pan); hitstop = 11; burst(p + V3{0, 1, 0}, 18, {.7f, 1.5f, 2.6f, 0}, 2.6f, 1); break;
        case EV_WIND: synthSfx(SFX_WIND, .8f, pan, e.a == K_BRUTE ? .6f : e.a >= K_DOLLR && e.a <= K_DOLLB ? 2 : 1); break;
        case EV_STRIKE: synthSfx(SFX_STRIKE, .7f, pan); break; case EV_SHOOT: synthSfx(SFX_SHOOT, .8f, pan); break;
        case EV_SLAM: synthSfx(SFX_SLAM, .9f, pan); shake = std::max(shake, .8f); burst(p + V3{0, .2f, 0}, 22, {.9f, .95f, 1.2f, .3f}, 3.2f, 0, 2.5f); break;
        case EV_STEP: synthSfx(SFX_STEP, .7f, pan); if (set.snow) gfxStampSnow(p + V3{((w.wtick / 15) & 1) ? .12f : -.12f, 0, 0}, .13f, .95f, 0, 1.7f); burst(p, 2, {.8f, .9f, 1.1f, 0}, .5f, 0, .8f); break;
        case EV_SHATTER: synthSfx(SFX_SHATTER, .9f, pan); burst(p + V3{0, 1.1f, 0}, 34, {1.3f, 1.1f, 2.2f, 0}, 4, 0, 2.5f); shake = std::max(shake, .3f); break;
        case EV_HOLE: synthSfx(SFX_ICE, .9f, pan); burst(p + V3{0, .1f, 0}, 18, {.8f, 1.6f, 2, 0}, 2.4f, 0, 2.6f); break;
        case EV_TRIP: synthSfx(SFX_ICE, 1.2f, pan); synthSfx(SFX_CLANG, .7f, pan, 1.5f); shake = .7f; hitstop = 8; burst(p + V3{0, .6f, 0}, 40, {.9f, 1.8f, 2.4f, 0}, 3.2f, 0, 4); break;
        case EV_EVADE: synthSfx(SFX_EVADE, .7f, pan); burst(p + V3{0, 1, 0}, 14, e.a == 2 ? V4{1.2f, .8f, 2, 0} : V4{1.6f, .4f, .3f, 0}, 1.8f, 1); break;
        case EV_CLANG: case EV_CLINK: synthSfx(SFX_CLANG, .6f, pan, e.k == EV_CLINK ? 2.4f : 1); burst(p + V3{0, 1.1f, 0}, 8, {2, 1.8f, 1.2f, 0}, 2.6f, 0); break;
        case EV_CLASH: synthSfx(SFX_CLANG, 1, pan, 1.8f); synthSfx(SFX_HIT, .8f, pan); shake = .7f; hitstop = 9; burst(p + V3{0, 1, 0}, 40, {2.4f, 1.8f, 1, 0}, 4, 0, 3); break;
        case EV_SIGHT_ON: synthSfx(SFX_SIGHT); break; case EV_SIGHT_OFF: synthSfx(SFX_SIGHT_OFF); break; } }
    evs.clear(); }

// The blow struck in the first night's dream has been on its way ever since.
void Director::finaleTick() {
    Enemy* k = nullptr; for (Enemy& e : w.e) if (e.on && e.kind == K_KING) k = &e; if (!k) return; finaleT++; const int LEAD = (int)std::min<size_t>(rec.size(), 260); const int STRIKE = LEAD, LANDS = STRIKE + HORIZON; float cx = recCutX + std::sin(recCutYaw) * .85f, cz = recCutZ + std::cos(recCutYaw) * .85f; Player& p = w.p;
    if (finaleT < LANDS - 26) { float dx = cx - p.x, dz = cz - p.z, d = std::max(.6f, std::hypot(dx, dz)); float gx = cx + dx / d * 2.9f, gz = cz + dz / d * 2.9f; float ax = gx - k->x, az = gz - k->z, a = std::hypot(ax, az); float sp = std::min(a, 6.5f / HZ); if (a > .02f) { k->x += ax / a * sp; k->z += az / a * sp; } k->yaw = std::atan2(p.x - k->x, p.z - k->z); k->st = finaleT > LANDS - 60 ? E_WIND : E_MOVE; k->t = (int16_t)std::max(0, finaleT - (LANDS - 60)); k->dx = std::sin(k->yaw); k->dz = std::cos(k->yaw); }
    else if (finaleT <= LANDS) { if (k->st != E_STRIKE) { k->st = E_STRIKE; k->t = 0; k->tx = k->x; k->tz = k->z; synthSfx(SFX_STRIKE); } k->t++; float u = clamp((finaleT - (LANDS - 26)) / 26.f, 0, 1); u = u * u; k->x = ease(k->tx, cx, u); k->z = ease(k->tz, cz, u); }
    if (finaleT == STRIKE) synthSfx(SFX_SWING, 1);
    if (finaleT == LANDS) { synthSfx(SFX_LAND, 1.2f); lands.push_back({{recCutX, .95f, recCutZ}, recCutYaw, now, false, 0}); if (std::hypot(p.x - cx, p.z - cz) < 1.75f) { w.p.hp = 0; w.p.st = P_DEAD; w.p.t = 0; synthSfx(SFX_HURT); die(); return; }
        synthSfx(SFX_KILL); shake = 1; hitstop = 26; fade = {1, 1, 1, .9f}; fadeTo = {0, 0, 0, 0}; fadeSpeed = 1.6f; k->st = E_STUN; k->t = 0; k->flash = 10; burst({cx, 1.1f, cz}, 60, {2.5f, 2, 1.2f, 0}, 5, 0, 3); }
    if (finaleT > LANDS + 40) { finaleT = -1; canRewind = false; waitFor = W_NONE; } }

// ---------------------------------------------------------------- one tick
void Director::waitStep(const Keys& k, const Input& in) {
    bool go = k.ok; switch (waitFor) {
    case W_TIME: if ((waitT -= DT) <= 0) waitFor = W_NONE; break;
    case W_LINE: { const Cmd& c = cmds[curLine]; size_t n = utf8(tr(c.en, c.fr)).size(); float shown = (float)(now - lineAt) * TYPE_CPS; if (shown < n && now - lastBlip > .075) { lastBlip = now; uint32_t h = 7; for (char q : c.whoEn) h = h * 31 + q; synthSfx(SFX_VOICE, .55f, 0, c.op == "line" ? 1.5f : .7f + (h % 9) * .16f); } if (bot && now - lineAt > .5) go = true; if (go) { if (shown < n && !bot) lineAt = now - 1000; else { waitFor = W_NONE; curLine = -1; } } break; }
    case W_REACH: if (w.p.z < reachZ) waitFor = W_NONE; break;
    case W_NEAR: if (std::hypot(w.p.x - nearX, w.p.z - nearZ) < nearR) waitFor = W_NONE; break;
    case W_STRUCK: if (struck) waitFor = W_NONE; break;
    case W_WALK: waitT -= DT; if (std::hypot(w.p.x - walkX, w.p.z - walkZ) < .15f || waitT <= 0) waitFor = W_NONE; break;
    case W_FIGHT: if (w.foes() <= fightLeft || w.truce) { waitFor = W_NONE; canRewind = false; hintT = std::min(hintT, .5f); hintEn.clear(); hintFr.clear(); bossEn.clear(); hpBarks.clear(); w.lies = 0; for (Enemy& e : w.e) if (e.on && e.lie) e.st = E_DEAD; for (Shot& s : w.s) s.on = 0; for (Haz& h : w.h) if (h.kind != H_HOLE) h.on = 0; for (Cut& q : w.c) if (q.foe) q.on = 0; if (w.p.sight) w.p.sight = 0; w.p.hp = (int16_t)(hpMax = PLAYER_HP); if (setId == SET_ROAD) { w.b.z0 = boundsBack[0]; w.b.z1 = boundsBack[1]; } deathsHere = 0; marks.clear(); } break;
    case W_ENDING: if (w.p.z < -11.5f && std::fabs(w.p.x) > 2) { north = w.p.x < 0 ? 1 : 2; fork = false; waitFor = W_NONE; } break;
    default: break; } (void)in; }

void Director::tick(const Keys& k0) {
    Keys k = k0; now += DT; modeT += DT; if (k.lang) french = !french;
    // things that move whatever happens
    camDist = ease(camDist, camDistTo, .035f); camPitch = ease(camPitch, camPitchTo, .035f); bars = ease(bars, barsTo, .07f); if (sewn < sewTo) sewn = std::min(sewTo, sewn + sewSpeed * DT); else sewn = std::max(sewTo, sewn - sewSpeed * DT);
    float fs = fadeSpeed * DT; auto ap = [&](float& a, float b) { a += clamp(b - a, -fs, fs); }; if (fadeTo.w > fade.w) { fade.x = fadeTo.x; fade.y = fadeTo.y; fade.z = fadeTo.z; } ap(fade.w, fadeTo.w); shake = std::max(0.f, shake - DT * 2.6f); aberr = std::max(0.f, aberr - DT * 2.2f); if (cardT >= 0) { cardT += DT; if (cardT > 5) cardT = -1; }
    if (hintT <= 0 && mode == M_PLAY && (waitFor == W_REACH || waitFor == W_NEAR) && !hintEn.empty() && std::hypot(w.p.vx, w.p.vz) < .001f) hintT = 11;   // standing still: say again how to walk
    hintT -= DT; barkT -= DT; thinkT -= DT; float dy = camQ * PI / 2 - camYaw; camYaw += dy * .10f;
    for (Part& q : parts) { q.life -= DT * (w.p.sight ? .25f : 1); q.p = q.p + q.v * (DT * (w.p.sight ? .25f : 1)); q.v.y -= (q.kind == 1 ? 3.5f : 7) * DT; q.v = q.v * (q.kind == 1 ? .955f : .985f); if (q.p.y < .03f) { q.p.y = .03f; q.v = q.v * .6f; q.v.y = 0; } } parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Part& p) { return p.life <= 0; }), parts.end()); lands.erase(std::remove_if(lands.begin(), lands.end(), [&](const Land& l) { return now - l.at > .6; }), lands.end());
    for (Actor& a : actors) { a.alpha += clamp(a.alphaTo - a.alpha, -DT * 1.1f, DT * 1.1f); a.flash = std::max(0.f, a.flash - DT * 2); float dx = a.tx - a.x, dz = a.tz - a.z, d = std::hypot(dx, dz); if (d > .03f && a.speed > 0) { float s = std::min(d, a.speed * DT); a.x += dx / d * s; a.z += dz / d * s; a.yaw = std::atan2(dx, dz); if (a.clip != "run") { a.clip = "run"; a.clipAt = now; } } else if (a.clip == "run") { a.clip = "idle"; a.clipAt = now; } } actors.erase(std::remove_if(actors.begin(), actors.end(), [](const Actor& a) { return a.alpha <= 0; }), actors.end());

    if (mode == M_TITLE) { if (k.turnL || k.down) menu = std::max(0, menu - 1), synthSfx(SFX_UI); if (k.turnR || k.up) menu = std::min(unlocked, menu + 1), synthSfx(SFX_UI, 1, 0, 1.2f); if (k.ok && modeT > .6f) { synthSfx(SFX_BELL, .6f); startChapter(menu); } synthMood(0, 0); return; }
    if (mode == M_CREDITS) { barsTo = 0; if (k.ok && modeT > 4) title(); synthMood(0, 0); return; }
    if (mode == M_DYING) { if (modeT > .25f) sewTo = .35f, sewSpeed = .8f; rewindK = ease(rewindK, .0f, .1f); if (modeT > DYING_TIME) { mode = M_REWIND; modeT = 0; rewindPos = (float)past.size(); synthSfx(SFX_REWIND); } return; }
    if (mode == M_REWIND) { rewindK = ease(rewindK, 1, .2f); rewindPos -= std::max(1.f, past.size() / (REWIND_TIME * HZ)); sewTo = 1; sewSpeed = .9f; if (rewindPos < 0 || modeT > REWIND_TIME + .3f || past.empty()) { restore(); synthMood(1, 0); if (waitFor == W_FIGHT && !hintEn.empty()) hintT = 11;   // whoever just died may need the rule again
        } return; }
    rewindK = ease(rewindK, 0, .12f);
    if (k.turnL && !fork) camQ--; if (k.turnR && !fork) camQ++;
    if (waitFor == W_WALK) { k.in = Input(); float dx = walkX - w.p.x, dz = walkZ - w.p.z, d = std::hypot(dx, dz); float s = std::min(1.f, d * 1.6f) * .62f; k.in.mx = dx / std::max(d, .01f) * s; k.in.mz = dz / std::max(d, .01f) * s; }
    else { float c = std::cos(camQ * PI / 2), s = std::sin(camQ * PI / 2); float mx = k.in.mx, mz = k.in.mz; k.in.mx = mx * c + mz * s; k.in.mz = -mx * s + mz * c; if (bot && w.ally) { k.in = Input(); if (waitFor == W_FIGHT) k.in = botPlay(w, vis); else if (waitFor == W_REACH) { k.in = w.chase ? botPlay(w, vis) : Input(); k.in.mz -= .9f; k.in.mx += clamp(-w.p.x * .5f, -.5f, .5f); for (int i = 0; i < w.b.n; i++) { float dx = w.p.x - w.b.solids[i].x, dz = w.p.z - w.b.solids[i].z; if (dz > 0 && dz < 2.4f && std::fabs(dx) < w.b.solids[i].r + .5f) k.in.mx += dx > 0 ? 1.2f : -1.2f; } } else if (waitFor == W_NEAR) { k.in.mx = clamp(nearX - w.p.x, -1, 1); k.in.mz = clamp(nearZ - w.p.z, -1, 1); } else if (waitFor == W_STRUCK) k.in.strike = true; else if (waitFor == W_FINALE) { float dx = w.p.x - recCutX, dz = w.p.z - recCutZ, d = std::hypot(dx, dz); if (d < 4) { k.in.mx = d > .1f ? dx / d : 1; k.in.mz = d > .1f ? dz / d : 0; } } else if (waitFor == W_ENDING) { k.in.mz = -1; k.in.mx = w.p.z < -7 ? -.7f : 0; } } if (!w.ally) k.in = Input(); }
    bool wantHit = k.in.strike || k.in.dash; if (hitstop > 0 && !wantHit) { hitstop--; evs.clear(); }
    else { hitstop = 0; w.step(k.in, &evs); if (w.p.sight) thinkT = std::min(thinkT, 1.f); if (canRewind && w.tick % PAST_EVERY == 0) { if (past.size() >= PAST_MAX) { std::vector<World> h; for (size_t i = 0; i < past.size(); i += 2) h.push_back(past[i]); past.swap(h); } past.push_back(w); } if (recording && rec.size() < 3600) rec.push_back({w.p.x, w.p.z, w.p.yaw, w.p.st, w.p.t}); }
    if (finaleT >= 0) finaleTick();
    // footsteps
    { V3 pp{w.p.x, 0, w.p.z}; if (len(pp - lastStep) > .62f) { V3 d = norm(pp - lastStep); lastStep = pp; stepSide ^= 1; if (set.snow) gfxStampSnow(pp + V3{d.z, 0, -d.x} * (stepSide ? .10f : -.10f), .085f, .85f, std::atan2(d.x, d.z), 1.9f); synthSfx(SFX_STEP, set.snow ? .55f : .35f); } if (set.snow) for (int i = 0; i < MAX_E; i++) if (w.e[i].on && !w.e[i].hidden && !w.e[i].lie && w.e[i].st == E_MOVE && w.wtick % 18 == (unsigned)i && w.worldTicks()) gfxStampSnow({w.e[i].x + ((w.wtick / 18) & 1 ? .11f : -.11f), 0, w.e[i].z}, .10f, .8f, w.e[i].yaw, 1.8f); }
    if (mode == M_PLAY) events(); else evs.clear();
    if (mode != M_PLAY) return;
    for (HpBark& b : hpBarks) if (!b.done) { int kd = kindOf(cmds[b.cmd].a[1]); for (Enemy& e : w.e) if (e.on && !e.lie && e.kind == kd && e.hp <= b.hp) { b.done = true; bark(cmds[b.cmd]); } }
    // what she sees — twice, once as if she had stepped aside: where both agree, it is certain
    if (waitFor == W_FIGHT || w.chase || waitFor == W_REACH) { foresee(w, vis, w.p.sight); World o = w; o.p.x += w.p.x > (w.b.x0 + w.b.x1) * .5f ? -2.6f : 2.6f; o.p.z += 1.4f; foresee(o, alt, w.p.sight); } else { vis.n = 0; vis.blows.clear(); }
    waitStep(k, k.in); run();
    float mood = waitFor == W_FIGHT || w.chase || finaleT >= 0 ? 1.f : (w.ally ? .3f : .08f); synthMood(mood, w.p.sight ? .82f : setId == SET_PLAZA && chapter == 0 ? .25f : 0); }

// ---------------------------------------------------------------- the picture
void Director::drawWorld(Frame& f, const World& W, bool visions) {
    float t = (float)now; V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}; V3 fw = norm(f.at - f.eye), up = cross(right, fw); auto quadUp = [&](V3 c, float sx, float sy, int kind, V4 col, V4 par = {}) { Fx e; e.c = c; e.u = right * sx; e.v = up * sy; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); }; auto flat = [&](float x, float z, float yaw, float sx, float sz, int kind, V4 col, V4 par = {}, float y = .035f) { Fx e; e.c = {x, y, z}; e.u = V3{std::cos(yaw), 0, -std::sin(yaw)} * sx; e.v = V3{std::sin(yaw), 0, std::cos(yaw)} * sz; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); };
    // --- Clare
    auto clare = [&](float x, float z, float yaw, int st, int pt, bool moving, int swing) { Sprite s; s.sheet = SH_CLARE; s.pos = {x, 0, z}; s.yaw = yaw; s.glow = 2; float age = pt / 60.f; const char* c = "idle"; float fps = 5; if (st == P_STRIKE) { c = swing ? "slash" : "slash2"; fps = -20; } else if (st == P_DASH) { c = "dash"; fps = -9; } else if (st == P_HURT || st == P_DEAD) { c = st == P_DEAD && pt > 14 ? "kneel" : "hurt"; fps = -9; } else if (moving) { c = "run"; fps = 12; } if (fps > 0) age = t; s.anim = clipAnim(SH_CLARE, c, now, age, fps, &s.loop); return s; };
    const Player& p = W.p; bool moving = std::hypot(p.vx, p.vz) * HZ > .7f; Sprite cs = clare(p.x, p.z, p.yaw, p.st, p.t, moving, p.swing); if (p.inv > 0 && p.st != P_DEAD && (p.inv / 4) % 2) cs.flash = .10f; f.sprites.push_back(cs); f.lights.push_back({{p.x, 1.5f, p.z}, V3{.42f, .56f, .95f} * (.55f + sightK), 4.6f, 0, false});
    if (p.st == P_DASH) for (int k = 1; k <= 3; k++) { Sprite g = cs; g.pos = cs.pos - V3{p.dx, 0, p.dz} * (.42f * k); g.ghost = .75f - k * .18f; g.tint = BLUE; g.shadow = 0; f.sprites.push_back(g); }
    if (visions) for (const Mark& m : marks) { Sprite g = clare(m.x, m.z, m.yaw, P_DEAD, 60, false, 0); g.ghost = .34f; g.tint = {.8f, .9f, 1.3f, 1}; g.shadow = 0; f.sprites.push_back(g); }
    // --- the others
    auto foe = [&](const Enemy& e, bool run, bool future) { Sprite s; s.sheet = KIND_SHEET[e.kind]; s.pos = {e.x, 0, e.z}; s.yaw = e.yaw; s.scale = SHEETS[s.sheet].scale; s.shadow = e.lie ? 0.f : 1.f; const char* c = "idle"; float fps = 5, age = t + e.x; float L = phaseLen(e) / 60.f; switch (e.st) { case E_WIND: c = "windup"; fps = -4 / std::max(.1f, L * .8f); age = e.t / 60.f; break; case E_STRIKE: c = "strike"; fps = -2 / std::max(.05f, L); age = e.t / 60.f; break; case E_RECOVER: c = "recover"; fps = -4 / std::max(.1f, L); age = e.t / 60.f; if (e.kind == K_KING && e.evade > 0) { c = "idle"; fps = 5; age = t; } break; case E_HURT: c = "hurt"; fps = 5; break; case E_STUN: c = e.kind == K_KING ? "kneel" : "hurt"; fps = 5; break; case E_DEAD: c = "die"; fps = -9; age = e.t / 60.f; if (!future) s.tint.w = clamp(1 - (e.t - 20) / 45.f, 0, 1); break; default: if (run) { c = "run"; fps = e.kind == K_SPIROLO ? 18 : 11; } } if (e.lie && e.st == E_DEAD) { s.tint.w = clamp(1 - e.t / 14.f, 0, 1); } s.anim = clipAnim(s.sheet, c, now, age, fps, &s.loop); s.flash = e.flash > 0 ? .55f * std::min(1.f, e.flash / 10.f) : 0; return s; };
    // whoever stands between the viewer and Clare turns to gauze: she is always visible
    auto veil = [&](Sprite& s) { float dx = s.pos.x - p.x, dz = s.pos.z - p.z, c = std::cos(f.camYaw), n = std::sin(f.camYaw), sx = dx * c - dz * n, near = dx * n + dz * c; if (std::fabs(sx) < .8f * s.scale && near > .1f && near < 1.9f * s.scale) s.tint.w *= .45f; };
    for (int i = 0; i < MAX_E; i++) { const Enemy& e = W.e[i]; if (!e.on) continue; bool run = e.st == E_MOVE && !W.truce && e.kind != K_HIRI; if (e.kind == K_HIRI && W.foes() <= 1) run = true; Sprite s = foe(e, run, false); if (w.ally) veil(s); if (e.hidden) { if (e.seen <= 0 && e.st != E_DEAD) { if (e.st == E_WIND || e.st == E_STRIKE) flat(e.x, e.z, 0, .5f, .5f, FX_BLOB, {.0f, .0f, .02f, .25f}); } else { s.tint.w *= e.st == E_DEAD ? 1 : clamp(e.seen / 45.f, 0, 1) * .8f; f.sprites.push_back(s); } } else f.sprites.push_back(s);
        if (e.kind <= K_BRUTE && s.tint.w > .05f) f.lights.push_back({{e.x, 1.7f * s.scale, e.z}, V3{2.6f, 1.25f, .42f} * (s.tint.w * (e.st == E_WIND ? .95f + .5f * e.t / 40.f : .55f)), 4.4f, .14f, false});
        if (e.st == E_WIND && !e.hidden) { float k = e.t / (float)phaseLen(e); if (k > .55f && !(e.lie && false)) quadUp({e.x, 1.55f * s.scale, e.z}, .5f * k, .5f * k, FX_GLOW, {2.2f * (k - .55f), 1.0f * (k - .55f), .3f * (k - .55f), 0}); }
        if (e.kind == K_SPIROLO && e.st == E_STRIKE) for (int k = 1; k <= 5; k++) { Sprite g = s; g.pos = s.pos - V3{e.dx, 0, e.dz} * (.7f * k); g.ghost = .8f - k * .13f; g.tint = {.6f, 1.5f, 1.6f, 1}; g.shadow = 0; f.sprites.push_back(g); }
        // --- where it will be
        if (!visions || !vis.n || e.st == E_DEAD) continue; for (int q = 0; q < vis.n; q++) { const Enemy& g = vis.at[q].e[i]; if (!g.on || g.kind != e.kind) continue; const Enemy& g2 = alt.n > q ? alt.at[q].e[i] : g; bool sure = std::hypot(g.x - g2.x, g.z - g2.z) < .12f && g.st == g2.st; float d = std::hypot(g.x - e.x, g.z - e.z); bool same = d < .28f && g.st == e.st; bool main = vis.when[q] == HORIZON; if (same && !e.hidden) continue; bool rn = g.st == E_MOVE; Sprite s2 = foe(g, rn, true); s2.flash = 0; s2.tint = sure ? GOLD : BLUE; s2.ghost = (main ? .95f : .40f) * (g.st == E_DEAD ? .6f : 1); s2.certain = sure; if (g.st == E_HURT || g.st == E_DEAD) s2.tint = {1.2f, 1.8f, 2.2f, 1}; f.sprites.push_back(s2);
            if (main && d > .5f) { float yaw = std::atan2(g.x - e.x, g.z - e.z); V4 col = sure ? V4{1.3f, .7f, .2f, 0} : V4{.25f, .55f, 1, 0}; flat((e.x + g.x) * .5f, (e.z + g.z) * .5f, yaw, .028f, d * .5f, FX_THREAD, col, {d * 2.4f, sure ? 0.f : 1.6f, 0, 0}, .045f); } } }
    if (visions) for (const Blow& b : vis.blows) { bool sure = b.in <= 40; float k = 1 - b.in / (float)HORIZON; V4 col = sure ? V4{1.7f, .72f, .20f, 0} : V4{.22f, .5f, .95f, 0}; float al = sure ? .55f + .45f * k : .28f; flat(b.x + std::sin(b.yaw) * b.len * .5f, b.z + std::cos(b.yaw) * b.len * .5f, b.yaw, b.r + .12f, b.len * .5f, FX_LINE, col * al, {k, std::floor(b.len * 1.4f), 0, 0}); }
    // --- blades hanging in the air
    for (const Cut& c : W.c) if (c.on) { float k = 1 - clamp(c.t / (float)HORIZON, 0, 1); bool hit = c.t <= 0; float out = hit ? 1 - clamp(-c.t / 22.f, 0, 1) : 1; V4 col = c.foe ? V4{2.0f, .35f, .22f, .2f} : hit ? V4{1.5f, 1.9f, 2.6f, .3f} : V4{ease(.45f, 1.7f, k * k), ease(.95f, 1.25f, k), ease(1.7f, .7f, k * k), .15f}; Fx e; e.kind = FX_ARC; e.c = {c.x, .95f, c.z}; float R = 1.72f + (hit ? .25f * (1 - out) : 0); float tilt = c.side ? .34f : -.34f; e.u = V3{std::cos(c.yaw), tilt, -std::sin(c.yaw)} * R; e.v = V3{std::sin(c.yaw), -.08f, std::cos(c.yaw)} * R; e.col = col * (hit ? out * 1.6f : .42f + .55f * k * k); e.par = {1.12f, hit ? 1 : clamp((HORIZON - c.t) / 7.f, 0, 1), hit ? out : k * .25f, hit ? .40f : .10f + .10f * k}; f.fx.push_back(e); if (c.foe && !hit) flat(c.x, c.z, 0, .95f, .95f, FX_DISC, {1.4f * (.3f + k), .25f, .15f, 0}, {k, 0, 0, 0}); else if (!hit) flat(c.x + std::sin(c.yaw) * .85f, c.z + std::cos(c.yaw) * .85f, 0, 1.25f, 1.25f, FX_RING, V4{.3f, .6f, 1, 0} * (.16f + .3f * k), {.05f, 14, 1, 0}); }
    for (const Land& l : lands) { float k = 1 - (float)(now - l.at) / .6f; f.lights.push_back({l.p, (l.foe ? V3{3, .7f, .4f} : V3{1.6f, 2.3f, 3.4f}) * (k * k * 1.5f), 6.5f, 0, false}); }
    for (const Shot& s : W.s) if (s.on) { float yaw = std::atan2(s.vx, s.vz); V4 col = s.kind ? V4{1.5f, .9f, 2.2f, .5f} : V4{2.2f, 1.4f, .6f, .5f}; Fx e; e.c = {s.x, 1.0f, s.z}; e.u = V3{std::cos(yaw), 0, -std::sin(yaw)} * (s.kind ? .13f : .05f); e.v = V3{std::sin(yaw), 0, std::cos(yaw)} * (s.kind ? .30f : .48f); e.kind = FX_SHARD; e.col = col; f.fx.push_back(e); quadUp({s.x, 1.0f, s.z}, .42f, .42f, FX_GLOW, col * .5f); flat(s.x + s.vx * 14, s.z + s.vz * 14, yaw, .05f, std::hypot(s.vx, s.vz) * 14, FX_THREAD, V4{1.2f, .6f, .2f, 0}, {6, 0, 0, 0}); }
    for (const Haz& h : W.h) if (h.on) {
        if (h.kind == H_HOLE) { float k = clamp((600 - h.t) / 8.f, 0, 1) * clamp(h.t / 40.f, 0, 1); flat(h.x, h.z, 0, h.r * 1.35f * k, h.r * 1.35f * k, FX_BLOB, {.001f, .006f, .016f, 1}, {}, .012f); flat(h.x, h.z, h.x, h.r * 1.7f * k, h.r * 1.7f * k, FX_CRACK, {.6f, 1.1f, 1.5f, 0}, {9, h.x * 3 + h.z, 0, 0}, .03f); flat(h.x, h.z, 0, h.r * k, h.r * k, FX_RING, {.35f, .8f, 1.1f, 0}, {.07f, 0, 0, 0}, .034f); continue; }
        float T = h.kind == H_HAND ? 72.f : h.kind == H_ROCK ? 60.f : 58.f; float k = 1 - clamp(h.t / T, 0, 1); if (h.t > 0) flat(h.x, h.z, 0, h.r, h.r, FX_DISC, V4{1.75f, .70f, .20f, 0} * (.35f + .65f * k), {k, 0, 0, 0}); else flat(h.x, h.z, 0, h.r * (1 - h.t * .03f), h.r * (1 - h.t * .03f), FX_RING, V4{1.8f, 1.2f, .7f, 0} * (1 + h.t / 26.f), {.18f, 0, 0, 0});
        if (h.kind == H_HAND) { float y = h.t > 0 ? 9.f * std::pow(clamp(h.t / 40.f, 0, 1), 1.6f) + .02f : .02f + 7 * std::pow(clamp(-h.t / 26.f, 0, 1), 2.f); f.draws.push_back({handMesh, translate({h.x, y, h.z}) * rotY(PI + (h.x > 0 ? -.45f : .45f)), {1, 1, 1, 0}}); }
        if (h.kind == H_ROCK && h.t > 0 && h.t < 34) { float y = 7.f * h.t / 34.f; quadUp({h.x, y + .4f, h.z}, .55f, .55f, FX_SHARD, {.30f, .36f, .50f, 1}); } }
    if (finaleT >= 0) { int L = (int)std::min<size_t>(rec.size(), 260); int i = (int)rec.size() - L + std::min(finaleT, L - 1); if (i >= 0 && L > 2) { const Rec& r = rec[i]; const Rec& q = rec[std::max(0, i - 1)]; Sprite g = clare(r.x, r.z, r.yaw, finaleT >= L ? P_STRIKE : P_FREE, finaleT - L, std::hypot(r.x - q.x, r.z - q.z) > .01f && finaleT < L, 1); g.ghost = finaleT > L + 40 ? clamp(1 - (finaleT - L - 40) / 30.f, 0, 1) : 1; g.tint = BLUE; g.certain = 1; f.sprites.push_back(g); f.lights.push_back({{r.x, 1.4f, r.z}, {.5f, 1.1f, 2}, 5, 0, false}); }
        float cx = recCutX + std::sin(recCutYaw) * .85f, cz = recCutZ + std::cos(recCutYaw) * .85f; float k = clamp(finaleT / (float)(L + HORIZON), 0, 1); flat(cx, cz, 0, 1.75f, 1.75f, FX_DISC, V4{1.75f, .80f, .22f, 0} * (.3f + .7f * k), {k, 0, 0, 0}); if (finaleT >= L) { Fx e; e.kind = FX_ARC; e.c = {recCutX, .95f, recCutZ}; e.u = V3{std::cos(recCutYaw), .34f, -std::sin(recCutYaw)} * 1.9f; e.v = V3{std::sin(recCutYaw), 0, std::cos(recCutYaw)} * 1.9f; float q = (finaleT - L) / (float)HORIZON; e.col = V4{1, 1.2f, 1.6f, .15f} * (.6f + q); e.par = {1.12f, clamp(q * 8, 0, 1), q * .3f, .14f + .1f * q}; f.fx.push_back(e); } }
}

void Director::compose(Frame& f, int, int) {
    f = set.look; f.time = (float)now; f.lights = set.lights; const World* W = &w; if (mode == M_REWIND && !past.empty()) W = &past[(size_t)clamp(rewindPos, 0, past.size() - 1.f)]; const Player& p = W->p;
    // camera
    V3 want = camMode == 1 ? camFix : V3{p.x, 1, p.z}; if (camMode == 2) for (const Enemy& e : W->e) if (e.on && !e.lie) { want = V3{(e.x * .6f + p.x * .4f), 1, (e.z * .6f + p.z * .4f)}; } if (camMode == 0 && mode == M_PLAY) { V3 c{0, 0, 0}; int n = 0; for (const Enemy& e : W->e) if (e.on && e.st != E_DEAD && std::hypot(e.x - p.x, e.z - p.z) < 11) { c = c + V3{e.x, 0, e.z}; n++; } if (n) { c = c * (1.f / n); want = V3{ease(p.x, c.x, .28f), 1, ease(p.z, c.z, .28f)}; } else if (w.ally) { want.x += p.hx * 34; want.z += p.hz * 34 - (camQ % 4 == 0 ? .9f : 0); } } if (giants && w.chase) want.z -= 1.4f; if (camMode == 0 && set.round > 0) want = want * .85f + V3{0, .15f, 0}; if (setId == SET_BRIDGE && camMode == 0) want.x *= .5f;
    static float wide = 0; bool last = finaleT >= 0 && mode == M_PLAY; if (last) want = V3{(p.x + recCutX) * .5f, 1, (p.z + recCutZ) * .5f}; wide = ease(wide, last ? clamp(std::hypot(p.x - recCutX, p.z - recCutZ) * .75f - 2, 0, 6) : 0, .05f);   // the last blow: keep her and the blade in one picture
    if ((w.ally || camMode == 2) && !last && mode == M_PLAY) { float hw = camDist * .42f, hd = camDist * .30f; want.x = clamp(want.x, p.x - hw, p.x + hw); want.z = clamp(want.z, p.z - hd, p.z + hd); }   // never lose her
    camAt = camAt + (want - camAt) * (mode == M_REWIND ? .3f : .075f); sightK = ease(sightK, w.p.sight && mode == M_PLAY ? 1.f : 0.f, .16f); float d = (camDist + wide) * (1 - .10f * sightK), pitch = camPitch + (mode == M_TITLE ? .02f * std::sin(f.time * .3f) : 0); float yaw = camYaw + (mode == M_TITLE ? .10f * std::sin(f.time * .16f) : 0); float sx = std::sin(f.time * 71) * shake * .09f, sy = std::sin(f.time * 87 + 1) * shake * .09f; f.at = camAt + V3{sx, sy, 0}; f.eye = f.at + V3{std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)} * d; f.camYaw = yaw; f.focus = {p.x, 0, p.z}; f.post.focus = d; f.sewn = sewn; if (mode == M_TITLE) f.sewR = 5 + 9 * sewn; if (w.chase) f.unpickZ = W->chaseZ; else if (setId == SET_BRIDGE && w.b.x1 > 3) f.unpickZ = -47.5f;   // the gate would stand in front of the arena
    f.draws.push_back({set.mesh, M4(), {1, 1, 1, 0}});
    drawWorld(f, *W, mode == M_PLAY);
    for (const Actor& a : actors) { Sprite s; s.sheet = a.sheet; s.pos = {a.x, 0, a.z}; s.yaw = a.yaw; s.scale = SHEETS[a.sheet].scale; s.tint.w = a.alpha; s.flash = a.flash; bool lp = a.clip == "idle" || a.clip == "run" || a.clip == "giggle" || a.clip == "cower"; s.anim = clipAnim(a.sheet, a.clip.c_str(), now, lp ? f.time + a.x : (float)(now - a.clipAt), a.clip == "run" ? 11 : lp ? (a.clip == "idle" ? 4.5f : 7) : -8, &s.loop); f.sprites.push_back(s); if (a.sheet >= SH_GUARD && a.sheet <= SH_BRUTE) f.lights.push_back({{a.x, 1.5f, a.z}, V3{2.6f, 1.25f, .42f} * (.5f * a.alpha), 4, .2f, false}); if (a.sheet == SH_DESIRIS) f.lights.push_back({{a.x, 1.6f, a.z}, V3{.5f, 1.1f, 1.6f} * .8f, 4.5f, 0, false}); }
    if (giants) { giantZ = ease(giantZ, p.z - 12.5f, .04f); for (int q = -1; q <= 1; q += 2) { Sprite s; s.sheet = q < 0 ? SH_DOLLR : SH_DOLLB; s.pos = {q * 7.4f, -7.5f + .5f * std::sin(f.time * 1.3f + q), giantZ}; s.yaw = q * -.35f; s.scale = 7.2f; s.shadow = 0; s.anim = clipAnim(s.sheet, "giggle", now, f.time, 5, &s.loop); f.sprites.push_back(s); f.lights.push_back({{q * 5.2f, 4.f, giantZ + 5}, q < 0 ? V3{2.2f, .7f, .6f} : V3{3.4f, 2.0f, 2.2f}, 13, .05f, false}); } }
    if (fork) for (int q = -1; q <= 1; q += 2) { float u = std::fmod(f.time * .16f, 1.f); Sprite g; g.sheet = SH_CLARE; g.pos = {q * (.8f + u * 6.5f), 0, w.p.z > -8 ? -7.f - u * 9 : -8.f - u * 9}; g.yaw = std::atan2(q * 6.5f, -9.f); g.ghost = .9f * smooth(clamp(u * 5, 0, 1)) * smooth(clamp((1 - u) * 5, 0, 1)); g.tint = BLUE; g.anim = clipAnim(SH_CLARE, "run", now, f.time, 9, &g.loop); f.sprites.push_back(g); }
    V3 right{std::cos(yaw), 0, -std::sin(yaw)}, up = cross(right, norm(f.at - f.eye)); for (const Part& q : parts) { float k = q.life / q.max; Fx e; e.c = q.p; e.col = q.col * k; if (q.kind == 1) { V3 dir = norm(q.v + V3{.01f, .3f, 0}); V3 side = norm(cross(dir, norm(f.at - f.eye))); e.u = side * .022f; e.v = dir * (q.size * .5f); e.kind = FX_THREAD; e.par = {0, 0, 0, 0}; } else { e.u = right * (q.size * (.4f + .6f * k)); e.v = up * (q.size * (.4f + .6f * k)); e.kind = FX_SHARD; } f.fx.push_back(e); }
    Post& P = f.post; P.sight = sightK; P.rewind = rewindK * (mode == M_REWIND ? 1 : .6f); P.letterbox = bars; P.fade = fade; P.aberration = aberr * 1.4f + sightK * .35f + rewindK * 1.5f; if (mode == M_DYING) { P.sight = std::max(P.sight, clamp(modeT * 1.5f, 0, .8f)); P.vignette = 1.6f; }
    ui(f); }

// ---------------------------------------------------------------- words and signs
float Director::text(Frame& f, int face, float size, float x, float y, const std::string& s, V4 col, int align, int maxc) {
    const Font& F = gfxFont(face); std::vector<uint32_t> u = utf8(s); auto gl = [&](uint32_t c) { const Glyph* g = F.find(c); return g ? g : F.find('?'); }; float wd = 0; for (uint32_t c : u) if (const Glyph* g = gl(c)) wd += g->adv * size; if (!f.ui.capacity()) f.ui.reserve(400); float px = align == 1 ? x - wd * .5f : align == 2 ? x - wd : x; if (col.w <= 0) return wd; int n = 0;
    for (uint32_t c : u) { if (maxc >= 0 && n++ >= maxc) break; const Glyph* g = gl(c); if (!g) continue; if (c != ' ') { UiQuad q{px + g->xo * size, y + g->yo * size, g->w * size, g->h * size, g->u0, g->v0, g->u1, g->v1, {0, 0, .02f, col.w * .75f}, 0, 0}; q.x += size * .045f; q.y += size * .055f; f.ui.push_back(q); q.x -= size * .045f; q.y -= size * .055f; q.col = col; q.par = face == 2 ? 1.f : 0.f; f.ui.push_back(q); } px += g->adv * size; } return wd; }
std::vector<std::string> Director::wrap(int face, float size, const std::string& s, float width) { std::vector<std::string> o; std::istringstream is(s); std::string w1, line; Frame d; while (is >> w1) { std::string t = line.empty() ? w1 : line + " " + w1; if (text(d, face, size, 0, 0, t, {0, 0, 0, 0}) > width && !line.empty()) { o.push_back(line); line = w1; } else line = t; } if (!line.empty()) o.push_back(line); return o; }
void Director::ui(Frame& f) {
    const V4 GOLDT{.93f, .72f, .38f, 1}, PALE{.95f, .94f, .90f, 1}, DIM{.62f, .68f, .82f, 1}; auto A = [](V4 c, float a) { c.w *= clamp(a, 0, 1); return c; }; auto rect = [&](float x, float y, float w1, float h, V4 c, float kind = 1, float par = 0, float u0 = 0) { UiQuad q{x, y, w1, h, u0, 0, 1, 1, c, kind, par}; f.ui.push_back(q); };
    if (mode == M_TITLE) { float a = clamp(modeT * .7f - .3f, 0, 1); rect(0, 0, 1280, 330, {.004f, .007f, .03f, .62f * a}, 5); text(f, 2, 96, 640, 178, "CLAREVOYANCE", A(PALE, a), 1); float b = clamp(modeT * .7f - 1, 0, 1); text(f, 2, 30, 640, 226, "S O L S T I C E", A(GOLDT, b), 1); rect(430, 246, 420, 3, A(GOLDT, b * .8f), 3); text(f, 1, 24, 640, 284, tr("Her blade cuts one second late.", "Sa lame coupe avec une seconde de retard."), A(PALE, b * .9f), 1);
        float c = clamp(modeT - 1.6f, 0, 1); std::string t = menu == 0 ? tr("SPACE - Begin", "ESPACE - Commencer") : tr("SPACE - Chapter ", "ESPACE - Chapitre ") + ROMAN[std::min(menu, 7)]; if (menu > 0) for (const Cmd& q : cmds) if (q.op == "chapter" && atoi(q.a[0].c_str()) == menu) t += "  " + tr(q.en, q.fr); text(f, 0, 28, 640, 620, t, A(PALE, c * (.75f + .25f * std::sin((float)now * 2.4f))), 1); if (unlocked > 0) text(f, 0, 19, 640, 652, tr("Q / E: chapter", "Q / E : chapitre"), A(DIM, c), 1); text(f, 0, 18, 640, 692, tr("L: français     M: sound     headphones recommended", "L : English     M : son     casque recommandé"), A(DIM, c), 1); return; }
    if (mode == M_CREDITS) { rect(0, 0, 1280, 720, {.004f, .007f, .03f, .72f * clamp(modeT * .5f, 0, 1)}); float a = clamp(modeT * .6f - .4f, 0, 1); text(f, 2, 64, 640, 250, tr("THE END", "FIN"), A(PALE, a), 1); text(f, 1, 28, 640, 318, tr("Futures refused: ", "Futurs refusés : ") + std::to_string(refused), A(GOLDT, a), 1); text(f, 0, 22, 640, 372, refused == 0 ? tr("You really have never been wrong.", "Tu ne t'es vraiment jamais trompé.") : tr("None of them happened.", "Aucun n'a eu lieu."), A(DIM, clamp(modeT * .6f - 1.2f, 0, 1)), 1); text(f, 2, 24, 640, 500, "CLAREVOYANCE: SOLSTICE", A(PALE, clamp(modeT * .6f - 1.8f, 0, 1)), 1); text(f, 0, 20, 640, 534, tr("a world by Jack Le Hamster, sewn with Claude", "un monde de Jack Le Hamster, cousu avec Claude"), A(DIM, clamp(modeT * .6f - 1.8f, 0, 1)), 1); if (modeT > 4) text(f, 0, 20, 640, 650, tr("SPACE", "ESPACE"), A(DIM, .6f + .4f * std::sin((float)now * 3)), 1); return; }
    if (mode == M_DYING || mode == M_REWIND) { float a = mode == M_DYING ? clamp((modeT - .35f) * 3, 0, 1) : clamp(1.6f - modeT, 0, 1); static const char* EN[5] = {"No. That is not how it happens.", "No. Not that one, either.", "I see it. I refuse it.", "Again. From the first stitch.", "That thread ends there. I take another."}; static const char* FR[5] = {"Non. Ce n'est pas comme ça que ça se passe.", "Non. Celui-là non plus.", "Je le vois. Je le refuse.", "Encore. Depuis le premier point.", "Ce fil s'arrête là. J'en prends un autre."}; int i = std::max(0, refused - 1) % 5; text(f, 1, 42, 640, 350, tr(EN[i], FR[i]), A(PALE, a), 1); return; }
    // chapter card
    if (cardT >= 0) for (const Cmd& q : cmds) if (q.op == "chapter" && atoi(q.a[0].c_str()) == chapter) { float a = clamp(cardT * 1.4f - .5f, 0, 1) * clamp((5 - cardT) * 1.2f, 0, 1); text(f, 2, 26, 640, 292, ROMAN[std::min(chapter, 7)], A(GOLDT, a), 1); text(f, 2, 62, 640, 356, tr(q.en, q.fr), A(PALE, a), 1); rect(440, 378, 400, 3, A(GOLDT, a), 3); }
    // life: five knots; the Sight: a thread that runs out
    float hud = 1 - bars; if (hud > .05f && w.ally && chapter > 0 && chapter < 7) { if (w.canDash || w.canStrike) for (int i = 0; i < hpMax; i++) { bool full = i < w.p.hp; float x = 38 + i * 32, k = full && w.p.hp == 1 ? .7f + .3f * std::sin((float)now * 8) : 1; rect(x, 652, 26, 26, {.01f, .015f, .05f, .75f * hud}, 4); rect(x + 2, 654, 22, 22, full ? V4{.92f * k, .25f, .22f, hud} : V4{.35f, .38f, .52f, .7f * hud}, 4, full ? 0.f : .22f); }
        if (w.sightOk) { float L = 190; rect(38, 690, L, 6, {.01f, .015f, .05f, .75f * hud}); int n = 24; for (int i = 0; i < n; i++) if (i < w.p.meter * n) rect(38 + i * L / n, 691, L / n - 2.5f, 4, w.p.sight ? V4{1, .85f, .5f, hud} : V4{.45f, .80f, 1, hud}); text(f, 0, 17, 238, 698, "E", A(DIM, hud)); } }
    // boss: its thread of life
    if (!bossEn.empty() && waitFor == W_FIGHT) { float hp = 0, mx = 0; for (const Enemy& e : w.e) if (e.on && !e.lie && e.kind >= K_HIRI && e.kind != K_DOLLB && e.kind != K_DOLLR && !(e.kind == K_HIRI)) { hp += std::max<int>(0, e.hp); mx += e.hpMax; } if (w.bossMax) { hp = std::max<int>(0, w.bossHp); mx = w.bossMax; } if (setId == SET_COURT) mx = 10; float L = 460, x = 640 - L / 2; text(f, 2, 21, 640, 42, tr(bossEn, bossFr), GOLDT, 1); rect(x - 3, 53, L + 6, 9, {.01f, .015f, .05f, .8f}); int n = 46; for (int i = 0; i < n; i++) if (i < hp / std::max(1.f, mx) * n) rect(x + i * L / n, 55, L / n - 2.5f, 5, {.90f, .30f, .22f, 1}); }
    // speech
    if (waitFor == W_LINE && curLine >= 0) { const Cmd& c = cmds[curLine]; bool me = c.op == "line"; int shown = (int)((now - lineAt) * TYPE_CPS); const std::string& s = tr(c.en, c.fr); std::vector<std::string> L = wrap(0, 31, s, 880); float y = 612 - (L.size() - 1) * 38; rect(0, 646, 1280, -250, {.004f, .007f, .03f, .85f}, 5); text(f, 2, 20, 640, y - 40, me ? "CLARE" : tr(c.whoEn, c.whoFr), me ? V4{.55f, .80f, 1, 1} : GOLDT, 1); for (const std::string& l : L) { text(f, 0, 31, 640, y, l, PALE, 1, std::max(0, shown)); shown -= (int)utf8(l).size() + 1; y += 38; } if (shown > 2) rect(634, y - 18 + 2 * std::sin((float)now * 5), 11, 11, GOLDT, 4); return; }
    if (barkT > 0) { float a = clamp(barkT * 2, 0, 1); text(f, 2, 17, 640, 96, tr(barkWhoEn, barkWhoFr), A(GOLDT, a), 1); text(f, 1, 28, 640, 128, tr(barkEn, barkFr), A(PALE, a), 1); }
    if (thinkT > 0) text(f, 1, 29, 640, hintT > 0 ? 560 : 640, tr(thinkEn, thinkFr), A(PALE, clamp(thinkT, 0, 1)), 1);
    if (hintT > 0 && w.ally) { float a = clamp(hintT, 0, 1) * clamp((11 - hintT) * 2, 0, 1); std::vector<std::string> L = wrap(0, 24, tr(hintEn, hintFr), 860); float wd = 0; for (auto& l : L) wd = std::max(wd, text(f, 0, 24, 0, 0, l, {0, 0, 0, 0})); float h = L.size() * 32 + 22, y = 662 - h; rect(640 - wd / 2 - 26, y, wd + 52, h, {.012f, .020f, .065f, .82f * a}, 6); rect(640 - wd / 2 - 21, y + 5, wd + 42, h - 10, A({.80f, .60f, .30f, .8f}, a), 6, 1.4f); for (size_t i = 0; i < L.size(); i++) text(f, 0, 24, 640, y + 34 + i * 32, L[i], A(PALE, a), 1); }
}
std::string Director::status() const { char b[256]; snprintf(b, 256, "t=%.1f ch=%d mode=%d wait=%d pc=%zu/%zu op=%s p=(%.1f,%.1f) hp=%d foes=%d refused=%d", now, chapter, mode, waitFor, pc, cmds.size(), pc && pc <= cmds.size() ? cmds[pc - 1].op.c_str() : "-", w.p.x, w.p.z, w.p.hp, w.foes(), refused); return b; }
}  // namespace sol
