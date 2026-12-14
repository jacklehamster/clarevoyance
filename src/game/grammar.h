// grammar.h — text generated from a grammar, for everything villagers say.
//
// A grammar is a table of rules, each a list of alternatives (scene JSON,
// "grammar"). Expanding a text replaces every "#rule#" with one alternative,
// picked by a seeded Rng and itself expanded, and every "{var}" with a value
// supplied by the caller (a name, a direction). "#rule.cap#" capitalises the
// first letter. Same seed, same words — on every platform.
//
//   "greeting": ["Hello, #traveller#.", "Good #time#, #traveller#!"],
//   "traveller": ["traveller", "stranger", "friend"]
#pragma once

#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "rng.h"

namespace cv {

struct JsonValue;

struct Grammar {
    std::unordered_map<std::string, std::vector<std::string>> rules;
    bool has(const std::string& rule) const { return rules.count(rule) != 0; }
};

using GrammarVars = std::map<std::string, std::string>;

// Expand `text`. Unknown rules expand to "((rule))", unknown variables to
// "{var}", so a gap in the data shows up on screen rather than silently.
std::string expand(const Grammar& g, const std::string& text, Rng& rng,
                   const GrammarVars& vars = {});

// Expand one rule (a random alternative of it).
std::string expandRule(const Grammar& g, const std::string& rule, Rng& rng,
                       const GrammarVars& vars = {});

bool readGrammar(const JsonValue& v, Grammar& out, std::string& error);

} // namespace cv
