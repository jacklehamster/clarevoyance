// gfx.cpp — see gfx.h.
#include "gfx.h"
#include "../engine/gl.h"
#include "../engine/third_party/stb_image.h"
#include "../solstice/sprite_index.h"
#include "shaders.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#ifdef __EMSCRIPTEN__
#include <emscripten/html5.h>
#endif

namespace st {
namespace {
const int SHADOW = 2048, SNOWTEX = 1024, SHEET_LAYERS = 9, LAYER_W = 2048, LAYER_H = 1344, PAL_W = 42, PAL_UNIT = 8;
const int HOME_ROWS = 64, HOME_COLS = 16, HOME_UNIT = 9, ROWS_UNIT = 10, CELLS_X = LAYER_W / 128, CELLS_Y = LAYER_H / 112;   // where each material is, in every picture: see VS_MOTE
const float DETAIL = .012f;            // a material smaller than this share of the figure is a detail: no thread covers it
int MOTES = 3600, motes = 3600;  // threads in one figure; and how many of them a slow machine is given (gfxResize)
const float MOTES_LEAST = .55f;
const float SNOW_SPAN = 44.f, SHADOW_HALF = 21.f, BAKE_PITCH = .42f;
const int BLOOM_LEVELS = 6;

struct Prog { GLuint id = 0; std::map<std::string, GLint> u; GLint loc(const char* n) { auto it = u.find(n); if (it != u.end()) return it->second; return u[n] = glGetUniformLocation(id, n); }
    void f(const char* n, float a) { glUniform1f(loc(n), a); } void i(const char* n, int a) { glUniform1i(loc(n), a); } void f2(const char* n, float a, float b) { glUniform2f(loc(n), a, b); }
    void v(const char* n, V3 a) { glUniform3f(loc(n), a.x, a.y, a.z); } void v(const char* n, V4 a) { glUniform4f(loc(n), a.x, a.y, a.z, a.w); } void m(const char* n, const M4& a) { glUniformMatrix4fv(loc(n), 1, GL_FALSE, a.m); } };
struct Rt { GLuint fbo = 0, tex = 0; int w = 0, h = 0; };
struct MeshGl { GLuint vao = 0, vbo = 0, ibo = 0; int n = 0; };
struct SprI { float pos[4], anim[4], tint[4], a[4], b[4], c[4], d[4]; };
struct FxI { float c[4], u[4], v[4], col[4], par[4]; };
struct UiI { float r[4], uv[4], c[4], p[4]; };

std::string dir; int outW = 1280, outH = 720;
Prog pBust, pStrand, pMote, pMesh, pMeshD, pSewn, pSpr, pSprD, pCast, pFx, pSnowF, pSky, pAir, pDown, pUp, pPost, pUi, pStamp, pFlat;
Rt hdr, mirror, air, air2, bloomRt[BLOOM_LEVELS], upRt[BLOOM_LEVELS]; GLuint hdrDepth = 0, mirrorDepth = 0, shadowTex = 0, shadowFbo = 0, snowFbo = 0, snowTex = 0;
GLuint quadVao = 0, quadVbo = 0, sprVao = 0, sprVbo = 0, fxVao = 0, fxVbo = 0, uiVao = 0, uiVbo = 0, emptyVao = 0, snowVao = 0, colArr = 0, nrmArr = 0, palTex = 0, homeTex = 0, rowsTex = 0, moteVao = 0, fontTex = 0; int fontW = 1, fontH = 1;
std::vector<MeshGl> meshes; std::map<int, int> sheetLayer; Font fonts[3]; bool floatRt = true; V3 lastFocus{1e9f, 0, 0};

GLuint compile(GLenum t, const std::string& body, const char* name) {
#ifdef __EMSCRIPTEN__
    std::string s = "#version 300 es\nprecision highp float; precision highp int; precision highp sampler2D;\n" + body;
#else
    std::string s = "#version 330 core\n" + body;
#endif
    const char* p = s.c_str(); GLuint sh = glCreateShader(t); glShaderSource(sh, 1, &p, nullptr); glCompileShader(sh); GLint ok = 0; glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[2048]; glGetShaderInfoLog(sh, sizeof log, nullptr, log); fprintf(stderr, "SHADER %s: %s\n", name, log); }
    return sh;
}
Prog prog(const char* name, const std::string& vs, const std::string& fs) {
    Prog p; p.id = glCreateProgram(); GLuint v = compile(GL_VERTEX_SHADER, GLSL_COMMON + vs, name), f = compile(GL_FRAGMENT_SHADER, GLSL_COMMON + fs, name); glAttachShader(p.id, v); glAttachShader(p.id, f); glLinkProgram(p.id); GLint ok = 0; glGetProgramiv(p.id, GL_LINK_STATUS, &ok);
    if (!ok) { char log[2048]; glGetProgramInfoLog(p.id, sizeof log, nullptr, log); fprintf(stderr, "LINK %s: %s\n", name, log); }
    glDeleteShader(v); glDeleteShader(f); return p;
}
GLuint tex2d(int w, int h, GLint ifmt, GLenum fmt, GLenum type, GLenum filt, const void* px = nullptr) { GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexImage2D(GL_TEXTURE_2D, 0, ifmt, w, h, 0, fmt, type, px); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filt); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filt); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); return t; }
void freeRt(Rt& r) { if (r.fbo) glDeleteFramebuffers(1, &r.fbo); if (r.tex) glDeleteTextures(1, &r.tex); r = Rt(); }
Rt makeRt(int w, int h, GLuint depth = 0) { Rt r; r.w = std::max(1, w); r.h = std::max(1, h); r.tex = floatRt ? tex2d(r.w, r.h, GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, GL_LINEAR) : tex2d(r.w, r.h, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR); glGenFramebuffers(1, &r.fbo); glBindFramebuffer(GL_FRAMEBUFFER, r.fbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, r.tex, 0); if (depth) glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0); return r; }
M4 inverse(const M4& M) { const float* m = M.m; float inv[16]; 
    inv[0]=m[5]*m[10]*m[15]-m[5]*m[11]*m[14]-m[9]*m[6]*m[15]+m[9]*m[7]*m[14]+m[13]*m[6]*m[11]-m[13]*m[7]*m[10]; inv[4]=-m[4]*m[10]*m[15]+m[4]*m[11]*m[14]+m[8]*m[6]*m[15]-m[8]*m[7]*m[14]-m[12]*m[6]*m[11]+m[12]*m[7]*m[10]; inv[8]=m[4]*m[9]*m[15]-m[4]*m[11]*m[13]-m[8]*m[5]*m[15]+m[8]*m[7]*m[13]+m[12]*m[5]*m[11]-m[12]*m[7]*m[9]; inv[12]=-m[4]*m[9]*m[14]+m[4]*m[10]*m[13]+m[8]*m[5]*m[14]-m[8]*m[6]*m[13]-m[12]*m[5]*m[10]+m[12]*m[6]*m[9];
    inv[1]=-m[1]*m[10]*m[15]+m[1]*m[11]*m[14]+m[9]*m[2]*m[15]-m[9]*m[3]*m[14]-m[13]*m[2]*m[11]+m[13]*m[3]*m[10]; inv[5]=m[0]*m[10]*m[15]-m[0]*m[11]*m[14]-m[8]*m[2]*m[15]+m[8]*m[3]*m[14]+m[12]*m[2]*m[11]-m[12]*m[3]*m[10]; inv[9]=-m[0]*m[9]*m[15]+m[0]*m[11]*m[13]+m[8]*m[1]*m[15]-m[8]*m[3]*m[13]-m[12]*m[1]*m[11]+m[12]*m[3]*m[9]; inv[13]=m[0]*m[9]*m[14]-m[0]*m[10]*m[13]-m[8]*m[1]*m[14]+m[8]*m[2]*m[13]+m[12]*m[1]*m[10]-m[12]*m[2]*m[9];
    inv[2]=m[1]*m[6]*m[15]-m[1]*m[7]*m[14]-m[5]*m[2]*m[15]+m[5]*m[3]*m[14]+m[13]*m[2]*m[7]-m[13]*m[3]*m[6]; inv[6]=-m[0]*m[6]*m[15]+m[0]*m[7]*m[14]+m[4]*m[2]*m[15]-m[4]*m[3]*m[14]-m[12]*m[2]*m[7]+m[12]*m[3]*m[6]; inv[10]=m[0]*m[5]*m[15]-m[0]*m[7]*m[13]-m[4]*m[1]*m[15]+m[4]*m[3]*m[13]+m[12]*m[1]*m[7]-m[12]*m[3]*m[5]; inv[14]=-m[0]*m[5]*m[14]+m[0]*m[6]*m[13]+m[4]*m[1]*m[14]-m[4]*m[2]*m[13]-m[12]*m[1]*m[6]+m[12]*m[2]*m[5];
    inv[3]=-m[1]*m[6]*m[11]+m[1]*m[7]*m[10]+m[5]*m[2]*m[11]-m[5]*m[3]*m[10]-m[9]*m[2]*m[7]+m[9]*m[3]*m[6]; inv[7]=m[0]*m[6]*m[11]-m[0]*m[7]*m[10]-m[4]*m[2]*m[11]+m[4]*m[3]*m[10]+m[8]*m[2]*m[7]-m[8]*m[3]*m[6]; inv[11]=-m[0]*m[5]*m[11]+m[0]*m[7]*m[9]+m[4]*m[1]*m[11]-m[4]*m[3]*m[9]-m[8]*m[1]*m[7]+m[8]*m[3]*m[5]; inv[15]=m[0]*m[5]*m[10]-m[0]*m[6]*m[9]-m[4]*m[1]*m[10]+m[4]*m[2]*m[9]+m[8]*m[1]*m[6]-m[8]*m[2]*m[5];
    float d = m[0]*inv[0]+m[1]*inv[4]+m[2]*inv[8]+m[3]*inv[12]; M4 r; d = d != 0 ? 1 / d : 0; for (int i = 0; i < 16; i++) r.m[i] = inv[i] * d; return r; }
void instAttr(int loc, int n, int stride, size_t off) { glEnableVertexAttribArray(loc); glVertexAttribPointer(loc, n, GL_FLOAT, GL_FALSE, stride, (void*)off); glVertexAttribDivisor(loc, 1); }
GLuint instVao(GLuint& vbo, int stride, int nattr) { GLuint vao; glGenVertexArrays(1, &vao); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, quadVbo); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr); glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo); for (int i = 0; i < nattr; i++) instAttr(4 + i, 4, stride, 16 * i); return vao; }
void bindTex(int unit, GLenum target, GLuint t) { glActiveTexture(GL_TEXTURE0 + unit); glBindTexture(target, t); }
void loadFont() {
    int w, h, n; unsigned char* px = stbi_load((dir + "/font.png").c_str(), &w, &h, &n, 1); if (!px) { fprintf(stderr, "font missing\n"); return; }
    fontTex = tex2d(w, h, GL_R8, GL_RED, GL_UNSIGNED_BYTE, GL_LINEAR, px); glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); stbi_image_free(px); fontW = w; fontH = h;
    std::ifstream f(dir + "/font.txt"); std::string line; int face = 0; float size = 1;
    while (std::getline(f, line)) { std::istringstream is(line); if (line.compare(0, 4, "face") == 0) { std::string t; is >> t >> face >> size; continue; } uint32_t cp; float x, y, gw, gh, xo, yo, ad; if (is >> cp >> x >> y >> gw >> gh >> xo >> yo >> ad) { fonts[face].cp.push_back(cp); fonts[face].g.push_back({x / w, y / h, (x + gw) / w, (y + gh) / h, gw / size, gh / size, xo / size, yo / size, ad / size}); } }
}
}  // namespace

const Glyph* Font::find(uint32_t c) const { for (size_t i = 0; i < cp.size(); i++) if (cp[i] == c) return &g[i]; return nullptr; }
const Font& gfxFont(int w) { return fonts[w]; }
int gfxError() { return (int)glGetError(); }

bool gfxInit(const char* assetDir) {
    dir = assetDir;
#ifdef __EMSCRIPTEN__
    EMSCRIPTEN_WEBGL_CONTEXT_HANDLE c = emscripten_webgl_get_current_context(); floatRt = emscripten_webgl_enable_extension(c, "EXT_color_buffer_float") || emscripten_webgl_enable_extension(c, "EXT_color_buffer_half_float"); emscripten_webgl_enable_extension(c, "OES_texture_float_linear");
#endif
    std::string S = GLSL_STITCH, L = S + GLSL_LIGHT;
    pMesh = prog("mesh", VS_MESH, L + FS_MESH); pMeshD = prog("meshD", VS_MESH, FS_DEPTH); pSewn = prog("sewn", VS_MESH, FS_SEWN); pSpr = prog("sprite", VS_SPRITE, L + FS_SPRITE); pSprD = prog("spriteD", VS_SPRITE, FS_SPRITE_DEPTH); pMote = prog("mote", L + VS_MOTE, L + FS_MOTE); pCast = prog("cast", VS_CAST, FS_CAST); pFx = prog("fx", VS_FX, FS_FX); pSnowF = prog("snowfall", VS_SNOWFALL, FS_SNOWFALL); pSky = prog("sky", VS_FULL, S + FS_SKY); pAir = prog("air", VS_FULL, L + FS_AIR); pDown = prog("down", VS_FULL, FS_DOWN); pUp = prog("up", VS_FULL, FS_UP); pPost = prog("post", VS_FULL, FS_POST); pUi = prog("ui", VS_UI, FS_UI); pBust = prog("bust", VS_BUST, FS_BUST); pStrand = prog("strand", VS_STRAND, FS_STRAND); pStamp = prog("stamp", VS_STAMP, FS_STAMP); pFlat = prog("flat", VS_FULL, FS_FLAT);
    float q[] = {0, 0, 1, 0, 0, 1, 1, 1}; glGenBuffers(1, &quadVbo); glBindBuffer(GL_ARRAY_BUFFER, quadVbo); glBufferData(GL_ARRAY_BUFFER, sizeof q, q, GL_STATIC_DRAW);
    glGenVertexArrays(1, &emptyVao); glGenVertexArrays(1, &snowVao); glBindVertexArray(snowVao); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
    if (const char* e = getenv("SOL_MOTES")) MOTES = atoi(e);
    glGenVertexArrays(1, &quadVao); glBindVertexArray(quadVao); glBindBuffer(GL_ARRAY_BUFFER, quadVbo); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
    sprVao = instVao(sprVbo, sizeof(SprI), 7); glGenVertexArrays(1, &moteVao); glBindVertexArray(moteVao); glBindBuffer(GL_ARRAY_BUFFER, quadVbo); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr); glBindBuffer(GL_ARRAY_BUFFER, sprVbo); for (int i = 0; i < 7; i++) { instAttr(4 + i, 4, sizeof(SprI), 16 * i); } fxVao = instVao(fxVbo, sizeof(FxI), 5); uiVao = instVao(uiVbo, sizeof(UiI), 4);
    shadowTex = tex2d(SHADOW, SHADOW, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    glGenFramebuffers(1, &shadowFbo); glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowTex, 0); GLenum none = GL_NONE; glDrawBuffers(1, &none); glReadBuffer(GL_NONE);
    snowTex = tex2d(SNOWTEX, SNOWTEX, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT); glGenFramebuffers(1, &snowFbo); glBindFramebuffer(GL_FRAMEBUFFER, snowFbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, snowTex, 0); gfxClearSnow();
    for (int k = 0; k < 2; k++) { GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D_ARRAY, t); int z = k ? 1 : sol::CELL_FINE; glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, k ? GL_RGBA4 : GL_R8, LAYER_W * z, LAYER_H * z, SHEET_LAYERS, 0, k ? GL_RGBA : GL_RED, GL_UNSIGNED_BYTE, nullptr); int q = k ? GL_LINEAR : GL_NEAREST; glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, q); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, q); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); (k ? nrmArr : colArr) = t; }
    palTex = tex2d(PAL_W, SHEET_LAYERS, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_NEAREST, nullptr);
    homeTex = tex2d(CELLS_X * HOME_COLS, CELLS_Y * HOME_ROWS * SHEET_LAYERS, GL_RG16F, GL_RG, GL_FLOAT, GL_NEAREST, nullptr); rowsTex = tex2d(HOME_ROWS, SHEET_LAYERS, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_NEAREST, nullptr);
    loadFont(); return true;
}

void gfxFinish() { glFinish(); }
void gfxResize(int w, int h, float quality) { motes = std::max(1, (int)(MOTES * std::min(1.f, std::max(MOTES_LEAST, quality))));
    outW = w; outH = h; w = std::max(320, (int)(w * quality)); h = std::max(180, (int)(h * quality)); if (hdr.w == w && hdr.h == h) return; freeRt(hdr); freeRt(mirror); freeRt(air); freeRt(air2); for (int i = 0; i < BLOOM_LEVELS; i++) { freeRt(bloomRt[i]); freeRt(upRt[i]); } if (hdrDepth) glDeleteTextures(1, &hdrDepth); if (mirrorDepth) glDeleteTextures(1, &mirrorDepth);
    hdrDepth = tex2d(w, h, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, GL_NEAREST); hdr = makeRt(w, h, hdrDepth); if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE && floatRt) { floatRt = false; freeRt(hdr); hdr = makeRt(w, h, hdrDepth); }
    mirrorDepth = tex2d(w / 2, h / 2, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, GL_NEAREST); mirror = makeRt(w / 2, h / 2, mirrorDepth); air = makeRt(w / 4, h / 4); air2 = makeRt(w / 4, h / 4); int bw = w, bh = h; for (int i = 0; i < BLOOM_LEVELS; i++) { bw /= 2; bh /= 2; bloomRt[i] = makeRt(bw, bh); upRt[i] = makeRt(bw, bh); }
}

int gfxMesh(const std::vector<Vtx>& v, const std::vector<uint32_t>& idx, int reuse) {
    int id = reuse; if (id < 0) { id = (int)meshes.size(); meshes.push_back({}); glGenVertexArrays(1, &meshes[id].vao); glGenBuffers(1, &meshes[id].vbo); glGenBuffers(1, &meshes[id].ibo); } MeshGl& m = meshes[id]; m.n = (int)idx.size();
    glBindVertexArray(m.vao); glBindBuffer(GL_ARRAY_BUFFER, m.vbo); glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(Vtx), v.data(), GL_STATIC_DRAW); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * 4, idx.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vtx), (void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vtx), (void*)12); glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vtx), (void*)24); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vtx), (void*)28); glBindVertexArray(0); return id;
}
bool gfxSheetReady(int id) { return sheetLayer.count(id) > 0; }
void gfxDropSheets() { sheetLayer.clear(); }
int gfxFace(const char* name) {
    static std::vector<std::pair<std::string, GLuint>> all; for (size_t i = 0; i < all.size(); i++) if (all[i].first == name) return (int)all[i].second; int w, h, n; std::string p = dir + "/face_" + name + ".png"; unsigned char* px = stbi_load(p.c_str(), &w, &h, &n, 4); if (!px) { fprintf(stderr, "face missing %s\n", p.c_str()); return -1; }
    for (int i = 0; i < w * h; i++) for (int k = 0; k < 3; k++) px[i * 4 + k] = (unsigned char)(px[i * 4 + k] * px[i * 4 + 3] / 255); GLuint t = tex2d(w, h, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR, px); stbi_image_free(px); all.push_back({name, t}); return (int)t; }
namespace {
// Where the threads of a figure live. For each picture and each material, a grid of places: down it by equal areas, then
// across it by equal areas. Neighbours stay neighbours from one picture to the next, whatever the pose or the side seen.
void findHomes(const unsigned char* px, int w, int h, int layer, bool detail[PAL_W]) {
    const int F = sol::CELL_FINE, CW = 128 * F, CH = 112 * F; double area[PAL_W] = {}, all = 0; for (int i = 0; i < w * h; i++) if (px[i] && px[i] < 128) { area[(px[i] - 1) / 3]++; all++; }
    unsigned char rows[HOME_ROWS * 4] = {}; int at = 0, first[PAL_W], num[PAL_W]; double kept = 0; for (int m = 0; m < PAL_W; m++) { detail[m] = area[m] < all * DETAIL; if (!detail[m]) kept += area[m]; }
    double sum = 0; for (int m = 0; m < PAL_W; m++) { first[m] = at; if (!detail[m]) { sum += area[m]; at = std::max(at + 1, std::min(HOME_ROWS, (int)(sum / kept * HOME_ROWS + .5))); at = std::min(at, HOME_ROWS); } num[m] = at - first[m]; for (int r = first[m]; r < at; r++) { rows[r * 4] = (unsigned char)first[m]; rows[r * 4 + 1] = (unsigned char)num[m]; rows[r * 4 + 2] = (unsigned char)m; rows[r * 4 + 3] = (unsigned char)(255 * area[m] / kept); } }
    std::vector<float> home((size_t)CELLS_X * HOME_COLS * CELLS_Y * HOME_ROWS * 2, -1.f);
    for (int cell = 0; cell < CELLS_X * CELLS_Y; cell++) { int cx = cell % CELLS_X, cy = cell / CELLS_X; if ((cy + 1) * CH > h || (cx + 1) * CW > w) continue; static std::vector<std::pair<short, short>> pts[PAL_W]; for (auto& p : pts) p.clear();
        for (int y = 0; y < CH; y++) { const unsigned char* row = px + (size_t)(cy * CH + y) * w + cx * CW; for (int x = 0; x < CW; x++) if (row[x] && row[x] < 128) { int m = (row[x] - 1) / 3; if (!detail[m]) pts[m].push_back({(short)x, (short)y}); } }
        for (int m = 0; m < PAL_W; m++) { int n = (int)pts[m].size(); if (!num[m] || n < 4 * F) continue; for (int r = 0; r < num[m]; r++) { int a = (int)((long long)n * r / num[m]), b = std::max(a + 1, (int)((long long)n * (r + 1) / num[m])); std::vector<std::pair<short, short>> band(pts[m].begin() + a, pts[m].begin() + b); std::sort(band.begin(), band.end()); for (int c = 0; c < HOME_COLS; c++) { auto p = band[std::min(band.size() - 1, (size_t)((c + .5) / HOME_COLS * band.size()))]; float* o = &home[(((size_t)(cy * HOME_ROWS + first[m] + r)) * CELLS_X * HOME_COLS + cx * HOME_COLS + c) * 2]; o[0] = (p.first + .5f) / CW; o[1] = (p.second + .5f) / CH; } } } }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); bindTex(0, GL_TEXTURE_2D, homeTex); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, layer * CELLS_Y * HOME_ROWS, CELLS_X * HOME_COLS, CELLS_Y * HOME_ROWS, GL_RG, GL_FLOAT, home.data()); bindTex(0, GL_TEXTURE_2D, rowsTex); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, layer, HOME_ROWS, 1, GL_RGBA, GL_UNSIGNED_BYTE, rows);
}
}  // namespace
void gfxNeedSheet(int id, const char* name) {
    bool detail[PAL_W] = {};
    if (sheetLayer.count(id)) return; int layer = (int)sheetLayer.size(); if (layer >= SHEET_LAYERS) { fprintf(stderr, "too many sheets: %s\n", name); return; } sheetLayer[id] = layer;
    if (!strcmp(name, "dollb")) name = "dollr";   // the twins: one drawing, two threads
    for (int k = 0; k < 2; k++) { int w, h, n; std::string p = dir + "/" + name + (k ? "_n.png" : "_c.png"); unsigned char* px = stbi_load(p.c_str(), &w, &h, &n, k ? 2 : 1); if (!px) { fprintf(stderr, "sheet missing %s\n", p.c_str()); continue; } bindTex(0, GL_TEXTURE_2D_ARRAY, k ? nrmArr : colArr); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); h = std::min(h, LAYER_H * (k ? 1 : sol::CELL_FINE));
        if (!k) glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer, w, h, 1, GL_RED, GL_UNSIGNED_BYTE, px), findHomes(px, w, h, layer, detail);
        else { std::vector<unsigned char> q((size_t)w * h * 4); for (size_t j = 0; j < (size_t)w * h; j++) { int x = px[j * 2] >> 4, y = px[j * 2] & 15; float a = x / 7.5f - 1, b = y / 7.5f - 1; q[j * 4] = (unsigned char)(x * 17); q[j * 4 + 1] = (unsigned char)(y * 17); q[j * 4 + 2] = (unsigned char)(127.5f + 127.5f * std::sqrt(std::max(0.f, 1 - a * a - b * b))); q[j * 4 + 3] = px[j * 2 + 1]; } glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer, w, h, 1, GL_RGBA, GL_UNSIGNED_BYTE, q.data()); }
        stbi_image_free(px); }
    std::vector<unsigned char> pal(PAL_W * 4, 255); for (int k = 0; k < PAL_W; k++) for (int c = 0; c < 3; c++) pal[k * 4 + c] = (unsigned char)(sol::SHEET_PAL[id][k] >> (16 - 8 * c)); for (int k = 0; k < PAL_W; k++) pal[k * 4 + 3] = detail[k] ? 0 : 255; bindTex(0, GL_TEXTURE_2D, palTex); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, layer, PAL_W, 1, GL_RGBA, GL_UNSIGNED_BYTE, pal.data());
}
void gfxClearSnow() { glBindFramebuffer(GL_FRAMEBUFFER, snowFbo); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); }
void gfxStampSnow(V3 p, float r, float depth, float yaw, float aspect) {
    glBindFramebuffer(GL_FRAMEBUFFER, snowFbo); glViewport(0, 0, SNOWTEX, SNOWTEX); glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glEnable(GL_BLEND); glBlendEquation(GL_MAX); glBlendFunc(GL_ONE, GL_ONE); glUseProgram(pStamp.id); glBindVertexArray(snowVao); pStamp.f("uD", depth); pStamp.f2("uRot", std::cos(yaw), std::sin(yaw));
    float u = p.x / SNOW_SPAN, v = p.z / SNOW_SPAN; u -= std::floor(u); v -= std::floor(v); float ru = r / SNOW_SPAN; float m = ru * std::max(1.f, aspect);
    for (int dx = -1; dx <= 1; dx++) for (int dy = -1; dy <= 1; dy++) { float x = u + dx, y = v + dy; if (x < -m || x > 1 + m || y < -m || y > 1 + m) continue; pStamp.v("uS", V4{x, y, ru, ru * aspect}); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
    glBlendEquation(GL_FUNC_ADD); glDisable(GL_BLEND);
}

namespace {
void lightUniforms(Prog& p, const Frame& f, const std::vector<Light>& L, const M4& sm) {
    p.m("uShadowM", sm); p.v("uMoonDir", norm(f.moonDir)); p.v("uMoonCol", f.moonCol); p.v("uAmbUp", f.ambUp); p.v("uAmbDown", f.ambDown); p.v("uEye", f.eye); p.f("uTime", f.time); p.f("uSight", f.post.sight); p.v("uFogCol", f.fogCol); p.v("uFog", V3{f.fogDen, f.fogH, 0}); p.f("uUnpick", f.unpickZ); p.v("uSew", V4{f.focus.x, f.focus.z, f.sewR, f.sewn});
    int n = std::min<int>(24, (int)L.size()); float a[96], c[96]; for (int i = 0; i < n; i++) { float k = 1 + L[i].flicker * (.5f * std::sin(f.time * 11 + i * 3.7f) + .3f * std::sin(f.time * 23 + i * 1.3f) + .2f * std::sin(f.time * 5.1f + i)); a[i * 4] = L[i].pos.x; a[i * 4 + 1] = L[i].pos.y; a[i * 4 + 2] = L[i].pos.z; a[i * 4 + 3] = L[i].radius; c[i * 4] = L[i].col.x * k; c[i * 4 + 1] = L[i].col.y * k; c[i * 4 + 2] = L[i].col.z * k; c[i * 4 + 3] = 0; }
    p.i("uLN", n); if (n) { glUniform4fv(p.loc("uLP"), n, a); glUniform4fv(p.loc("uLC"), n, c); } p.i("uShadow", 1);
}
void drawMeshes(Prog& p, const Frame& f) { for (const Draw& d : f.draws) { const MeshGl& m = meshes[d.mesh]; if (!m.n) continue; p.m("uM", d.model); if (p.id == pMesh.id) p.v("uTint", d.tint); glBindVertexArray(m.vao); glDrawElements(GL_TRIANGLES, m.n, GL_UNSIGNED_INT, nullptr); } }
SprI pack(const Sprite& s) { auto it = sheetLayer.find(s.sheet); float layer = it == sheetLayer.end() ? 0.f : (float)it->second; return {{s.pos.x, s.pos.y, s.pos.z, s.yaw}, {s.anim.x, s.anim.y, s.anim.z, s.anim.w}, {s.tint.x, s.tint.y, s.tint.z, s.tint.w}, {layer, s.flash, s.glow, s.certain}, {s.scale, s.loop, s.ghost, s.lift}, {s.vel.x, s.vel.y, s.vel.z, s.burst}, {0, s.ghost > 0 ? 0 : s.live, s.loose, 0}}; }
void sprUniforms(Prog& p, const Frame& f, const M4& vp) { using namespace sol; p.m("uVP", vp); p.f("uCamYaw", f.camYaw); p.f("uT", f.time); p.v("uCell", V4{CELL_W * CELL_PX, CELL_H * CELL_PX, CELL_FOOT * CELL_PX, 0}); p.v("uGrid", V4{(float)SHEET_COLS, CELL_W / (float)LAYER_W, CELL_H / (float)LAYER_H, 0}); p.i("uCol", 2); p.i("uNrm", 3); p.i("uPal", PAL_UNIT); p.f("uDist", CELL_DIST); p.f("uFine", (float)CELL_FINE); p.v("uLightDir", norm(f.moonDir)); }
template <class T> void upload(GLuint vbo, const std::vector<T>& v) { glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(T), v.data(), GL_STREAM_DRAW); }
void full() { glBindVertexArray(emptyVao); glDrawArrays(GL_TRIANGLES, 0, 3); }
void target(const Rt& r) { glBindFramebuffer(GL_FRAMEBUFFER, r.fbo); glViewport(0, 0, r.w, r.h); }
}  // namespace

namespace {
const float UI_PORTRAIT = 7; const int STRANDS = 260, STRAND_SEG = 12;   // a UiQuad of this kind is a place in the order for a Portrait; threads running in the hair
// From the back to the front: the medallion, what floats behind, the person, the threads of the hair, what floats before.
void portrait(const Portrait& p, float time) {
    if (p.sheet < 0 || p.back < 0 || p.map < 0) return;
    auto set = [&](Prog& g) { glUseProgram(g.id); bindTex(0, GL_TEXTURE_2D, (GLuint)p.sheet); bindTex(1, GL_TEXTURE_2D, (GLuint)p.back); bindTex(2, GL_TEXTURE_2D, (GLuint)p.map); g.i("uSheet", 0); g.i("uMap", 2); g.f("uTime", time); g.f2("uScreen", 1280, 720); g.f2("uSize", p.w, p.h); g.v("uRect", V4{p.x, p.y, p.scale, 0}); g.v("uLife", V4{p.phase, p.wind, p.talk, p.glow}); g.v("uAt", V4{p.breath, 0, p.medal, p.face}); g.v("uK", V4{p.mix, p.sewn, p.lit, 0}); };
    auto bust = [&](float pass) { set(pBust); pBust.i("uBack", 1); pBust.f("uPass", pass); pBust.f("uSpin", p.spin * time); pBust.v("uCut", V4{p.now[0], p.now[1], p.was[0], p.was[1]}); pBust.v("uPatch", V4{p.patch[0], p.patch[1], p.patch[2], p.patch[3]}); pBust.v("uKey", p.key); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); };
    auto strands = [&](int kind, int n, float front) { set(pStrand); pStrand.f("uKind", (float)kind); pStrand.f("uFront", front); pStrand.v("uMote", p.mote); const int seg = kind ? 1 : STRAND_SEG; pStrand.f("uSeg", (float)seg); glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 2 * seg + 2, n); };
    glBindVertexArray(quadVao); bust(0); strands(p.kind, p.motes, 0); bust(1); strands(0, STRANDS, 0); strands(p.kind, p.motes / 4, 1);
}
}  // namespace
void gfxRender(const Frame& f, unsigned fbo) {
    // ---- footprints: fade slowly, and wipe the strip about to scroll into view
    glDisable(GL_CULL_FACE); static int tick = 0; tick++;
    { glBindFramebuffer(GL_FRAMEBUFFER, snowFbo); glViewport(0, 0, SNOWTEX, SNOWTEX); glDisable(GL_DEPTH_TEST);
      if (tick % 20 == 0) { glEnable(GL_BLEND); glBlendEquation(GL_FUNC_REVERSE_SUBTRACT); glBlendFunc(GL_ONE, GL_ONE); glUseProgram(pFlat.id); pFlat.v("uC", V4{1 / 255.f, 0, 0, 0}); full(); glBlendEquation(GL_FUNC_ADD); glDisable(GL_BLEND); }
      if (len(f.focus - lastFocus) > .5f) { glEnable(GL_SCISSOR_TEST); glClearColor(0, 0, 0, 1); int w = SNOWTEX / 22; float ux = f.focus.x / SNOW_SPAN + .5f, uz = f.focus.z / SNOW_SPAN + .5f; int x = (int)((ux - std::floor(ux)) * SNOWTEX), z = (int)((uz - std::floor(uz)) * SNOWTEX); for (int o = -1; o <= 1; o++) { glScissor(x - w / 2 + o * SNOWTEX, 0, w, SNOWTEX); if (x - w / 2 + o * SNOWTEX < SNOWTEX && x + w / 2 + o * SNOWTEX > 0) glClear(GL_COLOR_BUFFER_BIT); glScissor(0, z - w / 2 + o * SNOWTEX, SNOWTEX, w); if (z - w / 2 + o * SNOWTEX < SNOWTEX && z + w / 2 + o * SNOWTEX > 0) glClear(GL_COLOR_BUFFER_BIT); } glDisable(GL_SCISSOR_TEST); lastFocus = f.focus; } }
    // Lamps whose reach never enters the picture cost every pixel for nothing (a mirror sees more, so it keeps them all).
    std::vector<Light> L = f.lights; if (f.mirror <= 0) { M4 q = perspective(f.fovY, outW / (float)outH, .3f, 160.f) * lookAt(f.eye, f.at, V3{0, 1, 0}); L.erase(std::remove_if(L.begin(), L.end(), [&](const Light& l) { for (int k = 0; k < 5; k++) { int r = k / 2; float s = k % 2 ? -1.f : 1.f; V3 n{q.m[3] + s * q.m[r], q.m[7] + s * q.m[4 + r], q.m[11] + s * q.m[8 + r]}; if (dot(n, l.pos) + q.m[15] + s * q.m[12 + r] < -l.radius * len(n)) return true; } return false; }), L.end()); }
    if (L.size() > 24) { std::partial_sort(L.begin(), L.begin() + 24, L.end(), [&](const Light& a, const Light& b) { return len(a.pos - f.focus) - a.radius < len(b.pos - f.focus) - b.radius; }); L.resize(24); }

    // ---- moon shadow map (snapped to texels so it does not crawl)
    V3 md = norm(f.moonDir); V3 fc = f.focus; M4 lv = lookAt(md * 40.f, V3{0, 0, 0}, V3{0, 1, .01f}); V3 lf = xform(lv, fc); float tx = 2 * SHADOW_HALF / SHADOW; lf.x = std::floor(lf.x / tx) * tx; lf.y = std::floor(lf.y / tx) * tx; M4 lo = ortho(SHADOW_HALF, SHADOW_HALF, 1, 110); lv.m[12] -= lf.x; lv.m[13] -= lf.y; lv.m[14] = -45 - lf.z + lv.m[14]; M4 sm = lo * lv;
    std::vector<SprI> body, solid, ghost; for (const Sprite& s : f.sprites) { if (!sheetLayer.count(s.sheet)) continue; if (s.ghost > 0) ghost.push_back(pack(s)); else { solid.push_back(pack(s)); if (s.shadow > 0) body.push_back(pack(s)); } }
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo); glViewport(0, 0, SHADOW, SHADOW); glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glClear(GL_DEPTH_BUFFER_BIT); glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.5f, 3);
    float wx = f.wind * .10f, wz = f.wind * .05f;
    glUseProgram(pMeshD.id); pMeshD.m("uVP", sm); pMeshD.f("uT", f.time); pMeshD.f2("uWind", wx, wz); pMeshD.f("uFlip", 0); drawMeshes(pMeshD, f);
    bindTex(2, GL_TEXTURE_2D_ARRAY, colArr); bindTex(3, GL_TEXTURE_2D_ARRAY, nrmArr); bindTex(PAL_UNIT, GL_TEXTURE_2D, palTex);
    if (!body.empty()) { glUseProgram(pSprD.id); sprUniforms(pSprD, f, sm); pSprD.f("uShadowPass", 1); pSprD.f("uFlip", 0); pSprD.v("uEyeV", f.eye); upload(sprVbo, body); glBindVertexArray(sprVao); glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (int)body.size()); }
    glDisable(GL_POLYGON_OFFSET_FILL);

    float asp = outW / (float)outH; M4 view = lookAt(f.eye, f.at, V3{0, 1, 0}); M4 vp = perspective(f.fovY, asp, .3f, 160.f) * view; M4 inv = inverse(vp);
    std::vector<SprI> living; for (const SprI& s : solid) if (s.d[1] > 0) for (int k = 0; k < (s.b[0] > 3 ? 3 : 1); k++) { living.push_back(s); living.back().d[0] = (float)k; }
    static V4 look{.055f, .37f, 1.2f, 0}; static float under = .60f, cord = 0; { static bool once = false; if (!once) { once = true; if (const char* e = getenv("SOL_MOTE")) sscanf(e, "%f,%f,%f,%f,%f", &look.x, &look.y, &look.z, &under, &cord); } look.w = 2 * std::tan(f.fovY * .5f) / hdr.h; }
    upload(sprVbo, solid);
    auto scene = [&](bool flip) {
        glDisable(GL_BLEND); glDepthMask(GL_FALSE); glDisable(GL_DEPTH_TEST); glUseProgram(pSky.id); M4 iv = inv; pSky.m("uInv", iv); pSky.v("uEye", f.eye); pSky.v("uTop", f.skyTop); pSky.v("uHor", f.skyHor); pSky.v("uMoonDir", md); pSky.v("uMoonCol", f.moonCol); pSky.f("uTime", f.time); pSky.f("uStars", f.stars); pSky.f("uAurora", f.aurora); pSky.f("uDisc", f.moonDisc); pSky.f("uFlip", flip ? 1.f : 0.f); pSky.f("uSight", f.post.sight); full();
        glDepthMask(GL_TRUE); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); bindTex(1, GL_TEXTURE_2D, shadowTex); bindTex(4, GL_TEXTURE_2D, snowTex); bindTex(5, GL_TEXTURE_2D, flip ? snowTex : mirror.tex);
        if (!flip) { glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE); glUseProgram(pSewn.id); pSewn.m("uVP", vp); pSewn.f("uT", f.time); pSewn.f2("uWind", wx, wz); pSewn.f("uFlip", 0); pSewn.v("uSew", V4{f.focus.x, f.focus.z, f.sewR, f.sewn}); pSewn.f("uUnpick", f.unpickZ); pSewn.v("uEye", f.eye); pSewn.v("uGauze", V4{f.focus.x, f.focus.y, f.focus.z, f.gauze ? 1.f : 0.f}); drawMeshes(pSewn, f); glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE); }
        glUseProgram(pMesh.id); lightUniforms(pMesh, f, L, sm); pMesh.m("uVP", vp); pMesh.f("uT", f.time); pMesh.f2("uWind", wx, wz); pMesh.f("uFlip", flip ? 1.f : 0.f); pMesh.i("uSnow", 4); pMesh.i("uMirror", 5); pMesh.v("uSnowR", V4{1 / SNOW_SPAN, 0, 0, 0}); pMesh.v("uSnowCol", f.snowCol); pMesh.f2("uRes", (float)hdr.w, (float)hdr.h); pMesh.v("uGauze", V4{f.focus.x, f.focus.y, f.focus.z, f.gauze ? 1.f : 0.f}); pMesh.f("uMirrorK", flip ? 0.f : f.mirror); pMesh.v("uSkyHor", f.skyHor); drawMeshes(pMesh, f);
        if (!solid.empty()) { glUseProgram(pSpr.id); lightUniforms(pSpr, f, L, sm); sprUniforms(pSpr, f, vp); pSpr.f("uShadowPass", 0); pSpr.f("uFlip", flip ? 1.f : 0.f); pSpr.v("uEyeV", f.eye); pSpr.f("uPitch", BAKE_PITCH); pSpr.f("uUnder", under); pSpr.f("uCord", cord); pSpr.f2("uTexel", 1.f / LAYER_W, 1.f / LAYER_H); glBindVertexArray(sprVao); glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (int)solid.size()); }
        if (!flip && !living.empty()) { upload(sprVbo, living); glUseProgram(pMote.id); lightUniforms(pMote, f, L, sm); sprUniforms(pMote, f, vp); pMote.i("uCol_", 2); pMote.i("uHome", HOME_UNIT); pMote.i("uRows", ROWS_UNIT); bindTex(HOME_UNIT, GL_TEXTURE_2D, homeTex); bindTex(ROWS_UNIT, GL_TEXTURE_2D, rowsTex); pMote.v("uEyeV", f.eye); pMote.f("uFlip", 0); pMote.f("uPitch", BAKE_PITCH); pMote.i("uMotes", motes); pMote.v("uLook", look); glBindVertexArray(moteVao); for (int i = 0; i < 7; i++) glVertexAttribDivisor(4 + i, motes); glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, motes * (int)living.size()); upload(sprVbo, solid); }
    };
    if (f.mirror > 0) { target(mirror); glDepthMask(GL_TRUE); glClear(GL_DEPTH_BUFFER_BIT); scene(true); }
    target(hdr); glDepthMask(GL_TRUE); glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT); scene(false);

    // ---- light laid over the scene
    glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    std::vector<SprI> cast; for (const Sprite& s : f.sprites) { if (s.shadow <= 0 || !sheetLayer.count(s.sheet) || s.tint.w < .3f) continue; for (const Light& l : L) { if (!l.casts) continue; float dx = s.pos.x - l.pos.x, dz = s.pos.z - l.pos.z, d = std::sqrt(dx * dx + dz * dz); if (d > l.radius || d < .35f) continue; float hgt = std::max(.6f, l.pos.y - f.groundY); float k = clamp(d / std::max(.5f, hgt - .9f), .25f, 2.6f); float a = 1 - d / l.radius; a = a * std::min(1.f, d * .8f) * .62f * s.shadow; if (a < .03f) continue; SprI i = pack(s); i.pos[1] = f.groundY; i.a[1] = a * (s.ghost > 0 ? .75f : 1); i.b[2] = dx / d * k; i.b[3] = dz / d * k; i.tint[0] = s.ghost > 0 ? s.tint.x * .10f : 0; i.tint[1] = s.ghost > 0 ? s.tint.y * .10f : 0; i.tint[2] = s.ghost > 0 ? s.tint.z * .12f : .01f; cast.push_back(i); } }
    if (!cast.empty()) { upload(sprVbo, cast); glUseProgram(pCast.id); sprUniforms(pCast, f, vp); glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(-2, -4); glBindVertexArray(sprVao); glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (int)cast.size()); glDisable(GL_POLYGON_OFFSET_FILL); }
    if (!f.fx.empty()) { std::vector<FxI> v; for (const Fx& e : f.fx) v.push_back({{e.c.x, e.c.y, e.c.z, (float)e.kind}, {e.u.x, e.u.y, e.u.z, 0}, {e.v.x, e.v.y, e.v.z, 0}, {e.col.x, e.col.y, e.col.z, e.col.w}, {e.par.x, e.par.y, e.par.z, e.par.w}}); upload(fxVbo, v); glUseProgram(pFx.id); pFx.m("uVP", vp); pFx.f("uTime", f.time); pFx.v("uEye", f.eye); glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(-3, -6); glBindVertexArray(fxVao); glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (int)v.size()); glDisable(GL_POLYGON_OFFSET_FILL); }
    if (!ghost.empty()) { upload(sprVbo, ghost); glUseProgram(pSpr.id); lightUniforms(pSpr, f, L, sm); sprUniforms(pSpr, f, vp); pSpr.f("uShadowPass", 0); pSpr.f("uFlip", 0); pSpr.v("uEyeV", f.eye); pSpr.f("uPitch", BAKE_PITCH); pSpr.f("uUnder", under); pSpr.f("uCord", cord); pSpr.f2("uTexel", 1.f / LAYER_W, 1.f / LAYER_H); glBindVertexArray(sprVao); glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (int)ghost.size()); }
    if (f.snowfall > 0) { glUseProgram(pSnowF.id); V3 fw = norm(f.at - f.eye), r = norm(cross(fw, V3{0, 1, 0})), u = cross(r, fw); pSnowF.m("uVP", vp); pSnowF.v("uCenter", V3{f.focus.x, f.groundY, f.focus.z}); pSnowF.v("uR", r); pSnowF.v("uU", u); pSnowF.f("uT", f.time); pSnowF.f("uUp", f.snowUp); pSnowF.f("uWindK", f.wind); pSnowF.v("uBox", V3{34, 14, 34}); V3 sc = f.ambUp * 2.2f + f.moonCol * .55f; pSnowF.v("uCol", sc); glBindVertexArray(snowVao); glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (int)(3600 * f.snowfall)); }
    glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST);

    // ---- air
    bindTex(6, GL_TEXTURE_2D, hdrDepth); bindTex(1, GL_TEXTURE_2D, shadowTex); target(air); glUseProgram(pAir.id); lightUniforms(pAir, f, L, sm); pAir.i("uDepth", 6); pAir.m("uInv", inv); pAir.f("uShaftK", f.shafts); pAir.f("uAirK", f.air); pAir.f("uGround", f.groundY); full();
    target(air2); glUseProgram(pDown.id); pDown.i("uTex", 7); pDown.f("uFirst", 0); bindTex(7, GL_TEXTURE_2D, air.tex); pDown.f2("uPx", 1.f / air.w, 1.f / air.h); full();
    // ---- bloom
    GLuint src = hdr.tex; int sw = hdr.w, sh = hdr.h; for (int i = 0; i < BLOOM_LEVELS; i++) { target(bloomRt[i]); bindTex(7, GL_TEXTURE_2D, src); pDown.f("uFirst", i == 0 ? 1.f : 0.f); pDown.f2("uPx", 1.f / sw, 1.f / sh); full(); src = bloomRt[i].tex; sw = bloomRt[i].w; sh = bloomRt[i].h; }
    glUseProgram(pUp.id); pUp.i("uTex", 7); GLuint prev = bloomRt[BLOOM_LEVELS - 1].tex; int pw = bloomRt[BLOOM_LEVELS - 1].w, ph = bloomRt[BLOOM_LEVELS - 1].h; for (int i = BLOOM_LEVELS - 2; i >= 0; i--) { target(upRt[i]); glDisable(GL_BLEND); bindTex(7, GL_TEXTURE_2D, bloomRt[i].tex); pUp.f2("uPx", .5f / bloomRt[i].w, .5f / bloomRt[i].h); pUp.f("uK", 1); full(); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); bindTex(7, GL_TEXTURE_2D, prev); pUp.f2("uPx", 1.f / pw, 1.f / ph); pUp.f("uK", .62f); full(); glDisable(GL_BLEND); prev = upRt[i].tex; pw = upRt[i].w; ph = upRt[i].h; }

    // ---- composite
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, outW, outH); glUseProgram(pPost.id); bindTex(0, GL_TEXTURE_2D, hdr.tex); bindTex(1, GL_TEXTURE_2D, upRt[0].tex); bindTex(2, GL_TEXTURE_2D, bloomRt[0].tex); bindTex(3, GL_TEXTURE_2D, bloomRt[1].tex); bindTex(4, GL_TEXTURE_2D, air2.tex); pPost.i("uHdr", 0); pPost.i("uBloom", 1); pPost.i("uSoft", 2); pPost.i("uSoft2", 3); pPost.i("uAir", 4); pPost.i("uDepth", 6); const Post& P = f.post; pPost.m("uInv", inv); pPost.v("uEye", f.eye); pPost.f("uTime", f.time); pPost.v("uP0", V4{P.exposure, P.bloom, P.vignette, P.aberration}); pPost.v("uP1", V4{P.focus, P.dof, P.sight, P.rewind}); pPost.v("uP2", V4{P.grain, P.letterbox, 0, 0}); pPost.v("uFade", P.fade); pPost.v("uLift", P.lift); pPost.v("uGain", P.gain); pPost.f2("uRes", (float)outW, (float)outH); full();
    if (!f.ui.empty()) { std::vector<UiI> v; for (const UiQuad& q : f.ui) v.push_back({{q.x, q.y, q.w, q.h}, {q.u0, q.v0, q.u1, q.v1}, {q.col.x, q.col.y, q.col.z, q.col.w}, {q.kind, q.par, q.kind == 4 ? q.u0 : 0, 0}}); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        for (size_t a = 0; a < v.size();) { if (v[a].p[0] == UI_PORTRAIT) { portrait(f.portraits[(size_t)v[a].p[1]], f.time); a++; continue; } size_t b = a; while (b < v.size() && v[b].p[0] != UI_PORTRAIT) b++;   // in the order they were asked for
            upload(uiVbo, std::vector<UiI>(v.begin() + a, v.begin() + b)); glUseProgram(pUi.id); bindTex(0, GL_TEXTURE_2D, fontTex); pUi.i("uFont", 0); pUi.f2("uScreen", 1280, 720); pUi.f("uTime", f.time); glBindVertexArray(uiVao); glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (int)(b - a)); a = b; }
        glDisable(GL_BLEND); }
    glBindVertexArray(0);
}
}  // namespace st
