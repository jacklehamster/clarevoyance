// grammar.cpp — see grammar.h.
#include "grammar.h"
#include "json.h"

#include <cctype>

namespace cv {

namespace {

// Expansion stops this deep: a rule that refers to itself cannot loop forever.
const int MAX_DEPTH = 12;

std::string expandAt(const Grammar& g, const std::string& text, Rng& rng,
                     const GrammarVars& vars, int depth);

std::string ruleAt(const Grammar& g, const std::string& rule, Rng& rng,
                   const GrammarVars& vars, int depth) {
    auto it = g.rules.find(rule);
    if (it == g.rules.end() || it->second.empty()) return "((" + rule + "))";
    const std::string& pick = it->second[rng.next() % it->second.size()];
    return expandAt(g, pick, rng, vars, depth + 1);
}

std::string expandAt(const Grammar& g, const std::string& text, Rng& rng,
                     const GrammarVars& vars, int depth) {
    if (depth > MAX_DEPTH) return text;
    std::string out;
    out.reserve(text.size());
    size_t i = 0;
    while (i < text.size()) {
        const char c = text[i];
        if (c == '#') {
            size_t end = text.find('#', i + 1);
            if (end == std::string::npos) { out += text.substr(i); break; }
            std::string name = text.substr(i + 1, end - i - 1);
            bool cap = false;
            if (name.size() > 4 && name.compare(name.size() - 4, 4, ".cap") == 0) {
                cap = true;
                name.resize(name.size() - 4);
            }
            std::string word = ruleAt(g, name, rng, vars, depth);
            if (cap && !word.empty())
                word[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(word[0])));
            out += word;
            i = end + 1;
        } else if (c == '{') {
            size_t end = text.find('}', i + 1);
            if (end == std::string::npos) { out += text.substr(i); break; }
            std::string name = text.substr(i + 1, end - i - 1);
            auto v = vars.find(name);
            out += v == vars.end() ? "{" + name + "}" : v->second;
            i = end + 1;
        } else {
            out += c;
            ++i;
        }
    }
    return out;
}

} // namespace

std::string expand(const Grammar& g, const std::string& text, Rng& rng, const GrammarVars& vars) {
    return expandAt(g, text, rng, vars, 0);
}

std::string expandRule(const Grammar& g, const std::string& rule, Rng& rng, const GrammarVars& vars) {
    return ruleAt(g, rule, rng, vars, 0);
}

bool readGrammar(const JsonValue& v, Grammar& out, std::string& error) {
    if (!v.isObject()) { error = "grammar: must be an object of rule: [alternatives]"; return false; }
    for (const auto& kv : v.obj) {
        std::vector<std::string> alts;
        if (kv.second.isArray()) {
            for (const JsonValue& a : kv.second.arr) {
                if (a.type != JsonValue::Type::String) {
                    error = "grammar." + kv.first + ": alternatives must be strings";
                    return false;
                }
                alts.push_back(a.strVal);
            }
        } else if (kv.second.type == JsonValue::Type::String) {
            alts.push_back(kv.second.strVal);
        } else {
            error = "grammar." + kv.first + ": must be a string or an array of strings";
            return false;
        }
        if (alts.empty()) { error = "grammar." + kv.first + ": has no alternatives"; return false; }
        out.rules[kv.first] = std::move(alts);
    }
    return true;
}

} // namespace cv
