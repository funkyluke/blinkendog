#ifndef HW_H
#define HW_H

#include <stdint.h>
#include "board.h"

/* What the firmware found out about the chip at boot; read it with a debugger
 * (symbol g_dbg) during bring-up. */
typedef struct {
    uint32_t hclk_hz;       /* measured core clock */
    int8_t   rtc_irqn;      /* RTC interrupt number found at boot (-1 = none) */
    uint8_t  touch_method;  /* 1 = TIM1 capture, 2 = pin polling */
    uint16_t touch_raw;     /* last touch reading */
    uint16_t touch_base;    /* touch baseline */
    uint16_t touch_thr;     /* current touch threshold above baseline */
    uint32_t wakes;         /* RTC wake-ups from Stop */
    uint32_t boops;         /* touches that started an animation */
} dbg_t;
extern volatile dbg_t g_dbg;

void     hw_init(void);              /* GPIO, LSI, RTC, clock measurement */
void     hw_leds_off(void);          /* all LED pins low: no current, no leakage */
void     hw_stop_until_rtc(void);    /* enter Stop, return after the next RTC tick */
void     hw_delay_cycles(uint32_t n);
uint32_t hw_rand(void);
void     hw_rand_mix(uint32_t v);

/* Microseconds -> core cycles using the measured clock. */
static inline uint32_t hw_us(uint32_t us) { return (g_dbg.hclk_hz / 1000000u) * us; }

#endif
