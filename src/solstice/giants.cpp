// giants.cpp — the two giants of the bridge (chapter 9), and their faces that laugh at the sides of the picture.
// They are puppets as tall as houses. They WALK: one step at a time, planted between two steps, so that one sees them come after her;
// the one on whose side a hand falls lifts her arm first, then throws herself over the rail. Picture and sound only: the hands are in sim.cpp.
#include "director.h"
#include "face_index.h"
#include "sprite_index.h"
#include "regions.h"
#include "../stage/synth.h"
#include <algorithm>
#include <cmath>
#include <cstring>
using namespace st;
namespace sol {
static const float FACE_MEDAL = 78, FACE_MIDDLE = 108;   // as in director.cpp
static float ease(float a, float b, float k) { return a + (b - a) * k; }
const float STRIDE = 1.35f, GOES = .12f, LANDS_AT = .72f;            // seconds a step lasts; when in it the foot leaves, and comes down
const float SIDE = 7.0f, AHEAD = 11.f, WAIST = -4.9f, TALL = 3.6f;   // how far beside the bridge, how far in front of Clare; how low their waist is; their size
const float RISE = .95f, SINK = .45f, ROCKS = .8f, LEANS = 1.7f, BENDS = 2.2f;   // a step: up, the weight that comes down, from side to side; over the rail when she strikes
const float HAND_T = 72, HAND_FALLS = 40, HAND_GONE = -26;           // ticks of a hand (sim.cpp): announced, coming down, lifted again
const float PEEP_T = 2.3f, PEEP_EVERY = 4.2f, PEEP_BOTH = 2.4f;      // a face at the side: how long it stays, how long before the other one, both when Clare is hurt
const float SLY_T = 3.4f, SLY_SHUT = 1.7f, SLY_LOOK = .95f;            // behind her hand: how long, how long she keeps her eyes shut, how long she then looks at Clare
const float DT = 1.f / HZ, DOLL_STAYS = 1.5f, DOLL_SCALE = .86f, DOLL_IN = 430, DOLL_W = 600, DOLL_H = 680, DOLL_LOW = 26, DOLL_Y = 192;   // the one who holds the doll: how long she stays once it is done; larger, and farther in; the drawing (tools/faces/poppet.py)
const float PIN_DROPS = 8, PIN_LIFTS = 1.6f, PIN_HIGH = 7;               // the needle: the last ticks, in which it falls; seconds before it is gone; from how high
const float PEEP_SCALE = .70f, PEEP_IN = 330, PEEP_Y = 26, PEEP_EASE = .14f;

void Director::giantsCome() {
    gfxNeedSheet(SH_GIANTR, "giantr"); gfxNeedSheet(SH_GIANTB, "giantb"); shake = unlit ? 0 : 1; peepNext = 0; peepAt = now + PEEP_BOTH + 1.2; for (Colossus& c : colossus) { c = Colossus(); c.z = c.from = c.to = w.p.z - AHEAD - 5; }
    laugh(0, PEEP_BOTH, unlit); laugh(1, PEEP_BOTH, unlit); }
void Director::laugh(int q, float secs, bool sly) {   // out loud, or with her eyes shut and a hand before her mouth
    const int k = q + (sly ? 2 : 0); Bust& b = peep[k]; const char* who = sly ? q ? "slyb" : "slyr" : q ? "dollb" : "dollr"; if (b.id < 0) { for (int i = 0; i < FACE_COUNT; i++) if (!strcmp(FACES[i].name, who)) b.id = i; if (b.id < 0) return; const std::string n = who; b.tex = gfxFace(who); b.back = gfxFace((n + "_b").c_str()); b.map = gfxFace((n + "_h").c_str()); for (int i = 0; i < FACES[b.id].n; i++) if (!strcmp(FACES[b.id].expr[i], "laugh")) b.expr = i; b.cell = b.was = b.expr * 3; }
    peepTill[k] = now + secs; peepTill[(k + 2) % 4] = std::min(peepTill[(k + 2) % 4], now); if (sly) b.turned = now; synthSfx(SFX_LAUGH, sly ? .42f : .8f, q ? .75f : -.75f, (q ? .84f : 1.f) * (sly ? 1.32f : 1)); }

// The doll of Clare. One of the twins leans in with it, grinning; then it is done, and she laughs. A red thread runs from the doll to Clare.
bool Director::dolled() const { return doll.off < doll.at && now < doll.at + PIN_WARN * DT + DOLL_STAYS && doll.at > 0; }
bool Director::laughs() const { return doll.in > doll.at; }
int Director::grinOf(int id) const { for (int i = 0; i < FACES[id].n; i++) if (!strcmp(FACES[id].expr[i], "grin")) return i; return 0; }
void Director::poppetEv(const Ev& e, V3 p) {
    if (e.k == EV_POPPET && !e.a) { if (!dolled()) return; doll.off = now; for (double& t : peepTill) t = std::min(t, now); synthSfx(SFX_CLANG, .9f, 0, .6f); synthSfx(SFX_HURT, .6f, 0, 1.7f); burst(p + V3{0, 1.1f, 0}, 22, {2.2f, .6f, .3f, 0}, 2.4f, 1, 2); return; }   // she has dropped it
    if (e.k == EV_POPPET) { doll.at = now; doll.kind = e.a & 3; doll.by = e.a >> 2; for (double& t : peepTill) t = std::min(t, now); laugh(doll.by, PIN_WARN * DT + DOLL_STAYS); if (pinsUsed < pins.size()) bark(cmds[pins[pinsUsed++]]); return; }
    doll.in = now; shake = std::max(shake, .5f); hitstop = 5; synthSfx(doll.kind == 1 ? SFX_CLANG : SFX_TEAR, 1, 0, doll.kind == 1 ? 2.3f : .6f); synthSfx(SFX_SHRIEK, 1, doll.by ? .3f : -.3f, doll.kind == 1 ? 1.f : .86f); synthSfx(SFX_LAUGH, .7f, doll.by ? .75f : -.75f, doll.by ? .84f : 1.f); burst(p + V3{0, 1, 0}, 26, {2.4f, .25f, .5f, 0}, 2.6f, 0, 2); }
void Director::poppetDraw(Frame& f) {
    if (mode != M_PLAY) return; auto flat = [&](V3 c, V3 u, V3 v, int kind, V4 col, V4 par) { Fx e; e.c = c; e.u = u; e.v = v; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); }; const V3 p{w.p.x, 0, w.p.z}; const float t = (float)now;
    if (w.pin) { const float k = clamp(1 - w.pinT / (float)PIN_WARN, 0, 1); for (int j = 0; j < 2; j++) { const float r = 2.1f - 1.45f * k - .22f * j; flat({p.x, .06f, p.z}, V3{std::cos(t * 1.3f + j), 0, std::sin(t * 1.3f + j)} * r, V3{-std::sin(t * 1.3f + j), 0, std::cos(t * 1.3f + j)} * r, FX_RING, V4{2.4f, .16f, .42f, 0} * (.35f + .65f * k), {.05f, 0, 0, 0}); }
        for (const SoftEnemy& e : B.e) if (e.on && e.pricks()) { const V3 a{e.x, 0, e.z}, d = a - p; const float L = std::max(.1f, std::hypot(d.x, d.z)); const V3 n{d.x / L, 0, d.z / L}; flat((a + p) * .5f + V3{0, .06f, 0}, V3{n.z, 0, -n.x} * .11f, n * (L * .5f), FX_LINE, V4{2.6f, .16f, .42f, .4f}, {1, std::floor(L * 2.2f), 0, 0}); f.lights.push_back({a + V3{0, 1.6f, 0}, V3{3.2f, .4f, .8f} * (.4f + k), 4.5f, 0, false}); } }
    const float since = (float)(now - doll.in); const bool down = w.p.pinned > 0; if (doll.kind == 1 && doll.in > 0 && (w.pin == 1 ? w.pinT < PIN_DROPS : down || since < PIN_LIFTS)) {   // a needle as tall as she is, through the hem of her coat
        const float y = w.pin ? PIN_HIGH * (w.pinT / (float)PIN_DROPS) : down ? 0 : PIN_HIGH * clamp(since - .9f, 0, 1); f.draws.push_back({thingMesh(TM_NEEDLE), translate({p.x + .34f, y, p.z + .16f}) * rotZ(-.16f) * scale({1.5f, 1.0f, 1.5f}), {1, 1, 1, 0}}); } }

void Director::giantsTick() {   // sixty times a second, with the story
    if (!giants) { for (int q = 0; q < 4; q++) peep[q].in = ease(peep[q].in, now < peepTill[q] && dolled() ? 1.f : 0.f, PEEP_EASE); return; }
    for (int q = 0; q < 2; q++) { Colossus& c = colossus[q]; const double u = now / STRIDE + q * .5; const int beat = (int)std::floor(u); const float k = (float)(u - beat);
        if (beat != c.beat) { c.beat = beat; c.from = c.z; c.to = std::min(c.z, w.p.z - AHEAD + w.p.vz * HZ * STRIDE * .5f); c.landed = false; }
        c.z = c.from + (c.to - c.from) * smooth(clamp((k - GOES) / (LANDS_AT - GOES), 0, 1));
        if (!c.landed && k >= LANDS_AT) { c.landed = true; if (unlit) continue; shake = std::max(shake, .34f); synthSfx(SFX_SLAM, .30f, q ? .5f : -.5f, .62f); for (int i = 0; i < 4; i++) burst({(q ? 1.f : -1.f) * 3.1f, .1f, w.p.z - 2.f - i * 2.4f}, 2, {.55f, .40f, .40f, 0}, 1.1f, 0, .7f); }
        const Haz* hand = nullptr; for (const Haz& h : w.h) if (h.on && h.kind == H_HAND && (h.x > .01f || (std::fabs(h.x) <= .01f && (h.from & 1))) == (q == 1) && (!hand || h.t < hand->t) && h.t > HAND_GONE) hand = &h;
        c.hand = hand ? (float)hand->t : 999; c.over = ease(c.over, hand && hand->t < HAND_FALLS ? 1.f : 0.f, .10f); }
    if (now >= peepAt && !dolled()) { const bool sly = unlit || peepNext % 4 < 2; laugh(peepNext % 2, sly ? SLY_T : PEEP_T, sly); peepNext++; peepAt = now + PEEP_EVERY; }
    for (int q = 0; q < 4; q++) { Bust& b = peep[q]; b.in = ease(b.in, now < peepTill[q] ? 1.f : 0.f, PEEP_EASE); } }

void Director::giantsDraw(Frame& f) {
    if (!giants || unlit) return;
    for (int q = 0; q < 2; q++) { const Colossus& c = colossus[q]; const float s1 = q ? 1.f : -1.f; const double u = now / STRIDE + q * .5; const float k = (float)(u - std::floor(u)), way = ((long)std::floor(u) & 1) ? 1.f : -1.f;
        const float up = std::sin(PI * clamp((k - GOES) / (LANDS_AT - GOES), 0, 1)), down = k > LANDS_AT ? std::sin(PI * clamp((k - LANDS_AT) / (1 - LANDS_AT), 0, 1)) : 0; const float tip = way * std::cos(PI * clamp(k, 0, 1));
        Sprite s; s.sheet = q ? SH_GIANTB : SH_GIANTR; s.scale = TALL; s.shadow = 0; s.glow = 1.6f; s.pos = {s1 * (SIDE - LEANS * c.over) + ROCKS * tip * .5f, WAIST + RISE * up - SINK * down - .6f * c.over, c.z + BENDS * c.over}; s.yaw = -s1 * (.16f + .22f * c.over);
        const char* clip = "walk"; float at = (float)(u * .5 - std::floor(u * .5)); if (c.hand < HAND_T + 1) { clip = "reach"; at = c.hand > HAND_FALLS ? .5f * smooth(1 - (c.hand - HAND_FALLS) / (HAND_T - HAND_FALLS)) : c.hand > 0 ? .5f + .5f * (1 - c.hand / HAND_FALLS) : 1 - .9f * smooth(c.hand / HAND_GONE); } else if (now < std::max(peepTill[q], peepTill[q + 2])) { clip = "giggle"; at = (float)(now * 1.35 + q * .4 - std::floor(now * 1.35 + q * .4)); }
        int first = 0, n = 1; for (int i = 0; i < SHEETS[s.sheet].nclips; i++) if (!strcmp(SHEETS[s.sheet].clips[i].name, clip)) { first = SHEETS[s.sheet].clips[i].first; n = SHEETS[s.sheet].clips[i].count; } s.anim = {(float)(first + std::min(n - 1, (int)(at * n))), 1, 1, 0}; s.loop = 0; f.sprites.push_back(s);
        f.lights.push_back({{s.pos.x * .72f, 3.6f, s.pos.z + 5}, q ? V3{3.6f, 1.9f, 1.8f} : V3{3.0f, 1.3f, 1.0f}, 13, .05f, false}); } }

// Their faces, large, leaning into the picture from both sides: high, where the bridge is narrow, so that they never hide a circle.
void Director::giantsLaugh(Frame& f) {
    for (int k = 0; k < 4; k++) { const int q = k % 2; const bool sly = k > 1; Bust& b = peep[k]; if (b.id < 0 || b.tex < 0 || b.in < .02f) continue; const FaceDef& F = FACES[b.id]; const float t = (float)now + q * .37f, ha = std::fabs(std::sin(t * 8.5f)); const float since = (float)(now - b.turned); const int cell = q == doll.by && dolled() && !sly && !laughs() ? grinOf(b.id) * 3 : sly ? (since > SLY_SHUT && since < SLY_SHUT + SLY_LOOK ? 0 : 2) : b.expr * 3 + (ha > .5f ? 1 : 0);
        Portrait P; P.sheet = b.tex; P.back = b.back; P.map = b.map; P.w = (float)F.w; P.h = (float)F.h; const bool holds = !sly && q == doll.by && dolled(); P.scale = (holds ? DOLL_SCALE : PEEP_SCALE) * (1 + .012f * ha); P.flip = q == 0; const float in = (holds ? DOLL_IN : PEEP_IN) * smooth(b.in); P.x = q ? 1280 - in : in - FACE_W * P.scale; P.y = (holds ? DOLL_Y : PEEP_Y) - (sly ? 5 : 9) * ha + 5 * std::sin(t * 1.7f);
        auto cut = [&](int n, float* o) { o[0] = (float)(FACE_W + (n % F.cols) * (FACE_PW + 2) + 1); o[1] = (float)((n / F.cols) * (FACE_PH + 2) + 1); }; cut(cell, P.now); cut(cell, P.was); P.mix = 1; P.patch[0] = FACE_PX; P.patch[1] = (float)F.py; P.patch[2] = FACE_PW; P.patch[3] = FACE_PH;
        P.medal = F.py + FACE_MEDAL; P.face = F.py + FACE_MIDDLE; P.sewn = std::min(1.f, b.in * 1.04f); P.lit = 1; P.talk = sly ? 0 : ha; P.phase = q * 7.3f; P.wind = 1.6f; P.breath = 1.4f; P.fade = 1; P.motes = 0;
        f.ui.push_back({0, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0}, 7, (float)f.portraits.size()}); f.portraits.push_back(P);
        if (holds) { const bool in1 = doll.in > doll.at; const std::string art = std::string("pin_") + (q ? "b_" : "r_") + (doll.kind == 2 ? (in1 ? "c" : "a") : in1 ? "b" : "a"); const float jab = in1 ? 9 * std::exp(-(float)(now - doll.in) * 7) * std::sin((float)now * 60) : 2.5f * std::sin((float)now * 3.1f), w1 = DOLL_W * P.scale, h1 = DOLL_H * P.scale;
            f.ui.push_back({P.x + jab, P.y + DOLL_LOW, w1, h1, q ? 0.f : 1.f, 0, q ? 1.f : 0.f, 1, {1, 1, 1, clamp(b.in * 1.3f, 0, 1)}, 8, (float)gfxArcana(art.c_str())}); } } }
}  // namespace sol
