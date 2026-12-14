// game.cpp — see game.h.
#include "game.h"
#include "dialogue.h"
#include "events.h"
#include "json.h"
#include "mochi.h"
#include "rng.h"
#include "sprites.h"
#include "text.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace cv {

namespace gi {

constexpr float HALF_PI = 1.5707963f;

// --- Timing (ticks at 60 Hz) and feel -------------------------------------------
const int STRIKE_COOLDOWN = 22;     // between swings
const int STRIKE_POSE     = 10;     // the strike pose shows this long
const int SLASH_TICKS     = 9;
const float STRIKE_REACH  = 0.55f;  // the swing is centred this far ahead...
const float STRIKE_RADIUS = 0.85f;  // ...and catches anything this close to that point
const int INVULN_TICKS    = 72;     // after a hit
const int HURT_TICKS      = 14;
const int BLINK_TICKS     = 6;
const int DEATH_TICKS     = 150;
const int RESPAWN_INVULN  = 120;
const int STAGGER_TICKS   = 11;
const float STAGGER_SPEED = 2.4f;
const int STEP_TICKS      = 19;     // footsteps
const int POOF_TICKS      = 18;
const int ENDING_DELAY    = 100;    // from the boss's fall to the epilogue
const int COMBAT_LINGER   = 180;    // combat music outlasts the fight by this
const float SHIM_RANGE    = 15.0f;  // creatures further than this get no shim
const float SHIM_MIN_GAP  = 0.15f;  // a shim on top of its creature is hidden
const float COMBAT_RANGE  = 14.0f;
const float PLAYER_RADIUS = 0.28f;
const float NPC_FACE_RANGE = 3.0f;

// Sizes on screen (world units).
const Vec2 PERSON_SCALE = {0.72f, 1.08f};
const float SHADOW_ALPHA = 0.5f;

// HUD layout (overlay units).
const float HUD_ICON = 34.0f, HUD_GAP = 38.0f, HUD_X = 44.0f, HUD_TOP = 688.0f;

const Vec4 WHITE = {1, 1, 1, 1};
const Vec4 SHIM_TINT = {0.55f, 0.85f, 1.0f, 1.0f};
const Vec4 FLASH_TINT = {2.4f, 2.4f, 2.4f, 1.0f};

float timeAt(uint64_t tick) { return static_cast<float>(static_cast<double>(tick) * SIM_DT); }
uint64_t ticksOf(float seconds) {
    long t = std::lround(seconds * 60.0f);
    return static_cast<uint64_t>(t < 1 ? 1 : t);
}

float dist2D(Vec3 a, Vec3 b) {
    float dx = a.x - b.x, dz = a.z - b.z;
    return std::sqrt(dx * dx + dz * dz);
}

Vec3 flat(Vec3 v) { return {v.x, 0.0f, v.z}; }

void cue(Diff& out, Sfx sfx, Vec3 where, bool positional = true, float pitch = 1.0f, float gain = 1.0f) {
    SoundCue c;
    c.sfx = sfx; c.pos = where; c.positional = positional; c.pitch = pitch; c.gain = gain;
    out.sounds.push_back(c);
}

EntityId heroOf(const Scene& scene, const SimState& state) { return playerOf(scene, state); }

Vec3 heroPos(const Scene& scene, const SimState& state) {
    auto it = state.entities.find(heroOf(scene, state));
    if (it == state.entities.end()) return {0, 0, 0};
    return motionAt(it->second, timeAt(state.clock.tick));
}

const EnemyKind& kindOf(const GameConfig& g, const EnemyAI& ai) {
    return ai.kind < 0 ? g.boss : g.kinds[ai.kind];
}

uint32_t aiRand(EnemyAI& ai) { ai.rng = mix64(ai.rng); return static_cast<uint32_t>(ai.rng >> 32); }
float aiRange(EnemyAI& ai, float lo, float hi) {
    return lo + (hi - lo) * (static_cast<float>(aiRand(ai) >> 8) * (1.0f / 16777216.0f));
}

// "0.45 s", "1.7 s": seconds with no trailing zeros.
std::string secondsText(float seconds) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.2f", seconds);
    std::string t = buf;
    while (!t.empty() && t.back() == '0') t.pop_back();
    if (!t.empty() && t.back() == '.') t.pop_back();
    return t + " s";
}

std::string placeName(const Scene& scene, const Site& site) {
    Rng r(hashKey(site.key, 0x4E414D45u));
    const char* rule = "village_name";
    if (site.rx == 0 && site.rz == 0) rule = "home_name";
    else if (site.kind == SiteKind::Ruin) rule = "ruin_name";
    else if (site.kind == SiteKind::Shrine) rule = "shrine_name";
    else if (site.kind == SiteKind::Spire) rule = "spire_name";
    return expandRule(scene.grammar, rule, r);
}

std::string personName(const Scene& scene, uint64_t key, const std::string& role) {
    Rng r(hashKey(key, 0x50455253u));
    std::string name = expandRule(scene.grammar, "person_name", r);
    if (role == "elder") return "Elder " + name;
    return name;
}

// --- Creatures ----------------------------------------------------------------------

void setPose(EnemyAI& ai, Instance& inst, int pose, float now) {
    if (ai.pose == pose) return;
    ai.pose = pose;
    int count = 1;
    float fps = 0.0f;
    if (pose == CPOSE_IDLE0) { count = 2; fps = 3.0f; }
    else if (pose == CPOSE_MOVE0) { count = 2; fps = 9.0f; }
    setAnimation(inst, creatureFrame(ai.variant, pose), count, fps, now);
    ai.dirty = true;
}

void setMove(EnemyAI& ai, Instance& inst, Vec3 pos, Vec3 vel, float now) {
    inst.pos = pos;
    setMotion(inst, vel, {0, 0, 0}, now);
    ai.dirty = true;
}

// How far along a straight line a body of radius r gets before a wall.
Vec3 clipToWalls(const Scene& scene, Vec3 from, Vec3 to, float r) {
    Vec3 d = to - from;
    float len = length(flat(d));
    if (len < 1e-4f) return from;
    int steps = static_cast<int>(len / 0.1f) + 1;
    Vec3 last = from;
    for (int i = 1; i <= steps; ++i) {
        Vec3 p = from + d * (static_cast<float>(i) / steps);
        if (scene.terrain.blocksCircle(p.x, p.z, r)) return last;
        last = p;
    }
    return to;
}

void beginWindup(const Scene& scene, const EnemyKind& k, EnemyAI& ai, Instance& inst,
                 Vec3 pos, Vec3 player, uint64_t tick, float windup) {
    const float now = timeAt(tick);
    Vec3 dir = flat(player - pos);
    float d = length(dir);
    dir = d > 1e-4f ? dir * (1.0f / d) : ai.faceDir;
    // Aim through the player and a little past, no further than the lunge carries.
    float reach = std::min(d + 0.8f, k.lungeDist);
    Vec3 target = pos + dir * reach;
    ai.lungeFrom = pos;
    ai.lungeTo = clipToWalls(scene, pos, target, k.radius * 0.8f);
    ai.faceDir = dir;
    ai.state = Foe::Windup;
    ai.until = tick + ticksOf(windup);
    setMove(ai, inst, pos, {0, 0, 0}, now);
    setPose(ai, inst, CPOSE_WINDUP, now);
}

} // namespace gi
using namespace gi;

uint32_t stepEnemyCore(const Scene& scene, EnemyAI& ai, Instance& inst, Vec3 player, uint64_t tick) {
    const GameConfig& g = scene.game;
    const EnemyKind& k = kindOf(g, ai);
    const float now = timeAt(tick);
    const float dt = static_cast<float>(SIM_DT);
    Vec3 pos = motionAt(inst, now);
    pos.y = 0.0f;
    Vec3 toPlayer = flat(player - pos);
    const float dist = length(toPlayer);
    uint32_t ev = 0;

    // A moving body stops (axis by axis) rather than walk into a wall.
    auto keepOutOfWalls = [&]() {
        Vec3 v = inst.vel;
        if (v.x == 0.0f && v.z == 0.0f) return;
        const float r = k.radius * 0.8f;
        Vec3 nv = v;
        if (nv.x != 0.0f && scene.terrain.blocksCircle(pos.x + nv.x * dt, pos.z, r)) nv.x = 0.0f;
        if (nv.z != 0.0f && scene.terrain.blocksCircle(pos.x + nv.x * dt, pos.z + nv.z * dt, r)) nv.z = 0.0f;
        if (nv.x != v.x || nv.z != v.z) {
            setMove(ai, inst, pos, nv, now);
            if (nv.x == 0.0f && nv.z == 0.0f) setPose(ai, inst, CPOSE_IDLE0, now);
        }
    };

    switch (ai.state) {
        case Foe::Idle:
            if (dist < k.aggro) {
                ai.state = Foe::Chase;
                ai.nextThink = tick;
                ev |= ENEMY_NOTICED;
                // Fall into the chase on the next tick.
            } else if (tick >= ai.nextThink) {
                Vec3 target = ai.home + Vec3{aiRange(ai, -2.0f, 2.0f), 0.0f, aiRange(ai, -2.0f, 2.0f)};
                Vec3 dir = flat(target - pos);
                float len = length(dir);
                if (len > 0.4f && (aiRand(ai) % 3u) != 0) {
                    dir = dir * (1.0f / len);
                    ai.faceDir = dir;
                    setMove(ai, inst, pos, dir * (k.speed * 0.35f), now);
                    setPose(ai, inst, CPOSE_MOVE0, now);
                } else {
                    setMove(ai, inst, pos, {0, 0, 0}, now);
                    setPose(ai, inst, CPOSE_IDLE0, now);
                }
                ai.nextThink = tick + 60 + aiRand(ai) % 90u;
            } else {
                keepOutOfWalls();
            }
            break;

        case Foe::Chase:
            if (dist > k.aggro * 1.8f) {
                ai.state = Foe::Idle;
                ai.nextThink = tick + 30;
                setMove(ai, inst, pos, {0, 0, 0}, now);
                setPose(ai, inst, CPOSE_IDLE0, now);
            } else if (dist <= k.lungeRange) {
                ai.comboLeft = k.combo;
                beginWindup(scene, k, ai, inst, pos, player, tick, aiRange(ai, k.windupMin, k.windupMax));
                ev |= ENEMY_WINDUP;
            } else if (tick >= ai.nextThink) {
                Vec3 dir = toPlayer * (1.0f / dist);
                ai.faceDir = dir;
                setMove(ai, inst, pos, dir * k.speed, now);
                setPose(ai, inst, CPOSE_MOVE0, now);
                ai.nextThink = tick + 10;
                keepOutOfWalls();
            } else {
                keepOutOfWalls();
            }
            break;

        case Foe::Windup:
            if (tick >= ai.until) {
                ai.state = Foe::Lunge;
                ai.until = tick + ticksOf(k.lungeTime);
                Vec3 vel = flat(ai.lungeTo - ai.lungeFrom) * (1.0f / k.lungeTime);
                setMove(ai, inst, ai.lungeFrom, vel, now);
                setPose(ai, inst, CPOSE_LUNGE, now);
                ev |= ENEMY_LUNGE;
            }
            break;

        case Foe::Lunge:
            if (tick >= ai.until) {
                setMove(ai, inst, ai.lungeTo, {0, 0, 0}, now);
                if (--ai.comboLeft > 0) {
                    beginWindup(scene, k, ai, inst, ai.lungeTo, player, tick, aiRange(ai, 0.25f, 0.5f));
                    ev |= ENEMY_WINDUP;
                } else {
                    ai.state = Foe::Recover;
                    ai.until = tick + ticksOf(k.recover);
                    setPose(ai, inst, CPOSE_DAZED, now);
                }
            }
            break;

        case Foe::Recover:
            if (tick >= ai.until) {
                ai.state = Foe::Chase;
                ai.nextThink = tick;
                setPose(ai, inst, CPOSE_IDLE0, now);
            }
            break;

        case Foe::Stagger:
            if (tick >= ai.until) {
                setMove(ai, inst, pos, {0, 0, 0}, now);
                ai.state = Foe::Chase;
                ai.nextThink = tick;
                setPose(ai, inst, CPOSE_IDLE0, now);
            } else {
                keepOutOfWalls();
            }
            break;
    }
    return ev;
}

Forecast forecastEnemy(const Scene& scene, const EnemyAI& ai, const Instance& inst,
                       Vec3 player, uint64_t tick, int ticks) {
    Forecast f;
    EnemyAI a = ai;
    Instance i = inst;
    auto noteLunge = [&]() {
        if (!f.lunge && (a.state == Foe::Windup || a.state == Foe::Lunge)) {
            f.lunge = true;
            f.lungeFrom = a.lungeFrom;
            f.lungeTo = a.lungeTo;
        }
    };
    noteLunge();
    for (int k = 1; k <= ticks; ++k) {
        stepEnemyCore(scene, a, i, player, tick + static_cast<uint64_t>(k));
        noteLunge();
    }
    f.inst = i;
    f.pos = motionAt(i, timeAt(tick + static_cast<uint64_t>(ticks)));
    f.pos.y = 0.0f;
    return f;
}

int foresightTier(const Scene& scene, const SimState& state) {
    auto it = state.inventory.find("shard");
    int n = it == state.inventory.end() ? 0 : it->second;
    (void)scene;
    return n > 3 ? 3 : n;
}

int maxHp(const Scene& scene, const SimState& state) {
    auto it = state.inventory.find("charm");
    int c = it == state.inventory.end() ? 0 : it->second;
    return scene.game.playerHp + std::min(c, scene.game.maxCharms);
}

bool gameBlocksInput(const SimState& state) {
    const GameState& g = state.game;
    return g.title || g.deadUntil != 0 || g.ending == 3;
}

namespace gi {

// --- Spawning -----------------------------------------------------------------------

EntityId addEntity(SimState& state, const Instance& inst, uint64_t region, Diff& out) {
    EntityId id = state.nextDynamicId++;
    state.entities[id] = inst;
    out.upserts.emplace_back(id, inst);
    if (region) state.game.active[region].push_back(id);
    return id;
}

// A soft dark ellipse on the ground that follows its owner.
EntityId addShadow(const Scene& scene, SimState& state, EntityId owner, float width,
                   uint64_t region, Diff& out) {
    auto it = state.entities.find(owner);
    if (it == state.entities.end()) return 0;
    Instance s = makeQuad(it->second.pos + Vec3{0.0f, 0.02f, 0.0f}, {width, width * 0.5f},
                          0.0f, -HALF_PI);
    s.vel = it->second.vel;
    s.motionStart = it->second.motionStart;
    s.sheet = static_cast<float>(scene.game.propSheet);
    s.tint = {1, 1, 1, SHADOW_ALPHA};
    setAnimation(s, PROP_SHADOW, 1, 0.0f, 0.0f);
    EntityId id = addEntity(state, s, region, out);
    state.followers[owner].push_back({id, 0.02f - it->second.pos.y});
    return id;
}

Instance propInstance(const Scene& scene, int cell, Vec3 pos, float size, int frames = 1,
                      float fps = 0.0f) {
    Instance p = makeBillboard(pos, {size, size});
    p.offset = {0.0f, size * 0.5f};
    p.sheet = static_cast<float>(scene.game.propSheet);
    setAnimation(p, cell, frames, fps, 0.0f);
    return p;
}

EntityId addSolidProp(const Scene& scene, SimState& state, int cell, Vec3 pos, float size,
                      float radius, uint64_t region, Diff& out, int frames = 1, float fps = 0.0f) {
    EntityId id = addEntity(state, propInstance(scene, cell, pos, size, frames, fps), region, out);
    EntityAttrs a;
    a.solid = true;
    a.radius = radius;
    state.attrs[id] = a;
    return id;
}

EntityId addPickup(const Scene& scene, SimState& state, const std::string& item, int count,
                   uint64_t key, int cell, int frames, float fps, Vec3 pos, float size,
                   uint64_t region, Diff& out) {
    EntityId id = addEntity(state, propInstance(scene, cell, pos, size, frames, fps), region, out);
    Interactable what;
    what.item = item;
    what.count = count;
    what.key = key;
    what.name = scene.itemName(item);
    state.interact[id] = what;
    return id;
}

void addPerson(const Scene& scene, SimState& state, const Site& site, const SpawnSpec& sp,
               uint64_t region, Diff& out) {
    const GameConfig& g = scene.game;
    const Vec3 pos = {sp.x + 0.5f, 0.0f, sp.z + 0.5f};
    Instance p = makeBillboard(pos, PERSON_SCALE);
    p.offset = {0.0f, PERSON_SCALE.y * 0.5f};
    p.sheet = static_cast<float>(g.peopleSheet);
    setAnimation(p, personFrame(sp.variant, POSE_IDLE0), 2, 1.5f, 0.0f);
    EntityId id = addEntity(state, p, region, out);

    EntityAttrs a;
    a.solid = true;
    a.radius = 0.28f;
    state.attrs[id] = a;

    Interactable who;
    who.talk = "gen:" + sp.role;
    who.role = sp.role;
    who.key = sp.key;
    who.name = personName(scene, sp.key, sp.role);
    who.hasLook = true;
    who.look.name = who.name;
    who.look.sheet = g.peopleSheet;
    who.look.first = personFrame(sp.variant, POSE_TALK0);
    who.look.count = 2;
    who.look.fps = 5.0f;
    state.interact[id] = who;

    NpcAI ai;
    ai.role = sp.role;
    ai.key = sp.key;
    ai.variant = sp.variant;
    ai.home = pos;
    ai.rng = sp.key | 1u;
    ai.wanders = (sp.role == "villager");
    ai.until = state.clock.tick + 30 + (sp.key % 120u);
    state.game.npcs[id] = ai;
    state.game.spawnKeys[id] = sp.key;
    addShadow(scene, state, id, 0.62f, region, out);
    (void)site;
}

void addCreature(const Scene& scene, SimState& state, const SpawnSpec& sp, bool boss,
                 uint64_t region, Diff& out) {
    const GameConfig& g = scene.game;
    if (!boss && g.kinds.empty()) return;
    Rng r(hashKey(sp.key, 0x4B494E44u));
    EnemyAI ai;
    if (boss) {
        ai.kind = -1;
    } else {
        int n = static_cast<int>(g.kinds.size());
        int k = std::min(sp.level, n - 1) - r.range(0, 1);
        ai.kind = std::max(0, std::min(k, n - 1));
    }
    const EnemyKind& k = kindOf(g, ai);
    ai.variant = sp.variant;
    ai.key = sp.key;
    ai.hp = k.hp;
    ai.comboLeft = k.combo;
    ai.region = region;
    ai.home = {sp.x + 0.5f, 0.0f, sp.z + 0.5f};
    // Different every time the region wakes, so a creature is never a script.
    ai.rng = hashKey(sp.key, state.clock.tick) | 1u;
    ai.nextThink = state.clock.tick + r.range(10, 80);

    Instance c = makeBillboard(ai.home, {k.scale, k.scale});
    c.offset = {0.0f, k.scale * 0.47f};
    c.sheet = static_cast<float>(g.creatureSheet);
    setPose(ai, c, CPOSE_IDLE0, timeAt(state.clock.tick));
    EntityId id = addEntity(state, c, region, out);
    EntityAttrs a;
    a.radius = k.radius;
    state.attrs[id] = a;

    // The shim and its markers: hidden (alpha 0) until there is a future to show.
    Instance ghost = c;
    ghost.tint = {SHIM_TINT.x, SHIM_TINT.y, SHIM_TINT.z, 0.0f};
    ai.ghost = addEntity(state, ghost, region, out);
    Instance ring = makeQuad(ai.home + Vec3{0.0f, 0.03f, 0.0f}, {1.1f, 1.1f}, 0.0f, -HALF_PI);
    ring.sheet = static_cast<float>(g.propSheet);
    ring.tint = {1, 1, 1, 0.0f};
    setAnimation(ring, PROP_RING, 1, 0.0f, 0.0f);
    ai.marker = addEntity(state, ring, region, out);
    for (EntityId& t : ai.trail) {
        Instance dot = propInstance(scene, PROP_DOT, ai.home, 0.32f);
        dot.offset = {0.0f, 0.3f};
        dot.tint = {1, 1, 1, 0.0f};
        t = addEntity(state, dot, region, out);
    }
    ai.shadow = addShadow(scene, state, id, k.scale * 0.85f, region, out);
    state.game.enemies[id] = ai;
    state.game.spawnKeys[id] = sp.key;
}

void spawnSite(const Scene& scene, SimState& state, int rx, int rz, Diff& out) {
    const uint64_t region = cellKey(rx, rz);
    state.game.active[region];   // mark active even if empty
    auto site = scene.terrain.world.siteAt(rx, rz);
    if (site->kind == SiteKind::None) return;
    const GameConfig& g = scene.game;
    for (const SpawnSpec& sp : site->spawns) {
        if (state.consumed.count(sp.key)) continue;
        const Vec3 pos = {sp.x + 0.5f, 0.0f, sp.z + 0.5f};
        const std::string& role = sp.role;
        if (role == "elder" || role == "merchant" || role == "villager" || role == "hermit") {
            addPerson(scene, state, *site, sp, region, out);
        } else if (role == "creature") {
            addCreature(scene, state, sp, false, region, out);
        } else if (role == "boss") {
            addCreature(scene, state, sp, true, region, out);
        } else if (role == "chest") {
            addPickup(scene, state, "shard", 1, sp.key, PROP_CHEST, 1, 0.0f, pos, 0.8f, region, out);
        } else if (role == "coin") {
            addPickup(scene, state, "coin", 1, sp.key, PROP_COIN, 4, 6.0f, pos, 0.45f, region, out);
        } else if (role == "heart") {
            addPickup(scene, state, "_hp", 1, sp.key, PROP_HEART_PICKUP, 1, 0.0f, pos, 0.45f, region, out);
        } else if (role == "well") {
            addSolidProp(scene, state, PROP_WELL, pos, 1.1f, 0.45f, region, out);
        } else if (role == "crate") {
            addSolidProp(scene, state, PROP_CRATE, pos, 0.7f, 0.32f, region, out);
        } else if (role == "barrel") {
            addSolidProp(scene, state, PROP_BARREL, pos, 0.7f, 0.3f, region, out);
        } else if (role == "brazier") {
            addSolidProp(scene, state, PROP_BRAZIER, pos, 0.8f, 0.25f, region, out, 2, 6.0f);
        } else if (role == "seerstone") {
            addSolidProp(scene, state, PROP_SEERSTONE, pos, 1.1f, 0.4f, region, out);
        } else if (role == "beacon") {
            addSolidProp(scene, state, PROP_BEACON, pos, 2.4f, 0.6f, region, out, 2, 1.5f);
        } else if (role == "spiregate") {
            if (foresightTier(scene, state) >= g.shardsToWin) continue;
            Instance gate = makeQuad({pos.x, 1.0f, sp.z + 0.9f}, {3.0f, 2.0f}, 0.0f, 0.0f);
            gate.sheet = static_cast<float>(g.propSheet);
            setAnimation(gate, PROP_GATE, 1, 0.0f, 0.0f);
            EntityId id = addEntity(state, gate, region, out);
            EntityAttrs a;
            a.solid = true;
            a.radius = 1.45f;
            state.attrs[id] = a;
            state.game.gate = id;
        }
        // "start" is only a position (see placeHero).
    }
}

void despawnSite(const Scene& scene, SimState& state, uint64_t region, Diff& out) {
    auto it = state.game.active.find(region);
    if (it == state.game.active.end()) return;
    for (EntityId id : it->second) {
        if (state.talk.active && state.talk.partner == id) continue;
        removeEntity(scene, state, id, out);
        state.game.enemies.erase(id);
        state.game.npcs.erase(id);
        state.game.spawnKeys.erase(id);
        if (state.game.gate == id) state.game.gate = 0;
    }
    state.game.active.erase(it);
}

void updateSites(const Scene& scene, SimState& state, Vec3 hero, Diff& out) {
    const WorldGen& w = scene.terrain.world;
    if (!w.enabled) return;
    const int rx = w.regionOf(static_cast<int>(std::floor(hero.x)));
    const int rz = w.regionOf(static_cast<int>(std::floor(hero.z)));
    GameState& g = state.game;
    if (rx == g.regionX && rz == g.regionZ) return;
    g.regionX = rx;
    g.regionZ = rz;
    std::vector<uint64_t> drop;
    for (const auto& kv : g.active) {
        int ax = static_cast<int32_t>(kv.first >> 32), az = static_cast<int32_t>(kv.first & 0xFFFFFFFFu);
        if (std::abs(ax - rx) > 2 || std::abs(az - rz) > 2) drop.push_back(kv.first);
    }
    for (uint64_t k : drop) despawnSite(scene, state, k, out);
    for (int dz = -1; dz <= 1; ++dz)
        for (int dx = -1; dx <= 1; ++dx)
            if (!g.active.count(cellKey(rx + dx, rz + dz))) spawnSite(scene, state, rx + dx, rz + dz, out);
}


// --- The hero ------------------------------------------------------------------------

void setHeroClip(const Scene& scene, SimState& state, EntityId hero, const char* clip, Diff& out) {
    auto it = state.entities.find(hero);
    if (it == state.entities.end()) return;
    if (const Clip* c = scene.clipOf(hero, clip)) {
        setAnimation(it->second, c->first, c->count, c->fps, timeAt(state.clock.tick));
        emitEntity(scene, state, hero, out);
    }
}

void setHeroPose(const Scene& scene, SimState& state, EntityId hero, int pose, Diff& out) {
    auto it = state.entities.find(hero);
    if (it == state.entities.end()) return;
    setAnimation(it->second, personFrame(PERSON_CLARE, pose), 1, 0.0f, timeAt(state.clock.tick));
    emitEntity(scene, state, hero, out);
}

bool heroMoving(const SimState& state, EntityId hero) {
    auto it = state.entities.find(hero);
    return it != state.entities.end() && (it->second.vel.x != 0.0f || it->second.vel.z != 0.0f);
}

void restoreHeroClip(const Scene& scene, SimState& state, EntityId hero, Diff& out) {
    setHeroClip(scene, state, hero, heroMoving(state, hero) ? "walk" : "idle", out);
}

void teleportHero(const Scene& scene, SimState& state, EntityId hero, Vec3 to, Diff& out) {
    auto it = state.entities.find(hero);
    if (it == state.entities.end()) return;
    it->second.pos = {to.x, it->second.pos.y, to.z};
    setMotion(it->second, {0, 0, 0}, {0, 0, 0}, timeAt(state.clock.tick));
    emitEntity(scene, state, hero, out);
}

void setHeroAlpha(const Scene& scene, SimState& state, EntityId hero, float alpha, Diff& out) {
    auto it = state.entities.find(hero);
    if (it == state.entities.end() || it->second.tint.w == alpha) return;
    it->second.tint.w = alpha;
    emitEntity(scene, state, hero, out);
}

void flashScreen(const Scene& scene, SimState& state, Vec4 colour, Diff& out) {
    uiClearGroup(state, "game.flash", out);
    uiQuadAt(scene, state, "game.flash", scene.ui.sheet, UI_WHITE, OVERLAY_WIDTH * 0.5f,
             OVERLAY_HEIGHT * 0.5f, 4000.0f, OVERLAY_HEIGHT, -5.0f, colour, out);
}

void hurtPlayer(const Scene& scene, SimState& state, int damage, Vec3 where, Diff& out) {
    GameState& g = state.game;
    const uint64_t tick = state.clock.tick;
    const EntityId hero = heroOf(scene, state);
    g.hp -= damage;
    g.invulnUntil = tick + INVULN_TICKS;
    g.hurtUntil = tick + HURT_TICKS;
    cue(out, Sfx::Hurt, where, false);
    flashScreen(scene, state, {0.85f, 0.06f, 0.06f, 0.30f}, out);
    setHeroPose(scene, state, hero, POSE_HURT, out);
    if (g.hp > 0) return;

    // Fallen.
    g.hp = 0;
    g.deadUntil = tick + DEATH_TICKS;
    g.deaths++;
    teleportHero(scene, state, hero, heroPos(scene, state), out);
    setHeroAlpha(scene, state, hero, 1.0f, out);
    cue(out, Sfx::Death, where, false);
    uiClearGroup(state, "game.death", out);
    uiQuadAt(scene, state, "game.death", scene.ui.sheet, UI_WHITE, OVERLAY_WIDTH * 0.5f,
             OVERLAY_HEIGHT * 0.5f, 4000.0f, OVERLAY_HEIGHT, -4.0f, {0.02f, 0.0f, 0.04f, 0.6f}, out);
    Rng r(hashKey(tick, 0x44454144u));
    uiTextCentered(scene, state, "game.death", expandRule(scene.grammar, "fallen", r),
                   OVERLAY_WIDTH * 0.5f, 400.0f, 44.0f, 4.0f, {1.0f, 0.86f, 0.86f, 1.0f}, out);
}

void spawnFx(const Scene& scene, SimState& state, int cell, int frames, float fps, Vec3 pos,
             float size, int ticks, Diff& out) {
    Instance p = propInstance(scene, cell, pos, size, frames, fps);
    setAnimation(p, cell, frames, fps, timeAt(state.clock.tick));
    EntityId id = addEntity(state, p, 0, out);
    state.game.fx.push_back({state.clock.tick + static_cast<uint64_t>(ticks), id});
}

void killEnemy(const Scene& scene, SimState& state, EntityId id, Diff& out) {
    GameState& g = state.game;
    auto it = g.enemies.find(id);
    if (it == g.enemies.end()) return;
    const EnemyAI ai = it->second;
    const EnemyKind& k = kindOf(scene.game, ai);
    Vec3 pos = motionAt(state.entities.at(id), timeAt(state.clock.tick));
    pos.y = 0.0f;
    for (EntityId extra : {ai.ghost, ai.marker, ai.trail[0], ai.trail[1], ai.trail[2]})
        removeEntity(scene, state, extra, out);
    removeEntity(scene, state, id, out);
    g.enemies.erase(it);
    g.spawnKeys.erase(id);
    g.defeated++;
    cue(out, Sfx::Kill, pos);
    spawnFx(scene, state, PROP_POOF, 4, 14.0f, pos, k.scale * 1.2f, POOF_TICKS, out);

    // Coins scatter around where it fell (not remembered: they belong to the moment).
    Rng r(hashKey(ai.key, state.clock.tick));
    int coins = k.coins > 0 ? r.range((k.coins + 1) / 2, k.coins) : 0;
    for (int c = 0; c < coins; ++c) {
        Vec3 at = pos + Vec3{r.range(-0.5f, 0.5f), 0.0f, r.range(-0.5f, 0.5f)};
        if (scene.terrain.blocksCircle(at.x, at.z, 0.2f)) at = pos;
        addPickup(scene, state, "coin", 1, 0, PROP_COIN, 4, 6.0f, at, 0.45f, ai.region, out);
    }

    if (ai.kind < 0) {               // the boss
        state.consumed.insert(ai.key);
        g.ending = 1;
        g.endingAt = state.clock.tick + ENDING_DELAY;
        g.endTick = state.clock.tick;
        cue(out, Sfx::Victory, pos, false);
    }
}

void strike(const Scene& scene, SimState& state, Diff& out) {
    GameState& g = state.game;
    const uint64_t tick = state.clock.tick;
    const EntityId hero = heroOf(scene, state);
    if (tick < g.attackReady) return;
    g.attackReady = tick + STRIKE_COOLDOWN;
    g.strikeUntil = tick + STRIKE_POSE;
    setHeroPose(scene, state, hero, POSE_STRIKE, out);

    // Which way: where Clare last walked, else away from the camera.
    Vec3 facing = {0, 0, 0};
    auto at = state.attrs.find(hero);
    if (at != state.attrs.end()) facing = flat(at->second.faceDir);
    if (length(facing) < 1e-3f) {
        Vec3 fwd, right;
        rigAxes(state.rig, fwd, right);
        facing = fwd;
    }
    facing = normalize(facing);
    const Vec3 me = heroPos(scene, state);
    const Vec3 centre = me + facing * STRIKE_REACH;
    cue(out, Sfx::Swing, me, false, 0.9f + 0.2f * static_cast<float>(tick % 7u) / 7.0f);

    // The arc, in front of her; mirrored when she faces screen-left.
    Vec3 fwd, right;
    rigAxes(state.rig, fwd, right);
    Instance slash = propInstance(scene, PROP_SLASH, centre, 1.15f, 3, 20.0f);
    slash.offset = {0.0f, 0.62f};
    if (dot(facing, right) < 0.0f) slash.scale.x = -slash.scale.x;
    setAnimation(slash, PROP_SLASH, 3, 20.0f, timeAt(tick));
    EntityId sid = addEntity(state, slash, 0, out);
    g.fx.push_back({tick + SLASH_TICKS, sid});

    std::vector<EntityId> beaten;
    for (auto& kv : g.enemies) {
        EnemyAI& ai = kv.second;
        Instance& inst = state.entities.at(kv.first);
        const EnemyKind& k = kindOf(scene.game, ai);
        Vec3 pos = motionAt(inst, timeAt(tick));
        if (dist2D(pos, centre) > STRIKE_RADIUS + k.radius) continue;
        const bool dazed = ai.state == Foe::Recover;
        ai.hp -= dazed ? 2 : 1;
        ai.flashUntil = tick + 6;
        inst.tint = FLASH_TINT;
        cue(out, dazed ? Sfx::Crit : Sfx::Hit, pos, false);
        if (ai.hp <= 0) { beaten.push_back(kv.first); continue; }
        // Knocked back — the boss shrugs it off unless dazed.
        if (ai.kind >= 0 || dazed) {
            Vec3 push = flat(pos - me);
            float len = length(push);
            push = len > 1e-3f ? push * (1.0f / len) : facing;
            ai.state = Foe::Stagger;
            ai.until = tick + STAGGER_TICKS;
            ai.faceDir = push * -1.0f;
            setMove(ai, inst, {pos.x, 0.0f, pos.z}, push * STAGGER_SPEED, timeAt(tick));
            setPose(ai, inst, CPOSE_HURT, timeAt(tick));
        }
        emitEntity(scene, state, kv.first, out);
    }
    for (EntityId id : beaten) killEnemy(scene, state, id, out);
}

// --- Creatures, each tick ----------------------------------------------------------

void hideExtra(SimState& state, EntityId id, Diff& out) {
    auto it = state.entities.find(id);
    if (it == state.entities.end() || it->second.tint.w == 0.0f) return;
    it->second.tint.w = 0.0f;
    out.upserts.emplace_back(id, it->second);
}

void showExtra(SimState& state, EntityId id, Vec3 pos, float alpha, Diff& out) {
    auto it = state.entities.find(id);
    if (it == state.entities.end()) return;
    Instance& e = it->second;
    if (e.tint.w == alpha && e.pos.x == pos.x && e.pos.z == pos.z && e.vel.x == 0.0f && e.vel.z == 0.0f)
        return;
    e.pos = {pos.x, e.pos.y, pos.z};
    e.vel = {0, 0, 0};
    e.tint.w = alpha;
    out.upserts.emplace_back(id, e);
}

void stepEnemies(const Scene& scene, SimState& state, Vec3 hero, bool heroAlive, Diff& out) {
    GameState& g = state.game;
    const GameConfig& cfg = scene.game;
    const uint64_t tick = state.clock.tick;
    const float now = timeAt(tick);
    const int tier = sightTier(scene, state);
    const int ahead = static_cast<int>(ticksOf(cfg.foresight[tier]));
    const float alpha = cfg.shimAlpha[tier];
    Vec3 fwd, right;
    rigAxes(state.rig, fwd, right);
    // While Clare is down (or the title is up) they lose interest.
    const Vec3 target = heroAlive ? hero : Vec3{1e6f, 0.0f, 1e6f};

    std::vector<std::pair<int, Vec3>> hits;
    for (auto& kv : g.enemies) {
        const EntityId id = kv.first;
        EnemyAI& ai = kv.second;
        Instance& inst = state.entities.at(id);
        const EnemyKind& k = kindOf(cfg, ai);
        ai.dirty = false;
        Vec3 was = motionAt(inst, now);
        // Mochi's lure: creatures near him go for him instead of Clare.
        const Vec3 aim = heroAlive ? creatureTarget(state, was, hero) : target;
        uint32_t ev = stepEnemyCore(scene, ai, inst, aim, tick);
        Vec3 pos = motionAt(inst, now);
        pos.y = 0.0f;
        if (ai.state == Foe::Lunge && mochiStruck(scene, state, pos, k.radius, out)) {
            // The lunge spends itself on smoke: the creature is left dazed.
            ai.state = Foe::Recover;
            ai.comboLeft = 0;
            ai.until = tick + ticksOf(k.recover);
            setMove(ai, inst, pos, {0, 0, 0}, now);
            setPose(ai, inst, CPOSE_DAZED, now);
        }
        if (ev & ENEMY_WINDUP) cue(out, Sfx::Windup, pos, true, ai.kind < 0 ? 0.7f : 1.0f);
        if (ev & ENEMY_LUNGE) cue(out, Sfx::Lunge, pos, true, ai.kind < 0 ? 0.7f : 1.0f);
        if ((ev & ENEMY_NOTICED) && ai.kind < 0 && !ai.roared) {
            ai.roared = true;
            cue(out, Sfx::Roar, pos, false);
        }
        if (ai.state == Foe::Chase || ai.state == Foe::Windup || ai.state == Foe::Lunge)
            if (dist2D(pos, hero) < COMBAT_RANGE) g.combatUntil = tick + COMBAT_LINGER;

        // Hit flash wears off.
        if (ai.flashUntil && tick >= ai.flashUntil) {
            ai.flashUntil = 0;
            inst.tint = WHITE;
            ai.dirty = true;
        }
        // Face the way it is going (the art faces right).
        const float side = dot(ai.faceDir, right);
        const float want = side < 0.0f ? -std::fabs(inst.scale.x) : std::fabs(inst.scale.x);
        if (std::fabs(side) > 1e-3f && want != inst.scale.x) { inst.scale.x = want; ai.dirty = true; }

        // Only a lunge hurts.
        if (heroAlive && ai.state == Foe::Lunge && tick >= g.invulnUntil &&
            dist2D(pos, hero) < k.radius + PLAYER_RADIUS)
            hits.push_back({k.damage, pos});

        if (ai.dirty) emitEntity(scene, state, id, out);

        // The shim: the creature as it will be `ahead` ticks from now.
        if (!heroAlive || dist2D(pos, hero) > SHIM_RANGE) {
            hideExtra(state, ai.ghost, out);
            hideExtra(state, ai.marker, out);
            for (EntityId t : ai.trail) hideExtra(state, t, out);
            continue;
        }
        Forecast f = forecastEnemy(scene, ai, inst, creatureTarget(state, pos, hero), tick, ahead);
        auto gh = state.entities.find(ai.ghost);
        if (gh != state.entities.end()) {
            Instance shown = f.inst;
            shown.pos = {f.pos.x, 0.0f, f.pos.z};
            shown.vel = {0, 0, 0};
            shown.accel = {0, 0, 0};
            shown.motionStart = now;
            const float flip = dot(f.inst.vel.x != 0.0f || f.inst.vel.z != 0.0f ? flat(f.inst.vel) : ai.faceDir, right);
            shown.scale.x = flip < 0.0f ? -std::fabs(inst.scale.x) : std::fabs(inst.scale.x);
            const bool worth = dist2D(f.pos, pos) > SHIM_MIN_GAP || f.lunge;
            shown.tint = {SHIM_TINT.x, SHIM_TINT.y, SHIM_TINT.z, worth ? alpha : 0.0f};
            const Instance& cur = gh->second;
            if (std::memcmp(&cur, &shown, sizeof(Instance)) != 0) {
                gh->second = shown;
                out.upserts.emplace_back(ai.ghost, shown);
            }
        }
        // Foresight II: where the lunge lands. III: the path it takes.
        if (f.lunge && tier >= 2) showExtra(state, ai.marker, f.lungeTo + Vec3{0, 0.03f, 0}, 0.75f, out);
        else hideExtra(state, ai.marker, out);
        for (int t = 0; t < 3; ++t) {
            if (f.lunge && tier >= 3) {
                Vec3 p = f.lungeFrom + (f.lungeTo - f.lungeFrom) * (0.25f * (t + 1));
                showExtra(state, ai.trail[t], p, 0.8f, out);
            } else {
                hideExtra(state, ai.trail[t], out);
            }
        }
    }
    for (const auto& h : hits) {
        if (state.game.deadUntil || state.clock.tick < state.game.invulnUntil) break;
        hurtPlayer(scene, state, h.first, h.second, out);
    }
}

// --- Villagers --------------------------------------------------------------------------

void stepNpcs(const Scene& scene, SimState& state, Vec3 hero, Diff& out) {
    const uint64_t tick = state.clock.tick;
    const float now = timeAt(tick);
    Vec3 fwd, right;
    rigAxes(state.rig, fwd, right);
    for (auto& kv : state.game.npcs) {
        const EntityId id = kv.first;
        NpcAI& ai = kv.second;
        auto it = state.entities.find(id);
        if (it == state.entities.end()) continue;
        Instance& inst = it->second;
        Vec3 pos = motionAt(inst, now);
        pos.y = 0.0f;
        bool changed = false;
        const bool talking = state.talk.active && state.talk.partner == id;
        const bool near = dist2D(pos, hero) < NPC_FACE_RANGE;

        auto stop = [&]() {
            if (inst.vel.x == 0.0f && inst.vel.z == 0.0f) return;
            inst.pos = pos;
            setMotion(inst, {0, 0, 0}, {0, 0, 0}, now);
            ai.moving = false;
            changed = true;
        };
        auto pose = [&](int p, int count, float fps) {
            if (ai.pose == p || talking) return;
            ai.pose = p;
            setAnimation(inst, personFrame(ai.variant, p), count, fps, now);
            changed = true;
        };

        if (talking || near) {
            stop();
            if (!talking) pose(POSE_IDLE0, 2, 1.5f);
            // Turn to face Clare.
            const float side = dot(flat(hero - pos), right);
            const float want = side < 0.0f ? -std::fabs(inst.scale.x) : std::fabs(inst.scale.x);
            if (want != inst.scale.x) { inst.scale.x = want; changed = true; }
        } else if (ai.wanders) {
            if (tick >= ai.until) {
                Rng r(ai.rng);
                ai.rng = mix64(ai.rng);
                Vec3 goal = ai.home + Vec3{r.range(-2.0f, 2.0f), 0.0f, r.range(-2.0f, 2.0f)};
                Vec3 d = flat(goal - pos);
                float len = length(d);
                if (len > 0.5f && r.chance(650)) {
                    inst.pos = pos;
                    Vec3 v = d * (0.8f / len);
                    setMotion(inst, v, {0, 0, 0}, now);
                    ai.moving = true;
                    ai.until = tick + ticksOf(len / 0.8f);
                    pose(POSE_WALK0, 4, 7.0f);
                    const float want = dot(v, right) < 0.0f ? -std::fabs(inst.scale.x) : std::fabs(inst.scale.x);
                    inst.scale.x = want;
                    changed = true;
                } else {
                    stop();
                    pose(POSE_IDLE0, 2, 1.5f);
                    ai.until = tick + 90 + r.range(0, 150);
                }
            } else if (ai.moving && scene.terrain.blocksCircle(pos.x + inst.vel.x * 0.1f,
                                                               pos.z + inst.vel.z * 0.1f, 0.25f)) {
                stop();
                pose(POSE_IDLE0, 2, 1.5f);
            }
        }
        if (!talking && !near && !ai.moving) pose(POSE_IDLE0, 2, 1.5f);
        if (changed) emitEntity(scene, state, id, out);
    }
}

// --- HUD and screens ------------------------------------------------------------------

const char* facingName(int quarter) {
    static const char* names[4] = {"North", "East", "South", "West"};
    return names[((quarter % 4) + 4) % 4];
}

void refreshGameHud(const Scene& scene, SimState& state, Diff& out) {
    GameState& g = state.game;
    const int coins = state.inventory.count("coin") ? state.inventory.at("coin") : 0;
    const int shards = state.inventory.count("shard") ? state.inventory.at("shard") : 0;
    const int tier = sightTier(scene, state);
    const int mhp = maxHp(scene, state);
    char sig[160];
    std::snprintf(sig, sizeof(sig), "%d/%d|%d|%d|%d|%d|%d|%d|%d|%d", g.hp, mhp, coins, shards,
                  ((state.rig.quarter % 4) + 4) % 4, g.title ? 1 : 0, g.ending, tier,
                  g.mochi.magic, g.mochi.id ? 1 : 0);
    if (sig == g.hudSignature) return;
    g.hudSignature = sig;
    uiClearGroup(state, "game.hud", out);
    if (g.title || g.ending >= 3) return;
    const GameConfig& cfg = scene.game;
    const char* G = "game.hud";
    for (int i = 0; i < mhp; ++i)
        uiQuadAt(scene, state, G, cfg.propSheet, i < g.hp ? PROP_HEART_FULL : PROP_HEART_EMPTY,
                 HUD_X + i * HUD_GAP, HUD_TOP, HUD_ICON, HUD_ICON, 2.0f, WHITE, out);
    for (int i = 0; i < cfg.shardsToWin; ++i)
        uiQuadAt(scene, state, G, cfg.propSheet, i < shards ? PROP_SHARD_ICON : PROP_SHARD_ICON_EMPTY,
                 HUD_X + i * HUD_GAP, HUD_TOP - 44.0f, HUD_ICON, HUD_ICON, 2.0f, WHITE, out);
    char line[96];
    std::snprintf(line, sizeof(line), "Foresight %s%s", secondsText(cfg.foresight[tier]).c_str(),
                  state.clock.tick < g.mochi.sightUntil ? "  (Mochi's sight)" : "");
    uiTextAt(scene, state, G, line, HUD_X + cfg.shardsToWin * HUD_GAP - 6.0f, HUD_TOP - 30.0f,
             22.0f, 3.0f, {0.75f, 0.85f, 1.0f, 1.0f}, out);
    uiQuadAt(scene, state, G, cfg.propSheet, PROP_COIN, HUD_X, HUD_TOP - 88.0f, 30.0f, 30.0f, 2.0f, WHITE, out);
    std::snprintf(line, sizeof(line), "x %d", coins);
    uiTextAt(scene, state, G, line, HUD_X + 22.0f, HUD_TOP - 75.0f, 26.0f, 3.0f, {1.0f, 0.92f, 0.6f, 1.0f}, out);
    // Mochi's magic, and how to talk to him.
    if (g.mochi.id) {
        for (int i = 0; i < 3; ++i)
            uiQuadAt(scene, state, G, cfg.propSheet, i < g.mochi.magic ? PROP_STAR : PROP_STAR_EMPTY,
                     HUD_X + i * 30.0f, HUD_TOP - 132.0f, 28.0f, 28.0f, 2.0f, WHITE, out);
        uiTextAt(scene, state, G, "T: whisper to Mochi", HUD_X + 92.0f, HUD_TOP - 120.0f, 20.0f, 3.0f,
                 {0.85f, 0.8f, 1.0f, 0.9f}, out);
    }
    // Which way the camera looks: no map, but a sense of direction.
    std::string facing = std::string("Facing ") + facingName(state.rig.quarter);
    float w = textWidth(facing, 24.0f);
    uiFrameAt(scene, state, G, 1236.0f - w - 28.0f, 664.0f, 1250.0f, 708.0f, 0.0f, {1, 1, 1, 0.85f}, out);
    uiTextAt(scene, state, G, facing, 1236.0f - w - 14.0f, 698.0f, 24.0f, 3.0f, WHITE, out);
}

void showTitle(const Scene& scene, SimState& state, Diff& out) {
    const char* G = "game.title";
    uiClearGroup(state, G, out);
    uiQuadAt(scene, state, G, scene.ui.sheet, UI_WHITE, OVERLAY_WIDTH * 0.5f, OVERLAY_HEIGHT * 0.5f,
             4000.0f, OVERLAY_HEIGHT, -4.0f, {0.02f, 0.02f, 0.07f, 0.62f}, out);
    const float cx = OVERLAY_WIDTH * 0.5f;
    uiTextCentered(scene, state, G, "CLAREVOYANCE", cx, 470.0f, 96.0f, 4.0f, {0.86f, 0.80f, 1.0f, 1.0f}, out);
    uiTextCentered(scene, state, G, "See what is coming. Step aside. Strike back.", cx, 352.0f, 30.0f, 4.0f,
                   {0.70f, 0.76f, 0.92f, 1.0f}, out);
    uiTextCentered(scene, state, G, "Press SPACE to begin", cx, 270.0f, 36.0f, 4.0f, {1.0f, 0.90f, 0.45f, 1.0f}, out);
    uiTextCentered(scene, state, G, "WASD / arrows walk   SPACE talk or strike   Q / E turn   V view   M sound",
                   cx, 150.0f, 22.0f, 4.0f, {0.66f, 0.68f, 0.78f, 1.0f}, out);
}

void showTheEnd(const Scene& scene, SimState& state, Diff& out) {
    const char* G = "game.end";
    GameState& g = state.game;
    uiClearGroup(state, G, out);
    uiQuadAt(scene, state, G, scene.ui.sheet, UI_WHITE, OVERLAY_WIDTH * 0.5f, OVERLAY_HEIGHT * 0.5f,
             4000.0f, OVERLAY_HEIGHT, -4.0f, {0.02f, 0.02f, 0.06f, 0.7f}, out);
    const float cx = OVERLAY_WIDTH * 0.5f;
    uiTextCentered(scene, state, G, "THE END", cx, 470.0f, 90.0f, 4.0f, {1.0f, 0.88f, 0.55f, 1.0f}, out);
    const uint64_t played = (g.endTick > g.startTick ? g.endTick - g.startTick : 0) / 60;
    char line[160];
    std::snprintf(line, sizeof(line), "Time %d:%02d    Creatures beaten %d    Falls %d",
                  static_cast<int>(played / 60), static_cast<int>(played % 60), g.defeated, g.deaths);
    uiTextCentered(scene, state, G, line, cx, 350.0f, 30.0f, 4.0f, {0.80f, 0.84f, 0.96f, 1.0f}, out);
    uiTextCentered(scene, state, G, "Press SPACE to keep exploring", cx, 260.0f, 32.0f, 4.0f,
                   {1.0f, 0.90f, 0.45f, 1.0f}, out);
}

Mood chooseMood(const Scene& scene, const SimState& state, Vec3 hero) {
    const GameState& g = state.game;
    if (g.title) return Mood::Title;
    if (g.ending >= 2) return Mood::Victory;
    for (const auto& kv : g.enemies)
        if (kv.second.kind < 0 && kv.second.state != Foe::Idle) return Mood::Boss;
    if (state.clock.tick < g.combatUntil) return Mood::Combat;
    auto site = scene.terrain.world.siteAtCell(static_cast<int>(std::floor(hero.x)),
                                               static_cast<int>(std::floor(hero.z)));
    if (site->contains(hero.x, hero.z)) {
        switch (site->kind) {
            case SiteKind::Village: return Mood::Village;
            case SiteKind::Shrine:  return Mood::Village;
            case SiteKind::Ruin:    return Mood::Ruin;
            case SiteKind::Spire:   return Mood::Ruin;
            default: break;
        }
    }
    return Mood::Wilds;
}

// A cardinal direction in words, from a ground-plane offset (north is -z).
std::string directionWord(float dx, float dz) {
    const float ax = std::fabs(dx), az = std::fabs(dz);
    std::string ns = dz < 0 ? "north" : "south", ew = dx > 0 ? "east" : "west";
    if (az > ax * 2.4f) return ns;
    if (ax > az * 2.4f) return ew;
    return ns + "-" + ew;
}

std::string distanceWords(float d) {
    if (d < 45.0f) return "close by";
    if (d < 100.0f) return "a fair walk away";
    return "a long way off";
}

bool ruinLooted(const SimState& state, const Site& s) {
    for (const SpawnSpec& sp : s.spawns)
        if (sp.role == "chest") return state.consumed.count(sp.key) != 0;
    return true;
}

} // namespace gi
using namespace gi;

// --- Pickups ------------------------------------------------------------------------------

void onPickup(const Scene& scene, SimState& state, const Interactable& what, Vec3 where, Diff& out) {
    if (!scene.game.enabled) return;
    if (what.item == "coin") {
        cue(out, Sfx::Coin, where, false);
    } else if (what.item == "shard") {
        cue(out, Sfx::Shard, where, false);
        spawnFx(scene, state, PROP_SPARKLE, 1, 0.0f, where, 1.2f, 30, out);
        const int n = state.inventory.count("shard") ? state.inventory.at("shard") : 0;
        const int tier = foresightTier(scene, state);
        char line[160];
        if (n >= scene.game.shardsToWin)
            std::snprintf(line, sizeof(line), "Foresight %s. The Spire's gate will open now.",
                          secondsText(scene.game.foresight[tier]).c_str());
        else
            std::snprintf(line, sizeof(line), "Echo Shard %d/%d: you see %s ahead now.", n,
                          scene.game.shardsToWin, secondsText(scene.game.foresight[tier]).c_str());
        showToast(scene, state, line, out);
    } else if (what.item == "_hp") {
        cue(out, Sfx::Heal, where, false);
    } else {
        cue(out, Sfx::Pickup, where, false);
    }
}

// --- Conversations written on the spot ----------------------------------------------------------

bool writeDialogue(const Scene& scene, const SimState& state, EntityId partner,
                   const std::string& role, Dialogue& out) {
    auto who = state.interact.find(partner);
    if (who == state.interact.end()) return false;
    const Interactable& me = who->second;
    const Grammar& gr = scene.grammar;
    const GameConfig& cfg = scene.game;
    const std::string key = std::to_string(me.key);
    auto flagOf = [&](const std::string& name) {
        auto it = state.flags.find(name);
        return it == state.flags.end() ? 0.0 : it->second;
    };
    const int talks = static_cast<int>(flagOf("talks:" + key));
    Rng r(hashKey(me.key, static_cast<uint64_t>(talks) + 1));

    // What this person knows: where they are, where the nearest unplundered ruins are.
    auto pos = state.entities.count(partner) ? state.entities.at(partner).pos : Vec3{0, 0, 0};
    auto home = scene.terrain.world.siteAtCell(static_cast<int>(std::floor(pos.x)),
                                               static_cast<int>(std::floor(pos.z)));
    GrammarVars vars;
    vars["name"] = me.name;
    vars["place"] = home->kind != SiteKind::None ? placeName(scene, *home) : "these parts";
    const int shards = state.inventory.count("shard") ? state.inventory.at("shard") : 0;
    vars["shards"] = std::to_string(shards);
    vars["need"] = std::to_string(std::max(0, cfg.shardsToWin - shards));
    vars["price"] = std::to_string(cfg.charmPrice);
    std::string hint;
    {
        auto ruin = scene.terrain.world.nearest(SiteKind::Ruin, pos.x, pos.z, 4,
                                                [&](const Site& s) { return !ruinLooted(state, s); });
        if (ruin) {
            GrammarVars v = vars;
            v["dir"] = directionWord(ruin->centerX() - pos.x, ruin->centerZ() - pos.z);
            v["far"] = distanceWords(dist2D({ruin->centerX(), 0, ruin->centerZ()}, pos));
            v["ruin"] = placeName(scene, *ruin);
            v["fork"] = ruin->branch ? expandRule(gr, "fork", r, v) : expandRule(gr, "offroad", r, v);
            hint = expandRule(gr, "hint_ruin", r, v);
        } else {
            hint = expandRule(gr, "hint_none", r, vars);
        }
    }
    auto line = [&](const std::string& text, const char* speaker = "@") {
        DialogueLine l;
        l.speaker = speaker;
        l.text = text;
        return l;
    };
    auto flagIs = [](const std::string& flag, double v) {
        Condition c;
        c.kind = Condition::Kind::Flag;
        c.flag = flag;
        c.value = v;
        return c;
    };
    auto countAtLeast = [](const std::string& item, double v) {
        Condition c;
        c.kind = Condition::Kind::Item;
        c.flag = item;
        c.op = Condition::Op::Ge;
        c.value = v;
        return c;
    };

    DialogueLine first;
    const std::string met = "met:" + key;
    if (role == "elder") {
        if (!flagOf(met)) {
            first = line(expandRule(gr, "elder_intro", r, vars));
            first.set.push_back({met, 1.0});
        } else {
            first = line(expandRule(gr, "elder_again", r, vars));
        }
        first.set.push_back({"talks:" + key, talks + 1.0});
        out.lines.push_back(first);
        DialogueLine rest = line(expandRule(gr, "elder_rest", r, vars));
        rest.give.push_back({"_heal", 1});
        rest.give.push_back({"_rest", 1});
        out.lines.push_back(rest);
        const std::string ask = "ask:" + key;
        DialogueLine menu = line(expandRule(gr, "elder_menu", r, vars));
        menu.choices.push_back({"Where can I find an Echo Shard?", {{ask, 1}}});
        menu.choices.push_back({"Tell me about the Spire.", {{ask, 2}}});
        menu.choices.push_back({"How do I fight them?", {{ask, 3}}});
        menu.choices.push_back({"Farewell.", {{ask, 0}}});
        out.lines.push_back(menu);
        DialogueLine h = line(hint);
        h.condition = flagIs(ask, 1);
        out.lines.push_back(h);
        DialogueLine sp = line(expandRule(gr, shards >= cfg.shardsToWin ? "spire_open" : "spire_closed", r, vars));
        sp.condition = flagIs(ask, 2);
        out.lines.push_back(sp);
        DialogueLine tip = line(expandRule(gr, "fight_tip", r, vars));
        tip.condition = flagIs(ask, 3);
        out.lines.push_back(tip);
        DialogueLine bye = line(expandRule(gr, "farewell", r, vars));
        bye.condition = flagIs(ask, 0);
        out.lines.push_back(bye);
    } else if (role == "merchant") {
        first = line(expandRule(gr, "merchant_hello", r, vars));
        first.set.push_back({"talks:" + key, talks + 1.0});
        out.lines.push_back(first);
        const int charms = state.inventory.count("charm") ? state.inventory.at("charm") : 0;
        if (charms >= cfg.maxCharms) {
            out.lines.push_back(line(expandRule(gr, "merchant_soldout", r, vars)));
        } else {
            const std::string buy = "buy:" + key;
            DialogueLine offer = line(expandRule(gr, "merchant_offer", r, vars));
            offer.choices.push_back({"Buy a charm (" + vars["price"] + " coins).", {{buy, 1}}});
            offer.choices.push_back({"Not today.", {{buy, 0}}});
            out.lines.push_back(offer);
            DialogueLine sold = line(expandRule(gr, "merchant_sold", r, vars));
            sold.condition.kind = Condition::Kind::All;
            sold.condition.children = {flagIs(buy, 1), countAtLeast("coin", cfg.charmPrice)};
            sold.take.push_back({"coin", static_cast<double>(cfg.charmPrice)});
            sold.give.push_back({"charm", 1});
            sold.give.push_back({"_heal", 1});
            sold.set.push_back({buy, 0});
            sold.end = true;
            out.lines.push_back(sold);
            DialogueLine poor = line(expandRule(gr, "merchant_poor", r, vars));
            poor.condition = flagIs(buy, 1);
            poor.set.push_back({buy, 0});
            poor.end = true;
            out.lines.push_back(poor);
            DialogueLine no = line(expandRule(gr, "merchant_bye", r, vars));
            no.condition = flagIs(buy, 0);
            out.lines.push_back(no);
        }
    } else if (role == "hermit") {
        first = line(expandRule(gr, "hermit_hello", r, vars));
        first.set.push_back({"talks:" + key, talks + 1.0});
        out.lines.push_back(first);
        out.lines.push_back(line(expandRule(gr, "lore", r, vars)));
        DialogueLine heal = line(expandRule(gr, "hermit_heal", r, vars));
        heal.give.push_back({"_heal", 1});
        out.lines.push_back(heal);
    } else {   // villager
        first = line(expandRule(gr, "greeting", r, vars));
        first.set.push_back({"talks:" + key, talks + 1.0});
        out.lines.push_back(first);
        const int pick = r.range(0, 9);
        if (pick < 4) out.lines.push_back(line(hint));
        else if (pick < 7) out.lines.push_back(line(expandRule(gr, "smalltalk", r, vars)));
        else out.lines.push_back(line(expandRule(gr, "lore", r, vars)));
    }
    return true;
}

// --- The tick ------------------------------------------------------------------------------

void stepGame(const Scene& scene, SimState& state, const ResolvedActions& actions,
              bool talking, bool interactUsed,
              const std::unordered_map<EntityId, Vec3>& positions, Diff& out) {
    GameState& g = state.game;
    const GameConfig& cfg = scene.game;
    const uint64_t tick = state.clock.tick;
    const EntityId hero = heroOf(scene, state);
    if (!state.entities.count(hero)) return;

    // First tick: put Clare in her village and set the title up.
    if (!g.started) {
        g.started = true;
        g.hp = maxHp(scene, state);
        if (scene.terrain.world.enabled) {
            auto homeSite = scene.terrain.world.siteAt(0, 0);
            for (const SpawnSpec& sp : homeSite->spawns)
                if (sp.role == "start") teleportHero(scene, state, hero, {sp.x + 0.5f, 0.0f, sp.z + 0.5f}, out);
            g.respawnName = placeName(scene, *homeSite);
        }
        g.respawn = heroPos(scene, state);
        g.heroShadow = addShadow(scene, state, hero, 0.62f, 0, out);
        if (g.title) showTitle(scene, state, out);
    }
    Vec3 me = positions.count(hero) ? positions.at(hero) : heroPos(scene, state);
    me.y = 0.0f;
    bool pressed = !talking && !interactUsed &&
                   (actions.pressed.count(ACT_INTERACT) || actions.pressed.count(ACT_ATTACK));

    // The title screen: any press begins.
    if (g.title) {
        if (pressed) {
            g.title = false;
            g.startTick = tick;
            uiClearGroup(state, "game.title", out);
            cue(out, Sfx::Menu, me, false);
            startDialogue(scene, state, "intro", 0, out);
            pressed = false;                     // that press was for the title, not a swing
        }
    } else if (g.ending == 3) {
        if (pressed) {
            g.ending = 4;
            uiClearGroup(state, "game.end", out);
            cue(out, Sfx::Menu, me, false);
            pressed = false;
        }
    }

    // Special items: signals from dialogue lines.
    auto take = [&](const char* item) {
        auto it = state.inventory.find(item);
        if (it == state.inventory.end()) return 0;
        int n = it->second;
        state.inventory.erase(it);
        return n;
    };
    if (take("_heal")) { g.hp = maxHp(scene, state); cue(out, Sfx::Heal, me, false); }
    if (int n = take("_hp")) g.hp = std::min(maxHp(scene, state), g.hp + n);
    if (take("_rest")) {
        g.respawn = me;
        auto site = scene.terrain.world.siteAtCell(static_cast<int>(std::floor(me.x)),
                                                   static_cast<int>(std::floor(me.z)));
        if (site->kind != SiteKind::None) g.respawnName = placeName(scene, *site);
    }
    if (g.hp > maxHp(scene, state)) g.hp = maxHp(scene, state);

    // Fallen: wait, then wake where she last rested.
    const bool alive = g.deadUntil == 0;
    if (!alive && tick >= g.deadUntil) {
        g.deadUntil = 0;
        g.hp = maxHp(scene, state);
        g.invulnUntil = tick + RESPAWN_INVULN;
        teleportHero(scene, state, hero, g.respawn, out);
        restoreHeroClip(scene, state, hero, out);
        uiClearGroup(state, "game.death", out);
        showToast(scene, state, "You wake in " + g.respawnName + ".", out);
        me = g.respawn;
    }

    // The world around her.
    updateSites(scene, state, me, out);

    // Clare's own animation: strike and hurt poses give way to walking/idle.
    if (g.strikeUntil && tick >= g.strikeUntil) { g.strikeUntil = 0; restoreHeroClip(scene, state, hero, out); }
    if (g.hurtUntil && tick >= g.hurtUntil) {
        g.hurtUntil = 0;
        uiClearGroup(state, "game.flash", out);
        if (g.deadUntil == 0) restoreHeroClip(scene, state, hero, out);
    }
    // Blink while untouchable.
    if (g.deadUntil == 0 && tick < g.invulnUntil) {
        if (tick >= g.lastBlink + BLINK_TICKS) {
            g.lastBlink = tick;
            g.blinkOff = !g.blinkOff;
            setHeroAlpha(scene, state, hero, g.blinkOff ? 0.35f : 1.0f, out);
        }
    } else if (g.blinkOff) {
        g.blinkOff = false;
        setHeroAlpha(scene, state, hero, 1.0f, out);
    }
    // Footsteps.
    if (g.deadUntil == 0 && heroMoving(state, hero) && tick >= g.nextStep) {
        g.nextStep = tick + STEP_TICKS;
        cue(out, Sfx::Step, me, false, 0.85f + 0.3f * static_cast<float>((tick * 7u) % 11u) / 11.0f, 0.7f);
    }

    // Strike.
    if (pressed && alive && !gameBlocksInput(state)) strike(scene, state, out);

    const bool canFight = alive && !g.title;
    stepEnemies(scene, state, me, canFight && g.deadUntil == 0, out);
    stepNpcs(scene, state, me, out);
    if (!g.title) stepMochi(scene, state, me, alive && g.deadUntil == 0, out);

    // The Spire opens for three shards.
    if (g.gate && foresightTier(scene, state) >= cfg.shardsToWin) {
        auto gp = state.entities.count(g.gate) ? state.entities.at(g.gate).pos : me;
        removeEntity(scene, state, g.gate, out);
        g.gate = 0;
        cue(out, Sfx::Gate, gp, false);
        showToast(scene, state, "The Spire's gate grinds open.", out);
    }

    // The ending: a pause, the epilogue, then the end screen.
    if (g.ending == 1 && tick >= g.endingAt && !talking) {
        g.ending = 2;
        startDialogue(scene, state, "ending", 0, out);
    } else if (g.ending == 2 && !state.talk.active) {
        g.ending = 3;
        showTheEnd(scene, state, out);
    }

    // Effects that have run their course.
    for (auto it = g.fx.begin(); it != g.fx.end(); ) {
        if (tick >= it->at) { removeEntity(scene, state, it->id, out); it = g.fx.erase(it); }
        else ++it;
    }

    // Entering a place: say its name.
    auto site = scene.terrain.world.siteAtCell(static_cast<int>(std::floor(me.x)),
                                               static_cast<int>(std::floor(me.z)));
    const uint64_t place = (site->kind != SiteKind::None && site->contains(me.x, me.z)) ? site->key : 0;
    if (place != g.placeKey) {
        g.placeKey = place;
        if (place && !g.title) showToast(scene, state, placeName(scene, *site), out);
    }

    g.mood = chooseMood(scene, state, me);
    refreshGameHud(scene, state, out);
}

// --- Config ---------------------------------------------------------------------------------

namespace {

bool readKind(const JsonValue& v, EnemyKind& k, const std::string& ctx, std::string& error) {
    if (!v.isObject()) { error = ctx + ": must be an object"; return false; }
    auto num = [&](const char* key, float& dst) {
        if (const JsonValue* x = v.find(key)) dst = static_cast<float>(x->number(dst));
    };
    auto inum = [&](const char* key, int& dst) {
        if (const JsonValue* x = v.find(key)) dst = static_cast<int>(x->number(dst));
    };
    if (const JsonValue* n = v.find("name")) k.name = n->string();
    inum("hp", k.hp); num("speed", k.speed); num("aggro", k.aggro);
    num("lungeRange", k.lungeRange); num("lungeDist", k.lungeDist); num("lungeTime", k.lungeTime);
    num("windupMin", k.windupMin); num("windupMax", k.windupMax); num("recover", k.recover);
    inum("damage", k.damage); num("scale", k.scale); num("radius", k.radius);
    inum("combo", k.combo); inum("coins", k.coins);
    if (k.hp < 1 || k.speed <= 0 || k.lungeTime <= 0 || k.windupMin <= 0 ||
        k.windupMax < k.windupMin || k.combo < 1 || k.radius <= 0 || k.radius > 1.0f) {
        error = ctx + ": hp, speed, lungeTime, windupMin and combo must be positive, "
                      "windupMax >= windupMin, radius in (0, 1]";
        return false;
    }
    return true;
}

} // namespace

bool readGameConfig(const JsonValue& v, int sheetCount, GameConfig& out, std::string& error) {
    if (!v.isObject()) { error = "game: must be an object"; return false; }
    GameConfig g;
    g.enabled = true;
    auto inum = [&](const char* key, int& dst) {
        if (const JsonValue* x = v.find(key)) dst = static_cast<int>(x->number(dst));
    };
    inum("peopleSheet", g.peopleSheet);
    inum("creatureSheet", g.creatureSheet);
    inum("propSheet", g.propSheet);
    inum("playerHp", g.playerHp);
    inum("maxCharms", g.maxCharms);
    inum("charmPrice", g.charmPrice);
    inum("shardsToWin", g.shardsToWin);
    for (int s : {g.peopleSheet, g.creatureSheet, g.propSheet})
        if (s < 0 || s >= sheetCount) { error = "game: sheet indices must index 'sheets'"; return false; }
    if (g.playerHp < 1 || g.shardsToWin < 1 || g.shardsToWin > 3) {
        error = "game: playerHp must be >= 1 and shardsToWin between 1 and 3";
        return false;
    }
    if (const JsonValue* f = v.find("foresight")) {
        if (!f->isArray() || f->arr.size() != 4) { error = "game.foresight: expected 4 numbers"; return false; }
        for (int i = 0; i < 4; ++i) g.foresight[i] = static_cast<float>(f->arr[i].number(g.foresight[i]));
    }
    if (const JsonValue* f = v.find("shimAlpha")) {
        if (!f->isArray() || f->arr.size() != 4) { error = "game.shimAlpha: expected 4 numbers"; return false; }
        for (int i = 0; i < 4; ++i) g.shimAlpha[i] = static_cast<float>(f->arr[i].number(g.shimAlpha[i]));
    }
    if (const JsonValue* ks = v.find("kinds")) {
        if (!ks->isArray() || ks->arr.empty()) { error = "game.kinds: must be a non-empty array"; return false; }
        for (size_t i = 0; i < ks->arr.size(); ++i) {
            EnemyKind k;
            if (!readKind(ks->arr[i], k, "game.kinds[" + std::to_string(i) + "]", error)) return false;
            g.kinds.push_back(k);
        }
    }
    if (const JsonValue* b = v.find("boss"))
        if (!readKind(*b, g.boss, "game.boss", error)) return false;
    out = std::move(g);
    return true;
}

// --- What a player sees, in words -------------------------------------------------------------

std::string describeForPlayer(const Scene& scene, const SimState& state) {
    const GameState& g = state.game;
    const uint64_t tick = state.clock.tick;
    const float now = timeAt(tick);
    const EntityId hero = heroOf(scene, state);
    const Vec3 me = flat(heroPos(scene, state));
    Vec3 fwd, right;
    rigAxes(state.rig, fwd, right);
    std::string s;
    char buf[512];

    const char* screen = g.title ? "TITLE SCREEN (press space to begin)"
                       : g.ending == 3 ? "THE END screen (press space to keep exploring)"
                       : g.deadUntil ? "FALLEN (you will wake shortly)"
                       : state.talk.active ? "IN CONVERSATION"
                       : "PLAYING";
    std::snprintf(buf, sizeof(buf), "== %s | play time %d:%02d ==\n", screen,
                  static_cast<int>(now) / 60, static_cast<int>(now) % 60);
    s += buf;
    const int coins = state.inventory.count("coin") ? state.inventory.at("coin") : 0;
    const int shards = state.inventory.count("shard") ? state.inventory.at("shard") : 0;
    const int charms = state.inventory.count("charm") ? state.inventory.at("charm") : 0;
    std::snprintf(buf, sizeof(buf), "Hearts %d/%d | coins %d | echo shards %d/%d | charms %d | foresight %.2f s (tier %d)\n",
                  g.hp, maxHp(scene, state), coins, shards, scene.game.shardsToWin, charms,
                  scene.game.foresight[foresightTier(scene, state)], foresightTier(scene, state));
    s += buf;
    const bool dungeon = state.rig.view == RIG_DUNGEON;
    std::snprintf(buf, sizeof(buf), "Camera: %s view, facing %s. Movement is camera-relative: w=forward(up on the map), s=back, a=left, d=right.\n",
                  dungeon ? "dungeon (behind Clare)" : "top-down", facingName(state.rig.quarter));
    s += buf;
    auto site = scene.terrain.world.siteAtCell(static_cast<int>(std::floor(me.x)), static_cast<int>(std::floor(me.z)));
    if (site->kind != SiteKind::None && site->contains(me.x, me.z))
        s += "Place: " + placeName(scene, *site) + "\n";
    else
        s += "Place: the wilds\n";
    std::snprintf(buf, sizeof(buf), "Position (for your notes): x=%.1f z=%.1f (north is -z)\n", me.x, me.z);
    s += buf;

    if (state.talk.active) {
        const Dialogue* d = state.talk.generated ? &state.talk.lines
                          : (scene.dialogues.count(state.talk.id) ? &scene.dialogues.at(state.talk.id) : nullptr);
        if (d && state.talk.line >= 0) {
            const DialogueLine& l = d->lines[state.talk.line];
            std::string who = l.speaker.empty() ? "(narration)"
                            : l.speaker == "@" ? (state.talk.hasPartnerLook ? state.talk.partnerLook.name : "?")
                            : (scene.speakers.count(l.speaker) ? scene.speakers.at(l.speaker).name : l.speaker);
            s += "Dialogue box: [" + who + "] \"" + l.text + "\"";
            s += state.talk.revealed ? "\n" : " (still typing; space shows it all)\n";
            if (state.talk.revealed && !l.choices.empty()) {
                for (size_t i = 0; i < l.choices.size(); ++i)
                    s += std::string(static_cast<int>(i) == state.talk.choice ? "  > " : "    ") +
                         l.choices[i].text + "\n";
                s += "  (up/down or w/s move the cursor, space confirms)\n";
            } else if (state.talk.revealed) {
                s += "  (space: next)\n";
            }
        }
    }

    // Who and what is around, nearest first.
    struct Thing { float d; std::string text; };
    std::vector<Thing> things;
    auto relative = [&](Vec3 p) {
        Vec3 d = flat(p - me);
        float ahead = dot(d, fwd), side = dot(d, right);
        std::string w;
        if (std::fabs(ahead) > 0.6f) w += ahead > 0 ? "ahead" : "behind";
        if (std::fabs(side) > 0.6f) w += std::string(w.empty() ? "" : "-") + (side > 0 ? "right" : "left");
        if (w.empty()) w = "right here";
        std::snprintf(buf, sizeof(buf), "%.1f %s", length(d), w.c_str());
        return std::string(buf);
    };
    for (const auto& kv : state.game.enemies) {
        const EnemyAI& ai = kv.second;
        if (!state.entities.count(kv.first)) continue;
        Vec3 p = flat(motionAt(state.entities.at(kv.first), now));
        float d = dist2D(p, me);
        if (d > 16.0f) continue;
        const EnemyKind& k = kindOf(scene.game, ai);
        const char* st = ai.state == Foe::Idle ? "wandering" : ai.state == Foe::Chase ? "coming at you"
                       : ai.state == Foe::Windup ? "WINDING UP a lunge" : ai.state == Foe::Lunge ? "LUNGING"
                       : ai.state == Foe::Recover ? "dazed (hits do double damage)" : "staggered";
        std::string text = std::string(ai.kind < 0 ? "BOSS " : "creature ") + k.name + ": " + relative(p) +
                           ", " + st + ", hp " + std::to_string(ai.hp) + "/" + std::to_string(k.hp);
        auto gh = state.entities.find(ai.ghost);
        if (gh != state.entities.end() && gh->second.tint.w > 0.0f)
            text += ", its shim (future self) is at " + relative(gh->second.pos);
        things.push_back({d, text});
    }
    for (const auto& kv : state.interact) {
        if (!state.entities.count(kv.first)) continue;
        Vec3 p = flat(motionAt(state.entities.at(kv.first), now));
        float d = dist2D(p, me);
        if (d > 16.0f) continue;
        const Interactable& w = kv.second;
        std::string text = !w.talk.empty() ? (w.name + " (" + (w.role.empty() ? "person" : w.role) + ", can talk)")
                                           : ("item: " + scene.itemName(w.item) + (w.item == "shard" ? " (in a chest)" : ""));
        things.push_back({d, text + ": " + relative(p)});
    }
    std::sort(things.begin(), things.end(), [](const Thing& a, const Thing& b) { return a.d < b.d; });
    s += "Nearby:\n";
    if (things.empty()) s += "  nothing within 16 cells\n";
    for (size_t i = 0; i < things.size() && i < 14; ++i) s += "  - " + things[i].text + "\n";

    // A local map, rotated so that forward is up.
    s += "Map around you (forward is up; @ = you; 1 char = 1 cell):\n";
    const int R = 9;
    auto glyphAt = [&](int cx, int cz) -> char {
        CellDesc d = scene.terrain.describe(cx, cz);
        if (!d.exists) return ' ';
        if (d.height >= 3) return 'W';
        if (d.height == 2) return '#';
        if (d.height == 1) return '%';
        if (d.solid) return '~';
        if (d.hasProp) return d.propSolid ? 'T' : ',';
        if (d.floor == 7 || d.floor == 15) return '=';
        if (d.floor == 8) return '.';
        return '\'';
    };
    std::map<uint64_t, char> marks;
    for (const auto& kv : state.game.enemies)
        if (state.entities.count(kv.first)) {
            Vec3 p = motionAt(state.entities.at(kv.first), now);
            marks[cellKey(static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.z)))] = kv.second.kind < 0 ? 'B' : 'E';
        }
    for (const auto& kv : state.interact)
        if (state.entities.count(kv.first)) {
            Vec3 p = motionAt(state.entities.at(kv.first), now);
            char c = !kv.second.talk.empty() ? 'N' : kv.second.item == "coin" ? '$' : kv.second.item == "shard" ? '*' : '+';
            marks[cellKey(static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.z)))] = c;
        }
    for (const auto& kv : state.attrs)
        if (kv.second.solid && !state.interact.count(kv.first) && state.entities.count(kv.first)) {
            Vec3 p = state.entities.at(kv.first).pos;
            uint64_t k = cellKey(static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.z)));
            if (!marks.count(k)) marks[k] = kv.first == g.gate ? 'G' : 'D';
        }
    const int mx = static_cast<int>(std::floor(me.x)), mz = static_cast<int>(std::floor(me.z));
    const int fx = static_cast<int>(std::lround(fwd.x)), fz = static_cast<int>(std::lround(fwd.z));
    const int rxs = static_cast<int>(std::lround(right.x)), rzs = static_cast<int>(std::lround(right.z));
    for (int a = R; a >= -R / 2; --a) {
        std::string row = "  ";
        for (int b = -R - 3; b <= R + 3; ++b) {
            const int cx = mx + fx * a + rxs * b, cz = mz + fz * a + rzs * b;
            char c;
            if (a == 0 && b == 0) c = '@';
            else {
                auto m = marks.find(cellKey(cx, cz));
                c = m != marks.end() ? m->second : glyphAt(cx, cz);
            }
            row += c;
        }
        s += row + "\n";
    }
    s += "Legend: # wall  % low wall  W tall wall  ~ water  T tree/rock/bush (blocks)  , plant  = road/planks  . stone floor  ' ground\n"
         "        E creature  B boss  N person  $ coin  * chest (shard)  + heart  D solid object  G gate\n";
    if (state.ui.toastUntil > tick) s += "(a message is showing at the top of the screen)\n";
    (void)hero;
    return s;
}

} // namespace cv
