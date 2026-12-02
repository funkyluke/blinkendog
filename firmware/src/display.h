#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

/* One eye as seen from the front: fb[y][x], y = 0 top, x = 0 viewer's left.
 * Values are perceived brightness 0..255. Both eyes show this same image.
 * The four corners have no LED (they were moved off the eye). */
extern uint8_t fb[5][5];

/* Disc mask: bit x of EYE_MASK[y] is set where an LED exists. */
extern const uint8_t EYE_MASK[5];
#define HAS_LED(y, x) ((EYE_MASK[(y)] >> (x)) & 1u)

void     display_start(void);    /* start multiplexing (SysTick) */
void     display_stop(void);     /* stop, all LEDs off */
void     display_show(void);     /* push fb to the LEDs (waits for a free buffer) */
void     display_pause(void);    /* blank briefly (for a touch reading) */
void     display_resume(void);
uint32_t display_ms(void);       /* milliseconds since display_start */

#endif
