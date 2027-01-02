// catsees.cpp — WHAT MOCHI NOTICES (the user: "pendant les boss fights, il peut aider avec un hint s'il remarque que t'arrives pas à toucher. Pas des hints évidents,
// genre il a trouvé, mais des choses qu'il remarque"; and "même dans les cutscenes, le chat est là"). Only for whoever has him at her side (`catgoes`, cat.cpp).
// In a duel he sits near the edge and looks on. He never says what to do: he says what he sees, and sometimes only looks at it (Hiri's two servants: he is a sorcerer).
//   catsees TEXT             before a duel, as many as one likes, in the order in which he will say them: after a defeat, or once in a fight, in a quiet moment, when nobody
//                            has touched the great one for PATIENCE seconds. The world waits meanwhile, as for any advice (advice.cpp); everything he noticed is said once
//   catchat TEXT             on the road: what he has to say about this place to whoever turns to him and presses {strike} (the user: "hors des combats, on peut toujours se
//                            tourner vers le chat et lui parler"). Each thing once, in turn; when he has said it all, he only answers as a cat does. In chapter 4 too, for everybody
#include <algorithm>
#include <cmath>
#include "director.h"
#include "face_index.h"
#include "sprite_index.h"
#include "waits.h"
#include "../stage/synth.h"
using namespace st;
namespace sol {
const float PATIENCE = 17, CAT_BASE = 2.4f, CAT_LETTER = .060f;                                  // seconds without a scratch on him; how long he speaks, and for each letter
const float SEAT_IN = .75f, SEAT_LANE = 5.2f, SEAT_FAR = 2.4f, HEARS = 1.75f, FACES_HIM = .80f; const int SEATS = 12;             // how far from the edge he sits; where there is no round edge; never nearer than that to those who fight

bool Director::catLooksOn() const { if (!var("catgoes") || w.cat.on || waitFor != W_FIGHT || bossEn.empty()) return false; for (const Actor& a : actors) if (a.name == "mochi") return catOwn; return false; }

void Director::catSits(Actor& c) {   // he has chosen his place as the duel began; he only leaves it when somebody comes too near
    V3 mid{0, 0, 0}; int n = 0; for (const Enemy& e : w.e) if (e.on && e.st != E_DEAD && !e.friendly() && !e.unseen()) { mid = mid + V3{e.x, 0, e.z}; n++; } mid = n ? mid * (1.f / n) : V3{w.p.x, 0, w.p.z};
    auto crowd = [&](float x, float z) { float d = std::hypot(w.p.x - x, w.p.z - z); for (const Enemy& e : w.e) if (e.on && e.st != E_DEAD) d = std::min(d, std::hypot(e.x - x, e.z - z)); return d; };
    if (!notes.seated || crowd(c.tx, c.tz) < 1.1f) { float best = -1e9f; for (int k = 0; k < SEATS; k++) { const float a = k * 2 * PI / SEATS, R = w.b.round > 0 ? w.b.round - SEAT_IN : SEAT_LANE; const V3 o = w.b.round > 0 ? V3{0, 0, 0} : V3{(mid.x + w.p.x) * .5f, 0, (mid.z + w.p.z) * .5f}; const float x = o.x + std::sin(a) * R, z = o.z + std::cos(a) * R;
            if (w.b.round <= 0 && w.b.nl && laneDist(w.b.lanes, w.b.nl, x, z) > -.3f) continue; bool shut = false; for (int i = 0; i < w.b.n; i++) shut |= std::hypot(w.b.solids[i].x - x, w.b.solids[i].z - z) < w.b.solids[i].r + .3f; if (shut) continue;
            const float side = x * std::cos(camYaw) - z * std::sin(camYaw), deep = x * std::sin(camYaw) + z * std::cos(camYaw), cam = (o.x * std::sin(camYaw) + o.z * std::cos(camYaw)), q = std::min(crowd(x, z), SEAT_FAR * 2) + .35f * std::fabs(side - (o.x * std::cos(camYaw) - o.z * std::sin(camYaw))) - .5f * std::max(0.f, deep - cam);      // to one side, rather behind them than before them
            if (q > best) { best = q; c.tx = x; c.tz = z; c.speed = 5.6f; notes.seated = true; } } }
    V3 at = mid; for (const Enemy& e : w.e) if (e.on && e.unseen() && e.st != E_DEAD) { at = {e.x, 0, e.z}; if (e.st == E_WIND) break; }      // nobody else sees them: he only follows them with his eyes
    if (std::hypot(c.tx - c.x, c.tz - c.z) < .1f) c.yaw += std::remainder(std::atan2(at.x - c.x, at.z - c.z) - c.yaw, 2 * PI) * .09f; }

bool Director::catSays() { if (!catLooksOn() || notes.told >= (int)notes.lines.size()) return false; catSpeaks(notes.lines[(size_t)notes.told++], .4f); return true; }

bool Director::catChat(const Keys& k) {      // true: he has answered
    if (!k.in.strike || waitFor != W_EXPLORE || inRule || w.foes() || w.cat.on || w.p.st != P_FREE || advice.on || listener() >= 0) return false; Actor* c = actor("mochi"); if (!c || c->alphaTo < .5f || !(catOwn || beside == "mochi")) return false;
    const float dx = c->x - w.p.x, dz = c->z - w.p.z, d = std::max(.01f, std::hypot(dx, dz)); if (d > HEARS || (w.p.dx * dx + w.p.dz * dz) / d < FACES_HIM || std::hypot(k.in.mx, k.in.mz) > .3f) return false;      // she has stopped, and looks at him
    c->yaw = std::atan2(-dx, -dz); if (chatted < (int)chats.size()) catSpeaks(chats[(size_t)chatted++], .2f); else { synthSfx(SFX_PURR, .5f, clamp(dx / 4, -1, 1)); burst({c->x, .7f, c->z}, 5, {.5f, 1.6f, 1.2f, 0}, .7f, 1, 1.4f); } return true; }

void Director::catSpeaks(int cmd, float from) {
    const Cmd& c = cmds[(size_t)cmd]; advice.en = c.en; advice.fr = c.fr; advice.on = advice.cat = true; advice.t = 0; advice.left = CAT_BASE + CAT_LETTER * tr(c.en, c.fr).size();
    yell = Bust(); for (int i = 0; i < FACE_COUNT; i++) if (std::string(FACES[i].name) == "cat") yell.id = i; if (yell.id >= 0) { yell.tex = gfxFace("cat"); yell.back = gfxFace("cat_b"); yell.map = gfxFace("cat_h"); } yellAt = now; synthSfx(SFX_BELL, .35f, from, 2.2f); if (bot) tells("CATSEES ch=%d: %s\n", chapter, c.en.c_str()); }

void Director::catNotices() {   // once a fight, in a quiet moment
    if (!catLooksOn() || show.on || w.grand || w.fellT || advice.on || w.p.st == P_DEAD) { return; } int hp = 0; for (const Enemy& e : w.e) if (e.on && !e.lie && !e.friendly()) hp += e.hp; if (hp != notes.hp) { notes.hp = hp; notes.idle = 0; return; }
    notes.idle += 1.f / HZ; if (notes.idle < PATIENCE || notes.spoke) return; for (const Haz& h : w.h) if (h.on && h.t > 0) return; for (const Shot& s : w.s) if (s.on) return; for (const Enemy& e : w.e) if (e.on && (e.st == E_WIND || e.st == E_STRIKE)) return; if (w.p.st != P_FREE) return;
    notes.spoke = catSays(); }
}  // namespace sol
