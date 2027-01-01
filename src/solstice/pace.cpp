// pace.cpp — what is happening to her right now, for scripts/pacing.py (SOL_PACE=1, only with SOL_SHOTS): one line each time it changes. The user: "je
// cherche surtout à avoir un bon pacing… des fois 2 boss arrivent immédiatement l'un après l'autre". It only looks: nothing in the game depends on it.
#include <cmath>
#include <cstdio>
#include "director.h"
#include "waits.h"
using namespace st;
namespace sol {
void Director::pace(bool last) {
    static std::string was, where; static float since = 0; static int letters = 0, lines = 0; static size_t read = (size_t)-1; const float NEAR_TRAP = 14;
    std::string is; const bool walks = waitFor == W_REACH || waitFor == W_NEAR || waitFor == W_ENDING || waitFor == W_EXPLORE;
    if (mode == M_DYING || mode == M_REWIND || mode == M_OVER) is = "again"; else if (mode != M_PLAY) is = "off";
    else if (waitFor == W_FIGHT || w.foes()) { is = "fight"; if (!bossEn.empty()) is = "boss " + bossEn; }
    else if (waitFor == W_LINE) is = "talk"; else if (w.chase || waitFor == W_CATCH) is = "danger";
    else if (walks) { is = "walk"; for (int i = 0; i < w.nTraps; i++) { const Trap& t = w.traps[i]; const float dx = t.x1 - t.x0, dz = t.z1 - t.z0, l = dx * dx + dz * dz, u = l > 0 ? clamp(((w.p.x - t.x0) * dx + (w.p.z - t.z0) * dz) / l, 0, 1) : 0; if (std::hypot(t.x0 + dx * u - w.p.x, t.z0 + dz * u - w.p.z) < NEAR_TRAP) is = "danger"; } }
    else if (waitFor == W_ARCADE || waitFor == W_TELLY || waitFor == W_GAME) is = "walk"; else is = "scene";
    const std::string at = std::to_string(chapter) + " " + (place.empty() ? "road" : place);
    if (is != was || at != where || last) { if (!was.empty()) tells("PACE %s %.1f %.1f %d %d %s\n", where.c_str(), since, now - since, letters, lines, was.c_str()); was = is; where = at; since = now; letters = lines = 0; }
    if (waitFor == W_LINE && pc != read && pc > 0) { read = pc; letters += (int)cmds[pc - 1].fr.size(); lines++; } }
}  // namespace sol
