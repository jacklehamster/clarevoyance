// relay.cpp — THE TELEVISION OF THE HIFI SHOP (chapter 8; the user's idea: "quand on regarde la télé, on voit de près le jeu joué par une personne en livestream").
// Somebody, at home, plays this very game in front of an audience. It is no film: it is the game itself, another Director whose pad a bot holds, drawn on the glass
// (Frame::tube, FS_TUBE). Nothing comes from anywhere, and nothing is sent: he, his room and those who write to him are all invented here and in world.txt.
//
// All of it is the user's: he plays BADLY, so as to make the one who watches impatient; each time it ends in a real game over, at one great one or another, and he
// begins again FROM THE BEGINNING, with other things on him (giftsNow) and another plan (PLANS). HE NEVER BEATS DESIRIS, nor anybody else who counts (FLOOR), and so he never gets to the White City.
// He makes a remark from time to time (`remark WHEN`; his voice: tools/voices). And the TWO OF THEM are in the glass the whole time, with what they think of it on their
// faces (relayEvent): Clare is sorry for the girl in the box, Deborah is on the witch's side. Now and then they say a word (`asideme`, `asideher`), each only once.
//
// The same rule as everywhere in this town: nothing may say that it is false, and they say what they see, never what it is called.
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include "director.h"
#include "sprite_index.h"
#include "face_index.h"
#include "lips_index.h"
#include "waits.h"
namespace sol {
using namespace st;
namespace {
bool onAir = false;                                                         // the game in the television is the one that runs now
enum Phase { A_TITLE, A_ROAD, A_AWAY, A_DUEL };
enum Style { HITS, WAITS, HASTY, PROPER };
const float STEP = 1.f / HZ, OPENS = 2.6f, SHUTS = 3.2f, WARMS = .9f;        // how fast one leans to the glass and away from it; the tube when it wakes up
const float TITLE_T = 3.4f, ROAD_T = 21, AWAY_T = 9, DUEL_T = 46, GUARD = .8f, BOT_WATCHES = 14; const int TRIES = 41;     // seconds: on the title, on the road, away from his chair, in a duel before he has only one life left. How many times he had already tried before one looked
const int FLOOR = 3;                                                        // nobody great ever has less life than that
const float REMARK_GAP = 6.5f, ASIDE_GAP = 5, TALK_BASE = 1.5f, TALK_LETTER = .055f, CHAT_LEAST = 1.1f, CHAT_MOST = 3.6f, IDLE = 9; const int CHAT_LINES = 7;
const float EYES_X = 283, EYES_Y = 286, STAND_EASE = .045f, GLASS_PLAY = .60f, GLASS_ART = .72f, GLASS_DARK = .90f; const V3 HER_PAGE{792, 298, .86f};      // where the eyes are in a drawing; how soon one leans; how well one sees oneself; the eyes of the witch on her page (arc_desiris)
const float SAID_L = 560, SAID_R = 720;                                      // whoever speaks: her words stand a little to her side
const float FACE_MEDAL = 78, FACE_MIDDLE = 108, LIP_LINE = .26f;             // as in director.cpp
struct Plan { int style; Gift a, b; const char *en, *fr; };
const Plan PLANS[] = {{HITS, GF_FORCE, GF_FIRST, "hit first, think later", "taper d'abord"}, {WAITS, GF_SHEATH, GF_EYE, "patience", "la patience"}, {HASTY, GF_AGAIN, GF_QUICK, "never stand still", "ne jamais s'arrêter"}, {HITS, GF_BLAST, GF_VOLLEY, "everything explodes", "tout faire sauter"},
    {PROPER, GF_LONG, GF_SOON, "seriously, this time", "sérieusement, cette fois"}, {HASTY, GF_HEART, GF_VEIL, "not dying", "ne pas mourir"}, {HITS, GF_ECHO, GF_REACH, "hit from far away", "taper de loin"}};
struct Duel { const char* boss; int chapter, kind, starts; };                 // starts: with how much life he finds them (0: all of it)
const Duel DUELS[] = {{"desiris", 7, K_DESIRIS, 33}, {"captain", 2, K_CAPT, 0}, {"hiri", 5, K_HIRI, 0}, {"desiris", 7, K_DESIRIS, 24}, {"mochi", 3, K_MOCHI, 27}, {"bear", 6, K_BEAR, 0}, {"desiris", 7, K_DESIRIS, 16}, {"spirolo", 7, K_SPIROLO, 0}};
const char* const THEY[] = {"nuit_blanche", "Tofu42", "mamie_pixel", "le_rat_noir", "zef", "ombrelle", "Bouc3mie", "kiwi.exe", "lanterne", "MrsOwl"}; const uint32_t THEIRS[] = {0x7fd4ff, 0xffb05c, 0xff8fc0, 0x9be07a, 0xd0a8ff, 0xffe27a, 0xff8a70, 0x8affd8, 0xc8d0ff, 0xf0c8a0};
const V4 WHITE{.96f, .97f, 1, 1}, SOFT{.74f, .78f, .88f, 1}, RED{.90f, .12f, .20f, 1};
V4 tint(uint32_t c, float a = 1) { return {(c >> 16 & 255) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f, a}; }
int letters(const std::string& s) { int n = 0; for (char c : s) n += (c & 0xC0) != 0x80; return n; }
float takes(const std::string& s) { return TALK_BASE + TALK_LETTER * letters(s); }
}  // namespace

void tells(const char* what, ...) { if (onAir) return; va_list v; va_start(v, what); vprintf(what, v); va_end(v); }
float Director::relayRandom() { relay.seed = relay.seed * 1664525u + 1013904223u; return (relay.seed >> 8) / 16777216.f; }

// ---------------------------------------------------------------- to the glass, and away
void Director::startRelay() { if (relay.on) return; relay.on = true; relay.lit = false; relay.since = now; relay.t = 0; barsTo = 0; barkT = thinkT = hintT = 0; synthSfx(SFX_CLICK, .5f); enterWait(W_TELLY); }
void Director::leaveRelay(bool back) {
    relay.on = false; synthTelly(TELLY_OFF); if (relay.lit) { synthMusic(TUNE_NONE); synthHush(); gfxDropSheets(); gfxClearSnow(); if (back) for (int s : relay.kept) gfxNeedSheet(s, SHEETS[s].name); if (relay.air) { relay.air->journal.clear(); relay.air->earned.clear(); } } relay.lit = false;
    cab.left = ruleWho; if (back) synthSfx(SFX_CLICK, .4f, 0, .8f); else relay.k = 0; if (waitFor == W_TELLY) waitFor = W_NONE; if (bot) tells("GAME watched place=%s telly: %d tries, %.0f s\n", place.c_str(), relay.tries - TRIES, relay.t); }

void Director::relayBegins() {   // one has come near: what he does goes on, and the sheets of the shop make room for those of his game
    relay.kept = gfxSheets(); gfxDropSheets(); gfxClearSnow(); relay.lit = true; relay.warm = 0; relay.snow = 1; relay.count.resize(cmds.size(), 0); relay.saying = relay.remark = -1; relay.aside.clear(); relay.saidAt = relay.askAt = now - 2; relay.picture = std::make_shared<Frame>();
    if (!relay.air) { relay.tries = TRIES; relay.seed = 11 + (uint32_t)(now * 60); relay.air = std::make_shared<Director>(); Director& A = *relay.air; A.cmds = cmds; A.storyEnd = storyEnd; A.lateSays = lateSays; A.handMesh = handMesh; A.gearMesh = gearMesh; A.demo = demo; A.bot = true; A.device = D_XBOX; A.vars["giveup"] = 1; }
    synthTelly(TELLY_BOX); onAir = true; relayDuel(); onAir = false; synthTelly(TELLY_ROOM); }

// ---------------------------------------------------------------- his game
void Director::relayTry() {   // from the beginning, with something else
    if (bot) tells("RELAY try %d over at %s, %.0f s\n", relay.tries, DUELS[relay.duel].boss, now - relay.since);
    relay.tries++; relay.plan = (relay.plan + 1) % (int)(sizeof PLANS / sizeof *PLANS); relay.duel = (relay.duel + 1) % (int)(sizeof DUELS / sizeof *DUELS); relay.phase = A_TITLE; relay.since = now; relayEvent("again", true); relayChats("again", 2); }
void Director::relayRoad() { Director& A = *relay.air; A.vars.clear(); A.vars["giveup"] = 1; A.startChapter(0); relay.phase = A_ROAD; relay.since = now; relayEvent("road", true); }
void Director::relayDuel() {
    Director& A = *relay.air; const Duel& D = DUELS[relay.duel]; const Plan& P = PLANS[relay.plan]; A.vars.clear(); A.vars["giveup"] = 1; A.vars["gifts"] = 1 << P.a | 1 << P.b; A.masher = P.style == HITS; A.slowBot = P.style == WAITS; A.hastyBot = P.style == HASTY; A.luck = relay.tries;
    Bookmark m; m.op = "fight"; m.chapter = D.chapter; for (size_t i = A.chapterAt(D.chapter) + 1, seen = 0; i < A.storyEnd && A.cmds[i].op != "chapter"; i++) { seen |= A.cmds[i].op == "boss" && A.cmds[i].a[0] == D.boss; if (seen && A.cmds[i].op == "fight") { m.pc = i; break; } }
    A.unlocked = std::max(A.unlocked, D.chapter); A.mark = m; A.goOn(); A.deathsHere = 99;   /* it is his last chance */ if (D.starts) for (Enemy& e : A.w.e) if (e.on && e.kind == D.kind) e.hp = std::min<int16_t>(e.hp, (int16_t)D.starts);
    relay.phase = A_DUEL; relay.since = now; relay.hp = A.w.p.hp; relay.foe = 0; relay.hurts = 0; relay.cast = relay.iced = relay.low = false; relayEvent(D.boss, true); relayChats(D.boss, 1); }

void Director::relayWatches() {   // what has just happened to him
    Director& A = *relay.air; const Duel& D = DUELS[relay.duel]; int foe = 0; for (Enemy& e : A.w.e) if (e.on && !e.friendly() && !e.lie && (e.kind == D.kind || e.kind == K_HELPER)) foe += e.hp; A.w.least = relay.phase == A_DUEL ? FLOOR : 0; if (relay.phase == A_DUEL) A.w.mercy = 0;
    if (relay.phase == A_DUEL && A.mode == M_PLAY && A.waitFor == W_FIGHT) {
        const float t = (float)(now - relay.since); if (A.show.on || relay.cast) relay.hurts = 0; if (D.kind == K_DESIRIS && t < DUEL_T * .5f && A.w.p.hp < 2 && A.w.p.hp > 0 && !relay.cast && relay.hurts < 3) A.w.p.hp = 2;      // her snowflake must be seen first
        if (t > DUEL_T && !A.show.on) { A.w.p.hp = std::min<int16_t>(A.w.p.hp, 1); A.masher = true; }
        if (A.w.p.hp < relay.hp && A.w.p.hp > 0) { relayEvent("hurt"); if (relayRandom() < .5f) relayChats("hurt"); if (A.w.p.hp == 1 && !relay.low) { relay.low = true; relayEvent("low", true); } } else if (foe < relay.foe && relay.foe) relayEvent(D.kind == K_DESIRIS ? "hitsher" : "hits");
        const bool iced = A.w.p.st == P_ICE; if (iced && !relay.iced) { relayEvent("iced", true); relayChats("iced"); } relay.iced = iced; }
    if (A.show.on && !relay.cast) { relay.cast = true; relayEvent(D.kind == K_DESIRIS ? "herart" : "art", true); relayChats("art"); } else if (!A.show.on && relay.cast) { relay.cast = false; if (D.kind == K_DESIRIS) relayEvent("afterher", true); }
    relay.hp = A.w.p.hp; relay.foe = foe; }

// Who feels what about it. They look at the same picture, and do not see the same thing.
void Director::relayEvent(const char* what, bool surely) {
    struct Feels { const char *what, *me, *her, *him; float secs; }; static const Feels F[] = {
        {"desiris", "surprised", "surprised", "calm", 2.6f}, {"hiri", "doubt", "calm", "worried", 3}, {"mochi", "surprised", "calm", "smile", 3}, {"captain", "determined", "calm", "worried", 3}, {"bear", "sad", "calm", "worried", 3}, {"spirolo", "worried", "calm", "surprised", 3}, {"road", "sad", "tired", "calm", 4},
        {"hurt", "worried", "tired", "surprised", 1.9f}, {"hits", "smile", "calm", "smile", 1.3f}, {"hitsher", "smile", "cold", "smile", 1.5f}, {"low", "worried", "calm", "worried", 3}, {"iced", "surprised", "smile", "surprised", 3}, {"art", "surprised", "surprised", "worried", 4}, {"herart", "worried", "smile", "surprised", 8}, {"afterher", "doubt", "shy", "worried", 3},
        {"over", "sad", "tired", "sad", 5}, {"overher", "sad", "smile", "sad", 6}, {"again", "doubt", "tired", "calm", 4}, {"away", "calm", "calm", "calm", 9} };
    for (const Feels& q : F) if (!strcmp(q.what, what)) { const bool herself = !strcmp(what, "hurt") && DUELS[relay.duel].kind == K_DESIRIS; wears(relay.me, q.me, q.secs); wears(relay.her, herself ? "smile" : q.her, q.secs); wears(relay.him, q.him, q.secs); } relaySays(what, surely); }
void Director::wears(GlassFace& g, const std::string& e, float secs) { if (now < g.until && secs < 2) return; g.want = e; g.until = now + secs; }

// He talks to those who watch; they talk to each other. The ones never wait for the other.
void Director::relaySays(const char* what, bool surely) {
    if (now > relay.remarkEnd && now - relay.saidAt > (surely ? 1.2f : REMARK_GAP)) { int best = -1, n = 0; for (size_t i = storyEnd; i < cmds.size(); i++) if (cmds[i].op == "remark" && cmds[i].a[0] == what) { const int c = relay.count[i]; if (best < 0 || c < relay.count[best]) best = (int)i, n = 1; else if (c == relay.count[best] && relayRandom() < 1.f / ++n) best = (int)i; }
        if (best >= 0 && (relay.count[best] < 1 || relayRandom() < .5f)) { relay.count[best]++; relay.remark = best; const std::string s = tr(cmds[best].en, cmds[best].fr); relay.remarkEnd = now + takes(s); relay.saidAt = relay.remarkEnd; if (!cmds[best].face.empty()) { relay.him.want = cmds[best].face; relay.him.until = relay.remarkEnd; } synthTelly(TELLY_BOX); Cmd c = cmds[best]; c.a[0] = "streams"; voice(c); synthTelly(TELLY_ROOM); } }
    if (relay.saying >= 0 || !relay.aside.empty() || now - relay.askAt < (surely ? 1.5f : ASIDE_GAP)) return; std::string is; for (size_t i = storyEnd; i < cmds.size(); i++) { const Cmd& c = cmds[i]; if (c.op != "asideme" && c.op != "asideher") { if (!is.empty()) break; continue; } if (is.empty()) { if (relay.count[i]) continue; const std::string n = c.a[0].substr(0, c.a[0].find('.')); if (n != what) continue; is = c.a[0]; } if (c.a[0] != is) break; relay.aside.push_back((int)i); relay.count[i] = 1; } }      // "over.2": the second thing that is said about it
void Director::relayChats(const char* what, int n) { std::vector<int> all; for (size_t i = storyEnd; i < cmds.size(); i++) if (cmds[i].op == "chatter" && cmds[i].a[0] == what) all.push_back((int)i); if (all.empty()) return; int least = 99; for (int i : all) least = std::min(least, relay.count[i]); all.erase(std::remove_if(all.begin(), all.end(), [&](int i) { return relay.count[i] > least; }), all.end());
    while (n-- > 0 && !all.empty()) { const size_t k = (size_t)(relayRandom() * all.size()) % all.size(); relay.count[all[k]]++; relay.chat.push_back({(int)(relayRandom() * 10) % 10, all[k], now + .5 * n + .3 * relayRandom()}); all.erase(all.begin() + (long)k); } while (relay.chat.size() > 24) relay.chat.erase(relay.chat.begin()); }

// True as long as she looks at it: nothing else listens to the keys.
bool Director::relayTick(Keys& k) {
    if (!relay.on) { relay.k = std::max(0.f, relay.k - SHUTS * STEP); return false; } relay.k = std::min(1.f, relay.k + OPENS * STEP); if (relay.k < 1) return true; if (!relay.lit) relayBegins(); relay.t += STEP;
    relay.warm = std::min(1.f, relay.warm + STEP / WARMS); relay.snow = std::max(0.f, relay.snow - STEP * 1.3f); const bool film = var("watch") > 0;   // (`watch`: a hook for the films and the tests, in seconds)
    if (relay.t > GUARD && (k.ok || k.in.strike || k.in.dash || k.in.bomb || (bot && relay.t > (film ? var("watch") : BOT_WATCHES)))) { leaveRelay(); return true; }
    Director& A = *relay.air; A.french = french; const float t = (float)(now - relay.since); synthTelly(TELLY_BOX); onAir = true;
    if (relay.phase != A_AWAY) A.tick(Keys()); else synthMood(0, 0); onAir = false; synthTelly(TELLY_ROOM); relayWatches();
    static int was = -1; if (A.mode != was) { if (A.mode == M_DYING) relayEvent("dies"); if (A.mode == M_OVER) { relayEvent(DUELS[relay.duel].kind == K_DESIRIS ? "overher" : "over", true); relayChats("over", 3); } if (A.mode == M_TITLE && was == M_OVER) relayTry(); was = A.mode; }
    if (relay.phase == A_DUEL && t > 1 && A.mode == M_PLAY && A.waitFor != W_FIGHT && !A.show.on) { if (bot) tells("RELAY he got past %s\n", DUELS[relay.duel].boss); synthTelly(TELLY_BOX); onAir = true; A.title(); onAir = false; synthTelly(TELLY_ROOM); relayTry(); }      // it must not happen: he would end up in the White City
    synthTelly(TELLY_BOX); onAir = true; if (relay.phase == A_TITLE && now - relay.since > TITLE_T) relayRoad(); else if (relay.phase == A_ROAD && (t > ROAD_T || A.mode != M_PLAY)) { relay.phase = A_AWAY; relay.since = now; synthMusic(TUNE_NONE); onAir = false; synthTelly(TELLY_ROOM); relayEvent("away", true); relayChats("away", 2); } else if (relay.phase == A_AWAY && t > AWAY_T) { relay.snow = .55f; relayDuel(); } onAir = false; synthTelly(TELLY_ROOM);
    if (now > relay.remarkEnd) relay.remark = -1; if (now - relay.saidAt > IDLE && now - relay.askAt > IDLE) relayEvent("idle");
    if (relay.saying >= 0 && now > relay.sayingEnd) { relay.saying = -1; relay.askAt = now; }
    if (relay.saying < 0 && !relay.aside.empty() && now - relay.askAt > .25) { relay.saying = relay.aside[0]; relay.aside.erase(relay.aside.begin()); const Cmd& c = cmds[relay.saying]; const float secs = takes(tr(c.en, c.fr)); relay.sayingEnd = now + secs; const bool mine = c.op == "asideme"; for (int q = 0; q < 2; q++) { const std::string& e = q ? c.react : c.face; if (!e.empty()) { GlassFace& g = mine == !q ? relay.me : relay.her; g.want = e; g.until = now + secs + .6; } } }
    if (now > relay.chatAt) { relay.chatAt = now + CHAT_LEAST + (CHAT_MOST - CHAT_LEAST) * relayRandom(); relayChats(relay.phase == A_AWAY ? "away" : "any"); }
    // when nothing happens: each has her own way of waiting
    const int beat = (int)(now / 3.1); static const char* const ME[] = {"calm", "determined", "calm", "doubt", "worried", "calm"}; static const char* const HER[] = {"calm", "tired", "calm", "calm", "cold", "tired", "smile"}; static const char* const HERS[] = {"calm", "smile", "cold", "calm", "smile"}; if (now > relay.me.until) relay.me.want = ME[beat % 6]; if (now > relay.her.until) relay.her.want = relay.phase == A_DUEL && DUELS[relay.duel].kind == K_DESIRIS ? HERS[beat % 5] : HER[beat % 7]; if (now > relay.him.until) relay.him.want = "calm";
    return true; }

// ---------------------------------------------------------------- what is seen
bool Director::faceUp(Portrait& P, GlassFace& g, const char* name, bool talks, bool heard) {
    int id = -1; for (int i = 0; i < FACE_COUNT; i++) if (!strcmp(FACES[i].name, name)) id = i; if (id < 0) return false; const FaceDef& F = FACES[id]; int x = 0; for (int i = 0; i < F.n; i++) if (g.want == F.expr[i]) x = i; float open = 0, wide = 0; if (heard) heard = mouthNow(open, wide);
    const int cell = x * 3 + (std::fmod(now + id * .7, 3.9) < .13 ? 2 : talks && !heard && std::fmod(now, .23) < .13 ? 1 : 0); if (cell != g.cell) { g.was = g.cell; g.cell = cell; g.at = now; } auto at = [&](int n, float* o) { o[0] = (float)(FACE_W + (n % F.cols) * (FACE_PW + 2) + 1); o[1] = (float)((n / F.cols) * (FACE_PH + 2) + 1); };
    P.sheet = gfxFace(name); P.map = gfxFace((std::string(name) + "_h").c_str()); P.back = -1; P.w = (float)F.w; P.h = (float)F.h; P.motes = 0; P.kind = 0; P.glow = 0; at(g.cell, P.now); at(g.was, P.was); P.mix = clamp((float)(now - g.at) / (g.cell / 3 != g.was / 3 ? .24f : .06f), 0, 1); P.patch[0] = FACE_PX; P.patch[1] = (float)F.py; P.patch[2] = FACE_PW; P.patch[3] = FACE_PH; P.medal = F.py + FACE_MEDAL; P.face = F.py + FACE_MIDDLE; P.sewn = 1; P.phase = id * 7.3f; P.wind = .35f; P.breath = .9f; P.talk = talks ? 1.f : 0.f;
    if (heard) { const Lips& L = LIPS[id][x]; at(x * 3 + 1, P.jaw); P.open = L.w ? open : 0; P.wide = wide; P.lips[0] = L.x; P.lips[1] = L.y + LIP_LINE * L.h; P.lips[2] = L.w; P.lips[3] = (1 - LIP_LINE) * L.h; } return P.sheet >= 0; }

void Director::relayStream(Frame& f) {   // over his game: himself, what he has on him, and those who write
    auto rect = [&](float x, float y, float w1, float h, V4 c, float kind = 1, float par = 0) { f.ui.push_back({x, y, w1, h, 0, 0, 1, 1, c, kind, par}); }; const Plan& P = PLANS[relay.plan];
    if (relay.phase == A_AWAY) { rect(0, 0, 1280, 720, {.020f, .022f, .034f, 1}); text(f, 0, 46, 640, 372, tr("BACK IN A MINUTE", "JE REVIENS TOUT DE SUITE"), WHITE, 1); for (int i = 0; i < 3; i++) rect(616 + i * 20.f, 404, 9, 9, {.60f, .52f, .86f, std::fmod(now * 1.4 - i * .33 + 9, 1.0) < .5 ? 1.f : .25f}, 2); }
    // his room
    const float X = 22, Y = 20, W1 = 250, H1 = 188; rect(X - 3, Y - 3, W1 + 6, H1 + 6, {.50f, .38f, .78f, 1}); rect(X, Y, W1, H1, {.050f, .045f, .085f, 1}); rect(X, Y, W1, 70, {.36f, .10f, .42f, .55f}, 5); rect(X, Y + H1, W1, -90, {.05f, .26f, .34f, .65f}, 5); rect(X + 8, Y + 52, 74, 4, {.16f, .13f, .20f, 1}); for (int i = 0; i < 7; i++) rect(X + 11 + i * 9.6f, Y + 52 - 20 - (i * 7 % 5) * 2.f, 7.4f, 20 + (i * 7 % 5) * 2.f, tint(THEIRS[i], .42f)); rect(X + W1 - 58, Y + 20, 40, 54, {.13f, .12f, .20f, 1}); rect(X + W1 - 54, Y + 24, 32, 46, {.42f, .30f, .20f, .55f});
    if (relay.phase != A_AWAY) { Portrait p; const bool talks = relay.remark >= 0; p.scale = .268f; p.x = X + W1 * .5f - 600 * p.scale * .5f + 2 * std::sin((float)now * .9f); p.y = Y + H1 - 672 * p.scale + 1.5f * std::sin((float)now * 1.7f) + (relay.him.want == "surprised" ? -3 : 0); p.lit = .92f; p.key = {.94f, .96f, 1.12f}; if (faceUp(p, relay.him, "streams", talks && now < relay.remarkEnd - TALK_BASE * .6f, talks)) { rect(0, 0, 0, 0, {0, 0, 0, 0}, 7, (float)f.portraits.size()); f.portraits.push_back(p); } }
    else { rect(X + 92, Y + 62, 70, 128, {.10f, .09f, .15f, 1}); rect(X + 98, Y + 68, 58, 90, {.16f, .14f, .23f, 1}); }      // his chair
    rect(X, Y + H1 - 26, W1, 26, {0, 0, 0, .62f}); text(f, 0, 17, X + 9, Y + H1 - 7, "KOUGLOF", WHITE); { const std::string s = tr("TRY ", "ESSAI ") + std::to_string(relay.tries); text(f, 0, 17, X + W1 - 9, Y + H1 - 7, s, {1, .80f, .36f, 1}, 2); }
    rect(X + 8, Y + 8, 74, 22, RED, 6); text(f, 0, 15, X + 45, Y + 24, tr("LIVE", "DIRECT"), WHITE, 1);
    rect(X, Y + H1 + 6, W1, 68, {.02f, .02f, .04f, .66f}); text(f, 0, 15, X + 9, Y + H1 + 25, tr("Plan: ", "Plan : ") + tr(P.en, P.fr), WHITE); text(f, 0, 14, X + 9, Y + H1 + 46, giftName(P.a), {1, .80f, .36f, 1}); text(f, 0, 14, X + 9, Y + H1 + 65, giftName(P.b), {1, .80f, .36f, 1});
    if (relay.remark >= 0) { const Cmd& c = cmds[relay.remark]; const std::vector<std::string> L = wrap(0, 22, tr(c.en, c.fr), 330); float wd = 0; for (const std::string& s : L) wd = std::max(wd, text(f, 0, 22, 0, 0, s, {0, 0, 0, 0})); const float h = 18 + 27.f * L.size(); const float by = Y + H1 + 90; rect(X, by, wd + 26, h, {.95f, .96f, 1, .94f}, 6); rect(X + 40, by - 8, 16, 16, {.95f, .96f, 1, .94f}, 4); for (size_t i = 0; i < L.size(); i++) { const size_t n = f.ui.size(); text(f, 0, 22, X + 13, by + 26 + 27.f * i, L[i], {.06f, .06f, .12f, 1}); for (size_t q = n; q + 1 < f.ui.size(); q += 2) f.ui[q].col.w = 0; } }      // dark on white: no shadow
    // those who write
    std::vector<const Relay::Line*> on; for (const Relay::Line& l : relay.chat) if (l.at <= now) on.push_back(&l); float y = 300; for (size_t i = on.size(), n = 0; i-- > 0 && n < (size_t)CHAT_LINES; n++) { const Relay::Line& l = *on[i]; const std::string who = std::string(THEY[l.who]) + "  "; const std::vector<std::string> L = wrap(0, 16, tr(cmds[l.cmd].en, cmds[l.cmd].fr), 236); y -= 21.f * L.size() + 24; if (y < 14) break; const float a = std::min(1.f, (float)(now - l.at) * 6); rect(1006, y, 256, 21.f * L.size() + 22, {.02f, .02f, .05f, .50f * a}); text(f, 0, 14, 1015, y + 17, who, tint(THEIRS[l.who], a)); for (size_t q = 0; q < L.size(); q++) text(f, 0, 16, 1015, y + 36 + 21.f * q, L[q], {WHITE.x, WHITE.y, WHITE.z, a}); } }

void Director::relayFrame(Frame& f) {
    Director& A = *relay.air; Frame& in = *relay.picture; in = Frame(); in.time = (float)now; if (relay.phase == A_AWAY) { in.eye = {0, 2, 6}; in.at = {0, 1, 0}; in.post.fade = {0, 0, 0, 1}; } else { onAir = true; A.compose(in, 1280, 720); onAir = false; } relayStream(in);
    f = Frame(); f.time = (float)now; f.tube.picture = &in; f.tube.warm = relay.warm; f.tube.snow = relay.snow * relay.snow; f.tube.glass = clamp(relay.t * .8f - .5f, 0, 1);
    // the two of them in the glass, as in a mirror: she stands, the other one sits beside her
    const bool mine = relay.saying >= 0 && cmds[relay.saying].op == "asideme", hers = relay.saying >= 0 && !mine, speaks = now < relay.sayingEnd - TALK_BASE * .6f; Portrait p[2]; const char* her = var("sees") ? "wheelg" : "wheel"; const bool alone = relay.phase == A_AWAY || A.mode == M_OVER, art = relay.cast && DUELS[relay.duel].kind == K_DESIRIS && A.show.on;
    const V3 to[2] = {alone ? V3{440, 395, .66f} : V3{262, 452, .50f}, alone ? V3{838, 428, .66f} : art ? HER_PAGE : V3{1006, 474, .50f}};   // where their eyes are, and how large: aside while he plays, together when there is nothing else to see; and when the witch casts, Deborah's face comes to lie on her own
    for (int q = 0; q < 2; q++) { V3& s = relay.stand[q]; if (s.z <= 0) s = to[q]; s = s + (to[q] - s) * STAND_EASE; Portrait& P = p[q]; P.scale = s.z; P.x = s.x - EYES_X * s.z + 3 * std::sin((float)now * (q ? .37f : .43f) + 2 * q); P.y = s.y - EYES_Y * s.z + 1.5f * std::sin((float)now * .61f + q); P.lit = (q ? hers : mine) ? 1.f : .86f; P.key = {.90f, .97f, 1.08f}; } Portrait &a = p[0], &b = p[1]; relay.dim += ((alone ? GLASS_DARK : art ? GLASS_ART : GLASS_PLAY) - relay.dim) * STAND_EASE; f.tube.glass *= relay.dim;
    if (faceUp(a, relay.me, "gown", mine && speaks, false)) f.tube.faces.push_back(a); if (faceUp(b, relay.her, her, hers && speaks, false)) f.tube.faces.push_back(b);
    if (paused) { ui(f); return; }
    if (relay.saying >= 0) { const Cmd& c = cmds[relay.saying]; const float u = clamp((float)(relay.sayingEnd - now) * 4, 0, 1); text(f, 0, 16, mine ? SAID_L : SAID_R, 664, mine ? (var("has_id_a") ? "Clarisse" : "Clare") : (var("has_id_b") ? "Deborah" : "Desiris"), {.80f, .82f, .84f, .85f * u}, 1); text(f, 0, 28, mine ? SAID_L : SAID_R, 696, tr(c.en, c.fr), {1, 1, 1, u}, 1); }
    else { const float u = .62f * clamp(relay.t - 1, 0, 1) * clamp(8 - relay.t, 0, 1); text(f, 0, 17, 640, 694, tr("{strike}: step back", "{strike} : s'éloigner"), {1, 1, 1, u}, 1); } }
}  // namespace sol
