/*
 * Eye animations. Each one draws step t (20 ms per step) into fb, a 5x5
 * image of one eye seen from the front (y = 0 top, x = 0 viewer's left).
 * The eye is a disc of 21 LEDs (no corners). Both eyes always show the
 * same image (shared rows and columns), so there is no wink.
 */
#include "anim.h"
#include "display.h"
#include "hw.h"

#define FULL 255

static const uint8_t HEART_BIG[5]   = { 0x0A, 0x1F, 0x1F, 0x0E, 0x04 };
static const uint8_t HEART_SMALL[5] = { 0x00, 0x0A, 0x0E, 0x04, 0x00 };

/* ------------------------------------------------------------ helpers --- */

static void fill(uint8_t v)
{
    for (int y = 0; y < 5; y++)
        for (int x = 0; x < 5; x++) fb[y][x] = HAS_LED(y, x) ? v : 0;
}

static void shape(const uint8_t rows[5], uint8_t v)
{
    for (int y = 0; y < 5; y++)
        for (int x = 0; x < 5; x++) fb[y][x] = ((rows[y] >> x) & 1u) ? v : 0;
}

/* Eye with the top `lid` rows closed. */
static void lid_top(int lid, uint8_t v)
{
    fill(v);
    for (int y = 0; y < lid && y < 5; y++)
        for (int x = 0; x < 5; x++) fb[y][x] = 0;
}

static void fade(uint8_t keep)          /* fb = fb * keep / 256 */
{
    for (int y = 0; y < 5; y++)
        for (int x = 0; x < 5; x++) fb[y][x] = (uint8_t)((fb[y][x] * keep) >> 8);
}

/* Dimmed eye with a bright 2x2 pupil, top-left LED at (y0, x0). */
#define EYE_DIM 40
static void pupil2(int y0, int x0)
{
    fill(EYE_DIM);
    for (int y = y0; y < y0 + 2; y++)
        for (int x = x0; x < x0 + 2; x++)
            if (HAS_LED(y, x)) fb[y][x] = FULL;
}

static uint8_t ramp(uint16_t t, uint16_t len)   /* 0 -> FULL over len steps */
{
    return t >= len ? FULL : (uint8_t)((t * FULL) / len);
}

/* --------------------------------------------------------- animations --- */

/* Lids close top to bottom and reopen, twice, then the eyes fade out. */
static int blink(uint16_t t)
{
    static const uint8_t lid[] = { 1,1,2,2,3,3,4,4,5,5,5,4,4,3,3,2,2,1,1,0 };
    if (t < 12) { fill(FULL); return 1; }
    t -= 12;
    if (t < 2 * 32) {
        uint16_t k = t % 32;
        lid_top(k < sizeof lid ? lid[k] : 0, FULL);
        return 1;
    }
    t -= 64;
    if (t < 30) { fill(FULL - ramp(t, 30)); return 1; }
    return 0;
}

/* Pops from the centre LED to the full eye, holds, shrinks back. */
static int surprised(uint16_t t)
{
    static const uint8_t r2[] = { 0, 1, 2, 4, 5 };   /* radius^2 per stage */
    int stage;
    if (t < 10)        stage = t / 2;                /* pop */
    else if (t < 60)   stage = 4;                    /* hold, wide-eyed */
    else if (t < 75)   stage = 4 - (t - 60) / 3;     /* shrink */
    else if (t < 90)   stage = 0;
    else return 0;
    for (int y = 0; y < 5; y++)
        for (int x = 0; x < 5; x++) {
            int d = (y - 2) * (y - 2) + (x - 2) * (x - 2);
            fb[y][x] = (HAS_LED(y, x) && d <= r2[stage]) ? FULL : 0;
        }
    return 1;
}

/* Collapses into a happy ^ arc (top curve of the eye), wiggles once. */
static int happy(uint16_t t)
{
    static const uint8_t arc[5] = { 0x0E, 0x11, 0x00, 0x00, 0x00 };
    if (t < 10) { fill(FULL); return 1; }
    if (t < 22) {                                    /* bottom rows fold up */
        int gone = (t - 10) / 4 + 1;                 /* 1..3 rows */
        fill(FULL);
        for (int y = 5 - gone; y < 5; y++)
            for (int x = 0; x < 5; x++) fb[y][x] = 0;
        return 1;
    }
    if (t < 110) {
        uint16_t k = t - 22;
        int dy = (k >= 14 && k < 20) || (k >= 26 && k < 32) ? 1 : 0;  /* wiggle */
        uint8_t rows[5] = { 0 };
        for (int y = 0; y + dy < 5; y++) rows[y + dy] = arc[y];
        shape(rows, FULL);
        return 1;
    }
    return 0;
}

/* A 3x3 pupil glances around, the rest of the eye dimmed. */
static int look(uint16_t t)
{
    static const int8_t DIR[4][2] = { {0,-1}, {0,1}, {-1,0}, {1,0} };  /* L R U D */
    static uint8_t order[3];
    if (t == 0) {
        order[0] = hw_rand() & 3;
        order[1] = (order[0] + 1 + hw_rand() % 3) & 3;
        do order[2] = hw_rand() & 3; while (order[2] == order[1]);
    }
    int cy = 2, cx = 2;
    if (t >= 12) {
        uint16_t k = t - 12;
        if (k >= 3 * 30) return 0;
        if (k % 30 < 22) { cy += DIR[order[k / 30]][0]; cx += DIR[order[k / 30]][1]; }
    }
    for (int y = 0; y < 5; y++)
        for (int x = 0; x < 5; x++) {
            int in = y >= cy - 1 && y <= cy + 1 && x >= cx - 1 && x <= cx + 1;
            fb[y][x] = HAS_LED(y, x) ? (in ? FULL : 40) : 0;
        }
    return 1;
}

/* Eyes morph into hearts and pulse twice. */
static int heart(uint16_t t)
{
    if (t < 14) {                                    /* morph */
        uint8_t out = FULL - ramp(t, 14);
        for (int y = 0; y < 5; y++)
            for (int x = 0; x < 5; x++)
                fb[y][x] = !HAS_LED(y, x) ? 0 : ((HEART_BIG[y] >> x) & 1u) ? FULL : out;
        return 1;
    }
    t -= 14;
    if (t < 2 * 26) {                                /* pulse: big, small */
        shape((t % 26) < 16 ? HEART_BIG : HEART_SMALL, FULL);
        return 1;
    }
    t -= 52;
    if (t < 40) { shape(HEART_BIG, FULL); return 1; }
    return 0;
}

/* A 2x2 pupil with a fading tail spins around the eye, two laps outside,
 * then inside, slowing down until it stops. */
static int dizzy(uint16_t t)
{
    /* Top-left corner of the pupil, clockwise from the top. */
    static const uint8_t OUT2[8][2] = {
        {0,1},{0,2},{1,3},{2,3},{3,2},{3,1},{2,0},{1,0} };
    static const uint8_t IN2[4][2] = { {1,1},{1,2},{2,2},{2,1} };
    static const uint8_t SLOW[] = { 4, 5, 6, 8, 10, 13 };   /* wind-down */
    static uint8_t ccw;
    if (t == 0) { ccw = hw_rand() & 1; fill(EYE_DIM); }
    const uint8_t *p;
    if (t < 48) {                                    /* 2 laps outside */
        int i = (t / 3) % 8;
        p = OUT2[ccw ? (8 - i) % 8 : i];
    } else if (t < 72) {                             /* 2 laps inside */
        int i = ((t - 48) / 3) % 4;
        p = IN2[ccw ? (4 - i) % 4 : i];
    } else {                                         /* slowing down, then stop */
        uint16_t k = t - 72;
        unsigned n = 0;
        while (n < sizeof SLOW && k >= SLOW[n]) k -= SLOW[n++];
        if (n == sizeof SLOW && k >= 25) return 0;   /* hold 0.5 s */
        p = IN2[ccw ? (4 - n % 4) % 4 : n % 4];
    }
    fade(150);
    for (int y = 0; y < 5; y++)
        for (int x = 0; x < 5; x++)
            if (HAS_LED(y, x) && fb[y][x] < EYE_DIM) fb[y][x] = EYE_DIM;
    for (int y = p[0]; y < p[0] + 2; y++)
        for (int x = p[1]; x < p[1] + 2; x++) fb[y][x] = FULL;
    return 1;
}

/* A 2x2 pupil looks left and right twice, then the eyes go ^^ (Happy).
 * dark = 0: bright pupil on a dimmed eye; dark = 1: dark pupil on a bright eye. */
static int happy(uint16_t t);
static void dark_pupil(int x0)          /* rows 1-2, like the bright pupil */
{
    for (int y = 1; y < 3; y++)
        for (int x = x0; x < x0 + 2; x++) fb[y][x] = 0;
}
static int glance(uint16_t t, int dark)
{
    static const struct { uint8_t x, steps; } seq[] = {
        {1,12}, {0,18}, {1,4}, {2,4}, {3,18}, {2,4}, {1,4},
        {0,15}, {1,4}, {2,4}, {3,15}, {2,6}, {1,10} };
    uint16_t k = t;
    for (unsigned i = 0; i < sizeof seq / sizeof seq[0]; i++) {
        if (k < seq[i].steps) {
            if (dark) { fill(FULL); dark_pupil(seq[i].x); }
            else pupil2(1, seq[i].x);
            return 1;
        }
        k -= seq[i].steps;
    }
    return happy(k);
}

/* Random twinkles, then the eyes settle to full. */
static int sparkle(uint16_t t)
{
    if (t == 0) fill(0);
    if (t < 70) {
        fade(190);
        for (int n = 0; n < 2; n++) {
            int y, x;
            do { y = hw_rand() % 5; x = hw_rand() % 5; } while (!HAS_LED(y, x));
            fb[y][x] = FULL;
        }
        return 1;
    }
    if (t < 95) {                                    /* settle to full */
        uint8_t v = ramp(t - 70, 25);
        for (int y = 0; y < 5; y++)
            for (int x = 0; x < 5; x++)
                if (HAS_LED(y, x) && fb[y][x] < v) fb[y][x] = v;
        return 1;
    }
    if (t < 120) { fill(FULL); return 1; }
    return 0;
}

/* LED test: every LED alone, in reading order from the top-left. */
static int sweep(uint16_t t)
{
    static const uint8_t ORDER[21] = {
        1,2,3, 5,6,7,8,9, 10,11,12,13,14, 15,16,17,18,19, 21,22,23 };
    uint16_t i = t / 6;
    if (i >= 21) return 0;
    fill(0);
    fb[ORDER[i] / 5][ORDER[i] % 5] = FULL;
    return 1;
}

/* Lids droop from the top (with one fight to stay awake) until only the
 * bottom 3 LEDs are left, which then fade to dark. */
static int sleepy(uint16_t t)
{
    static const struct { uint8_t lid, steps; } seq[] = {
        {0, 15}, {1, 22}, {2, 22}, {1, 12}, {2, 20}, {3, 28}, {4, 35} };
    uint16_t k = t;
    for (unsigned i = 0; i < sizeof seq / sizeof seq[0]; i++) {
        if (k < seq[i].steps) {
            lid_top(seq[i].lid, (uint8_t)(FULL - 25 * seq[i].lid));
            return 1;
        }
        k -= seq[i].steps;
    }
    if (k < 50) { lid_top(4, (uint8_t)(((FULL - 100) * (50 - k)) / 50)); return 1; }
    fill(0);
    return 0;
}

/* Sleepy that keeps the dark pupil: lids dark, eye bright, pupil dark. */
static int sleepy_pupil(uint16_t t)
{
    int more = sleepy(t);
    dark_pupil(1);
    return more;
}

int anim_draw(uint8_t id, uint16_t t)
{
    switch (id) {
    case ANIM_BLINK:     return blink(t);
    case ANIM_SURPRISED: return surprised(t);
    case ANIM_HAPPY:     return happy(t);
    case ANIM_LOOK:      return look(t);
    case ANIM_HEART:     return heart(t);
    case ANIM_DIZZY:     return dizzy(t);
    case ANIM_SPARKLE:   return sparkle(t);
    case ANIM_GLANCE:    return glance(t, 0);
    case ANIM_GLANCE_DARK: return glance(t, 1);
    case ANIM_SLEEPY_PUPIL: return sleepy_pupil(t);
    case ANIM_SWEEP:     return sweep(t);
    case ANIM_SLEEPY:    return sleepy(t);
    default:             return 0;
    }
}
