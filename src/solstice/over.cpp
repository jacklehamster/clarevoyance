// over.cpp — THE LAST CHANCE, and what happens to whoever dies there (both are the user's idea: "si vraiment on meurt là, faut faire une scène de game over, sinon le jeu va être interminable").
// Every defeat is a future that she refuses: time goes back to the beginning of the fight. But after lastAt() defeats against somebody great, it does not go back as far any more: he keeps his wounds, and she keeps a few of hers.
// If she falls there, time begins to go back, as each time before… and the thread breaks. This one happened. The cloth comes undone round her, and nobody is left in the picture.
// Never against the King: there, each defeat wakes more of his old guards instead (bones.cpp), and he starts with all his life each time.
#include "director.h"
#include "sprite_index.h"
#include "waits.h"
#include "../stage/synth.h"
#include <algorithm>
#include <cmath>
using namespace st;
namespace sol {
const int   LAST_AT = 4, LAST_LEAST = 2, LAST_LOST = 1;                    // defeats before the last chance; at least so many (it comes one defeat sooner after each game over); the lives that she does not get back
const float DT_OVER = 1.f / HZ;
const float LAST_BACK = .45f, LAST_READ = 1.3f, SNAP_T = .62f;             // how much of the past is given back then; how much longer the sentence stays; how long time goes back before the thread breaks
const float OVER_LINE = 1.9f, OVER_CALL = 3.9f, OVER_TITLE = 5.6f, OVER_ASKS = 6.6f, OVER_BOT = 7.4f;   // when each thing is written, in seconds
const float OVER_NEAR = 2.7f, OVER_FAR = 6.6f, OVER_EYE = .42f, OVER_HIGH = 1.5f, OVER_AIM = .85f, OVER_SLOW = 9, OVER_POOL = 1.9f;   // the camera begins beside her, near the ground, and draws back; the light that is left

bool Director::greatFight() const {   // somebody whose name is on the screen, and who is not the King
    if (waitFor != W_FIGHT || bossEn.empty()) return false; for (const Enemy& e : save.e) if (e.on && e.kind == K_KING) return false; return true; }
int  Director::lastAt() const { return std::max(LAST_LEAST, LAST_AT - overs); }
bool Director::lastChance() const { return deathsHere >= lastAt() && greatFight(); }
int  Director::livesLeft() const { return lastChance() ? std::max(1, baseHp() - LAST_LOST) : hpMax; }
float Director::dyingFor(float usual) const { return lastChance() && !overNow ? usual + LAST_READ : usual; }
float Director::goesBackTo() const { return lastChance() && !overNow ? past.size() * (1 - LAST_BACK) : 0; }

bool Director::snaps() {   // time was going back, as each time
    if (!overNow || modeT < SNAP_T) return false; mode = M_OVER; modeT = 0; overPick = 0; rewindK = 0; shake = .5f; fade = {1, 1, 1, .85f}; fadeTo = {0, 0, 0, 0}; fadeSpeed = 1.6f; synthSfx(SFX_TEAR, 1.2f, 0, .8f); synthSfx(SFX_SLAM, .8f, 0, .5f); synthMusic(TUNE_NONE); synthMood(0, 0); hintEn.clear(); hintFr.clear(); barkT = thinkT = 0; w.p.fell = 1; w.p.yaw = camYaw + 1.35f;   /* she lies across the picture */ note("over"); lateBegin();   /* after the White City it is not this picture that one sees, but late.cpp */ return true; }

void Director::overTick(const Keys& k) {
    const float asks = late.on ? lateAsks() : OVER_ASKS; if (late.on) lateTick(k); sewTo = 0; sewSpeed = .34f; const auto passed = [&](float t) { return !late.on && modeT >= t && modeT - DT_OVER < t; }; if (passed(1.0f) || passed(2.3f)) synthSfx(SFX_HEART, passed(1.0f) ? .8f : .45f); if (flake && passed(OVER_CALL)) synthSfx(SFX_ICE, .22f, .1f, 1.8f); if (passed(OVER_TITLE)) synthSfx(SFX_BELL, .5f, 0, .5f);
    if (modeT < asks) return; if (k.up || k.down || k.turnL || k.turnR) { overPick ^= 1; synthSfx(SFX_UI, 1, 0, overPick ? .8f : 1); }
    if (!k.ok && !(bot && modeT > asks + OVER_BOT - OVER_ASKS)) return; const bool there = late.on; lateEnd(); if ((overPick && !bot) || (bot && var("giveup"))) { synthSfx(SFX_UI); overNow = false; title(); return; } if (there) { synthSfx(SFX_PIP, 1.2f); fade = {1, 1, 1, 1}; fadeTo = {0, 0, 0, 0}; fadeSpeed = 1.2f; }   /* her heart: it goes again */
    // the same fight, from its beginning. Whoever has helped her goes on helping her; and the last chance comes one defeat sooner
    overs++; overNow = false; deathsHere = 0; for (int& h : wounds) h = 0; twinsLeft = 0; synthSfx(SFX_SEW, 1); synthSfx(SFX_BELL, .6f); restore(); relearn(); sewn = .1f; sewTo = 1; sewSpeed = .9f; synthMusic(tune); synthMood(1, 0); }

void Director::overLook(Frame& f) {   // she lies there, small, and the light goes away
    if (mode != M_OVER) return; const float k = smooth(clamp(modeT / OVER_SLOW, 0, 1)), d = OVER_NEAR + (OVER_FAR - OVER_NEAR) * k, h = OVER_EYE + (OVER_HIGH - OVER_EYE) * k, s = std::sin(f.camYaw), c = std::cos(f.camYaw), j = std::sin(f.time * 77) * shake * .05f;
    f.at = {w.p.x, .25f + OVER_AIM * k + j, w.p.z}; f.eye = {w.p.x + s * d, h, w.p.z + c * d}; f.post.focus = d; f.gauze = false; f.unpickZ = 1e6f; f.snowfall = std::max(f.snowfall, .6f); f.dread = std::max(f.dread, clamp(modeT * .5f, 0, 1)); f.pool = OVER_POOL + 3 * (1 - k); f.lit = 1 - k; f.aurora *= 1 - k; }

void Director::overAlone(Frame& f) {   // nobody else is in the picture
    if (mode != M_OVER) return; f.sprites.erase(std::remove_if(f.sprites.begin(), f.sprites.end(), [](const Sprite& s) { return s.sheet != SH_CLARE && s.sheet != SH_SHEATH && s.sheet != SH_BARE; }), f.sprites.end()); f.fx.clear(); f.lights.clear();
    const V3 at{w.p.x, 1.6f, w.p.z}; f.lights.push_back({at, V3{.55f, .66f, .95f} * (1 - .45f * clamp(modeT / OVER_SLOW, 0, 1)), 4.5f, 0, false});
    if (!flake) return; const float in = clamp(modeT / 1.2f, 0, 1), a = .7f + .3f * std::sin(f.time * 2.2f) * in, big = modeT > OVER_CALL && modeT < OVER_CALL + 1.6f ? 1.6f : 1; const V3 to{w.p.x + std::cos(f.camYaw) * .85f, .10f + 1.1f * (1 - smooth(in)), w.p.z - std::sin(f.camYaw) * .85f};   // her snowflake has fallen beside her, and it still shines
    const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}; for (int q = 0; q < 4; q++) { Fx e; const float an = q * 1.0472f, z = q == 3 ? .22f * big : .13f; e.c = to; e.kind = q == 3 ? FX_GLOW : FX_SHARD; if (q == 3) { e.u = right * z; e.v = V3{0, z, 0}; } else { e.u = (right * std::cos(an) + V3{0, std::sin(an), 0}) * z; e.v = (right * -std::sin(an) + V3{0, std::cos(an), 0}) * .018f; } e.col = V4{.55f, .85f, 1.5f, 0} * a; f.fx.push_back(e); }
    f.lights.push_back({to + V3{0, .25f, 0}, V3{.35f, .8f, 1.5f} * (.9f * a * big), 2.6f, 0, false}); }

void Director::overUi(Frame& f) {
    const V4 GOLDT{.93f, .72f, .38f, 1}, PALE{.95f, .94f, .90f, 1}, DIM{.62f, .68f, .82f, 1}; auto A = [](V4 c, float a) { c.w *= clamp(a, 0, 1); return c; }; const float t = modeT;
    text(f, 1, 42, 640, 236, tr("This time, it happened.", "Cette fois, c'est arrivé."), A(PALE, (t - OVER_LINE) * 1.2f), 1);
    if (flake) { const float a = std::min((t - OVER_CALL) * 3, 1.f) * clamp((OVER_CALL + 2.4f - t) * 2, 0, 1); text(f, 0, 17, 640, 300, "DESIRIS", A({.60f, .84f, 1, 1}, a), 1); text(f, 1, 30, 640, 334, "Clare ?", A(PALE, a), 1); }
    text(f, 2, 58, 640, 170, "GAME OVER", A(GOLDT, (t - OVER_TITLE) * 1.5f), 1); if (t < OVER_ASKS) return; const float a = clamp((t - OVER_ASKS) * 2, 0, 1);
    for (int i = 0; i < 2; i++) { const bool on = overPick == i; const std::string s = i ? tr("Leave for the title (you will come back here)", "Quitter vers le titre (tu reviendras ici)") : tr("Fight again, from the beginning", "Reprendre ce combat, depuis le début"); text(f, 0, on ? 26 : 22, 640, 622 + i * 38.f, on ? tr("{strike} - ", "{strike} - ") + s : s, A(on ? PALE : DIM, a), 1); } }

bool Director::overWords(Frame& f) {   // instead of what she says each time
    if (!lastChance()) return false; const V4 PALE{.95f, .94f, .90f, 1}; auto A = [&](float a) { V4 c = PALE; c.w = clamp(a, 0, 1); return c; };
    if (overNow) { const std::string s = tr("No. That is not how it happ", "Non. Ce n'est pas comme ça que ça se p"); text(f, 1, 42, 640, 350, s, A(mode == M_DYING ? (modeT - .35f) * 3 : 1), 1); return true; }   // she does not finish her sentence
    const float a = mode == M_DYING ? (modeT - .35f) * 3 : 1.6f - modeT; text(f, 1, 42, 640, 330, tr("I cannot go back as far any more.", "Je n'arrive plus à revenir aussi loin."), A(a), 1); text(f, 1, 42, 640, 384, tr("This is the last time.", "C'est la dernière fois."), A(mode == M_DYING ? (modeT - 1.1f) * 3 : a), 1); return true; }
}  // namespace sol
