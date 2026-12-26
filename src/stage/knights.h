// knights.h — "Knights from another galaxy" by Jack Le Hamster. The notes are the
// composer's own file, src/levels/solstice/knights.mid (from BeepBox), read as
// they are; only who plays them changes with the place. To change the song,
// replace the file. Six voices, in 3/4:
#pragma once
namespace st {
enum SongVoice { V_LEAD, V_THEME, V_HIGH, V_ARP, V_CHORD, V_BASS, V_COUNT };   // tracks 1 to 6 of the file
const char* const SONG_FILE = "src/levels/solstice/knights.mid";
const int SONG_BEATS = 3, SONG_STEPS = 12;                     // quarters and sixteenths in a bar
enum Player { PL_NONE, PL_STRING, PL_BELL, PL_CHOIR, PL_VIOLIN, PL_PAD, PL_BASS };
struct Part { Player who; float gain; };
struct Band { int start, from, to; float bpm; Part part[V_COUNT]; float drum; const char *skin, *tick; bool mirror; };   // bars: where it begins, then the part that goes round
const Band BANDS[] = {
    // the title: slow, almost a lullaby
    {0, 0, 224, 108, {{PL_BELL, .026f}, {PL_STRING, .179f}, {PL_CHOIR, .022f}, {PL_STRING, .357f}, {PL_PAD, .045f}, {PL_STRING, .057f}}, 0, "", "", false},
    // Hiri: a procession in a hurry
    {16, 16, 216, 163, {{PL_VIOLIN, .060f}, {PL_VIOLIN, .086f}, {PL_CHOIR, .030f}, {PL_STRING, .515f}, {PL_PAD, .052f}, {PL_BASS, .077f}}, .17f, "x...o.x...x.", "h...hhh.hhh.", false},
    // Mochi: on tiptoe, plucked, with a bell round its neck
    {36, 16, 216, 158, {{PL_STRING, .190f}, {PL_BELL, .052f}, {PL_NONE, 0}, {PL_STRING, .560f}, {PL_PAD, .030f}, {PL_STRING, .120f}}, .13f, "x.....o.....", "h..h..h.hh..", false},
    // Spirolo: bells, on ice
    {84, 16, 216, 170, {{PL_BELL, .050f}, {PL_BELL, .071f}, {PL_VIOLIN, .046f}, {PL_STRING, .547f}, {PL_PAD, .061f}, {PL_BASS, .073f}}, .15f, "x.....x...o.", "h.h.hhh.hhh.", false},
    // the twins: a toy waltz, left, right
    {68, 16, 216, 152, {{PL_BELL, .040f}, {PL_STRING, .300f}, {PL_BELL, .040f}, {PL_STRING, .515f}, {PL_PAD, .037f}, {PL_BASS, .077f}}, .17f, "x.o.o.x.o.o.", "..h.h...h.h.", true},
    // Amblico: slower, more shadow
    {132, 16, 216, 150, {{PL_VIOLIN, .055f}, {PL_STRING, .270f}, {PL_CHOIR, .046f}, {PL_STRING, .483f}, {PL_PAD, .077f}, {PL_BASS, .088f}}, .17f, "x..o..x..oo.", "h.....h.....", false},
    // the King: everyone
    {176, 16, 216, 172, {{PL_VIOLIN, .058f}, {PL_VIOLIN, .089f}, {PL_CHOIR, .046f}, {PL_STRING, .483f}, {PL_PAD, .052f}, {PL_BASS, .082f}}, .19f, "x.x.o.x.xoxo", "hhhhhhhhhhhh", false},
    // the credits
    {64, 0, 224, 100, {{PL_VIOLIN, .037f}, {PL_STRING, .224f}, {PL_CHOIR, .043f}, {PL_STRING, .416f}, {PL_PAD, .064f}, {PL_STRING, .081f}}, 0, "", "", false}};
const int BAND_COUNT = sizeof BANDS / sizeof *BANDS;
}  // namespace st
