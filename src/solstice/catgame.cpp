// catgame.cpp — THE GAME OF THE CAT, as it is staged (the user's idea; the rules are in catspell.cpp; docs/specs/the-cat.md).
// Whoever finished with Mochi beside her finds, the next time, a small door in the dungeon of chapter 0 (`belldoor`, only if `bell`), and behind it the cat and a bell on a blue thread. {strike} takes the bell
// (`takesbell`), and from there the player IS the cat, and Clare walks and fights by herself. No text explains it.
//   he cannot hear what she thinks, he sees no ghost, and nobody gives him advice (`catDeaf`)      she waits for him when he dawdles, for a while
//   NINE LIVES for the whole game (var `catlost` counts those that are gone), never given back; each time Clare refuses a future, it costs him one as well
//   his progress is kept apart (`his` names the files), so the player's own place in the ordinary game is never touched
// Commands: takesbell | finger VAR SECS (does he make it rain fire within that time?) | skip NAME … label NAME (goes straight there) | catends (his game is over: the title)
#include "../stage/build.h"
#include "../stage/synth.h"
#include "director.h"
#include "sprite_index.h"
#include "waits.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
namespace sol {
using namespace st;
namespace {
float ease(float a, float b, float k) { return a + (b - a) * k; }
const int   NINE = 9, HER_JAM = 5 * HZ;                              // his lives; so long with nothing done, and she walks round whatever it is
const float WAITS = 6.2f, COMES = 3.4f, WAITS_T = 8, KEEPS = 2.6f, BIG = 1.1f, LEAN = .30f, TURNS_K = .16f, STAYS = 1.4f;   // she stops when he is so far behind, until he is so near, for so many seconds; in a scene he stays so near her; his size; how far the camera leans to him; how fast a head turns; after the finger, the time to see it
const float DT = 1.f / HZ, TWINKLE = 16, SKY = 9.5f, FIRE_T = 38, RING_T = .32f, PUSHED = 3.0f;
const float DOOR_X = .55f, DOOR_Z = -.75f, DOOR_W = .40f, DOOR_H = .62f, BELL_Y = .62f, THREAD_Y = 2.6f;
const float LIES = 1.0f, KNEELS = 2.1f, UNDONE = 3.4f, RINGS = 5.0f, DARK = 6.2f, SAYS = 7.4f, ASKS = 9.2f, NEAR = 4.2f;   // the end of his ninth life, in seconds
const V4 GREEN{.7f, 2.3f, 1.7f, 0};
int bellMesh() { static int M = -1; if (M >= 0) return M; Builder b; const Mat g{hex(0xd8a850), M_WOOD, .22f, 0, 0}, d{hex(0x8a6428), M_WOOD, .06f, 0, 0}; b.tube({0, -.02f, 0}, {0, .07f, 0}, .085f, .062f, 16, g); b.tube({0, .07f, 0}, {0, .115f, 0}, .062f, .022f, 16, g); b.tube({0, -.035f, 0}, {0, -.015f, 0}, .092f, .090f, 16, d); b.ball({0, -.045f, 0}, {.020f, .020f, .020f}, 7, d); b.tube({0, .11f, 0}, {0, .15f, 0}, .012f, .012f, 6, d); return M = gfxMesh(b.v, b.i); }
int threadMesh() { static int M = -1; if (M >= 0) return M; Builder b; b.tube({0, .14f, 0}, {0, THREAD_Y, 0}, .007f, .007f, 5, {hex(0x4aa0f0), M_GLOW, .8f, 0, 0}, false); return M = gfxMesh(b.v, b.i); }
int doorMesh() { static int M = -1; if (M >= 0) return M; Builder b; const Mat w{hex(0x7a5638), M_WOOD, 0, 0, 0}, l{hex(0xffc880), M_GLOW, 1.5f, 0, 0}, s{hex(0x5a5a70), M_STONE, 0, 0, 0}; b.box({0, DOOR_H * .5f, -.10f}, {DOOR_W, DOOR_H * .5f, .015f}, l); for (int q = -1; q <= 1; q += 2) b.box({q * (DOOR_W + .06f), DOOR_H * .5f, 0}, {.07f, DOOR_H * .5f + .02f, .12f}, w); b.box({0, DOOR_H + .05f, 0}, {DOOR_W + .13f, .06f, .12f}, w);
    for (int k = 0; k < 9; k++) { const float x = -1.0f + k * .25f; b.box({x, DOOR_H + .30f + .05f * (k % 3), -.05f}, {.13f, .17f, .10f}, s, 0, 0, .04f * (k % 4 - 1)); if (std::fabs(x) > DOOR_W + .14f) for (int j = 0; j < 3; j++) b.box({x, .10f + j * .23f, -.05f}, {.13f, .11f, .10f}, s, .06f * ((k + j) % 3 - 1)); } return M = gfxMesh(b.v, b.i); }
int leafMesh() { static int M = -1; if (M >= 0) return M; Builder b; const Mat w{hex(0x8a6040), M_WOOD, .02f, 0, 0}; b.box({DOOR_W * .5f, DOOR_H * .5f, 0}, {DOOR_W * .97f * .5f, DOOR_H * .5f, .022f}, w); b.ball({DOOR_W * .84f, DOOR_H * .5f, .035f}, {.022f, .022f, .022f}, 7, {hex(0x4aa0f0), M_GLOW, .7f, 0, 0}); return M = gfxMesh(b.v, b.i); }
}  // namespace

bool Director::hisGame() const { return var("iscat") > 0; }
bool Director::alone() const { return bot || w.cat.on; }
std::string Director::his(const char* what) const { return hisGame() ? std::string("cat.") + what : what; }
bool Director::catDeaf(const Cmd& c) const {
    static const char* const OPS[] = {"think", "hint", "hintrisk", "hint2", "hintslip", "hinthp", "tag", "gate", "meter"}; for (const char* s : OPS) if (c.op == s) return true;
    if (c.a.empty() || var("hisvoice")) return false; static const char* const HIM[] = {"say", "bark", "actor", "size", "beside", "move", "unseen", "gone", "pose", "barkhp"}; const size_t at = c.op == "barkhp" ? 1 : 0; for (const char* s : HIM) if (c.op == s && c.a.size() > at && c.a[at] == "mochi") return true; return false; }   // he is there already, and he never says a word to her

// The player's own place in the ordinary game is put aside as it is, and comes back as it was.
void Director::catBegins() { kept[0] = memory(); kept[1] = bookmark(); for (const char* v : {"catlost", "hisvoice", "patrol"}) vars.erase(v); vars["iscat"] = 1; }
void Director::catLeaves() { if (!hisGame()) return; remember(kept[0]); bookmark(kept[1]); w.cat = CatMe(); ninth = Ninth(); }
void Director::catResumes(const std::string& memory_, const std::string& mark_) { kept[0] = memory(); kept[1] = bookmark(); remember(memory_); bookmark(mark_); if (!hisGame()) { remember(kept[0]); bookmark(kept[1]); } }

int Director::catCmd(const Cmd& c) {   // 0: not one of mine; 1: done; -1: done, and the story stops there
    if (c.op == "label") return 1;
    if (c.op == "skip") { for (size_t i = pc; i < cmds.size(); i++) if (cmds[i].op == "label" && cmds[i].a[0] == c.a[0]) { pc = i; return 1; } fprintf(stderr, "story: no label '%s'\n", c.a[0].c_str()); return 1; }
    if (c.op == "takesbell") { catBegins(); const Actor* m = actor("cat0"); catJoins(); if (m) { w.cat.x = m->x; w.cat.z = m->z; w.cat.yaw = m->yaw; } actors.erase(std::remove_if(actors.begin(), actors.end(), [](const Actor& a) { return a.name == "cat0" || a.name == "belldoor"; }), actors.end()); bellTaken = now; synthSfx(SFX_BELL, .9f, 0, 2.2f); unsay(); thinkT = 0; if (bot) printf("CAT takes the bell\n"); return 1; }
    if (c.op == "finger") { finger = c.a[0]; enterWait(W_TIME, (float)atof(c.a[1].c_str())); w.ally = 1; return -1; }
    if (c.op == "catends") { if (bot) { printf("CAT home, %d of his lives left\n", NINE - var("catlost")); finished = true; } vars["bell"] = 1; catLeaves(); title(); return -1; }
    return 0; }

void Director::catJoins() { w.cat = CatMe(); w.cat.on = 1; w.cat.yaw = w.p.yaw; catBeside(w); gfxNeedSheet(SH_CAT, "cat"); w.sightOk = 0; w.p.meter = 0; for (float& a : looks_) a = 0; waited_ = 0; herJam = 0; }
void Director::catLoses(const char* why) { const int gone = ++vars["catlost"]; if (bot) printf("CAT loses a life (%s), %d left\n", why, NINE - gone); if (gone < NINE) return; ninth = Ninth(); ninth.on = true; note("ninth"); synthMusic(TUNE_NONE); synthMood(0, 0); w.cat.vx = w.cat.vz = 0; hintT = barkT = thinkT = 0; bossEn.clear(); }

// One tick, before anything else of the game. True: the world waits.
bool Director::catFirst(const Keys& k) {
    if (!hisGame()) return false; w.paws = Input(); if (!w.cat.on) catJoins(); w.sightOk = 0;
    if (ninth.on) {   // his ninth life
        const float was = ninth.t; ninth.t += DT; auto at = [&](float t) { return was < t && ninth.t >= t; }; w.cat.st = CAT_HURT; const float dx = w.cat.x - w.p.x, dz = w.cat.z - w.p.z; w.p.vx = w.p.vz = 0; w.p.st = P_FREE;
        if (ninth.t > LIES) w.p.yaw += std::remainder(std::atan2(dx, dz) - w.p.yaw, 2 * PI) * .06f; if (at(LIES)) { synthSfx(SFX_HEART, .7f); for (Enemy& e : w.e) e.on = 0; for (Haz& h : w.h) h.on = 0; for (Bomb& b : w.o) b.on = 0; for (Shot& q : w.s) q.on = 0; } if (at(KNEELS)) { stance = "kneel"; stanceAt = now; } if (at(UNDONE)) synthSfx(SFX_SEW, .5f, 0, .7f); if (at(RINGS)) synthSfx(SFX_BELL, .6f, 0, 2.2f);
        if (ninth.t > ASKS && (k.ok || (bot && ninth.t > ASKS + 1))) { if (bot) { printf("CAT ninth\n"); finished = true; } catLeaves(); title(); } return true; }
    if (!w.ally && w.cat.st == CAT_FREE) {   // in a scene he stays near her, and sits
        const float s = std::sin(w.p.yaw), c = std::cos(w.p.yaw), home_ = 1.35f; const Actor* old = var("hisvoice") == 1 ? actor("c1") : nullptr; const float gx = old ? old->x + home_ : w.p.x - s * .3f + c * 1.0f, gz = old ? old->z - .1f : w.p.z - c * .3f - s * 1.0f, dx = gx - w.cat.x, dz = gz - w.cat.z, d = std::hypot(dx, dz); if (d > (old || var("hisvoice") ? .6f : KEEPS)) comes_ = true; if (d < .4f) comes_ = false; if (comes_) { w.paws.mx = dx / d; w.paws.mz = dz / d; } else if (old) w.cat.yaw = std::atan2(old->x - w.cat.x, old->z - w.cat.z); } else comes_ = false;
    if (waitFor != W_TIME) finger.clear(); return false; }

// What the player does goes to him; from here on `k` is hers.
void Director::catDrives(Keys& k) { if (!w.cat.on) return; if (w.ally) { w.paws = bot ? catPlay(w) : k.in; if (bot && !finger.empty() && var("fires")) w.paws.strike = true; if (waitFor == W_EXPLORE || waitFor == W_GAME || waitFor == W_FIGHT) k.ok = false; } k.in = Input(); }
Input Director::herFight() {
    if (stared()) return Input(); Input in = clareAlone(w, vis); int left = 0; for (const Enemy& e : w.e) if (e.on) left += e.hp;
    if (std::hypot(w.p.x - jamAt.x, w.p.z - jamAt.z) > 1.2f || left != jamLives) { jamAt = {w.p.x, 0, w.p.z}; jamLives = left; herJam = 0; } else if (++herJam > HER_JAM && herJam % (2 * HZ) < HZ) { Input j; j.mx = w.p.x > 0 ? -1.f : 1.f; j.mz = herJam / (2 * HZ) & 1 ? .8f : -.8f; j.dash = herJam % 10 == 0; return j; }
    return in; }
void Director::catWaits(Input& in) {   // she looks round for him
    if (!w.cat.on || w.chase || w.foes() || (waitFor != W_EXPLORE && waitFor != W_REACH && waitFor != W_NEAR) || doomFor > 0) { waited_ = 0; return; } const float d = std::hypot(w.cat.x - w.p.x, w.cat.z - w.p.z);
    if (d < COMES) { waited_ = 0; return; } if (d > WAITS && waited_ <= 0) waited_ = DT; if (waited_ <= 0 || (waited_ += DT) > WAITS_T || w.p.st != P_FREE || w.p.stone) return; in = Input(); }

void Director::catEv(const Ev& e, V3 p) {
    const float pan = clamp((e.x - w.p.x) / 9, -1, 1); switch (e.a) {
        case CE_LEAPS: synthSfx(SFX_DASH, .45f, pan, 1.6f); break; case CE_SLIPS: synthSfx(SFX_SLIP, .7f, pan, 1.5f); break;
        case CE_FIRE: synthSfx(SFX_FLAME, .35f, pan, 1.8f); if (!finger.empty()) { vars[finger] = 1; finger.clear(); waitT = std::min(waitT, STAYS); } break;
        case CE_PUSH: pushedAt = now; synthSfx(SFX_LAND, .9f, pan, .6f); synthSfx(SFX_EVADE, .5f, pan, .6f); shake = std::max(shake, .3f); burst(p + V3{0, .15f, 0}, 26, {.7f, .85f, 1.0f, .5f}, 3.4f, 1, 1.0f); break;
        case CE_HURT: synthSfx(SFX_HURT, .8f, pan, 1.9f); shake = std::max(shake, .5f); burst(p + V3{0, .4f, 0}, 22, {2.0f, .6f, .5f, 0}, 2.4f, 0, 2.4f); catLoses("struck"); break;
        case CE_LOOKS: synthSfx(SFX_CLANG, .16f, pan, .5f); break; case CE_HUNTED: synthSfx(SFX_WIND, .8f, pan, .7f); if (bot) printf("CAT is hunted\n"); break; default: break; } }

V3 Director::catLook(V3 want) const { return !w.cat.on || ninth.on || !w.ally || camMode ? want : V3{ease(want.x, w.cat.x, LEAN), want.y, ease(want.z, w.cat.z, LEAN)}; }
// How far this one has turned to look at him.
float Director::eyes(int i, float yaw) { float& a = looks_[i]; a += ((eyesOn(w, w.e[i]) ? 1.f : 0.f) - a) * TURNS_K; return a < .02f ? yaw : yaw + std::remainder(std::atan2(w.cat.x - w.e[i].x, w.cat.z - w.e[i].z) - yaw, 2 * PI) * a; }

void Director::catDraw(Frame& f) {
    const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}; const V4 white{1, 1, 1, 0}; auto quad = [&](V3 c, float sx, float sy, int kind, V4 col) { Fx e; e.c = c; e.u = right * sx; e.v = V3{0, sy, 0}; e.kind = kind; e.col = col; f.fx.push_back(e); };
    auto bell = [&](V3 at, float swing) { f.draws.push_back({bellMesh(), translate(at) * rotY(f.camYaw) * rotZ(swing), white}); };
    if (const Actor* d = actor("belldoor")) {   // low in a wall, ajar, with a little light; and the bell hangs before it
        const M4 at = translate({d->x + DOOR_X, 0, d->z + DOOR_Z}) * rotY(d->yaw); f.draws.push_back({doorMesh(), at, white}); f.draws.push_back({leafMesh(), at * translate({-DOOR_W, 0, .02f}) * rotY(-1.05f), white}); const float s = .06f * std::sin((float)now * 1.7f); const V3 b{d->x, BELL_Y, d->z}; bell(b, s); f.draws.push_back({threadMesh(), translate(b) * rotY(f.camYaw) * rotZ(s * .3f), white});
        f.lights.push_back({{d->x + DOOR_X * .7f, .55f, d->z + DOOR_Z * .3f}, V3{2.0f, 1.15f, .5f}, 3.4f, .05f, false}); quad({b.x, b.y + .02f, b.z}, .26f, .26f, FX_GLOW, V4{1.6f, 1.1f, .45f, 0} * (.35f + .2f * std::sin((float)now * 2.3f))); }
    if (!w.cat.on || stance == "away" || late.on) return; const CatMe& c = w.cat; const float over_ = over(c.x, c.z); Sprite s; s.sheet = SH_CAT; s.pos = {c.x, over_ + c.height(), c.z}; s.yaw = c.yaw; s.scale = SHEETS[SH_CAT].scale * BIG; const bool runs = std::hypot(c.vx, c.vz) * HZ > .6f; const char* clip = c.st == CAT_HURT ? "hurt" : c.st == CAT_CASTS ? "windup" : c.st == CAT_LEAP || runs ? "run" : "idle";
    s.anim = clipAnim(SH_CAT, clip, now, c.st == CAT_CASTS ? .5f : c.st == CAT_LEAP ? .3f : (float)now, c.st == CAT_LEAP || c.st == CAT_CASTS ? -9 : runs ? 12 : 5, &s.loop); if (c.inv > 0 && !ninth.on && (c.inv / 5) % 2) s.tint.w = .45f; s.flash = c.st == CAT_HURT && c.t < 8 && !ninth.on ? .8f : 0; if (ninth.on) { s.tint.w = clamp(1 - (ninth.t - UNDONE) / 1.4f, 0, 1); s.shadow = s.tint.w; } if (s.tint.w > .02f) f.sprites.push_back(s);
    if (c.st == CAT_CASTS) { const float t0 = std::min(1.f, c.t / TWINKLE + .35f); for (int q = -1; q <= 1; q += 2) { const float tw = std::pow(std::fabs(std::sin(t0 * 5.2f + (q > 0 ? .9f : 0))), 4.f); const V3 at{c.x + std::sin(c.yaw) * .34f + std::cos(c.yaw) * .10f * q, over_ + .62f, c.z + std::cos(c.yaw) * .34f - std::sin(c.yaw) * .10f * q}; quad(at, .18f * tw, .18f * tw, FX_GLOW, GREEN * tw); quad(at, .02f, .38f * tw, FX_GLOW, GREEN * tw); quad(at, .38f * tw, .02f, FX_GLOW, GREEN * tw); } }
    const float r = (float)(now - pushedAt) / RING_T; if (r >= 0 && r < 1) { Fx e; const float R = PUSHED * (.25f + .75f * r); e.c = {c.x, over_ + .05f, c.z}; e.u = {R, 0, 0}; e.v = {0, 0, R}; e.kind = FX_RING; e.col = V4{.8f, .95f, 1.1f, 0} * (1 - r); e.par = {.10f, 0, 0, 0}; f.fx.push_back(e); }
    for (const Haz& h : w.h) if (h.on && h.from == FROM_CAT && h.kind == H_FIRE && h.t > 0) {   // out of the sky, a little aslant
        const float u = 1 - h.t / FIRE_T, y = SKY * (1 - u * u); for (int j = 0; j < 7; j++) { const float b = j * .34f; quad({h.x + (y + b) * .16f, over_ + y + b, h.z}, .34f - .035f * j, .46f - .04f * j, FX_GLOW, V4{2.8f - .2f * j, 1.25f - .12f * j, .35f, 0} * (1 - j * .11f)); } f.lights.push_back({{h.x, std::max(.6f, y), h.z}, V3{2.6f, 1.1f, .35f} * (.3f + u), 4.5f, 0, false}); }
    if (ninth.on && ninth.t > UNDONE + .8f) bell({c.x, .10f, c.z}, 1.35f + (ninth.t > RINGS ? .25f * std::exp(-(ninth.t - RINGS) * 2) * std::sin((ninth.t - RINGS) * 21) : 0)); }

void Director::ninthLook(Frame& f) {
    if (!ninth.on) return; const float k = smooth(clamp(ninth.t / 2.6f, 0, 1)); const V3 mid{(w.p.x + w.cat.x * 2) / 3, .45f, (w.p.z + w.cat.z * 2) / 3}; const float far_ = NEAR + .5f * std::hypot(w.p.x - w.cat.x, w.p.z - w.cat.z), s = std::sin(f.camYaw), c = std::cos(f.camYaw); const V3 eye{mid.x + s * far_, 1.05f, mid.z + c * far_};
    f.at = lerp(f.at, mid, k); f.eye = lerp(f.eye, eye, k); f.post.focus = far_; f.dread = std::max(f.dread, clamp(ninth.t * .4f, 0, 1)); f.pool = 3.2f; f.gauze = false;
    f.sprites.erase(std::remove_if(f.sprites.begin(), f.sprites.end(), [&](const Sprite& q) { return ninth.t > LIES && q.sheet != SH_CAT && q.sheet != SH_CLARE && q.sheet != SH_SHEATH && q.sheet != SH_BARE; }), f.sprites.end()); }

bool Director::catUi(Frame& f, float hud) {   // his nine lives, and his three keys: nothing else. True: hers are not shown
    const V4 PALE{.95f, .94f, .90f, 1}, DIM{.62f, .68f, .82f, 1}; auto A = [](V4 c, float a) { c.w *= clamp(a, 0, 1); return c; }; auto rect = [&](float x, float y, float w1, float h, V4 c, float kind = 1, float par = 0) { f.ui.push_back({x, y, w1, h, 0, 0, 1, 1, c, kind, par}); };
    if (ninth.on) { const float t = ninth.t; rect(0, 0, 1280, 720, {0, 0, 0, clamp((t - DARK) * .9f, 0, 1)}); text(f, 1, 38, 640, 350, tr("She will never know.", "Elle ne le saura jamais."), A(PALE, (t - SAYS) * 1.2f), 1); text(f, 0, 22, 640, 650, tr("{strike} - Main menu", "{strike} - Menu principal"), A(DIM, (t - ASKS) * 2), 1); return true; }
    if (!w.cat.on) return false; if (hud < .05f || !w.ally) return true; const int left = NINE - var("catlost"); const float in = clamp((float)(now - bellTaken) * .5f, 0, 1); hud *= in;
    const float L = 38 + NINE * 25; rect(24, 645, L + 258, 40, {.008f, .014f, .045f, .62f * hud}, 6); for (int i = 0; i < NINE; i++) { const bool full = i < left; const float x = 36 + i * 25, k = left == 1 ? .7f + .3f * std::sin((float)now * 8) : 1; rect(x, 656, 18, 18, {.01f, .015f, .05f, .75f * hud}, 4); rect(x + 2, 658, 14, 14, full ? V4{.40f * k, .92f * k, .74f * k, hud} : V4{.35f, .38f, .52f, .7f * hud}, 4, full ? 0.f : .22f); }
    float kx = L + 12; auto key = [&](bool ready, const char* k, const std::string& what, V4 col) { const float a = ready ? hud : .38f * hud, w1 = text(f, 0, 15, 0, 0, tr(k, k), {0, 0, 0, 0}) + 14; rect(kx, 654, w1, 22, {.012f, .020f, .065f, .85f * hud}, 6); rect(kx + 1, 655, w1 - 2, 20, A(col, a), 6, 1.2f); text(f, 0, 15, kx + 7, 670, tr(k, k), A(PALE, a)); kx += w1 + 7; kx += text(f, 0, 17, kx, 671, what, A(col, a)) + 14; };
    key(w.cat.fire <= 0, "{strike}", tr("fire", "feu"), {1, .74f, .36f, 1}); key(w.cat.push <= 0, "{bomb}", tr("push", "souffle"), {.95f, .94f, .90f, 1}); key(w.cat.rest <= 0, "{dash}", tr("leap", "bond"), {.55f, .85f, 1, 1}); return true; }
}  // namespace sol
