// late.cpp — TOO LATE: what whoever dies for good sees once they have been to the White City (chapter LATE_FROM and after). The user's idea: "un truc pire, genre le doctor
// réalise que c'est trop tard… C'est terrible, mais ça fait vraiment le jeu encore plus intéressant quand on perd."
//
// White, then the ward of chapter 8, at night. Clarisse's face, quiet at last; a heart on a machine, slower, then one long note. The kind man comes running. He switches the machine
// off, sits down on the edge of her bed, and takes his glasses off. In the next bed Deborah is asleep, with her hand held out to her; and one hears that her heart goes on.
// So one does not know any more which of the two worlds was the real one. NOTHING HERE MAY ANSWER THAT, and only those who lose see it. Nothing horrible is shown.
// Never against the King (over.cpp: he has no game over). The fight stays as it was underneath: only the picture and the noises are of here.
#include "director.h"
#include "sprite_index.h"
#include "../stage/synth.h"
#include <algorithm>
#include <cmath>
using namespace st;
namespace sol {
V4 clipAnim(int sheet, const char* name, double now, float age, float fps, float* loop);
const int   LATE_FROM = 9;                                                                        // the first chapter after the White City
const float STEP_T = 1.f / HZ;
// when each thing happens, in seconds
const float T_FACE = 9.6f, T_FLAT = 8.0f, T_RUNS = 12.3f, T_CALLS = 12.6f, T_THERE = 14.0f, T_TOUCH = 14.6f, T_TURNS = 19.0f, T_REACH = 21.2f, T_OFF = 24.0f, T_LETS = 25.2f, T_HANDS = 27.6f, T_BACK = 33.8f, T_WALKS = 34.6f, T_SITS = 36.0f, T_DOWN = 36.5f, T_GLASSES = 38.2f, T_HOLDS = 39.2f, T_GRIEF = 40.8f, T_SAYS = 42.6f, T_HAPPENED = 47.2f, T_TITLE = 50.0f, T_ASKS = 51.6f;
// (slowly: the user found it too quick, and above all that he switched the machine off too soon. He looks for a pulse, he waits, his hand stays on the switch before he dares; then their two hands, alone)
const float HEARTS[] = {1.3f, 2.5f, 3.9f, 5.7f, 8.0f}, SAID = 3.0f, FLAT_LOW = .38f;                               // her last heartbeats; how long what he says stays written
const float HER_HEART = 1.55f, HER_FIRST = 1.6f;                                                  // Deborah's: how often, and how long after the silence it is heard
const V3 BED_A{.62f, 0, -9.5f}, BED_B{-.62f, 0, -9.5f}, SCREEN_A{1.62f, 0, -10.2f}, SCREEN_B{-1.66f, 0, -10.2f};   // hers, Deborah's
const V3 DOOR{6.4f, 0, -6.4f}, BESIDE{1.54f, 0, -9.15f}, EDGE{1.04f, 0, -8.50f};                   // he comes from there, stops here, sits down there
const float LATE_YAW = .72f, LATE_PITCH = .34f, NEAR_D = 4.4f, FAR_D = 4.9f, STEPS = .80f;

bool Director::lateNow() const { return mode == M_OVER && late.on; }

void Director::lateBegin() {
    late.on = chapter >= LATE_FROM && setId != SET_LAB; if (!late.on) return; if (late.set.mesh < 0) late.set = lateWard();
    late.kept = gfxSheets(); gfxDropSheets(); for (int s : {SH_GONE, SH_DOZES, SH_DOCTOR, SH_LATE}) gfxNeedSheet(s, SHEETS[s].name);
    late.said = -1; late.trod = 0; page = Page(); page.name = "wake_g"; page.on = true; page.k = 1; gfxArcana("wake_g"); fade = {1, 1, 1, 1}; fadeTo = {0, 0, 0, 0}; fadeSpeed = .42f; shake = 0; synthDin(DIN_LATE, 1); }

void Director::lateEnd() {   // everything of here goes, and the sheets of the fight come back
    if (!late.on) return; late.on = false; late.seen++; page = Page(); synthFlat(0); synthDin(DIN_NONE); synthHush(); aloud = false; gfxDropSheets(); for (int s : late.kept) gfxNeedSheet(s, SHEETS[s].name); }

// Where he is at that moment, which way he looks, and what he does.
struct Him { V3 at; float yaw; int sheet; const char* clip; float age, fps; bool on; };
static Him himAt(float t) {
    auto way = [](V3 a, V3 b) { return std::atan2(b.x - a.x, b.z - a.z); };
    if (t < T_RUNS) return {DOOR, 0, SH_DOCTOR, "idle", 0, 4, false};
    if (t < T_THERE) { const float k = (t - T_RUNS) / (T_THERE - T_RUNS), e = 1 - (1 - k) * (1 - k * .35f); return {DOOR + (BESIDE - DOOR) * e, way(DOOR, BESIDE), SH_DOCTOR, "run", t, 15, true}; }
    if (t < T_TOUCH) return {BESIDE, -PI / 2, SH_DOCTOR, "idle", t, 4.5f, true};
    if (t < T_TURNS) return {BESIDE, -PI / 2, SH_DOCTOR, "reach", t - T_TOUCH, -8, true};
    if (t < T_REACH) return {BESIDE, -PI / 2, SH_DOCTOR, "bow", 0, 1, true};                     // he has understood
    if (t < T_LETS) return {BESIDE, PI, SH_DOCTOR, "reach", t - T_REACH, -8, true};
    if (t < T_WALKS) return {BESIDE, PI, SH_DOCTOR, "bow", 0, 1, true};
    if (t < T_SITS) { const float k = smooth((t - T_WALKS) / (T_SITS - T_WALKS)); return {BESIDE + (EDGE + V3{.18f, 0, 0} - BESIDE) * k, k < .5f ? way(BESIDE, EDGE) : PI / 2, SH_DOCTOR, "bow", 0, 1, true}; }
    if (t < T_GLASSES) return {EDGE, PI / 2, SH_LATE, "sit", t < T_DOWN ? 0.f : 1.f, 1, true};
    if (t < T_GRIEF) return {EDGE, PI / 2, SH_LATE, "off", t < T_HOLDS ? 0.f : 1.f, 1, true};
    return {EDGE, PI / 2, SH_LATE, "grief", std::fmod(t, 3.6f) < 1.5f ? 1.f : 0.f, 1, true}; }

void Director::lateTick(const Keys& k) {
    const float was = modeT - STEP_T; auto passed = [&](float t) { return modeT >= t && was < t; };
    if (late.seen && k.ok && modeT > 1 && modeT < T_HAPPENED) { modeT = T_HAPPENED; page = Page(); synthHush(); aloud = false; return; }   // the second time one may go on at once
    for (float h : HEARTS) if (h < T_FLAT && passed(h)) synthSfx(SFX_PIP, 1); synthFlat(modeT >= T_FLAT && modeT < T_OFF ? 1 - (1 - FLAT_LOW) * smooth(clamp((modeT - T_FACE) / 5, 0, 1)) : 0);   // it does not stop, but one gets used to it
    if (passed(T_FACE)) page.on = false;
    if (passed(T_HANDS)) { page = Page(); page.name = "wake_h"; page.on = true; gfxArcana("wake_h"); } if (passed(T_BACK)) page.on = false;   // what he sees before he sits down
    if (passed(T_OFF)) synthSfx(SFX_CLICK, 1); for (float t = T_OFF + HER_FIRST; t < modeT + 1; t += HER_HEART) if (passed(t)) synthSfx(SFX_PIP, .42f, -.35f, .89f);
    const Him a = himAt(was), b = himAt(modeT); if (a.on && b.on) if ((late.trod += len(b.at - a.at)) > STEPS) { late.trod = 0; synthSfx(SFX_SHOE, modeT < T_THERE ? .9f : .4f, clamp(b.at.x * .12f, -.6f, .6f)); }
    if (passed(T_DOWN)) synthSfx(SFX_MAT, .30f, 0, .7f); for (int q = 0; q < 2; q++) if (passed(q ? T_SAYS : T_CALLS) && q < (int)lateSays.size()) { voice(lateSays[q]); late.said = q; late.saidAt = modeT; } }

float Director::lateAsks() const { return late.on ? T_ASKS : 0; }

void Director::lateFrame(Frame& f) {   // nothing of the fight is in the picture
    f = late.set.look; f.time = (float)now; f.lights = late.set.lights; f.sewn = 1; f.sewR = 60; const float t = modeT, k = smooth(clamp((t - T_WALKS) / 9, 0, 1)), slow = smooth(clamp((t - T_FACE) / 8, 0, 1)), d = NEAR_D - .35f * slow * (1 - k) + (FAR_D - NEAR_D) * k;
    const V3 aim = V3{.95f, .86f, -9.35f} * (1 - k) + V3{.46f, .84f, -9.25f} * k; const float yaw = LATE_YAW, pitch = LATE_PITCH + .05f * k; f.camYaw = yaw; f.at = aim; f.eye = aim + V3{std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)} * d; f.focus = {aim.x, 0, aim.z}; f.gauze = false; f.unpickZ = 1e6f; f.post.focus = d; f.post.fade = fade; f.post.letterbox = 1;
    f.draws.push_back({late.set.mesh, M4(), {1, 1, 1, 0}});
    auto body = [&](int sheet, V3 at, float yw, const char* clip, float age, float fps, bool shadow, float near) { Sprite s; s.sheet = sheet; s.pos = at; s.yaw = yw; s.scale = SHEETS[sheet].scale; s.shadow = shadow; s.near = near; s.live = .35f; s.loose = .2f; s.anim = clipAnim(sheet, clip, now, age, fps, &s.loop); f.sprites.push_back(s); };
    body(SH_DOZES, BED_B, 0, "abed", 0, 1, false, .5f); body(SH_GONE, BED_A, 0, "abed", 0, 1, false, .5f); if (t >= T_FLAT) f.sprites.back().live = 0;   // she does not breathe any more
    const Him h = himAt(t); if (h.on) body(h.sheet, h.at, h.yaw, h.clip, h.age, h.fps, true, .5f);
    // the two screens: a heart that goes, and one that does not
    auto screen = [&](V3 p, bool on, bool beats, float last) { if (!on) return; const V4 green = V4{.16f, .95f, .42f, 0} * 1.5f; const int n = 30; const float w = .30f / n; for (int q = 0; q < n; q++) { auto y = [&](int j) { const float x = j / (float)n, ago = beats ? std::fmod(t - last + 40 * HER_HEART, HER_HEART) : t - last, u = ago - (1 - x) * 1.4f; return u < 0 && !beats ? 0.f : std::exp(-std::pow((std::fabs(std::fmod(u + 9 * HER_HEART, HER_HEART)) - .16f) / .035f, 2.f)) * (beats || u < .4f ? .075f : 0.f); };
            const V3 a = p + V3{-.15f + q * w, 1.42f + y(q), .072f}, b = p + V3{-.15f + (q + 1) * w, 1.42f + y(q + 1), .072f}, m = (a + b) * .5f, dir = (b - a) * .56f; Fx e; e.kind = FX_SHARD; e.c = m; e.u = dir; e.v = norm(V3{-dir.y, dir.x, 0}) * .0045f; e.col = green; f.fx.push_back(e); }
        f.lights.push_back({p + V3{0, 1.42f, .30f}, V3{.10f, .50f, .24f} * (beats ? .55f : 1.f), 1.5f, 0, false}); };
    float last = -9; for (float q : HEARTS) if (q < T_FLAT && q <= t) last = q; screen(SCREEN_A, t < T_OFF, false, last); screen(SCREEN_B, true, true, T_OFF + HER_FIRST);
    if (t > T_OFF) { const float a = clamp((t - T_OFF) / 1.2f, 0, 1); for (Light& l : f.lights) l.col = l.col * (1 - .18f * a); } }

void Director::lateUi(Frame& f) {   // the letters of a film, as over there: no gold, no thread
    const V4 PALE{1, 1, 1, 1}, DIM{.70f, .72f, .75f, 1}; auto A = [](V4 c, float a) { c.w *= clamp(a, 0, 1); return c; }; const float t = modeT; pageUi(f);
    if (late.said >= 0 && t < late.saidAt + SAID && t < T_HAPPENED) { const Cmd& c = lateSays[late.said]; const float a = std::min((t - late.saidAt) * 5, 1.f) * clamp((late.saidAt + SAID - t) * 3, 0, 1); text(f, 0, 17, 640, 670, tr(c.whoEn, c.whoFr), A({.80f, .82f, .84f, 1}, a), 1); text(f, 0, 31, 640, 702, tr(c.en, c.fr), A(PALE, a), 1); }
    text(f, 0, 30, 640, 118, tr("This time, it happened.", "Cette fois, c'est arrivé."), A(PALE, (t - T_HAPPENED) * .9f), 1); std::string s; for (char c : std::string("GAME OVER")) { s += c; s += ' '; } text(f, 0, 38, 640, 58, s, A(PALE, (t - T_TITLE) * 1.2f), 1);
    if (t < T_ASKS) return; const float a = clamp((t - T_ASKS) * 2, 0, 1); for (int i = 0; i < 2; i++) { const bool on = overPick == i; const std::string w0 = i ? tr("Leave for the title (you will come back here)", "Quitter vers le titre (tu reviendras ici)") : tr("Fight again, from the beginning", "Reprendre ce combat, depuis le début"); text(f, 0, on ? 25 : 21, 640, 670 + i * 32.f, on ? tr("{strike} - ", "{strike} - ") + w0 : w0, A(on ? PALE : DIM, a), 1); } }
}  // namespace sol
