// salute.cpp — the last bomb of her father (end of chapter 12, theme `lane`). The user found the end too short after the King's fall, and asked
// for a word about him.
//
// He was killed a hundred paces from her door, and he was running, because he was late: what she had seen at nine was true. His satchel is still
// there, under the snow; in it, the present that he had gone to buy at the button market with the cat on his shoulders (chapter 3). It is a bomb,
// to be lit together, the evening he comes home. The player throws it: nothing. It has always been late. Then it goes up.
// By its light one sees the house, at the end of the same path. The last piece draws the two of them in the sky, hand in hand. No text explains it.
//   salute          (just after `struck`) the bomb that she has thrown lies there and does nothing
//   salute lit      it begins to spit        salute up   it goes up, and everything that follows (SHOW)        salute off
//   prop satchel    a leather bag that the snow has let go of
#include <algorithm>
#include <cmath>
#include "../stage/build.h"
#include "../stage/synth.h"
#include "director.h"
#include "regions.h"
using namespace st;
namespace sol {
namespace {
const float DT_SAL = 1.f / HZ, RISES_T = 1.5f, LIES_Y = .15f, SKY_X = 0, SKY_Y = 11.6f, SKY_Z = -66;      // how long it climbs; where everything opens: over the house
const float DRAWS = 9.6f, WRITES = 2.3f, HOLDS = 6.2f, FALLS_T = 4.6f, TALL = 8.4f, FEET = 7.9f;          // the picture of the two of them: when, how long it takes to be drawn, how long it stays, how long it falls; how tall he is, how high he stands
const float SPARK = .056f, GLARE = .62f, LAMP_Y = 21, LAMP_R = 64;                                          // between two of its sparks; how much the snow is lit by it all
const V3 GOLD{2.2f, 1.25f, .42f}, BLUE{.42f, .95f, 2.4f}, ROSE{2.3f, .55f, .60f}, WHITE{1.5f, 1.45f, 1.6f};
enum Kind { PEONY, WILLOW, ROSETTE };
struct Shell { float t, x, y, r; int kind; V3 col, heart; };
const Shell SHOW[] = {{1.5f, 0, 0, 4.4f, PEONY, GOLD, WHITE}, {2.7f, -6.6f, .8f, 3.7f, PEONY, BLUE, GOLD}, {3.5f, 6.4f, 0, 3.6f, ROSETTE, ROSE, GOLD}, {4.7f, -.5f, 1.6f, 5.2f, WILLOW, GOLD, WHITE}, {5.9f, -7.2f, -1.2f, 3.2f, ROSETTE, BLUE, WHITE}, {6.4f, 7.0f, 1.8f, 3.7f, PEONY, WHITE, ROSE}, {7.2f, .3f, 0, 4.2f, ROSETTE, GOLD, BLUE}};
float sm(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
// The two of them, in lines: his height is 1. (0, 0) is on the ground between them. The last number is the colour: 0 him, 1 her, 2 her hair.
struct Pt { float x, y; int c; };
std::vector<Pt> drawing() { std::vector<Pt> o; auto run = [&](std::vector<V3> p, int c) { float left = 0; for (size_t i = 0; i + 1 < p.size(); i++) { const float L = std::hypot(p[i + 1].x - p[i].x, p[i + 1].y - p[i].y); float s = left; for (; s < L; s += SPARK * .62f) o.push_back({lerp(p[i].x, p[i + 1].x, s / L), lerp(p[i].y, p[i + 1].y, s / L), c}); left = s - L; } };
    auto round = [&](float x, float y, float r, int c, float a0 = 0, float a1 = 2 * PI) { std::vector<V3> p; for (int k = 0; k <= 16; k++) { const float a = a0 + (a1 - a0) * k / 16; p.push_back({x + std::sin(a) * r, y + std::cos(a) * r, 0}); } run(p, c); };
    // him: a hat, a head, a long coat, two boots; his left arm along his side, the other one down to her
    run({{-.37f, .915f, 0}, {-.07f, .915f, 0}}, 0); run({{-.31f, .925f, 0}, {-.295f, 1.02f, 0}, {-.145f, 1.02f, 0}, {-.13f, .925f, 0}}, 0); round(-.22f, .845f, .072f, 0, .9f, 2 * PI - .9f);
    run({{-.27f, .765f, 0}, {-.335f, .735f, 0}, {-.375f, .56f, 0}, {-.365f, .44f, 0}}, 0); run({{-.315f, .66f, 0}, {-.345f, .22f, 0}, {-.095f, .22f, 0}, {-.125f, .66f, 0}}, 0); run({{-.27f, .22f, 0}, {-.275f, .02f, 0}, {-.33f, .02f, 0}}, 0); run({{-.165f, .22f, 0}, {-.16f, .02f, 0}, {-.105f, .02f, 0}}, 0);
    run({{-.17f, .765f, 0}, {-.105f, .735f, 0}, {-.04f, .56f, 0}, {.035f, .405f, 0}}, 0);
    // her: she comes up to his elbow; a hood, a small cloak, and a braid that flies
    run({{.045f, .395f, 0}, {.105f, .375f, 0}, {.155f, .355f, 0}}, 1); round(.205f, .455f, .066f, 1); run({{.165f, .385f, 0}, {.095f, .145f, 0}, {.325f, .145f, 0}, {.245f, .385f, 0}}, 1); run({{.255f, .36f, 0}, {.325f, .29f, 0}, {.365f, .325f, 0}}, 1); run({{.17f, .145f, 0}, {.165f, .02f, 0}, {.13f, .02f, 0}}, 1); run({{.25f, .145f, 0}, {.255f, .02f, 0}, {.29f, .02f, 0}}, 1);
    run({{.265f, .475f, 0}, {.315f, .455f, 0}, {.355f, .475f, 0}, {.395f, .445f, 0}}, 2); return o; }
const std::vector<Pt>& two() { static const std::vector<Pt> P = drawing(); return P; }
int bombMesh() { static int M = -1; if (M >= 0) return M; Builder b; b.ball({0, 0, 0}, {.15f, .15f, .15f}, 14, {hex(0x2a3050), M_CLOTH, .04f, 0, 0}); for (int j = -1; j <= 1; j++) b.tube({-.004f, j * .045f - .010f, 0}, {.004f, j * .045f + .010f, 0}, std::sqrt(.0235f - j * j * .0021f), std::sqrt(.0235f - j * j * .0021f), 14, {hex(0x4aa0f0), M_GLOW, .7f, 0, 0}, false); b.tube({0, .14f, 0}, {.02f, .25f, .01f}, .014f, .010f, 5, {hex(0xd8c8a8), M_CLOTH, 0, 0, 0}); b.ball({0, .02f, .145f}, {.062f, .062f, .016f}, 12, {hex(0xd8a850), M_WOOD, .10f, 0, 0}); for (int k = 0; k < 4; k++) b.ball({(k & 1 ? .018f : -.018f), .02f + (k & 2 ? .018f : -.018f), .160f}, {.008f, .008f, .005f}, 6, {hex(0x2a1c18), M_CLOTH, 0, 0, 0}); return M = gfxMesh(b.v, b.i); }
}  // namespace

bool saluteProp(Set& s, Builder& b, const std::string& n, V3 p, float yaw) {
    if (n != "satchel") return false; const M4 sv = b.xf; b.xf = sv * translate(p) * rotY(yaw) * rotZ(.16f); const Mat hide{hex(0x7a5038), M_CLOTH, .03f, 0, 0}, dark{hex(0x54342a), M_CLOTH, 0, 0, 0}, snow{hex(0xe4ecff), M_SNOW, 0, 0, 0}, blue{hex(0x4aa0f0), M_GLOW, .9f, 0, 0};
    b.box({0, .20f, 0}, {.34f, .20f, .13f}, hide); b.box({0, .31f, .035f}, {.355f, .115f, .125f}, dark, 0, -.10f, 0); b.ball({0, .24f, .175f}, {.050f, .050f, .016f}, 12, {hex(0xd8a850), M_WOOD, .10f, 0, 0});
    for (int k = 0; k < 6; k++) { const float x = -.26f + .045f * k; b.tube({x, .12f, .137f}, {x + .02f, .17f, .137f}, .008f, .008f, 4, blue, false); }   // he had mended it, too
    { V3 a{-.33f, .30f, 0}; for (int k = 1; k <= 12; k++) { const float u = k / 12.f; const V3 q{-.33f + .66f * u, .30f + .30f * std::sin(PI * u), -.10f - .34f * std::sin(PI * u)}; b.tube(a, q, .020f, .020f, 5, dark, false); a = q; } }
    b.xf = sv * translate(p); b.ball({-.16f, .02f, -.10f}, {.56f, .20f, .36f}, 14, snow); b.ball({.34f, .0f, .02f}, {.30f, .13f, .24f}, 12, snow); b.xf = sv * translate(p) * rotY(yaw) * rotZ(.16f); b.ball({-.12f, .425f, .01f}, {.20f, .045f, .11f}, 10, snow); b.xf = sv;
    Light l; l.pos = p + V3{0, .9f, .7f}; l.col = {.30f, .62f, 1.2f}; l.radius = 3.2f; s.lights.push_back(l); return true; }

bool Director::saluteCmd(const Cmd& c) {
    if (c.op != "salute") return false; const std::string a = c.a.empty() ? "" : c.a[0];
    if (a == "off") salute = Salute(); else if (a == "lit") { salute.lit = now; synthSfx(SFX_FLAME, .5f, 0, 1.7f); } else if (a == "up") { salute.up = now; salute.heard = 0; synthSfx(SFX_SHOOT, .9f, 0, .6f); synthSfx(SFX_FLAME, .9f, 0, 1.2f); } else { salute = Salute(); salute.waits = true; w.canBomb = 0; }
    return true; }

void Director::saluteTick() {
    if (salute.waits) for (Bomb& b : w.o) if (b.on && b.t <= HORIZON - BOMB_FLY - 2) { salute.waits = false; salute.on = true; salute.x = b.x; salute.z = b.z; b.on = 0; synthSfx(SFX_LAND, .35f, 0, 1.3f); }   // it has landed: this one will not burst
    if (!salute.on) return; const V3 at{salute.x, LIES_Y + .2f, salute.z};
    if (salute.lit >= 0 && salute.up < 0 && (int)(now * HZ) % 5 == 0) burst(at, 3, {2.6f, 1.6f, .6f, 0}, 1.1f, 0, 1.9f); if (salute.lit >= 0 && salute.up < 0 && (int)(now * HZ) % 17 == 0) synthSfx(SFX_FLAME, .16f, 0, 2.2f);
    if (salute.up < 0) return; const float T = (float)(now - salute.up); if (T < .12f) burst(at, 10, {2.6f, 1.5f, .5f, 0}, 2.0f, 0, 1.2f);
    const int N = sizeof SHOW / sizeof SHOW[0]; for (; salute.heard < N && T >= SHOW[salute.heard].t; salute.heard++) { const Shell& s = SHOW[salute.heard]; const float pan = clamp(s.x / 14, -.7f, .7f); synthSfx(SFX_SLAM, .42f, pan, .75f + .1f * (salute.heard % 3)); synthSfx(SFX_SPRAY, .5f, pan, s.kind == WILLOW ? .6f : 1.1f); }
    if (T >= DRAWS && T < DRAWS + WRITES && (int)(now * HZ) % 6 == 0) synthSfx(SFX_PIP, .10f, 0, .9f + .7f * (T - DRAWS) / WRITES); if (T >= DRAWS + WRITES + HOLDS && T - DT_SAL < DRAWS + WRITES + HOLDS) synthSfx(SFX_SPRAY, .35f, 0, .5f); }

void Director::saluteDraw(Frame& f) {
    if (!salute.on) return; const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}, up{0, 1, 0}; const float t = (float)now, T = salute.up < 0 ? -1 : (float)(now - salute.up); V3 lit;
    auto add = [&](V3 c, V3 u, V3 v, int kind, V3 col, float a, V4 par = {}) { Fx e; e.c = c; e.u = u; e.v = v; e.kind = kind; e.col = {col.x * a, col.y * a, col.z * a, 0}; e.par = par; f.fx.push_back(e); };
    auto thread = [&](V3 a, V3 b, float w, V3 col, float k) { V3 d = b - a; const float L = len(d); if (L < .02f || k < .01f) return; d = d * (1 / L); add((a + b) * .5f, norm(cross(d, norm(f.eye - (a + b) * .5f))) * w, d * (L * .5f), FX_THREAD, col, k, {L * 1.4f, 0, 0, 0}); };
    auto spark = [&](V3 p, float r, V3 col, float k) { if (k > .01f) { add(p, right * r, up * r, FX_SHARD, col, k); add(p, right * (r * 3.4f), up * (r * 3.4f), FX_GLOW, col, k * .30f); } };
    // the bomb itself: it lies in the snow, it shakes, it climbs
    if (T < RISES_T) { const bool lies = T < 0; const float u = lies ? 0 : T / RISES_T, h = u * (1.55f - .55f * u); const V3 p = lerp(V3{salute.x, LIES_Y, salute.z}, V3{SKY_X, SKY_Y, SKY_Z}, h) + V3{lies && salute.lit >= 0 ? .012f * std::sin(t * 51) : .25f * std::sin(u * 17) * (1 - u), 0, 0}; f.draws.push_back({bombMesh(), translate(p) * rotY(lies ? .5f : T * 5) * rotZ(lies ? -.35f : 0), {1, 1, 1, 0}});
        if (!lies) { for (int k = 0; k < 9; k++) { const float back = std::max(0.f, u - k * .028f), g = back * (1.55f - .55f * back); const V3 q = lerp(V3{salute.x, LIES_Y, salute.z}, V3{SKY_X, SKY_Y, SKY_Z}, g) + V3{.25f * std::sin(back * 17) * (1 - back), 0, 0}; spark(q, .14f - .011f * k, GOLD, 1 - k * .10f); } lit = lit + GOLD * (.20f * (1 - u)); f.lights.push_back({p, GOLD * 1.6f, 9, .1f, false}); } else if (salute.lit >= 0) f.lights.push_back({p + V3{0, .4f, .2f}, GOLD * .8f, 4, .3f, false}); }
    if (T < 0) return;
    for (const Shell& s : SHOW) { const float q = T - s.t; const bool willow = s.kind == WILLOW; const float LIFE = willow ? 4.6f : 2.9f; if (q < 0 || q > LIFE) continue; const V3 c{SKY_X + s.x, SKY_Y + s.y, SKY_Z}; const float grow = 1 - std::exp(-q * (willow ? 2.2f : 3.6f)), k = (1 - sm((q - LIFE * .40f) / (LIFE * .60f))) * (.85f + .15f * std::sin(t * 23 + s.x)), fall = (willow ? .62f : .34f) * q * q; const float flash = std::exp(-q * 1.7f); lit = lit + s.col * (flash * .95f + .22f * k); add(c, right * (s.r * 1.5f), up * (s.r * 1.5f), FX_GLOW, s.col, .75f * std::exp(-q * 4.5f) + .06f * k);
        if (s.kind == ROSETTE) {   // a flower as one sews them: twelve petals, each of five long stitches, and a heart of knots
            const float R = s.r * grow; for (int j = 0; j < 12; j++) for (int i = -2; i <= 2; i++) { const float a = j * PI / 6 + .12f * s.x, w = i * .095f, a1 = a + w * .55f, a2 = a + w * (1 - .16f * i * i); const V3 d1 = right * std::sin(a1) + up * std::cos(a1), d2 = right * std::sin(a2) + up * std::cos(a2); const float far = 1 - .075f * i * i; thread(c + d1 * (R * .30f) - up * fall * .6f, c + d2 * (R * far) - up * fall, .085f, j & 1 ? s.col : s.col * .72f, k); if (!i) spark(c + d2 * (R * 1.09f) - up * fall, .10f, s.heart, k); }
            for (int j = 0; j < 14; j++) { const float a = j * 2.4f, r = R * .055f * std::sqrt((float)j); spark(c + (right * std::sin(a) + up * std::cos(a)) * r - up * fall * .5f, .12f, s.heart, k); } continue; }
        const int N = willow ? 34 : 54; for (int j = 0; j < N; j++) { const float y = 1 - 2 * (j + .5f) / N, rr = std::sqrt(1 - y * y), a = j * 2.39996f; const V3 d = right * (rr * std::sin(a)) + up * y + V3{0, 0, rr * std::cos(a)}; const float R = s.r * grow * (.90f + .10f * hash2(j, 3));
            if (willow) { V3 was = c + d * (R * .12f); for (int i = 1; i <= 5; i++) { const float u = i / 5.f; const V3 p = c + d * (R * (.12f + .88f * u)) - up * (fall * u * u * 1.25f); thread(was, p, .055f, s.col * (.45f + .55f * u), k * (.35f + .65f * u)); was = p; } spark(was, .09f, s.heart, k * (.55f + .45f * std::sin(t * 17 + j * 2.1f))); continue; }
            thread(c + d * (R * .52f) - up * fall * .6f, c + d * R - up * fall, .065f, s.col, k * .8f); spark(c + d * (R * 1.03f) - up * fall, .11f, j % 3 ? s.col : s.heart, k); if (j % 2 == 0) spark(c + d * (R * .46f) - up * fall * .5f, .085f, s.heart, k * .8f); } }
    // and the last one draws
    const float D = T - DRAWS; if (D > 0 && D < WRITES + HOLDS + FALLS_T) { const std::vector<Pt>& P = two(); const float n = (float)P.size(), off = D - WRITES - HOLDS; const V3 foot{SKY_X, FEET, SKY_Z}; int on = 0;
        for (size_t i = 0; i < P.size(); i++) { const float since = D - WRITES * i / n; if (since < 0) break; on++; const float r1 = hash2((int)i, 5), r2 = hash2((int)i, 6), go = std::max(0.f, off - 1.1f * r1); const V3 p = foot + right * (P[i].x * TALL + .5f * std::sin(go * 1.4f + r2 * 6) * std::min(1.f, go)) + up * (P[i].y * TALL - go * (1.0f + .8f * r2)); const float k = (1 - sm(go / (FALLS_T - 1.3f))) * (.80f + .20f * std::sin(t * (5 + 6 * r1) + r2 * 6)) * (1 + 1.6f * std::exp(-since * 5)); spark(p, .10f, P[i].c == 0 ? BLUE * .95f : P[i].c == 1 ? GOLD * .95f : ROSE, k); }
        lit = lit + (BLUE + GOLD) * (.24f * on / n * (off > 0 ? 1 - sm(off / FALLS_T) : 1)); }
    // the snow, the trees and the house are lit by all this
    const float K = clamp(std::max(lit.x, std::max(lit.y, lit.z)), 0, 1); f.dread *= 1 - .85f * K; f.pool = lerp(f.pool, 60, K); f.ambUp = f.ambUp + lit * (.17f * GLARE); f.ambDown = f.ambDown + lit * (.07f * GLARE); f.fogCol = f.fogCol + lit * (.050f * GLARE); f.skyHor = f.skyHor + lit * (.030f * GLARE); f.lights.push_back({{SKY_X, LAMP_Y, SKY_Z + 21}, lit * (2.6f * GLARE), LAMP_R, 0, false}); }
}  // namespace sol
