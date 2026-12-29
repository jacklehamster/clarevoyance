// dragon.cpp — the dragon of the Captain, and the chain between them (the user's idea), as they are shown.
//
// The dragon is a prisoner: enormous, thin, a collar too tight for it. Nobody strikes it, and it never looks for Clare: what
// it does in the fight is the World's (captain() in sim.cpp: the swing, the sweep of the chain, the line of fire). Here it only
// flies: its head goes where it must, and the rest of the body follows it link by link.
//   dragon at X Y Z              it is there, in the air
//   dragon to X Y Z SECONDS      it goes there                 dragon round X Y Z R     it turns round that place
//   dragon looks NAME | X Z | off   its head turns to somebody
//   dragon fire X Z SECONDS      it spits fire there           dragon roar
//   dragon chain captain | X Z | cut | none    who holds the other end; a peg; cut: a length of it still hangs from its neck
//   dragon carries NAME          somebody hangs from what is left of its chain
//   dragon far X Y Z             tiny, a long way off, free (it crosses that sky slowly)            dragon off
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include "director.h"
#include "regions.h"
#include "sprite_index.h"
using namespace st;
namespace sol {
namespace {
const float DT = 1.f / HZ, LINK = .56f, NECK_R = .25f, CHEST_R = .47f, HEAD_K = 1.12f;           // a length of its body; how thick the neck and the chest are; its head
const float ROUND_V = .52f, ROUND_FLAT = .42f, FOLLOWS = 2.6f, FARTHEST = 11;                   // how fast it turns round the square (radians a second), how flat that round is; how eagerly it goes where it must (and m/s at most)
const float FLAP_CALM = 4.6f, FLAP_HARD = 8.5f, WAVE = .17f, LIFT_OVER = 3.4f, LEADS = 1.3f;     // its wings; how much its body waves; how high above the Captain it is when it carries him, how far ahead
const float CHAIN_LINK = .30f, CHAIN_SLACK = 1.05f, STUB = 2.3f; const int LINKS_MOST = 46;       // one link; the slack; what is left at its neck
const float FAR_V = 3.2f, FAR_SIZE = 1.5f, SPIT_T = .9f; const int FIRE_SEEN = 16;               // free, over the plain; how long its mouth stays open; ticks: the flame leaves its mouth so long before it lands
#define CAPT_FISTS {"idle", .33f, .93f, .09f}, {"hang", .06f, 2.08f, .02f}, {"kneel", .33f, .18f, .17f}, {"land", .26f, .30f, .40f}, {"whirl", .14f, 1.92f, .05f}, {"point", .36f, .91f, -.09f}   /* from the model (tools/bake): side towards his left, height, forward */
const V4 FIRE{2.6f, .92f, .20f, 1}, SURE{1.7f, .74f, .20f, 0};
float sm(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
M4 frame(V3 x, V3 y, V3 z, V3 o) { M4 m; m.m[0] = x.x; m.m[1] = x.y; m.m[2] = x.z; m.m[4] = y.x; m.m[5] = y.y; m.m[6] = y.z; m.m[8] = z.x; m.m[9] = z.y; m.m[10] = z.z; m.m[12] = o.x; m.m[13] = o.y; m.m[14] = o.z; return m; }
float girthAt(float u) { return u < .16f ? lerp(NECK_R, NECK_R * 1.05f, u / .16f) : u < .34f ? lerp(NECK_R * 1.05f, CHEST_R, sm((u - .16f) / .18f)) : lerp(CHEST_R, .045f, std::pow((u - .34f) / .66f, 1.15f)); }
float num(const Cmd& c, size_t i, float d = 0) { return i < c.a.size() ? (float)atof(c.a[i].c_str()) : d; }
}  // namespace

bool Director::dragonCmd(const Cmd& c) {
    Dragon& d = drake; const std::string o = c.a.empty() ? "off" : c.a[0];
    auto lay = [&](V3 p) { d.on = true; d.vel = {}; for (int i = 0; i < Dragon::N; i++) d.p[i] = p + V3{.25f * std::sin(i * .5f), .10f * i, .0f} + V3{0, 0, -LINK * i * d.size}; };
    if (o == "off") d = Dragon(); else if (o == "roar") { synthSfx(SFX_ROAR, 1, clamp((d.p[0].x - w.p.x) / 10, -1, 1)); d.roars = 1.1f; shake = std::max(shake, .5f); }
    else if (o == "at") { d = Dragon(); d.goal = {num(c, 1), num(c, 2), num(c, 3)}; lay(d.goal); }
    else if (o == "far") { d = Dragon(); d.size = FAR_SIZE; d.way = Dragon::FAR; d.goal = {num(c, 1), num(c, 2), num(c, 3)}; lay(d.goal); d.chain = Dragon::CUT; }
    else if (o == "to") { d.way = Dragon::TO; d.from = d.p[0]; d.goal = {num(c, 1), num(c, 2), num(c, 3)}; d.secs = std::max(.1f, num(c, 4, 2)); d.u = 0; }
    else if (o == "round") { if (!d.on) lay({num(c, 1), num(c, 2) + 6, num(c, 3) - 12}); d.way = Dragon::ROUND; d.goal = {num(c, 1), num(c, 2), num(c, 3)}; d.r = num(c, 4, 9); }
    else if (o == "looks") { d.looks = c.a.size() > 1 && c.a[1] != "off"; d.who = c.a.size() == 2 && d.looks ? c.a[1] : ""; if (c.a.size() > 2) d.look = {num(c, 1), 1, num(c, 2)}; }
    else if (o == "fire") { d.spit = num(c, 3, 1.2f); d.spitTo = {num(c, 1), .1f, num(c, 2)}; synthSfx(SFX_FLAME, 1.1f); }
    else if (o == "carries") { d.carries = c.a.size() > 1 ? c.a[1] : ""; if (d.carries == "off") d.carries.clear(); }
    else if (o == "chain") { const std::string who = c.a.size() > 1 ? c.a[1] : "none"; d.chain = who == "captain" ? Dragon::HELD : who == "cut" ? Dragon::CUT : who == "none" ? Dragon::NO_CHAIN : Dragon::PEG; if (d.chain == Dragon::PEG) d.peg = {num(c, 1), .15f, num(c, 2)}; if (d.chain == Dragon::CUT) { synthSfx(SFX_CLANG, .8f, 0, 1.5f); synthSfx(SFX_CHAIN, 1); } }
    else fprintf(stderr, "story: no dragon '%s'\n", o.c_str());
    return true; }

// Where the Captain holds his chain: his left fist, by what he is doing.
V3 Director::captFist(float x, float y, float z, float yaw, const char* clip) const {
    struct Fist { const char* clip; float side, up, fore; }; static const Fist F[] = {CAPT_FISTS}; const Fist* f = &F[0]; for (const Fist& q : F) if (!strcmp(q.clip, clip)) f = &q;
    const float s = std::sin(yaw), c = std::cos(yaw); return {x + c * f->side + s * f->fore, y + f->up, z - s * f->side + c * f->fore}; }
// What he is doing, as a clip of his sheet
const char* captClip(const Enemy& e) {
    switch (e.st) { case E_WIND: return e.atk == 1 ? (e.t > CAPT_UP ? "hang" : "windup") : e.atk == 2 ? "whirl" : e.x0 ? "wind2" : "windup"; case E_STRIKE: return e.atk == 1 ? "land" : e.atk == 2 ? "whirl" : e.x0 ? "strike2" : "strike"; case E_RECOVER: return e.atk == 1 ? "land" : "recover"; case E_STUN: return "kneel"; case E_HURT: return "hurt"; case E_DEAD: return "die"; case E_MOVE: return "run"; default: return "idle"; } }
float captHeight(const Enemy& e, float t) { return e.kind == K_CAPT && e.atk == 1 && e.st == E_WIND && t > CAPT_UP ? CAPT_HIGH * std::sin(PI * clamp((t - CAPT_UP) / (CAPT_FLY - CAPT_UP), 0, 1)) : 0; }

void Director::dragonTick() {
    Dragon& d = drake; if (!d.on) return; if (w.p.sight && w.tick % SIGHT_SLOW) return;
    const Enemy* cap = nullptr; for (const Enemy& e : w.e) if (e.on && e.kind == K_CAPT && e.st != E_DEAD) cap = &e; const bool hauls = cap && d.way == Dragon::ROUND && cap->st == E_WIND && cap->atk == 1; const float t = (float)now;
    bool spits = false; V3 aim; int near = 999; for (const Haz& h : w.h) if (h.on && h.kind == H_FIRE && h.from == 98 && h.t > -8) { spits = true; if (h.t > 0 && h.t < near) { near = h.t; aim = {h.x, .1f, h.z}; } }
    V3 to = d.goal; float eager = FOLLOWS;
    if (d.way == Dragon::TO) { d.u = std::min(1.f, d.u + DT / d.secs); const V3 was = d.p[0]; d.p[0] = d.from + (d.goal - d.from) * sm(d.u); d.p[0].y += .5f * std::sin(PI * d.u); d.vel = (d.p[0] - was) * (1 / DT); if (d.u >= 1) d.way = Dragon::HOVER; }
    else if (d.way == Dragon::FAR) { const V3 was = d.p[0]; const float a = t * FAR_V / 60; d.p[0] = d.goal + V3{60 * std::sin(a), 5 * std::sin(a * 3.1f), 14 * std::cos(a)}; d.vel = (d.p[0] - was) * (1 / DT); }
    else { if (d.way == Dragon::ROUND) { d.a += ROUND_V * DT * (spits ? .35f : 1); to = d.goal + V3{std::sin(d.a) * d.r, .9f * std::sin(d.a * 2.3f), std::cos(d.a) * d.r * ROUND_FLAT}; if (hauls) { const float u = clamp(cap->t / (float)CAPT_FLY, 0, 1); const float dx = cap->tx - cap->ox, dz = cap->tz - cap->oz, L = std::max(.1f, std::hypot(dx, dz)); to = {cap->x + dx / L * LEADS, captHeight(*cap, cap->t) + LIFT_OVER + 1.2f * (1 - u), cap->z + dz / L * LEADS}; eager = 5.5f; } else if (spits) eager = 1.6f; }
        else to.y += .22f * std::sin(t * 1.7f); V3 want = (to - d.p[0]) * eager; const float v = len(want), most = hauls ? 19.f : FARTHEST; if (v > most) want = want * (most / v); d.vel = d.vel + (want - d.vel) * .07f; d.p[0] = d.p[0] + d.vel * DT; }
    if (d.way == Dragon::HOVER) { const V3 b = norm(V3{d.head.x, 0, d.head.z}) * -1.f; for (int i = 1; i < Dragon::N; i++) { const float u = i / (float)(Dragon::N - 1); const V3 pose = d.p[0] + b * (LINK * d.size * i * .80f) + V3{1.5f * std::sin(u * 5.2f), -1.15f * std::sin(std::min(1.f, u * 2.2f) * PI * .62f) + 1.1f * u, 0} * d.size; d.p[i] = d.p[i] + (pose - d.p[i]) * .035f; } }   // it stays in one place: it rears its neck, and its body winds behind it
    const float L = LINK * d.size; for (int i = 1; i < Dragon::N; i++) { V3 g = d.p[i] - d.p[i - 1]; g.y -= .0022f * i * (d.way == Dragon::HOVER ? 1 : .4f); const float n = std::max(.001f, len(g)); d.p[i] = d.p[i - 1] + g * (L / n); if (d.p[i].y < .55f * d.size) d.p[i].y = .55f * d.size; }
    V3 face0 = d.p[0] - d.p[2]; if (d.looks) { V3 q = d.look; if (d.who == "clare") q = {w.p.x, 1.1f, w.p.z}; else if (const Actor* a = actor(d.who)) q = {a->x, 1.1f, a->z}; face0 = q - d.p[0]; } if (d.spit > 0) face0 = d.spitTo - d.p[0]; else if (near < 60) face0 = aim - d.p[0];
    d.head = norm(d.head + (norm(face0) - d.head) * .10f); d.spit = std::max(0.f, d.spit - DT); d.roars = std::max(0.f, d.roars - DT); const float open = d.roars > 0 ? .75f : d.spit > 0 || (spits && near < 48) ? .55f : .06f + .04f * std::sin(t * 2); d.jaw += (open - d.jaw) * .16f;
    const float rate = d.way == Dragon::FAR ? 2.6f : hauls || d.vel.y > 1.5f || d.way == Dragon::HOVER ? FLAP_HARD : FLAP_CALM; const float was = d.flap; d.flap += rate * DT; if (d.way != Dragon::FAR && std::floor(was / (2 * PI)) != std::floor(d.flap / (2 * PI))) synthSfx(SFX_FLAP, clamp(1.1f - len(d.p[4] - V3{w.p.x, 1, w.p.z}) / 26, 0, .8f), clamp((d.p[4].x - w.p.x) / 9, -1, 1));
    if (!d.carries.empty()) if (Actor* a = actor(d.carries)) { const V3 k = d.p[Dragon::COLLAR]; a->x = a->tx = k.x; a->z = a->tz = k.z; a->lift = k.y - STUB * d.size - 1.75f; a->shadow = 0; a->yaw += .012f; }
    if (hauls && cap->t == CAPT_UP) synthSfx(SFX_CHAIN, 1.2f); }

void Director::links(Frame& f, V3 a, V3 b, float slack, float ground) const {   // a chain that hangs between two points
    const float D = len(b - a), sag = slack * D; const int n = clamp(D * (1 + slack) / CHAIN_LINK, 2, LINKS_MOST); V3 was = a; for (int i = 1; i <= n; i++) { const float u = i / (float)n; V3 q = a + (b - a) * u; q.y -= 4 * sag * u * (1 - u); q.y = std::max(q.y, ground); const V3 y = q - was, x0 = norm(cross(y, V3{.2f, .1f, 1})), z0 = norm(cross(x0, y)); const float k = .24f; const V3 x = i & 1 ? x0 : z0, z = i & 1 ? z0 : x0; f.draws.push_back({thingMesh(TM_LINK), frame(x * k, y * 1.25f, z * k, (was + q) * .5f), {1, 1, 1, 0}}); was = q; } }

void Director::drawDragon(Frame& f) {
    const float t = (float)now; const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}, up{0, 1, 0}; auto quad = [&](V3 c, V3 u, V3 v, int kind, V4 col, V4 par = {}) { Fx e; e.c = c; e.u = u; e.v = v; e.kind = kind; e.col = col; e.par = par; f.fx.push_back(e); };
    auto flat = [&](float x, float z, float yaw, float sx, float sz, int kind, V4 col, V4 par = {}, float y = .04f) { quad({x, y, z}, V3{std::cos(yaw), 0, -std::sin(yaw)} * sx, V3{std::sin(yaw), 0, std::cos(yaw)} * sz, kind, col, par); };
    // --- the Captain's side of it
    V3 fist; bool held = false; for (const SoftEnemy& e : B.e) if (e.on && e.kind == K_CAPT) { held = e.st != E_DEAD; fist = captFist(e.x, captHeight(e, e.t), e.z, e.yaw, captClip(e));
        if (e.st == E_WIND && e.atk == 2) { const float k = clamp(e.t / phaseLen(e), 0, 1); flat(e.x, e.z, 0, CHAIN_L, CHAIN_L, FX_DISC, SURE * (.18f + .55f * k), {k, 0, 0, 0}); }   // the whole round of it, in gold, before the chain leaves the ground
        if (e.st == E_STRIKE && e.atk == 2) { const float a = whirlAt(e, e.t); const V3 d0{std::sin(a), 0, std::cos(a)}; const V3 h{e.x + d0.x * .4f, .75f, e.z + d0.z * .4f}; V3 was = h; const int n = 15; for (int i = 1; i <= n; i++) { const float u = i / (float)n, b = a, r = .4f + (CHAIN_L - .4f) * u; const V3 q{e.x + std::sin(b) * r, .75f - .48f * sm(u * 2.2f), e.z + std::cos(b) * r}; const V3 y = q - was, x0 = norm(cross(y, V3{.2f, .1f, 1})), z0 = norm(cross(x0, y)); const float k1 = .30f; f.draws.push_back({thingMesh(TM_LINK), frame((i & 1 ? x0 : z0) * k1, y * 1.25f, (i & 1 ? z0 : x0) * k1, (was + q) * .5f), {1.3f, 1.1f, .9f, 0}}); was = q; }
            flat(e.x + d0.x * CHAIN_L * .5f, e.z + d0.z * CHAIN_L * .5f, a, .15f, CHAIN_L * .5f, FX_THREAD, V4{2.4f, .75f, .30f, .1f}); f.lights.push_back({{e.x + d0.x * 3.6f, .7f, e.z + d0.z * 3.6f}, V3{2.0f, .8f, .3f}, 3.4f, 0, false}); } }
    if (!held) if (const Actor* a = [&]() -> const Actor* { for (const Actor& q : actors) if (q.name == "captain" && q.sheet == SH_CAPTAIN) return &q; return nullptr; }()) { fist = captFist(a->x, a->lift, a->z, a->yaw, a->clip.c_str()); held = true; }
    const Dragon& d = drake; if (!d.on) return;
    // --- it
    const int N = Dragon::N; V3 p[Dragon::N]; for (int i = 0; i < N; i++) { const float u = i / (float)(N - 1); V3 g = i + 1 < N ? d.p[i] - d.p[i + 1] : d.p[i - 1] - d.p[i]; const V3 side = norm(cross(up, g)); p[i] = d.p[i] + (side * std::sin(t * 2.7f - i * .52f) + V3{0, .6f, 0} * std::sin(t * 2.1f - i * .45f)) * (WAVE * d.size * sm(u * 2.5f)); }
    for (int i = 1; i < N; i++) { const V3 y = p[i - 1] - p[i]; const float L = std::max(.01f, len(y)), r = girthAt((i - .5f) / (N - 1)) * d.size; V3 z = V3{0, 1, 0} - y * (y.y / (L * L)); z = len(z) < .05f ? V3{0, 0, 1} : norm(z); const V3 x = norm(cross(y, z)); f.draws.push_back({thingMesh(TM_SCALES), frame(x * r, y * 1.04f, z * r, p[i]), {1, 1, 1, 0}});
        if (i == Dragon::COLLAR) f.draws.push_back({thingMesh(TM_COLLAR), frame(x * r * 1.04f, y * (.95f * d.size / L), z * r * 1.04f, p[i]), {1, 1, 1, 0}});
        if (i == Dragon::WINGS) { const V3 fw = y * (1 / L), o = p[i] + z * (r * .55f); const float a1 = .30f + .62f * std::sin(d.flap), a2 = -.10f + .55f * std::sin(d.flap - 1.0f); for (int q = -1; q <= 1; q += 2) { const M4 b = frame(x * (float)q * d.size, z * d.size, fw * d.size, o + x * (q * r * .6f)) * rotZ(a1); f.draws.push_back({thingMesh(TM_WING), b, {1, 1, 1, 0}}); f.draws.push_back({thingMesh(TM_WINGTIP), b * translate({2.2f, .18f, .35f}) * rotZ(a2), {1, 1, 1, 0}}); } }
        if (i == Dragon::WINGS + 1 || i == Dragon::WINGS + 5) for (int q = -1; q <= 1; q += 2) { const V3 fw = y * (1 / L); f.draws.push_back({thingMesh(TM_CLAW), frame(x * (float)q * d.size, z * d.size, fw * d.size, p[i] + x * (q * r * .8f) - z * (r * .3f)) * rotX(.35f + .10f * std::sin(t * 2 + i)), {1, 1, 1, 0}}); } }
    const V3 fw = norm(d.head), hx = norm(cross(up, fw)), hy = cross(fw, hx); const float hk = HEAD_K * d.size; const M4 h = frame(hx * hk, hy * hk, fw * hk, p[0] + fw * (.30f * d.size)); f.draws.push_back({thingMesh(TM_DRAKE), h * rotX(-.35f * d.jaw), {1, 1, 1, 0}}); f.draws.push_back({thingMesh(TM_DRAKEJAW), h * translate({0, -.16f, .22f}) * rotX(d.jaw), {1, 1, 1, 0}});
    if (d.way == Dragon::FAR) return;
    const V3 mouth = p[0] + fw * (1.55f * d.size); f.lights.push_back({p[Dragon::WINGS] + V3{0, -1.6f, 1.6f}, V3{.9f, 1.25f, 1.15f} * .9f, 7.5f, 0, false}); f.lights.push_back({p[0] + V3{0, .7f, 1.2f}, V3{1.1f, 1.2f, 1.0f} * .8f, 4.0f, 0, false});
    for (int i = 1; i < N; i += 2) { const float y = p[i].y, k = clamp(1 - y / 13, 0, 1); if (k > 0) flat(p[i].x, p[i].z, 0, .5f + .9f * k, .5f + .9f * k, FX_BLOB, {.003f, .004f, .010f, .62f * k}, {}, .018f); }   // its shadow
    if (d.chain != Dragon::NO_CHAIN) { const V3 neck = p[Dragon::COLLAR] - V3{0, girthAt(.12f) * 1.6f * d.size, 0}; if (d.chain == Dragon::CUT) links(f, neck, neck - V3{.10f * std::sin(t * 1.9f), STUB * d.size, .10f * std::cos(t * 1.6f)}, 0, -99); else if (d.chain == Dragon::PEG) links(f, d.peg, neck, .03f, .05f); else if (held) links(f, fist, neck, fist.y > .8f + CAPT_HIGH * .2f ? 0 : .06f, .06f); }
    // --- its fire: it leaves the mouth, and falls where the ground said
    auto jet = [&](V3 to, float k, float seed) { const V3 d0 = to - mouth; const int n = 7; for (int i = 0; i < n; i++) { const float u = std::fmod(i / (float)n + t * 1.9f + seed, 1.f); const V3 c = mouth + d0 * u; const float s = (.20f + .55f * u) * k; quad(c, right * s, up * (s * 1.5f), FX_FLAME, FIRE, {seed * 9 + i, 0, 2.2f, 0}); quad(c, right * (s * 2), up * (s * 2), FX_GLOW, V4{1.3f, .36f, .06f, 0} * (.32f * k)); } };
    int jets = 0; for (const Soft<Haz>& q : B.h) if (q.on && q.kind == H_FIRE && q.from == 98) { if (q.t > 0 && q.t < FIRE_SEEN && jets++ < 3) jet({q.x, .1f, q.z}, 1, q.x); if (q.t <= 0) { const float k = clamp(1 + q.t / 26.f, 0, 1); for (int j = 0; j < 4; j++) { const float a = j * 1.571f + q.x, r = q.r * .45f; const float s = (.36f + .10f * (j % 2)) * (.4f + .6f * k); quad({q.x + std::sin(a) * r, s * 1.5f, q.z + std::cos(a) * r}, right * s, up * (s * 1.7f), FX_FLAME, FIRE * (.3f + .7f * k), {a * 5, 0, 1.6f, 0}); } f.lights.push_back({{q.x, .8f, q.z}, V3{3.4f, 1.3f, .35f} * k, 4.4f, .1f, false}); } }
    if (d.spit > 0) jet(d.spitTo, 1.4f, .3f); if (jets || d.spit > 0) { f.lights.push_back({mouth, V3{4.2f, 1.7f, .5f}, 7, .1f, false}); quad(mouth, right * 1.1f, up * 1.1f, FX_GLOW, {2.4f, .9f, .2f, 0}); } }
}  // namespace sol
