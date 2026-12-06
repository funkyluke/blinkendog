#ifndef ANIM_H
#define ANIM_H

#include <stdint.h>

enum {
    /* The boop pool: one of these is picked at random on each boop. */
    ANIM_BLINK,
    ANIM_SURPRISED,
    ANIM_HAPPY,
    ANIM_LOOK,
    ANIM_HEART,
    ANIM_DIZZY,
    ANIM_SPARKLE,                    /* also power-on, after the LED sweep */
    ANIM_GLANCE,
    ANIM_GLANCE_DARK,                /* dark pupil; ends with ANIM_SLEEPY_PUPIL */
    ANIM_POOL_SIZE,
    /* Special purpose */
    ANIM_SWEEP = ANIM_POOL_SIZE,     /* power-on LED test, one LED at a time */
    ANIM_SLEEPY,                     /* outro before sleep */
    ANIM_SLEEPY_PUPIL,               /* outro after ANIM_GLANCE_DARK */
    ANIM_COUNT
};

/* Draw step t (STEP_MS each) of an animation into fb. Returns 0 once the
 * animation is over (fb then holds its last frame). */
int anim_draw(uint8_t id, uint16_t t);

#endif
