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
enum Material : uint8_t { M_PLAIN, M_STONE, M_WOOD, M_LEAF, M_CLOTH, M_SNOW, M_ICE, M_GLOW, M_ROOF, M_COBBLE, M_WATER, M_DAMASK,
    M_TAR, M_PAVING, M_BRICK, M_RENDER, M_GLASS, M_LACQUER, M_METAL, M_FOLIAGE, M_MATT, M_LINO, M_FABRIC, M_BARK, M_UNSEEN, M_SEA, M_LAWN, M_CROP };   // (M_SEA: its glow, when there is one, is minus the z of a shore, and waves break along it)
    // from M_TAR on: the other world (FS_REAL). M_UNSEEN only throws a shadow. M_CROP: leaves of a field, that lie down where somebody goes; its sway is its height above the ground, in metres

struct Light { V3 pos, col; float radius = 6; float flicker = 0; bool casts = false; };

// The first materials of a sheet in other colours (skin, brow, lips, ..., coat, ..., hair, ...); 0: as painted. It must live as long as the game: rows are found by address.
struct Dye { unsigned c[10]; };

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
    float certain = 0;              // a vision: 0 shimmering, 1 locked; flesh: 2 = somebody of the other world, with no thread in them
    float shadow = 1;               // 0 = casts none (a lie)
    float lift = 0;                 // height above its shadow
    V3 vel;                         // metres per second: hair and cloak stay behind
    float hole = 0;                 // 1: too big to thin out; it only comes undone where it hides whoever is at Frame::focus; 2: seen only through the arch it stands in, which faces the way of `vel` (`framed` in FS_SPRITE)
    float burst = 0;                // 0..1, a blow presses it together
    float live = 1;                 // how much it moves between its pictures (`moved` in FS_SPRITE); -1: held fast by the ice, only the head turns (by `loose` radians) and the blade gives (by `burst`)
    float loose = 1;                // how much its hair and cloth swing
    float near = .55f;              // metres: drawn that much in front of where it stands, or its feet would be cut by the ground; next to nothing for whoever sits at a table, or the legs would be over the table
    const Dye* dye = nullptr;       // somebody with colours of their own
};

enum FxKind { FX_GLOW, FX_ARC, FX_RING, FX_DISC, FX_BEAM, FX_BLOB, FX_SHARD, FX_LINE, FX_SMOKE, FX_CRACK, FX_THREAD, FX_BALL, FX_STONE, FX_FLAME };   // FX_BALL: a solid ball of wound thread; FX_STONE: a cut stone in satin facets. par.x = the spin. FX_FLAME: a tongue of fire; par = seed, 1 when it is only a vision, speed
// One quad: centre, half-axes, kind, four free parameters. Premultiplied alpha:
// a = 0 adds light, a = 1 covers.
struct Fx { V3 c, u, v; int kind = 0; V4 col{1, 1, 1, 0}; V4 par; };

struct Draw { int mesh; M4 model; V4 tint{1, 1, 1, 0}; bool lines = false; };   // lines: its indices go two by two (edges, not triangles)

struct UiQuad { float x, y, w, h, u0, v0, u1, v1; V4 col; float kind; float par; };   // kind 7: Frame::portraits[par] goes here; kind 8: the picture `par` (gfxArcana), cut with round corners

// A portrait, kept alive by FS_BUST: three pictures and how the person is.
struct Portrait {
    int sheet = -1, back = -1, map = -1; float w = 1, h = 1;     // the pictures, the size of the first
    float x = 0, y = 0, scale = 1;               // on the screen
    float patch[4] = {}, now[2] = {}, was[2] = {}, mix = 1;      // the moving part of the face, its picture for this expression and for the last one
    float medal = 260, face = 300;               // the height of the two middles
    float sewn = 1, lit = 1, talk = 0, fade = 0; bool flip = false;   // fade: the shoulders melt away below; flip: looks the other way
    float open = 0, wide = 0, jaw[2] = {}, lips[4] = {};         // somebody who is heard: how far the mouth is open now (0: as drawn), rounded -1 .. 1 drawn wide; where the picture with the mouth open is in the sheet; the mouth: its middle, the line between the lips, half its width, how far down it opens
    float phase = 0, wind = 1, breath = 1, glow = 0, spin = 0; int kind = 1, motes = 40; V3 mote{1, .8f, .4f}, key{1, 1, 1};   // kind: see VS_DUST
};

// A great technique, drawn flat over the whole screen, like a page of a manga (FS_ARCANA). One panel for each person in it.
const int ARC_LINES = 20;                          // the emblem behind somebody: at most that many threads
struct Panel {
    int art = -1;                                  // the drawing (gfxArcana)
    V3 col{1, 1, 1}, deep{0, 0, .1f};              // the colour of the power, of the night behind
    float x = 0, y = 0, w = 1280, h = 720;         // where the drawing goes
    float hx = 640, hy = 360;                      // where the power gathers, and where it leaves from
    float go = 0;                                  // 0 the gesture is held, 1 it is let go
    float ice = 0;                                 // Desiris: 1..2, a snowflake grows over her palm; over 2, the seconds since it burst. -1: a page of the story, still and silent, where nothing is cast; -2: the same without snow or glow (the other world)
    int n = 0; V4 line[ARC_LINES];                 // the emblem, on the screen
};
struct Arcana {
    float in = 0;                                  // 0..1, how much of the screen it has taken; 0: nothing is drawn
    float k = 0;                                   // how far into the gesture, 0..1
    float split = 0, rip = 0;                      // two panels: side by side; or the second one tears the first open, 0..1
    float flash = 0; Panel p[2];
};

struct Post {
    float exposure = 1, bloom = 1, vignette = 1, aberration = 0, grain = 1;
    float focus = 12, dof = .55f;                // tilt-shift: distance in focus, strength
    float sight = 0;                           // the Sight: the present drains of colour
    float rewind = 0;                          // tape-like tearing
    float letterbox = 0;                       // 0..1
    V4 fade{0, 0, 0, 0};                       // rgb, amount
    V3 lift{0, 0, 0}, gain{1, 1, 1};           // grade
};

struct Frame;
// A television that somebody looks at from near (FS_TUBE; relay.cpp): another Frame is drawn on its curved glass, and whoever looks at it is seen in it, the better the darker it is there.
struct Tube {
    const Frame* picture = nullptr;            // nullptr: there is no television
    float warm = 1, snow = 0, glass = 1;       // 0 it is off .. 1; how much of the picture is only noise; how well one sees oneself in it
    float x = 640, y = 316, w = 524, h = 295;  // on the screen: its middle, half its size
    std::vector<Portrait> faces;               // those who look at it
};

struct Frame {
    float time = 0;
    Tube tube;                                 // with one of these, nothing of this Frame is drawn but the television, then `ui`
    V3 eye, at; float fovY = 0.6f, farZ = 160;
    float camYaw = 0;                          // for sprite facing
    V3 skyTop, skyHor, ambUp, ambDown;
    V3 moonDir{-.4f, .8f, .4f}, moonCol; float shafts = .5f;
    V3 fogCol; float fogDen = .02f, fogH = .25f; float air = 1;
    V3 focus;                                  // centre of the shadow map and snowfall
    float snowfall = 1, snowUp = 0, snowLate = 0, wind = .3f; V3 snowCol{1, 1, 1};
    float stars = 1, aurora = 0; float moonDisc = 1; float dusk = 0;   // dusk: the great sunset, painted with the needle, instead of the two colours of the sky
   
    float mirror = 0, mirrorSky = 1;                          // reflective floor at y = 0; how much of the sky is seen in it
    float groundY = 0;
    float bend = 0;                           // the ground bends away from Clare (a small planet), or rises round her (< 0). A mesh seen so must be cut fine (Builder::fine)
    float hollow = 0;                         // behind the crack: 1, there is no sky ahead (z < 0); up to 2, it falls to pieces behind too
    float water = -100;                       // the height of the sea in the other world: a body stops there
    bool  real = false, indoor = false;       // the other world: nothing is sewn (FS_REAL); a room, where there is no sky to reflect
    float lit = 1;                             // how much whatever glows by itself does (lamps that somebody puts out)
    float dread = 0, pool = 6;                 // how black it is farther than `pool` from focus; whatever a lamp lights stays
    bool  gauze = false;                      // what stands between the viewer and focus comes undone
    float sewR = 16, sewn = 1;                 // the cloth is embroidered within sewR of focus; sewn 0..1 = how much of it
    float unpickZ = 1e6f;                      // everything nearer the viewer than this z has come undone
    std::vector<Light> lights;
    std::vector<V4> ripples;                   // rings on the puddles of the other world: where (x, z), seconds, how strong; 24 at most (FS_REAL)
    std::vector<Draw> draws;
    std::vector<Sprite> sprites;
    std::vector<Fx> fx;
    std::vector<UiQuad> ui; std::vector<Portrait> portraits; Arcana arcana;
    Post post;
};

struct Glyph { float u0, v0, u1, v1, w, h, xo, yo, adv; };
struct Font { std::vector<Glyph> g; std::vector<uint32_t> cp; float line = 1; const Glyph* find(uint32_t c) const; };

bool gfxInit(const char* assetDir);
void gfxResize(int w, int h, float quality = 1);   // output size in pixels; the 3D is drawn at quality × that, words stay sharp
const int PHOTO_W = 320, PHOTO_H = 180;
void gfxPhoto();                               // take a small picture of the next frame, without what is written over it
bool gfxPhotoTaken(std::vector<unsigned char>& rgb);   // PHOTO_W x PHOTO_H, from the bottom up; true once for each
int  gfxHang(const unsigned char* rgb);        // and put one up: a picture for a UiQuad of kind 8 (v0 = 1, v1 = 0)
void gfxMeasure(bool on);                       // the cost of each pass, one after the other (it slows everything down: measures only)
struct Lap { const char* name; double ms; }; const std::vector<Lap>& gfxLaps(); struct Load { int draws, triangles, sprites, lights, fx; }; Load gfxLoad(const Frame& f);
void gfxFinish();                              // wait for the GPU (benchmarks only)
int  gfxMesh(const std::vector<Vtx>& v, const std::vector<uint32_t>& idx, int reuse = -1);
int  gfxFace(const char* name);                 // loads art/solstice/face_<name>.png once; -1 if missing (<name>_b: the medallion, <name>_h: the map of the hair)
int  gfxArcana(const char* name);               // loads art/solstice/arc_<name>.png once (tools/faces/arcana.py)
void gfxNeedSheet(int id, const char* name);   // loads art/solstice/<name>_{c,n}.png once
std::vector<int> gfxSheets();                 // those that are needed now
void gfxDropSheet(int id);                     // nobody wears it any more
void gfxDropSheets();                          // forget all (chapter change)
bool gfxSheetReady(int id);
void gfxStampSnow(V3 p, float r, float depth, float yaw, float aspect); // footprints
void gfxClearSnow();
void gfxRender(const Frame& f, unsigned targetFbo = 0);
const Font& gfxFont(int which);                // 0 text, 1 italic, 2 titles
int  gfxError();
}  // namespace st
