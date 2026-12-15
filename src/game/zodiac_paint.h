// zodiac_paint.h — the small pixel-painting kit shared by the zodiac animal
// painters (zodiac_sprites.cpp, zodiac_sprites2.cpp). Same look as sprites.cpp:
// flat colours, a dark INK outline, light from the top-left (rimLight).
//
// Everything is inline and in cv::zpaint, so it never collides with
// sprites.cpp's file-local Canvas. Integer/float maths only on fixed inputs:
// deterministic on every platform (build with -ffp-contract=off as usual).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace cv {
namespace zpaint {

struct Color {
    uint8_t r = 0, g = 0, b = 0, a = 0;
};
constexpr Color CLEAR = {0, 0, 0, 0};
constexpr Color INK = {28, 22, 34, 255};   // outline, pupils — same as sprites.cpp

inline Color rgb(int r, int g, int b, int a = 255) {
    return {static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b),
            static_cast<uint8_t>(a)};
}
// Scale a colour's brightness by pct percent (100 = unchanged).
inline Color shade(Color c, int pct) {
    auto f = [pct](int v) { int x = v * pct / 100; return x > 255 ? 255 : (x < 0 ? 0 : x); };
    return rgb(f(c.r), f(c.g), f(c.b), c.a);
}
// pctB percent of the way from a to b.
inline Color mixc(Color a, Color b, int pctB) {
    auto f = [pctB](int x, int y) { return x + (y - x) * pctB / 100; };
    return rgb(f(a.r, b.r), f(a.g, b.g), f(a.b, b.b), f(a.a, b.a));
}
inline bool isInk(Color c) { return c.a != 0 && c.r == INK.r && c.g == INK.g && c.b == INK.b; }

constexpr int PIX_W = 48, PIX_H = 48;      // == ZODIAC_W, ZODIAC_H
constexpr int GROUND = PIX_H - 2;          // lowest row of the feet; the outline takes the row below

// A 48x48 canvas. Every drawing call is offset by (ox, oy): paint a body in
// "standing" coordinates and let the frame move it (set ox/oy before drawing).
// put()/get() are raw pixel access, unaffected by the offset.
struct Pix {
    std::vector<Color> px = std::vector<Color>(static_cast<size_t>(PIX_W) * PIX_H);
    float ox = 0, oy = 0;

    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < PIX_W && y < PIX_H; }
    Color get(int x, int y) const { return in(x, y) ? px[y * PIX_W + x] : CLEAR; }
    void put(int x, int y, Color c) { if (in(x, y)) px[y * PIX_W + x] = c; }
    bool solid(int x, int y) const { return get(x, y).a != 0; }

    void set(float x, float y, Color c) {
        put(static_cast<int>(std::floor(x + ox)), static_cast<int>(std::floor(y + oy)), c);
    }
    void rect(float x0, float y0, float x1, float y1, Color c) {
        int ax = static_cast<int>(std::floor(x0 + ox)), ay = static_cast<int>(std::floor(y0 + oy));
        int bx = static_cast<int>(std::floor(x1 + ox)), by = static_cast<int>(std::floor(y1 + oy));
        for (int y = ay; y <= by; ++y)
            for (int x = ax; x <= bx; ++x) put(x, y, c);
    }
    void ellipse(float cx, float cy, float rx, float ry, Color c) {
        cx += ox; cy += oy;
        for (int y = static_cast<int>(cy - ry - 1); y <= static_cast<int>(cy + ry + 1); ++y)
            for (int x = static_cast<int>(cx - rx - 1); x <= static_cast<int>(cx + rx + 1); ++x) {
                float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry;
                if (dx * dx + dy * dy <= 1.0f) put(x, y, c);
            }
    }
    // Ellipse rotated by `ang` radians (positive = clockwise on screen).
    void ellipseRot(float cx, float cy, float rx, float ry, float ang, Color c) {
        cx += ox; cy += oy;
        float ca = std::cos(ang), sa = std::sin(ang), R = std::max(rx, ry) + 1;
        for (int y = static_cast<int>(cy - R); y <= static_cast<int>(cy + R); ++y)
            for (int x = static_cast<int>(cx - R); x <= static_cast<int>(cx + R); ++x) {
                float px0 = x + 0.5f - cx, py0 = y + 0.5f - cy;
                float u = (px0 * ca + py0 * sa) / rx, v = (-px0 * sa + py0 * ca) / ry;
                if (u * u + v * v <= 1.0f) put(x, y, c);
            }
    }
    void line(float x0, float y0, float x1, float y1, Color c, int width = 1) {
        x0 += ox; x1 += ox; y0 += oy; y1 += oy;
        int steps = static_cast<int>(std::max(std::fabs(x1 - x0), std::fabs(y1 - y0))) + 1;
        for (int i = 0; i <= steps; ++i) {
            float t = static_cast<float>(i) / steps;
            int x = static_cast<int>(std::floor(x0 + (x1 - x0) * t));
            int y = static_cast<int>(std::floor(y0 + (y1 - y0) * t));
            for (int dy = 0; dy < width; ++dy)
                for (int dx = 0; dx < width; ++dx) put(x + dx - width / 2, y + dy - width / 2, c);
        }
    }
    // A thick stroke through n points (xy = x0,y0,x1,y1,...) whose radius goes r0 -> r1.
    void tube(const float* xy, int n, float r0, float r1, Color c) {
        float total = 0;
        for (int i = 1; i < n; ++i) total += std::hypot(xy[2 * i] - xy[2 * i - 2], xy[2 * i + 1] - xy[2 * i - 1]);
        float done = 0;
        for (int i = 1; i < n; ++i) {
            float ax = xy[2 * i - 2], ay = xy[2 * i - 1], bx = xy[2 * i], by = xy[2 * i + 1];
            float len = std::hypot(bx - ax, by - ay);
            int steps = static_cast<int>(len * 2) + 1;
            for (int s = 0; s <= steps; ++s) {
                float t = static_cast<float>(s) / steps;
                float r = r0 + (r1 - r0) * ((done + len * t) / (total > 0 ? total : 1));
                ellipse(ax + (bx - ax) * t, ay + (by - ay) * t, r, r, c);
            }
            done += len;
        }
    }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, Color c) {
        float minx = std::min({x0, x1, x2}), maxx = std::max({x0, x1, x2});
        float miny = std::min({y0, y1, y2}), maxy = std::max({y0, y1, y2});
        auto edge = [](float ax, float ay, float bx, float by, float px, float py) {
            return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
        };
        for (int y = static_cast<int>(std::floor(miny)); y <= static_cast<int>(std::ceil(maxy)); ++y)
            for (int x = static_cast<int>(std::floor(minx)); x <= static_cast<int>(std::ceil(maxx)); ++x) {
                float px0 = x + 0.5f, py0 = y + 0.5f;
                float e0 = edge(x0, y0, x1, y1, px0, py0), e1 = edge(x1, y1, x2, y2, px0, py0),
                      e2 = edge(x2, y2, x0, y0, px0, py0);
                if ((e0 >= 0 && e1 >= 0 && e2 >= 0) || (e0 <= 0 && e1 <= 0 && e2 <= 0))
                    set(static_cast<float>(x), static_cast<float>(y), c);
            }
    }

    // Dark rim around every opaque shape.
    void outline(Color c = INK) {
        std::vector<int> edge;
        for (int y = 0; y < PIX_H; ++y)
            for (int x = 0; x < PIX_W; ++x)
                if (!solid(x, y) && (solid(x + 1, y) || solid(x - 1, y) || solid(x, y + 1) || solid(x, y - 1)))
                    edge.push_back(y * PIX_W + x);
        for (int i : edge) px[i] = c;
    }
    // Light from the top-left: lighten edges facing it, darken the far ones.
    void rimLight() {
        std::vector<Color> out = px;
        auto open = [&](int x, int y) { return !solid(x, y) || isInk(get(x, y)); };
        for (int y = 0; y < PIX_H; ++y)
            for (int x = 0; x < PIX_W; ++x) {
                Color c = get(x, y);
                if (c.a == 0 || isInk(c)) continue;
                int pct = 100;
                if (open(x - 1, y) || open(x, y - 1)) pct = 118;
                if (open(x + 1, y)) pct = 80;
                else if (open(x, y + 1)) pct = 86;
                out[y * PIX_W + x] = shade(c, pct);
            }
        px = out;
    }
    // Mix every non-outline pixel toward white (the hurt flash). Call before outline().
    void flash(int pct) {
        for (Color& p : px)
            if (p.a != 0 && !isInk(p)) p = mixc(p, rgb(255, 255, 255), pct);
    }
    // A halo in `col` around the silhouette, plus sparks; `phase` (0..3) twinkles
    // the sparks and pulses the halo. Call after outline()/rimLight().
    void aura(Color col, int phase) {
        std::vector<int> dist(static_cast<size_t>(PIX_W) * PIX_H, 99);
        for (int y = 0; y < PIX_H; ++y)
            for (int x = 0; x < PIX_W; ++x) {
                if (solid(x, y)) continue;
                int best = 99;
                for (int dy = -3; dy <= 3; ++dy)
                    for (int dx = -3; dx <= 3; ++dx)
                        if (solid(x + dx, y + dy)) best = std::min(best, dx * dx + dy * dy);
                dist[y * PIX_W + x] = best;
            }
        const int inner = (phase & 1) ? 4 : 2;
        for (int y = 0; y < PIX_H; ++y)
            for (int x = 0; x < PIX_W; ++x) {
                int d = dist[y * PIX_W + x];
                if (d <= inner) put(x, y, rgb(col.r, col.g, col.b, 210));
                else if (d <= 9 && ((x + y + phase) & 1) == 0) put(x, y, rgb(col.r, col.g, col.b, 120));
            }
        static const int SPARKS[8][2] = {{5, 6}, {41, 4}, {44, 14}, {3, 20}, {24, 2}, {14, 3}, {34, 7}, {45, 26}};
        const Color white = rgb(255, 255, 240), halo = rgb(col.r, col.g, col.b, 220);
        for (int i = 0; i < 8; ++i) {
            if (((i + phase) % 3) != 0) continue;
            int sx = SPARKS[i][0], sy = SPARKS[i][1] - phase;
            if (solid(sx, sy)) continue;
            put(sx, sy, white);
            put(sx - 1, sy, halo); put(sx + 1, sy, halo); put(sx, sy - 1, halo); put(sx, sy + 1, halo);
        }
    }
};

} // namespace zpaint
} // namespace cv
