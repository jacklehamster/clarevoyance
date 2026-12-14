// worldgen.h — the places of the world, generated on the fly.
//
// The ground (terrain.h) already goes on forever. This puts things on it:
//
//   - a main road, three cells wide, winding north and south without end;
//   - one site per REGION (a regionSize × regionSize square of cells), chosen
//     by hash(seed, region): a village, ruins, a shrine, or nothing. Sites
//     beside the road get a branch road to it — a fork off the main path;
//   - a few fixed places: the village you start in, three ruins on the way
//     north, and the Spire, where the road's story ends.
//
// A site is a small ASCII map (the same characters as the terrain legend: '#'
// a stone wall, '.' a stone floor, 'H' a house wall...) plus a list of what
// should stand in it (villagers, creatures, chests). Everything about a site
// is a pure function of (seed, region): leave and come back and it is the
// same village, down to the last crate. Nothing is stored; sites are rebuilt
// on demand and kept in a small cache.
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace cv {

struct JsonValue;

enum class SiteKind : uint8_t { None, Village, Ruin, Shrine, Spire };

// Something a site wants placed: a role ("elder", "creature", "chest", ...)
// at a cell. `key` is stable forever (it names this exact spawn in this exact
// site), so the game can remember "this chest was opened" by key alone.
struct SpawnSpec {
    std::string role;
    int x = 0, z = 0;           // world cell
    uint64_t key = 0;
    int variant = 0;            // look: which sprite variant
    int level = 0;              // creatures: how tough (grows with distance from home)
};

struct Site {
    SiteKind kind = SiteKind::None;
    int rx = 0, rz = 0;                 // region
    int x0 = 0, z0 = 0, w = 0, h = 0;   // footprint, in world cells
    std::vector<char> cells;            // w*h; 0 = leave the ground as it is
    std::vector<SpawnSpec> spawns;
    uint64_t key = 0;                   // the site's own stable key
    int entranceX = 0, entranceZ = 0;   // the cell you walk in through
    bool branch = false;                // a road runs from the entrance to the main road
    int depth = 0;                      // how far north of home (region rows), >= 0

    char at(int x, int z) const {
        int cx = x - x0, cz = z - z0;
        if (cx < 0 || cz < 0 || cx >= w || cz >= h) return 0;
        return cells[static_cast<size_t>(cz) * w + cx];
    }
    bool contains(float x, float z) const {
        return x >= x0 && z >= z0 && x < x0 + w && z < z0 + h;
    }
    float centerX() const { return x0 + w * 0.5f; }
    float centerZ() const { return z0 + h * 0.5f; }
};

class WorldGen {
public:
    bool enabled = false;
    uint32_t seed = 1;
    int regionSize = 40;
    int spireRegionZ = -5;      // the Spire sits on the road, this many regions north

    // The characters sites are drawn with; the terrain legend must define each.
    static const char* chars() { return "=.#%WpHh_+"; }

    // The site in a region (kind None if it is wilderness).
    std::shared_ptr<const Site> siteAt(int rx, int rz) const;
    std::shared_ptr<const Site> siteAtCell(int x, int z) const;

    // What a cell is: a site's character, the road, or 0 (untouched ground).
    char cellAt(int x, int z) const;

    // Centre column of the main road at row z.
    int roadCenterX(int z) const;

    int regionOf(int cell) const;

    // The nearest site of a kind to (x, z), searching `radius` regions out, for
    // which `accept` returns true. Null if none.
    template <typename F>
    std::shared_ptr<const Site> nearest(SiteKind kind, float x, float z, int radius, F accept) const {
        const int rx = regionOf(static_cast<int>(x)), rz = regionOf(static_cast<int>(z));
        std::shared_ptr<const Site> best;
        float bestD = 1e30f;
        for (int dz = -radius; dz <= radius; ++dz)
            for (int dx = -radius; dx <= radius; ++dx) {
                auto s = siteAt(rx + dx, rz + dz);
                if (s->kind != kind || !accept(*s)) continue;
                float ex = s->centerX() - x, ez = s->centerZ() - z;
                float d = ex * ex + ez * ez;
                if (d < bestD) { bestD = d; best = s; }
            }
        return best;
    }

private:
    Site generate(int rx, int rz) const;
    mutable std::unordered_map<uint64_t, std::shared_ptr<const Site>> cache_;
};

// Parse the terrain's "world" block. Returns false with a context-prefixed error.
bool readWorldGen(const JsonValue& v, WorldGen& out, std::string& error);

} // namespace cv
