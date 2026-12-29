// bag.cpp — what they carry in the White City (chapter 8). There is no sword there and nothing to leap over: the keys of the leap and of
// the bomb open the bag (the user asked for it: no key is added). Things are data (`item`, `about`, `take`: world.txt).
#include <algorithm>
#include <cmath>
#include "director.h"
#include "waits.h"
namespace sol {
using namespace st;
namespace {
const float DRAWN = 688.f / 960;                       // the shape of a picture
const float WIDE = 340, SMALL = 176, GAP = 22, ROW_Y = 300;   // the chosen thing, the others, on a screen of 1280 x 720
const float CLOSER = 940, CLOSER_Y = 338, ROOMY = .72f; const float OPENS = 5.5f, SLIDE = .20f; const double SETTLES = .18; const double BITE = .42; const int BITES = 3; const double BOT_LOOKS = 1.2;   // seconds from one bite to the next
}
std::vector<const Cmd*> Director::carried() const { std::vector<const Cmd*> o; for (const Cmd& c : cmds) if (c.op == "item" && var("has_" + c.a[0])) o.push_back(&c); return o; }

// What is said once it is eaten (`meal bun` ... `end`, world.txt). 0: it is not something to eat.
size_t Director::mealOf(const std::string& what) const { for (size_t i = 0; i < cmds.size(); i++) if (cmds[i].op == "meal" && cmds[i].a[0] == what) return i + 1; return 0; }

// True while it is open: nothing else then listens to the keys.
bool Director::bagTick(Keys& k) {
    if (bot && botEats && real() && waitFor == W_EXPLORE && travelT <= 0) {   // to test what is said, and to film it: open, look closer, eat
        const std::vector<const Cmd*> have = carried(); int food = -1; for (int i = 0; i < (int)have.size(); i++) if (mealOf(have[i]->a[0])) food = i;
        if (!bag.open) { if (food >= 0) { bag = Bag(); bag.open = true; bag.at = food; bag.since = now; } } else if (!bag.near) { if (now - bag.since > BOT_LOOKS) { bag.near = true; bag.since = now; } k.ok = false; } else k.ok = !bag.bites && now - bag.since > BOT_LOOKS; }
    static float was = 0; const float mx = k.in.mx; const bool left = k.turnL || (mx < -.5f && was >= -.5f), right = k.turnR || (mx > .5f && was <= .5f); was = mx; const std::vector<const Cmd*> all = carried(); const bool press = k.in.dash || k.in.bomb;
    if (!bag.open) { bag.k = std::max(0.f, bag.k - OPENS / HZ); if (!press || bot || all.empty() || !real() || !w.ally || travelT > 0 || barsTo > 0 || page.on || (waitFor != W_EXPLORE && waitFor != W_REACH && waitFor != W_NEAR)) return false; bag.open = true; bag.near = false; bag.at = std::min(bag.at, (int)all.size() - 1); bag.since = now; synthSfx(SFX_SHOE, .5f, 0, 1.3f); return true; }
    bag.k = std::min(1.f, bag.k + OPENS / HZ); if (all.empty() || !real()) { bag.open = false; return false; } if (now - bag.since < SETTLES) return true;
    const int n = (int)all.size(); if ((left || right) && !bag.bites) { bag.at = (bag.at + (right ? 1 : n - 1)) % n; synthSfx(SFX_UI, .5f, 0, right ? 1.2f : 1); }
    if (bag.bites > 0) {   // eaten, bite after bite; then it is gone, and they talk about it
        if (now - bag.eaten < BITE) return true; bag.eaten = now; if (bag.bites < BITES) { bag.bites++; synthSfx(SFX_BITE, .8f, 0, .85f + .12f * bag.bites); return true; }
        const std::string what = all[bag.at]->a[0]; Rule r; r.pc = mealOf(what); vars["has_" + what] = 0; bag = Bag(); bag.k = 1; note(("ate " + what).c_str()); fire(r); return true; }
    if (k.ok && bag.near && waitFor == W_EXPLORE && mealOf(all[bag.at]->a[0])) { bag.bites = 1; bag.eaten = now; synthSfx(SFX_BITE, .8f, 0, .97f); return true; }
    if (k.ok) { bag.near = !bag.near; synthSfx(SFX_UI, .6f, 0, bag.near ? .8f : 1); } else if (press) { if (bag.near) bag.near = false; else bag.open = false; synthSfx(SFX_UI, .5f, 0, .7f); }
    return true; }

void Director::bagUi(Frame& f) {
    static float at = 0, near = 0, told = 0; const std::vector<const Cmd*> all = carried();
    // the key that opens it, small, in a corner, while they walk about (the user asked for it)
    { const bool walks = !all.empty() && real() && w.ally && bag.k <= 0 && travelT <= 0 && barsTo <= 0 && !page.on && waitFor == W_EXPLORE && !inRule; told += ((walks ? 1.f : 0.f) - told) * SLIDE * .5f; if (told > .02f) text(f, 0, 18, 1240, 690, tr("{dash}: the bag", "{dash} : le sac"), {1, 1, 1, .75f * told}, 2); }
    if (bag.k <= 0 || all.empty()) { at = (float)bag.at; near = 0; return; } const int n = (int)all.size(); at += (bag.at - at) * SLIDE; near += ((bag.near ? 1 : 0) - near) * SLIDE; const float a = bag.k * bag.k * (3 - 2 * bag.k);
    f.ui.push_back({0, 0, 1280, 720, 0, 0, 1, 1, {.02f, .022f, .026f, .80f * a}, 1, 0});
    auto pic = [&](const std::string& name, float cx, float cy, float wd, float light, float a) { const float h = wd * DRAWN; f.ui.push_back({cx - wd / 2 - 3, cy - h / 2 - 3, wd + 6, h + 6, 0, 0, 1, 1, {.90f, .90f, .88f, light > .9f ? .85f * a : .22f * a}, 6, 0}); f.ui.push_back({cx - wd / 2, cy - h / 2, wd, h, 0, 0, 1, 1, {light, light, light, a}, 8, (float)gfxArcana(name.c_str())}); };
    auto width = [&](int i) { const float d = std::min(1.f, std::fabs(i - at)); return WIDE + (SMALL - WIDE) * d; }; std::vector<float> x(n, 0); float total = 0; for (int i = 0; i < n; i++) { x[i] = total + width(i) / 2; total += width(i) + GAP; } total -= GAP; float shift = 0; const float squeeze = std::min(1.f, std::max(ROOMY, 1200 / total)); { const float half = total / 2 * squeeze, room = 600; float c = 0; for (int i = 0; i < n; i++) c += x[i] * std::max(0.f, 1 - std::fabs(i - at)); shift = half <= room ? 0 : clamp((total / 2 - c) * squeeze, room - half, half - room); }   /* many things: the row slides */
    const int me = std::min(bag.at, n - 1); for (int i = 0; i < n; i++) if (i != me) pic(all[i]->a[0], 640 + shift + (x[i] - total / 2) * squeeze, ROW_Y, width(i) * squeeze, .55f, a * (1 - near)); { const float cx = 640 + shift + (x[me] - total / 2) * squeeze; pic(all[me]->a[0], cx + (640 - cx) * near, ROW_Y + (CLOSER_Y - ROW_Y) * near, width(me) * squeeze + (CLOSER - width(me) * squeeze) * near, 1 - .30f * bag.bites, a); }
    f.ui.push_back({0, 720, 1280, -240, 0, 0, 1, 1, {0, 0, 0, .85f * a * near}, 5, 0}); const V4 W{1, 1, 1, a}, DIM{.80f, .82f, .84f, .85f * a}; const Cmd& c = *all[me]; const float up = 40 * near; text(f, 0, 30, 640, 520 + up, tr(c.en, c.fr), W, 1);
    for (const Cmd& q : cmds) if (q.op == "about" && q.a[0] == c.a[0]) text(f, 0, 23, 640, 562 + up, tr(q.en, q.fr), DIM, 1);
    if (bag.near && waitFor == W_EXPLORE && mealOf(c.a[0])) { if (!bag.bites) text(f, 0, 22, 640, 690, tr("{strike}: eat it     {dash}: put it back", "{strike} : manger     {dash} : ranger"), W, 1); return; }
    text(f, 0, 18, 640, 690, n > 1 ? tr("LEFT / RIGHT: choose     {strike}: look closer     {dash}: close the bag", "GAUCHE / DROITE : choisir     {strike} : regarder de près     {dash} : fermer le sac") : tr("{strike}: look closer     {dash}: close the bag", "{strike} : regarder de près     {dash} : fermer le sac"), DIM, 1); }
}  // namespace sol
