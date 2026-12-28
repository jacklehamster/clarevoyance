// giants.cpp — the two giants of the bridge (chapter 8), and their faces that laugh at the sides of the picture.
// They are puppets as tall as houses. They WALK: one step at a time, planted between two steps, so that one sees them come after her;
// the one on whose side a hand falls lifts her arm first, then throws herself over the rail. Picture and sound only: the hands are in sim.cpp.
#include "director.h"
#include "face_index.h"
#include "sprite_index.h"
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
const float PEEP_SCALE = .70f, PEEP_IN = 330, PEEP_Y = 26, PEEP_EASE = .14f;

void Director::giantsCome() {
    gfxNeedSheet(SH_GIANTR, "giantr"); gfxNeedSheet(SH_GIANTB, "giantb"); shake = 1; peepNext = 0; peepAt = now + PEEP_BOTH + 1.2; for (Colossus& c : colossus) { c = Colossus(); c.z = c.from = c.to = w.p.z - AHEAD - 5; }
    laugh(0, PEEP_BOTH); laugh(1, PEEP_BOTH); }
void Director::laugh(int q, float secs) {
    Bust& b = peep[q]; const char* who = q ? "dollb" : "dollr"; if (b.id < 0) { for (int i = 0; i < FACE_COUNT; i++) if (!strcmp(FACES[i].name, who)) b.id = i; if (b.id < 0) return; const std::string n = who; b.tex = gfxFace(who); b.back = gfxFace((n + "_b").c_str()); b.map = gfxFace((n + "_h").c_str()); for (int i = 0; i < FACES[b.id].n; i++) if (!strcmp(FACES[b.id].expr[i], "laugh")) b.expr = i; b.cell = b.was = b.expr * 3; }
    peepTill[q] = now + secs; synthSfx(SFX_LAUGH, .8f, q ? .75f : -.75f, q ? .84f : 1.f); }

void Director::giantsTick() {   // sixty times a second, with the story
    if (!giants) { for (Bust& b : peep) b.in = ease(b.in, 0, PEEP_EASE); return; }
    for (int q = 0; q < 2; q++) { Colossus& c = colossus[q]; const double u = now / STRIDE + q * .5; const int beat = (int)std::floor(u); const float k = (float)(u - beat);
        if (beat != c.beat) { c.beat = beat; c.from = c.z; c.to = std::min(c.z, w.p.z - AHEAD + w.p.vz * HZ * STRIDE * .5f); c.landed = false; }
        c.z = c.from + (c.to - c.from) * smooth(clamp((k - GOES) / (LANDS_AT - GOES), 0, 1));
        if (!c.landed && k >= LANDS_AT) { c.landed = true; shake = std::max(shake, .34f); synthSfx(SFX_SLAM, .30f, q ? .5f : -.5f, .62f); for (int i = 0; i < 4; i++) burst({(q ? 1.f : -1.f) * 3.1f, .1f, w.p.z - 2.f - i * 2.4f}, 2, {.55f, .40f, .40f, 0}, 1.1f, 0, .7f); }
        const Haz* hand = nullptr; for (const Haz& h : w.h) if (h.on && h.kind == H_HAND && (h.x > .01f || (std::fabs(h.x) <= .01f && (h.from & 1))) == (q == 1) && (!hand || h.t < hand->t) && h.t > HAND_GONE) hand = &h;
        c.hand = hand ? (float)hand->t : 999; c.over = ease(c.over, hand && hand->t < HAND_FALLS ? 1.f : 0.f, .10f); }
    if (now >= peepAt) { laugh(peepNext, PEEP_T); peepNext ^= 1; peepAt = now + PEEP_EVERY; }
    for (int q = 0; q < 2; q++) { Bust& b = peep[q]; b.in = ease(b.in, now < peepTill[q] ? 1.f : 0.f, PEEP_EASE); } }

void Director::giantsDraw(Frame& f) {
    if (!giants) return;
    for (int q = 0; q < 2; q++) { const Colossus& c = colossus[q]; const float s1 = q ? 1.f : -1.f; const double u = now / STRIDE + q * .5; const float k = (float)(u - std::floor(u)), way = ((long)std::floor(u) & 1) ? 1.f : -1.f;
        const float up = std::sin(PI * clamp((k - GOES) / (LANDS_AT - GOES), 0, 1)), down = k > LANDS_AT ? std::sin(PI * clamp((k - LANDS_AT) / (1 - LANDS_AT), 0, 1)) : 0; const float tip = way * std::cos(PI * clamp(k, 0, 1));
        Sprite s; s.sheet = q ? SH_GIANTB : SH_GIANTR; s.scale = TALL; s.shadow = 0; s.glow = 1.6f; s.pos = {s1 * (SIDE - LEANS * c.over) + ROCKS * tip * .5f, WAIST + RISE * up - SINK * down - .6f * c.over, c.z + BENDS * c.over}; s.yaw = -s1 * (.16f + .22f * c.over);
        const char* clip = "walk"; float at = (float)(u * .5 - std::floor(u * .5)); if (c.hand < HAND_T + 1) { clip = "reach"; at = c.hand > HAND_FALLS ? .5f * smooth(1 - (c.hand - HAND_FALLS) / (HAND_T - HAND_FALLS)) : c.hand > 0 ? .5f + .5f * (1 - c.hand / HAND_FALLS) : 1 - .9f * smooth(c.hand / HAND_GONE); } else if (now < peepTill[q]) { clip = "giggle"; at = (float)(now * 1.35 + q * .4 - std::floor(now * 1.35 + q * .4)); }
        int first = 0, n = 1; for (int i = 0; i < SHEETS[s.sheet].nclips; i++) if (!strcmp(SHEETS[s.sheet].clips[i].name, clip)) { first = SHEETS[s.sheet].clips[i].first; n = SHEETS[s.sheet].clips[i].count; } s.anim = {(float)(first + std::min(n - 1, (int)(at * n))), 1, 1, 0}; s.loop = 0; f.sprites.push_back(s);
        f.lights.push_back({{s.pos.x * .72f, 3.6f, s.pos.z + 5}, q ? V3{3.6f, 1.9f, 1.8f} : V3{3.0f, 1.3f, 1.0f}, 13, .05f, false}); } }

// Their faces, large, leaning into the picture from both sides: high, where the bridge is narrow, so that they never hide a circle.
void Director::giantsLaugh(Frame& f) {
    for (int q = 0; q < 2; q++) { Bust& b = peep[q]; if (b.id < 0 || b.tex < 0 || b.in < .02f) continue; const FaceDef& F = FACES[b.id]; const float t = (float)now + q * .37f, ha = std::fabs(std::sin(t * 8.5f)); const int cell = b.expr * 3 + (ha > .5f ? 1 : 0);
        Portrait P; P.sheet = b.tex; P.back = b.back; P.map = b.map; P.w = (float)F.w; P.h = (float)F.h; P.scale = PEEP_SCALE * (1 + .012f * ha); P.flip = q == 0; const float in = PEEP_IN * smooth(b.in); P.x = q ? 1280 - in : in - FACE_W * P.scale; P.y = PEEP_Y - 9 * ha + 5 * std::sin(t * 1.7f);
        auto cut = [&](int n, float* o) { o[0] = (float)(FACE_W + (n % F.cols) * (FACE_PW + 2) + 1); o[1] = (float)((n / F.cols) * (FACE_PH + 2) + 1); }; cut(cell, P.now); cut(cell, P.was); P.mix = 1; P.patch[0] = FACE_PX; P.patch[1] = (float)F.py; P.patch[2] = FACE_PW; P.patch[3] = FACE_PH;
        P.medal = F.py + FACE_MEDAL; P.face = F.py + FACE_MIDDLE; P.sewn = std::min(1.f, b.in * 1.04f); P.lit = 1; P.talk = ha; P.phase = q * 7.3f; P.wind = 1.6f; P.breath = 1.4f; P.fade = 1; P.motes = 0;
        f.ui.push_back({0, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0}, 7, (float)f.portraits.size()}); f.portraits.push_back(P); } }
}  // namespace sol
