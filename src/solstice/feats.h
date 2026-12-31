#pragma once
// The achievements of the Steam version: what is earned, and when. Their names, their words and their pictures are made by
// tools/steam/feats.py; `make feats` checks that both lists are the same one.
// WHAT IS SECRET STAYS SECRET: a hidden one says nothing of how it is earned, not even in its own words.
namespace sol {
struct Feat { const char* id; const char* var; int at; };       // var >= at in Director::vars; with no var, the chapter `at` has been reached
const Feat FEATS[] = {
    {"EVE", nullptr, 1}, {"ROAD", nullptr, 2}, {"CAPTAIN", nullptr, 3}, {"SORCERER", nullptr, 4}, {"WAY_HOME", nullptr, 5}, {"HANDS", nullptr, 6}, {"GARDEN", nullptr, 7},
    {"LAKE", nullptr, 8}, {"CITY", nullptr, 9}, {"BRIDGE", nullptr, 10}, {"LIAR", nullptr, 11}, {"CLOCKWORK", nullptr, 12}, {"SOLSTICE", nullptr, 13}, {"NORTH", "feat_end", 1},
    {"IN_TIME", "early", 1}, {"UNHURT", "feat_unhurt", 1}, {"BALCONY", "feat_balcony", 1},
    {"H_LANTERN", "spared", 1}, {"H_CAT", "catfriend", 1}, {"H_NOBODY", "feat_catend", 1}, {"H_DOOR", "feat_untouched", 1}, {"H_LIFE", "lived", 1}, {"H_SNOW", "feat_third", 1}, {"H_SEA", "swim", 1}, {"H_GUARD", "feat_guard", 1}};
const int GUARD_LOST = 5;                                        // defeats against the King, before he is beaten
}  // namespace sol
