// prompts.h — what the screen calls each control, for whatever is in the player's hands.
//
// Texts never name a key: they say {strike}, {bomb}, {dash}, {walk}, {turn}, {start}, {back}, and spell()
// writes the word for the device in use. Three keys only: X the sword, Z the bomb, SPACE the leap, or O, P, SPACE for whoever walks with WASD
// (the user asked for that). The Sight has no button: it is a thing to pick up (World::gem).
// Buttons are matched by their place on the pad, so the same move is under the same finger everywhere.
#pragma once
#include <cctype>
#include <cstring>
#include <string>
namespace sol {
enum Device { D_KEYS, D_XBOX, D_PS, D_SWITCH, D_COUNT };
struct Prompt { const char* id; const char* en[D_COUNT]; const char* fr[D_COUNT]; };
inline const Prompt PROMPTS[] = {
    {"strike", {"X", "A", "CROSS", "B"}, {"X", "A", "CROIX", "B"}},
    {"bomb", {"Z", "Y", "TRIANGLE", "X"}, {"Z", "Y", "TRIANGLE", "X"}},
    {"dash", {"SPACE", "B", "CIRCLE", "A"}, {"ESPACE", "B", "ROND", "A"}},
    {"walk", {"WASD / arrows", "LEFT STICK", "LEFT STICK", "LEFT STICK"}, {"ZQSD / flèches", "STICK GAUCHE", "STICK GAUCHE", "STICK GAUCHE"}},
    {"turn", {"Q / C", "LB / RB", "L1 / R1", "L / R"}, {"A / C", "LB / RB", "L1 / R1", "L / R"}},
    {"start", {"ESC", "START / MENU", "OPTIONS", "PLUS"}, {"ÉCHAP", "START / MENU", "OPTIONS", "PLUS"}},
    {"back", {"ESC", "BACK / VIEW", "SHARE / CREATE", "MINUS"}, {"ÉCHAP", "BACK / VIEW", "SHARE / CREATE", "MOINS"}},
};
// Two sets of keys, both always alive; KEYSET says which one the screen names. T changes it, and so does using the other one.
//   0: arrows, X sword, Z bomb, SPACE leap     1: WASD, O sword, P bomb, SPACE leap
inline int KEYSET = 0;
// What is printed on each key, by its place on an American keyboard: Z is W in France (main.cpp asks the system, and learns from every key pressed).
inline char PRINTED[27] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
inline std::string letters(const char* places) { std::string o; for (; *places; places++) o += *places >= 'A' && *places <= 'Z' ? PRINTED[*places - 'A'] : *places; return o; }
inline std::string keyWord(const std::string& id, const char* word, bool french) {
    if (id == "strike") return letters(KEYSET ? "O" : "X");
    if (id == "bomb") return letters(KEYSET ? "P" : "Z");
    if (id == "walk") return KEYSET ? letters("WASD") : french ? "FLÈCHES" : "ARROWS";
    if (id == "turn") return letters("Q / C");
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
