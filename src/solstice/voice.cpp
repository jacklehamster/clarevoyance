// voice.cpp — the voices of the White City, in both languages. Clarisse, Deborah and the kind man say their lines WHOLE, in that world only (the user, once they
// had heard them: "j'ai presque envie de repasser White City en entier avec ces voix"); everybody else says the first words of a line, and the rest is only read.
//
// art/solstice/vo_<language>_<hash of the whole line>.mp3, see tools/voices (README.md): a line that is changed loses its voice until it is recorded
// again, and is then simply silent. The embroidered world has no voices, and nobody there speaks aloud, but for ONE: the kind man (HIM), from the first word
// he says on the lake, before the White City, and his lines are said whole (the user's idea). He is not from there. Clare and Desiris stay silent there.
#include <cmath>
#include <cstdio>
#include "../stage/synth.h"
#include "director.h"
using namespace st;
namespace sol {
static const char HIM[] = "doctor";
void Director::voice(const Cmd& c) {
    synthHush(); aloud = false; const std::string who = c.op == "line" || c.op == "asideme" ? "clare" : c.op == "asideher" ? "desiris" : c.a.empty() ? "" : c.a[0]; if (who.empty() || (!real() && who != HIM)) return; const std::string& said = french ? c.fr : c.en; uint32_t h = 2166136261u; for (unsigned char b : said) h = (h ^ b) * 16777619u;
    char path[64]; std::snprintf(path, sizeof path, "art/solstice/vo_%s_%08x%s.mp3", french ? "fr" : "en", h, who == "clare" ? "_c" : who == "desiris" ? "_d" : ""); V3 p{w.p.x, 0, w.p.z}; float pan = 0, gain = 1; if (speaker(who, p)) { const float dx = p.x - w.p.x, dz = p.z - w.p.z, s = dx * std::cos(camYaw) - dz * std::sin(camYaw); pan = std::max(-.45f, std::min(.45f, s * .10f)); gain = 1 / (1 + .012f * (dx * dx + dz * dz)); }
    aloud = synthVoice(path, gain, pan); aloudAt = now; if (aloud && bot) tells("VOICE %s %08x\n", who.c_str(), h); if (!aloud && bot && (who == "clare" || who == "desiris" || who == HIM) && said.find_first_not_of(" .!?") != std::string::npos) tells("MUTE %s %s\n", who.c_str(), said.c_str()); /* the tests look for it */ }
// THE LIPS FOLLOW THE VOICE (the user: "quand Dr. Mad parle, on devrais syncer la voix"), his and everybody's who is heard; what is only read moves no lips then.
bool Director::mouthNow(float& open, float& wide) const { open = wide = 0; if (!aloud) return false; const float s = synthSaid(); synthLips(s < 0 ? (float)(now - aloudAt) : s, open, wide); return true; }
}  // namespace sol
