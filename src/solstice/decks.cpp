// decks.cpp — PLATFORMS (the user's wish: "quelques plateformes en hauteur sur lesquelles on peut sauter. Pas beaucoup"; docs/specs/platforms.md).
// Round tables, one above the other. A leap goes up ONE storey and turns by itself towards the table she leaps at; one comes down by walking off the
// edge, and nobody is hurt by it. The camera goes up with her. The rules are World's (deckLeap, deckHold), the picture is ours. No enemy stands on them.
//   cap X Z RADIUS STOREY        before `build`: a great mushroom, flat on top. In the order in which one climbs them
//   hops NAME N...               that actor leaps from table to table, by their numbers (from 0), and stays on the last one
//   romp A B X Z RADIUS          two cats play there: one runs after the other, they stop, they turn round. `romp off`
#include "director.h"
#include "sprite_index.h"
#include "../stage/synth.h"
#include <cmath>
using namespace st;
namespace sol {
const float DT_DECK = 1.f / HZ, HOP_T = .46f, HOP_H = .75f, FALLS = .30f;                               // one leap of the cat; how high it goes; how fast she comes down, per tick and per metre left
const float ROMP_RUN = 3.3f, ROMP_LOOK = 4.5f, ROMP_OVER = 5.1f, ROMP_ALL = 5.6f, ROMP_V = 1.75f, ROMP_BEHIND = 1.15f, ROMP_IN = .62f;   // they run; they look at each other; one leaps over the other; and again. Radians a second; how far behind; how near the rim

bool Director::deckCmd(const Cmd& c) {
    auto n = [&](size_t i, float d) { return i < c.a.size() ? (float)atof(c.a[i].c_str()) : d; };
    if (c.op == "cap") { props.push_back({"cap" + std::to_string((int)n(3, 1)), n(0, 0), n(1, 0), 0, n(2, 1.2f)}); return true; }
    if (c.op == "hops") { Hops h; h.who = c.a[0]; for (size_t i = 1; i < c.a.size(); i++) h.path.push_back(atoi(c.a[i].c_str())); if (Actor* a = actor(h.who)) { h.from = {a->x, a->lift, a->z}; hops.push_back(h); } return true; }
    if (c.op == "romp") { romp = Romp(); if (c.a[0] != "off" && c.a.size() > 4) { romp.on = true; romp.a = c.a[0]; romp.b = c.a[1]; romp.x = n(2, 0); romp.z = n(3, 0); romp.r = n(4, 2); } return true; }
    return false; }

void Director::layDecks() {   // the place has just been built
    deckY = 0; hops.clear(); romp = Romp(); w.nDecks = 0;
    for (const Prop& q : props) if (q.kind.compare(0, 3, "cap") == 0 && w.nDecks < MAX_DECK) w.decks[w.nDecks++] = {q.x, q.z, q.s, (int8_t)atoi(q.kind.c_str() + 3)}; }

void Director::deckTick() {
    if (!w.nDecks) { deckY = 0; return; } const float to = w.storey(); if (w.p.st == P_DASH && w.p.lvlTo >= 0) deckY = to; else if (deckY > to + .01f) { deckY = std::max(to, deckY - FALLS * std::max(.35f, deckY - to)); if (deckY <= to + .01f) { deckY = to; synthSfx(SFX_LAND, .55f, 0, 1.2f); } } else deckY = to;
    for (size_t i = 0; i < hops.size();) { Hops& h = hops[i]; Actor* a = actor(h.who); if (!a || h.at >= h.path.size()) { hops.erase(hops.begin() + (long)i); continue; }
        const Deck& d = w.decks[std::min(h.path[h.at], w.nDecks - 1)]; h.t += DT_DECK; const float u = clamp(h.t / HOP_T, 0, 1), y = d.h * STOREY; a->x = a->tx = h.from.x + (d.x - h.from.x) * u; a->z = a->tz = h.from.z + (d.z - h.from.z) * u; a->lift = std::max(.001f, h.from.y + (y - h.from.y) * u + HOP_H * 4 * u * (1 - u)); a->yaw = std::atan2(d.x - h.from.x, d.z - h.from.z); a->clip = "run"; a->clipAt = now;
        if (u >= 1) { synthSfx(SFX_LAND, .25f, clamp((d.x - w.p.x) / 9, -1, 1), 1.9f); h.from = {d.x, y, d.z}; h.t = -.10f; if (++h.at >= h.path.size()) { a->clip = a->still = "idle"; a->lift = y; } }
        i++; }
    if (!romp.on) return; romp.t += DT_DECK; const float t = std::fmod(romp.t, ROMP_ALL), way = (int)(romp.t / ROMP_ALL) & 1 ? -1.f : 1.f; if (t < ROMP_RUN) romp.turn += way * ROMP_V * DT_DECK;
    const float y = deckAt(w, romp.x, romp.z) * STOREY, r = romp.r - ROMP_IN; Actor* cat[2] = {actor(romp.a), actor(romp.b)}; if (!cat[0] || !cat[1]) return;
    for (int k = 0; k < 2; k++) { Actor& a = *cat[k]; float an = romp.turn - (k ? way * ROMP_BEHIND : 0), up = 0, r1 = r; std::string clip = "run"; float face = an + way * PI / 2;
        if (t >= ROMP_RUN) { clip = "idle"; face = std::atan2(std::sin(romp.turn - (k ? 0 : way * ROMP_BEHIND)) - std::sin(an), std::cos(romp.turn - (k ? 0 : way * ROMP_BEHIND)) - std::cos(an)); }   // face to face
        if (k && t >= ROMP_LOOK && t < ROMP_OVER) { const float u = (t - ROMP_LOOK) / (ROMP_OVER - ROMP_LOOK); an += way * ROMP_BEHIND * 2 * u; up = .8f * 4 * u * (1 - u); clip = "run"; face = an + way * PI / 2; } else if (k && t >= ROMP_OVER) an += way * ROMP_BEHIND * 2;   // he has leapt over her: now it is she who runs after him
        a.x = a.tx = romp.x + std::sin(an) * r1; a.z = a.tz = romp.z + std::cos(an) * r1; a.lift = y + up + .001f; a.yaw = face; if (a.clip != clip) { a.clip = clip; a.clipAt = now; } }
    if (romp.t - DT_DECK > 0 && std::fmod(romp.t, ROMP_ALL) < std::fmod(romp.t - DT_DECK, ROMP_ALL)) { const std::string was = romp.a; romp.a = romp.b; romp.b = was; romp.turn += way * ROMP_BEHIND; } }   // each in turn

// The robot: up by the next table, down by the edge.
bool Director::deckRoute(float gx, float gz, Input& in, bool& dash) {
    if (!w.nDecks) return false; const Player& p = w.p; dash = false; auto on = [&](float x, float z, int most) { int k = -1; for (int i = 0; i < w.nDecks; i++) { const Deck& d = w.decks[i]; if (d.h <= most && std::hypot(x - d.x, z - d.z) < d.r && (k < 0 || d.h > w.decks[k].h)) k = i; } return k; };
    const int goal = on(gx, gz, 99), here = p.lvl ? on(p.x, p.z, p.lvl) : -1; auto towards = [&](float x, float z) { const float dx = x - p.x, dz = z - p.z, d = std::max(.01f, std::hypot(dx, dz)); in.mx = dx / d; in.mz = dz / d; return d; };
    if (goal == here || goal < here) { if (here < 0) return false; towards(gx, gz); return true; }
    const Deck& n = w.decks[here + 1]; const float d = std::hypot(n.x - p.x, n.z - p.z); if (here < 0 && d > n.r + 1.7f) return routeFlat(n.x, n.z, n.r + 1.3f, in, dash); towards(n.x, n.z); const bool faces = p.dx * in.mx + p.dz * in.mz > .95f; if (here >= 0) { in.mx *= .15f; in.mz *= .15f; }   /* she turns to it, and waits until she can leap again: or she walks off the edge */ dash = p.st == P_FREE && p.dashCd <= 0 && faces && d < n.r + 2.6f; return true; }
}  // namespace sol
