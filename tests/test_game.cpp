// test_game.cpp — the RPG (src/levels/world.json): generated sprites, words and
// places; the creatures and their shims; fighting, falling, buying, finding
// shards; the Spire and the ending; and that all of it replays exactly.
#include "test_harness.h"

#include "dialogue.h"
#include "game.h"
#include "grammar.h"
#include "json.h"
#include "scene.h"
#include "sim.h"
#include "sprites.h"
#include "worldgen.h"

#include <cmath>
#include <cstring>
#include <deque>
#include <set>
#include <string>

using namespace cv;

namespace {

bool loadGame(Scene& scene) {
    std::string err;
    bool ok = loadScene("src/levels/world.json", scene, err);
    CHECK_MSG(ok, err.c_str());
    return ok;
}

struct Player {
    const Scene& scene;
    SimState st;
    explicit Player(const Scene& s) : scene(s), st(makeSimState(s)) {}

    void tick(const char* press = nullptr, const char* hold = nullptr, const char* hold2 = nullptr) {
        ResolvedActions a;
        if (press) { a.pressed.insert(press); a.down.insert(press); }
        if (hold) a.down.insert(hold);
        if (hold2) a.down.insert(hold2);
        Diff d;
        stepSim(scene, st, a, d);
    }
    void wait(int ticks) { for (int i = 0; i < ticks; ++i) tick(); }
    void press(const char* action) { tick(action); tick(); }
    EntityId hero() const { return scene.rigFollow; }
    Vec3 pos() const { return motionAt(st.entities.at(hero()), static_cast<float>(st.clock.time())); }
    void teleport(float x, float z) {
        Instance& h = st.entities.at(hero());
        h.pos = {x, h.pos.y, z};
        setMotion(h, {0, 0, 0}, {0, 0, 0}, static_cast<float>(st.clock.time()));
        st.attrs.at(hero()).faceDir = {0, 0, -1};
        wait(1);
    }
    // Past the title screen and the introduction.
    void begin() {
        wait(2);
        press("interact");
        for (int i = 0; i < 40 && st.talk.active; ++i) press("interact");
    }
    const DialogueLine* line() const {
        if (!st.talk.active || st.talk.line < 0) return nullptr;
        const Dialogue& d = st.talk.generated ? st.talk.lines : scene.dialogues.at(st.talk.id);
        return &d.lines[st.talk.line];
    }
    // Read the conversation to its end, picking `choice` whenever offered.
    void readAll(int choice = 0) {
        for (int guard = 0; guard < 60 && st.talk.active; ++guard) {
            if (!st.talk.revealed) { press("interact"); continue; }
            const DialogueLine* l = line();
            for (int c = 0; l && !l->choices.empty() && c < choice; ++c) press("move_south");
            press("interact");
        }
    }
    int item(const char* id) const {
        auto it = st.inventory.find(id);
        return it == st.inventory.end() ? 0 : it->second;
    }
    // The nearest generated person with a role.
    EntityId personWithRole(const std::string& role) const {
        EntityId best = 0;
        float bd = 1e9f;
        for (const auto& kv : st.interact) {
            if (kv.second.role != role || !st.entities.count(kv.first)) continue;
            Vec3 p = st.entities.at(kv.first).pos;
            float d = std::fabs(p.x - pos().x) + std::fabs(p.z - pos().z);
            if (d < bd) { bd = d; best = kv.first; }
        }
        return best;
    }
};

float dist2D(Vec3 a, Vec3 b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z)); }

// Flood fill over walkable cells from (x0, z0); can it reach (x1, z1)?
bool walkable(const Scene& scene, int x0, int z0, int x1, int z1, int limit = 20000) {
    std::set<uint64_t> seen;
    std::deque<std::pair<int, int>> todo = {{x0, z0}};
    seen.insert(cellKey(x0, z0));
    while (!todo.empty() && static_cast<int>(seen.size()) < limit) {
        auto [x, z] = todo.front();
        todo.pop_front();
        if (x == x1 && z == z1) return true;
        const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (auto& k : d) {
            int nx = x + k[0], nz = z + k[1];
            if (seen.count(cellKey(nx, nz))) continue;
            if (scene.terrain.describe(nx, nz).solid) continue;
            seen.insert(cellKey(nx, nz));
            todo.push_back({nx, nz});
        }
    }
    return false;
}

// --- Generated art -----------------------------------------------------------------

void test_sprites() {
    PixelSheet a = generatePeople(7), b = generatePeople(7), c = generatePeople(8);
    CHECK(a.cols == PERSON_POSES && a.rows == PERSON_VARIANTS);
    CHECK(a.width == PERSON_W * PERSON_POSES && a.height == PERSON_H * PERSON_VARIANTS);
    CHECK(a.rgba == b.rgba);          // same seed, same people
    CHECK(a.rgba != c.rgba);          // another seed, other people
    auto opaque = [](const PixelSheet& s, int col, int row) {
        const int cw = s.width / s.cols, ch = s.height / s.rows;
        int n = 0;
        for (int y = 0; y < ch; ++y)
            for (int x = 0; x < cw; ++x)
                n += s.rgba[((row * ch + y) * s.width + col * cw + x) * 4 + 3] != 0;
        return n;
    };
    for (int v = 0; v < PERSON_VARIANTS; ++v)
        for (int p = 0; p < PERSON_POSES; ++p) CHECK(opaque(a, p, v) > 200);
    // Poses differ from each other (walking actually moves).
    auto cellBytes = [](const PixelSheet& s, int col, int row) {
        const int cw = s.width / s.cols, ch = s.height / s.rows;
        std::vector<uint8_t> out;
        for (int y = 0; y < ch; ++y)
            for (int x = 0; x < cw; ++x)
                for (int k = 0; k < 4; ++k) out.push_back(s.rgba[((row * ch + y) * s.width + col * cw + x) * 4 + k]);
        return out;
    };
    CHECK(cellBytes(a, POSE_WALK0, 0) != cellBytes(a, POSE_WALK2, 0));
    CHECK(cellBytes(a, POSE_IDLE0, 5) != cellBytes(a, POSE_IDLE0, 30));   // people differ

    PixelSheet cr = generateCreatures(7);
    CHECK(cr.cols == CREATURE_POSES && cr.rows == CREATURE_VARIANTS);
    for (int v = 0; v < CREATURE_VARIANTS; ++v)
        for (int p = 0; p < CREATURE_POSES; ++p) CHECK(opaque(cr, p, v) > 80);
    CHECK(cellBytes(cr, CPOSE_IDLE0, 3) != cellBytes(cr, CPOSE_WINDUP, 3));

    PixelSheet pr = generateProps(7);
    CHECK(pr.cols == PROP_COLS && pr.rows == PROP_ROWS);
    for (int cell : {PROP_COIN, PROP_SHARD, PROP_HEART_FULL, PROP_CHEST, PROP_SLASH, PROP_SHADOW,
                     PROP_RING, PROP_WELL, PROP_GATE, PROP_BRAZIER, PROP_BEACON})
        CHECK(opaque(pr, cell % PROP_COLS, cell / PROP_COLS) > 20);

    PixelSheet x;
    CHECK(generateSheet("people", 3, x) && !generateSheet("dragons", 3, x));
}

// --- Generated words ----------------------------------------------------------------

void test_grammar() {
    Grammar g;
    std::string err;
    JsonValue v;
    CHECK(JsonParser::parse(R"({"greet": ["hello #who#", "hi #who#"], "who": ["friend", "stranger"],
                               "loop": "#loop#!", "name": "{name}"})", v, err));
    CHECK(readGrammar(v, g, err));
    Rng r1(5), r2(5);
    std::string a = expandRule(g, "greet", r1), b = expandRule(g, "greet", r2);
    CHECK(a == b);
    CHECK(a.find("friend") != std::string::npos || a.find("stranger") != std::string::npos);
    Rng r3(1);
    CHECK(expand(g, "#greet.cap#", r3)[0] == 'H');
    Rng r4(1);
    CHECK(expand(g, "{name} says #name#", r4, {{"name", "Pim"}}) == "Pim says Pim");
    Rng r5(1);
    CHECK(expand(g, "#nope#", r5) == "((nope))");
    Rng r6(1);
    CHECK(expandRule(g, "loop", r6).size() < 200);   // self-reference terminates
    Grammar bad;
    JsonValue w;
    CHECK(JsonParser::parse(R"({"x": [1, 2]})", w, err));
    CHECK(!readGrammar(w, bad, err) && err.find("grammar.x") != std::string::npos);

    // Every rule the game uses exists in game.json's grammar.
    Scene scene;
    if (!loadGame(scene)) return;
    for (const char* rule : {"home_name", "village_name", "ruin_name", "shrine_name", "spire_name",
                             "person_name", "greeting", "smalltalk", "lore", "hint_ruin", "hint_none",
                             "fork", "offroad", "elder_intro", "elder_again", "elder_rest", "elder_menu",
                             "spire_closed", "spire_open", "fight_tip", "farewell", "merchant_hello",
                             "merchant_offer", "merchant_sold", "merchant_poor", "merchant_bye",
                             "merchant_soldout", "hermit_hello", "hermit_heal", "fallen"})
        CHECK_MSG(scene.grammar.has(rule), rule);
    // ...and nothing expands to a gap.
    for (const auto& kv : scene.grammar.rules)
        for (int s = 0; s < 20; ++s) {
            Rng r(static_cast<uint64_t>(s) * 977 + kv.first.size());
            std::string out = expandRule(scene.grammar, kv.first, r,
                                         {{"name", "N"}, {"place", "P"}, {"dir", "north"}, {"far", "far"},
                                          {"ruin", "R"}, {"fork", "F"}, {"shards", "1"}, {"need", "2"},
                                          {"price", "5"}, {"result", "R"}, {"stars", "2"}});
            CHECK_MSG(out.find("((") == std::string::npos && out.find('{') == std::string::npos,
                      (kv.first + " -> " + out).c_str());
        }
}

// --- Generated places ----------------------------------------------------------------

void test_worldgen() {
    Scene scene;
    if (!loadGame(scene)) return;
    const WorldGen& w = scene.terrain.world;
    CHECK(w.enabled);
    CHECK(w.siteAt(0, 0)->kind == SiteKind::Village);
    CHECK(w.siteAt(0, w.spireRegionZ)->kind == SiteKind::Spire);
    CHECK(w.siteAt(1, -1)->kind == SiteKind::Ruin);
    CHECK(w.siteAt(-1, -2)->kind == SiteKind::Ruin);
    CHECK(w.siteAt(1, -3)->kind == SiteKind::Ruin);

    // A site is a pure function of its region: rebuilt, it is the same.
    WorldGen copy = w;
    for (int rz = -6; rz <= 2; ++rz)
        for (int rx = -3; rx <= 3; ++rx) {
            auto a = w.siteAt(rx, rz), b = copy.siteAt(rx, rz);
            CHECK(a->kind == b->kind && a->x0 == b->x0 && a->cells == b->cells &&
                  a->spawns.size() == b->spawns.size());
        }

    // The road: continuous (shifts at most one cell per row) and always walkable.
    for (int z = -300; z < 100; ++z) {
        CHECK(std::abs(w.roadCenterX(z + 1) - w.roadCenterX(z)) <= 1);
        CHECK(std::abs(w.roadCenterX(z)) <= 12);
    }

    // Every ruin's shard can be walked to from its entrance; every spawn stands
    // on open ground; villagers can be reached from the road.
    int ruins = 0;
    for (int rz = -8; rz <= 3; ++rz)
        for (int rx = -3; rx <= 3; ++rx) {
            auto s = w.siteAt(rx, rz);
            for (const SpawnSpec& sp : s->spawns) {
                if (sp.role == "spiregate") continue;
                CHECK_MSG(!scene.terrain.describe(sp.x, sp.z).solid, sp.role.c_str());
            }
            if (s->kind == SiteKind::Ruin) {
                ++ruins;
                int ex = s->entranceX, ez = s->entranceZ;
                for (const SpawnSpec& sp : s->spawns)
                    if (sp.role == "chest") CHECK(walkable(scene, ex, ez, sp.x, sp.z));
                // A branch road runs from the entrance to the main road, and
                // you can walk it.
                if (s->branch) {
                    int rc = w.roadCenterX(s->entranceZ);
                    CHECK(walkable(scene, ex, ez, rc, s->entranceZ));
                    CHECK(w.cellAt(ex + (rc > ex ? 1 : -1), ez) == '=');
                }
            }
            if (s->kind == SiteKind::Village && std::abs(rx) <= 1) {
                int rc = w.roadCenterX(s->z0 + s->h / 2);
                for (const SpawnSpec& sp : s->spawns)
                    if (sp.role == "elder" || sp.role == "merchant")
                        CHECK(walkable(scene, rc, s->z0 + s->h / 2, sp.x, sp.z + 1) ||
                              walkable(scene, rc, s->z0 + s->h / 2, sp.x + 1, sp.z));
            }
        }
    CHECK(ruins >= 6);
    // The Spire: on the road, its gate facing the way you come.
    auto spire = w.siteAt(0, w.spireRegionZ);
    CHECK(walkable(scene, w.roadCenterX(spire->z0 + 30), spire->z0 + 30, spire->x0 + 11, spire->z0 + 10));
}

// --- Creatures and their shims ----------------------------------------------------------

void test_forecast_exact() {
    Scene scene;
    if (!loadGame(scene)) return;
    // Open ground far from anything: find a cell with nothing solid around it.
    Vec3 home = {0, 0, 0};
    bool found = false;
    for (int z = 300; z < 400 && !found; z += 3)
        for (int x = 200; x < 300 && !found; x += 3)
            if (!scene.terrain.blocksCircle(x + 0.5f, z + 0.5f, 3.0f)) { home = {x + 0.5f, 0, z + 0.5f}; found = true; }
    CHECK(found);
    for (int kind = 0; kind < static_cast<int>(scene.game.kinds.size()); ++kind) {
        EnemyAI ai;
        ai.kind = kind;
        ai.hp = scene.game.kinds[kind].hp;
        ai.home = home;
        ai.rng = 12345 + kind;
        ai.comboLeft = scene.game.kinds[kind].combo;
        Instance inst = makeBillboard(home, {1, 1});
        const Vec3 player = home + Vec3{2.0f, 0.0f, 1.5f};
        uint64_t tick = 100;
        bool sawWindup = false, sawLunge = false;
        for (int t = 0; t < 400; ++t) {
            // The shim's promise, 60 ticks ahead...
            Forecast f = forecastEnemy(scene, ai, inst, player, tick, 60);
            // ...kept, when the player indeed holds still.
            EnemyAI a = ai;
            Instance i = inst;
            for (int k = 1; k <= 60; ++k) stepEnemyCore(scene, a, i, player, tick + k);
            Vec3 real = motionAt(i, static_cast<float>((tick + 60) * SIM_DT));
            CHECK(std::fabs(real.x - f.pos.x) < 1e-4f && std::fabs(real.z - f.pos.z) < 1e-4f);
            ++tick;
            uint32_t ev = stepEnemyCore(scene, ai, inst, player, tick);
            if (ev & ENEMY_WINDUP) sawWindup = true;
            if (ev & ENEMY_LUNGE) sawLunge = true;
        }
        CHECK(sawWindup && sawLunge);   // it does fight
    }
}

// --- The game, played ---------------------------------------------------------------------

void test_title_and_intro() {
    Scene scene;
    if (!loadGame(scene)) return;
    Player p(scene);
    p.wait(3);
    CHECK(p.st.game.title);
    CHECK(p.st.ui.groups.count("game.title") == 1);
    Vec3 start = p.pos();
    for (int i = 0; i < 30; ++i) p.tick(nullptr, "move_north");
    CHECK(dist2D(p.pos(), start) < 1e-4f);              // the title holds her still
    p.press("interact");
    CHECK(!p.st.game.title && p.st.talk.active && p.st.talk.id == "intro");
    CHECK(p.st.ui.groups.count("game.title") == 0);
    p.readAll();
    CHECK(!p.st.talk.active);
    // She starts in Hearthmere, on open ground, at full health.
    CHECK(p.st.game.hp == scene.game.playerHp);
    CHECK(!scene.terrain.blocksCircle(start.x, start.z, 0.26f));
    for (int i = 0; i < 30; ++i) p.tick(nullptr, "move_north");
    CHECK(p.pos().z < start.z - 1.0f);
    CHECK(p.st.ui.groups.count("game.hud") == 1);
}

void test_elder_and_hints() {
    Scene scene;
    if (!loadGame(scene)) return;
    Player p(scene);
    p.begin();
    EntityId elder = p.personWithRole("elder");
    CHECK(elder != 0);
    if (!elder) return;
    Vec3 e = p.st.entities.at(elder).pos;
    p.teleport(e.x, e.z + 1.0f);
    p.st.game.hp = 2;
    p.press("interact");
    CHECK(p.st.talk.active && p.st.talk.generated && p.st.talk.partner == elder);
    CHECK(p.st.talk.hasPartnerLook && p.st.talk.partnerLook.name.find("Elder ") == 0);
    CHECK(p.line()->speaker == "@");
    // Read on to the menu; ask where the shards are.
    for (int g = 0; g < 10 && p.line() && p.line()->choices.empty(); ++g) { p.press("interact"); p.press("interact"); }
    const DialogueLine* menu = p.line();
    CHECK(menu && menu->choices.size() == 4);
    p.press("interact");                                  // (finish typing if still)
    p.wait(2);
    p.press("interact");                                  // first choice: shards
    CHECK(p.line() != nullptr);
    std::string hint = p.line() ? p.line()->text : "";
    bool hasDir = hint.find("north") != std::string::npos || hint.find("south") != std::string::npos ||
                  hint.find("east") != std::string::npos || hint.find("west") != std::string::npos;
    CHECK_MSG(hasDir, hint.c_str());
    p.readAll();
    CHECK(!p.st.talk.active);
    // Resting with the elder healed her and made this her waking place.
    CHECK(p.st.game.hp == maxHp(scene, p.st));
    CHECK(dist2D(p.st.game.respawn, p.pos()) < 0.5f);
    CHECK(p.st.game.respawnName == "Hearthmere");
    // The second visit is not the first.
    p.press("interact");
    CHECK(p.line() && p.line()->text.find("Elder") == std::string::npos);
    p.readAll(3);
}

void test_merchant() {
    Scene scene;
    if (!loadGame(scene)) return;
    Player p(scene);
    p.begin();
    EntityId m = p.personWithRole("merchant");
    CHECK(m != 0);
    if (!m) return;
    Vec3 mp = p.st.entities.at(m).pos;
    p.teleport(mp.x - 1.0f, mp.z);
    // No coins: the sale falls through.
    p.press("interact");
    p.readAll(0);
    CHECK(p.item("charm") == 0);
    // With coins: one charm, one more heart.
    p.st.inventory["coin"] = 7;
    const int before = maxHp(scene, p.st);
    p.press("interact");
    p.readAll(0);
    CHECK(p.item("charm") == 1 && p.item("coin") == 2);
    CHECK(maxHp(scene, p.st) == before + 1);
    p.wait(2);
    CHECK(p.st.game.hp == maxHp(scene, p.st));            // and topped up
}

// Teleport into the first ruins' first room with creatures.
std::shared_ptr<const Site> firstRuin(const Scene& scene) { return scene.terrain.world.siteAt(1, 0); }

void test_combat() {
    Scene scene;
    if (!loadGame(scene)) return;
    Player p(scene);
    p.begin();
    auto ruin = firstRuin(scene);
    CHECK(ruin->kind == SiteKind::Ruin);
    // Stand in the middle of a room with a creature.
    const SpawnSpec* foe = nullptr;
    for (const SpawnSpec& sp : ruin->spawns) if (sp.role == "creature") { foe = &sp; break; }
    CHECK(foe != nullptr);
    if (!foe) return;
    p.teleport(foe->x - 1.5f, foe->z + 1.5f);
    p.wait(1);
    CHECK(!p.st.game.enemies.empty());

    // Stand still: sooner or later a lunge lands — and only one, thanks to the blink.
    const int hp0 = p.st.game.hp;
    int t = 0;
    for (; t < 600 && p.st.game.hp == hp0; ++t) p.tick();
    CHECK(p.st.game.hp < hp0);
    CHECK(p.st.clock.tick < p.st.game.invulnUntil);
    const int hp1 = p.st.game.hp;
    p.wait(30);
    CHECK(p.st.game.hp == hp1);                           // untouchable while blinking

    // Strike the nearest creature until it falls; dazed ones take double.
    int beaten = p.st.game.defeated;
    EntityId target = 0;
    float bd = 1e9f;
    for (const auto& kv : p.st.game.enemies) {
        float d = dist2D(motionAt(p.st.entities.at(kv.first), static_cast<float>(p.st.clock.time())), p.pos());
        if (d < bd) { bd = d; target = kv.first; }
    }
    CHECK(target != 0);
    for (int i = 0; i < 400 && p.st.game.enemies.count(target); ++i) {
        p.st.game.invulnUntil = p.st.clock.tick + 10;      // (keep her standing for the test)
        Vec3 e = motionAt(p.st.entities.at(target), static_cast<float>(p.st.clock.time()));
        p.teleport(e.x, e.z + 0.9f);
        p.tick("attack");
    }
    CHECK(!p.st.game.enemies.count(target));
    CHECK(p.st.game.defeated == beaten + 1);
    // It dropped coins; walking over them picks them up.
    int coinsLying = 0;
    for (const auto& kv : p.st.interact) if (kv.second.item == "coin") ++coinsLying;
    CHECK(coinsLying >= 1);
}

void test_shard_and_persistence() {
    Scene scene;
    if (!loadGame(scene)) return;
    Player p(scene);
    p.begin();
    auto ruin = firstRuin(scene);
    const SpawnSpec* chest = nullptr;
    for (const SpawnSpec& sp : ruin->spawns) if (sp.role == "chest") chest = &sp;
    CHECK(chest != nullptr);
    if (!chest) return;
    p.teleport(chest->x + 0.5f, chest->z + 0.5f);
    p.wait(2);
    CHECK(p.item("shard") == 1);
    CHECK(foresightTier(scene, p.st) == 1);
    CHECK(p.st.consumed.count(chest->key) == 1);
    // Walk far away (the ruin is dropped) and come back: the chest stays opened.
    p.teleport(300.0f, 300.0f);
    p.wait(2);
    p.teleport(chest->x + 0.5f, chest->z + 2.5f);
    p.wait(2);
    for (const auto& kv : p.st.interact) CHECK(kv.second.key != chest->key);
    CHECK(p.item("shard") == 1);
    // The elders now point elsewhere: this ruin is plundered.
}

void test_fall_and_wake() {
    Scene scene;
    if (!loadGame(scene)) return;
    Player p(scene);
    p.begin();
    const Vec3 home = p.st.game.respawn;
    auto ruin = firstRuin(scene);
    const SpawnSpec* foe = nullptr;
    for (const SpawnSpec& sp : ruin->spawns) if (sp.role == "creature") { foe = &sp; break; }
    p.teleport(foe->x - 1.5f, foe->z + 1.5f);
    p.st.game.hp = 1;
    for (int t = 0; t < 900 && p.st.game.deadUntil == 0; ++t) p.tick();
    CHECK(p.st.game.deadUntil != 0);
    CHECK(p.st.game.deaths == 1);
    CHECK(gameBlocksInput(p.st));
    const Vec3 at = p.pos();
    for (int i = 0; i < 20; ++i) p.tick(nullptr, "move_north");
    CHECK(dist2D(p.pos(), at) < 1e-3f);
    for (int t = 0; t < 400 && p.st.game.deadUntil != 0; ++t) p.tick();
    CHECK(p.st.game.deadUntil == 0);
    CHECK(dist2D(p.pos(), home) < 0.5f);
    CHECK(p.st.game.hp == maxHp(scene, p.st));
}

void test_spire_and_ending() {
    Scene scene;
    if (!loadGame(scene)) return;
    Player p(scene);
    p.begin();
    auto spire = scene.terrain.world.siteAt(0, scene.terrain.world.spireRegionZ);
    // Without the shards, the gate is shut.
    p.teleport(spire->entranceX + 0.5f, spire->entranceZ + 3.5f);
    p.wait(2);
    CHECK(p.st.game.gate != 0);
    EntityId gate = p.st.game.gate;
    for (int i = 0; i < 90; ++i) p.tick(nullptr, "move_north");
    CHECK(p.pos().z > spire->z0 + spire->h - 1);          // can't walk through
    // Three shards: it opens.
    p.st.inventory["shard"] = 3;
    p.wait(2);
    CHECK(p.st.game.gate == 0 && !p.st.entities.count(gate));
    // The boss, inside.
    EntityId boss = 0;
    for (const auto& kv : p.st.game.enemies) if (kv.second.kind < 0) boss = kv.first;
    CHECK(boss != 0);
    if (!boss) return;
    p.st.game.enemies.at(boss).hp = 1;
    for (int i = 0; i < 200 && p.st.game.enemies.count(boss); ++i) {
        p.st.game.invulnUntil = p.st.clock.tick + 10;
        Vec3 b = motionAt(p.st.entities.at(boss), static_cast<float>(p.st.clock.time()));
        p.teleport(b.x, b.z + 1.0f);
        p.tick("attack");
    }
    CHECK(!p.st.game.enemies.count(boss));
    CHECK(p.st.game.ending == 1);
    p.wait(120);
    CHECK(p.st.game.ending == 2 && p.st.talk.active && p.st.talk.id == "ending");
    p.readAll();
    p.wait(2);
    CHECK(p.st.game.ending == 3 && p.st.ui.groups.count("game.end") == 1);
    p.press("interact");
    CHECK(p.st.game.ending == 4 && p.st.ui.groups.count("game.end") == 0);
    // Beaten for good: back in the Spire later, no boss.
    p.teleport(300, 300);
    p.wait(2);
    p.teleport(spire->x0 + 11.5f, spire->z0 + 14.5f);
    p.wait(2);
    for (const auto& kv : p.st.game.enemies) CHECK(kv.second.kind >= 0);
}

void test_replay_and_description() {
    Scene scene;
    if (!loadGame(scene)) return;
    auto play = [&](Player& p) {
        p.begin();
        for (int t = 0; t < 2400; ++t) {
            const char* dir = (t / 120) % 4 == 0 ? "move_north" : (t / 120) % 4 == 1 ? "move_east"
                            : (t / 120) % 4 == 2 ? "move_north" : "move_west";
            p.tick(t % 37 == 0 ? "attack" : (t % 211 == 0 ? "interact" : nullptr), dir);
            if (p.st.talk.active && t % 9 == 0) p.press("interact");
        }
    };
    Player a(scene), b(scene);
    play(a);
    play(b);
    CHECK(a.st.entities.size() == b.st.entities.size());
    bool same = true;
    for (const auto& kv : a.st.entities) {
        auto it = b.st.entities.find(kv.first);
        if (it == b.st.entities.end() || std::memcmp(&kv.second, &it->second, sizeof(Instance)) != 0) same = false;
    }
    CHECK(same);
    CHECK(a.st.game.hp == b.st.game.hp && a.st.inventory == b.st.inventory && a.st.flags == b.st.flags);

    std::string d = describeForPlayer(scene, a.st);
    CHECK(d.find("Hearts") != std::string::npos && d.find("Map around you") != std::string::npos);
    CHECK(d.find("@") != std::string::npos);
}

} // namespace

// ZODIAC (src/levels/game.json): twelve animals and the thirteenth, every line they say.
void test_zodiac_rooms() {
    Scene scene;
    std::string err;
    bool ok = loadScene("src/levels/game.json", scene, err);
    CHECK_MSG(ok, err.c_str());
    if (!ok) return;
    CHECK(scene.game.rooms);
    CHECK(scene.game.roomDefs.size() == 13);
    std::set<std::string> powers;
    for (const RoomDef& r : scene.game.roomDefs) {
        powers.insert(r.power);
        std::string lower;
        for (char c : r.name) lower += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        for (const char* ev : {"start", "hit", "low", "land", "defeat"})
            CHECK_MSG(scene.grammar.has("z_" + lower + "_" + ev), r.name.c_str());
    }
    CHECK(powers.size() == 13);   // every animal fights its own way
    CHECK(scene.game.roomDefs.back().name == "Mochi");
}

void test_game() {
    test_zodiac_rooms();
    test_sprites();
    test_grammar();
    test_worldgen();
    test_forecast_exact();
    test_title_and_intro();
    test_elder_and_hints();
    test_merchant();
    test_combat();
    test_shard_and_persistence();
    test_fall_and_wake();
    test_spire_and_ending();
    test_replay_and_description();
}
