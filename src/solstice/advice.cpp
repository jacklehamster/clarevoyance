// advice.cpp — WHEN SOMEBODY IS TOLD WHAT TO DO (the user: "les hints texte, c'est gentil, mais en pleine action les gens n'ont pas le temps de lire. Peut-être si ça vient après une défaite, pause le jeu un peu").
// In a fight nothing is written: whoever dodges does not read. After a defeat, once time has gone back, THE WORLD WAITS for a few seconds and one thing is told, large; any key of the fight goes on at once.
// Each thing is told once in a fight, and what belongs to the end of it (hinthp) only to whoever fell there. When all has been said, nothing stops her any more.
// The first lessons, those that name the keys (chapters up to LESSONS), are still written small beside her lives while she plays, and told as well after a defeat. On the road, only the first defeat stops the world.
// It is all written in story.txt as before: hint, hint2, hintslip, hinthp.
#include "director.h"
#include "waits.h"
#include "../stage/synth.h"
#include <algorithm>
using namespace st;
namespace sol {
const float TELL_LEAST = .7f, TELL_BASE = 2.2f, TELL_LETTER = .055f, TELL_BOT = .1f, TELL_IN = .22f;      // seconds: no key goes on before that (she may still be hammering); how long it stays, and for each letter; it comes in
const float TELL_PX = 31, TELL_ROW = 40, TELL_W = 980, TELL_Y = 560, TELL_HIS = 470, TELL_HIS_W = 740;                                       // points: under the two who fight, over her lives
const V4 TELL_INK{.93f, .90f, .82f, 1}, TELL_SOFT{.62f, .70f, .86f, 1}, TELL_NIGHT{.008f, .014f, .045f, .80f};

bool Director::wordless() const { return waitFor == W_FIGHT && (chapter > LESSONS || !bossEn.empty()); }

bool Director::ours() const {   // was the hint on the screen written for what begins here? On the road: only if it is about a danger. In a fight: only if nothing else has begun since (a fight that starts while she walks still has the last direction there)
    if (hintPc < 0 || hintEn.empty()) return false; const bool risk = cmds[hintPc].op == "hintrisk"; bool walked = false; static const char* const BEGINS[] = {"explore", "place", "reach", "near", "fight", "chase", "when", "end", "set"};
    for (size_t i = hintPc + 1; i + 1 < pc; i++) for (const char* s : BEGINS) walked |= cmds[i].op == s; const std::string& now = cmds[pc ? pc - 1 : 0].op; return now == "fight" || now == "slip" || now == "finale" ? !walked : risk || chapter <= LESSONS; }

void Director::relearn() {
    if (deathsHere % 2 == 1 && catSays()) return;      // he has been looking on (catsees.cpp); the usual advice comes at the next defeat
    std::vector<std::pair<std::string, std::string>> all; if (hintOurs && !saveHint[0].empty()) all.push_back({saveHint[0], saveHint[1]}); all.insert(all.end(), saveNext.begin(), saveNext.end());
    advice.en.clear(); const int late = advice.late; advice.late = -1; const bool road = waitFor == W_EXPLORE || waitFor == W_REACH || waitFor == W_NEAR;
    if (late >= 0 && std::find(advice.toldLate.begin(), advice.toldLate.end(), late) == advice.toldLate.end()) { advice.toldLate.push_back(late); advice.en = cmds[late].en; advice.fr = cmds[late].fr; }
    else if (advice.told < (int)all.size() && !(road && deathsHere > 1)) { advice.en = all[advice.told].first; advice.fr = all[advice.told].second; advice.told++; }
    if (!wordless()) { if (!advice.en.empty()) { hintEn = advice.en; hintFr = advice.fr; } else { hintEn = saveHint[0]; hintFr = saveHint[1]; } hintT = 11; nextHints.clear(); }      // a lesson, or the road: it stays beside her lives as well
    if (advice.en.empty()) return; advice.on = true; advice.cat = false; advice.t = 0; advice.left = TELL_BASE + TELL_LETTER * tr(advice.en, advice.fr).size(); if (bot) tells("ADVICE ch=%d defeat %d: %s\n", chapter, deathsHere, advice.en.c_str()); }

bool Director::adviceTick(Keys& k) {   // true: the world waits
    if (!advice.on) return false; if (mode != M_PLAY) { advice.on = false; return false; } if (advice.t == 0) synthSfx(SFX_UI, .8f, 0, .8f); advice.t += 1.f / HZ; advice.left -= 1.f / HZ;
    const bool go = k.ok || k.in.strike || k.in.dash || k.in.bomb; if (advice.left > 0 && !(go && advice.t > TELL_LEAST) && !(bot && !stillBot && advice.t > TELL_BOT)) return true;
    advice.on = false; synthSfx(SFX_UI, .8f, 0, 1.2f); k.in = Input(); k.ok = false; return false; }

void Director::adviceUi(Frame& f) {
    if (!advice.on) return; const float a = std::min(1.f, advice.t / TELL_IN) * std::min(1.f, std::max(0.f, advice.left) / TELL_IN); const std::vector<std::string> L = wrap(1, TELL_PX, tr(advice.en, advice.fr), advice.cat ? TELL_HIS_W : TELL_W); const float h = L.size() * TELL_ROW + 52, y = TELL_Y - h * .5f; auto ink = [&](V4 c) { c.w *= a; return c; };
    f.ui.push_back(UiQuad{0, y, 1280, h, 0, 0, 1, 1, ink(TELL_NIGHT), 1, 0}); if (advice.cat) shoutUi(f); const float mid = advice.cat ? TELL_HIS : 640; for (size_t i = 0; i < L.size(); i++) text(f, 1, TELL_PX, mid, y + 40 + i * TELL_ROW, L[i], ink(TELL_INK), 1);
    if (advice.t > TELL_LEAST) text(f, 0, 17, mid, y + h - 12, tr("{strike}: go on", "{strike} : reprendre"), ink(TELL_SOFT), 1); }
}  // namespace sol
