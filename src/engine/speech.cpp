// speech.cpp — platform text-to-speech for the animals' lines (see speech.h).
//
// Render-side only: wall time, threads and the OS voices are fine here, since
// nothing feeds back into the simulation.
#include "speech.h"
#include "audio.h"

#include <SDL.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>

#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#elif defined(_WIN32)
#include <windows.h>
#include <sapi.h>
#include <chrono>
#include <condition_variable>
#include <mutex>
#pragma comment(lib, "ole32.lib")
#elif defined(__APPLE__)
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

namespace cv {

namespace {

// One voice character per animal. `mac` is a macOS voice (also offered by
// Chrome/Safari on a Mac); `web` lists browser voice names to try first (by
// prefix, then any English voice); the browser takes pitch 0..2 and rate
// 0.1..10; SAPI takes rate and pitch in -10..10.
struct VoiceStyle {
    const char* mac;
    int         macWpm;
    const char* web;        // '|'-separated name prefixes
    float       webPitch, webRate;
    int         sapiRate, sapiPitch;
};

const VoiceStyle STYLES[VOICE_COUNT] = {
    // Rat: high and quick, a schemer
    {"Junior",                  235, "Junior|Microsoft Zira|Google US English",  1.8f, 1.35f,  4,  9},
    // Ox: deep and slow
    {"Ralph",                   125, "Ralph|Microsoft David|Google UK English Male", 0.3f, 0.75f, -4, -10},
    // Tiger: low growl, assured
    {"Rocko (English (US))",    175, "Rocko|Microsoft Mark|Google UK English Male", 0.6f, 1.05f,  1, -6},
    // Rabbit: light and nervous
    {"Flo (English (US))",      215, "Flo|Microsoft Zira|Google US English",     1.5f, 1.25f,  3,  6},
    // Dragon: grand, measured
    {"Daniel (English (UK))",   150, "Daniel|Microsoft George|Google UK English Male", 0.5f, 0.9f, -1, -8},
    // Snake: hushed and slow
    {"Whisper",                 150, "Whisper|Microsoft Hazel|Google UK English Female", 0.8f, 0.85f, -2, -2},
    // Horse: bright, galloping
    {"Fred",                    205, "Fred|Microsoft Mark|Google US English",    1.1f, 1.2f,   2,  2},
    // Goat: bleats
    {"Bahh",                    180, "Bahh|Microsoft Zira|Google US English",    1.3f, 0.95f,  0,  4},
    // Monkey: cheeky, fast
    {"Eddy (English (US))",     230, "Eddy|Microsoft Mark|Google US English",    1.6f, 1.3f,   4,  7},
    // Rooster: shrill
    {"Shelley (English (US))",  220, "Shelley|Microsoft Zira|Google UK English Female", 2.0f, 1.25f, 3, 10},
    // Dog: earnest and steady
    {"Reed (English (US))",     190, "Reed|Microsoft David|Google US English",   0.9f, 1.1f,   1, -2},
    // Pig: jolly and low
    {"Albert",                  165, "Albert|Microsoft David|Google UK English Male", 0.6f, 0.95f, -1, -6},
    // Mochi: old and dry
    {"Grandpa (English (US))",  150, "Grandpa|Microsoft George|Google UK English Male", 0.8f, 0.85f, -3, -3},
};

const VoiceStyle& styleOf(int voice) {
    if (voice < 0 || voice >= VOICE_COUNT) voice = VOICE_MOCHI;
    return STYLES[voice];
}

// Words only: the OS voices read brackets and leading dashes as commands.
std::string cleanText(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    for (char c : in) {
        if (c == '[' || c == ']' || c == '<' || c == '>' || c == '\n' || c == '\r' || c == '\t') c = ' ';
        out += c;
    }
    size_t a = out.find_first_not_of(" -");
    return a == std::string::npos ? std::string() : out.substr(a);
}

#if defined(__EMSCRIPTEN__)

// --- Browser: the Web Speech API ---------------------------------------------------

EM_JS(void, cv_js_speak, (const char* text, const char* names, double pitch, double rate, int idx), {
    try {
        var s = window.speechSynthesis;
        if (!s || typeof SpeechSynthesisUtterance === 'undefined') return;
        var t = UTF8ToString(text);
        var prefs = UTF8ToString(names).split('|');
        var en = s.getVoices().filter(function (v) { return /^en/i.test(v.lang); });
        var pick = null;
        for (var i = 0; i < prefs.length && !pick; ++i) {
            if (!prefs[i]) continue;
            for (var j = 0; j < en.length; ++j)
                if (en[j].name.indexOf(prefs[i]) === 0) { pick = en[j]; break; }
        }
        if (!pick && en.length) pick = en[idx % en.length];
        s.cancel();
        var u = new SpeechSynthesisUtterance(t);
        if (pick) { u.voice = pick; u.lang = pick.lang; } else { u.lang = 'en-US'; }
        u.pitch = pitch; u.rate = rate; u.volume = 1;
        var id = (Module.cvSpeechId = (Module.cvSpeechId | 0) + 1);
        Module.cvSpeaking = 1;
        // A safety net: some browsers never fire onend.
        Module.cvSpeechUntil = Date.now() + 2500 + t.length * 90 / rate;
        u.onend = u.onerror = function () { if (Module.cvSpeechId === id) Module.cvSpeaking = 0; };
        s.speak(u);
    } catch (e) {}
});

EM_JS(int, cv_js_speaking, (), {
    if (!Module.cvSpeaking) return 0;
    if (Date.now() > Module.cvSpeechUntil) { Module.cvSpeaking = 0; return 0; }
    return 1;
});

EM_JS(void, cv_js_stop, (), {
    try {
        Module.cvSpeechId = (Module.cvSpeechId | 0) + 1;
        Module.cvSpeaking = 0;
        if (window.speechSynthesis) window.speechSynthesis.cancel();
    } catch (e) {}
});

EM_JS(void, cv_js_warm, (), {
    // The voice list loads asynchronously: ask early so it is ready.
    try { if (window.speechSynthesis) window.speechSynthesis.getVoices(); } catch (e) {}
});

void speakTts(const std::string& text, int voice) {
    if (audioIsMuted()) return;
    const VoiceStyle& s = styleOf(voice);
    std::string t = cleanText(text);
    if (t.empty()) return;
    cv_js_speak(t.c_str(), s.web, s.webPitch, s.webRate, voice);
}
bool speakingNow() { return cv_js_speaking() != 0 || audioVoicePlaying(); }

#elif defined(_WIN32)

// --- Windows: SAPI, on a thread of its own --------------------------------------

std::mutex              sapiMutex;
std::condition_variable sapiWake;
std::wstring            sapiXml;
long                    sapiRate = 0;
bool                    sapiPending = false;
bool                    sapiStarted = false;
std::atomic<bool>       sapiSpeaking{false};

std::wstring widen(const std::string& s) {
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L' ');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n);
    return w;
}

std::wstring xmlEscape(const std::wstring& s) {
    std::wstring o;
    for (wchar_t c : s) {
        if (c == L'&') o += L"&amp;";
        else if (c == L'<') o += L"&lt;";
        else if (c == L'>') o += L"&gt;";
        else if (c == L'"') o += L"&quot;";
        else o += c;
    }
    return o;
}

void sapiLoop() {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    ISpVoice* v = nullptr;
    if (FAILED(CoCreateInstance(__uuidof(SpVoice), nullptr, CLSCTX_ALL, __uuidof(ISpVoice),
                                reinterpret_cast<void**>(&v))) || !v) {
        SDL_Log("Speech: no SAPI voice");
        CoUninitialize();
        return;
    }
    bool spoke = false;
    for (;;) {
        std::unique_lock<std::mutex> lock(sapiMutex);
        sapiWake.wait_for(lock, std::chrono::milliseconds(30), [] { return sapiPending; });
        if (sapiPending) {
            std::wstring xml = sapiXml;
            long rate = sapiRate;
            sapiPending = false;
            lock.unlock();
            v->SetRate(rate);
            v->Speak(xml.empty() ? L"" : xml.c_str(), SPF_ASYNC | SPF_PURGEBEFORESPEAK | SPF_IS_XML, nullptr);
            spoke = !xml.empty();
            sapiSpeaking = spoke;
            continue;
        }
        lock.unlock();
        SPVOICESTATUS st{};
        if (spoke && SUCCEEDED(v->GetStatus(&st, nullptr)))
            sapiSpeaking = (st.dwRunningState & SPRS_DONE) == 0;
        else
            sapiSpeaking = false;
    }
}

void sapiSay(const std::wstring& xml, long rate) {
    {
        std::lock_guard<std::mutex> lock(sapiMutex);
        if (!sapiStarted) { sapiStarted = true; std::thread(sapiLoop).detach(); }
        sapiXml = xml;
        sapiRate = rate;
        sapiPending = true;
        if (!xml.empty()) sapiSpeaking = true;
    }
    sapiWake.notify_one();
}

void speakTts(const std::string& text, int voice) {
    if (audioIsMuted()) return;
    const VoiceStyle& s = styleOf(voice);
    std::string t = cleanText(text);
    if (t.empty()) return;
    std::wstring xml = L"<pitch absmiddle=\"" + std::to_wstring(s.sapiPitch) + L"\">" +
                       xmlEscape(widen(t)) + L"</pitch>";
    sapiSay(xml, s.sapiRate);
}
bool speakingNow() { return sapiSpeaking.load() || audioVoicePlaying(); }

#elif defined(__APPLE__)

// --- macOS: `say` to a WAV file, played through our own mixer -------------------

std::atomic<unsigned> latestLine{0};
std::atomic<int>      synthesising{0};

void speakTts(const std::string& text, int voice) {
    if (audioIsMuted()) return;
    const unsigned seq = ++latestLine;
    ++synthesising;
    std::thread([text, voice, seq] {
        std::vector<float> pcm;
        bool ok = speechRenderPcm(text, voice, pcm);
        if (ok && seq == latestLine.load() && !audioIsMuted()) audioQueueVoicePcm(std::move(pcm));
        --synthesising;
    }).detach();
}
bool speakingNow() { return synthesising.load() > 0 || audioVoicePlaying(); }

#else

void speakTts(const std::string&, int) {}
bool speakingNow() { return audioVoicePlaying(); }

#endif


// --- Pre-rendered clips (scripts/gen_voices.py) ---------------------------------
// assets/voices/<voice>_<fnv1a32(text)>.mp3: the fixed grammar lines, in a Kokoro
// voice per animal. Lines without a clip (Tryll's live ones) use the platform TTS.

const char* VOICE_CLIP_DIR = "assets/voices/";

std::string clipPath(const std::string& text, int voice) {
    uint32_t h = 0x811C9DC5u;
    for (unsigned char c : text) { h ^= c; h *= 0x01000193u; }
    char name[32];
    std::snprintf(name, sizeof(name), "%d_%08x.mp3", voice, h);
    return std::string(VOICE_CLIP_DIR) + name;
}

bool loadClip(const std::string& text, int voice, std::vector<float>& pcm) {
    if (voice < 0 || voice >= VOICE_COUNT) return false;
    return audioDecodeMp3File(clipPath(text, voice), pcm);
}

void stopTts();

void speakNow(const std::string& text, int voice) {
    if (audioIsMuted()) return;
    std::vector<float> pcm;
    if (loadClip(text, voice, pcm)) {
        stopTts();
        audioQueueVoicePcm(std::move(pcm));
        return;
    }
    speakTts(text, voice);
}

} // namespace

void speechInstall() {
    SpeechHooks& h = speechHooks();
    h.speak = &speakNow;
    h.speaking = &speakingNow;
#if defined(__EMSCRIPTEN__)
    cv_js_warm();
#endif
}

namespace {
void stopTts() {
#if defined(__EMSCRIPTEN__)
    cv_js_stop();
#elif defined(_WIN32)
    if (sapiStarted) sapiSay(L"", 0);
#elif defined(__APPLE__)
    ++latestLine;
#endif
}
} // namespace

void speechStop() {
#if defined(__EMSCRIPTEN__)
    cv_js_stop();
#elif defined(_WIN32)
    if (sapiStarted) sapiSay(L"", 0);
#elif defined(__APPLE__)
    ++latestLine;
#endif
    audioQueueVoicePcm(std::vector<float>());
}

bool speechExternalActive() {
#if defined(__EMSCRIPTEN__)
    return cv_js_speaking() != 0;
#elif defined(_WIN32)
    return sapiSpeaking.load();
#else
    return false;
#endif
}

bool speechRenderPcm(const std::string& text, int voice, std::vector<float>& out) {
    out.clear();
    if (loadClip(text, voice, out)) return true;
#if defined(__APPLE__) && !defined(__EMSCRIPTEN__)
    static std::atomic<unsigned> fileNo{0};
    const VoiceStyle& s = styleOf(voice);
    std::string t = cleanText(text);
    if (t.empty()) return false;
    const char* tmp = getenv("TMPDIR");
    std::string path = std::string(tmp && *tmp ? tmp : "/tmp/") + "/cv_voice_" +
                       std::to_string(getpid()) + "_" + std::to_string(++fileNo) + ".wav";
    std::string rate = std::to_string(s.macWpm);
    const char* argv[] = {"say", "-v", s.mac, "-r", rate.c_str(), "-o", path.c_str(),
                          "--data-format=LEI16@22050", t.c_str(), nullptr};
    pid_t pid;
    if (posix_spawnp(&pid, "say", nullptr, nullptr, const_cast<char* const*>(argv), environ) != 0)
        return false;
    int status = 0;
    waitpid(pid, &status, 0);
    bool ok = WIFEXITED(status) && WEXITSTATUS(status) == 0;
    if (ok) {
        SDL_AudioSpec spec{};
        Uint8* buf = nullptr;
        Uint32 len = 0;
        if (SDL_LoadWAV(path.c_str(), &spec, &buf, &len)) {
            SDL_AudioCVT cvt;
            if (SDL_BuildAudioCVT(&cvt, spec.format, spec.channels, spec.freq,
                                  AUDIO_F32SYS, 2, AUDIO_SAMPLE_RATE) >= 0) {
                std::vector<Uint8> work(static_cast<size_t>(len) * (cvt.len_mult > 0 ? cvt.len_mult : 1));
                SDL_memcpy(work.data(), buf, len);
                cvt.buf = work.data();
                cvt.len = static_cast<int>(len);
                if (cvt.needed == 0 || SDL_ConvertAudio(&cvt) == 0) {
                    const int bytes = cvt.needed ? cvt.len_cvt : static_cast<int>(len);
                    const float* f = reinterpret_cast<const float*>(work.data());
                    out.assign(f, f + bytes / static_cast<int>(sizeof(float)));
                }
            }
            SDL_FreeWAV(buf);
        }
    }
    std::remove(path.c_str());
    return ok && !out.empty();
#else
    (void)text; (void)voice;
    return false;
#endif
}

} // namespace cv
