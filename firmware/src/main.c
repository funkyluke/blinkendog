/*
 * Blinkendog: boop the nose, the eyes animate, the dog falls asleep.
 *
 *   power on  -> LED sweep -> sparkle -> sleepy -> sleep
 *   boop      -> random animation (never the same twice in a row)
 *                [boop again while it plays -> heart eyes]
 *                -> sleepy -> sleep
 *
 * Asleep, the chip is in Stop mode; the RTC wakes it TOUCH_SCAN_HZ times
 * a second for a ~50 us look at the nose.
 */
#include "hw.h"
#include "config.h"
#include "display.h"
#include "touch.h"
#include "anim.h"

#define XFADE_STEPS 8

static uint8_t prev[5][5];
static uint8_t boop_again;     /* a new boop arrived during the animation */
static uint8_t finger_down;    /* nose touched at the last poll */

/* Poll the nose (display blanked for ~50 us) and note a fresh touch. */
static void poll_touch_awake(void)
{
    display_pause();
    int t = touch_poll();
    display_resume();
    if (t && !finger_down) boop_again = 1;
    finger_down = (uint8_t)t;
}

/* Play one animation to the end, cross-fading in from the previous frame. */
static void play(uint8_t id)
{
    uint32_t next = display_ms();
    for (uint16_t t = 0;; t++) {
        int more = anim_draw(id, t);
        if (t < XFADE_STEPS) {
            for (int y = 0; y < 5; y++)
                for (int x = 0; x < 5; x++) {
                    int a = prev[y][x], b = fb[y][x];
                    fb[y][x] = (uint8_t)(a + ((b - a) * (t + 1)) / (XFADE_STEPS + 1));
                }
        }
        display_show();
        if (!more) break;
        next += STEP_MS;
        while ((int32_t)(display_ms() - next) < 0) __WFI();
        poll_touch_awake();
    }
    for (int y = 0; y < 5; y++)
        for (int x = 0; x < 5; x++) prev[y][x] = fb[y][x];
}

/* After a boop: the animation, maybe hearts, then always fall asleep. */
static void session(uint8_t id)
{
    boop_again = 0;
    play(id);
    for (;;) {
        if (boop_again && id != ANIM_HEART) {
            boop_again = 0;
            id = ANIM_HEART;
            play(ANIM_HEART);
        }
        boop_again = 0;
        play(id == ANIM_GLANCE_DARK ? ANIM_SLEEPY_PUPIL : ANIM_SLEEPY);
        if (!boop_again) break;    /* booped while dozing off: hearts again */
        id = ANIM_SLEEPY;
    }
}

/* Stop mode until the nose is touched (a fresh touch, not a held finger). */
static void sleep_until_boop(void)
{
    display_stop();
    for (;;) {
        hw_stop_until_rtc();
        int t = touch_poll();
        if (t && !finger_down) {
            /* Confirm with two more readings so noise can't wake the dog. */
            int ok = 1;
            for (int i = 0; i < 2 && ok; i++) {
                hw_delay_cycles(hw_us(3000));
                ok = touch_poll();
            }
            if (ok) { finger_down = 1; break; }
        }
        finger_down = (uint8_t)t;
    }
    g_dbg.boops++;
    display_start();
}

#if TOUCH_DEBUG
/* Bring-up mode: bar graph of the touch signal, never sleeps. */
static void touch_debug(void)
{
    display_start();
    for (;;) {
        display_pause();
        int touched = touch_poll();
        uint8_t lvl = touch_level();
        display_resume();
        int rows = touched ? 5 : (lvl * 5) / 256;   /* rows lit from the bottom */
        for (int y = 0; y < 5; y++)
            for (int x = 0; x < 5; x++)
                fb[y][x] = (HAS_LED(y, x) && y >= 5 - rows) ? 255 : 0;
        display_show();
        uint32_t until = display_ms() + 30;
        while ((int32_t)(display_ms() - until) < 0) __WFI();
    }
}
#endif

int main(void)
{
    hw_init();
    touch_init();

#if TOUCH_DEBUG
    touch_debug();
#endif

    display_start();
    play(ANIM_SWEEP);
    play(ANIM_SPARKLE);
    play(ANIM_SLEEPY);

    uint8_t last = 0xFF;
    for (;;) {
        sleep_until_boop();
        uint8_t id;
        do id = (uint8_t)(hw_rand() % ANIM_POOL_SIZE); while (id == last);
        last = id;
        session(id);
    }
}
