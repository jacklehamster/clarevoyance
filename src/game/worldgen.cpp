// worldgen.cpp — see worldgen.h.
#include "worldgen.h"
#include "json.h"
#include "rng.h"
#include "sprites.h"

#include <algorithm>
#include <cstdlib>

namespace cv {

namespace {

// The cache keeps this many sites before starting over (sites are cheap to
// rebuild; this only bounds memory on a long walk).
const size_t CACHE_LIMIT = 512;

// Main road: a smooth integer wiggle, at most ROAD_SWING cells either way.
const int ROAD_LATTICE = 28;    // cells between wiggle control points
const int ROAD_SWING   = 9;
const int ROAD_HALF    = 1;     // the road is 2*ROAD_HALF+1 cells wide

// Ruins: a grid of square rooms; ROOM is the interior size, walls between.
const int ROOM = 5;
const int STEP = ROOM + 1;

int floorDiv(int a, int b) {
    int q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
    return q;
}

// A site under construction: a char grid with drawing helpers.
struct Grid {
    int w, h;
    std::vector<char> c;
    Grid(int width, int height) : w(width), h(height), c(static_cast<size_t>(width) * height, 0) {}
    void set(int x, int z, char ch) { if (x >= 0 && z >= 0 && x < w && z < h) c[z * w + x] = ch; }
    char get(int x, int z) const { return (x >= 0 && z >= 0 && x < w && z < h) ? c[z * w + x] : 0; }
    void rect(int x0, int z0, int x1, int z1, char ch) {
        for (int z = z0; z <= z1; ++z) for (int x = x0; x <= x1; ++x) set(x, z, ch);
    }
    void box(int x0, int z0, int x1, int z1, char wall, char floor) {
        rect(x0, z0, x1, z1, floor);
        for (int x = x0; x <= x1; ++x) { set(x, z0, wall); set(x, z1, wall); }
        for (int z = z0; z <= z1; ++z) { set(x0, z, wall); set(x1, z, wall); }
    }
};

void spawn(Site& s, const char* role, int localX, int localZ, int variant = 0, int level = 0) {
    SpawnSpec sp;
    sp.role = role;
    sp.x = s.x0 + localX;
    sp.z = s.z0 + localZ;
    sp.key = hashKey(s.key, static_cast<uint64_t>(s.spawns.size()) + 1);
    sp.variant = variant;
    sp.level = level;
    s.spawns.push_back(sp);
}

int pick(Rng& r, int first, int count) { return first + r.range(0, count - 1); }

// --- Village --------------------------------------------------------------------

void buildVillage(Site& s, Rng& r, const WorldGen& wg, bool home) {
    const int W = 24, H = 20;
    Grid g(W, H);
    // A clearing: wild ground with nothing growing on it, roughly round.
    for (int z = 0; z < H; ++z)
        for (int x = 0; x < W; ++x) {
            int dx = 2 * x - (W - 1), dz = 2 * z - (H - 1);
            if (dx * dx * H * H + dz * dz * W * W <= W * W * H * H) g.set(x, z, '_');
        }
    // The plaza.
    const int px0 = 8, pz0 = 7, px1 = 15, pz1 = 12;
    g.rect(px0, pz0, px1, pz1, '=');
    // On the main road, the road runs through — and so do the branch roads
    // of the sites beside it, which must not run into a house.
    std::vector<int> branchRows;
    if (s.rx == 0) {
        for (int z = 0; z < H; ++z) {
            int rc = wg.roadCenterX(s.z0 + z) - s.x0;
            g.rect(rc - ROAD_HALF, z, rc + ROAD_HALF, z, '=');
        }
        for (int side = -1; side <= 1; side += 2) {
            auto b = wg.siteAt(side, s.rz);
            if (!b->branch) continue;
            for (int dz = 0; dz < 2; ++dz) {
                int z = b->entranceZ + dz - s.z0;
                if (z < 0 || z >= H) continue;
                branchRows.push_back(z);
                int rc = wg.roadCenterX(s.z0 + z) - s.x0;
                int edge = side > 0 ? W - 1 : 0;
                g.rect(std::min(rc, edge), z, std::max(rc, edge), z, '=');
            }
        }
    }
    auto rowFree = [&](int z0, int z1) {
        for (int z : branchRows) if (z >= z0 - 1 && z <= z1 + 1) return false;
        return true;
    };
    // Houses in the corners, doors facing the plaza.
    struct Slot { int x, z; bool doorBelow; };
    const Slot slots[] = {{2, 1, true}, {16, 1, true}, {2, 14, false}, {16, 14, false}};
    int houses = 0;
    for (const Slot& sl : slots) {
        if (houses >= 2 && r.chance(350)) continue;
        bool clear = rowFree(sl.z, sl.z + 4);
        for (int z = sl.z; z < sl.z + 5 && clear; ++z)
            for (int x = sl.x; x < sl.x + 6; ++x)
                if (g.get(x, z) == '=') { clear = false; break; }
        if (!clear) continue;
        g.box(sl.x, sl.z, sl.x + 5, sl.z + 4, 'H', 'p');
        g.set(sl.x + 2 + r.range(0, 1), sl.doorBelow ? sl.z + 4 : sl.z, 'p');
        ++houses;
        if (r.chance(450))
            spawn(s, "villager", sl.x + 2, sl.z + 2, pick(r, PERSON_VILLAGER_FIRST,
                  PERSON_VARIANTS - PERSON_VILLAGER_FIRST));
    }
    // A hedge or two along the edges.
    for (int k = 0; k < 2; ++k) {
        int z = k ? 17 : 2, x = 9 + r.range(-1, 1);
        bool open = rowFree(z, z);
        for (int dx = 0; dx <= 5 && open; ++dx) open = g.get(x + dx, z) == '_';
        if (open) g.rect(x, z, x + 5, z, 'h');
    }

    s.w = W; s.h = H; s.cells = g.c;
    // Who lives here.
    spawn(s, "elder", 11, pz0 - 1, pick(r, PERSON_ELDER_FIRST, PERSON_ELDER_COUNT));
    spawn(s, "merchant", px1 + 1, 10, pick(r, PERSON_MERCHANT_FIRST, PERSON_MERCHANT_COUNT));
    // Solid things stay off the branch roads crossing the village.
    auto decor = [&](const char* role, int x, int z) {
        for (int bz : branchRows) if (bz == z) return;
        spawn(s, role, x, z);
    };
    decor("crate", px1 + 2, 9);
    decor("barrel", px1 + 2, 11);
    decor("well", px0 - 1, 9);
    int villagers = r.range(2, 3);
    for (int k = 0; k < villagers; ++k)
        spawn(s, "villager", px0 + 1 + k * 3, pz1 - 1 - (k % 2),
              pick(r, PERSON_VILLAGER_FIRST, PERSON_VARIANTS - PERSON_VILLAGER_FIRST));
    decor("brazier", px0, pz0);
    decor("brazier", px1, pz1);
    if (home) spawn(s, "start", 12, pz1 + 2);

    // Off the main road: walk in from the side facing it.
    s.entranceZ = s.z0 + 9;
    if (s.rx > 0) s.entranceX = s.x0;
    else if (s.rx < 0) s.entranceX = s.x0 + W - 1;
    else s.entranceX = s.x0 + 12;
}

// --- Ruins -------------------------------------------------------------------------

void buildRuin(Site& s, Rng& r) {
    const int nc = r.range(3, 4), nr = r.range(2, 3);
    const int W = nc * STEP + 1, H = nr * STEP + 1;
    Grid g(W, H);
    g.rect(0, 0, W - 1, H - 1, '.');
    for (int z = 0; z < H; ++z)
        for (int x = 0; x < W; ++x)
            if (x % STEP == 0 || z % STEP == 0) g.set(x, z, '#');

    // Which side the way in is on: toward the main road, or the south.
    enum Side { WEST, EAST, SOUTH };
    Side side = s.rx > 0 ? WEST : (s.rx < 0 ? EAST : SOUTH);
    if (std::abs(s.rx) > 1) side = SOUTH;
    int er, ec;   // entrance room
    if (side == WEST)      { ec = 0;      er = r.range(0, nr - 1); }
    else if (side == EAST) { ec = nc - 1; er = r.range(0, nr - 1); }
    else                   { ec = r.range(0, nc - 1); er = nr - 1; }

    // A maze over the rooms (randomised depth-first search), plus one loop.
    std::vector<int> seen(nc * nr, 0), depth(nc * nr, 0);
    auto door = [&](int c0, int r0, int c1, int r1) {
        if (c0 == c1) {   // vertical neighbours: a gap in the wall between rows
            int z = std::max(r0, r1) * STEP, x = c0 * STEP + 2;
            g.set(x, z, '.'); g.set(x + 1, z, '.');
        } else {
            int x = std::max(c0, c1) * STEP, z = r0 * STEP + 2;
            g.set(x, z, '.'); g.set(x, z + 1, '.');
        }
    };
    std::vector<int> stack = {er * nc + ec};
    seen[er * nc + ec] = 1;
    while (!stack.empty()) {
        int cur = stack.back();
        int cc = cur % nc, cr = cur / nc;
        int opts[4], n = 0;
        const int dc[4] = {1, -1, 0, 0}, dr[4] = {0, 0, 1, -1};
        for (int k = 0; k < 4; ++k) {
            int nc2 = cc + dc[k], nr2 = cr + dr[k];
            if (nc2 < 0 || nr2 < 0 || nc2 >= nc || nr2 >= nr || seen[nr2 * nc + nc2]) continue;
            opts[n++] = k;
        }
        if (n == 0) { stack.pop_back(); continue; }
        int k = opts[r.range(0, n - 1)];
        int nx = cc + dc[k], ny = cr + dr[k];
        door(cc, cr, nx, ny);
        seen[ny * nc + nx] = 1;
        depth[ny * nc + nx] = depth[cur] + 1;
        stack.push_back(ny * nc + nx);
    }
    {   // one extra door makes a loop
        int cc = r.range(0, nc - 2), cr = r.range(0, nr - 1);
        door(cc, cr, cc + 1, cr);
    }

    // The way in.
    if (side == WEST) {
        g.set(0, er * STEP + 2, '.'); g.set(0, er * STEP + 3, '.');
        s.entranceX = s.x0 - 1; s.entranceZ = s.z0 + er * STEP + 2;
    } else if (side == EAST) {
        g.set(W - 1, er * STEP + 2, '.'); g.set(W - 1, er * STEP + 3, '.');
        s.entranceX = s.x0 + W; s.entranceZ = s.z0 + er * STEP + 2;
    } else {
        g.set(ec * STEP + 2, H - 1, '.'); g.set(ec * STEP + 3, H - 1, '.');
        s.entranceX = s.x0 + ec * STEP + 2; s.entranceZ = s.z0 + H;
    }

    // Time has broken some of the walls down to one storey.
    for (int z = 0; z < H; ++z)
        for (int x = 0; x < W; ++x)
            if (g.get(x, z) == '#' && !(x % STEP == 0 && z % STEP == 0) && r.chance(140))
                g.set(x, z, '%');

    // The deepest room holds the shard; creatures in every room but the first.
    int deepest = 0;
    for (int i = 0; i < nc * nr; ++i) if (depth[i] > depth[deepest]) deepest = i;
    const int level = s.depth;
    s.w = W; s.h = H;
    for (int i = 0; i < nc * nr; ++i) {
        int ox = (i % nc) * STEP, oz = (i / nc) * STEP;
        if (i == er * nc + ec) {
            spawn(s, "brazier", ox + 1, oz + 1);
            continue;
        }
        if (i == deepest) {
            spawn(s, "chest", ox + 3, oz + 2);
            spawn(s, "creature", ox + 2, oz + 4, pick(r, 0, CREATURE_VARIANTS - 1), level + 1);
            continue;
        }
        if (r.chance(300)) g.set(ox + 3, oz + 3, '#');      // a pillar
        spawn(s, "creature", ox + 4, oz + 2, pick(r, 0, CREATURE_VARIANTS - 1), level);
        if (r.chance(450)) spawn(s, "coin", ox + 1, oz + 4);
        else if (r.chance(250)) spawn(s, "heart", ox + 5, oz + 1);
    }
    s.cells = g.c;
}

// --- Shrine -------------------------------------------------------------------------

void buildShrine(Site& s, Rng& r) {
    const int W = 11, H = 11;
    Grid g(W, H);
    g.rect(1, 1, W - 2, H - 2, '_');
    g.box(2, 2, W - 3, H - 3, '%', '.');
    g.set(5, H - 3, '.');                        // the way in, south
    for (int k = 0; k < 3; ++k) {                // weathered gaps
        int x = 3 + r.range(0, 4), z = r.chance(500) ? 2 : H - 3;
        if (x != 5) g.set(x, z, '.');
    }
    s.w = W; s.h = H; s.cells = g.c;
    spawn(s, "seerstone", 5, 5);
    spawn(s, "hermit", 5, 7, pick(r, PERSON_HERMIT_FIRST, PERSON_HERMIT_COUNT));
    spawn(s, "brazier", 3, 3);
    spawn(s, "brazier", 7, 3);
    s.entranceX = s.x0 + 5; s.entranceZ = s.z0 + H - 2;
}

// --- The Spire ----------------------------------------------------------------------

void buildSpire(Site& s, const WorldGen& wg) {
    const int W = 23, H = 23;
    Grid g(W, H);
    g.box(0, 0, W - 1, H - 1, 'W', '.');
    const int gate = 11;
    g.rect(gate - 1, H - 1, gate + 1, H - 1, '.');       // the gateway
    for (int x : {5, 16})
        for (int z : {5, 16}) g.rect(x, z, x + 1, z + 1, 'W');
    s.w = W; s.h = H; s.cells = g.c;
    spawn(s, "beacon", 11, 3);
    spawn(s, "boss", 11, 10, CREATURE_BOSS, 6);
    spawn(s, "spiregate", gate, H - 1);
    spawn(s, "brazier", gate - 3, H);
    spawn(s, "brazier", gate + 3, H);
    spawn(s, "brazier", 3, 3);
    spawn(s, "brazier", 19, 3);
    s.entranceX = s.x0 + gate; s.entranceZ = s.z0 + H;
    (void)wg;
}

} // namespace

int WorldGen::regionOf(int cell) const { return floorDiv(cell + regionSize / 2, regionSize); }

int WorldGen::roadCenterX(int z) const {
    // Value noise: random offsets on a lattice, eased between (fixed point x256).
    auto value = [this](int k) {
        Rng r(hashKey(seed, static_cast<uint64_t>(static_cast<uint32_t>(k)), 0x524F4144u));
        return r.range(-ROAD_SWING * 16, ROAD_SWING * 16);
    };
    auto at = [&](int zz) {
        int k = floorDiv(zz, ROAD_LATTICE);
        int f = zz - k * ROAD_LATTICE;
        int w = 256 * f * f * (3 * ROAD_LATTICE - 2 * f) / (ROAD_LATTICE * ROAD_LATTICE * ROAD_LATTICE);
        return value(k) * (256 - w) + value(k + 1) * w;    // x16 x256
    };
    return floorDiv(at(z) - at(0), 16 * 256);
}

std::shared_ptr<const Site> WorldGen::siteAt(int rx, int rz) const {
    const uint64_t k = cellKey(rx, rz);
    auto it = cache_.find(k);
    if (it != cache_.end()) return it->second;
    if (cache_.size() >= CACHE_LIMIT) cache_.clear();
    auto site = std::make_shared<const Site>(generate(rx, rz));
    cache_[k] = site;
    return site;
}

std::shared_ptr<const Site> WorldGen::siteAtCell(int x, int z) const {
    return siteAt(regionOf(x), regionOf(z));
}

Site WorldGen::generate(int rx, int rz) const {
    Site s;
    s.rx = rx; s.rz = rz;
    s.key = hashKey(seed, cellKey(rx, rz), 0x53495445u);
    s.depth = std::max(0, -rz) + std::max(0, std::abs(rx) - 1);
    if (!enabled) return s;
    Rng r(s.key);

    // Fixed places first, then chance.
    SiteKind kind = SiteKind::None;
    bool home = false;
    if (rx == 0 && rz == 0) { kind = SiteKind::Village; home = true; }
    else if (rx == 0 && rz == spireRegionZ) kind = SiteKind::Spire;
    else if (rx == 0 && rz == -3) kind = SiteKind::Village;
    else if ((rx == 1 && rz == -1) || (rx == -1 && rz == -2) || (rx == 1 && rz == -3)) kind = SiteKind::Ruin;
    else if (rx == -1 && rz == -4) kind = SiteKind::Shrine;
    else if (rx == 0 && (rz == -1 || rz == -2 || rz == -4)) kind = SiteKind::None;
    else {
        int roll = r.range(0, 999);
        if (rx == 0)                 kind = roll < 250 ? SiteKind::Village : SiteKind::None;
        else if (std::abs(rx) == 1)  kind = roll < 340 ? SiteKind::Ruin
                                          : roll < 500 ? SiteKind::Village
                                          : roll < 640 ? SiteKind::Shrine : SiteKind::None;
        else                         kind = roll < 240 ? SiteKind::Ruin
                                          : roll < 340 ? SiteKind::Village
                                          : roll < 440 ? SiteKind::Shrine : SiteKind::None;
    }
    s.kind = kind;
    if (kind == SiteKind::None) return s;

    const int R = regionSize;
    const int bx = rx * R - R / 2, bz = rz * R - R / 2;
    // Footprint size first (it decides where it can go), then position.
    auto placeOffRoad = [&](int w, int h) {
        s.x0 = bx + r.range(3, R - w - 3);
        s.z0 = bz + r.range(3, R - h - 3);
    };
    switch (kind) {
        case SiteKind::Village: {
            const int W = 24, H = 20;
            if (rx == 0) {
                s.z0 = home ? -H / 2 : bz + r.range(4, R - H - 4);
                s.x0 = roadCenterX(s.z0 + H / 2) - 12;
            } else {
                placeOffRoad(W, H);
            }
            buildVillage(s, r, *this, home);
            break;
        }
        case SiteKind::Ruin: {
            // Size is decided inside; place with room for the largest (4x3 rooms).
            placeOffRoad(4 * STEP + 1, 3 * STEP + 1);
            buildRuin(s, r);
            break;
        }
        case SiteKind::Shrine:
            placeOffRoad(11, 11);
            buildShrine(s, r);
            break;
        case SiteKind::Spire: {
            s.z0 = rz * R - 11;
            s.x0 = roadCenterX(s.z0 + 11) - 11;
            buildSpire(s, *this);
            break;
        }
        default: break;
    }
    // Sites beside the main road get a branch road to it — except beside the
    // Spire, whose walls fill the road's region.
    s.branch = (std::abs(rx) == 1) && rz != spireRegionZ;
    return s;
}

char WorldGen::cellAt(int x, int z) const {
    if (!enabled) return 0;
    auto s = siteAtCell(x, z);
    if (char c = s->at(x, z)) return c;
    const int rc = roadCenterX(z);
    if (x >= rc - ROAD_HALF && x <= rc + ROAD_HALF) return '=';
    // Branch roads, two cells wide, from a site's entrance across to the road.
    const int rz = regionOf(z);
    for (int rx = -1; rx <= 1; rx += 2) {
        auto b = siteAt(rx, rz);
        if (!b->branch || (z != b->entranceZ && z != b->entranceZ + 1)) continue;
        int lo = std::min(b->entranceX, rc), hi = std::max(b->entranceX, rc);
        if (x >= lo && x <= hi && !b->contains(static_cast<float>(x), static_cast<float>(z)))
            return '=';
    }
    return 0;
}

bool readWorldGen(const JsonValue& v, WorldGen& out, std::string& error) {
    if (!v.isObject()) { error = "terrain.world: must be an object"; return false; }
    out.enabled = true;
    if (const JsonValue* s = v.find("seed")) out.seed = static_cast<uint32_t>(s->number(1));
    if (const JsonValue* s = v.find("regionSize")) out.regionSize = static_cast<int>(s->number(40));
    if (const JsonValue* s = v.find("spireRegion")) out.spireRegionZ = static_cast<int>(s->number(-5));
    if (out.regionSize < 36 || out.regionSize > 128) {
        error = "terrain.world.regionSize: must be between 36 and 128";
        return false;
    }
    if (out.spireRegionZ > -2) {
        error = "terrain.world.spireRegion: must be -2 or further north";
        return false;
    }
    return true;
}

} // namespace cv
