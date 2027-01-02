// prompts.h — what the screen calls each control, for whatever is in the player's hands.
//
// Texts never name a key: they say {strike}, {bomb}, {dash}, {walk}, {turn}, {start}, {back}, and spell()
// writes the word for the device in use. Three keys only: SPACE the sword, X the leap, Z the bomb, or SPACE, O, P for whoever walks with WASD
// (the user asked for that). The Sight has no button: it is a thing to pick up (World::gem).
// Buttons are matched by their place on the pad, so the same move is under the same finger everywhere.
#pragma once
#include <cctype>
#include <cstring>
#include <string>
namespace sol {
// D_REMOTE: the remote of a television (Dobuki TV; a trial the user asked for, SOL_PAD=remote). Its buttons come as keys (OK is SPACE, play is Z, fast forward is X, rewind is E), so only the words differ
enum Device { D_KEYS, D_XBOX, D_PS, D_SWITCH, D_REMOTE, D_COUNT };
struct Prompt { const char* id; const char* en[D_COUNT]; const char* fr[D_COUNT]; };
inline const Prompt PROMPTS[] = {
    {"strike", {"SPACE", "A", "CROSS", "B", "OK"}, {"ESPACE", "A", "CROIX", "B", "OK"}},
    {"bomb", {"Z", "Y", "TRIANGLE", "X", "PLAY"}, {"Z", "Y", "TRIANGLE", "X", "PLAY"}},
    {"dash", {"X", "B", "CIRCLE", "A", ">>"}, {"X", "B", "ROND", "A", ">>"}},
    {"walk", {"WASD / arrows", "LEFT STICK", "LEFT STICK", "LEFT STICK", "ARROWS"}, {"ZQSD / flèches", "STICK GAUCHE", "STICK GAUCHE", "STICK GAUCHE", "FLÈCHES"}},
    {"turn", {"Q / E", "LB / RB", "L1 / R1", "L / R", "<<"}, {"A / E", "LB / RB", "L1 / R1", "L / R", "<<"}},
    {"start", {"ESC", "START / MENU", "OPTIONS", "PLUS", "BACK"}, {"ÉCHAP", "START / MENU", "OPTIONS", "PLUS", "RETOUR"}},
    {"full", {"F", "RS", "R3", "R STICK", "-"}, {"F", "RS", "R3", "STICK R", "-"}},
    {"back", {"ESC", "BACK / VIEW", "SHARE / CREATE", "MINUS", "BACK"}, {"ÉCHAP", "BACK / VIEW", "SHARE / CREATE", "MOINS", "RETOUR"}},
};
// Two sets of keys, both always alive; KEYSET says which one the screen names. TAB changes it (nextKeys), and so does using the other one.
//   0: arrows, SPACE sword, X leap, Z bomb     1: WASD, SPACE sword, O leap, P bomb
inline int KEYSET = 0;
// What is printed on each key, by its place on an American keyboard: Z is W in France (main.cpp asks the system, and learns from every key pressed).
inline char PRINTED[27] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
// AZERTY or not: the keys are the same ones, under the same fingers; only their names change. 0: nobody knows yet, 1: QWERTY, 2: AZERTY.
inline int LAYOUT = 0;
inline void azerty(bool on) { PRINTED['A' - 'A'] = on ? 'Q' : 'A'; PRINTED['Q' - 'A'] = on ? 'A' : 'Q'; PRINTED['W' - 'A'] = on ? 'Z' : 'W'; PRINTED['Z' - 'A'] = on ? 'W' : 'Z'; }
inline bool namesAzerty() { return PRINTED[0] == 'Q'; }
// The key at `place` prints `letter`: one of the four that move is enough to know the other three.
inline void learned(char place, char letter) {
    if ((place == 'A' && letter == 'Q') || (place == 'Q' && letter == 'A') || (place == 'W' && letter == 'Z') || (place == 'Z' && letter == 'W')) { LAYOUT = 2; azerty(true); return; }
    if (place == letter && (place == 'A' || place == 'Q' || place == 'W')) { LAYOUT = 1; if (namesAzerty()) azerty(false); return; }
    PRINTED[place - 'A'] = letter; }
// TAB: arrows, then WASD, then ZQSD. With the arrows, the letters are those of the keyboard one really has.
inline void nextKeys() { if (!KEYSET) { KEYSET = 1; azerty(false); } else if (!namesAzerty()) azerty(true); else { KEYSET = 0; azerty(LAYOUT == 2); } }
inline std::string letters(const char* places) { std::string o; for (; *places; places++) o += *places >= 'A' && *places <= 'Z' ? PRINTED[*places - 'A'] : *places; return o; }
inline std::string keyWord(const std::string& id, const char* word, bool french) {
    if (id == "dash") return letters(KEYSET ? "O" : "X");
    if (id == "bomb") return letters(KEYSET ? "P" : "Z");
    if (id == "walk") return KEYSET ? letters("WASD") : french ? "FLÈCHES" : "ARROWS";
    if (id == "turn") return letters("Q / E");
    return word; }
inline std::string spell(const std::string& s, int device, bool french) {
    size_t p = s.find('{'); if (p == std::string::npos) return s;
    std::string o; size_t from = 0;
    for (; p != std::string::npos; p = s.find('{', from)) {
        size_t q = s.find('}', p); if (q == std::string::npos) break;
        const std::string id = s.substr(p + 1, q - p - 1); const char* word = nullptr;
        for (const Prompt& k : PROMPTS) if (id == k.id) word = (french ? k.fr : k.en)[device];
        o += s.substr(from, p - from); o += word ? device == D_KEYS ? keyWord(id, word, french) : std::string(word) : s.substr(p, q + 1 - p); from = q + 1; }   // an unknown one stays as it is: load() reports it
    return o + s.substr(from); }
// Which words are printed on a pad, from its name. Browsers only give the maker's number (054c Sony, 057e Nintendo).
inline Device padNamed(const char* name) {
    std::string n = name ? name : ""; for (char& c : n) c = (char)std::tolower((unsigned char)c);
    auto has = [&](const char* w) { return n.find(w) != std::string::npos; };
    if (has("054c") || has("dualshock") || has("dualsense") || has("playstation") || has("ps4") || has("ps5")) return D_PS;
    if (has("057e") || has("nintendo") || has("joy-con") || has("switch") || n == "pro controller") return D_SWITCH;
    return D_XBOX; }
}  // namespace sol
