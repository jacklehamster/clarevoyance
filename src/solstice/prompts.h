// prompts.h — what the screen calls each control, for whatever is in the player's hands.
//
// Texts never name a key: they say {strike}, {bomb}, {dash}, {walk}, {turn}, {start}, {back}, and spell()
// writes the word for the device in use. Three keys only, side by side: X the sword, Z the bomb, SPACE the leap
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
inline std::string BOMB_KEY = "Z";   // what is printed on the key left of X: W on a French keyboard (main.cpp asks the system)
inline std::string spell(const std::string& s, int device, bool french) {
    size_t p = s.find('{'); if (p == std::string::npos) return s;
    std::string o; size_t from = 0;
    for (; p != std::string::npos; p = s.find('{', from)) {
        size_t q = s.find('}', p); if (q == std::string::npos) break;
        const std::string id = s.substr(p + 1, q - p - 1); const char* word = nullptr;
        for (const Prompt& k : PROMPTS) if (id == k.id) word = (french ? k.fr : k.en)[device];
        if (word && device == D_KEYS && id == "bomb") word = BOMB_KEY.c_str();
        o += s.substr(from, p - from); o += word ? std::string(word) : s.substr(p, q + 1 - p); from = q + 1; }   // an unknown one stays as it is: load() reports it
    return o + s.substr(from); }
// Which words are printed on a pad, from its name. Browsers only give the maker's number (054c Sony, 057e Nintendo).
inline Device padNamed(const char* name) {
    std::string n = name ? name : ""; for (char& c : n) c = (char)std::tolower((unsigned char)c);
    auto has = [&](const char* w) { return n.find(w) != std::string::npos; };
    if (has("054c") || has("dualshock") || has("dualsense") || has("playstation") || has("ps4") || has("ps5")) return D_PS;
    if (has("057e") || has("nintendo") || has("joy-con") || has("switch") || n == "pro controller") return D_SWITCH;
    return D_XBOX; }
}  // namespace sol
