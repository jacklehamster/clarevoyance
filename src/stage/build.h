// build.h — makes set geometry out of simple solids. Everything lands in one
// vertex/index pair; upload it with gfxMesh().
#pragma once
#include <functional>
#include "gfx.h"
namespace st {
struct Mat { V3 col; Material m = M_PLAIN; float emit = 0, sway = 0, snow = 1; };
struct Builder {
    std::vector<Vtx> v; std::vector<uint32_t> i; M4 xf;   // xf applies to everything added
    void clear() { v.clear(); i.clear(); xf = M4(); }
    uint32_t vert(V3 p, V3 n, const Mat& m, float sway = -1, float shade = 1);
    void tri(V3 a, V3 b, V3 c, const Mat& m);
    void quad(V3 a, V3 b, V3 c, V3 d, const Mat& m);       // counter-clockwise
    void box(V3 c, V3 half, const Mat& m, float yaw = 0, float pitch = 0, float roll = 0);
    void tube(V3 a, V3 b, float r0, float r1, int sides, const Mat& m, bool caps = true);
    void ball(V3 c, V3 r, int seg, const Mat& m, float jitter = 0, int seed = 0);
    void ground(float x0, float z0, float x1, float z1, float step, const std::function<float(float, float)>& h, const Mat& m);
    void fine(float most);                                // cut every triangle until no side is longer than that
    // props
    void pine(V3 p, float h, int seed);
    void deadTree(V3 p, float h, int seed);
    void birch(V3 p, float h, int seed);
    void berries(V3 p, float h, int seed);
    void rock(V3 p, float r, int seed);
    void lanternPost(V3 p, float yaw);                      // light belongs at p + (0,2.35,0) + yaw*.45
    void brazier(V3 p);                                     // flame at p + (0,1.35,0)
    void pillar(V3 p, float r, float h, V3 col);
    void house(V3 p, float yaw, V3 size, V3 wall, V3 roof, int seed);
    void banner(V3 p, float yaw, float w, float h, V3 col, V3 trim);
    void crystal(V3 p, float h, int seed);
};
extern const V3 LIGHT_WARM, LIGHT_COLD;
}  // namespace st
