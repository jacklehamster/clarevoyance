// mochi.cpp — see mochi.h.
#include "mochi.h"
#include "dialogue.h"
#include "game_internal.h"
#include "grammar.h"
#include "rng.h"
#include "sprites.h"
#include "text.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

namespace cv {
using namespace gi;

namespace {

// --- Tuning ---------------------------------------------------------------------------
const int   MAX_MAGIC       = 3;
const float STAR_SECONDS    = 7.0f;    // one star of magic comes back
const float SIGHT_SECONDS   = 10.0f;   // foresee
const float FREEZE_SECONDS  = 4.0f;    // freeze nearest
const float FREEZE_ALL_SECONDS = 3.0f; // freeze all
const float LURE_SECONDS    = 8.0f;
const float GUIDE_SECONDS   = 30.0f;
const float SPELL_RANGE     = 9.0f;    // freeze / lure reach this far around Clare
const float LURE_RADIUS     = 11.0f;   // creatures this close to Mochi follow the lure
const float FETCH_RANGE     = 8.0f;
const float SCOUT_RANGE     = 15.0f;
const float MOCHI_SIZE      = 0.62f;
const float MOCHI_SPEED     = 5.4f;
const float FOLLOW_BACK     = 0.85f, FOLLOW_SIDE = 0.5f;
const float GUIDE_LEAD      = 2.6f;
const float ARRIVED         = 4.0f;
const float PAW_SECONDS     = 0.32f;
const int   PAW_LIFE        = 240;
const int   CAST_TICKS      = 36;
const float HALF_PI_F       = 1.5707963f;

enum MochiPose { MP_IDLE, MP_BLINK, MP_WALK, MP_CAST, MP_NAP };

int costOf(const std::string& tool, const std::string& arg) {
    if (tool == "foresee") return 2;
    if (tool == "freeze") return arg == "all" ? 3 : 1;
    if (tool == "lure" || tool == "fetch") return 1;
    if (tool == "heal") return 2;
    return 0;   // guide, scout
}

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool hasWord(const std::string& text, std::initializer_list<const char*> words) {
    for (const char* w : words)
        if (text.find(w) != std::string::npos) return true;
    return false;
}

int countOf(const SimState& state, const char* item) {
    auto it = state.inventory.find(item);
    return it == state.inventory.end() ? 0 : it->second;
}

std::string stateWords(const EnemyAI& ai) {
    switch (ai.state) {
        case Foe::Windup: return "winding up to lunge";
        case Foe::Lunge: return "lunging";
        case Foe::Recover: return ai.frozenUntil ? "frozen" : "dazed";
        case Foe::Chase: return "coming for Clare";
        case Foe::Stagger: return "reeling";
        default: return "wandering";
    }
}

std::string creatureName(const Scene& scene, const EnemyAI& ai) {
    return ai.kind < 0 ? scene.game.boss.name : kindOf(scene.game, ai).name;
}

// Creatures awake and near `at`, nearest first.
std::vector<EntityId> creaturesNear(const SimState& state, Vec3 at, float range) {
    std::vector<std::pair<float, EntityId>> near;
    const float now = timeAt(state.clock.tick);
    for (const auto& kv : state.game.enemies) {
        auto it = state.entities.find(kv.first);
        if (it == state.entities.end()) continue;
        float d = dist2D(motionAt(it->second, now), at);
        if (d <= range) near.push_back({d, kv.first});
    }
    std::sort(near.begin(), near.end());
    std::vector<EntityId> ids;
    for (const auto& p : near) ids.push_back(p.second);
    return ids;
}

void setMochiPose(const Scene& scene, SimState& state, int pose, Diff& out) {
    MochiState& m = state.game.mochi;
    if (m.pose == pose) return;
    m.pose = pose;
    auto it = state.entities.find(m.id);
    if (it == state.entities.end()) return;
    const float now = timeAt(state.clock.tick);
    switch (pose) {
        case MP_IDLE:  setAnimation(it->second, PROP_MOCHI, 1, 0.0f, now); break;
        case MP_BLINK: setAnimation(it->second, PROP_MOCHI + 1, 1, 0.0f, now); break;
        case MP_WALK:  setAnimation(it->second, PROP_MOCHI + 2, 2, 9.0f, now); break;
        case MP_CAST:  setAnimation(it->second, PROP_MOCHI_CAST, 1, 0.0f, now); break;
        default:       setAnimation(it->second, PROP_MOCHI_NAP, 1, 0.0f, now); break;
    }
    emitEntity(scene, state, m.id, out);
}

void spawnPaw(const Scene& scene, SimState& state, Vec3 at, Vec3 dir, Diff& out) {
    const float yaw = std::atan2(dir.x, dir.z);
    Instance p = makeQuad(at + Vec3{0.0f, 0.03f, 0.0f}, {0.34f, 0.34f}, yaw, -HALF_PI_F);
    p.sheet = static_cast<float>(scene.game.propSheet);
    p.tint = {1, 1, 1, 0.9f};
    setAnimation(p, PROP_PAW, 1, 0.0f, 0.0f);
    EntityId id = addEntity(state, p, 0, out);
    state.game.fx.push_back({state.clock.tick + PAW_LIFE, id});
}

void freezeCreature(const Scene& scene, SimState& state, EntityId id, float seconds, Diff& out) {
    GameState& g = state.game;
    auto it = g.enemies.find(id);
    auto ei = state.entities.find(id);
    if (it == g.enemies.end() || ei == state.entities.end()) return;
    EnemyAI& ai = it->second;
    const uint64_t tick = state.clock.tick;
    const float now = timeAt(tick);
    const float s = ai.kind < 0 ? seconds * 0.5f : seconds;   // the Hollow Seer shakes it off
    Vec3 pos = motionAt(ei->second, now);
    pos.y = 0.0f;
    ai.state = Foe::Recover;
    ai.comboLeft = 0;
    ai.until = tick + ticksOf(s);
    ai.frozenUntil = ai.until;
    setMove(ai, ei->second, pos, {0, 0, 0}, now);
    setPose(ai, ei->second, CPOSE_DAZED, now);
    ei->second.tint = {0.55f, 0.85f, 1.5f, 1.0f};
    emitEntity(scene, state, id, out);
    spawnFx(scene, state, PROP_ICE, 1, 0.0f, pos + Vec3{0.0f, 0.0f, 0.05f},
            ai.kind < 0 ? 1.6f : 0.9f, static_cast<int>(ticksOf(s)), out);
}

// Where Mochi would lead for `place`; false if there is nowhere to go.
bool guideGoal(const Scene& scene, const SimState& state, const std::string& place, Vec3 hero,
               Vec3& goal, std::string& name) {
    const WorldGen& world = scene.terrain.world;
    if (!world.enabled) return false;
    std::shared_ptr<const Site> site;
    if (place == "shard") {
        site = world.nearest(SiteKind::Ruin, hero.x, hero.z, 5,
                             [&](const Site& s) { return !ruinLooted(state, s); });
        if (!site) return false;
        goal = {site->entranceX + 0.5f, 0.0f, site->entranceZ + 0.5f};
        name = placeName(scene, *site) + " (where a shard waits)";
        return true;
    }
    if (place == "merchant" || place == "elder") {
        // Someone of that trade already in sight of the world?
        float best = 1e9f;
        const float now = timeAt(state.clock.tick);
        for (const auto& kv : state.game.npcs) {
            if (kv.second.role != place) continue;
            auto it = state.entities.find(kv.first);
            if (it == state.entities.end()) continue;
            Vec3 p = motionAt(it->second, now);
            float d = dist2D(p, hero);
            if (d < best) { best = d; goal = {p.x, 0.0f, p.z}; }
        }
        if (best < 1e8f) { name = "the " + place; return true; }
        site = world.nearest(SiteKind::Village, hero.x, hero.z, 5, [](const Site&) { return true; });
    } else if (place == "village") {
        const uint64_t here = state.game.placeKey;
        site = world.nearest(SiteKind::Village, hero.x, hero.z, 5,
                             [&](const Site& s) { return s.key != here; });
    } else if (place == "spire") {
        site = world.siteAt(0, world.spireRegionZ);
    } else if (place == "home") {
        site = world.siteAt(0, 0);
    }
    if (!site || site->kind == SiteKind::None) return false;
    goal = {site->entranceX + 0.5f, 0.0f, site->entranceZ + 0.5f};
    name = placeName(scene, *site);
    return true;
}

// Carry out one order. The result's words are what the model hears back.
MochiResult castSpell(const Scene& scene, SimState& state, const MochiOrder& o, Vec3 hero, bool alive,
                      Diff& out) {
    GameState& g = state.game;
    MochiState& m = g.mochi;
    const uint64_t tick = state.clock.tick;
    MochiResult r;
    r.callId = o.callId;
    r.tool = o.tool;
    std::string arg = o.arg;
    if (!mochiKnows(o.tool, arg)) {
        r.text = "failed: Mochi knows no spell called '" + o.tool + "'.";
        return r;
    }
    if (!alive) { r.text = "failed: Clare has fallen; Mochi waits by her."; return r; }
    const int cost = costOf(o.tool, arg);
    if (cost > m.magic) {
        char buf[160];
        std::snprintf(buf, sizeof(buf), "failed: not enough magic (Mochi has %d of %d stars, %s needs %d). "
                      "A star comes back every %d seconds.", m.magic, MAX_MAGIC, o.tool.c_str(), cost,
                      static_cast<int>(STAR_SECONDS));
        r.text = buf;
        return r;
    }
    char buf[256];
    if (o.tool == "foresee") {
        m.sightUntil = tick + ticksOf(SIGHT_SECONDS);
        std::snprintf(buf, sizeof(buf), "ok: Mochi lends Clare his sight for %d seconds: she sees %.1f seconds "
                      "ahead, where lunges will land and the path they take.",
                      static_cast<int>(SIGHT_SECONDS), scene.game.foresight[3]);
        r.text = buf;
        cue(out, Sfx::Shard, hero, false, 1.4f, 0.8f);
    } else if (o.tool == "freeze") {
        std::vector<EntityId> near = creaturesNear(state, hero, SPELL_RANGE);
        if (near.empty()) { r.text = "failed: no creature within reach to freeze."; return r; }
        if (arg == "all") {
            for (EntityId id : near) freezeCreature(scene, state, id, FREEZE_ALL_SECONDS, out);
            std::snprintf(buf, sizeof(buf), "ok: froze %d creature%s for %d seconds. Frozen ones are dazed: "
                          "Clare's strikes do double damage.", static_cast<int>(near.size()),
                          near.size() == 1 ? "" : "s", static_cast<int>(FREEZE_ALL_SECONDS));
        } else {
            freezeCreature(scene, state, near[0], FREEZE_SECONDS, out);
            std::snprintf(buf, sizeof(buf), "ok: froze the nearest creature (a %s) for %d seconds. It is dazed: "
                          "strikes do double damage.", creatureName(scene, g.enemies.at(near[0])).c_str(),
                          static_cast<int>(FREEZE_SECONDS));
        }
        r.text = buf;
        cue(out, Sfx::Gate, hero, false, 1.8f, 0.7f);
    } else if (o.tool == "lure") {
        std::vector<EntityId> near = creaturesNear(state, hero, SPELL_RANGE + 2.0f);
        if (near.empty()) { r.text = "failed: no creature near to lure."; return r; }
        // Mochi dashes out beside Clare, away from the nearest creature's line.
        const float now = timeAt(tick);
        Vec3 c = motionAt(state.entities.at(near[0]), now);
        Vec3 d = flat(c - hero);
        float len = length(d);
        Vec3 dir = len > 1e-3f ? d * (1.0f / len) : Vec3{1, 0, 0};
        Vec3 side = {-dir.z, 0.0f, dir.x};
        m.lureAt = hero + side * 3.2f - dir * 0.5f;
        if (scene.terrain.blocksCircle(m.lureAt.x, m.lureAt.z, 0.3f)) m.lureAt = hero - side * 3.2f - dir * 0.5f;
        if (scene.terrain.blocksCircle(m.lureAt.x, m.lureAt.z, 0.3f)) m.lureAt = hero - dir * 2.5f;
        m.lureUntil = tick + ticksOf(LURE_SECONDS);
        std::snprintf(buf, sizeof(buf), "ok: Mochi draws %d creature%s to himself for %d seconds; they lunge at "
                      "him instead and are dazed after (strike them then).", static_cast<int>(near.size()),
                      near.size() == 1 ? "" : "s", static_cast<int>(LURE_SECONDS));
        r.text = buf;
        cue(out, Sfx::Menu, hero, false, 0.7f, 1.0f);
    } else if (o.tool == "guide") {
        Vec3 goal;
        std::string name;
        if (!guideGoal(scene, state, arg, hero, goal, name)) {
            r.text = arg == "shard" ? "failed: Mochi smells no shard left anywhere near."
                                    : "failed: Mochi does not know the way to " + arg + " from here.";
            return r;
        }
        const float d = dist2D(goal, hero);
        if (d < ARRIVED) { r.ok = true; r.text = "ok: Clare is already there: " + name + "."; return r; }
        m.guideTo = goal;
        m.guideUntil = tick + ticksOf(GUIDE_SECONDS);
        m.lureUntil = 0;
        std::snprintf(buf, sizeof(buf), "ok: Mochi runs ahead toward %s, %d steps to the %s, leaving glowing paw "
                      "prints.", name.c_str(), static_cast<int>(d), directionWord(goal.x - hero.x, goal.z - hero.z).c_str());
        r.text = buf;
    } else if (o.tool == "fetch") {
        int coins = 0, hearts = 0, other = 0;
        const float now = timeAt(tick);
        for (auto& kv : state.interact) {
            const Interactable& what = kv.second;
            if (what.item.empty() || !what.role.empty()) continue;
            auto it = state.entities.find(kv.first);
            if (it == state.entities.end()) continue;
            Vec3 p = motionAt(it->second, now);
            if (dist2D(p, hero) > FETCH_RANGE) continue;
            if (what.item == "coin") coins += what.count; else if (what.item == "_hp") ++hearts; else ++other;
            spawnFx(scene, state, PROP_SPARKLE, 1, 0.0f, p, 0.5f, 20, out);
            it->second.pos = {hero.x, it->second.pos.y, hero.z};
            setMotion(it->second, {0, 0, 0}, {0, 0, 0}, now);
            emitEntity(scene, state, kv.first, out);
        }
        if (coins + hearts + other == 0) { r.text = "failed: nothing lying within reach to fetch."; return r; }
        std::snprintf(buf, sizeof(buf), "ok: Mochi fetched %d coin%s%s%s.", coins, coins == 1 ? "" : "s",
                      hearts ? " and a heart" : "", other ? " and the shard from its chest" : "");
        r.text = buf;
    } else if (o.tool == "heal") {
        if (g.hp >= maxHp(scene, state)) { r.text = "failed: Clare is not hurt."; return r; }
        g.hp += 1;
        cue(out, Sfx::Heal, hero, false, 1.2f, 1.0f);
        spawnFx(scene, state, PROP_SPARKLE, 1, 0.0f, hero + Vec3{0.0f, 0.4f, 0.0f}, 0.7f, 30, out);
        std::snprintf(buf, sizeof(buf), "ok: Mochi purrs; Clare mends one heart (%d of %d).", g.hp, maxHp(scene, state));
        r.text = buf;
    } else if (o.tool == "scout") {
        r.text = "ok: " + mochiSituation(scene, state);
    }
    m.magic -= cost;
    if (cost && m.nextStar <= tick) m.nextStar = tick + ticksOf(STAR_SECONDS);
    if (o.tool != "scout" && o.tool != "guide") m.castUntil = tick + CAST_TICKS;
    r.ok = true;
    return r;
}

// The bubble text wrapped by hand into lines of the overlay font.
std::vector<std::string> wrapWords(const std::string& text, float size, float maxW) {
    std::vector<std::string> lines;
    std::string line, word;
    auto flush = [&]() {
        if (word.empty()) return;
        std::string cand = line.empty() ? word : line + " " + word;
        if (!line.empty() && textWidth(cand, size) > maxW) { lines.push_back(line); line = word; }
        else line = cand;
        word.clear();
    };
    for (char c : text) {
        if (c == ' ' || c == '\n') { flush(); if (c == '\n') { lines.push_back(line); line.clear(); } }
        else word += c;
    }
    flush();
    if (!line.empty()) lines.push_back(line);
    return lines;
}

} // namespace

// --- Words ---------------------------------------------------------------------------------

bool mochiKnows(const std::string& tool, std::string& arg) {
    arg = lower(arg);
    if (tool == "freeze") {
        if (arg != "all") arg = "nearest";
        return true;
    }
    if (tool == "guide") {
        if (arg.find("shard") != std::string::npos || arg.find("ruin") != std::string::npos ||
            arg.find("crystal") != std::string::npos) arg = "shard";
        else if (arg.find("spire") != std::string::npos || arg.find("tower") != std::string::npos ||
                 arg.find("boss") != std::string::npos || arg.find("seer") != std::string::npos) arg = "spire";
        else if (arg.find("merchant") != std::string::npos || arg.find("shop") != std::string::npos ||
                 arg.find("charm") != std::string::npos) arg = "merchant";
        else if (arg.find("elder") != std::string::npos) arg = "elder";
        else if (arg.find("home") != std::string::npos) arg = "home";
        else if (arg.find("village") != std::string::npos || arg.find("town") != std::string::npos) arg = "village";
        else arg = "shard";
        return true;
    }
    arg.clear();
    return tool == "foresee" || tool == "lure" || tool == "fetch" || tool == "heal" || tool == "scout";
}

MochiOrder parseWhisper(const std::string& raw) {
    const std::string t = " " + lower(raw) + " ";
    MochiOrder o;
    if (hasWord(t, {"freeze", "frost", "ice", "stop them", "stop it", "hold them", "hold it", "slow"})) {
        o.tool = "freeze";
        o.arg = hasWord(t, {" all", "every", "them", "both"}) ? "all" : "nearest";
    } else if (hasWord(t, {"lure", "distract", "decoy", "bait", "draw them", "draw it", "taunt"})) {
        o.tool = "lure";
    } else if (hasWord(t, {"foresee", "foresight", "future", "vision", "sight", "see further", "see more",
                           "show me what", "lend me", "attacks", "see their", "see them", "before they"})) {
        o.tool = "foresee";
    } else if (hasWord(t, {"heal", "hurt", "mend", "patch", "health", "purr"})) {
        o.tool = "heal";
    } else if (hasWord(t, {"fetch", "grab", "collect", "pick up", "coins", "loot", "bring"})) {
        o.tool = "fetch";
    } else if (hasWord(t, {"where", "guide", "lead", "way to", "take me", "show me", "find", "go to", "path"})) {
        o.tool = "guide";
        o.arg = t;   // mochiKnows narrows it to a place
    } else if (hasWord(t, {"scout", "around", "danger", "what's near", "whats near", "enemies", "look"})) {
        o.tool = "scout";
    }
    if (!o.tool.empty()) mochiKnows(o.tool, o.arg);
    return o;
}

std::string mochiLine(const Scene& scene, const SimState& state, const MochiResult& r, uint64_t seed) {
    Rng rng(hashKey(seed, 0x4d4f4348u));
    GrammarVars v;
    std::string res = r.text;
    if (res.compare(0, 4, "ok: ") == 0) res = res.substr(4);
    if (res.compare(0, 8, "failed: ") == 0) res = res.substr(8);
    if (!res.empty()) res[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(res[0])));
    v["result"] = res;
    v["stars"] = std::to_string(state.game.mochi.magic);
    if (!r.ok) {
        if (r.text.find("magic") != std::string::npos) return expandRule(scene.grammar, "mochi_tired", rng, v);
        return expandRule(scene.grammar, "mochi_cannot", rng, v);
    }
    if (r.tool == "scout") return expandRule(scene.grammar, "mochi_scout", rng, v);
    return expandRule(scene.grammar, "mochi_ok_" + r.tool, rng, v);
}

std::string mochiChat(const Scene& scene, const SimState& state, const std::string& text, uint64_t seed) {
    Rng rng(hashKey(seed, 0x43484154u));
    GrammarVars v;
    v["stars"] = std::to_string(state.game.mochi.magic);
    const std::string t = lower(text);
    if (hasWord(t, {"who are you", "what are you", "your name"})) return expandRule(scene.grammar, "mochi_who", rng, v);
    if (hasWord(t, {"help", "what can you", "spells", "how"})) return expandRule(scene.grammar, "mochi_help", rng, v);
    return expandRule(scene.grammar, "mochi_chat", rng, v);
}

std::string mochiSituation(const Scene& scene, const SimState& state) {
    const GameState& g = state.game;
    const Vec3 hero = heroPos(scene, state);
    const float now = timeAt(state.clock.tick);
    std::string s;
    char buf[200];
    std::snprintf(buf, sizeof(buf), "Clare has %d of %d hearts, %d of %d shards, %d coins. Mochi has %d of %d stars "
                  "of magic.", g.hp, maxHp(scene, state), countOf(state, "shard"), scene.game.shardsToWin,
                  countOf(state, "coin"), g.mochi.magic, MAX_MAGIC);
    s += buf;
    auto site = scene.terrain.world.siteAtCell(static_cast<int>(std::floor(hero.x)),
                                               static_cast<int>(std::floor(hero.z)));
    if (site->kind != SiteKind::None && site->contains(hero.x, hero.z))
        s += " They are in " + placeName(scene, *site) + ".";
    else
        s += " They are on the open road.";
    std::vector<EntityId> near = creaturesNear(state, hero, SCOUT_RANGE);
    if (near.empty()) {
        s += " No creature is near.";
    } else {
        std::snprintf(buf, sizeof(buf), " %d creature%s near:", static_cast<int>(near.size()), near.size() == 1 ? "" : "s");
        s += buf;
        int shown = 0;
        for (EntityId id : near) {
            if (shown++ == 4) { s += " and more"; break; }
            const EnemyAI& ai = g.enemies.at(id);
            Vec3 p = motionAt(state.entities.at(id), now);
            std::snprintf(buf, sizeof(buf), "%s a %s %d steps %s (%s)", shown > 1 ? "," : "",
                          creatureName(scene, ai).c_str(), static_cast<int>(std::lround(dist2D(p, hero))),
                          directionWord(p.x - hero.x, p.z - hero.z).c_str(), stateWords(ai).c_str());
            s += buf;
        }
        s += ".";
    }
    int coins = 0;
    for (const auto& kv : state.interact) {
        if (kv.second.item != "coin" || !kv.second.role.empty()) continue;
        auto it = state.entities.find(kv.first);
        if (it != state.entities.end() && dist2D(motionAt(it->second, now), hero) <= FETCH_RANGE)
            coins += kv.second.count;
    }
    if (coins) { std::snprintf(buf, sizeof(buf), " %d coin%s lie near.", coins, coins == 1 ? "" : "s"); s += buf; }
    if (state.clock.tick < g.mochi.sightUntil) s += " Mochi's sight is lent to Clare.";
    if (state.clock.tick < g.mochi.lureUntil) s += " Mochi is luring.";
    if (state.clock.tick < g.mochi.guideUntil) s += " Mochi is leading the way.";
    return s;
}

// --- The simulation --------------------------------------------------------------------------

int sightTier(const Scene& scene, const SimState& state) {
    if (state.clock.tick < state.game.mochi.sightUntil) return 3;
    return foresightTier(scene, state);
}

Vec3 mochiPos(const SimState& state) {
    auto it = state.entities.find(state.game.mochi.id);
    if (it == state.entities.end()) return {0, 0, 0};
    Vec3 p = motionAt(it->second, timeAt(state.clock.tick));
    p.y = 0.0f;
    return p;
}

Vec3 creatureTarget(const SimState& state, Vec3 pos, Vec3 hero) {
    const MochiState& m = state.game.mochi;
    if (state.clock.tick < m.lureUntil && m.id) {
        Vec3 mp = mochiPos(state);
        if (dist2D(mp, pos) < LURE_RADIUS) return mp;
    }
    return hero;
}

bool mochiStruck(const Scene& scene, SimState& state, Vec3 lungePos, float reach, Diff& out) {
    MochiState& m = state.game.mochi;
    if (state.clock.tick >= m.lureUntil || !m.id) return false;
    Vec3 mp = mochiPos(state);
    if (dist2D(mp, lungePos) > reach + 0.25f) return false;
    m.lureUntil = 0;
    spawnFx(scene, state, PROP_POOF, 4, 14.0f, mp, 0.8f, 18, out);
    cue(out, Sfx::Menu, mp, true, 1.6f, 1.0f);
    // Back at Clare's heel.
    auto it = state.entities.find(m.id);
    if (it != state.entities.end()) {
        Vec3 h = heroPos(scene, state);
        it->second.pos = {h.x - m.trail.x * FOLLOW_BACK, it->second.pos.y, h.z - m.trail.z * FOLLOW_BACK};
        setMotion(it->second, {0, 0, 0}, {0, 0, 0}, timeAt(state.clock.tick));
        emitEntity(scene, state, m.id, out);
    }
    return true;
}

void stepMochi(const Scene& scene, SimState& state, Vec3 hero, bool alive, Diff& out) {
    GameState& g = state.game;
    MochiState& m = g.mochi;
    const uint64_t tick = state.clock.tick;
    const float now = timeAt(tick);
    const float dt = static_cast<float>(SIM_DT);

    // Born beside Clare once the story starts.
    if (!m.id) {
        if (g.title) return;
        Instance cat = propInstance(scene, PROP_MOCHI, hero + Vec3{-0.8f, 0.0f, 0.6f}, MOCHI_SIZE, 1, 0.0f);
        cat.offset = {0.0f, MOCHI_SIZE * 0.42f};
        m.id = addEntity(state, cat, 0, out);
        m.shadow = addShadow(scene, state, m.id, 0.42f, 0, out);
        m.nextStar = 0;
        m.pose = -1;
    }

    // Orders, in the order they came.
    std::vector<MochiOrder> orders;
    orders.swap(m.orders);
    for (const MochiOrder& o : orders) {
        m.results.push_back(castSpell(scene, state, o, hero, alive, out));
        m.ordersDone++;
    }

    // Magic comes back.
    if (m.magic < MAX_MAGIC) {
        if (m.nextStar == 0) m.nextStar = tick + ticksOf(STAR_SECONDS);
        if (tick >= m.nextStar) {
            m.magic++;
            m.nextStar = m.magic < MAX_MAGIC ? tick + ticksOf(STAR_SECONDS) : 0;
        }
    } else {
        m.nextStar = 0;
    }

    // Frost melts.
    for (auto& kv : g.enemies) {
        EnemyAI& ai = kv.second;
        if (ai.frozenUntil && tick >= ai.frozenUntil) {
            ai.frozenUntil = 0;
            auto it = state.entities.find(kv.first);
            if (it != state.entities.end()) { it->second.tint = {1, 1, 1, 1}; emitEntity(scene, state, kv.first, out); }
        }
    }

    // Where Clare is going (Mochi keeps behind her).
    auto hi = state.entities.find(heroOf(scene, state));
    if (hi != state.entities.end()) {
        Vec3 v = flat(hi->second.vel);
        float len = length(v);
        if (len > 0.2f) m.trail = v * (1.0f / len);
    }

    // Where Mochi wants to be.
    auto it = state.entities.find(m.id);
    if (it == state.entities.end()) return;
    Instance& inst = it->second;
    Vec3 pos = motionAt(inst, now);
    pos.y = 0.0f;
    Vec3 goal;
    bool guiding = tick < m.guideUntil;
    if (guiding && dist2D(hero, m.guideTo) < ARRIVED) { m.guideUntil = 0; guiding = false; cue(out, Sfx::Menu, hero, false, 1.3f, 0.8f); }
    if (tick < m.lureUntil) {
        goal = m.lureAt;
    } else if (guiding) {
        Vec3 d = flat(m.guideTo - hero);
        float len = length(d);
        goal = hero + (len > 1e-3f ? d * (GUIDE_LEAD / len) : Vec3{0, 0, 0});
        if (tick >= m.nextPaw) {
            m.nextPaw = tick + ticksOf(PAW_SECONDS);
            Vec3 md = flat(inst.vel);
            float ml = length(md);
            if (ml > 0.5f) spawnPaw(scene, state, pos, md * (1.0f / ml), out);
        }
    } else {
        Vec3 side = {-m.trail.z, 0.0f, m.trail.x};
        goal = hero - m.trail * FOLLOW_BACK + side * FOLLOW_SIDE;
    }
    Vec3 d = flat(goal - pos);
    float dist = length(d);
    Vec3 vel = {0, 0, 0};
    if (dist > 12.0f) {
        // Too far behind: a cat wizard simply appears.
        pos = goal;
        spawnFx(scene, state, PROP_POOF, 4, 14.0f, pos, 0.6f, 18, out);
    } else if (dist > 0.12f) {
        float speed = std::min(MOCHI_SPEED, dist * 4.0f);
        vel = d * (speed / dist);
        // Hold the pace for the next tick only.
        (void)dt;
    }
    inst.pos = {pos.x, inst.pos.y, pos.z};
    setMotion(inst, vel, {0, 0, 0}, now);
    Vec3 fwd, right;
    rigAxes(state.rig, fwd, right);
    const float side = dot(length(vel) > 0.3f ? vel : m.trail, right);
    if (std::fabs(side) > 1e-3f) {
        const bool left = side < 0.0f;
        if (left != m.facingLeft) { m.facingLeft = left; inst.scale.x = left ? -std::fabs(inst.scale.x) : std::fabs(inst.scale.x); }
    }
    emitEntity(scene, state, m.id, out);

    int pose;
    if (tick < m.castUntil) pose = MP_CAST;
    else if (length(vel) > 0.4f) pose = MP_WALK;
    else if (m.magic == 0) pose = MP_NAP;
    else pose = (tick % 211u) < 8u ? MP_BLINK : MP_IDLE;
    setMochiPose(scene, state, pose, out);
}

// --- On screen ------------------------------------------------------------------------------

void showWhisperBox(const Scene& scene, SimState& state, const std::string& typed, bool waiting,
                    uint64_t frame, Diff& out) {
    const char* G = "mochi.whisper";
    uiClearGroup(state, G, out);
    // Time stands still: the world dims.
    uiQuadAt(scene, state, G, scene.ui.sheet, UI_WHITE, OVERLAY_WIDTH * 0.5f, OVERLAY_HEIGHT * 0.5f, 4000.0f,
             OVERLAY_HEIGHT, -6.0f, {0.05f, 0.08f, 0.2f, 0.35f}, out);
    uiFrameAt(scene, state, G, 230.0f, 150.0f, 1050.0f, 262.0f, 5.0f, {1, 1, 1, 0.95f}, out);
    uiQuadAt(scene, state, G, scene.game.propSheet, waiting ? PROP_MOCHI_CAST : PROP_MOCHI, 290.0f, 206.0f,
             80.0f, 80.0f, 6.0f, {1, 1, 1, 1}, out);
    uiTextAt(scene, state, G, waiting ? "Mochi listens..." : "Whisper to Mochi  (Enter: tell him, Esc: never mind)",
             345.0f, 250.0f, 22.0f, 6.0f, {0.75f, 0.85f, 1.0f, 1.0f}, out);
    std::string shown = typed;
    if (!waiting && (frame / 20) % 2 == 0) shown += "_";
    if (waiting) shown = "\"" + typed + "\"" + std::string(1 + (frame / 15) % 3, '.');
    // Keep the end of a long line in view.
    while (textWidth(shown, 30.0f) > 660.0f && shown.size() > 4) shown.erase(0, 1);
    uiTextAt(scene, state, G, shown, 345.0f, 212.0f, 30.0f, 6.0f, {1, 1, 1, 1}, out);
}

void hideWhisperBox(SimState& state, Diff& out) { uiClearGroup(state, "mochi.whisper", out); }

void showMochiSpeech(const Scene& scene, SimState& state, const std::string& said,
                     const std::string& spell, Diff& out) {
    const char* G = "mochi.say";
    uiClearGroup(state, G, out);
    if (said.empty()) return;
    // *stage directions* read better as (stage directions).
    std::string text;
    size_t openAt = std::string::npos;
    for (char c : said) {
        if (c != '*') { text += c; continue; }
        if (openAt == std::string::npos) { openAt = text.size(); text += '('; }
        else { text += ')'; openAt = std::string::npos; }
    }
    if (openAt != std::string::npos) text.erase(openAt, 1);
    // Long answers get smaller type rather than losing their beginning.
    float size = 24.0f, lineH = 28.0f, maxW = 600.0f;
    std::vector<std::string> lines = wrapWords(text, size, maxW);
    if (lines.size() > 4) {
        size = 19.0f; lineH = 22.0f; maxW = 680.0f;
        lines = wrapWords(text, size, maxW);
        if (lines.size() > 6) { lines.resize(6); lines.back() += "..."; }
    }
    const float x0 = 1270.0f - maxW - 120.0f, x1 = 1262.0f;
    // Above the conversation window when one is open, else near the bottom.
    const float lift = state.talk.active ? 160.0f : 0.0f;
    const float top = 150.0f + lift + lines.size() * lineH, bottom = 110.0f + lift;
    const float roof = top + 14.0f + (spell.empty() ? 0.0f : 26.0f);
    uiFrameAt(scene, state, G, x0, bottom, x1, roof, 4.0f, {1, 1, 1, 0.92f}, out);
    if (!spell.empty())
        uiTextAt(scene, state, G, "casts " + spell, x0 + 92.0f, top + 30.0f, 18.0f, 5.0f,
                 {0.55f, 0.9f, 1.0f, 1.0f}, out);
    uiQuadAt(scene, state, G, scene.game.propSheet, PROP_MOCHI, x0 + 44.0f, (top + bottom) * 0.5f + 4.0f,
             68.0f, 68.0f, 5.0f, {1, 1, 1, 1}, out);
    uiTextAt(scene, state, G, "Mochi", x0 + 16.0f, bottom + 30.0f, 18.0f, 5.0f, {1.0f, 0.85f, 0.45f, 1.0f}, out);
    float y = top;
    for (const std::string& l : lines) {
        uiTextAt(scene, state, G, l, x0 + 92.0f, y, size, 5.0f, {1, 1, 1, 1}, out);
        y -= lineH;
    }
}

void hideMochiSpeech(SimState& state, Diff& out) { uiClearGroup(state, "mochi.say", out); }

void showMochiStatus(const Scene& scene, SimState& state, const std::string& status, Diff& out) {
    const char* G = "mochi.status";
    uiClearGroup(state, G, out);
    if (state.game.title || state.game.ending >= 3 || !state.game.mochi.id || status.empty()) return;
    uiTextAt(scene, state, G, status, 136.0f, 548.0f, 16.0f, 3.0f, {0.7f, 0.75f, 0.85f, 0.85f}, out);
}

} // namespace cv
