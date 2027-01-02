// credits.cpp — the end: how the story went, then the music (the user: "faut updater les credits. Y'a beaucoup plus de musique"). All of it is
// theirs, so every song has its line, with the place where it is heard. A song added to songs.h must be given its line here: the compiler asks for it.
#include <cmath>
#include "director.h"
#include "../stage/songs.h"
namespace sol {
using namespace st;
namespace {
const float FIRST_PAGE = 9, MAKERS_PAGE = 10, MUSIC_PAGE = 18, DEMO_PAGE = 20, PAGE_FADE = .8f, LINE_EVERY = .22f, LEAVE_AFTER = 3;   // seconds; the three pages take turns
struct Heard { const char *en, *fr; };
// Who did what. The drawings are made by programs, but somebody looked at every hand and said what was wrong: that is art direction, and it is theirs.
struct Maker { Heard what, who; };
const Maker MAKERS[] = {{{"story, characters and staging", "histoire, personnages et mise en scène"}, {"Vincent", "Vincent"}}, {{"art direction", "direction artistique"}, {"Vincent", "Vincent"}},
    {{"drawings and sets", "dessins et décors"}, {"Claude, under that direction", "Claude, sous cette direction"}}, {{"programming", "programmation"}, {"Claude", "Claude"}}, {{"music", "musique"}, {"Vincent", "Vincent"}}};
const Heard SONG_AT[] = {{"the title, the great duels, this page", "le titre, les grands duels, cette page"}, {"the King's city", "la ville du Roi"}, {"the King's castle", "le château du Roi"}, {"the garden under the city", "le jardin sous la ville"},
    {"the creatures", "les créatures"}, {"Deborah's synthesizer, and the sea", "le synthétiseur de Deborah, et la mer"}, {"the bridge of the two dolls, and their duel", "le pont des deux poupées, et leur duel"}};
const Heard TAKE_AT[] = {{"the Seamstress", "la Couturière"}, {"after the bridge, and Clarisse's record player", "après le pont, et le tourne-disque de Clarisse"}};
static_assert(sizeof SONG_AT / sizeof *SONG_AT == SONG_COUNT && sizeof TAKE_AT / sizeof *TAKE_AT == TAKE_COUNT, "every song is credited");
const V4 GOLDT{.93f, .72f, .38f, 1}, PALE{.95f, .94f, .90f, 1}, DIM{.62f, .68f, .82f, 1}, THREAD{.55f, .85f, 1, 1};
V4 A(V4 c, float a) { c.w *= clamp(a, 0, 1); return c; }
}  // namespace
void Director::goesOn(Frame& f) { if (modeT > LEAVE_AFTER) text(f, 0, 24, 640, 660, demo ? tr("{strike} - Back to the title", "{strike} - Revenir au titre") : tr("{strike} - Continue", "{strike} - Continuer"), A(PALE, .75f + .25f * std::sin((float)now * 3)), 1); }
void Director::creditsUi(Frame& f) {
    f.ui.push_back({0, 0, 1280, 720, 0, 0, 1, 1, {.004f, .007f, .03f, .72f * clamp(modeT * .5f, 0, 1)}, 1, 0});
    if (demo) { const float t = std::fmod(modeT, DEMO_PAGE + MAKERS_PAGE); if (t < DEMO_PAGE) { demoUi(f, t, clamp((DEMO_PAGE - t) / PAGE_FADE, 0, 1)); goesOn(f); return; } }   // the demo has no songs to name and no end: only what is ahead, then who made it
    const float t = demo ? FIRST_PAGE + std::fmod(modeT, DEMO_PAGE + MAKERS_PAGE) - DEMO_PAGE : std::fmod(modeT, FIRST_PAGE + MAKERS_PAGE + MUSIC_PAGE); const int page = t < FIRST_PAGE ? 0 : t < FIRST_PAGE + MAKERS_PAGE ? 1 : 2; const float u = t - (page > 0 ? FIRST_PAGE : 0) - (page > 1 ? MAKERS_PAGE : 0), out = clamp(((page == 0 ? FIRST_PAGE : page == 1 ? MAKERS_PAGE : MUSIC_PAGE) - u) / PAGE_FADE, 0, 1);
    if (page == 1) { text(f, 2, 40, 640, 150, tr("WHO MADE IT", "QUI L'A FAIT"), A(PALE, u * 1.2f * out), 1); int i = 0;
        for (const Maker& m : MAKERS) { const float a = clamp((u - .6f - i * LINE_EVERY * 1.6f) * 1.4f, 0, 1) * out, y = 262 + i++ * 58.f; const std::string what = tr(m.what.en, m.what.fr); const float wide = text(f, 0, 22, 0, 0, what, {0, 0, 0, 0}); text(f, 0, 22, 612 - wide, y, what, A(DIM, a)); f.ui.push_back({636, y - 11, 8, 8, 0, 0, 1, 1, A(THREAD, a), 4, 0}); text(f, 1, 27, 668, y, tr(m.who.en, m.who.fr), A(PALE, a)); } }
    else if (page == 0) { const float s = u * .6f, a = clamp(s - .4f, 0, 1) * out;
        text(f, 2, 64, 640, 250, tr("THE END", "FIN"), A(PALE, a), 1); text(f, 1, 28, 640, 318, tr("Futures refused: ", "Futurs refusés : ") + std::to_string(refused), A(GOLDT, a), 1);
        text(f, 0, 22, 640, 372, refused == 0 ? tr("You really have never been wrong.", "Pas une seule erreur, vraiment.") : tr("None of them happened.", "Aucun n'a eu lieu."), A(DIM, clamp(s - 1.2f, 0, 1) * out), 1);
        const int n = var("threads"); text(f, 0, 21, 640, 420, n >= 20 ? tr("Loose ends: 20 of 20. The reverse is as neat as the front.", "Bouts de fil : 20 sur 20. L'envers est aussi net que l'endroit.") : tr("Loose ends: ", "Bouts de fil : ") + std::to_string(n) + tr(" of 20. They are off the road.", " sur 20. Ils sont à l'écart de la route."), A(THREAD, clamp(s - 1.4f, 0, 1) * out), 1);
        text(f, 2, 24, 640, 510, "CLAREVOYANCE: SOLSTICE", A(PALE, clamp(s - 1.8f, 0, 1) * out), 1); text(f, 0, 20, 640, 544, tr("a world by Vincent, sewn with Claude", "un monde de Vincent, cousu avec Claude"), A(DIM, clamp(s - 1.8f, 0, 1) * out), 1);
        /* the recordings that the voices of the White City were learnt from ask to be named */ const V4 small = A(DIM, .8f * clamp(s - 2.0f, 0, 1) * out);
        text(f, 0, 16, 640, 592, tr("The voices of the White City are synthetic (vidIQ for the three who speak whole lines, Piper for the others). Piper learnt them from recordings under the CC BY 4.0 licence:", "Les voix de la White City sont de synthèse (vidIQ pour les trois qui parlent en entier, Piper pour les autres). Piper les a apprises sur des enregistrements sous licence CC BY 4.0 :"), small, 1);
        text(f, 0, 16, 640, 612, "Multilingual LibriSpeech (MLS)  -  CSTR VCTK Corpus  -  Hi-Fi TTS", small, 1);
    } else { text(f, 2, 40, 640, 150, tr("THE MUSIC", "LA MUSIQUE"), A(PALE, u * 1.2f * out), 1); text(f, 0, 22, 640, 186, tr("all of it by Vincent", "entièrement de Vincent"), A(GOLDT, (u - .3f) * 1.2f * out), 1);
        const int n = SONG_COUNT + TAKE_COUNT; for (int i = 0; i < n; i++) { const char* title = i < SONG_COUNT ? SONGS[i].title : TAKES[i - SONG_COUNT].title; const Heard& at = i < SONG_COUNT ? SONG_AT[i] : TAKE_AT[i - SONG_COUNT]; const float a = clamp((u - .7f - i * LINE_EVERY) * 1.4f, 0, 1) * out, y = 252 + i * 39.f;
            const float wide = text(f, 1, 25, 0, 0, title, {0, 0, 0, 0}); text(f, 1, 25, 612 - wide, y, title, A(PALE, a)); f.ui.push_back({636, y - 11, 8, 8, 0, 0, 1, 1, A(THREAD, a), 4, 0}); text(f, 0, 21, 668, y, tr(at.en, at.fr), A(DIM, a)); } }
    goesOn(f); }
}  // namespace sol
