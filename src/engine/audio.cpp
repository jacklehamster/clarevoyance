// audio.cpp — see audio.h.
#include "audio.h"

#include "speech.h"

#include <SDL.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

// minimp3 (CC0, https://github.com/lieff/minimp3): decodes the music track.
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "third_party/minimp3/minimp3.h"
#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace cv {

namespace {

const int   SAMPLE_RATE = AUDIO_SAMPLE_RATE;
const int   MAX_VOICES  = 48;
const float TWO_PI      = 6.28318530718f;

// Overall levels.
const float MASTER_GAIN = 2.2f;
const float SFX_GAIN    = 0.9f;
const float MUSIC_GAIN  = 0.42f;

// The music track and the spoken voices (mixed after the effects' soft clip).
const char* MUSIC_PATH       = "assets/audio/music.mp3";
const float MUSIC_TRACK_GAIN = 0.35f;
const float MUSIC_FADE_MS    = 1200.0f;   // in when a mood starts, out on Silent
const float VOICE_GAIN       = 0.9f;
const float DUCK_GAIN        = 0.316f;    // -10 dB under a voice
const float DUCK_DOWN_MS     = 150.0f;
const float DUCK_HOLD_MS     = 400.0f;    // after the voice ends
const float DUCK_UP_MS       = 350.0f;

// Positional cues: how far a sound carries, and how wide the stereo field is.
const float HEAR_RANGE  = 22.0f;
const float PAN_WIDTH   = 7.0f;

enum Wave : uint8_t { SINE, TRIANGLE, SQUARE, SAW, NOISE };

struct Voice {
    bool  active = false;
    bool  music = false;
    Wave  wave = SINE;
    float phase = 0.0f;
    float f0 = 440.0f, f1 = 440.0f;   // pitch slides from f0 to f1 over the note
    int   delay = 0;                   // samples before it starts
    int   pos = 0;                     // samples played
    int   len = 1;                     // note length in samples (before release)
    int   attack = 1, release = 1;     // envelope, in samples
    float gain = 0.2f;
    float panL = 0.7f, panR = 0.7f;
    float lp = 1.0f;                   // one-pole low-pass coefficient (1 = open)
    float lpState = 0.0f;
    uint32_t noise = 22222;
    float duty = 0.5f;                 // square wave duty cycle
    float vibrato = 0.0f;              // depth, as a fraction of pitch
};

Voice voices[MAX_VOICES];

// Music track: the whole MP3 in memory, decoded a frame at a time.
std::vector<uint8_t> musicFile;
size_t   musicPos = 0;
mp3dec_t mp3dec;
int16_t  mp3Pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
int      mp3Len = 0, mp3At = 0, mp3Ch = 2;
bool     musicLoaded = false, musicTried = false;
float    musicLevel = 0.0f;               // fade, 0..1

// The current spoken line (44.1 kHz stereo), and the ducking it drives.
std::vector<float> voicePcm;
size_t   voiceAt = 0;
float    duck = 1.0f;
long     sinceVoice = 1L << 30;           // samples since a voice was last heard

std::atomic<bool> mutedFlag{false};
uint32_t audioDevice = 0;

void loadMusic() {
    if (musicTried) return;
    musicTried = true;
    FILE* f = std::fopen(MUSIC_PATH, "rb");
    if (!f) { SDL_Log("Audio: no music track at %s — generative music instead", MUSIC_PATH); return; }
    std::fseek(f, 0, SEEK_END);
    long size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    if (size > 0) {
        musicFile.resize(static_cast<size_t>(size));
        if (std::fread(musicFile.data(), 1, musicFile.size(), f) != musicFile.size()) musicFile.clear();
    }
    std::fclose(f);
    mp3dec_init(&mp3dec);
    musicPos = 0;
    mp3Len = mp3At = 0;
    musicLoaded = !musicFile.empty();
}

// Next stereo frame of the track, looping at the end.
void nextMusic(float& l, float& r) {
    l = r = 0.0f;
    for (int tries = 0; mp3At >= mp3Len && tries < 16; ++tries) {
        if (musicPos >= musicFile.size()) { musicPos = 0; mp3dec_init(&mp3dec); }
        mp3dec_frame_info_t info;
        int n = mp3dec_decode_frame(&mp3dec, musicFile.data() + musicPos,
                                    static_cast<int>(musicFile.size() - musicPos), mp3Pcm, &info);
        if (info.frame_bytes == 0) { musicPos = musicFile.size(); continue; }
        musicPos += static_cast<size_t>(info.frame_bytes);
        mp3Len = n;
        mp3At = 0;
        mp3Ch = info.channels == 1 ? 1 : 2;
    }
    if (mp3At >= mp3Len) return;
    if (mp3Ch == 2) { l = mp3Pcm[2 * mp3At] / 32768.0f; r = mp3Pcm[2 * mp3At + 1] / 32768.0f; }
    else l = r = mp3Pcm[mp3At] / 32768.0f;
    ++mp3At;
}
uint32_t rng = 0x9E3779B9u;
float masterGain = MASTER_GAIN;

uint32_t nextRand() {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng;
}
float rand01() { return (nextRand() & 0xFFFFFF) / 16777216.0f; }

int ms(float milliseconds) { return static_cast<int>(milliseconds * SAMPLE_RATE / 1000.0f); }

float midiHz(float note) { return 440.0f * std::pow(2.0f, (note - 69.0f) / 12.0f); }

struct Note {
    Wave  wave = SINE;
    float f0 = 440, f1 = -1;           // f1 < 0: no slide
    float lengthMs = 100;
    float attackMs = 2, releaseMs = 60;
    float gain = 0.2f;
    float delayMs = 0;
    float lp = 1.0f;
    float duty = 0.5f;
    float vibrato = 0.0f;
};

// Start a voice; steals the quietest-ending one if all are busy.
void spawn(const Note& n, float pan, bool music) {
    int slot = -1;
    for (int i = 0; i < MAX_VOICES; ++i)
        if (!voices[i].active) { slot = i; break; }
    if (slot < 0) {
        int best = 0, bestLeft = 1 << 30;
        for (int i = 0; i < MAX_VOICES; ++i) {
            int left = voices[i].len + voices[i].release - voices[i].pos;
            if (left < bestLeft) { bestLeft = left; best = i; }
        }
        slot = best;
    }
    Voice& v = voices[slot];
    v = Voice{};
    v.active = true;
    v.music = music;
    v.wave = n.wave;
    v.f0 = n.f0;
    v.f1 = n.f1 > 0 ? n.f1 : n.f0;
    v.delay = ms(n.delayMs);
    v.len = ms(n.lengthMs) > 1 ? ms(n.lengthMs) : 1;
    v.attack = ms(n.attackMs) > 1 ? ms(n.attackMs) : 1;
    v.release = ms(n.releaseMs) > 1 ? ms(n.releaseMs) : 1;
    v.gain = n.gain;
    // Constant-power pan.
    const float p = (pan < -1 ? -1 : (pan > 1 ? 1 : pan)) * 0.5f + 0.5f;
    v.panL = std::cos(p * TWO_PI * 0.25f);
    v.panR = std::sin(p * TWO_PI * 0.25f);
    v.lp = n.lp;
    v.duty = n.duty;
    v.vibrato = n.vibrato;
    v.noise = nextRand() | 1u;
}

float sampleVoice(Voice& v) {
    const float t = static_cast<float>(v.pos) / v.len;
    const float freq = (v.f0 + (v.f1 - v.f0) * (t > 1 ? 1 : t))
                     * (1.0f + v.vibrato * std::sin(v.pos * (TWO_PI * 5.5f / SAMPLE_RATE)));
    v.phase += freq / SAMPLE_RATE;
    v.phase -= std::floor(v.phase);
    float s = 0.0f;
    switch (v.wave) {
        case SINE:     s = std::sin(v.phase * TWO_PI); break;
        case TRIANGLE: s = 4.0f * std::fabs(v.phase - 0.5f) - 1.0f; break;
        case SQUARE:   s = v.phase < v.duty ? 0.6f : -0.6f; break;
        case SAW:      s = (2.0f * v.phase - 1.0f) * 0.6f; break;
        case NOISE:
            v.noise ^= v.noise << 13; v.noise ^= v.noise >> 17; v.noise ^= v.noise << 5;
            s = (static_cast<float>(v.noise & 0xFFFF) / 32768.0f - 1.0f) * 0.8f;
            break;
    }
    v.lpState += (s - v.lpState) * v.lp;
    s = v.lpState;

    float env;
    if (v.pos < v.attack) env = static_cast<float>(v.pos) / v.attack;
    else if (v.pos < v.len) env = 1.0f;
    else env = 1.0f - static_cast<float>(v.pos - v.len) / v.release;
    if (env < 0) env = 0;
    // A slight exponential feel on the release.
    return s * env * env * v.gain;
}

// --- Sound effects ------------------------------------------------------------

void playSfx(Sfx sfx, float pitch, float gain, float pan) {
    auto n = [&](Note note) {
        note.f0 *= pitch;
        if (note.f1 > 0) note.f1 *= pitch;
        note.gain *= gain * SFX_GAIN;
        spawn(note, pan, false);
    };
    switch (sfx) {
        case Sfx::Step:
            n({NOISE, 1, -1, 22, 1, 45, 0.22f, 0, 0.18f + rand01() * 0.08f});
            break;
        case Sfx::Blip:
            n({SQUARE, 520, -1, 28, 1, 25, 0.055f, 0, 0.5f, 0.25f});
            break;
        case Sfx::Pickup:
            n({TRIANGLE, 660, -1, 50, 2, 40, 0.22f});
            n({TRIANGLE, 990, -1, 70, 2, 120, 0.22f, 55});
            break;
        case Sfx::Coin:
            n({SQUARE, 988, -1, 60, 1, 20, 0.10f, 0, 1, 0.25f});
            n({SQUARE, 1319, -1, 160, 1, 200, 0.10f, 60, 1, 0.25f});
            break;
        case Sfx::Buy:
            n({SQUARE, 784, -1, 60, 1, 30, 0.09f, 0, 1, 0.25f});
            n({SQUARE, 1047, -1, 60, 1, 30, 0.09f, 70, 1, 0.25f});
            n({SQUARE, 1568, -1, 140, 1, 200, 0.09f, 140, 1, 0.25f});
            break;
        case Sfx::Hurt:
            n({SAW, 520, 110, 230, 2, 80, 0.22f, 0, 0.35f});
            n({NOISE, 1, -1, 90, 1, 80, 0.16f, 0, 0.5f});
            break;
        case Sfx::Hit:
            n({NOISE, 1, -1, 50, 1, 60, 0.22f, 0, 0.6f});
            n({SQUARE, 240, 120, 70, 1, 50, 0.14f, 0, 0.5f});
            break;
        case Sfx::Crit:
            n({NOISE, 1, -1, 60, 1, 70, 0.26f, 0, 0.7f});
            n({SQUARE, 300, 140, 80, 1, 60, 0.16f, 0, 0.5f});
            n({SINE, 1760, 1500, 120, 1, 160, 0.14f, 20});
            break;
        case Sfx::Kill:
            n({NOISE, 1, -1, 260, 2, 200, 0.22f, 0, 0.25f});
            n({TRIANGLE, 600, 90, 320, 2, 120, 0.2f});
            break;
        case Sfx::Swing:
            n({NOISE, 1, -1, 70, 15, 60, 0.12f, 0, 0.35f});
            break;
        case Sfx::Windup:
            n({TRIANGLE, 180, 420, 300, 40, 60, 0.12f, 0, 1, 0.5f, 0.02f});
            break;
        case Sfx::Lunge:
            n({NOISE, 1, -1, 160, 20, 120, 0.16f, 0, 0.12f});
            n({SAW, 160, 90, 150, 5, 80, 0.08f, 0, 0.3f});
            break;
        case Sfx::Shard:
            for (int i = 0; i < 5; ++i)
                n({SINE, midiHz(84.0f + (i == 1 ? 4 : i == 2 ? 7 : i == 3 ? 12 : i == 4 ? 16 : 0)),
                   -1, 140, 2, 700, 0.16f, i * 90.0f});
            n({TRIANGLE, midiHz(72), -1, 900, 200, 900, 0.10f, 80});
            break;
        case Sfx::Heal:
            n({SINE, midiHz(72), -1, 400, 80, 500, 0.12f});
            n({SINE, midiHz(76), -1, 400, 80, 500, 0.10f, 120});
            n({SINE, midiHz(79), -1, 500, 80, 700, 0.10f, 240});
            break;
        case Sfx::Open:
            n({SQUARE, 180, -1, 70, 1, 40, 0.12f, 0, 0.4f});
            n({SQUARE, 270, -1, 120, 1, 120, 0.12f, 80, 0.4f});
            break;
        case Sfx::Death:
            n({TRIANGLE, midiHz(67), -1, 220, 5, 120, 0.2f});
            n({TRIANGLE, midiHz(63), -1, 220, 5, 120, 0.2f, 250});
            n({TRIANGLE, midiHz(58), -1, 700, 5, 700, 0.2f, 500});
            break;
        case Sfx::Menu:
            n({SQUARE, 880, -1, 30, 1, 40, 0.08f, 0, 1, 0.3f});
            break;
        case Sfx::Victory: {
            const float notes[] = {60, 64, 67, 72, 67, 72, 76, 79};
            for (int i = 0; i < 8; ++i)
                n({SQUARE, midiHz(notes[i]), -1, i == 7 ? 700.0f : 120.0f, 2, 300, 0.09f,
                   i * 130.0f, 0.6f, 0.3f});
            n({TRIANGLE, midiHz(48), -1, 1100, 10, 800, 0.16f});
            break;
        }
        case Sfx::Roar:
            n({SAW, 140, 55, 700, 30, 300, 0.22f, 0, 0.18f, 0.5f, 0.04f});
            n({NOISE, 1, -1, 600, 40, 300, 0.14f, 0, 0.08f});
            break;
        case Sfx::Gate:
            n({NOISE, 1, -1, 900, 80, 500, 0.2f, 0, 0.04f});
            n({SAW, 70, 55, 900, 80, 500, 0.1f, 0, 0.1f});
            break;
        case Sfx::Count:
            break;
    }
}

// --- Generative music ------------------------------------------------------------

struct MoodDef {
    float tempo;            // beats per minute
    int   root;             // MIDI note of the key
    int   scale[7];         // intervals of the scale (degrees 0..6)
    int   scaleLen;
    int   progression[4];   // chord roots, as scale degrees, one per bar
    float arpChance;        // per eighth note
    Wave  arpWave;
    float arpGain;
    bool  bass, padOn, drums, bells;
    float bassGain, padGain;
};

const MoodDef MOODS[] = {
    // Silent
    {80, 60, {0, 2, 4, 7, 9}, 5, {0, 0, 0, 0}, 0, SINE, 0, false, false, false, false, 0, 0},
    // Title: slow pads and bells
    {64, 62, {0, 2, 4, 7, 9}, 5, {0, 3, 1, 4}, 0.18f, SINE, 0.05f, true, true, false, true, 0.07f, 0.030f},
    // Wilds: calm pentatonic
    {84, 62, {0, 2, 4, 7, 9}, 5, {0, 3, 4, 2}, 0.42f, TRIANGLE, 0.06f, true, true, false, false, 0.08f, 0.026f},
    // Village: warm major, regular plucks
    {96, 67, {0, 2, 4, 5, 7, 9, 11}, 7, {0, 3, 4, 0}, 0.62f, SQUARE, 0.035f, true, true, false, false, 0.09f, 0.022f},
    // Ruin: sparse natural minor, drone
    {70, 57, {0, 2, 3, 5, 7, 8, 10}, 7, {0, 5, 3, 4}, 0.16f, SINE, 0.06f, true, true, false, true, 0.10f, 0.024f},
    // Combat: driving minor
    {132, 52, {0, 2, 3, 5, 7, 8, 10}, 7, {0, 5, 3, 6}, 0.7f, SQUARE, 0.03f, true, false, true, false, 0.12f, 0.0f},
    // Boss: harmonic minor, heavy
    {140, 50, {0, 2, 3, 5, 7, 8, 11}, 7, {0, 0, 5, 4}, 0.75f, SAW, 0.028f, true, true, true, false, 0.14f, 0.018f},
    // Victory: bright major
    {104, 60, {0, 2, 4, 5, 7, 9, 11}, 7, {0, 4, 5, 3}, 0.6f, SQUARE, 0.035f, true, true, false, true, 0.09f, 0.024f},
};

int currentMood = 0;
int pendingMood = 0;
int stepInBar = 0;              // 16th notes, 0..15
int barIndex = 0;
long samplesToStep = 0;

int degreeNote(const MoodDef& m, int degree, int octave) {
    int len = m.scaleLen;
    int d = ((degree % len) + len) % len;
    int oct = (degree - d) / len;
    return m.root + m.scale[d] + 12 * (octave + oct);
}

void musicStep() {
    if (stepInBar == 0) {
        if (pendingMood != currentMood) { currentMood = pendingMood; barIndex = 0; }
    }
    const MoodDef& m = MOODS[currentMood];
    if (currentMood == 0 || musicLoaded) {   // the track plays instead
        stepInBar = (stepInBar + 1) % 16;
        if (stepInBar == 0) ++barIndex;
        return;
    }
    const float beatMs = 60000.0f / m.tempo;
    const float barMs = beatMs * 4.0f;
    const int chord = m.progression[barIndex % 4];
    const float g = MUSIC_GAIN;

    // Pad: the chord's root, third and fifth, held for the bar.
    if (stepInBar == 0 && m.padOn) {
        for (int k = 0; k < 3; ++k) {
            float hz = midiHz(static_cast<float>(degreeNote(m, chord + k * 2, 0)));
            spawn({TRIANGLE, hz * 1.003f, -1, barMs * 0.92f, barMs * 0.3f, barMs * 0.4f,
                   m.padGain * g, 0, 0.08f}, -0.4f + 0.4f * k, true);
            spawn({TRIANGLE, hz * 0.997f, -1, barMs * 0.92f, barMs * 0.3f, barMs * 0.4f,
                   m.padGain * g, 0, 0.08f}, 0.4f - 0.4f * k, true);
        }
    }
    // Bass: root on beat one, the fifth on beat three (every beat in combat).
    if (m.bass) {
        bool hit = stepInBar == 0 || stepInBar == 8 ||
                   ((currentMood == 5 || currentMood == 6) && stepInBar % 2 == 0);
        if (hit) {
            int deg = (stepInBar == 8) ? chord + 4 : chord;
            float hz = midiHz(static_cast<float>(degreeNote(m, deg, -2)));
            Wave w = currentMood == 6 ? SAW : TRIANGLE;
            float len = (currentMood == 5 || currentMood == 6) ? beatMs * 0.4f : beatMs * 1.6f;
            spawn({w, hz, -1, len, 4, beatMs * 0.3f, m.bassGain * g, 0, 0.12f}, 0, true);
        }
    }
    // Arpeggio: chord tones and passing notes, on eighths, by chance.
    if (stepInBar % 2 == 0 && rand01() < m.arpChance) {
        int offsets[] = {0, 2, 4, 7, 4, 2, 1, 5};
        int deg = chord + offsets[nextRand() % 8];
        float hz = midiHz(static_cast<float>(degreeNote(m, deg, 1)));
        spawn({m.arpWave, hz, -1, beatMs * 0.25f, 2, beatMs * 0.6f, m.arpGain * g, 0,
               m.arpWave == SAW ? 0.25f : 0.6f, 0.35f}, rand01() * 1.2f - 0.6f, true);
    }
    // Bells: rare high notes with a long tail.
    if (m.bells && stepInBar % 4 == 0 && rand01() < 0.14f) {
        float hz = midiHz(static_cast<float>(degreeNote(m, chord + 2 * static_cast<int>(nextRand() % 3), 2)));
        spawn({SINE, hz, -1, 60, 2, beatMs * 3.0f, 0.05f * g, 0}, rand01() * 1.4f - 0.7f, true);
    }
    // Drums.
    if (m.drums) {
        if (stepInBar % 4 == 0)
            spawn({SINE, 150, 45, 90, 1, 60, 0.32f * g, 0}, 0, true);              // kick
        if (stepInBar % 8 == 4)
            spawn({NOISE, 1, -1, 70, 1, 90, 0.16f * g, 0, 0.45f}, 0, true);       // snare
        if (stepInBar % 2 == 1)
            spawn({NOISE, 1, -1, 12, 1, 25, 0.07f * g, 0, 0.9f}, 0.3f, true);     // hat
    }

    stepInBar = (stepInBar + 1) % 16;
    if (stepInBar == 0) ++barIndex;
}

} // namespace

bool Audio::init() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        SDL_Log("Audio: no audio subsystem (%s) — running silent", SDL_GetError());
        return false;
    }
    SDL_AudioSpec want{}, have{};
    want.freq = SAMPLE_RATE;
    want.format = AUDIO_F32SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = &Audio::callback;
    want.userdata = this;
    device_ = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (device_ == 0) {
        SDL_Log("Audio: cannot open a device (%s) — running silent", SDL_GetError());
        return false;
    }
    audioDevice = device_;
    loadMusic();
    speechInstall();
    SDL_PauseAudioDevice(device_, 0);
    return true;
}

void Audio::shutdown() {
    speechStop();
    speechHooks().speak = nullptr;
    speechHooks().speaking = nullptr;
    if (device_) SDL_CloseAudioDevice(device_);
    device_ = 0;
    audioDevice = 0;
}

void Audio::callback(void* user, uint8_t* stream, int len) {
    static_cast<Audio*>(user)->render(reinterpret_cast<float*>(stream),
                                      len / static_cast<int>(2 * sizeof(float)));
}

void Audio::render(float* out, int frames) {
    std::memset(out, 0, static_cast<size_t>(frames) * 2 * sizeof(float));
    const MoodDef* m = &MOODS[currentMood];
    const bool external = speechExternalActive();       // the browser or SAPI is talking
    const float on = masterGain > 0.0f ? 1.0f : 0.0f;   // M mutes the track and voices too
    const float fadeStep = 1.0f / (MUSIC_FADE_MS * SAMPLE_RATE / 1000.0f);
    const float duckDown = (1.0f - DUCK_GAIN) / (DUCK_DOWN_MS * SAMPLE_RATE / 1000.0f);
    const float duckUp = (1.0f - DUCK_GAIN) / (DUCK_UP_MS * SAMPLE_RATE / 1000.0f);
    const long duckHold = static_cast<long>(DUCK_HOLD_MS * SAMPLE_RATE / 1000.0f);
    for (int f = 0; f < frames; ++f) {
        if (--samplesToStep <= 0) {
            musicStep();
            m = &MOODS[currentMood];
            samplesToStep = static_cast<long>(SAMPLE_RATE * 60.0f / m->tempo / 4.0f);
        }
        float l = 0.0f, r = 0.0f;
        for (Voice& v : voices) {
            if (!v.active) continue;
            if (v.delay > 0) { --v.delay; continue; }
            float s = sampleVoice(v);
            l += s * v.panL;
            r += s * v.panR;
            if (++v.pos >= v.len + v.release) v.active = false;
        }
        // Gentle soft clip so stacked sounds never crack.
        l *= masterGain;
        r *= masterGain;
        l = l / (1.0f + std::fabs(l));
        r = r / (1.0f + std::fabs(r));

        // The spoken line.
        float vl = 0.0f, vr = 0.0f;
        const bool talking = external || voiceAt < voicePcm.size();
        if (voiceAt + 1 < voicePcm.size()) { vl = voicePcm[voiceAt]; vr = voicePcm[voiceAt + 1]; }
        if (voiceAt < voicePcm.size()) voiceAt += 2;
        sinceVoice = talking ? 0 : (sinceVoice < (1L << 30) ? sinceVoice + 1 : sinceVoice);
        // Ducking: down while a voice speaks, back up a moment after it ends.
        if (sinceVoice < duckHold) duck = duck - duckDown > DUCK_GAIN ? duck - duckDown : DUCK_GAIN;
        else duck = duck + duckUp < 1.0f ? duck + duckUp : 1.0f;

        // The music track, faded in while a mood plays.
        float ml = 0.0f, mr = 0.0f;
        if (musicLoaded) {
            const float target = currentMood != 0 ? 1.0f : 0.0f;
            if (musicLevel < target) musicLevel = std::min(target, musicLevel + fadeStep);
            else if (musicLevel > target) musicLevel = std::max(target, musicLevel - fadeStep);
            if (musicLevel > 0.0f) {
                nextMusic(ml, mr);
                const float g = MUSIC_TRACK_GAIN * musicLevel * duck;
                ml *= g;
                mr *= g;
            }
        }
        l += (ml + vl * VOICE_GAIN) * on;
        r += (mr + vr * VOICE_GAIN) * on;
        out[2 * f]     = l > 1.0f ? 1.0f : (l < -1.0f ? -1.0f : l);
        out[2 * f + 1] = r > 1.0f ? 1.0f : (r < -1.0f ? -1.0f : r);
    }
}

void Audio::play(const SoundCue& cue, Vec3 listener, Vec3 listenerRight) {
    if (!device_) return;
    float pan = 0.0f, gain = cue.gain;
    if (cue.positional) {
        Vec3 d = cue.pos - listener;
        d.y = 0.0f;
        float dist = length(d);
        if (dist > HEAR_RANGE) return;
        pan = dot(d, listenerRight) / PAN_WIDTH;
        gain *= 1.0f / (1.0f + dist * dist / 60.0f);
    }
    SDL_LockAudioDevice(device_);
    playSfx(cue.sfx, cue.pitch, gain, pan);
    SDL_UnlockAudioDevice(device_);
}

void Audio::cueNow(const SoundCue& cue, float pan) { playSfx(cue.sfx, cue.pitch, cue.gain, pan); }

void Audio::setMoodOffline(Mood mood) {
    loadMusic();
    pendingMood = static_cast<int>(mood);
}

void Audio::restartMusicOffline() {
    loadMusic();
    musicPos = 0;
    mp3Len = mp3At = 0;
    musicLevel = 0.0f;
    mp3dec_init(&mp3dec);
    voicePcm.clear();
    voiceAt = 0;
}

void Audio::speakOffline(const std::string& text, int voice) {
    std::vector<float> pcm;
    if (speechRenderPcm(text, voice, pcm)) { voicePcm.swap(pcm); voiceAt = 0; }
}

void Audio::setMood(Mood mood) {
    if (!device_) return;
    SDL_LockAudioDevice(device_);
    pendingMood = static_cast<int>(mood);
    SDL_UnlockAudioDevice(device_);
}

void Audio::setMuted(bool muted) {
    muted_ = muted;
    mutedFlag = muted;
    if (muted) speechStop();
    if (!device_) return;
    SDL_LockAudioDevice(device_);
    masterGain = muted ? 0.0f : MASTER_GAIN;
    SDL_UnlockAudioDevice(device_);
}

} // namespace cv

namespace cv {

void audioQueueVoicePcm(std::vector<float> stereo) {
    if (audioDevice) SDL_LockAudioDevice(audioDevice);
    voicePcm.swap(stereo);
    voiceAt = 0;
    if (audioDevice) SDL_UnlockAudioDevice(audioDevice);
}

bool audioVoicePlaying() {
    if (audioDevice) SDL_LockAudioDevice(audioDevice);
    const bool playing = voiceAt < voicePcm.size();
    if (audioDevice) SDL_UnlockAudioDevice(audioDevice);
    return playing;
}

bool audioIsMuted() { return mutedFlag.load(); }

bool audioDecodeMp3File(const std::string& path, std::vector<float>& stereo) {
    stereo.clear();
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    std::vector<uint8_t> data;
    std::fseek(f, 0, SEEK_END);
    long size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    if (size > 0) {
        data.resize(static_cast<size_t>(size));
        if (std::fread(data.data(), 1, data.size(), f) != data.size()) data.clear();
    }
    std::fclose(f);
    if (data.empty()) return false;
    // Decode to mono floats at the file's rate (a local decoder: the music's keeps streaming).
    mp3dec_t dec;
    mp3dec_init(&dec);
    std::vector<int16_t> frame(MINIMP3_MAX_SAMPLES_PER_FRAME);
    std::vector<float> mono;
    int rate = 0;
    size_t pos = 0;
    while (pos < data.size()) {
        mp3dec_frame_info_t info;
        int n = mp3dec_decode_frame(&dec, data.data() + pos, static_cast<int>(data.size() - pos),
                                    frame.data(), &info);
        if (info.frame_bytes <= 0) break;
        pos += static_cast<size_t>(info.frame_bytes);
        if (n <= 0) continue;
        if (!rate) rate = info.hz;
        const int ch = info.channels == 2 ? 2 : 1;
        for (int i = 0; i < n; ++i) {
            float s = frame[static_cast<size_t>(i * ch)] / 32768.0f;
            if (ch == 2) s = 0.5f * (s + frame[static_cast<size_t>(i * 2 + 1)] / 32768.0f);
            mono.push_back(s);
        }
    }
    if (mono.empty() || rate <= 0) return false;
    // Linear resample to the mixer rate, duplicated to both channels.
    const double step = static_cast<double>(rate) / SAMPLE_RATE;
    const size_t frames = static_cast<size_t>(static_cast<double>(mono.size()) / step);
    stereo.resize(frames * 2);
    for (size_t i = 0; i < frames; ++i) {
        const double x = static_cast<double>(i) * step;
        const size_t a = static_cast<size_t>(x);
        const size_t b = a + 1 < mono.size() ? a + 1 : a;
        const float t = static_cast<float>(x - static_cast<double>(a));
        const float s = mono[a] + (mono[b] - mono[a]) * t;
        stereo[2 * i] = stereo[2 * i + 1] = s;
    }
    return true;
}

} // namespace cv
