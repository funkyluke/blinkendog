#ifndef TOUCH_H
#define TOUCH_H

#include <stdint.h>

void     touch_init(void);        /* pick a method, learn the baseline */
uint16_t touch_read(void);        /* raw reading (sum of samples), bigger = finger */
/* Read, update the baseline and return 1 while the nose is touched. */
int      touch_poll(void);
/* Signal above baseline scaled 0..255 relative to the threshold (for debug). */
uint8_t  touch_level(void);

#endif
