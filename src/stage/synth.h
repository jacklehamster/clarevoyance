// synth.h — all sound is made here, no samples: plucked strings, bells, pads,
// drums, a hall around them. Music follows the fight through `intensity`. The
// title, the great duels and the credits play Jack Le Hamster's song (knights.h).
#pragma once
namespace st {
enum Tune { TUNE_NONE, TUNE_DREAM, TUNE_ROAD, TUNE_COURT, TUNE_LAKE, TUNE_BRIDGE, TUNE_MIRROR, TUNE_KING, TUNE_HOME, TUNE_LOOM,
    TUNE_KNIGHTS, TUNE_DUEL_HANDS, TUNE_DUEL_CAT, TUNE_DUEL_ICE, TUNE_DUEL_DOLLS, TUNE_DUEL_GLASS, TUNE_DUEL_KING, TUNE_KNIGHTS_END, TUNE_COUNT };   // from TUNE_KNIGHTS on: one song, a band for each (knights.h, same order)
enum Sfx { SFX_SWING, SFX_LAND, SFX_HIT, SFX_KILL, SFX_HURT, SFX_DASH, SFX_SLIP, SFX_WIND, SFX_STRIKE, SFX_SHOOT, SFX_SLAM, SFX_STEP, SFX_SHATTER, SFX_ICE, SFX_EVADE, SFX_CLANG, SFX_SIGHT, SFX_SIGHT_OFF, SFX_REWIND, SFX_SEW, SFX_VOICE, SFX_UI, SFX_BELL, SFX_HEART,
    SFX_BARE, SFX_SHOE, SFX_JOINT, SFX_TEAR, SFX_DOUSE };              // the other world: a bare foot, a heel, a wheel over a joint of the pavement, cloth that rips
enum Din { DIN_NONE, DIN_ROOM, DIN_STREET };            // what a place sounds like when nobody plays: a hospital ward, a street
bool synthSong(const char* path);                      // the MIDI file of the song; before synthOpen
bool synthOpen();
void synthMusic(int tune);
void synthMood(float intensity, float muffle);        // 0 calm .. 1 battle; muffle 0..1 (the Sight, dreams)
void synthSfx(int s, float gain = 1, float pan = 0, float pitch = 1);
void synthDin(int din, float level = 1);               // it replaces the music there; level 0..1
void synthDread(float level);                         // the night around her: a low thread of sound, wood that creaks, and the music farther away; 0..1
void synthRoll(float speed);                           // a wheelchair, in units a second; to be said again at each tick
void synthMute(bool m);
bool synthMuted();
void synthRender(float* out, int frames);              // interleaved stereo; also used by the audio callback
}  // namespace st
