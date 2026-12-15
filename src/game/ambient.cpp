// ambient.cpp — see ambient.h. A recipe per room, placed in the wall band.
#include "ambient.h"
#include "ambient_sprites.h"
#include "zodiac_rooms.h"
#include "rng.h"

#include <cmath>

namespace cv {

namespace {

constexpr float AMB_HALF_PI = 1.5707963f;
constexpr float AMB_WALL_H = 2.0f;       // dressRoom's north/west/east wall height
constexpr float AMB_BAND = 1.4f;         // how far from a wall anything may stand
constexpr float AMB_DOOR_CLEAR = 1.7f;   // half-width kept free around a door
constexpr float AMB_PROP_CLEAR = 1.0f;   // distance kept from dressRoom's props
constexpr float AMB_SPACING = 0.9f;      // between two ambient items
constexpr float AMB_FLOOR_Y = 0.011f;    // above the floor tiles (0.006)

enum Kind { GROUND, FLAT, AIR, HIGH, WALL, CORNER, BEAM };

struct Item {
    int clip;
    Kind kind;
    int count;
    float size;    // world size of the 48-px cell
    float alpha;   // tint alpha (< 1 → translucent pass)
};

struct Recipe {
    Item items[4];
    int n;
};

// Indexed like ZODIAC_ROOMS: 0..11 animals, 12 Mochi, 13 hub.
const Recipe RECIPES[ZODIAC_ROOM_COUNT] = {
    {{{AMB_MOUSE, GROUND, 2, 0.7f, 1}, {AMB_GRAIN, FLAT, 2, 0.9f, 1}, {AMB_COBWEB, CORNER, 2, 0.9f, 1},
      {AMB_DUST, AIR, 1, 0.8f, 1}}, 4},                                                       // Rat
    {{{AMB_STRAW, GROUND, 3, 0.7f, 1}, {AMB_FLY, AIR, 2, 0.6f, 1}, {AMB_PUDDLE, FLAT, 2, 1.0f, 1}}, 3},  // Ox
    {{{AMB_LEAVES, FLAT, 4, 0.9f, 1}, {AMB_BUTTERFLY, AIR, 2, 0.6f, 1}, {AMB_GRASS, GROUND, 2, 0.7f, 1}}, 3},  // Tiger
    {{{AMB_FIREFLY, AIR, 4, 0.8f, 1}, {AMB_MOONGLINT, FLAT, 1, 1.2f, 1}, {AMB_CLOVER, FLAT, 3, 0.8f, 1}}, 3},  // Rabbit
    {{{AMB_SMOKE, GROUND, 2, 0.9f, 1}, {AMB_EMBERS, AIR, 2, 0.8f, 1}, {AMB_PETALS, FLAT, 3, 0.8f, 1}}, 3},  // Dragon
    {{{AMB_DRAGONFLY, AIR, 2, 0.6f, 1}, {AMB_RIPPLE, FLAT, 3, 1.0f, 1}, {AMB_MIST, GROUND, 3, 1.4f, 0.75f}}, 3},  // Snake
    {{{AMB_GRASS, GROUND, 5, 0.7f, 1}, {AMB_PENNANT, GROUND, 2, 0.8f, 1}}, 2},                // Horse
    {{{AMB_PEBBLES, FLAT, 3, 0.8f, 1}, {AMB_EDELWEISS, GROUND, 3, 0.6f, 1}, {AMB_SNOW, HIGH, 4, 1.0f, 1}}, 3},  // Goat
    {{{AMB_VINE, WALL, 4, 1.0f, 1}, {AMB_PEEL, FLAT, 1, 0.6f, 1}, {AMB_BIRD, GROUND, 2, 0.6f, 1},
      {AMB_BUTTERFLY, AIR, 1, 0.6f, 1}}, 4},                                                  // Monkey
    {{{AMB_FEATHER, FLAT, 2, 0.7f, 1}, {AMB_SEEDS, FLAT, 3, 0.8f, 1}, {AMB_CHICK, GROUND, 2, 0.6f, 1}}, 3},  // Rooster
    {{{AMB_PAWS, FLAT, 3, 0.9f, 1}, {AMB_BONE, GROUND, 1, 0.6f, 1}, {AMB_CHARM, WALL, 3, 0.8f, 1}}, 3},  // Dog
    {{{AMB_MUD, FLAT, 3, 1.0f, 1}, {AMB_APPLE, GROUND, 2, 0.6f, 1}, {AMB_BEE, AIR, 2, 0.6f, 1}}, 3},  // Pig
    {{{AMB_DUST, AIR, 4, 0.9f, 1}, {AMB_PAGE, AIR, 3, 0.7f, 1}, {AMB_STAR, HIGH, 4, 0.6f, 1}}, 3},  // Mochi
    {{{AMB_TORCH, WALL, 4, 0.8f, 1}, {AMB_BANNER, WALL, 2, 1.0f, 1}, {AMB_DUST, AIR, 3, 0.9f, 1},
      {AMB_BEAM, BEAM, 2, 1.8f, 0.55f}}, 4},                                                  // Hub
};

float h01(uint64_t a, uint64_t b, uint64_t c) {
    return static_cast<float>(hashKey(a, b, c) >> 40) / 16777216.0f;
}

struct Box {
    float x0, z0, x1, z1;
    float midX() const { return (x0 + x1) * 0.5f; }
    float midZ() const { return (z0 + z1) * 0.5f; }
};

// Doors sit at the middle of each wall (arena exit / entry, hub), and the hub
// has two more per wall, 6 m either side.
bool nearDoor(const Box& b, bool hub, int side, float along) {
    const float mid = (side == 0 || side == 3) ? b.midX() : b.midZ();
    if (std::fabs(along - mid) < AMB_DOOR_CLEAR) return true;
    if (hub && (std::fabs(along - mid - 6.0f) < AMB_DOOR_CLEAR || std::fabs(along - mid + 6.0f) < AMB_DOOR_CLEAR))
        return true;
    return false;
}

// dressRoom's prop spots (game.cpp), so a mouse never stands inside a barrel.
bool nearProp(const Box& b, bool hub, float x, float z) {
    const float x0 = b.x0, z0 = b.z0, x1 = b.x1 - 1.0f;
    const float cz = static_cast<float>((static_cast<int>(b.z0) + static_cast<int>(b.z1) - 1) / 2);
    const float spots[8][2] = {{x0 + 1.0f, z0 + 1.2f}, {x1, z0 + 1.2f}, {x0 + 0.9f, cz - 2.5f},
                               {x1 + 0.1f, cz - 2.5f}, {x0 + 0.9f, cz + 3.0f}, {x1 + 0.1f, cz + 3.0f},
                               {x0 + 3.5f, z0 + 0.9f}, {x1 - 2.5f, z0 + 0.9f}};
    for (int i = 0; i < (hub ? 6 : 8); ++i) {
        const float dx = x - spots[i][0], dz = z - spots[i][1];
        if (dx * dx + dz * dz < AMB_PROP_CLEAR * AMB_PROP_CLEAR) return true;
    }
    return false;
}

} // namespace

void buildRoomAmbience(int room, float minX, float minZ, float maxX, float maxZ, uint32_t seed,
                       int sheet, std::vector<Instance>& out) {
    if (sheet < 0 || room < 0 || room >= ZODIAC_ROOM_COUNT) return;
    if (maxX - minX < 4.0f || maxZ - minZ < 4.0f) return;
    const Box b = {minX, minZ, maxX, maxZ};
    const bool hub = room == ZODIAC_ROOM_HUB;
    const ZodiacRoomTheme& t = ZODIAC_ROOMS[room];
    const Recipe& r = RECIPES[room];

    std::vector<Vec3> placed;
    uint64_t key = 0;
    int corners = 0;
    for (int it = 0; it < r.n; ++it) {
        const Item& item = r.items[it];
        for (int c = 0; c < item.count; ++c) {
            ++key;
            const float dim = 0.88f + 0.1f * h01(seed, room * 131 + key, 7);
            Instance q;
            bool ok = false;
            for (int attempt = 0; attempt < 16 && !ok; ++attempt) {
                const uint64_t k = key * 64 + attempt;
                const float u = h01(seed, room, k * 3 + 0), v = h01(seed, room, k * 3 + 1),
                            w = h01(seed, room, k * 3 + 2);
                const bool onWall = item.kind == WALL || item.kind == CORNER;
                // side: 0 north (z0), 1 west (x0), 2 east (x1), 3 south (z1; floor only — low wall)
                const int side = onWall ? static_cast<int>(u * 3) % 3 : static_cast<int>(u * 4) % 4;
                const float lo = (side == 0 || side == 3) ? b.x0 : b.z0;
                const float hi = (side == 0 || side == 3) ? b.x1 : b.z1;
                float along = lo + 0.6f + v * (hi - lo - 1.2f);
                if (item.kind == CORNER) {   // pinned in a north corner, the web's anchor in it
                    if (corners >= 2) break;
                    along = (corners == 0) ? b.x0 + item.size * 0.5f : b.x1 - item.size * 0.5f;
                }
                if (nearDoor(b, hub, item.kind == CORNER ? 0 : side, along)) continue;
                const float depth = onWall ? 0.0f
                                  : item.kind == FLAT ? 0.25f + w * (AMB_BAND - 0.25f)
                                  : 0.3f + w * (AMB_BAND - 0.4f);
                float x = 0, z = 0;
                switch (item.kind == CORNER ? 0 : side) {
                    case 0: x = along; z = b.z0 + depth; break;
                    case 1: x = b.x0 + depth; z = along; break;
                    case 2: x = b.x1 - depth; z = along; break;
                    default: x = along; z = b.z1 - depth; break;
                }
                if (!onWall && nearProp(b, hub, x, z)) continue;
                bool crowded = false;
                for (const Vec3& p : placed) {
                    const float dx = p.x - x, dz = p.z - z;
                    if (dx * dx + dz * dz < AMB_SPACING * AMB_SPACING) crowded = true;
                }
                if (crowded) continue;

                const float s = item.size;
                const float in = 0.02f;   // in front of dressRoom's wall faces (0.012)
                switch (item.kind) {
                    case GROUND: case BEAM:
                        q = makeBillboard({x, 0.0f, z}, {s, s});
                        q.offset = {0.0f, s * 0.5f};
                        break;
                    case FLAT:
                        q = makeQuad({x, AMB_FLOOR_Y + 0.001f * static_cast<float>(c), z}, {s, s},
                                     h01(seed, key, 11) * 6.2831853f, -AMB_HALF_PI);
                        break;
                    case AIR:
                        q = makeBillboard({x, 0.55f + w * 0.9f, z}, {s, s});
                        break;
                    case HIGH:
                        q = makeBillboard({x, 1.1f + w * 1.0f, z}, {s, s});
                        break;
                    case WALL: case CORNER: {
                        const float y = item.clip == AMB_TORCH ? 1.3f : AMB_WALL_H - s * 0.5f - 0.02f;
                        const int sd = item.kind == CORNER ? 0 : side;
                        if (sd == 0) q = makeQuad({x, y, b.z0 + in}, {s, s}, 0.0f, 0.0f);
                        else if (sd == 1) q = makeQuad({b.x0 + in, y, z}, {s, s}, AMB_HALF_PI, 0.0f);
                        else q = makeQuad({b.x1 - in, y, z}, {s, s}, AMB_HALF_PI, 0.0f);
                        if (item.kind == CORNER && corners == 1) q.scale.x = -s;   // mirror into the right corner
                        break;
                    }
                }
                placed.push_back({x, 0.0f, z});
                if (item.kind == CORNER) ++corners;
                ok = true;
            }
            if (!ok) continue;
            q.sheet = static_cast<float>(sheet);
            q.tint = {t.light[0] * dim, t.light[1] * dim, t.light[2] * dim, item.alpha};
            const int frames = ambClipFrames(item.clip);
            const float fps = static_cast<float>(ambClipFps(item.clip)) * (0.85f + 0.3f * h01(seed, key, 13));
            setAnimation(q, ambFrame(item.clip, 0), frames, frames > 1 ? fps : 0.0f,
                         -h01(seed, key, 17) * 4.0f);   // own phase: no two items blink together
            out.push_back(q);
        }
    }
}

std::vector<Instance> buildRoomAmbience(int room, float minX, float minZ, float maxX, float maxZ,
                                        uint32_t seed, int sheet) {
    std::vector<Instance> out;
    buildRoomAmbience(room, minX, minZ, maxX, maxZ, seed, sheet, out);
    return out;
}

} // namespace cv
