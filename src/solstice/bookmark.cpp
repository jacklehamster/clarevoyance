// bookmark.cpp — where she was. Whoever leaves in the middle of a chapter (ESC, a closed window, a new version of the
// game) goes on from there: the last landmark of the story (a set, a place, a walk, a fight), and in a walk the very spot.
// Landmarks are counted from the start of their chapter ("the second explore of chapter 8"), so that lines added to the
// story since then change nothing. To come back, the scene is set up again without anybody seeing it (`seek`).
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
#include "director.h"
#include "waits.h"
namespace sol {
using namespace st;
namespace {
const float NO_LINE = -1e8f, ROUND = 10;                            // an `explore` with no line to cross; positions are kept to the tenth
const double DARK = .8;                                             // seconds, from black to the picture
bool sits(const std::string& o) { return o == "explore" || o == "fight" || o == "slip" || o == "finale" || o == "ending"; }     // the story waits there
bool landmark(const std::string& o) { return o == "chapter" || o == "set" || o == "place" || sits(o); }
bool stays(const std::string& o) { return o == "flake" || o == "music" || o == "camera" || o == "sew"; }                                       // what a new set does not wipe
bool once(const std::string& o) {                                  // what was said, shown or counted once: not again
    static const char* const ONCE[] = {"line", "say", "think", "bark", "wait", "arcana", "flash", "shake", "thud", "sfx", "card", "page", "close", "din", "low", "let", "add", "take", "record", "collapse", "chase", "poppet", "fall", "fallblind", "catch", "stand", "struck", "throws", "credits", "lastflake", "creep", "knock", "rush", "thaw", "flush", "sickle", "salute", "rise", "theend", "thetitle", "takesbell", "finger", "catends"};
    for (const char* s : ONCE) if (o == s) return true; return false; }
}  // namespace

size_t Director::chapterAt(int n) const { for (size_t i = 0; i < storyEnd; i++) if (cmds[i].op == "chapter" && atoi(cmds[i].a[0].c_str()) == n) return i; return storyEnd; }
void Director::passes(size_t at) {   // the story is about to do this
    if (at >= storyEnd || inRule || stash.on) return; const std::string& o = cmds[at].op;
    if (landmark(o)) { mark = Bookmark(); mark.pc = at; mark.op = o; mark.chapter = o == "chapter" ? atoi(cmds[at].a[0].c_str()) : chapter; mark.north = north; const size_t from = chapterAt(mark.chapter); for (size_t i = from; i <= at; i++) mark.nth += cmds[i].op == o; if (bot && o != "chapter") printf("MARK %s|%s\n", bookmark().c_str(), memory().c_str()); }
    else if (!mark.done && sits(mark.op) && at > mark.pc) { mark.done = true; mark.placed = false; mark.at.clear(); mark.left.clear(); mark.north = north; if (bot) printf("MARK %s|%s\n", bookmark().c_str(), memory().c_str()); } }
void Director::stands() {   // while one walks about: exactly where
    if (waitFor != W_EXPLORE || inRule || travelT > 0 || w.p.st != P_FREE || w.p.stone || mark.op != "explore" || mark.done) return;
    mark.placed = true; mark.x = std::round(w.p.x * ROUND) / ROUND; mark.z = std::round(w.p.z * ROUND) / ROUND; mark.at = stash.on ? place : ""; mark.left = stash.on ? stash.left : ""; }
std::string Director::bookmark() const {
    if (mark.op.empty() || mark.op == "chapter") return ""; std::ostringstream s; s << mark.chapter << ' ' << mark.op << ' ' << mark.nth << ' ' << mark.done << ' ' << mark.north << ' ' << mark.placed << ' ' << mark.x << ' ' << mark.z; if (!mark.at.empty()) s << ' ' << mark.at << ' ' << mark.left; return s.str(); }
void Director::bookmark(const std::string& s) {
    mark = Bookmark(); Bookmark m; std::istringstream i(s); if (!(i >> m.chapter >> m.op >> m.nth >> m.done >> m.north >> m.placed >> m.x >> m.z)) return; i >> m.at >> m.left; if (!landmark(m.op) || m.op == "chapter") return;
    int n = 0; const size_t from = chapterAt(m.chapter); for (size_t k = from; k < storyEnd && (k == from || cmds[k].op != "chapter"); k++) if (cmds[k].op == m.op && ++n == m.nth) { m.pc = k; mark = m; return; } }   // the story has changed too much: nothing is kept

void Director::unsay() { advice = Advice(); hintT = 0; hintEn.clear(); hintFr.clear(); slipEn.clear(); slipFr.clear(); nextHints.clear(); for (int q = 0; q < 2; q++) { tagEn[q].clear(); tagFr[q].clear(); } }   // the advice of a moment that is over
// Everything that was set up before that moment, at once and in silence.
void Director::seek(size_t to) {
    size_t from = chapterAt(chapter); for (size_t i = from; i < to; i++) if (cmds[i].op == "set" || cmds[i].op == "place") from = i;
    for (pc = chapterAt(chapter); pc < to;) { const Cmd& c = cmds[pc++]; const bool early = pc - 1 < from; if (c.cond && c.cond != north) continue; if (!c.when.empty() && c.op != "gate" && c.op != "when" && !holds(c.when)) continue;
        if (early ? !stays(c.op) : once(c.op) || c.op == "chapter") continue;
        if (c.op == "fight") {   // it was won
            const int left = c.a.empty() ? 0 : atoi(c.a[0].c_str()); if (w.mercy) { w.truce = 1; for (Enemy& e : w.e) if (e.on && !e.friendly()) e.st = E_STUN, e.t = 0; } else for (Enemy& e : w.e) if (w.foes() > left && e.on && !e.friendly()) { e.st = E_DEAD; e.t = 0; if (e.kind < K_HIRI || e.kind == K_SCRAP || fiery(e.kind)) e.on = 0; }
            for (Haz& h : w.h) if (h.kind != H_HOLE) h.on = 0; bossEn.clear(); hpBarks.clear(); fallNow.clear(); fallNext.clear(); w.lies = 0; unsay(); continue; }
        if (c.op == "finale") { w.truce = 1; for (Enemy& e : w.e) if (e.on && !e.friendly()) e.st = E_STUN, e.t = 0; for (Haz& h : w.h) h.on = 0; unsay(); continue; }   // the bomb of the dream has gone off: he is on his knees
        if (c.op == "vigil") { if (var(c.a[1])) theyStay(); for (Enemy& e : w.e) if (!e.friendly()) e.on = 0; unsay(); continue; }
        exec(c);
        if (waitFor == W_WALK) { w.p.x = walkX; w.p.z = walkZ; } else if (waitFor == W_NEAR) { w.p.x = nearX; w.p.z = nearZ; } else if (waitFor == W_REACH) w.p.z = reachZ;
        else if (waitFor == W_EXPLORE) { if (reachZ > NO_LINE) w.p.z = reachZ; else if (exitAt.y > 0) { w.p.x = exitAt.x; w.p.z = exitAt.z; } exitAt = {}; stayFor.clear(); gates.clear(); rules.clear(); unsay(); } else if (waitFor == W_SLIP) unsay();
        waitFor = W_NONE; }
    pc = to; actors.erase(std::remove_if(actors.begin(), actors.end(), [](const Actor& a) { return a.alphaTo == 0; }), actors.end()); for (Actor& a : actors) { a.x = a.wasX = a.tx; a.z = a.wasZ = a.tz; a.alpha = a.alphaTo; if (a.clip == "run" || a.clip == "walk") a.clip = a.still; a.ice = a.iceTo; a.sink = a.sinkTo; if (a.tossed >= 0) { a.x = a.tx = a.tossX; a.z = a.tz = a.tossZ; a.lift = 0; a.tossed = -1; } }
    crown.t = 99;   // it has rolled already
    parts.clear(); chunks.clear(); bust[0].on = bust[1].on = false; sewn = sewTo; bars = barsTo; fade = {0, 0, 0, 1}; fadeSpeed = (float)(1 / DARK); camDist = camDistTo; camPitch = camPitchTo; camUp = camUpTo; }
bool Director::canGoOn() const {   // not if the chapter has only just begun: there is nothing to lose
    if (mark.op.empty() || mark.op == "chapter" || mark.chapter > unlocked) return false; for (size_t i = chapterAt(mark.chapter) + 1; i < mark.pc; i++) if (landmark(cmds[i].op)) return true; return mark.done || mark.placed; }
bool Director::poses() const { return mode == M_PLAY && !show.on && travelT <= 0 && fade.w < .05f && sewn > .9f && cardT < 0 && canGoOn(); }
void Director::goOn() {
    const Bookmark m = mark; synthDeaf(true); startChapter(m.chapter, false); north = m.north; seek(m.pc + m.done); run();
    if (m.done && mark.op == "chapter") mark = m;
    else if (waitFor == W_EXPLORE && m.placed) { if (!m.at.empty()) { travelTo = m.at; travel(); if (stash.on) stash.left = m.left; } if (m.at == (stash.on ? place : "")) { w.p.x = m.x; w.p.z = m.z; besideHer(); mark = m; } }
    camAt = camMode == 1 ? camFix : V3{w.p.x, 1, w.p.z}; lastStep = {w.p.x, 0, w.p.z}; synthDeaf(false); }
}  // namespace sol
