// zodiac_sprites.cpp — see zodiac_sprites.h. Twelve animals, painted by code.
//
// Every animal is drawn from fixed shapes in "standing" coordinates; the pose
// only moves the parts (Pose below): the body sinks for a crouch, the legs
// swing for a walk, the whole animal shifts for a lunge or a recoil, the legs
// fold away when it lies defeated. Nothing is random, so the art is the same
// on every platform and every run.
#include "zodiac_sprites.h"
#include "zodiac_paint.h"

#include <algorithm>
#include <cmath>

namespace cv {

namespace {

using namespace zpaint;

const int W = ZODIAC_W, H = ZODIAC_H;

// What a pose does to the parts of an animal.
enum Eyes { EYES_OPEN, EYES_SHUT, EYES_RED, EYES_X, EYES_GLOW };
// Single key poses (the first version of this file); clips are built on them.
enum KeyPose { ZPOSE_IDLE0, ZPOSE_IDLE1, ZPOSE_WALK0, ZPOSE_WALK1, ZPOSE_WINDUP,
               ZPOSE_ATTACK, ZPOSE_HURT, ZPOSE_POWER, ZPOSE_DEFEATED };

struct Pose {
    int pose = 0;
    int clip = 0, frame = 0;
    float ox = 0;        // the whole animal, sideways (lunge, recoil)
    float sink = 0;      // the body, downwards (breath, crouch); legs stay planted
    int swing = 0;       // walk: near legs +swing, far legs -swing (front legs)
    bool lunge = false;  // front legs reach forward, hind legs push back
    bool lying = false;  // legs folded under, body on the ground
    int eyes = EYES_OPEN;
    bool mouth = false;  // open mouth / bared teeth
    float head = 0;      // head lowered (+) or raised (-)
    float tail = 0;      // tail sway
    Color glow;          // power eye colour
};

// A leg from the hip (standing coordinates) to the ground. near legs are drawn
// after the body, far legs before (and darker). front: which pair it belongs to.
void leg(Pix& c, const Pose& p, float hx, float hy, int w, Color col, Color foot, bool front, bool near) {
    if (p.lying) {   // folded: a stub tucked under the body, pointing forward
        float savedOy = c.oy;
        c.oy = 0;
        c.rect(hx - w / 2.0f, GROUND - 1, hx + 3, GROUND, col);
        c.oy = savedOy;
        return;
    }
    int dir = near ? 1 : -1;
    float fx = hx + (front ? p.swing * dir : -p.swing * dir);
    if (p.lunge) fx = hx + (front ? 5.0f : -4.0f);
    // Hip moves with the body; the foot stays on the ground.
    float savedOy = c.oy;
    float hipY = hy + c.oy;
    c.oy = 0;
    float knee = (hipY + GROUND) * 0.5f;
    c.line(hx, hipY, (hx + fx) * 0.5f + (front ? 0.5f : -0.5f), knee, col, w);
    c.line((hx + fx) * 0.5f + (front ? 0.5f : -0.5f), knee, fx, GROUND - 1, col, w);
    c.rect(fx - w / 2, GROUND - 1, fx - w / 2 + w - 1 + (front ? 1 : 0), GROUND, foot);
    c.oy = savedOy;
}

void eye(Pix& c, const Pose& p, float x, float y, int size = 2) {
    switch (p.eyes) {
        case EYES_SHUT:
            c.rect(x - 0.5f, y + size - 1, x + size - 0.5f, y + size - 1, INK);
            break;
        case EYES_RED:
            c.rect(x, y, x + size - 1, y + size - 1, rgb(255, 60, 40));
            c.set(x + size - 1, y, rgb(255, 220, 150));
            break;
        case EYES_X:
            c.set(x - 1, y - 1, INK); c.set(x + 1, y - 1, INK); c.set(x, y, INK);
            c.set(x - 1, y + 1, INK); c.set(x + 1, y + 1, INK);
            break;
        case EYES_GLOW:
            c.rect(x - 0.5f, y - 0.5f, x + size - 0.5f, y + size - 0.5f, p.glow);
            c.rect(x, y, x + size - 1, y + size - 1, rgb(255, 255, 235));
            break;
        default:
            c.rect(x, y, x + size - 1, y + size - 1, INK);
            c.set(x, y, rgb(250, 250, 240));   // a catch-light
            break;
    }
}

// =============================================================================
// The animals. Standing coordinates, facing right, feet on GROUND.
// =============================================================================

const Color ANIMAL_COLOR[ZODIAC_COUNT] = {
    rgb(150, 140, 146),   // Rat: grey
    rgb(122, 78, 48),     // Ox: brown
    rgb(236, 130, 36),    // Tiger: orange
    rgb(240, 238, 234),   // Rabbit: white
    rgb(46, 156, 96),     // Dragon: jade green
    rgb(164, 190, 56),    // Snake: lime
    rgb(170, 100, 50),    // Horse: chestnut
    rgb(226, 218, 190),   // Goat: cream
    rgb(150, 94, 52),     // Monkey: brown
    rgb(206, 72, 40),     // Rooster: red
    rgb(210, 158, 88),    // Dog: tan
    rgb(244, 168, 176),   // Pig: pink
};
const Color AURA_COLOR[ZODIAC_COUNT] = {
    rgb(200, 190, 210), rgb(220, 150, 80), rgb(255, 160, 50), rgb(230, 240, 255),
    rgb(90, 240, 140),  rgb(200, 240, 80), rgb(240, 150, 70), rgb(255, 240, 180),
    rgb(240, 180, 90),  rgb(255, 90, 60),  rgb(255, 200, 110), rgb(255, 150, 190),
};

// Lying down: how far the body sinks so its belly touches the ground.
float lieSink(float bellyY) { return GROUND - bellyY; }

void paintRat(Pix& c, Pose p) {
    const Color fur = ANIMAL_COLOR[ZODIAC_RAT], dark = shade(fur, 72), belly = rgb(214, 204, 206);
    const Color pink = rgb(236, 150, 160);
    if (p.lying) p.sink = lieSink(42);
    c.oy = p.sink;
    // Long bare tail.
    const float t[] = {13, 39, 7, 41, 3, 38 - p.tail, 2, 32 - p.tail};
    c.tube(t, 4, 1.0f, 0.6f, pink);
    leg(c, p, 15, 40, 2, dark, pink, false, false);
    leg(c, p, 28, 40, 2, dark, pink, true, false);
    c.ellipse(20, 37, 11, 6.5f, fur);
    c.ellipse(22, 40, 8, 3, belly);
    c.oy += p.head;
    c.ellipse(31, 34, 6, 5, fur);
    c.tri(33, 31, 33, 39, 43, 36.5f, fur);
    c.set(42, 36, pink); c.set(43, 36, pink);
    c.ellipse(29, 28, 3.8f, 3.8f, fur);
    c.ellipse(29.3f, 28.3f, 2.2f, 2.2f, pink);
    eye(c, p, 34, 33);
    if (p.mouth) { c.rect(37, 38, 40, 39, INK); c.set(39, 38, rgb(255, 250, 230)); c.set(39, 39, rgb(255, 250, 230)); }
    c.oy -= p.head;
    leg(c, p, 17, 41, 2, fur, pink, false, true);
    leg(c, p, 30, 41, 2, fur, pink, true, true);
}

void paintOx(Pix& c, Pose p) {
    const Color hide = ANIMAL_COLOR[ZODIAC_OX], dark = shade(hide, 70), muzzle = rgb(196, 160, 120);
    const Color horn = rgb(240, 230, 200), hoof = rgb(48, 38, 34);
    if (p.lying) p.sink = lieSink(39);
    c.oy = p.sink;
    const float tl[] = {8, 26, 6, 33 + p.tail * 0.5f, 6, 38};
    c.tube(tl, 3, 0.8f, 0.8f, dark);
    c.ellipse(6, 39, 1.6f, 2.2f, INK);
    leg(c, p, 11, 33, 4, dark, hoof, false, false);
    leg(c, p, 29, 33, 4, dark, hoof, true, false);
    c.ellipse(20, 29, 14, 9.5f, hide);
    c.ellipse(28, 23, 8, 6, hide);              // shoulder hump
    c.ellipse(20, 35, 10, 3, shade(hide, 88));
    c.oy += p.head;
    c.ellipse(38, 30, 6, 6.5f, hide);
    c.ellipse(41.5f, 35, 4.5f, 3.8f, muzzle);
    c.set(44, 34, INK); c.set(45, 34, INK);
    c.ellipse(44, 37.5f, 1.5f, 1.5f, rgb(236, 190, 70));   // nose ring
    c.set(44, 37, CLEAR); c.set(44, 38, CLEAR);
    // Horns: two great curves, out and up.
    const float h1[] = {34, 25, 30, 21, 30, 15};
    const float h2[] = {40, 25, 45, 21, 46, 15};
    c.tube(h1, 3, 1.6f, 0.7f, shade(horn, 85));
    c.tube(h2, 3, 1.8f, 0.7f, horn);
    c.ellipse(33, 27, 3, 1.5f, dark);   // ear
    eye(c, p, 38, 28);
    if (p.mouth) c.rect(39, 38, 43, 38, INK);
    c.oy -= p.head;
    leg(c, p, 14, 34, 4, hide, hoof, false, true);
    leg(c, p, 32, 34, 4, hide, hoof, true, true);
}

void paintTiger(Pix& c, Pose p) {
    const Color fur = ANIMAL_COLOR[ZODIAC_TIGER], stripe = rgb(40, 24, 20), white = rgb(250, 244, 232);
    const Color dark = shade(fur, 74);
    if (p.lying) p.sink = lieSink(38);
    c.oy = p.sink;
    const float tl[] = {9, 30, 4, 27, 3, 21 - p.tail, 6, 16 - p.tail};
    c.tube(tl, 4, 1.4f, 1.2f, fur);
    c.ellipse(6, 16 - p.tail, 1.6f, 1.6f, stripe);
    c.rect(2, 23 - p.tail, 5, 23 - p.tail, stripe);
    leg(c, p, 12, 35, 3, dark, dark, false, false);
    leg(c, p, 28, 35, 3, dark, dark, true, false);
    c.ellipse(20, 31, 13, 6.5f, fur);
    c.ellipse(21, 35.5f, 9, 2.5f, white);
    for (int k = 0; k < 6; ++k) {   // stripes over the back
        float x = 10 + k * 4.0f;
        c.line(x, 25.5f, x + 1, 31, stripe);
        c.line(x + 1, 25.5f, x + 1.5f, 29, stripe);
    }
    c.oy += p.head;
    c.ellipse(35, 27, 6.5f, 6, fur);
    c.ellipse(32, 21.5f, 2.2f, 2.2f, fur);
    c.set(32, 21, stripe);
    c.ellipse(39.5f, 30, 4, 3, white);
    c.set(43, 28, rgb(220, 110, 110)); c.set(43, 29, rgb(220, 110, 110));
    c.line(33, 23, 35, 24, stripe); c.line(31, 26, 32, 29, stripe); c.line(30, 28, 31, 31, stripe);
    eye(c, p, 37, 25);
    if (p.mouth) { c.rect(38, 32, 43, 33, INK); c.set(39, 32, white); c.set(42, 32, white); }
    c.oy -= p.head;
    leg(c, p, 15, 36, 3, fur, fur, false, true);
    leg(c, p, 31, 36, 3, fur, fur, true, true);
    if (!p.lying && !p.lunge) {   // a stripe on each near leg
        c.oy = 0;
        c.rect(15 - p.swing * 0.5f - 1, 41, 15 - p.swing * 0.5f, 41, stripe);
        c.rect(31 + p.swing * 0.5f - 1, 41, 31 + p.swing * 0.5f, 41, stripe);
    }
}

void paintRabbit(Pix& c, Pose p) {
    const Color fur = ANIMAL_COLOR[ZODIAC_RABBIT], shadow = rgb(206, 204, 212), pink = rgb(240, 160, 176);
    float hop = 0;
    if (p.pose == ZPOSE_WALK0) hop = -4;
    if (p.lying) p.sink = 4;
    c.oy = p.sink + hop;
    if (!p.lying) {   // big hind foot and front paws
        // On the ground the feet stay planted; mid-hop they trail under the body.
        float footY = hop < 0 ? 46.0f - p.sink : 45.0f - hop - p.sink;
        float footX = p.pose == ZPOSE_WALK0 ? -4.0f : p.lunge ? -2.0f : 0.0f;
        c.ellipse(21 + footX, footY, 6.5f, 1.8f, shadow);
        float pawX = 30 + (p.lunge ? 4.0f : p.pose == ZPOSE_WALK0 ? 4.0f : 0.0f);
        c.line(28.5f, 38, pawX, footY - 1, shadow, 3);   // front leg
        c.rect(pawX - 1, footY - 0.5f, pawX + 1.5f, footY + 0.5f, shadow);
    }
    c.ellipse(11, 35, 3.5f, 3.5f, rgb(255, 255, 255));   // cotton tail
    c.ellipse(20, 38, 9.5f, 7.5f, fur);                    // haunch
    c.ellipse(27, 35, 5.5f, 6.5f, fur);                    // chest
    c.oy += p.head;
    if (p.lying) {   // ears laid back along the body
        c.line(26, 24, 12, 26, shadow, 4);
        c.line(27, 25, 13, 28, fur, 4);
        c.line(26, 26, 15, 28, pink, 1);
    } else {
        float lean = (p.lunge ? 3.0f : 0.0f) + (p.pose == ZPOSE_IDLE1 ? -1.0f : 0.0f);
        c.line(28, 24, 24 - lean, 7, shadow, 4);
        c.line(31, 24, 30 - lean, 5, fur, 4);
        c.line(31, 21, 30 - lean, 8, pink, 1);
    }
    c.ellipse(31, 28, 6, 5.5f, fur);
    c.ellipse(35, 30, 3, 2.5f, fur);
    c.set(37, 28, pink); c.set(38, 28, pink);
    eye(c, p, 33, 26);
    if (p.mouth) { c.rect(35, 31, 37, 31, INK); c.rect(35, 32, 36, 33, rgb(255, 255, 255)); }
    c.oy -= p.head;
}

void paintDragon(Pix& c, Pose p) {
    const Color scale = ANIMAL_COLOR[ZODIAC_DRAGON], dark = shade(scale, 70), belly = rgb(240, 210, 100);
    const Color mane = rgb(222, 48, 40), gold = rgb(246, 204, 76);
    if (p.lying) p.sink = 8;
    c.oy = p.sink;
    // The serpentine body: a sine wave from tail (left) to neck (right).
    float phase = p.pose == ZPOSE_WALK0 ? 0.8f : p.pose == ZPOSE_WALK1 ? -0.8f : 0.0f;
    float amp = p.lying ? 2.0f : 5.0f;
    float pts[2 * 16];
    for (int i = 0; i < 16; ++i) {
        float x = 3 + i * 2.0f;
        pts[2 * i] = x;
        pts[2 * i + 1] = 33 + amp * std::sin(x * 0.28f + phase);
    }
    // Legs under the two low points.
    leg(c, p, 13, pts[2 * 5 + 1] + 2, 2, dark, gold, false, false);
    leg(c, p, 27, pts[2 * 12 + 1] + 2, 2, dark, gold, true, false);
    // Red spines along the back.
    for (int i = 1; i < 15; i += 2) {
        float x = pts[2 * i], y = pts[2 * i + 1];
        float r = 1.0f + 3.5f * i / 15.0f;
        c.tri(x - 1.5f, y - r + 1, x + 1.5f, y - r + 1, x - 1, y - r - 2.5f, mane);
    }
    c.tube(pts, 16, 1.2f, 4.5f, scale);
    for (int i = 2; i < 16; ++i) {   // the pale belly under the wave
        float r = 1.0f + 3.5f * i / 15.0f;
        c.ellipse(pts[2 * i], pts[2 * i + 1] + r * 0.6f, 1.2f, r * 0.45f, belly);
    }
    c.ellipse(3, pts[1] - 1, 2.5f, 2.0f, mane);   // tail tuft
    // Neck rising to the head.
    c.oy += p.head;
    const float neck[] = {33, pts[31], 36, 28, 37, 23};
    c.tube(neck, 3, 4.5f, 3.5f, scale);
    // Mane flowing back from the head.
    c.ellipse(32, 21, 3, 2.2f, mane);
    c.ellipse(29, 23, 2.5f, 1.8f, mane);
    c.ellipse(34, 25, 2.2f, 2.5f, mane);
    // Antler horns.
    c.line(36, 18, 32, 11, gold, 2);
    c.line(34, 14, 36, 10, gold, 1);
    c.line(39, 18, 37, 12, gold, 1);
    c.ellipse(39, 21, 5, 4, scale);
    c.ellipse(44, 23, 3.5f, 2.3f, scale);
    c.set(46, 22, INK);
    // Barbel whisker.
    c.line(45, 25, 47, 30, gold);
    eye(c, p, 40, 19);
    if (p.mouth) {
        c.rect(41, 25, 47, 26, rgb(150, 20, 30));
        c.set(42, 25, rgb(255, 255, 240)); c.set(45, 25, rgb(255, 255, 240));
    }
    c.oy -= p.head;
    leg(c, p, 15, pts[2 * 6 + 1] + 2, 2, scale, gold, false, true);
    leg(c, p, 29, pts[2 * 13 + 1] + 2, 2, scale, gold, true, true);
}

void paintSnake(Pix& c, Pose p) {
    const Color skin = ANIMAL_COLOR[ZODIAC_SNAKE], band = rgb(92, 112, 30), belly = rgb(236, 226, 150);
    const Color tongue = rgb(220, 40, 50);
    c.oy = 0;
    if (p.lying) {   // stretched out on the ground, belly up a little
        float pts[2 * 18];
        for (int i = 0; i < 18; ++i) {
            pts[2 * i] = 3 + i * 2.2f;
            pts[2 * i + 1] = 43 + 1.5f * std::sin(i * 0.9f);
        }
        c.tube(pts, 18, 0.8f, 2.6f, skin);
        for (int i = 2; i < 18; i += 3) c.line(pts[2 * i], pts[2 * i + 1] - 2, pts[2 * i], pts[2 * i + 1] + 1, band);
        c.ellipse(43, 43, 3.5f, 2.5f, skin);
        eye(c, p, 43, 42);
        return;
    }
    float wig = p.pose == ZPOSE_WALK0 ? 1.0f : p.pose == ZPOSE_WALK1 ? -1.0f : 0.0f;
    float squash = p.sink;   // crouch pulls the coils down
    // Three coils, stacked.
    c.ellipse(9, 44, 4, 1.5f, skin);   // tail tip poking out
    // Each coil sits on a dark crease so the stack reads as rings of body.
    struct Coil { float cx, cy, rx, ry; };
    const Coil coils[3] = {{22 + wig, 42, 14, 4}, {21 - wig, 37 + squash * 0.3f, 11, 3.5f},
                           {21 + wig, 33 + squash * 0.6f, 8, 3}};
    for (int i = 0; i < 3; ++i) {
        const Coil& k = coils[i];
        c.ellipse(k.cx, k.cy + 0.5f, k.rx, k.ry, band);
        c.ellipse(k.cx - 0.5f, k.cy - 0.3f, k.rx - 0.6f, k.ry - 0.8f, skin);
        for (float x = k.cx - k.rx + 3; x < k.cx + k.rx - 2; x += 4)   // diamond markings
            c.tri(x - 1.2f, k.cy - 0.5f, x + 1.2f, k.cy - 0.5f, x, k.cy - 2.0f, band),
            c.tri(x - 1.2f, k.cy - 0.5f, x + 1.2f, k.cy - 0.5f, x, k.cy + 1.0f, band);
    }
    c.ellipse(22 + wig, 45.3f, 12, 0.9f, belly);
    // The neck: an S rising from the top coil.
    float hx = 32, hy = 20;
    if (p.pose == ZPOSE_WINDUP) { hx = 28; hy = 24; }
    if (p.lunge) { hx = 40; hy = 27; }
    if (p.pose == ZPOSE_HURT) { hx = 29; hy = 19; }
    hy += p.head;
    const float neck[] = {24 + wig, 32 + squash * 0.6f, 29 - wig * 0.5f, 29, (hx - 6 + 27) * 0.5f, (hy + 29) * 0.5f, hx - 3, hy + 1};
    c.tube(neck, 4, 3.0f, 2.2f, skin);
    c.line(neck[2] - 1, neck[3] + 1, neck[6] - 1, neck[7] + 2, belly, 2);
    c.ellipse(hx, hy, 5, 3.2f, skin);
    c.tri(hx + 3, hy - 2.5f, hx + 3, hy + 2.5f, hx + 7, hy + 0.5f, skin);
    c.line(hx - 3, hy - 2, hx + 2, hy - 2, band);
    eye(c, p, hx + 1, hy - 1);
    bool flick = p.pose == ZPOSE_IDLE1 || p.pose == ZPOSE_WALK1 || p.lunge || p.pose == ZPOSE_POWER;
    if (flick) {
        c.line(hx + 7, hy + 1, hx + 10, hy + 1, tongue);
        c.set(hx + 11, hy, tongue); c.set(hx + 11, hy + 2, tongue);
    }
    if (p.mouth) {
        c.rect(hx + 2, hy + 1, hx + 6, hy + 1, INK);
        c.set(hx + 4, hy + 2, rgb(255, 255, 240));
    }
}

void paintHorse(Pix& c, Pose p) {
    const Color coat = ANIMAL_COLOR[ZODIAC_HORSE], dark = shade(coat, 72), mane = rgb(58, 34, 26);
    const Color hoof = rgb(40, 32, 30), blaze = rgb(246, 240, 230);
    if (p.lying) p.sink = lieSink(32);
    c.oy = p.sink;
    const float tl[] = {9, 23, 5, 29 + p.tail * 0.5f, 4, 37};
    c.tube(tl, 3, 1.8f, 1.4f, mane);
    leg(c, p, 11, 29, 3, dark, hoof, false, false);
    leg(c, p, 27, 29, 3, dark, hoof, true, false);
    c.ellipse(19, 25, 12, 6.5f, coat);
    c.oy += p.head;
    // Long neck and head.
    c.line(26, 24, 33, 13, coat, 6);
    c.line(33, 12, 42, 18, coat, 5);
    c.ellipse(42, 18.5f, 3, 2.8f, coat);
    c.line(36, 12, 41, 16, blaze, 1);
    c.set(44, 18, INK);
    c.tri(32, 9, 35, 9, 33, 4, coat);   // ear
    // Mane down the back of the neck.
    c.line(25, 19, 31, 8, mane, 3);
    c.line(23, 21, 26, 18, mane, 2);
    eye(c, p, 35, 12);
    if (p.mouth) c.rect(41, 20, 44, 20, INK);
    c.oy -= p.head;
    leg(c, p, 14, 30, 3, coat, hoof, false, true);
    leg(c, p, 30, 30, 3, coat, hoof, true, true);
}

void paintGoat(Pix& c, Pose p) {
    const Color coat = ANIMAL_COLOR[ZODIAC_GOAT], dark = shade(coat, 76), horn = rgb(128, 116, 104);
    const Color beard = rgb(180, 168, 140), hoof = rgb(70, 60, 56);
    if (p.lying) p.sink = lieSink(36);
    c.oy = p.sink;
    c.tri(9, 27, 12, 26, 7, 21 - p.tail, coat);   // short tail, up
    leg(c, p, 12, 33, 2, dark, hoof, false, false);
    leg(c, p, 26, 33, 2, dark, hoof, true, false);
    c.ellipse(19, 30, 10.5f, 6.5f, coat);
    c.oy += p.head;
    c.line(26, 28, 31, 21, coat, 5);
    c.ellipse(33, 20, 4.5f, 4, coat);
    c.ellipse(37, 23, 3, 2.5f, coat);
    // Beard.
    c.tri(34, 25, 38, 25, 35, 33, beard);
    // Ridged horns curving back.
    const float h[] = {32, 17, 30, 12, 26, 10, 23, 13, 23, 16};
    c.tube(h, 5, 1.6f, 0.8f, horn);
    for (int k = 0; k < 3; ++k) c.set(29 - k * 2.5f, 11 + (k == 2 ? 1.0f : 0.0f), shade(horn, 70));
    c.ellipse(28.5f, 21, 2.5f, 1.2f, dark);   // ear sticking out sideways
    eye(c, p, 34, 19);
    c.set(39, 22, INK);
    if (p.mouth) c.rect(37, 25, 39, 25, INK);
    c.oy -= p.head;
    leg(c, p, 14, 34, 2, coat, hoof, false, true);
    leg(c, p, 28, 34, 2, coat, hoof, true, true);
}

void paintMonkey(Pix& c, Pose p) {
    const Color fur = ANIMAL_COLOR[ZODIAC_MONKEY], dark = shade(fur, 72), face = rgb(236, 192, 150);
    if (p.lying) p.sink = 8;
    c.oy = p.sink;
    // Long curling tail.
    const float tl[] = {16, 37, 9, 36, 5, 31, 6, 25 - p.tail, 10, 23 - p.tail, 12, 26 - p.tail};
    c.tube(tl, 6, 1.4f, 1.1f, fur);
    // Far arm reaching down to the knuckles.
    float armF = p.pose == ZPOSE_WALK0 ? 2.0f : p.pose == ZPOSE_WALK1 ? -2.0f : 0.0f;
    if (!p.lying) {
        float savedOy = c.oy; c.oy = 0;
        c.line(23, 26 + savedOy, 28 - armF, GROUND - 1, dark, 3);
        c.oy = savedOy;
    }
    // Bent legs.
    if (!p.lying) {
        float savedOy = c.oy; c.oy = 0;
        c.line(18, 37 + savedOy, 23 + armF * 0.5f, 41 + savedOy * 0.5f, dark, 3);
        c.line(23 + armF * 0.5f, 41 + savedOy * 0.5f, 20 + armF, GROUND - 1, dark, 3);
        c.rect(20 + armF, GROUND - 1, 23 + armF, GROUND, dark);
        c.line(19, 37 + savedOy, 25 - armF * 0.5f, 41 + savedOy * 0.5f, fur, 3);
        c.line(25 - armF * 0.5f, 41 + savedOy * 0.5f, 23 - armF, GROUND - 1, fur, 3);
        c.rect(23 - armF, GROUND - 1, 26 - armF, GROUND, fur);
        c.oy = savedOy;
    }
    c.ellipse(21, 32, 6.5f, 8, fur);
    c.ellipse(23, 34, 3.5f, 5, face);   // belly
    c.oy += p.head;
    c.ellipse(26, 20, 6, 5.5f, fur);
    c.ellipse(21.5f, 20, 2.3f, 2.8f, face);   // ear
    c.ellipse(29, 21, 4, 4, face);
    c.ellipse(32, 23.5f, 2.5f, 2, face);      // muzzle
    eye(c, p, 30, 19);
    c.set(33, 23, INK);
    if (p.mouth) { c.rect(30, 25, 33, 25, INK); c.set(31, 25, rgb(255, 255, 240)); }
    c.oy -= p.head;
    // Near arm: down to the ground, or swung overhead in the strike.
    if (p.lunge) {
        c.line(25, 26, 33, 15, fur, 3);
        c.ellipse(34, 14, 2, 2, face);
    } else if (p.lying) {
        c.line(25, 28, 34, 30, fur, 3);
    } else {
        float savedOy = c.oy; c.oy = 0;
        c.line(25, 26 + savedOy, 31 + armF, GROUND - 1, fur, 3);
        c.rect(31 + armF, GROUND - 1, 33 + armF, GROUND, face);
        c.oy = savedOy;
    }
}

void paintRooster(Pix& c, Pose p) {
    const Color body = ANIMAL_COLOR[ZODIAC_ROOSTER], hackle = rgb(240, 172, 58), wing = rgb(150, 52, 32);
    const Color tailA = rgb(30, 76, 66), tailB = rgb(46, 112, 88), comb = rgb(232, 36, 44);
    const Color beak = rgb(246, 196, 60), legs = rgb(232, 178, 56);
    if (p.lying) p.sink = 7;
    c.oy = p.sink;
    // Sickle tail feathers.
    const float f1[] = {16, 29, 10, 20, 9, 12 - p.tail, 12, 8 - p.tail};
    const float f2[] = {15, 31, 7, 25, 4, 17 - p.tail, 5, 12 - p.tail};
    const float f3[] = {15, 33, 7, 31, 3, 25 - p.tail};
    c.tube(f2, 4, 1.6f, 1.0f, tailA);
    c.tube(f3, 3, 1.6f, 1.0f, tailB);
    c.tube(f1, 4, 1.8f, 1.0f, tailB);
    // Legs and toes.
    if (!p.lying) {
        for (int k = 0; k < 2; ++k) {
            float hx = k ? 25.0f : 20.0f;
            int dir = k ? 1 : -1;
            float fx = hx + p.swing * dir * 1.0f + (p.lunge ? (k ? 3.0f : -3.0f) : 0.0f);
            float savedOy = c.oy; c.oy = 0;
            c.line(hx, 37 + savedOy, fx, GROUND - 1, k ? legs : shade(legs, 80), 2);
            c.rect(fx - 2, GROUND, fx + 3, GROUND, k ? legs : shade(legs, 80));
            c.oy = savedOy;
        }
    }
    c.ellipse(22, 31, 9, 7.5f, body);
    c.ellipse(21, 31, 6.5f, 4.5f, wing);
    c.line(16, 33, 25, 34, shade(wing, 80));
    c.oy += p.head;
    c.ellipse(29, 24, 4.5f, 6.5f, hackle);
    c.ellipse(31, 17, 3.8f, 3.8f, body);
    // Comb, beak, wattle.
    c.ellipse(28.5f, 13, 1.8f, 2.0f, comb);
    c.ellipse(31, 12, 1.8f, 2.2f, comb);
    c.ellipse(33.5f, 13, 1.6f, 1.8f, comb);
    if (p.mouth) {
        c.tri(34, 16, 39, 15, 34, 17.5f, beak);
        c.tri(34, 18.5f, 38, 20, 34, 19.5f, beak);
    } else {
        c.tri(34, 16, 38.5f, 18, 34, 19.5f, beak);
    }
    c.ellipse(33.5f, 21.5f, 1.3f, 2.0f, comb);
    eye(c, p, 31, 16);
    c.oy -= p.head;
    if (p.lying) c.rect(24, 42, 28, 43, legs);
}

void paintDog(Pix& c, Pose p) {
    const Color fur = ANIMAL_COLOR[ZODIAC_DOG], dark = shade(fur, 74), ear = rgb(118, 70, 38);
    const Color collar = rgb(200, 40, 48);
    if (p.lying) p.sink = lieSink(37);
    c.oy = p.sink;
    const float tl[] = {9, 28, 6, 23 - p.tail, 8, 18 - p.tail};
    c.tube(tl, 3, 1.4f, 1.0f, fur);
    leg(c, p, 12, 34, 3, dark, dark, false, false);
    leg(c, p, 27, 34, 3, dark, dark, true, false);
    c.ellipse(19, 30, 11, 6, fur);
    c.ellipse(20, 34, 8, 2, shade(fur, 112));
    c.oy += p.head;
    c.ellipse(32, 23, 5.5f, 5, fur);
    c.ellipse(37.5f, 26, 4.5f, 2.8f, fur);
    c.ellipse(41.5f, 24.8f, 1.3f, 1.3f, INK);   // nose
    c.line(29, 26, 31, 31, collar, 3);
    c.ellipse(30, 25, 2.6f, 5, ear);             // floppy ear
    eye(c, p, 33, 21);
    if (p.mouth) {
        c.rect(36, 28, 41, 29, INK);
        c.set(37, 28, rgb(255, 255, 240)); c.set(40, 28, rgb(255, 255, 240));
    } else if (p.pose == ZPOSE_IDLE0 || p.pose == ZPOSE_WALK0 || p.pose == ZPOSE_WALK1) {
        c.rect(37, 29, 38, 30, rgb(236, 110, 120));   // tongue out
    }
    c.oy -= p.head;
    leg(c, p, 15, 35, 3, fur, fur, false, true);
    leg(c, p, 30, 35, 3, fur, fur, true, true);
}

void paintPig(Pix& c, Pose p) {
    const Color skin = ANIMAL_COLOR[ZODIAC_PIG], dark = shade(skin, 80), snout = rgb(252, 196, 200);
    const Color hoof = rgb(150, 90, 96);
    if (p.lying) p.sink = lieSink(40);
    c.oy = p.sink;
    // Curly tail.
    c.ellipse(8, 27 - p.tail, 2.2f, 2.2f, dark);
    c.ellipse(8, 27 - p.tail, 1.0f, 1.0f, CLEAR);
    c.line(9, 29, 11, 30, dark);
    leg(c, p, 14, 38, 3, dark, hoof, false, false);
    leg(c, p, 28, 38, 3, dark, hoof, true, false);
    c.ellipse(21, 32, 13, 9, skin);
    c.oy += p.head;
    c.ellipse(34, 30, 6.5f, 6, skin);
    c.ellipse(41.5f, 31, 2.6f, 3.4f, shade(skin, 88));
    c.ellipse(41.8f, 31, 1.6f, 2.6f, snout);
    c.set(42, 30, rgb(150, 70, 84)); c.set(42, 32, rgb(150, 70, 84));
    c.tri(32, 24, 37, 23, 36, 28, dark);   // ear flopping forward
    eye(c, p, 36, 27);
    if (p.mouth) c.rect(37, 35, 40, 35, INK);
    c.oy -= p.head;
    leg(c, p, 17, 39, 3, skin, hoof, false, true);
    leg(c, p, 31, 39, 3, skin, hoof, true, true);
}

using Painter = void (*)(Pix&, Pose);
const Painter PAINTERS[ZODIAC_COUNT] = {paintRat,  paintOx,    paintTiger,   paintRabbit,
                                        paintDragon, paintSnake, paintHorse, paintGoat,
                                        paintMonkey, paintRooster, paintDog, paintPig};

// The legacy single poses, still used by the fallback drawings of 6-11.
Pose poseFor(int animal, int pose) {
    Pose p;
    p.pose = pose;
    p.glow = AURA_COLOR[animal];
    switch (pose) {
        case ZPOSE_IDLE1: p.sink = 1; p.eyes = EYES_SHUT; p.tail = 1; break;
        case ZPOSE_WALK0: p.swing = 2; p.tail = -1; break;
        case ZPOSE_WALK1: p.swing = -2; p.tail = 1; p.sink = 1; break;
        case ZPOSE_WINDUP: p.sink = 3; p.head = 2; p.eyes = EYES_RED; p.ox = -2; break;
        case ZPOSE_ATTACK: p.ox = 3; p.lunge = true; p.mouth = true; p.eyes = EYES_RED; p.head = -1; p.tail = -2; break;
        case ZPOSE_HURT: p.ox = -3; p.sink = -1; p.eyes = EYES_SHUT; p.head = -2; break;
        case ZPOSE_POWER: p.eyes = EYES_GLOW; p.head = -1; p.tail = 2; break;
        case ZPOSE_DEFEATED: p.lying = true; p.eyes = EYES_X; break;
        default: break;
    }
    return p;
}

int legacyPose(int clip, int frame) {
    switch (clip) {
        case ZC_IDLE: return frame == 2 ? ZPOSE_IDLE1 : ZPOSE_IDLE0;
        case ZC_WALK: return (frame % 3 == 0) ? ZPOSE_IDLE0 : (frame < 3 ? ZPOSE_WALK0 : ZPOSE_WALK1);
        case ZC_WINDUP: return frame == 0 ? ZPOSE_IDLE1 : ZPOSE_WINDUP;
        case ZC_ATTACK: return frame == 3 ? ZPOSE_WINDUP : ZPOSE_ATTACK;
        case ZC_RECOVER: return frame == 0 ? ZPOSE_IDLE1 : ZPOSE_IDLE0;
        case ZC_HURT: return ZPOSE_HURT;
        case ZC_POWER: return ZPOSE_POWER;
        case ZC_DEFEATED: return frame == 0 ? ZPOSE_HURT : ZPOSE_DEFEATED;
        default: return ZPOSE_IDLE0;
    }
}

// The shared finish for every animal: flash, outline, light, aura, stars.
void finish(Pix& c, int animal, int clip, int frame) {
    c.ox = 0; c.oy = 0;
    if (clip == ZC_HURT) c.flash(frame == 0 ? 70 : 35);
    c.outline();
    c.rimLight();
    if (clip == ZC_POWER) c.aura(AURA_COLOR[animal], frame);
    const Color star = rgb(255, 230, 80);
    if (clip == ZC_HURT && frame == 0) {   // a burst of pain
        c.put(40, 4, star); c.put(39, 5, star); c.put(41, 5, star); c.put(40, 6, star);
        c.put(46, 9, star); c.put(45, 10, star); c.put(47, 10, star);
    }
    if (clip == ZC_DEFEATED && frame == 3) {   // dizzy stars over the body
        const int s[][2] = {{14, 22}, {22, 19}, {30, 22}};
        for (const auto& q : s) { c.put(q[0], q[1], star); c.put(q[0], q[1] + 1, star); }
    }
}

void paintBody(Pix& c, int animal, int clip, int frame) {
    if (animal >= ZODIAC_HORSE && paintZodiacFrameB(c, animal, clip, frame)) return;
    Pose p = poseFor(animal, legacyPose(clip, frame));
    p.frame = frame; p.clip = clip;
    c.ox = p.ox;
    PAINTERS[animal](c, p);
    c.ox = 0; c.oy = 0;
    if (clip == ZC_ATTACK && animal == ZODIAC_DRAGON) {   // a gout of fire from the jaws
        const Color fire = rgb(255, 150, 40), core = rgb(255, 236, 120);
        for (int x = 0; x < 3; ++x) c.put(45 + x, 25 + x % 2, fire);
        c.put(46, 24, core); c.put(47, 26, core);
    }
}

} // namespace

const char* zodiacName(int animal) {
    static const char* const NAMES[ZODIAC_COUNT] = {"Rat",   "Ox",     "Tiger",  "Rabbit",
                                                    "Dragon", "Snake", "Horse",  "Goat",
                                                    "Monkey", "Rooster", "Dog",  "Pig"};
    return (animal >= 0 && animal < ZODIAC_COUNT) ? NAMES[animal] : "?";
}

uint32_t zodiacColor(int animal) {
    if (animal < 0 || animal >= ZODIAC_COUNT) return 0xFFFFFF;
    Color c = AURA_COLOR[animal];
    return (static_cast<uint32_t>(c.r) << 16) | (static_cast<uint32_t>(c.g) << 8) | c.b;
}

void paintZodiacFrame(ZodiacCanvas& out, int animal, int clip, int frame) {
    if (animal < 0 || animal >= ZODIAC_COUNT || clip < 0 || clip >= ZC_COUNT) return;
    if (frame < 0 || frame >= zodiacClipFrames(clip)) return;
    if (out.w != ZODIAC_W || out.h != ZODIAC_H ||
        out.rgba.size() != static_cast<size_t>(ZODIAC_W) * ZODIAC_H * 4) return;
    Pix c;
    paintBody(c, animal, clip, frame);
    finish(c, animal, clip, frame);
    for (int i = 0; i < W * H; ++i) {
        const Color px = c.px[i];
        if (px.a == 0) continue;
        out.rgba[i * 4] = px.r; out.rgba[i * 4 + 1] = px.g;
        out.rgba[i * 4 + 2] = px.b; out.rgba[i * 4 + 3] = px.a;
    }
}

PixelSheet generateZodiac() {
    PixelSheet s;
    s.cols = ZODIAC_FRAMES; s.rows = ZODIAC_COUNT;
    s.width = ZODIAC_W * s.cols; s.height = ZODIAC_H * s.rows;
    s.rgba.assign(static_cast<size_t>(s.width) * s.height * 4, 0);
    for (int a = 0; a < ZODIAC_COUNT; ++a)
        for (int clip = 0; clip < ZC_COUNT; ++clip)
            for (int f = 0; f < zodiacClipFrames(clip); ++f) {
                ZodiacCanvas cell;
                paintZodiacFrame(cell, a, clip, f);
                const int col = zodiacClipStart(clip) + f;
                for (int y = 0; y < ZODIAC_H; ++y)
                    for (int x = 0; x < ZODIAC_W; ++x) {
                        size_t src = (static_cast<size_t>(y) * ZODIAC_W + x) * 4;
                        size_t dst = ((static_cast<size_t>(a) * ZODIAC_H + y) * s.width
                                      + static_cast<size_t>(col) * ZODIAC_W + x) * 4;
                        for (int k = 0; k < 4; ++k) s.rgba[dst + k] = cell.rgba[src + k];
                    }
            }
    return s;
}

} // namespace cv
