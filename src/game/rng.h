// rng.h — the one source of randomness in the game layer.
//
// Everything the game generates (the world's sites, the creatures' choices,
// the villagers' faces and words) draws from this, seeded from stable keys.
// Integer only: the same seed gives the same numbers on every platform, which
// is what keeps the simulation deterministic and the generated world stable.
#pragma once

#include <cstdint>

namespace cv {

// SplitMix64 finaliser: a strong 64-bit mix. hashKey combines values into a key.
inline uint64_t mix64(uint64_t z) {
    z += 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

inline uint64_t hashKey(uint64_t a, uint64_t b) { return mix64(a ^ mix64(b)); }
inline uint64_t hashKey(uint64_t a, uint64_t b, uint64_t c) { return hashKey(hashKey(a, b), c); }

// A key for a pair of signed grid coordinates.
inline uint64_t cellKey(int32_t x, int32_t z) {
    return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(z);
}

struct Rng {
    uint64_t state = 1;

    Rng() = default;
    explicit Rng(uint64_t seed) : state(mix64(seed) | 1ull) {}

    uint32_t next() {
        state = mix64(state);
        return static_cast<uint32_t>(state >> 32);
    }
    // Uniform integer in [lo, hi] (inclusive).
    int range(int lo, int hi) {
        if (hi <= lo) return lo;
        return lo + static_cast<int>(next() % static_cast<uint32_t>(hi - lo + 1));
    }
    // True with probability perMille / 1000.
    bool chance(int perMille) { return static_cast<int>(next() % 1000u) < perMille; }
    // Uniform in [0, 1): 24 random bits, so it is exactly representable.
    float unit() { return static_cast<float>(next() >> 8) * (1.0f / 16777216.0f); }
    float range(float lo, float hi) { return lo + (hi - lo) * unit(); }
};

} // namespace cv
