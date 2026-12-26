// gfx.h — the "stage" renderer: a lit 3D set with sprite actors on it.
//
// The world is 3D geometry; characters are billboard sprites whose sheets carry
// normals, so moonlight, torches and lantern heads light them for real. Frame
// animation stays in the vertex shader (first frame, count, fps, start time).
//
// The game fills a Frame and calls render(). It never touches OpenGL.
// Passes: moon shadow map → (mirror) → set and actors → light-cast shadows,
// ghosts and effects → air (torch glow in fog, moon shafts) → bloom →
// composite (tilt-shift focus, grade, vignette) → screen layer (text).
#pragma once
#include <string>
#include <vector>
#include "smath.h"

namespace st {

struct Vtx { V3 p, n; uint8_t c[4]; uint8_t m[4]; };  // m: material, emission, sway, snow
enum Material : uint8_t { M_PLAIN, M_STONE, M_WOOD, M_LEAF, M_CLOTH, M_SNOW, M_ICE, M_GLOW, M_ROOF, M_COBBLE, M_WATER, M_DAMASK, M_CROSS };   // M_CROSS: counted by a machine, all alike

struct Light { V3 pos, col; float radius = 6; float flicker = 0; bool casts = false; };

struct Sprite {
    V3 pos; float yaw = 0;          // direction the actor faces, world radians (0 = +z)
    int sheet = 0;
    V4 anim{0, 1, 0, 0};            // first frame, count, fps, start time
    float loop = 1;                 // 0 = hold the last frame
    V4 tint{1, 1, 1, 1};            // rgb multiplies, a = presence (dissolve below 1)
    float flash = 0;                // to white
    float glow = 1;                 // scales the sheet's emission
    float scale = 1;
    float ghost = 0;                // 0 = flesh; else a vision, drawn with tint colour
    float certain = 0;              // vision only: 0 shimmering, 1 locked
    float shadow = 1;               // 0 = casts none (a lie)
    float lift = 0;                 // height above its shadow
};

enum FxKind { FX_GLOW, FX_ARC, FX_RING, FX_DISC, FX_BEAM, FX_BLOB, FX_SHARD, FX_LINE, FX_SMOKE, FX_CRACK, FX_THREAD, FX_BALL, FX_STONE };   // FX_BALL: a solid ball of wound thread; FX_STONE: a cut stone in satin facets. par.x = the spin
// One quad: centre, half-axes, kind, four free parameters. Premultiplied alpha:
// a = 0 adds light, a = 1 covers.
struct Fx { V3 c, u, v; int kind = 0; V4 col{1, 1, 1, 0}; V4 par; };

struct Draw { int mesh; M4 model; V4 tint{1, 1, 1, 0}; };

struct UiQuad { float x, y, w, h, u0, v0, u1, v1; V4 col; float kind; float par; };   // kind 7, 8: a piece of Frame::face[0], [1]

struct Post {
    float exposure = 1, bloom = 1, vignette = 1, aberration = 0, grain = 1;
    float focus = 12, dof = .55f;                // tilt-shift: distance in focus, strength
    float sight = 0;                           // the Sight: the present drains of colour
    float rewind = 0;                          // tape-like tearing
    float letterbox = 0;                       // 0..1
    V4 fade{0, 0, 0, 0};                       // rgb, amount
    V3 lift{0, 0, 0}, gain{1, 1, 1};           // grade
};

struct Frame {
    float time = 0;
    V3 eye, at; float fovY = 0.6f;
    float camYaw = 0;                          // for sprite facing
    V3 skyTop, skyHor, ambUp, ambDown;
    V3 moonDir{-.4f, .8f, .4f}, moonCol; float shafts = .5f;
    V3 fogCol; float fogDen = .02f, fogH = .25f; float air = 1;
    V3 focus;                                  // centre of the shadow map and snowfall
    float snowfall = 1, snowUp = 0, wind = .3f; V3 snowCol{1, 1, 1};
    float stars = 1, aurora = 0; float moonDisc = 1;
    float mirror = 0;                          // reflective floor at y = 0
    float groundY = 0;
    bool  gauze = false;                      // what stands between the viewer and focus comes undone
    float sewR = 16, sewn = 1;                 // the cloth is embroidered within sewR of focus; sewn 0..1 = how much of it
    float unpickZ = 1e6f;                      // everything nearer the viewer than this z has come undone
    std::vector<Light> lights;
    std::vector<Draw> draws;
    std::vector<Sprite> sprites;
    std::vector<Fx> fx;
    std::vector<UiQuad> ui; int face[2] = {-1, -1};   // the two portraits UiQuad kinds 7 and 8 are cut from (gfxFace)
    Post post;
};

struct Glyph { float u0, v0, u1, v1, w, h, xo, yo, adv; };
struct Font { std::vector<Glyph> g; std::vector<uint32_t> cp; float line = 1; const Glyph* find(uint32_t c) const; };

bool gfxInit(const char* assetDir);
void gfxResize(int w, int h, float quality = 1);   // output size in pixels; the 3D is drawn at quality × that, words stay sharp
void gfxFinish();                              // wait for the GPU (benchmarks only)
int  gfxMesh(const std::vector<Vtx>& v, const std::vector<uint32_t>& idx, int reuse = -1);
int  gfxFace(const char* name);                 // loads art/solstice/face_<name>.png once; -1 if missing
void gfxNeedSheet(int id, const char* name);   // loads art/solstice/<name>_{c,n}.png once
void gfxDropSheets();                          // forget all (chapter change)
bool gfxSheetReady(int id);
void gfxStampSnow(V3 p, float r, float depth, float yaw, float aspect); // footprints
void gfxClearSnow();
void gfxRender(const Frame& f, unsigned targetFbo = 0);
const Font& gfxFont(int which);                // 0 text, 1 italic, 2 titles
int  gfxError();
}  // namespace st
