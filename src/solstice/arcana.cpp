// arcana.cpp — the Director's great techniques: what is seen when somebody of weight casts what only they can do.
//
// One technique is a short scene, and the fight holds its breath meanwhile (tick() steps nothing else):
//   1. FROM BELOW: the camera drops to the ground and looks up at whoever casts it, arm raised under the sky;
//   2. HELD: the drawing of the gesture, almost still, its emblem sewn star by star behind, power drawn to the hands;
//   3. LET GO: the second drawing, all speed; then white, and the ring that runs over the ground of the real place.
// Two people may cast together ('+'), or the second may tear the page of the first ('>'), or she answers him straight away ('/':
// Dr. Mad strikes his red button, and Desiris, furious for once, does not even let the light fade).
// The drawings are arc_<name>_a.png and _b.png (tools/faces/arcana.py); FS_ARCANA puts the rest around them.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "director.h"
#include "sprite_index.h"
#include "waits.h"
using namespace st;
namespace sol {
namespace {
enum Stage { S_LOW, S_HELD, S_FREE, S_RIP, S_LAST };
const float LOW_T = 1.15f, HELD_T = 1.35f, FREE_T = .95f, BROKEN_T = .55f, RIP_T = 1.0f;   // seconds; BROKEN: how long the first one lasts before the second tears it
const float ASIDE = 1.55f, ASIDE_V = 4.2f;    // how far to the side of the caster Clare stands in the picture; how fast she is pushed there, m/s
const float LOW_EYE = .16f, LOW_AIM = 1.02f, LOW_NEAR = 2.9f, LOW_FOV = .86f, LOW_IN = 7.5f, LOW_OUT = 3.2f;    // the camera near the ground: how high it is, what height it looks at, how far, how wide; how quickly it goes down and comes back
const float ON_LEGS = 1.6f;   // how much higher the Doctor sits, on the legs of his machine
const float LENS_IN = .9f, LENS_OUT = 1.1f, LENS_GLIDE = 1.9f, LENS_FOV = .80f;    // the same, held by the story (`low`): how fast it goes down, comes back, glides; how wide
const float CUT_WIDE = 1.06f, CUT_NEARER = .10f, CUT_SHAKE = 9, CUT_HAND = 2.2f;   // a page that is cut in: how near, how fast it comes, how much it shakes at first and all along
const float PAGE_IN = 1.5f, PAGE_OUT = 1.1f, PAGE_WIDE = 1.02f, PAGE_NEARER = .008f, PAGE_TOP = -58, PAGE_GLOW_X = .5f, PAGE_GLOW_Y = .262f;    // a page: how fast it comes and goes, how wide, how much nearer each second; where its small light is (the eyes of the cat)
const float THREE_QUARTERS = .785f;       // they turn to us for the gesture, still looking towards the fight
const float RING_FAR = 11, RING_T = .75f;
const float STEP = 1.f / HZ;
const int DRAWN_W = 960, DRAWN_H = 688;
// Desiris does not make a gesture. She opens her hand, a flake turns over it, it bursts, and she looks at us in the same way as before: the page never changes, only her hair does.
const float ICE_HELD = 2.6f, ICE_FREE = 1.75f, ICE_GROWS = .8f, ICE_HUSH = .35f, ICE_H = 826, ICE_Y = -14, WAVE_REACHES = .17f, HAIR_FPS = 11; const int HAIR_GUST = 3, HAIR_LAST = 6;    // seconds held, let go, growing, silent before it bursts; the page; when the wave is at her head; pictures of her hair (b c d, then e f g again and again)
const float OVER_WALL = 1.25f, LENS_BANK = .8f, LENS_OVER = 1.1f, LENS_HIGH = 4.2f;   // the lens too looks over what stands round a lake
const float EMBLEM_X = 640, EMBLEM_Y = 316, EMBLEM_R = 300;
// Where the power is in each drawing, in its own pixels: held, then let go. The emblem: broken lines about (0,0), y down, 1 = EMBLEM_R; a 9 lifts the needle.
struct Craft { const char* name; int sheet, kind; V3 col, deep; float hand[2][2]; std::vector<float> emblem; };
const float UP = 9;
const Craft CRAFTS[] = {
    {"clare", SH_CLARE, -1, {.42f, .72f, 1.25f}, {.02f, .05f, .20f}, {{499, 282}, {309, 302}}, {-1.7f, 0, -1.0f, -.55f, 0, -.80f, 1.0f, -.55f, 1.7f, 0, 1.0f, .55f, 0, .80f, -1.0f, .55f, -1.7f, 0, UP, UP, -.42f, -.0f, -.21f, -.40f, .21f, -.40f, .42f, 0, .21f, .40f, -.21f, .40f, -.42f, 0, UP, UP, 0, -1.25f, 0, -.95f}},
    {"desiris", SH_DESIRIS, K_DESIRIS, {.45f, .95f, 1.35f}, {.02f, .06f, .24f}, {{300, 250}, {300, 250}}, {0, -1.15f, 0, 1.15f, UP, UP, -1.45f, -.62f, 1.45f, .62f, UP, UP, -1.45f, .62f, 1.45f, -.62f, UP, UP, -.30f, -1.05f, 0, -.72f, .30f, -1.05f, UP, UP, -.30f, 1.05f, 0, .72f, .30f, 1.05f, UP, UP, -1.42f, -.25f, -.98f, -.42f, -1.10f, -.85f, UP, UP, 1.42f, -.25f, .98f, -.42f, 1.10f, -.85f, UP, UP, -1.42f, .25f, -.98f, .42f, -1.10f, .85f, UP, UP, 1.42f, .25f, .98f, .42f, 1.10f, .85f}},
    {"king", SH_KING, K_KING, {1.35f, .55f, .16f}, {.20f, .02f, .03f}, {{531, 239}, {397, 246}}, {-1.5f, .75f, -1.7f, -.65f, -.95f, .05f, -.62f, -.95f, 0, -.05f, .62f, -.95f, .95f, .05f, 1.7f, -.65f, 1.5f, .75f, -1.5f, .75f, UP, UP, -1.45f, .98f, 1.45f, .98f}},
    {"read", SH_KING, K_KING, {1.35f, .55f, .16f}, {.20f, .02f, .03f}, {{531, 239}, {531, 239}}, {-1.6f, 0, -.8f, -.62f, 0, -.82f, .8f, -.62f, 1.6f, 0, .8f, .62f, 0, .82f, -.8f, .62f, -1.6f, 0, UP, UP, -.45f, 0, -.3f, -.34f, 0, -.48f, .3f, -.34f, .45f, 0, .3f, .34f, 0, .48f, -.3f, .34f, -.45f, 0}},   // an eye: he shuts his own, one finger at the temple, and opens them: he has read all her steps
    {"hiri", SH_HIRI, K_HIRI, {1.45f, .78f, .20f}, {.20f, .07f, .02f}, {{339, 464}, {480, 420}}, {-.55f, 1.05f, -.80f, .25f, -1.75f, -.35f, UP, UP, -.80f, .25f, -.95f, -.95f, UP, UP, -.35f, .10f, 0, -1.20f, UP, UP, .30f, .10f, .85f, -1.0f, UP, UP, .70f, .40f, 1.60f, -.50f, UP, UP, -.80f, .25f, -.35f, .10f, .30f, .10f, .70f, .40f, .55f, 1.05f, -.55f, 1.05f}},
    {"amblico", SH_AMBLICO, K_AMBLICO, {1.0f, .42f, 1.35f}, {.12f, .02f, .20f}, {{595, 289}, {480, 500}}, {-1.6f, -.9f, 0, 0, 1.6f, -.9f, UP, UP, -1.7f, .4f, 0, 0, 1.7f, .4f, UP, UP, -.4f, 1.1f, 0, 0, .3f, -1.2f, UP, UP, -.98f, -.55f, -.95f, .22f, -.24f, .66f, .92f, .22f, .92f, -.52f, .18f, -.72f, -.98f, -.55f}},
    {"mad", SH_MAD, K_MAD, {1.45f, .34f, .16f}, {.02f, .16f, .11f}, {{330, 560}, {330, 600}}, {}},   // no emblem: a man of science, and a red button (tools/faces/lit/first/mad.py)
    {"laid", SH_DESIRIS, K_DESIRIS, {.45f, .95f, 1.35f}, {.02f, .06f, .24f}, {{452, 150}, {452, 150}}, {}},   // Desiris on the ground, who cannot get up any more: only her hand (tools/faces/lit/first/laid.py)
    {"fury", SH_DESIRIS, K_DESIRIS, {.45f, .95f, 1.35f}, {.02f, .06f, .24f}, {{300, 250}, {300, 250}}, {}},   // Desiris, the only time she is not bored
    {"twins", SH_DOLLR, K_DOLLR, {1.35f, .30f, .42f}, {.18f, .01f, .05f}, {{468, 433}, {480, 330}}, {-1.8f, .10f, -1.1f, -.38f, -.4f, -.62f, .4f, -.62f, 1.1f, -.38f, 1.8f, .10f, UP, UP, -1.8f, .55f, -1.1f, 1.0f, -.4f, 1.2f, .4f, 1.2f, 1.1f, 1.0f, 1.8f, .55f, UP, UP, -1.1f, -.38f, -1.1f, 1.0f, UP, UP, 1.1f, -.38f, 1.1f, 1.0f, UP, UP, -1.8f, .32f, 1.8f, .32f}},
    {"seam", SH_SEAM, K_SEAM, {1.35f, .66f, .22f}, {.16f, .05f, .02f}, {{480, 560}, {480, 330}}, {}},   // no emblem, no gesture: she breaks (tools/faces/breaks.py)
    {"man", SH_MAN, K_MOCHI, {1.40f, .48f, .16f}, {.18f, .02f, .06f}, {{448, 488}, {209, 143}}, {-1.0f, .35f, -1.15f, -1.05f, -.45f, -.62f, .45f, -.62f, 1.15f, -1.05f, 1.0f, .35f, .45f, .95f, -.45f, .95f, -1.0f, .35f, UP, UP, -.9f, .35f, -1.8f, .15f, UP, UP, -.9f, .50f, -1.8f, .65f, UP, UP, .9f, .35f, 1.8f, .15f, UP, UP, .9f, .50f, 1.8f, .65f}},
};
const int CRAFT_COUNT = sizeof CRAFTS / sizeof CRAFTS[0];
int craftOf(const std::string& n) { for (int i = 0; i < CRAFT_COUNT; i++) if (n == CRAFTS[i].name) return i; return -1; }
float smoothIn(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
// One panel: the drawing, pushed in slowly; held it stands a little back, let go it fills the page and more.
bool icy(const Craft& c) { return c.sheet == SH_DESIRIS; }
// The Seamstress has no technique. She stops: one hears nothing any more. A tick, late. Then she comes apart, and snaps from one picture to the next, faster and faster.
const float SNAP_HELD = 2.3f, SNAP_FREE = 2.5f, SNAP_FROM = 2.2f, SNAP_GROWS = 6.5f;   // seconds; pictures a second at first, and how many more each second
bool clockwork(const Craft& c) { return c.sheet == SH_SEAM; }
int snapsAt(float t) { return t <= 0 ? 0 : (int)(t * SNAP_FROM + t * t * SNAP_GROWS * .5f); }
const float LAID_X = 64;   // she lies along her half of the picture: her whole face must be in it
const float BUTTON_HELD = 800, BUTTON_FREE = 850, BUTTON_FOOT = 734, BUTTON_NAME = 940, BUTTON_VEIL = .30f;   // the page of the red button: how high, where its foot is; its name is written beside the button, not on it
const float FURY_HELD = 1.25f, FURY_FREE = 1.55f;   // she does not wait
bool furious(const Craft& c) { return !strcmp(c.name, "fury"); }
float heldT(const Craft& c) { if (furious(c)) return FURY_HELD; return icy(c) ? ICE_HELD : clockwork(c) ? SNAP_HELD : HELD_T; }
float freeT(const Craft& c) { if (furious(c)) return FURY_FREE; return icy(c) ? ICE_FREE : clockwork(c) ? SNAP_FREE : FREE_T; }
Panel panelOf(const Craft& c, bool free, float k, float cx, float size, float t) {
    Panel p; const bool ice = icy(c); std::string page = free ? "_b" : "_a"; if (ice) { int n = 0; if (free && t > WAVE_REACHES) { n = 1 + (int)((t - WAVE_REACHES) * HAIR_FPS); if (n > HAIR_LAST) n = HAIR_GUST + 1 + (n - HAIR_GUST - 1) % (HAIR_LAST - HAIR_GUST); } page = std::string("_") + (char)('a' + n); p.ice = free ? 2 + std::max(t, .001f) : 1 + std::min(t / ICE_GROWS, 1.f); }
    if (clockwork(c) && free) page = std::string("_") + (char)('b' + snapsAt(t) % 3);
    p.art = gfxArcana((c.name + page).c_str()); p.col = c.col; p.deep = c.deep; p.go = free ? 1 : 0; const float push = free ? 1.10f - .07f * (1 - (1 - k) * (1 - k)) : 1 + .05f * k; p.h = (free ? 900.f : 790.f) * size * push; p.w = p.h * DRAWN_W / DRAWN_H; p.x = cx - p.w * .5f; p.y = free ? 742 - p.h + 60 * (1 - size) + 34 : 726 - p.h; if (ice) { p.h = ICE_H * size * (free ? 1.03f + .02f * k : 1 + .03f * k); p.w = p.h * DRAWN_W / DRAWN_H; p.x = size < 1 ? cx - p.w * .5f + (!strcmp(c.name, "laid") ? LAID_X : 0) : 1280 - p.w; p.y = ICE_Y + (size < 1 ? 720 - ICE_H * size : 0); }
    if (c.kind == K_MAD) { p.h = (free ? BUTTON_FREE : BUTTON_HELD) * push; p.w = p.h * DRAWN_W / DRAWN_H; p.x = cx - p.w * .5f; p.y = BUTTON_FOOT - p.h; }   /* his button must be seen, down to its foot */
    p.hx = p.x + c.hand[free][0] / DRAWN_W * p.w; p.hy = p.y + c.hand[free][1] / DRAWN_H * p.h; const std::vector<float>& e = c.emblem; const float R = EMBLEM_R * (size < 1 ? .62f : 1), ex = cx + (EMBLEM_X - 640); if (ice) return p;   // no emblem behind her: it is in her hand
    if (clockwork(c)) { const int n = free ? snapsAt(t) : (int)(t / .8f); p.x += (n % 2 ? 9.f : -7.f) * free + 3 * std::sin(n * 2.4f); p.y += 6 * std::cos(n * 1.7f) * free; return p; }
    for (size_t i = 2; i + 1 < e.size() && p.n < ARC_LINES; i += 2) if (e[i] != UP && e[i - 2] != UP) p.line[p.n++] = {ex + e[i - 2] * R, EMBLEM_Y + e[i - 1] * R, ex + e[i] * R, EMBLEM_Y + e[i + 1] * R};
    return p; }
}  // namespace

bool Director::caster(int who, V3& p) const {
    if (who < 0) return false; const Craft& c = CRAFTS[who]; if (c.sheet == SH_CLARE) { p = {w.p.x, 0, w.p.z}; return true; }
    for (const Enemy& e : w.e) if (e.on && !e.lie && e.st != E_DEAD && (e.kind == c.kind || (c.sheet == SH_MAN && e.kind == K_MAN))) { p = {e.x, 0, e.z}; if (e.kind != K_MOCHI) return true; }
    for (const Actor& a : actors) if (a.sheet == c.sheet || (a.sheet == SH_FALLEN && c.sheet == SH_DESIRIS)) { p = {a.x, 0, a.z}; return true; }
    for (const Enemy& e : w.e) if (e.on && !e.lie && e.kind == c.kind) { p = {e.x, 0, e.z}; return true; }
    return false; }

static void readPages(const Craft& c) { for (int s = 0; s <= (icy(c) ? HAIR_LAST : clockwork(c) ? 3 : 1); s++) gfxArcana((std::string(c.name) + "_" + (char)('a' + s)).c_str()); }
void Director::foreseesArcana(const std::string& called) {   // the duel is being set: her seven drawings are read now, not in the middle of the fight
    const std::string names = called.substr(0, called.find(':')); const size_t j = names.find_first_of("+>/"); for (const std::string& n : {names.substr(0, j), j == std::string::npos ? std::string() : names.substr(j + 1)}) { const int i = craftOf(n); if (i >= 0) readPages(CRAFTS[i]); } }
void Director::startArcana(const std::string& called, int cmd, bool grand) {
    show = Show(); std::string names = called; if (size_t c = names.find(':'); c != std::string::npos) { show.var = atoi(names.c_str() + c + 1); names = names.substr(0, c); } size_t j = names.find_first_of("+>/"); show.who[0] = craftOf(names.substr(0, j)); if (j != std::string::npos) { show.join = names[j]; show.who[1] = craftOf(names.substr(j + 1)); }
    if (show.who[0] < 0 || (show.join && show.who[1] < 0)) { fprintf(stderr, "story: nobody casts '%s'\n", names.c_str()); return; }
    tally.arcanas++; show.on = true; show.cmd = cmd; show.grand = grand ? CRAFTS[show.who[0]].kind : -1;
    if (!caster(show.who[0], show.at)) show.at = {w.p.x, 0, w.p.z};
    for (int q = 0; q < 2; q++) if (show.who[q] >= 0) readPages(CRAFTS[show.who[q]]);   // now, not in the middle of the gesture
    for (Enemy& e : w.e) e.flash = 0; for (Cut& q : w.c) q.on = 0; for (Shot& q : w.s) q.on = 0; for (Haz& q : w.h) q.on = 0; for (Bomb& q : w.o) q.on = 0;   // the blow that brought us here is over: nothing is left hanging in the picture
    lands.clear(); marks.clear(); w.p.sight = 0; shake = std::max(shake, .25f); synthSfx(SFX_SIGHT); synthSfx(SFX_WIND, 1, 0, .5f); }

// THE BIG ONE has thrown somebody to the ground: they get up casting. Their next great technique, or the last one again. False: they have none (sim.cpp: World::getUp).
bool Director::fellCasts() {
    const Enemy& x = w.e[w.fellE]; if (!x.on || x.st == E_DEAD || w.truce || w.p.st == P_DEAD || waitFor != W_FIGHT) return false; HpBark* next = nullptr; const int kd = x.kind == K_DOLLB ? K_DOLLR : x.kind; for (HpBark& b : hpBarks) if (cmds[b.cmd].op == "arcanahp" && kindNamed(cmds[b.cmd].a[1]) == kd && (!next || next->done)) next = &b; if (!next) return false;
    w.fellT = 0; w.row = w.breath = 0; for (Enemy& o : w.e) if (o.on && (&o == &x || (kd == K_DOLLR && o.kind == K_DOLLR) || (kd == K_DOLLR && o.kind == K_DOLLB))) { o.st = E_MOVE; o.t = 0; o.cd = 30; } next->done = true; startArcana(cmds[next->cmd].a[2], next->cmd, true); return true; }

// Seen from the ground, whoever stands before the caster hides them (or is hidden): the wind of what is coming pushes Clare to
// one side, until there is room for both in the picture. Only in a duel: a scene has its own places.
void Director::standAside() {
    if (show.grand < 0) return; const float s = std::sin(camYaw), c = std::cos(camYaw), dx = w.p.x - show.at.x, dz = w.p.z - show.at.z, side = dx * c - dz * s; if (std::fabs(side) >= ASIDE) return;
    auto room = [&](float dir) { float x = show.at.x + dir * c * ASIDE + (dx * s + dz * c) * s, z = show.at.z - dir * s * ASIDE + (dx * s + dz * c) * c; const float x0 = x, z0 = z; standIn(w.b, x, z); return std::hypot(x - x0, z - z0) < .1f; };
    if (!show.aside) { const float near1 = side >= 0 ? 1.f : -1.f; show.aside = room(near1) || !room(-near1) ? near1 : -near1; }
    const float v = ASIDE_V * STEP; w.p.x += show.aside * c * v; w.p.z -= show.aside * s * v; standIn(w.b, w.p.x, w.p.z); }

void Director::arcanaTick(const Keys& k) {
    show.t += STEP; const Craft& c = CRAFTS[show.who[0]]; const float was = show.t - STEP, held = heldT(c), freed = std::max(freeT(c), show.join == '+' ? freeT(CRAFTS[show.who[1]]) : 0.f); const bool ice = icy(c) && !show.join, his = c.kind == K_MAD; auto next = [&](int s) { show.stage = s; show.t = 0; };
    lowK += (1 - lowK) * std::min(1.f, LOW_IN * STEP); synthMood(1, show.stage == S_HELD ? .55f : 0); evs.clear();
    auto pass = [&](float at) { return was < at && show.t >= at; };
    bool done = false; (void)k;   // no press cuts it short: whoever hammers the sword would never see it, and it is shown in full every time, after a defeat too (the user asked)
    switch (show.stage) {
    case S_LOW: if (c.kind == K_DOLLR && show.var == SKIPS && show.t > LOW_T) { done = true; break; }   /* no page: they grow into the sky at once (skip.cpp) */ standAside(); if ((int)(show.t * HZ) % 3 == 0) { burst(show.at + V3{0, .15f, 0}, 4, V4{c.col.x * 1.7f, c.col.y * 1.7f, c.col.z * 1.7f, 0}, 1.5f, 0, 3.4f); burst(show.at + V3{0, .3f, 0}, 2, V4{c.col.x, c.col.y, c.col.z, .3f}, 1.1f, 1, 4.2f); }
        shake = std::max(shake, .10f + .20f * show.t); if (pass(.45f)) synthSfx(SFX_WIND, 1, 0, .8f);
        if (show.t > LOW_T) { next(S_HELD); synthSfx(SFX_BELL, 1, 0, .5f); synthSfx(SFX_SWING, .9f, 0, .6f); } break;
    case S_HELD: if (ice) { if (pass(.55f)) synthSfx(SFX_BELL, .55f, 0, 1.5f); if (pass(1.35f)) synthSfx(SFX_BELL, .4f, 0, 2.f); if (show.t > held - (furious(c) ? .12f : ICE_HUSH)) synthMood(1, 0); }   /* one flake, no effort, then not a sound */
        else if (clockwork(c)) { synthMood(1, 0); if (pass(.35f)) synthSfx(SFX_JOINT, 1.2f, 0, .8f); if (pass(1.25f)) synthSfx(SFX_JOINT, 1.2f, 0, .7f); if (pass(1.95f)) synthSfx(SFX_JOINT, 1.4f, 0, .5f); }
        else { if (pass(.40f)) synthSfx(SFX_BELL, .8f, 0, .75f); if (pass(.75f)) synthSfx(SFX_BELL, .8f, 0, 1.f); if (pass(1.05f)) synthSfx(SFX_WIND, 1, 0, 1.3f); }
        if (show.t > held) { next(S_FREE); if (his) { synthSfx(SFX_CLANG, 1.4f, 0, .45f); synthSfx(SFX_HIT, 1.3f, 0, .5f); shake = 1; } if (ice) { synthSfx(SFX_SHATTER, 1.4f, 0, 1.3f); synthSfx(SFX_WIND, 1.4f, 0, .5f); synthSfx(SFX_SLAM, 1.2f, 0, .35f); } synthSfx(SFX_SLAM, 1.3f, 0, .6f); synthSfx(SFX_SHATTER, .7f, 0, .6f); synthSfx(SFX_KILL, .8f, 0, .7f); aberr = 1; } break;
    case S_FREE: if (clockwork(c) && snapsAt(was) != snapsAt(show.t)) { const int n = snapsAt(show.t); synthSfx(n % 3 ? SFX_JOINT : SFX_CLANG, n % 3 ? 1.3f : .8f, n % 2 ? .4f : -.4f, .7f + .05f * n); aberr = std::max(aberr, .5f); shake = std::max(shake, .5f); }
        if (show.t > (show.join == '>' ? BROKEN_T : freed)) { if (show.join == '>') { next(S_RIP); synthSfx(SFX_TEAR, 1.4f, 0, 1.2f); synthSfx(SFX_CLANG, 1.1f, 0, .7f); } else if (show.join == '/') { show.join = 0; show.second = true; show.who[0] = show.who[1]; next(S_HELD); synthSfx(SFX_ICE, 1.2f, 0, .6f); synthSfx(SFX_BELL, .8f, 0, 1.2f); } else done = true; } break;
    case S_RIP: if (show.t > RIP_T) { next(S_LAST); synthSfx(SFX_SLAM, 1.3f, 0, .5f); synthSfx(SFX_CLANG, 1, 0, .5f); aberr = 1; } break;
    default: if (show.t > freeT(CRAFTS[show.who[1]])) done = true; }
    if (!done) return;
    const Craft& last = CRAFTS[show.join == '>' ? show.who[1] : show.who[0]]; show.on = false; if (!caster((int)(&last - CRAFTS), waveAt)) waveAt = show.at; waveT = 0; waveCol = last.col; shake = 1; fade = {1, 1, 1, .95f}; fadeTo = {0, 0, 0, 0}; fadeSpeed = 1.9f;
    burst(waveAt + V3{0, 1, 0}, 60, V4{last.col.x * 2, last.col.y * 2, last.col.z * 2, 0}, 6, 0, 3); burst(waveAt + V3{0, 1, 0}, 40, V4{last.col.x, last.col.y, last.col.z, .4f}, 4.5f, 1, 2.5f); synthSfx(SFX_SLAM, 1, 0, .8f);
    if (show.grand >= 0) w.startGrand(show.grand, show.var); }

// The camera of the first moment: nearly on the ground, looking up. It keeps the quarter turn it had, and Clare stays in the picture.
void Director::arcanaLook(Frame& f) {
    if (!show.on) lowK = std::max(0.f, lowK - LOW_OUT * STEP * (lowK * .8f + .2f)); if (lowK <= .001f) return; const float k = smoothIn(lowK), s = std::sin(f.camYaw), c = std::cos(f.camYaw); V3 at = show.at, me{w.p.x, 0, w.p.z}, d = me - at; const float side = d.x * c - d.z * s, near = d.x * s + d.z * c;   // where Clare is, seen from him: to the right, towards us
    const float tall = CRAFTS[std::max(0, show.who[0])].kind == K_MAD || show.second ? ON_LEGS : 0; const float back = LOW_NEAR + tall * 1.5f + std::max(0.f, near) + std::fabs(side) * .38f; V3 aim{at.x + c * side * .32f, LOW_AIM + tall * .55f + .06f * back, at.z - s * side * .32f}, eye{at.x + c * side * .42f + s * back, LOW_EYE, at.z - s * side * .42f + c * back};
    if (w.b.round > 0) eye.y += clamp((std::hypot(eye.x, eye.z) - w.b.round) * .9f, 0, OVER_WALL);   // from outside, it looks over the low wall, not at it
    const float j = std::sin(f.time * 77) * shake * .03f; aim.y += j; f.at = f.at + (aim - f.at) * k; f.eye = f.eye + (eye - f.eye) * k; f.eye.y = std::max(f.eye.y, LOW_EYE); f.fovY += (LOW_FOV - f.fovY) * k; f.post.focus = f.post.focus + (back - f.post.focus) * k; f.gauze = false;
    const Craft& w0 = CRAFTS[std::max(0, show.who[0])]; f.stars = std::max(f.stars, k); f.aurora = std::max(f.aurora, 1.5f * k); f.skyTop = f.skyTop + (w0.deep * .35f - f.skyTop) * (k * .8f); f.skyHor = f.skyHor + (w0.deep * 1.3f + w0.col * .06f - f.skyHor) * (k * .7f); }

// The same place for the camera, held by the story: `low X Z DISTANCE HEIGHT`. It glides from one thing to the next, and it never turns.
void Director::lensLook(Frame& f) {
    lens.k = clamp(lens.k + (lens.on ? LENS_IN : -LENS_OUT) * STEP, 0, 1); if (lens.k <= .001f) return; const float q = std::min(1.f, LENS_GLIDE * STEP), k = smoothIn(lens.k), s = std::sin(f.camYaw), c = std::cos(f.camYaw);
    lens.at = lens.at + (lens.to - lens.at) * q; lens.d += (lens.dTo - lens.d) * q; lens.h += (lens.hTo - lens.h) * q; const float jx = std::sin(f.time * 71) * shake * .05f, jy = std::sin(f.time * 87 + 1) * shake * .05f;
    const V3 at{lens.at.x + c * jx, lens.h + jy, lens.at.z - s * jx}, eye{lens.at.x + s * lens.d, LOW_EYE + (w.b.round > 0 ? clamp((std::hypot(lens.at.x + s * lens.d, lens.at.z + c * lens.d) - w.b.round + LENS_BANK) * LENS_OVER, 0, LENS_HIGH) : 0), lens.at.z + c * lens.d}; f.at = f.at + (at - f.at) * k; f.eye = f.eye + (eye - f.eye) * k; f.eye.y = std::max(f.eye.y, LOW_EYE); f.fovY += (LENS_FOV - f.fovY) * k; f.post.focus += (lens.d - f.post.focus) * k; f.gauze = false; if (setId != SET_LAB && setId != SET_HOOP) f.stars = std::max(f.stars, k); }

// A body comes down: its whole length in the snow, and both hands.
void Director::thud(const Actor& a) {
    const V3 p{a.x, 0, a.z}, fd{std::sin(a.yaw), 0, std::cos(a.yaw)}, sd{fd.z, 0, -fd.x}; if (real()) { synthSfx(SFX_LAND, .9f, 0, .7f); synthSfx(SFX_SHOE, .8f, 0, .5f); shake = std::max(shake, .35f); return; }   /* bare knees on a hospital floor: nothing flies */
    synthSfx(SFX_SLAM, 1.1f, 0, .62f); synthSfx(SFX_LAND, .7f, 0, .5f); shake = std::max(shake, 1.f);
    for (int i = -3; i <= 3; i++) { const V3 q = p + fd * (i * .30f); if (set.snow) gfxStampSnow(q, .24f, .9f, a.yaw, 1.2f); burst(q + V3{0, .12f, 0}, 12, {.9f, .95f, 1.2f, .3f}, 2.6f, 0, 2.4f); burst(q + V3{0, .2f, 0}, 5, {.8f, .85f, 1.0f, .4f}, 1.8f, 1, 2); }
    if (set.snow) for (int q = -1; q <= 1; q += 2) gfxStampSnow(p + fd * 1.15f + sd * (q * .42f), .26f, 1, a.yaw, 1.1f); }

// Their gesture, and what rises around them; then the ring over the ground.
void Director::arcanaBodies(Frame& f) {
    const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}; auto quad = [&](V3 c, V3 u, V3 v, int kind, V4 col, V4 par = {}) { Fx e; e.c = c; e.u = u; e.v = v; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); }; auto lit = [](V3 c, float a) { return V4{c.x * a, c.y * a, c.z * a, 0}; };
    if (waveT >= 0) { const float u = waveT / RING_T; if (u < 1) { const float R = .5f + RING_FAR * (1 - (1 - u) * (1 - u)); quad(waveAt + V3{0, .05f, 0}, {R, 0, 0}, {0, 0, R}, FX_RING, lit(waveCol, 2.2f * (1 - u)), {.10f, 0, 0, .10f}); quad(waveAt + V3{0, .9f, 0}, right * (3.2f * (1 - u)), {0, 3.2f * (1 - u), 0}, FX_GLOW, lit(waveCol, 2 * (1 - u))); f.lights.push_back({waveAt + V3{0, 1.2f, 0}, waveCol * (5 * (1 - u)), 14, 0, false}); } }
    const bool falling = w.grand && mode == M_PLAY && !w.slapT && !skipping(); if (!show.on && !falling) return;
    for (int q = 0; q < 2; q++) { int id = show.who[q]; if (falling && !show.on) { if (q) break; id = -1; if (w.grand == K_AMBLICO) break;   /* a light on him would tell which of the ten he is */ for (int i = 0; i < CRAFT_COUNT; i++) if (CRAFTS[i].kind == w.grand) id = i; } V3 p; if (id < 0 || !caster(id, p) || (show.on && show.join == '>' && q)) continue; const Craft& c = CRAFTS[id]; const bool free = !show.on || show.t > LOW_T * .62f; const float k = show.on ? smoothIn(show.t / LOW_T) : .7f;
        for (Sprite& s : f.sprites) { if (s.ghost > 0 || (s.sheet != c.sheet && !(c.sheet == SH_DOLLR && s.sheet == SH_DOLLB)) || (c.sheet != SH_DOLLR && std::hypot(s.pos.x - p.x, s.pos.z - p.z) > .6f)) continue;
            const SheetDef& S = SHEETS[s.sheet]; const char* clip = c.sheet == SH_CLARE ? "vow" : "cast"; for (int i = 0; i < S.nclips; i++) if (!strcmp(S.clips[i].name, clip)) { const int n = S.clips[i].count; s.anim = {(float)(S.clips[i].first + (c.sheet == SH_CLARE ? n - 1 : free ? n - 1 : 0)), 1, 1, 0}; s.loop = 1; } if (show.on) { const float r = std::sin(s.yaw - f.camYaw); s.yaw = f.camYaw + (r < 0 ? -THREE_QUARTERS : THREE_QUARTERS); } s.vel = {0, -5.f * k, 0}; s.loose = 2; s.flash = std::max(s.flash, .04f * k + .03f * std::sin((float)now * 30) * k); }
        const V3 away{-std::sin(f.camYaw) * .7f, 0, -std::cos(f.camYaw) * .7f}; const float R = 1.0f + .25f * std::sin((float)now * 9); quad(p + away + V3{0, 3.6f, 0}, right * (.9f * k * R), {0, 3.8f, 0}, FX_BEAM, lit(c.col, .55f * k), {2.2f, .35f, .5f, 0}); quad(p + V3{0, .04f, 0}, {1.5f * k, 0, 0}, {0, 0, 1.5f * k}, FX_RING, lit(c.col, 1.3f * k), {.10f, 12, 3, .25f}); quad(p + away + V3{0, 1.3f, 0}, right * 1.9f, {0, 1.9f, 0}, FX_GLOW, lit(c.col, .32f * k)); f.lights.push_back({p + V3{0, 1.6f, 0}, c.col * (3.2f * k), 9, .08f, false}); } }

// A page of the story: somebody looks at something, and nobody speaks. It comes nearer, hardly.
const float FLAME_BEAT = 8;   // pictures a second of the flame in the eyes of Amblico
const float THING_H = 540, THING_Y = 312;
void Director::pageUi(Frame& f) {
    if (page.cut) page.k = page.on ? 1 : 0; else page.k = clamp(page.k + (page.on ? PAGE_IN : -PAGE_OUT) * STEP, 0, 1); if (page.k <= 0) return; page.t += STEP;
    if (real() && !page.cut) { const float a = page.k * page.k * (3 - 2 * page.k), h = THING_H * (1 + PAGE_NEARER * std::min(page.t, 12.f)), wd = h * DRAWN_W / DRAWN_H, y = THING_Y - h * .5f; f.ui.push_back({0, 0, 1280, 720, 0, 0, 1, 1, {.02f, .022f, .026f, .88f * a}, 1, 0}); f.ui.push_back({640 - wd * .5f - 3, y - 3, wd + 6, h + 6, 0, 0, 1, 1, {.90f, .90f, .88f, .85f * a}, 6, 0}); f.ui.push_back({640 - wd * .5f, y, wd, h, 0, 0, 1, 1, {1, 1, 1, a}, 8, (float)gfxArcana(page.name.c_str())}); return; }   // a thing that one holds is seen whole, and the subtitle stands under it
    Arcana& A = f.arcana; A.in = page.k; A.k = 0; A.flash = 0; Panel& p = A.p[0]; p.art = gfxArcana(page.name.c_str()); if (page.name == "heir_c") { static const char* const ALIGHT[] = {"heir_c", "heir_d", "heir_e"}; int lit[3]; for (int i = 0; i < 3; i++) lit[i] = gfxArcana(ALIGHT[i]); const int beat = (int)(page.t * FLAME_BEAT); p.art = lit[(beat * 2 + beat / 5) % 3]; }   /* a flame does not keep still */ p.ice = page.cut || real() || late.on || page.name.compare(0, 5, "tomb_") == 0 ? -2 : -1;   /* no snow, no green eyes over it */ p.go = 0; p.n = 0; p.deep = {.03f, .035f, .10f}; p.col = {.10f, .30f, .22f};
    p.w = 1280 * (PAGE_WIDE + PAGE_NEARER * std::min(page.t, 12.f)); p.h = p.w * DRAWN_H / DRAWN_W; p.x = 640 - p.w * .5f; p.y = PAGE_TOP - (p.h - 1280.f * DRAWN_H / DRAWN_W) * .3f; p.hx = p.x + PAGE_GLOW_X * p.w; p.hy = p.y + PAGE_GLOW_Y * p.h;
    if (page.cut) { const float z = CUT_WIDE + CUT_NEARER * page.t, q = (float)now, n = CUT_SHAKE * std::exp(-page.t * 2.2f) + CUT_HAND; p.w = 1280 * z; p.h = p.w * DRAWN_H / DRAWN_W; p.x = 640 - p.w * .5f + n * (std::sin(q * 23) + .6f * std::sin(q * 41 + 1)); p.y = 360 - p.h * .5f + n * (std::sin(q * 27 + 2) + .5f * std::sin(q * 47)); } }   // held by somebody who is running

void Director::arcanaUi(Frame& f) {
    if (show.cmd < 0) return; const Cmd& c = cmds[show.cmd]; const int st0 = show.stage; const bool two = show.join == '+', broken = show.join == '>'; Arcana& A = f.arcana;
    if (st0 >= S_HELD) { const Craft& now0 = CRAFTS[st0 == S_LAST ? show.who[1] : show.who[0]]; const bool ice = icy(now0) && !two; const float len = st0 == S_HELD ? heldT(now0) : st0 == S_RIP ? RIP_T : st0 == S_FREE && broken ? BROKEN_T : two ? std::max(freeT(now0), freeT(CRAFTS[show.who[1]])) : freeT(now0); A.k = clamp(show.t / len, 0, 1); A.in = st0 == S_HELD ? clamp(show.t / .28f, 0, 1) : 1; const float size = two ? .86f : 1; const bool free = st0 != S_HELD; const int first = st0 == S_LAST ? show.who[1] : show.who[0];
        A.p[0] = panelOf(CRAFTS[first], free, A.k, two ? 352.f : 640.f, size, show.t); if (two) { A.p[1] = panelOf(CRAFTS[show.who[1]], free, A.k, 928.f, size, show.t); A.split = 1; } if (st0 == S_RIP) { A.p[0].go = 1; A.p[1] = panelOf(CRAFTS[show.who[1]], false, A.k, 640, 1, show.t); A.rip = clamp(show.t / (RIP_T * .8f), 0, 1); }
        A.flash = free && st0 != S_RIP ? std::max(clamp(1 - show.t / .14f, 0, 1), st0 == S_FREE && broken ? 0.f : clamp((A.k - .82f) / .18f, 0, 1)) : st0 == S_HELD ? clamp((A.k - .93f) / .07f, 0, 1) : 0; if (ice) A.flash = free ? clamp((A.k - .86f) / .14f, 0, 1) : 0; }   // she needs no build-up: it simply happens
    // its name, called out: letter by letter while it is held, then all at once
    std::string s = tr(c.en, c.fr); const size_t cut = s.find(" / "); if (cut != std::string::npos) s = st0 >= S_RIP || show.second ? s.substr(cut + 3) : s.substr(0, cut); if (st0 == S_LOW) return; if (st0 == S_RIP && show.t < RIP_T * .6f) return;
    const bool calling = st0 == S_HELD; const float t = st0 == S_RIP ? show.t - RIP_T * .6f : show.t, slam = calling || st0 == S_LOW ? 0 : clamp(1 - show.t / .16f, 0, 1); float size = 86; const float wide = text(f, 2, size, 0, 0, s, {0, 0, 0, 0}); if (wide > 1120) size *= 1120 / wide; size *= 1 + .6f * slam; const int n = calling || st0 == S_RIP ? std::max(0, (int)((t - (calling ? .30f : 0)) * 26)) : -1;
    const V3 col = CRAFTS[st0 >= S_RIP ? show.who[1] : show.who[0]].col; const bool red = CRAFTS[show.who[0]].kind == K_MAD; const float tx = red ? BUTTON_NAME : 640; if (red) size = std::min(size, 66 * (1 + .6f * slam)); f.ui.push_back({0, 720, 1280, -210, 0, 0, 1, 1, {.004f, .006f, .02f, red ? BUTTON_VEIL : .78f}, 5, 0});
    if (n < 0) { text(f, 2, size, tx, 668, s, {col.x, col.y, col.z, 1}, 1); text(f, 2, size, tx - 3, 664, s, {1, 1, 1, 1}, 1); } else { const float w0 = text(f, 2, size, 0, 0, s, {0, 0, 0, 0}); text(f, 2, size, tx - w0 * .5f, 664, s, {1, 1, 1, 1}, 0, n); } }
}  // namespace sol
