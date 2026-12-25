// smath.h — the small vector/matrix kit of the stage renderer.
#pragma once
#include <cmath>
#include <cstdint>
namespace st {
const float PI = 3.14159265f;
struct V3 { float x = 0, y = 0, z = 0; };
struct V4 { float x = 0, y = 0, z = 0, w = 0; };
inline V4 operator*(V4 a, float k) { return {a.x * k, a.y * k, a.z * k, a.w * k}; }
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline V3& operator+=(V3& a, V3 b) { a = a + b; return a; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 norm(V3 a) { float l = len(a); return l > 1e-6f ? a * (1 / l) : V3{0, 1, 0}; }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline V3 lerp(V3 a, V3 b, float t) { return a + (b - a) * t; }
inline float clamp(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float smooth(float t) { t = clamp(t, 0, 1); return t * t * (3 - 2 * t); }
inline V3 hex(int h, float k = 1) { return {((h >> 16) & 255) / 255.f * k, ((h >> 8) & 255) / 255.f * k, (h & 255) / 255.f * k}; }
struct M4 { float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; };
inline M4 operator*(const M4& a, const M4& b) { M4 r; for (int c = 0; c < 4; c++) for (int i = 0; i < 4; i++) { float s = 0; for (int k = 0; k < 4; k++) s += a.m[k * 4 + i] * b.m[c * 4 + k]; r.m[c * 4 + i] = s; } return r; }
inline V3 xform(const M4& a, V3 p, float w = 1) { return {a.m[0] * p.x + a.m[4] * p.y + a.m[8] * p.z + a.m[12] * w, a.m[1] * p.x + a.m[5] * p.y + a.m[9] * p.z + a.m[13] * w, a.m[2] * p.x + a.m[6] * p.y + a.m[10] * p.z + a.m[14] * w}; }
inline M4 translate(V3 p) { M4 r; r.m[12] = p.x; r.m[13] = p.y; r.m[14] = p.z; return r; }
inline M4 scale(V3 s) { M4 r; r.m[0] = s.x; r.m[5] = s.y; r.m[10] = s.z; return r; }
inline M4 rotY(float a) { M4 r; float c = std::cos(a), s = std::sin(a); r.m[0] = c; r.m[2] = -s; r.m[8] = s; r.m[10] = c; return r; }
inline M4 rotX(float a) { M4 r; float c = std::cos(a), s = std::sin(a); r.m[5] = c; r.m[6] = s; r.m[9] = -s; r.m[10] = c; return r; }
inline M4 rotZ(float a) { M4 r; float c = std::cos(a), s = std::sin(a); r.m[0] = c; r.m[1] = s; r.m[4] = -s; r.m[5] = c; return r; }
inline M4 perspective(float fovY, float asp, float n, float f) { M4 r; float t = 1 / std::tan(fovY / 2); for (float& v : r.m) v = 0; r.m[0] = t / asp; r.m[5] = t; r.m[10] = (f + n) / (n - f); r.m[11] = -1; r.m[14] = 2 * f * n / (n - f); return r; }
inline M4 ortho(float hw, float hh, float n, float f) { M4 r; r.m[0] = 1 / hw; r.m[5] = 1 / hh; r.m[10] = -2 / (f - n); r.m[14] = -(f + n) / (f - n); return r; }
inline M4 lookAt(V3 e, V3 at, V3 up) { V3 f = norm(at - e), s = norm(cross(f, up)), u = cross(s, f); M4 r; r.m[0] = s.x; r.m[4] = s.y; r.m[8] = s.z; r.m[1] = u.x; r.m[5] = u.y; r.m[9] = u.z; r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z; r.m[12] = -dot(s, e); r.m[13] = -dot(u, e); r.m[14] = dot(f, e); return r; }
// Deterministic hash → [0,1). Used by art and effects; the sim has its own RNG.
inline uint32_t hashu(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
inline float hash1(uint32_t x) { return (hashu(x) & 0xffffff) / 16777216.f; }
inline float hash2(int x, int y, int s = 0) { return hash1((uint32_t)(x * 73856093) ^ (uint32_t)(y * 19349663) ^ (uint32_t)(s * 83492791)); }
inline float vnoise(float x, float y, int s = 0) { int ix = (int)std::floor(x), iy = (int)std::floor(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); return lerp(lerp(hash2(ix, iy, s), hash2(ix + 1, iy, s), fx), lerp(hash2(ix, iy + 1, s), hash2(ix + 1, iy + 1, s), fx), fy); }
}  // namespace st
