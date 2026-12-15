// zodiac_sprites2.cpp — animals 6-11 of the zodiac (Horse, Goat, Monkey,
// Rooster, Dog, Pig), animated. See zodiac_sprites.h for the clip table and the
// contract: paint the body only; paintZodiacFrame adds the outline, light, hurt
// flash, power aura and defeat stars.
//
// How a frame is made:
//   1. motion() turns (animal, clip, frame) into a Mo: where the body is, how
//      it is tilted / squashed, where each foot goes, the eyes and mouth.
//      Walks are real gait cycles (each leg has its own phase); attacks have an
//      anticipation, a stretched smear frame, an impact and a follow-through.
//   2. Secondary parts (tails, ears, manes, beards, combs, feathers) are placed
//      from the PREVIOUS frame's body motion, so they lag one frame behind.
//   3. The painter draws the animal in "standing" coordinates through one
//      affine transform (tilt, squash/stretch, shift), legs by two-bone IK so
//      planted feet stay planted while the body bobs, rears or crouches.
// Nothing is random: same frame, same pixels, everywhere.
#include "zodiac_sprites.h"
#include "zodiac_paint.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace cv {

namespace {

using namespace zpaint;

constexpr float PI_F = 3.14159265f;
constexpr int W = PIX_W, H = PIX_H;
constexpr float GROUND_Y = static_cast<float>(GROUND);   // feet rest on this row

// -----------------------------------------------------------------------------
// A canvas with an affine transform: parts are drawn in standing coordinates,
// the frame tilts / squashes / moves them.
// -----------------------------------------------------------------------------
struct Kit {
    std::vector<Color> px = std::vector<Color>(static_cast<size_t>(W) * H);
    float a = 1, b = 0, c = 0, d = 1, tx = 0, ty = 0;   // local -> world
    float lx = 0, ly = 0;                               // part offset, local

    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < W && y < H; }
    void put(int x, int y, Color col) { if (in(x, y)) px[y * W + x] = col; }
    bool solid(int x, int y) const { return in(x, y) && px[y * W + x].a != 0; }

    // world = pivot + shift + R(tilt) * S(sx, sy) * (p - pivot). tilt > 0 lifts the nose.
    void xform(float pivX, float pivY, float tiltDeg, float sx, float sy, float dx, float dy) {
        float th = -tiltDeg * PI_F / 180.0f, cs = std::cos(th), sn = std::sin(th);
        a = cs * sx; b = -sn * sy; c = sn * sx; d = cs * sy;
        tx = pivX + dx - (a * pivX + b * pivY);
        ty = pivY + dy - (c * pivX + d * pivY);
    }
    void map(float x, float y, float& wx, float& wy) const {
        x += lx; y += ly;
        wx = a * x + b * y + tx; wy = c * x + d * y + ty;
    }
    float scale() const { return std::sqrt(std::fabs(a * d - b * c)); }

    void discW(float wx, float wy, float r, Color col) {
        if (r < 0.6f) { put(static_cast<int>(std::floor(wx)), static_cast<int>(std::floor(wy)), col); return; }
        for (int y = static_cast<int>(std::floor(wy - r - 1)); y <= static_cast<int>(wy + r + 1); ++y)
            for (int x = static_cast<int>(std::floor(wx - r - 1)); x <= static_cast<int>(wx + r + 1); ++x) {
                float ex = x + 0.5f - wx, ey = y + 0.5f - wy;
                if (ex * ex + ey * ey <= r * r) put(x, y, col);
            }
    }
    void ellipse(float cx, float cy, float rx, float ry, Color col, float rot = 0) {
        float wx, wy;
        map(cx, cy, wx, wy);
        float ext = (std::max(rx, ry)) * std::max(std::sqrt(a * a + c * c), std::sqrt(b * b + d * d)) + 2;
        float det = a * d - b * c;
        if (std::fabs(det) < 1e-4f) return;
        float cr = std::cos(rot), sr = std::sin(rot);
        for (int y = static_cast<int>(std::floor(wy - ext)); y <= static_cast<int>(wy + ext); ++y)
            for (int x = static_cast<int>(std::floor(wx - ext)); x <= static_cast<int>(wx + ext); ++x) {
                float ux = x + 0.5f - tx, uy = y + 0.5f - ty;
                float px0 = (d * ux - b * uy) / det - lx - cx, py0 = (-c * ux + a * uy) / det - ly - cy;
                float u = (px0 * cr + py0 * sr) / rx, v = (-px0 * sr + py0 * cr) / ry;
                if (u * u + v * v <= 1.0f) put(x, y, col);
            }
    }
    void tube(const float* xy, int n, float r0, float r1, Color col) {
        std::vector<float> w(static_cast<size_t>(2 * n));
        for (int i = 0; i < n; ++i) map(xy[2 * i], xy[2 * i + 1], w[2 * i], w[2 * i + 1]);
        float s = scale(), total = 0;
        for (int i = 1; i < n; ++i) total += std::hypot(w[2 * i] - w[2 * i - 2], w[2 * i + 1] - w[2 * i - 1]);
        float done = 0;
        for (int i = 1; i < n; ++i) {
            float ax = w[2 * i - 2], ay = w[2 * i - 1], bx = w[2 * i], by = w[2 * i + 1];
            float len = std::hypot(bx - ax, by - ay);
            int steps = static_cast<int>(len * 2) + 1;
            for (int k = 0; k <= steps; ++k) {
                float t = static_cast<float>(k) / steps;
                float r = r0 + (r1 - r0) * ((done + len * t) / (total > 0 ? total : 1));
                discW(ax + (bx - ax) * t, ay + (by - ay) * t, r * s, col);
            }
            done += len;
        }
    }
    void line(float x0, float y0, float x1, float y1, Color col, float r) {
        const float p[] = {x0, y0, x1, y1};
        tube(p, 2, r, r, col);
    }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, Color col) {
        float X0, Y0, X1, Y1, X2, Y2;
        map(x0, y0, X0, Y0); map(x1, y1, X1, Y1); map(x2, y2, X2, Y2);
        float minx = std::min({X0, X1, X2}), maxx = std::max({X0, X1, X2});
        float miny = std::min({Y0, Y1, Y2}), maxy = std::max({Y0, Y1, Y2});
        auto edge = [](float ax, float ay, float bx, float by, float qx, float qy) {
            return (bx - ax) * (qy - ay) - (by - ay) * (qx - ax);
        };
        for (int y = static_cast<int>(std::floor(miny)); y <= static_cast<int>(std::ceil(maxy)); ++y)
            for (int x = static_cast<int>(std::floor(minx)); x <= static_cast<int>(std::ceil(maxx)); ++x) {
                float qx = x + 0.5f, qy = y + 0.5f;
                float e0 = edge(X0, Y0, X1, Y1, qx, qy), e1 = edge(X1, Y1, X2, Y2, qx, qy),
                      e2 = edge(X2, Y2, X0, Y0, qx, qy);
                if ((e0 >= 0 && e1 >= 0 && e2 >= 0) || (e0 <= 0 && e1 <= 0 && e2 <= 0)) put(x, y, col);
            }
    }
    // An axis-aligned block of whole pixels at a mapped point (eyes, nostrils).
    void block(float x, float y, int w, int h, Color col) {
        float wx, wy;
        map(x, y, wx, wy);
        int X = static_cast<int>(std::floor(wx)), Y = static_cast<int>(std::floor(wy));
        for (int j = 0; j < h; ++j)
            for (int i = 0; i < w; ++i) put(X + i, Y + j, col);
    }
    void dot(float x, float y, Color col) { block(x, y, 1, 1, col); }
};

// -----------------------------------------------------------------------------
// Motion of one frame.
// -----------------------------------------------------------------------------
enum Eyes { E_OPEN, E_SHUT, E_RED, E_X, E_GLOW };
enum Fx { FX_NONE = 0, FX_SMEAR = 1, FX_IMPACT = 2, FX_DUST = 4, FX_SHOCK = 8 };

struct Mo {
    float x = 0, y = 0;          // whole animal shift (world px; y < 0 = airborne)
    float sink = 0;              // body lowered over planted feet (crouch, breath)
    float tilt = 0;              // degrees, > 0 nose up (rear), < 0 nose down
    float sx = 1, sy = 1;        // squash / stretch
    float pivX = -1, pivY = GROUND_Y;   // tilt/scale pivot (pivX < 0: body centre)
    float headX = 0, headY = 0;  // head offset from the body
    float gait = -1;             // walk phase 0..1, -1 = standing
    float reachF = 0, reachH = 0;    // front feet forward, hind feet back
    float liftF = 0, liftH = 0;      // feet tucked up (0..1)
    float kickH = 0;                 // hind legs thrown back (0..1)
    float sway = 0;                  // idle tail / ear sway
    float hand = -1;             // monkey throwing arm / rooster wing: pose index, -1 = rest
    float stiff = 0;             // defeated: legs straight out
    int eyes = E_OPEN;
    int mouth = 0;               // 0 shut, 1 open, 2 wide
    int fx = FX_NONE;
    float smearX = 0, smearY = 0;    // where the body came from (smear trail)
    bool settle = false;         // drop the picture so its lowest pixel is on the ground
};

// Lagged offsets for secondary parts (tails, ears...): where the previous
// frame's body was, relative to this one.
struct Sec {
    float dx = 0, dy = 0, sway = 0;
};

struct Foot {
    float dx = 0, lift = 0;
};

// One leg through its cycle: on the ground for `stance` of it (sliding back),
// then lifted and swung forward.
Foot gaitFoot(float q, float stride, float lift, float stance) {
    q -= std::floor(q);
    Foot f;
    if (q < stance) {
        f.dx = stride * (0.5f - q / stance);
    } else {
        float t = (q - stance) / (1 - stance);
        f.dx = stride * (-0.5f + t);
        f.lift = lift * std::sin(PI_F * t);
    }
    return f;
}

struct Gait {
    float offs[4];   // phase of near hind, near front, far hind, far front
    float stride, lift, stance, bob, nod;
};

const Gait GAITS[6] = {
    // Horse: four-beat walk, each hoof in turn (NH, NF, FH, FF).
    {{0.0f, 0.25f, 0.5f, 0.75f}, 9, 4.5f, 0.62f, 1.0f, 1.5f},
    // Goat: springy trot, diagonal pairs.
    {{0.5f, 0.0f, 0.0f, 0.5f}, 8, 4.0f, 0.46f, 1.4f, 1.0f},
    // Monkey: bound — arms together, then legs (NH, NF=arm, FH, FF=arm).
    {{0.55f, 0.0f, 0.62f, 0.08f}, 8, 4.0f, 0.5f, 1.5f, 1.0f},
    // Rooster: strut, high steps (two legs: NH, NF used).
    {{0.0f, 0.5f, 0.0f, 0.5f}, 7, 5.0f, 0.5f, 1.0f, 0.0f},
    // Dog: trot, diagonal pairs.
    {{0.5f, 0.0f, 0.0f, 0.5f}, 8, 3.5f, 0.5f, 1.0f, 1.0f},
    // Pig: waddle — short quick trot.
    {{0.5f, 0.0f, 0.0f, 0.5f}, 5, 2.5f, 0.55f, 1.2f, 0.8f},
};

int prevClipFrame(int clip, int frame, int& pclip) {
    pclip = clip;
    int n = zodiacClipFrames(clip);
    if (ZODIAC_CLIP_LOOPS[clip]) return (frame + n - 1) % n;
    if (frame > 0) return frame - 1;
    switch (clip) {   // first frame of a one-shot: lag behind what usually comes before
        case ZC_ATTACK: pclip = ZC_WINDUP; return zodiacClipFrames(ZC_WINDUP) - 1;
        case ZC_RECOVER: pclip = ZC_ATTACK; return zodiacClipFrames(ZC_ATTACK) - 1;
        case ZC_DEFEATED: pclip = ZC_HURT; return zodiacClipFrames(ZC_HURT) - 1;
        default: pclip = ZC_IDLE; return 0;
    }
}

Mo motion(int animal, int clip, int f) {
    const int A = animal - ZODIAC_HORSE;   // 0..5
    Mo m;
    switch (clip) {
        case ZC_IDLE: {
            static const float BREATH[4] = {0, 0.5f, 1, 0.5f};
            m.sink = BREATH[f];
            m.headY = -BREATH[f] * 0.5f;           // the head holds still while the chest heaves
            m.sway = std::sin(2 * PI_F * f / 4) * 1.5f;
            if (f == 2) m.eyes = E_SHUT;
            if (animal == ZODIAC_ROOSTER) { m.headX = (f == 1 || f == 2) ? 1.0f : 0.0f; m.headY -= (f == 3) ? 1 : 0; }
            if (animal == ZODIAC_PIG) m.headY += (f == 1) ? 0.5f : 0.0f;
            if (animal == ZODIAC_MONKEY) m.headX = (f == 3) ? -1.0f : 0.0f;
            break;
        }
        case ZC_WALK: {
            const Gait& g = GAITS[A];
            float p = f / 6.0f;
            m.gait = p;
            // Body lowest when feet strike (twice a cycle), head counter-nods.
            float c2 = std::cos(4 * PI_F * p);
            m.sink = g.bob * (0.5f + 0.5f * c2);
            m.headY = -g.nod * 0.6f * c2;
            m.sway = std::sin(2 * PI_F * p) * 2.0f;
            if (animal == ZODIAC_HORSE) m.headY = g.nod * std::cos(4 * PI_F * (p - 0.125f));
            if (animal == ZODIAC_GOAT) m.y = (c2 < 0) ? -1.0f : 0.0f;   // springy: a little hop
            if (animal == ZODIAC_DOG) m.sway = (f % 2 == 0) ? 3.0f : -3.0f;   // wag
            if (animal == ZODIAC_PIG) { m.tilt = (f % 3 == 0) ? 0.0f : ((f < 3) ? 3.0f : -3.0f); m.sway = (f % 2) ? 1.5f : -1.5f; }
            if (animal == ZODIAC_MONKEY) { m.tilt = 6 * std::sin(2 * PI_F * p); m.headY = -m.tilt * 0.15f; }
            if (animal == ZODIAC_ROOSTER) {
                float s = 2 * p - std::floor(2 * p);   // head thrusts forward at each step
                m.headX = 2.5f - 4.5f * s;
                m.headY = (s < 0.2f) ? 0.5f : -0.5f;
            }
            break;
        }
        case ZC_WINDUP: {
            const float k = (f + 1) / 3.0f;
            m.eyes = f == 0 ? E_OPEN : E_RED;
            m.sink = 1 + 2 * k;
            m.x = -1 - 2 * k;
            m.headY = 1.5f * k;
            m.sway = -2 * k;
            if (animal == ZODIAC_HORSE) {   // rises onto the hind legs
                static const float T[3] = {-4, 14, 26};
                m.tilt = T[f]; m.pivX = 15; m.sink = f == 0 ? 2.0f : 0.5f; m.x = f == 0 ? -1.0f : 1.0f + f;
                m.liftF = f == 0 ? 0.0f : (f == 1 ? 0.6f : 1.0f);
                m.headY = f == 0 ? 2.0f : -1.0f; m.mouth = f == 2 ? 1 : 0;
            } else if (animal == ZODIAC_GOAT) {   // head down, horns forward, a hoof paws
                m.headY = 2 + 2 * k; m.headX = -1; m.tilt = -3 * k;
                m.liftF = f == 1 ? 0.5f : 0.0f;
            } else if (animal == ZODIAC_MONKEY) {   // arm cocked back over the head
                m.hand = static_cast<float>(f); m.tilt = 4 + 4 * k; m.headX = -1;
            } else if (animal == ZODIAC_ROOSTER) {  // crouch, wings up
                m.hand = static_cast<float>(f); m.headX = -2 * k; m.sink = 1 + 3 * k;
            } else if (animal == ZODIAC_DOG) {      // low growl
                m.headY = 2 + 1.5f * k; m.mouth = f >= 1 ? 1 : 0; m.tilt = -2 * k;
            } else if (animal == ZODIAC_PIG) {      // squats, gathering itself
                m.sx = 1 + 0.05f * (f + 1); m.sy = 1 - 0.05f * (f + 1); m.sink = 1 + 1.5f * f;
            }
            break;
        }
        case ZC_ATTACK: {
            m.eyes = E_RED;
            m.mouth = 1;
            switch (animal) {
                case ZODIAC_HORSE: {   // rear and strike down with the front hooves, then buck
                    static const float T[4] = {10, 0, -10, -3}, X[4] = {4, 5, 4, 2};
                    m.tilt = T[f]; m.x = X[f]; m.pivX = 13;
                    if (f == 0) { m.fx = FX_SMEAR; m.smearX = -4; m.smearY = -10; m.reachF = 8; m.liftF = 0.3f; m.sx = 1.1f; m.sy = 0.94f; m.mouth = 2; }
                    if (f == 1) { m.fx = FX_IMPACT | FX_DUST; m.reachF = 5; m.sink = 2; }
                    if (f == 2) { m.kickH = 1; m.pivX = 30; m.headY = 2; }
                    if (f == 3) { m.sink = 1; m.kickH = 0.2f; m.pivX = 30; m.mouth = 0; }
                    break;
                }
                case ZODIAC_GOAT: {    // ram
                    static const float X[4] = {6, 7, 4, 2};
                    m.x = X[f]; m.headY = 3; m.headX = 1;
                    if (f == 0) { m.fx = FX_SMEAR; m.smearX = -10; m.sx = 1.18f; m.sy = 0.9f; m.reachF = 4; m.reachH = 4; m.tilt = -4; m.headX = 3; }
                    if (f == 1) { m.fx = FX_IMPACT; m.sx = 0.92f; m.sy = 1.05f; m.headX = 2; m.tilt = -2; }
                    if (f == 2) { m.headY = -1; m.tilt = 5; m.sink = 0.5f; m.mouth = 0; }
                    if (f == 3) { m.headY = 1; m.sink = 1; m.mouth = 0; }
                    break;
                }
                case ZODIAC_MONKEY: {  // overarm throw of a peach-stone
                    static const float X[4] = {2, 3, 2, 1}, T[4] = {-10, -12, -6, -2};
                    m.x = X[f]; m.tilt = T[f]; m.hand = static_cast<float>(3 + f);
                    if (f == 0) { m.fx = FX_SMEAR; m.mouth = 2; }
                    if (f >= 2) m.mouth = 0;
                    m.headX = 1;
                    break;
                }
                case ZODIAC_ROOSTER: { // leap, then a diving peck
                    static const float Y[4] = {-9, -4, 0, 0}, X[4] = {3, 6, 5, 2}, T[4] = {12, -24, -8, 0};
                    m.y = Y[f]; m.x = X[f]; m.tilt = T[f]; m.hand = static_cast<float>(3 + f);
                    if (f == 0) { m.fx = FX_SMEAR; m.smearY = 8; m.smearX = -2; m.liftF = 0.8f; m.liftH = 0.8f; m.sy = 1.08f; m.sx = 0.94f; }
                    if (f == 1) { m.fx = FX_SMEAR | FX_IMPACT; m.smearX = -4; m.smearY = -5; m.headX = 4; m.liftF = 0.4f; m.liftH = 0.4f; m.mouth = 2; }
                    if (f == 2) { m.sink = 3; m.sx = 1.08f; m.sy = 0.92f; m.fx = FX_DUST; m.mouth = 0; }
                    if (f == 3) { m.sink = 1; m.mouth = 0; }
                    break;
                }
                case ZODIAC_DOG: {     // lunge and bite
                    static const float X[4] = {7, 8, 5, 3};
                    m.x = X[f];
                    if (f == 0) { m.fx = FX_SMEAR; m.smearX = -10; m.y = -2; m.sx = 1.2f; m.sy = 0.88f; m.reachF = 5; m.reachH = 5; m.liftF = 0.3f; m.mouth = 2; m.headY = -1; }
                    if (f == 1) { m.fx = FX_IMPACT; m.mouth = 0; m.headX = 1; m.sx = 1.04f; m.reachF = 3; m.reachH = 2; }
                    if (f == 2) { m.tilt = -4; m.headY = 1.5f; m.mouth = 0; m.sink = 1; }
                    if (f == 3) { m.sink = 1; m.mouth = 0; m.tilt = 1; }
                    break;
                }
                case ZODIAC_PIG: {     // hop and belly slam
                    static const float Y[4] = {-10, 0, -2, 0}, X[4] = {2, 4, 4, 3};
                    m.y = Y[f]; m.x = X[f];
                    if (f == 0) { m.fx = FX_SMEAR; m.smearY = 8; m.sx = 0.9f; m.sy = 1.12f; m.liftF = 0.9f; m.liftH = 0.9f; m.mouth = 2; m.tilt = 6; }
                    if (f == 1) { m.fx = FX_SHOCK | FX_DUST; m.sx = 1.26f; m.sy = 0.74f; m.sink = 2; }
                    if (f == 2) { m.sx = 0.95f; m.sy = 1.05f; m.mouth = 0; }
                    if (f == 3) { m.sx = 1.03f; m.sy = 0.97f; m.sink = 0.5f; m.mouth = 0; }
                    break;
                }
                default: break;
            }
            break;
        }
        case ZC_RECOVER: {
            m.x = f == 0 ? 2.0f : 0.5f;
            m.sink = f == 0 ? 1.0f : 0.3f;
            m.headY = f == 0 ? 1.0f : 0.0f;
            m.eyes = f == 0 ? E_RED : E_OPEN;
            m.sway = f == 0 ? 1.0f : 0.0f;
            if (animal == ZODIAC_MONKEY) m.hand = f == 0 ? 6.0f : -1.0f;
            break;
        }
        case ZC_HURT: {
            m.x = f == 0 ? -3.0f : -2.0f;
            m.sx = f == 0 ? 1.1f : 0.96f;
            m.sy = f == 0 ? 0.88f : 1.04f;
            m.tilt = f == 0 ? 8.0f : 3.0f;
            m.headX = f == 0 ? -1.5f : -0.5f;
            m.headY = f == 0 ? -1.5f : 0.0f;
            m.eyes = E_SHUT;
            m.mouth = f == 0 ? 2 : 1;
            m.sway = 2;
            break;
        }
        case ZC_POWER: {
            static const float LIFT[4] = {1, 1.5f, 2, 1.5f};
            m.sink = -LIFT[f] * 0.6f;   // stands tall
            m.headY = -LIFT[f] * 0.6f;
            m.eyes = E_GLOW;
            m.sway = std::sin(2 * PI_F * f / 4) * 2.5f;
            if (animal == ZODIAC_HORSE) { m.tilt = 8 + 2 * (f & 1); m.pivX = 13; m.liftF = 0.4f + 0.3f * (f & 1); }
            if (animal == ZODIAC_ROOSTER) m.hand = (f & 1) ? 8.0f : 7.0f;   // wings beat
            if (animal == ZODIAC_MONKEY) m.hand = (f & 1) ? 7.0f : 8.0f;    // fist raised
            if (animal == ZODIAC_PIG || animal == ZODIAC_GOAT) m.y = -(f & 1);
            break;
        }
        case ZC_DEFEATED: {
            m.eyes = E_X;
            m.mouth = 1;
            if (f == 0) { m.x = -2; m.tilt = 10; m.headX = -1; m.headY = -1; m.sway = 2; }
            if (f == 1) { m.x = -3; m.sink = 6; m.tilt = -8; m.headY = 3; m.liftF = 0.5f; m.sway = -1; }
            if (f == 2) { m.x = -3; m.sink = 8; m.tilt = -12; m.headY = 4; m.liftF = 0.8f; m.liftH = 0.4f; m.settle = true; m.fx = FX_DUST; }
            if (f == 3) { m.x = -3; m.sink = 9; m.sy = 0.8f; m.tilt = -3; m.liftF = 1; m.liftH = 1; m.headY = 5; m.settle = true; m.sway = 0; }
            break;
        }
        default: break;
    }
    (void)A;
    return m;
}

Sec secondary(int animal, int clip, int frame, const Mo& cur) {
    int pclip;
    int pf = prevClipFrame(clip, frame, pclip);
    Mo pm = motion(animal, pclip, pf);
    Sec s;
    s.dx = std::max(-4.0f, std::min(4.0f, (pm.x - cur.x) * 0.8f));
    s.dy = std::max(-4.0f, std::min(4.0f, (pm.y + pm.sink - cur.y - cur.sink) * 1.2f));
    s.sway = pm.sway;
    return s;
}

// -----------------------------------------------------------------------------
// Shared parts
// -----------------------------------------------------------------------------

// Two-bone leg from the hip to a foot target (local coordinates). bend = +1
// puts the joint forward (a knee), -1 backward (a hock).
void leg(Kit& k, float hx, float hy, float fx, float fy, float L1, float L2, int bend,
         float r0, float r1, Color col) {
    float dx = fx - hx, dy = fy - hy, dist = std::hypot(dx, dy);
    if (dist < 0.01f) { dist = 0.01f; dy = 0.01f; }
    float reach = L1 + L2 - 0.05f;
    if (dist > reach) { fx = hx + dx / dist * reach; fy = hy + dy / dist * reach; dx = fx - hx; dy = fy - hy; dist = reach; }
    float ca = (L1 * L1 + dist * dist - L2 * L2) / (2 * L1 * dist);
    ca = std::max(-1.0f, std::min(1.0f, ca));
    float sa = std::sqrt(1 - ca * ca);
    float ux = dx / dist, uy = dy / dist, nx = -uy, ny = ux;
    float kx = hx + L1 * ux * ca - bend * L1 * sa * nx;
    float ky = hy + L1 * uy * ca - bend * L1 * sa * ny;
    k.line(hx, hy, kx, ky, col, r0);
    k.line(kx, ky, fx, fy, col, r1);
}

void hoof(Kit& k, float fx, float fy, Color col, float len = 1) {
    k.line(fx - 0.2f, fy, fx + len, fy, col, 1.0f);
}

void eye(Kit& k, const Mo& m, float x, float y, int size, Color glow) {
    switch (m.eyes) {
        case E_SHUT:
            k.block(x, y + size - 1, size + 1, 1, INK);
            break;
        case E_RED:
            k.block(x, y, size, size, rgb(255, 60, 40));
            k.block(x + size - 1, y, 1, 1, rgb(255, 230, 160));
            k.block(x + size, y - 1, 1, 1, rgb(255, 120, 60));   // a glint
            break;
        case E_X:
            k.dot(x - 1, y - 1, INK); k.dot(x + 1, y - 1, INK); k.dot(x, y, INK);
            k.dot(x - 1, y + 1, INK); k.dot(x + 1, y + 1, INK);
            break;
        case E_GLOW:
            k.block(x - 1, y - 1, size + 2, size + 2, glow);
            k.block(x, y, size, size, rgb(255, 255, 235));
            break;
        default:
            k.block(x, y, size, size, INK);
            k.dot(x, y, rgb(250, 250, 240));
            break;
    }
}

struct Feet {
    float dx[4] = {0, 0, 0, 0}, lift[4] = {0, 0, 0, 0};
};

// Foot offsets for the four legs (NH, NF, FH, FF) from gait or pose.
Feet feetFor(int animal, const Mo& m, float legLen) {
    Feet ft;
    const Gait& g = GAITS[animal - ZODIAC_HORSE];
    for (int i = 0; i < 4; ++i) {
        bool front = (i & 1) != 0;
        if (m.gait >= 0) {
            Foot f = gaitFoot(m.gait + g.offs[i], g.stride, g.lift, g.stance);
            ft.dx[i] = f.dx; ft.lift[i] = f.lift;
        } else {
            ft.dx[i] = front ? 0.5f : -0.5f;
        }
        if (front) {
            ft.dx[i] += m.reachF + m.liftF * legLen * 0.3f;
            ft.lift[i] += m.liftF * legLen * 0.55f * (i == 1 ? 1.0f : 0.8f);
        } else {
            ft.dx[i] -= m.reachH + m.kickH * legLen * 0.9f;
            ft.lift[i] += m.liftH * legLen * 0.5f + m.kickH * legLen * 0.55f;
        }
        if (m.stiff > 0) {   // keeled over: legs stick straight out, splayed
            ft.dx[i] = (front ? 2.5f : -2.5f) * m.stiff + (i < 2 ? 1.0f : -1.0f);
            ft.lift[i] = 0;
        }
    }
    // Far legs step a touch behind so both pairs read.
    return ft;
}

// A stretched trail of the body behind a fast move: the smear frame.
void smearTrail(Kit& k, float cx, float cy, float rx, float ry, const Mo& m, Color col) {
    if (!(m.fx & FX_SMEAR)) return;
    float sl = std::hypot(m.smearX, m.smearY);
    if (sl < 0.1f) return;
    for (int i = 1; i <= 3; ++i) {
        float t = i / 3.0f;
        k.ellipse(cx + m.smearX * t * 0.9f, cy + m.smearY * t * 0.9f, rx * (1 - 0.25f * t), ry * (1 - 0.45f * t),
                  col);
    }
}

void impactStar(Kit& k, float x, float y) {
    const Color hot = rgb(255, 244, 170), edge = rgb(255, 170, 60);
    k.tri(x - 3, y, x + 3, y - 1, x + 3, y + 1, edge);
    k.tri(x, y - 3, x - 1, y + 3, x + 1, y + 3, edge);
    k.tri(x - 2, y - 2, x + 2, y + 1, x + 1, y + 2, hot);
    k.ellipse(x, y, 1.3f, 1.3f, hot);
}

void dust(Kit& k, float x, float y, float s) {
    const Color dc = rgb(206, 190, 160);
    k.ellipse(x, y - 1, 1.6f * s, 1.2f * s, dc);
    k.ellipse(x + 2.2f * s, y - 1.8f * s, 1.2f * s, 1.0f * s, shade(dc, 108));
}

// -----------------------------------------------------------------------------
// The six animals. Standing coordinates, facing right, feet on GROUND_Y.
// -----------------------------------------------------------------------------
const Color AURA[6] = {rgb(240, 150, 70), rgb(255, 240, 180), rgb(240, 180, 90),
                       rgb(255, 90, 60),  rgb(255, 200, 110), rgb(255, 150, 190)};

void paintHorse(Kit& k, const Mo& m, const Sec& s) {
    const Color coat = rgb(170, 100, 50), dark = shade(coat, 72), mane = rgb(58, 34, 26);
    const Color hoofC = rgb(40, 32, 30), blaze = rgb(246, 240, 230), sock = rgb(236, 226, 210);
    const float HY = 27, HF = 29, HR = 13, L1 = 8.3f, L2 = 9.6f;
    const float bx = 21, by = 25;
    k.xform(m.pivX < 0 ? bx : m.pivX, m.pivY, m.tilt, m.sx, m.sy, m.x, m.y);
    Feet ft = feetFor(ZODIAC_HORSE, m, L1 + L2);
    k.lx = 0; k.ly = m.sink;
    smearTrail(k, bx, by, 11, 6, m, coat);
    // Tail: a long hank of hair, swinging a frame late.
    const float tl[] = {10, 22, 6 + s.dx * 0.3f, 27 + s.dy * 0.3f, 4 + s.dx + s.sway * 0.5f, 33 + s.dy,
                        4 + s.dx * 1.3f + s.sway, 38 + s.dy * 1.2f};
    k.tube(tl, 4, 2.0f, 1.0f, mane);
    k.lx = 0; k.ly = 0;
    // Far legs.
    leg(k, HR - 1, HY + m.sink, HR - 1 + ft.dx[2], GROUND_Y - 1 - ft.lift[2], L1, L2, -1, 1.8f, 1.0f, dark);
    hoof(k, HR - 1 + ft.dx[2], GROUND_Y - ft.lift[2], shade(hoofC, 90));
    leg(k, HF - 1, HY + m.sink, HF - 1 + ft.dx[3], GROUND_Y - 1 - ft.lift[3], L1, L2, 1, 1.6f, 1.0f, dark);
    hoof(k, HF - 1 + ft.dx[3], GROUND_Y - ft.lift[3], shade(hoofC, 90));
    // Body.
    k.ly = m.sink;
    k.ellipse(bx, by, 12, 6.5f, coat);
    k.ellipse(27, 24, 5, 5.5f, coat);   // chest
    k.ellipse(12, 24, 5, 5.5f, coat);   // rump
    // Neck and head.
    k.lx = m.headX * 0.5f; k.ly = m.sink + m.headY * 0.5f;
    k.line(27, 23, 33, 13, coat, 3.2f);
    k.lx = m.headX; k.ly = m.sink + m.headY;
    const float head[] = {33, 12, 38, 14, 42, 17.5f};
    k.tube(head, 3, 2.8f, 2.2f, coat);
    k.ellipse(42.5f, 18, 2.6f, 2.4f, coat);
    k.line(36, 11.5f, 41, 15.5f, blaze, 0.6f);
    k.dot(44, 17, INK);   // nostril
    // Ears flick a frame late.
    k.tri(31.5f, 10, 34, 10, 32.5f + s.dx * 0.4f, 5 + s.dy * 0.4f, coat);
    eye(k, m, 35, 12, 2, AURA[0]);
    if (m.mouth) k.block(40, 20, m.mouth == 2 ? 4 : 3, m.mouth == 2 ? 2 : 1, INK);
    // Mane along the crest, trailing.
    k.lx = m.headX * 0.5f + s.dx * 0.5f; k.ly = m.sink + m.headY * 0.5f + s.dy * 0.5f;
    k.line(25, 20, 31, 9, mane, 1.5f);
    k.line(23, 22, 27, 17, mane, 1.2f);
    k.tri(31, 8, 33, 9, 34 + s.dx * 0.3f, 7, mane);   // forelock
    // Near legs.
    k.lx = 0; k.ly = 0;
    leg(k, HR + 1, HY + 1 + m.sink, HR + 1 + ft.dx[0], GROUND_Y - 1 - ft.lift[0], L1, L2, -1, 2.0f, 1.1f, coat);
    k.line(HR + 1 + ft.dx[0], GROUND_Y - 2 - ft.lift[0], HR + 1 + ft.dx[0], GROUND_Y - 1 - ft.lift[0], sock, 1.0f);
    hoof(k, HR + 1 + ft.dx[0], GROUND_Y - ft.lift[0], hoofC);
    leg(k, HF + 1, HY + 1 + m.sink, HF + 1 + ft.dx[1], GROUND_Y - 1 - ft.lift[1], L1, L2, 1, 1.8f, 1.1f, coat);
    hoof(k, HF + 1 + ft.dx[1], GROUND_Y - ft.lift[1], hoofC);
    if (m.fx & FX_IMPACT) impactStar(k, HF + 1 + ft.dx[1] + 4, GROUND_Y - 4);
    if (m.fx & FX_DUST) { dust(k, HF + ft.dx[1] + 5, GROUND_Y, 1); dust(k, HF + ft.dx[1] - 4, GROUND_Y, 0.8f); }
}

void paintGoat(Kit& k, const Mo& m, const Sec& s) {
    const Color coat = rgb(226, 218, 190), dark = shade(coat, 76), horn = rgb(128, 116, 104);
    const Color beard = rgb(176, 166, 140), hoofC = rgb(70, 60, 56), grey = rgb(170, 166, 160);
    const float HY = 33, HF = 26, HR = 12, L1 = 5.5f, L2 = 6.7f;
    const float bx = 19, by = 30;
    k.xform(m.pivX < 0 ? bx : m.pivX, m.pivY, m.tilt, m.sx, m.sy, m.x, m.y);
    Feet ft = feetFor(ZODIAC_GOAT, m, L1 + L2);
    k.lx = 0; k.ly = m.sink;
    smearTrail(k, bx, by, 10.5f, 6.5f, m, coat);
    // Short tail flicking up.
    k.tri(9, 27, 12, 26, 7 + s.dx * 0.5f, 21 + s.dy * 0.5f - s.sway * 0.6f, coat);
    k.lx = 0; k.ly = 0;
    leg(k, HR - 1, HY + m.sink, HR - 1 + ft.dx[2], GROUND_Y - 1 - ft.lift[2], L1, L2, -1, 1.4f, 0.9f, dark);
    hoof(k, HR - 1 + ft.dx[2], GROUND_Y - ft.lift[2], shade(hoofC, 90));
    leg(k, HF - 1, HY + m.sink, HF - 1 + ft.dx[3], GROUND_Y - 1 - ft.lift[3], L1, L2, 1, 1.3f, 0.9f, dark);
    hoof(k, HF - 1 + ft.dx[3], GROUND_Y - ft.lift[3], shade(hoofC, 90));
    k.ly = m.sink;
    k.ellipse(bx, by, 10.5f, 6.5f, coat);
    k.ellipse(19, 26, 7, 2.5f, mixc(coat, grey, 35));   // grey saddle
    k.lx = m.headX * 0.5f; k.ly = m.sink + m.headY * 0.5f;
    k.line(25, 28, 30, 21, coat, 2.6f);
    k.lx = m.headX; k.ly = m.sink + m.headY;
    k.ellipse(32.5f, 20, 4.5f, 4, coat);
    k.ellipse(36.5f, 22.5f, 3, 2.5f, coat);
    // Beard, swinging a frame late.
    k.tri(33.5f, 24, 37.5f, 24, 34.5f + s.dx * 0.6f, 31 + s.dy * 0.6f, beard);
    // Ridged horns curving back.
    const float h[] = {32, 17, 30, 12, 26, 10, 23, 13, 23, 16};
    k.tube(h, 5, 1.6f, 0.8f, horn);
    for (int i = 0; i < 3; ++i) k.dot(29 - i * 2.5f, 11 + (i == 2 ? 1.0f : 0.0f), shade(horn, 70));
    k.ellipse(28 + s.dx * 0.3f, 21 + s.dy * 0.3f, 2.5f, 1.2f, dark);   // ear
    eye(k, m, 33, 19, 2, AURA[1]);
    k.dot(38.5f, 21.5f, INK);
    if (m.mouth) k.block(36, 24, m.mouth == 2 ? 3 : 2, 1, INK);
    k.lx = 0; k.ly = 0;
    leg(k, HR + 1, HY + 1 + m.sink, HR + 1 + ft.dx[0], GROUND_Y - 1 - ft.lift[0], L1, L2, -1, 1.5f, 1.0f, coat);
    hoof(k, HR + 1 + ft.dx[0], GROUND_Y - ft.lift[0], hoofC);
    leg(k, HF + 1, HY + 1 + m.sink, HF + 1 + ft.dx[1], GROUND_Y - 1 - ft.lift[1], L1, L2, 1, 1.4f, 1.0f, coat);
    hoof(k, HF + 1 + ft.dx[1], GROUND_Y - ft.lift[1], hoofC);
    if (m.fx & FX_IMPACT) { k.lx = m.headX; k.ly = m.sink + m.headY; impactStar(k, 40, 15); }
}

// Monkey: the throwing arm's hand, by pose index (windup 0-2, attack 3-6, power 7-8).
void monkeyHand(float pose, float& hx, float& hy, bool& peach) {
    static const float P[9][2] = {
        {22, 20}, {17, 12}, {15, 9},    // windup: arm drawn back over the head
        {36, 9},  {42, 22}, {34, 35}, {31, 41},   // attack: whip over, release, follow through
        {30, 6},  {32, 4},              // power: fist raised
    };
    int i = static_cast<int>(pose);
    i = std::max(0, std::min(8, i));
    hx = P[i][0]; hy = P[i][1];
    peach = i <= 3;
}

void paintMonkey(Kit& k, const Mo& m, const Sec& s) {
    const Color fur = rgb(150, 94, 52), dark = shade(fur, 72), face = rgb(236, 192, 150);
    const Color peachC = rgb(250, 150, 110), leafC = rgb(90, 160, 70);
    const float bx = 21, by = 31;
    k.xform(m.pivX < 0 ? bx : m.pivX, m.pivY, m.tilt, m.sx, m.sy, m.x, m.y);
    Feet ft = feetFor(ZODIAC_MONKEY, m, 11);
    // Feet (index 0/2) and knuckles (1/3).
    const float HIPX = 18, HIPY = 36, SHX = 25, SHY = 25;
    k.lx = 0; k.ly = m.sink;
    // Long curling tail, a frame late.
    const float tl[] = {15, 37, 9, 37, 5 + s.dx * 0.4f, 32 + s.dy * 0.4f, 5 + s.dx * 0.8f - s.sway * 0.3f, 25 + s.dy,
                        9 + s.dx - s.sway * 0.5f, 22 + s.dy * 1.1f, 11.5f + s.dx - s.sway * 0.5f, 25 + s.dy * 1.1f};
    k.tube(tl, 6, 1.4f, 1.0f, fur);
    k.lx = 0; k.ly = 0;
    // Far arm and far leg.
    leg(k, SHX - 1, SHY + m.sink, SHX + 3 + ft.dx[3], GROUND_Y - 1 - ft.lift[3], 9, 10.5f, -1, 1.4f, 1.3f, dark);
    k.ellipse(SHX + 3.5f + ft.dx[3], GROUND_Y - 0.5f - ft.lift[3], 1.6f, 1.2f, shade(face, 80));
    leg(k, HIPX - 1, HIPY + m.sink, HIPX + 1 + ft.dx[2], GROUND_Y - 1 - ft.lift[2], 5.5f, 5.5f, 1, 1.6f, 1.4f, dark);
    k.line(HIPX + ft.dx[2], GROUND_Y - ft.lift[2], HIPX + 3 + ft.dx[2], GROUND_Y - ft.lift[2], dark, 0.9f);
    // Body, leaning forward.
    k.ly = m.sink;
    k.ellipse(bx, by, 6.5f, 8.5f, fur, 0.45f);
    k.ellipse(23, 33, 3.2f, 5, face, 0.45f);
    k.lx = m.headX; k.ly = m.sink + m.headY;
    k.ellipse(27, 20, 6, 5.5f, fur);
    k.ellipse(22.5f + s.dx * 0.3f, 20 + s.dy * 0.3f, 2.3f, 2.8f, face);   // ear
    k.ellipse(29.5f, 21, 4, 4, face);
    k.ellipse(32.5f, 23.5f, 2.5f, 2, face);
    k.line(25, 16, 31, 16.5f, dark, 0.7f);   // brow
    eye(k, m, 30, 19, 2, AURA[2]);
    k.dot(33.5f, 23, INK);
    if (m.mouth) { k.block(30, 25, m.mouth == 2 ? 4 : 3, m.mouth == 2 ? 2 : 1, INK); k.dot(31, 25, rgb(255, 255, 240)); }
    // Near leg.
    k.lx = 0; k.ly = 0;
    leg(k, HIPX + 1, HIPY + 1 + m.sink, HIPX + 3 + ft.dx[0], GROUND_Y - 1 - ft.lift[0], 5.5f, 5.5f, 1, 1.7f, 1.4f, fur);
    k.line(HIPX + 2 + ft.dx[0], GROUND_Y - ft.lift[0], HIPX + 5 + ft.dx[0], GROUND_Y - ft.lift[0], fur, 0.9f);
    // Near arm: knuckles on the ground, or the throw.
    if (m.hand >= 0) {
        float hx, hy;
        bool peach;
        monkeyHand(m.hand, hx, hy, peach);
        if (m.fx & FX_SMEAR) {   // the arm whips over: a fan of fur behind the hand
            const float arc[] = {16, 9, 22, 4, 30, 4, hx, hy};
            k.ly = m.sink;
            k.tube(arc, 4, 0.9f, 2.0f, shade(fur, 110));
            k.ly = 0;
        }
        leg(k, SHX + 1, SHY + 1 + m.sink, hx, hy + m.sink, 8, 8.5f, -1, 1.6f, 1.4f, fur);
        k.ellipse(hx, hy + m.sink, 1.8f, 1.8f, face);
        if (peach) {
            k.ellipse(hx + 1, hy - 1.5f + m.sink, 2.2f, 2.2f, peachC);
            k.dot(hx + 1, hy - 4 + m.sink, leafC);
        }
        if (static_cast<int>(m.hand) == 4) {   // released: the peach-stone flies
            k.ellipse(46, 18 + m.sink, 2.2f, 2.2f, peachC);
            k.dot(46, 15.5f + m.sink, leafC);
        }
    } else {
        leg(k, SHX + 1, SHY + 1 + m.sink, SHX + 6 + ft.dx[1], GROUND_Y - 1 - ft.lift[1], 9, 10.5f, -1, 1.6f, 1.4f, fur);
        k.ellipse(SHX + 6.5f + ft.dx[1], GROUND_Y - 0.5f - ft.lift[1], 1.8f, 1.3f, face);
    }
}

// Rooster wing, by pose index: -1 folded; windup 0-2; attack 3-6; power 7-8.
float roosterWing(float hand) {
    static const float A[9] = {0.3f, 0.7f, 1.0f, 1.25f, 0.6f, 0.2f, 0.0f, 0.9f, 1.3f};
    if (hand < 0) return 0;
    return A[std::max(0, std::min(8, static_cast<int>(hand)))];
}

void paintRooster(Kit& k, const Mo& m, const Sec& s) {
    const Color body = rgb(206, 72, 40), hackle = rgb(240, 172, 58), wing = rgb(150, 52, 32);
    const Color tailA = rgb(30, 76, 66), tailB = rgb(46, 112, 88), comb = rgb(232, 36, 44);
    const Color beak = rgb(246, 196, 60), legs = rgb(232, 178, 56);
    const float bx = 22, by = 31;
    k.xform(m.pivX < 0 ? bx : m.pivX, m.pivY, m.tilt, m.sx, m.sy, m.x, m.y);
    Feet ft = feetFor(ZODIAC_ROOSTER, m, 11);
    k.lx = 0; k.ly = m.sink;
    smearTrail(k, bx, by, 9, 7.5f, m, body);
    // Sickle tail feathers, arching, a frame late.
    float tx = s.dx - s.sway * 0.4f, ty = s.dy;
    const float f1[] = {16, 29, 10, 20, 9 + tx * 0.6f, 12 + ty * 0.6f, 12 + tx, 8 + ty};
    const float f2[] = {15, 31, 7, 25, 4 + tx * 0.6f, 17 + ty * 0.6f, 5 + tx, 12 + ty};
    const float f3[] = {15, 33, 7, 31, 3 + tx * 0.7f, 25 + ty * 0.7f};
    k.tube(f2, 4, 1.6f, 1.0f, tailA);
    k.tube(f3, 3, 1.6f, 1.0f, tailB);
    k.tube(f1, 4, 1.8f, 1.0f, tailB);
    // Legs (scaled feet: two legs, index 0 near, 1 far).
    k.lx = 0; k.ly = 0;
    for (int i = 1; i >= 0; --i) {
        float hx = i == 0 ? 23.0f : 21.0f;
        float fx = hx + ft.dx[i] * 0.9f, fy = GROUND_Y - 1 - ft.lift[i];
        Color lc = i == 0 ? legs : shade(legs, 80);
        leg(k, hx, 35 + m.sink, fx, fy, 4.5f, 7, -1, 1.2f, 0.7f, lc);
        k.line(fx - 2, fy + 1, fx + 3, fy + 1, lc, 0.6f);   // toes
        k.dot(fx + 3, fy + 1, lc);
    }
    k.ly = m.sink;
    k.ellipse(bx, by, 9, 7.5f, body);
    // Wing: folded on the side, or raised/spread.
    float wa = roosterWing(m.hand);
    k.ellipse(21 - wa * 2, 30 - wa * 4, 6.5f + wa * 1.5f, 4.5f, wing, -wa * 0.9f);
    k.line(16 - wa * 3, 32 - wa * 7, 25, 34 - wa * 2, shade(wing, 80), 0.5f);
    // Neck hackle and head.
    k.lx = m.headX * 0.5f; k.ly = m.sink + m.headY * 0.5f;
    k.ellipse(29, 24, 4.5f, 6.5f, hackle);
    k.lx = m.headX; k.ly = m.sink + m.headY;
    k.ellipse(31, 17, 3.8f, 3.8f, body);
    // Comb (a frame late) and beak, wattle swinging.
    float cx = s.dx * 0.4f, cy = s.dy * 0.4f;
    k.ellipse(28.5f + cx, 13 + cy, 1.8f, 2.0f, comb);
    k.ellipse(31 + cx * 0.7f, 12 + cy * 0.7f, 1.8f, 2.2f, comb);
    k.ellipse(33.5f + cx * 0.4f, 13 + cy * 0.4f, 1.6f, 1.8f, comb);
    if (m.mouth) {
        k.tri(34, 16, 39, 15, 34, 17.5f, beak);
        k.tri(34, 18.5f, 38, 20, 34, 19.5f, beak);
    } else {
        k.tri(34, 16, 38.5f, 18, 34, 19.5f, beak);
    }
    k.ellipse(33.5f + s.dx * 0.5f, 21.5f + s.dy * 0.5f, 1.3f, 2.0f, comb);
    eye(k, m, 31, 16, 2, AURA[3]);
    if (m.fx & FX_IMPACT) impactStar(k, 42, 19);
    k.lx = 0; k.ly = 0;
    if (m.fx & FX_DUST) { dust(k, 16, GROUND_Y, 1); dust(k, 29, GROUND_Y, 0.8f); }
}

void paintDog(Kit& k, const Mo& m, const Sec& s) {
    const Color fur = rgb(210, 158, 88), dark = shade(fur, 74), ear = rgb(118, 70, 38);
    const Color collar = rgb(200, 40, 48), cream = rgb(240, 214, 170);
    const float HY = 32, HF = 28, HR = 13, L1 = 6.1f, L2 = 7.0f;
    const float bx = 20, by = 30;
    k.xform(m.pivX < 0 ? bx : m.pivX, m.pivY, m.tilt, m.sx, m.sy, m.x, m.y);
    Feet ft = feetFor(ZODIAC_DOG, m, L1 + L2);
    k.lx = 0; k.ly = m.sink;
    smearTrail(k, bx, by, 11, 6, m, fur);
    // Tail: up and wagging, a frame late.
    const float tl[] = {10, 27, 7 + s.dx * 0.4f - s.sway * 0.4f, 22 + s.dy * 0.4f,
                        8 + s.dx - s.sway, 17 + s.dy + std::fabs(s.sway) * 0.3f};
    k.tube(tl, 3, 1.5f, 1.0f, fur);
    k.lx = 0; k.ly = 0;
    leg(k, HR - 1, HY + m.sink, HR - 1 + ft.dx[2], GROUND_Y - 1 - ft.lift[2], L1, L2, -1, 1.7f, 1.1f, dark);
    k.line(HR - 1 + ft.dx[2], GROUND_Y - ft.lift[2], HR + 1 + ft.dx[2], GROUND_Y - ft.lift[2], dark, 0.9f);
    leg(k, HF - 1, HY + m.sink, HF - 1 + ft.dx[3], GROUND_Y - 1 - ft.lift[3], L1, L2, 1, 1.6f, 1.1f, dark);
    k.line(HF - 1 + ft.dx[3], GROUND_Y - ft.lift[3], HF + 1 + ft.dx[3], GROUND_Y - ft.lift[3], dark, 0.9f);
    k.ly = m.sink;
    k.ellipse(bx, by, 11, 6, fur);
    k.ellipse(21, 34, 8, 2, cream);
    k.lx = m.headX; k.ly = m.sink + m.headY;
    k.ellipse(32, 23, 5.5f, 5, fur);
    k.ellipse(37.5f, 26, 4.5f, 2.8f, fur);
    k.ellipse(36.5f, 27.5f, 3.5f, 1.5f, cream);
    k.ellipse(41.5f, 24.8f, 1.3f, 1.3f, INK);   // nose
    k.line(29, 26, 31, 31, collar, 1.4f);
    k.dot(30, 31, rgb(250, 210, 70));            // tag
    eye(k, m, 33, 21, 2, AURA[4]);
    if (m.mouth == 2) {          // jaws wide for the bite
        k.tri(34, 28, 43, 27, 43, 31, INK);
        k.dot(41, 28, rgb(255, 255, 240)); k.dot(41, 30, rgb(255, 255, 240));
    } else if (m.mouth == 1) {   // teeth bared
        k.block(36, 28, 6, 2, INK);
        k.dot(37, 28, rgb(255, 255, 240)); k.dot(40, 28, rgb(255, 255, 240));
    } else if (m.eyes == E_OPEN) {
        k.block(37, 29, 2, 2, rgb(236, 110, 120));   // tongue out
    }
    // Floppy ear, flapping a frame late.
    k.ellipse(29.5f + s.dx * 0.6f, 25 + s.dy * 0.6f, 2.6f, 5, ear, -s.dx * 0.12f);
    if (m.fx & FX_IMPACT) impactStar(k, 44, 24);
    k.lx = 0; k.ly = 0;
    leg(k, HR + 1, HY + 1 + m.sink, HR + 1 + ft.dx[0], GROUND_Y - 1 - ft.lift[0], L1, L2, -1, 1.8f, 1.2f, fur);
    k.line(HR + 1 + ft.dx[0], GROUND_Y - ft.lift[0], HR + 3 + ft.dx[0], GROUND_Y - ft.lift[0], fur, 1.0f);
    leg(k, HF + 1, HY + 1 + m.sink, HF + 1 + ft.dx[1], GROUND_Y - 1 - ft.lift[1], L1, L2, 1, 1.7f, 1.2f, fur);
    k.line(HF + 1 + ft.dx[1], GROUND_Y - ft.lift[1], HF + 3 + ft.dx[1], GROUND_Y - ft.lift[1], fur, 1.0f);
}

void paintPig(Kit& k, const Mo& m, const Sec& s) {
    const Color skin = rgb(244, 168, 176), dark = shade(skin, 80), snout = rgb(252, 196, 200);
    const Color hoofC = rgb(150, 90, 96);
    const float HY = 39, HF = 29, HR = 14, L1 = 2.9f, L2 = 3.5f;
    const float bx = 21, by = 33;
    k.xform(m.pivX < 0 ? bx : m.pivX, m.pivY, m.tilt, m.sx, m.sy, m.x, m.y);
    Feet ft = feetFor(ZODIAC_PIG, m, L1 + L2);
    k.lx = 0; k.ly = m.sink;
    smearTrail(k, bx, by, 13, 9, m, skin);
    // Curly tail, bouncing a frame late.
    float tx = s.dx * 0.6f - s.sway * 0.4f, ty = s.dy * 0.6f;
    k.line(9, 30, 7 + tx * 0.5f, 28 + ty * 0.5f, dark, 0.8f);
    k.ellipse(6 + tx, 26 + ty, 2.2f, 2.2f, dark);
    k.ellipse(6 + tx, 26 + ty, 1.0f, 1.0f, CLEAR);
    k.lx = 0; k.ly = 0;
    leg(k, HR - 1, HY + m.sink, HR - 1 + ft.dx[2], GROUND_Y - 1 - ft.lift[2], L1, L2, -1, 1.7f, 1.4f, dark);
    hoof(k, HR - 1 + ft.dx[2], GROUND_Y - ft.lift[2], shade(hoofC, 90));
    leg(k, HF - 1, HY + m.sink, HF - 1 + ft.dx[3], GROUND_Y - 1 - ft.lift[3], L1, L2, 1, 1.7f, 1.4f, dark);
    hoof(k, HF - 1 + ft.dx[3], GROUND_Y - ft.lift[3], shade(hoofC, 90));
    k.ly = m.sink;
    k.ellipse(bx, by, 13, 9, skin);
    k.ellipse(22, 38, 9, 3, shade(skin, 108));   // belly
    k.lx = m.headX; k.ly = m.sink + m.headY;
    k.ellipse(34, 30, 6.5f, 6, skin);
    k.ellipse(41.5f, 31, 2.6f, 3.4f, shade(skin, 88));
    k.ellipse(41.8f, 31, 1.6f, 2.6f, snout);
    k.dot(42, 30, rgb(150, 70, 84)); k.dot(42, 32, rgb(150, 70, 84));
    eye(k, m, 36, 27, 2, AURA[5]);
    if (m.mouth) k.block(37, 35, m.mouth == 2 ? 4 : 3, m.mouth == 2 ? 2 : 1, INK);
    // Ear flopping forward, a frame late.
    k.tri(32, 24, 37 + s.dx * 0.4f, 23 + s.dy * 0.5f, 36 + s.dx * 0.5f, 28 + s.dy * 0.6f, dark);
    k.lx = 0; k.ly = 0;
    leg(k, HR + 1, HY + 1 + m.sink, HR + 1 + ft.dx[0], GROUND_Y - 1 - ft.lift[0], L1, L2, -1, 1.8f, 1.5f, skin);
    hoof(k, HR + 1 + ft.dx[0], GROUND_Y - ft.lift[0], hoofC);
    leg(k, HF + 1, HY + 1 + m.sink, HF + 1 + ft.dx[1], GROUND_Y - 1 - ft.lift[1], L1, L2, 1, 1.8f, 1.5f, skin);
    hoof(k, HF + 1 + ft.dx[1], GROUND_Y - ft.lift[1], hoofC);
    if (m.fx & FX_SHOCK) {   // the ground shakes: dust thrown out both sides
        k.xform(0, 0, 0, 1, 1, 0, 0);
        dust(k, 4, GROUND_Y, 1.2f); dust(k, 40, GROUND_Y, 1.2f);
        dust(k, 1, GROUND_Y - 3, 0.7f); dust(k, 44, GROUND_Y - 3, 0.7f);
    }
}

using Painter = void (*)(Kit&, const Mo&, const Sec&);
const Painter PAINTERS[6] = {paintHorse, paintGoat, paintMonkey, paintRooster, paintDog, paintPig};

} // namespace

bool paintZodiacFrameB(zpaint::Pix& out, int animal, int clip, int frame) {
    if (animal < ZODIAC_HORSE || animal > ZODIAC_PIG) return false;
    if (clip < 0 || clip >= ZC_COUNT || frame < 0 || frame >= zodiacClipFrames(clip)) return false;
    Mo m = motion(animal, clip, frame);
    Sec s = secondary(animal, clip, frame, m);
    Kit k;
    PAINTERS[animal - ZODIAC_HORSE](k, m, s);
    // Keeled over: drop the picture so it lies on the ground.
    int shift = 0;
    if (m.settle) {
        int lowest = -1;
        for (int y = H - 1; y >= 0 && lowest < 0; --y)
            for (int x = 0; x < W; ++x)
                if (k.solid(x, y)) { lowest = y; break; }
        if (lowest >= 0) shift = GROUND - lowest;
    }
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const Color c = k.px[y * W + x];
            if (c.a != 0) out.put(x, y + shift, c);
        }
    out.ox = 0; out.oy = 0;
    return true;
}

} // namespace cv
