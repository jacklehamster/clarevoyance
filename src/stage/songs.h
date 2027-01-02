// songs.h — the songs of Jack Le Hamster in this game. The notes are the composer's
// own files (src/levels/solstice/*.mid, from BeepBox), read as they are: only who
// plays them, and how fast, changes with the place. To change a song, replace its file.
// "Knights from another galaxy" is the main theme: the title, the great duels, the credits.
#pragma once
namespace st {
enum SongVoice { V_LEAD, V_THEME, V_HIGH, V_ARP, V_CHORD, V_BASS, V_COUNT };   // tracks 1 to 6 of the file (these are their names in "Knights")
enum SongId { SONG_KNIGHTS, SONG_CITY, SONG_CASTLE, SONG_GARDEN, SONG_DRAMA, SONG_CORNER, SONG_RAIN, SONG_COUNT };
struct Hit { int key; char what; };                            // what a key of the drum track is: x a skin, o a higher one, h a tick
struct Song { const char *file, *title; int beats, drums; Hit kit[6]; };   // quarters in a bar; the track of its drums, 0 if it has none (then the band has lines of its own)
const Song SONGS[SONG_COUNT] = {
    {"src/levels/solstice/knights.mid", "Knights from another galaxy", 3, 0, {}},
    {"src/levels/solstice/city.mid", "Magnificent City", 4, 5, {{36, 'x'}, {41, 'x'}, {39, 'o'}, {40, 'o'}, {49, 'h'}, {54, 'h'}}},
    // the two files are named after where they are HEARD; their true titles are the other way round (the user, by ear)
    {"src/levels/solstice/castle.mid", "Sewer Garden", 4, 5, {{45, 'x'}, {40, 'h'}, {39, 'o'}, {49, 'h'}, {69, 'h'}}},
    {"src/levels/solstice/garden.mid", "Abandoned Castle", 4, 6, {{0, 'x'}, {84, 'o'}, {36, 'h'}}},
    {"src/levels/solstice/drama.mid", "Drama Queen", 4, 4, {{24, 'x'}, {72, 'x'}, {96, 'o'}, {127, 'h'}}},
    {"src/levels/solstice/corner.mid", "Your Corner of the Galaxy", 6, 4, {{36, 'x'}, {127, 'h'}}},   // Deborah plays it alone on her synthesizer (piano in synth.cpp); and, slowly, in the sea
    {"src/levels/solstice/rain.mid", "Cheeky Rain", 4, 4, {{48, 'x'}, {39, 'o'}, {54, 'h'}, {49, 'h'}, {69, 'h'}}}};
const int BEAT_STEPS = 4;                                      // sixteenths
enum Player { PL_NONE, PL_STRING, PL_BELL, PL_CHOIR, PL_VIOLIN, PL_PAD, PL_BASS, PL_KEYS };
struct Part { Player who; float gain; };
struct Band { SongId song; int start, from, to; float bpm; Part part[V_COUNT]; float drum; const char *skin, *tick; bool mirror; Part twin = {PL_NONE, 0}; int late = 0, up = 0; };   // bars: where it begins, then the part that goes round. twin: somebody who says the first voice again on the other side, so many sixteenths late, so many semitones higher
const Band BANDS[] = {    // the order of the tunes, from TUNE_KNIGHTS on (synth.h)
    // the title: slow, almost a lullaby
    {SONG_KNIGHTS, 0, 0, 224, 108, {{PL_BELL, .026f}, {PL_STRING, .179f}, {PL_CHOIR, .022f}, {PL_STRING, .357f}, {PL_PAD, .045f}, {PL_STRING, .057f}}, 0, "", "", false},
    // Hiri: a procession in a hurry
    {SONG_KNIGHTS, 16, 16, 216, 163, {{PL_VIOLIN, .060f}, {PL_VIOLIN, .086f}, {PL_CHOIR, .030f}, {PL_STRING, .515f}, {PL_PAD, .052f}, {PL_BASS, .077f}}, .17f, "x...o.x...x.", "h...hhh.hhh.", false},
    // Mochi: on tiptoe, plucked, with a bell round its neck
    {SONG_KNIGHTS, 36, 16, 216, 158, {{PL_STRING, .190f}, {PL_BELL, .052f}, {PL_NONE, 0}, {PL_STRING, .560f}, {PL_PAD, .030f}, {PL_STRING, .120f}}, .13f, "x.....o.....", "h..h..h.hh..", false},
    // Spirolo: bells, on ice
    {SONG_KNIGHTS, 84, 16, 216, 170, {{PL_BELL, .050f}, {PL_BELL, .071f}, {PL_VIOLIN, .046f}, {PL_STRING, .547f}, {PL_PAD, .061f}, {PL_BASS, .073f}}, .15f, "x.....x...o.", "h.h.hhh.hhh.", false},
    // the twins: "Cheeky Rain", the tune of their bridge, faster, and in two voices: what one plays, the other says again, higher, on the other side
    {SONG_RAIN, 8, 8, 32, 228, {{PL_VIOLIN, .080f}, {PL_NONE, 0}, {PL_BASS, .150f}, {PL_NONE, 0}, {PL_NONE, 0}, {PL_NONE, 0}}, .24f, "", "", true, {PL_BELL, .046f}, 8, 12},
    // Amblico: slower, more shadow
    {SONG_KNIGHTS, 132, 16, 216, 150, {{PL_VIOLIN, .055f}, {PL_STRING, .270f}, {PL_CHOIR, .046f}, {PL_STRING, .483f}, {PL_PAD, .077f}, {PL_BASS, .088f}}, .17f, "x..o..x..oo.", "h.....h.....", false},
    // the King: everyone
    {SONG_KNIGHTS, 176, 16, 216, 172, {{PL_VIOLIN, .058f}, {PL_VIOLIN, .089f}, {PL_CHOIR, .046f}, {PL_STRING, .483f}, {PL_PAD, .052f}, {PL_BASS, .082f}}, .19f, "x.x.o.x.xoxo", "hhhhhhhhhhhh", false},
    // the credits
    {SONG_KNIGHTS, 64, 0, 224, 100, {{PL_VIOLIN, .037f}, {PL_STRING, .224f}, {PL_CHOIR, .043f}, {PL_STRING, .416f}, {PL_PAD, .064f}, {PL_STRING, .081f}}, 0, "", "", false},
    // the King's city, as one crosses it: bells above, plucked strings below, the drums of a parade far off
    {SONG_CITY, 0, 0, 80, 132, {{PL_BELL, .040f}, {PL_STRING, .300f}, {PL_BELL, .034f}, {PL_STRING, .330f}, {PL_NONE, 0}, {PL_NONE, 0}}, .10f, "", "", false},
    // the garden under it: a harp in a cellar, long voices behind
    {SONG_GARDEN, 0, 0, 56, 118, {{PL_STRING, .340f}, {PL_BELL, .052f}, {PL_STRING, .430f}, {PL_CHOIR, .046f}, {PL_PAD, .046f}, {PL_NONE, 0}}, .07f, "", "", false},
    // the castle: viols and a choir in empty rooms
    {SONG_CASTLE, 0, 8, 56, 112, {{PL_VIOLIN, .060f}, {PL_STRING, .210f}, {PL_BASS, .070f}, {PL_CHOIR, .040f}, {PL_NONE, 0}, {PL_NONE, 0}}, .10f, "", "", false},
    // a creature: "Drama Queen", a little faster than it was written (150), not too much: the user asked for it
    {SONG_DRAMA, 0, 8, 80, 170, {{PL_NONE, 0}, {PL_VIOLIN, .170f}, {PL_BASS, .185f}, {PL_NONE, 0}, {PL_NONE, 0}, {PL_NONE, 0}}, .30f, "", "", false},
    // the same creature, asleep: the same tune, as a music box
    {SONG_DRAMA, 0, 0, 80, 74, {{PL_NONE, 0}, {PL_BELL, .062f}, {PL_STRING, .280f}, {PL_NONE, 0}, {PL_NONE, 0}, {PL_NONE, 0}}, 0, "", "", false},
    // the Captain and his dragon: low strings that march, a horn of voices above
    {SONG_KNIGHTS, 100, 16, 216, 160, {{PL_CHOIR, .044f}, {PL_VIOLIN, .092f}, {PL_NONE, 0}, {PL_STRING, .470f}, {PL_PAD, .056f}, {PL_BASS, .098f}}, .21f, "x..x..o..x..", "h.....h.h...", false},
    // the bridge of the twins: "Cheeky Rain" on a toy piano, at the speed it was written; the high voice well in front of the low one (the user)
    {SONG_RAIN, 0, 0, 32, 206, {{PL_BELL, .110f}, {PL_NONE, 0}, {PL_STRING, .235f}, {PL_NONE, 0}, {PL_NONE, 0}, {PL_NONE, 0}}, .15f, "", "", false},
    // the two of them in the sea: what Deborah played at Clarisse's, slow and low: her keys, a harp, and a bow that sings the tune with her
    {SONG_CORNER, 0, 0, 40, 84, {{PL_KEYS, .058f}, {PL_STRING, .085f}, {PL_PAD, .046f}, {PL_NONE, 0}, {PL_NONE, 0}, {PL_NONE, 0}}, 0, "", "", false, {PL_VIOLIN, .013f}, 0, 0},
    // after a great duel (the user: "la musique après le combat, ça devrait être plus calme"): the tune of the duels, out of breath: a harp, a bell, long voices far away, nobody beats anything
    {SONG_KNIGHTS, 0, 0, 224, 76, {{PL_BELL, .024f}, {PL_STRING, .150f}, {PL_CHOIR, .016f}, {PL_STRING, .250f}, {PL_PAD, .040f}, {PL_NONE, 0}}, 0, "", "", false},
    // the King and Clare, nobody else: the same tune, faster, and bare: one bow, the bass, and a heart that beats. Those who look on hum
    {SONG_KNIGHTS, 176, 16, 216, 186, {{PL_VIOLIN, .096f}, {PL_NONE, 0}, {PL_CHOIR, .062f}, {PL_STRING, .300f}, {PL_NONE, 0}, {PL_BASS, .125f}}, .22f, "x..x........", "............", false}};
const int BAND_COUNT = sizeof BANDS / sizeof *BANDS;
// ---- recordings: the songs whose notes we do not have. Played as they are; only their speed (hence their pitch) and their loudness change.
struct Take { const char *file, *title; float speed, gain; };
const Take TAKES[] = {
    {"src/levels/solstice/army.mp3", "Army of Titanium", 1.06f, 1.50f},      // the Seamstress: a machine
    {"src/levels/solstice/fall.mp3", "Falling from the sky", 1.f, .66f}};   // what is left of the bridge, after the twins; and the record at Clarisse's
const int TAKE_COUNT = sizeof TAKES / sizeof *TAKES;
}  // namespace st
