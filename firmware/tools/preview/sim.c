/* Host-side preview: runs the real anim.c and prints every frame.
 * Build: python -m ziglang cc -O1 -I../../src sim.c -o sim.exe
 * Output: one line per 20 ms step: "<name> <25 brightness values>". */
#define HW_H                      /* skip the MCU header chain */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static uint32_t rs = 12345;
uint32_t hw_rand(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
#include "../../src/anim.c"

uint8_t fb[5][5];
const uint8_t EYE_MASK[5] = { 0x0E, 0x1F, 0x1F, 0x1F, 0x0E };
static uint8_t prev[5][5];

static const char *NAMES[ANIM_COUNT] = { "blink", "surprised", "happy", "look",
    "heart", "dizzy", "sparkle", "glance", "glance-dark", "sweep", "sleepy", "sleepy-pupil" };

static void play(uint8_t id, const char *label)   /* same cross-fade as main.c */
{
    for (uint16_t t = 0;; t++) {
        int more = anim_draw(id, t);
        if (t < 8)
            for (int y = 0; y < 5; y++)
                for (int x = 0; x < 5; x++) {
                    int a = prev[y][x], b = fb[y][x];
                    fb[y][x] = (uint8_t)(a + ((b - a) * (t + 1)) / 9);
                }
        printf("%s", label);
        for (int y = 0; y < 5; y++) for (int x = 0; x < 5; x++) printf(" %d", fb[y][x]);
        printf("\n");
        if (!more) break;
    }
    memcpy(prev, fb, sizeof prev);
}

int main(int argc, char **argv)
{
    /* power-on, then each pool animation followed by the sleepy outro */
    play(ANIM_SWEEP, "power-on"); play(ANIM_SPARKLE, "power-on"); play(ANIM_SLEEPY, "power-on");
    for (int i = 0; i < ANIM_POOL_SIZE; i++) {
        memset(prev, 0, sizeof prev);
        play(i, NAMES[i]);
        play(i == ANIM_GLANCE_DARK ? ANIM_SLEEPY_PUPIL : ANIM_SLEEPY, NAMES[i]);
    }
    return 0;
}
