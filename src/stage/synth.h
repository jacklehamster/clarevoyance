// synth.h — all sound is made here: plucked strings, bells, pads, drums, a hall
// around them. Music follows the fight through `intensity`. The songs are those of
// Jack Le Hamster (songs.h): their notes, and two recordings, the only samples.
#pragma once
#include <vector>
namespace st {
enum Tune { TUNE_NONE, TUNE_DREAM, TUNE_ROAD, TUNE_COURT, TUNE_LAKE, TUNE_BRIDGE, TUNE_MIRROR, TUNE_KING, TUNE_HOME, TUNE_LOOM,
    TUNE_KNIGHTS, TUNE_DUEL_HANDS, TUNE_DUEL_CAT, TUNE_DUEL_ICE, TUNE_DUEL_DOLLS, TUNE_DUEL_GLASS, TUNE_DUEL_KING, TUNE_KNIGHTS_END, TUNE_CITY, TUNE_GARDEN, TUNE_CASTLE, TUNE_BEAST, TUNE_BEAST_ASLEEP, TUNE_DUEL_CHAIN, TUNE_RAIN, TUNE_SEA, TUNE_AFTER, TUNE_DUEL_ALONE,
    TUNE_TAKES, TUNE_ARMY = TUNE_TAKES, TUNE_FALL, TUNE_COUNT };   // from TUNE_KNIGHTS on: a band for each (BANDS in songs.h, same order); from TUNE_TAKES on: the recordings (TAKES)
enum Sfx { SFX_SWING, SFX_LAND, SFX_HIT, SFX_KILL, SFX_HURT, SFX_DASH, SFX_SLIP, SFX_WIND, SFX_STRIKE, SFX_SHOOT, SFX_SLAM, SFX_STEP, SFX_SHATTER, SFX_ICE, SFX_EVADE, SFX_CLANG, SFX_SIGHT, SFX_SIGHT_OFF, SFX_REWIND, SFX_SEW, SFX_VOICE, SFX_UI, SFX_BELL, SFX_HEART,
    SFX_BARE, SFX_SHOE, SFX_JOINT, SFX_TEAR, SFX_DOUSE, SFX_LAUGH, SFX_SHRIEK,
    SFX_ROAR, SFX_FLAME, SFX_FLAP, SFX_CHAIN, SFX_BITE, SFX_SLURP, SFX_MAT, SFX_HARP, SFX_LEAVES, SFX_SPRAY, SFX_PIP, SFX_CLICK, SFX_PURR };              // the other world: a bare foot, a heel, a wheel over a joint of the pavement, cloth that rips
enum Din { DIN_NONE, DIN_ROOM, DIN_STREET, DIN_WAKE, DIN_CAFE, DIN_STUDIO, DIN_HIFI, DIN_MARKET, DIN_PARK, DIN_SEA, DIN_WIND, DIN_HALL, DIN_WIRE, DIN_HOME, DIN_WASH, DIN_FILM, DIN_ARCADE, DIN_LATE };            // what a place sounds like when nobody plays: a hospital ward, a street; or what one hears of oneself, waking up
bool synthSongs();                                    // reads the files of songs.h; before synthOpen
bool synthOpen();
struct SongNote { float beat; int key, track; };
void synthNotes(int song, std::vector<SongNote>& out);   // the notes of one of the songs, as they are written (seep.cpp: the flowers hold them)
void synthMusic(int tune);
void synthMood(float intensity, float muffle);        // 0 calm .. 1 battle; muffle 0..1 (the Sight, dreams)
void synthSfx(int s, float gain = 1, float pan = 0, float pitch = 1);
void synthFlat(float level);                           // one long note, as long as it is asked for: a heart that has stopped, on a machine
void synthDin(int din, float level = 1);               // it replaces the music there; level 0..1
void synthEase(float k);                                  // how much at home she is in that town, 0 to 1: what is strange behind its noises goes away, slowly
void synthBusk(int who, float gain, float pan);        // somebody plays in the street, over there: 0 a guitar, 1 a violin, 2 an electric piano; to be said again at each tick, louder as one comes nearer
void synthDread(float level);                         // the night around her: a low thread of sound, wood that creaks, and the music farther away; 0..1
void synthRoll(float speed);                           // a wheelchair, in units a second; to be said again at each tick
float synthLasts();                                               // how long it lasts, in seconds
float synthSaid();                                                // how many seconds of it have been heard; less than 0: nobody listens (no sound card, a film)
bool synthLips(float at, float& open, float& wide);               // the mouth that says it, after so many seconds: open 0..1, rounded -1 .. 1 drawn wide; false: it is over
bool synthVoice(const char* path, float gain, float pan);   // somebody says a few words (a small mp3 file); false: there is no such file
void synthHush();                                     // and stops, softly
enum Telly { TELLY_OFF, TELLY_ROOM, TELLY_BOX };
void synthTelly(int t);                                // a game is played on a television (relay.cpp): whoever calls now is in the room (TELLY_ROOM) or in the television (TELLY_BOX), whose noises and words come out of its small loudspeaker; its music is never heard (the user: there is none in the White City)
void synthMute(bool m);
void synthPause(bool p);                              // everything goes on, but low; to be said again at each tick
bool synthMuted();
void synthDeaf(bool d);                               // no new noise while a scene is set up again
void synthRender(float* out, int frames);              // interleaved stereo; also used by the audio callback
}  // namespace st
