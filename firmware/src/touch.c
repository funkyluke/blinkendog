/*
 * Capacitive nose sensing without Puya's (unpublished) touch library.
 *
 * The pad (via R11 1k on PA4) is discharged to GND, then released with the
 * internal pull-up (~40 kOhm). The time to reach logic high grows with the
 * pad's capacitance, and a finger adds capacitance.
 *
 * Method 1: PA4 is TIM1_CH3 (AF2); the rising edge is input-captured at the
 *           core clock (~42 ns resolution at 24 MHz).
 * Method 2: if capture never fires, poll the pin in a tight loop instead
 *           (~5 cycles per count).
 * Readings are a sum of TOUCH_SAMPLES samples.
 */
#include "touch.h"
#include "hw.h"
#include "config.h"

#define TP_MODER_SHIFT (2 * TOUCH_PIN_N)
#define TIMEOUT        2000u        /* cycles/counts per sample */

static uint8_t  method;
static uint32_t base16;             /* baseline x16 */
static uint16_t held;               /* consecutive touched polls */
static uint8_t  touched;

static inline void pin_mode(uint32_t mode)
{
    GPIOA->MODER = (GPIOA->MODER & ~(3u << TP_MODER_SHIFT)) | (mode << TP_MODER_SHIFT);
}

static inline void pullup(int on)
{
    uint32_t v = GPIOA->PUPDR & ~(3u << TP_MODER_SHIFT);
    GPIOA->PUPDR = on ? v | (1u << TP_MODER_SHIFT) : v;
}

/* Pull-up off while held low, otherwise it burns ~75 uA. */
static inline void discharge(void)
{
    GPIOA->BRR = PIN_TOUCH;
    pin_mode(1);                       /* output low */
    pullup(0);
    hw_delay_cycles(48);               /* ~2 us at 24 MHz; R11 x C is ~20 ns */
}

static uint32_t sample_capture(void)
{
    TIM1->SR = 0;
    pin_mode(2);                       /* AF2 = TIM1_CH3 input */
    uint16_t t0 = TIM1->CNT;
    pullup(1);                         /* start charging */
    while (!(TIM1->SR & TIM_SR_CC3IF))
        if ((uint16_t)(TIM1->CNT - t0) > TIMEOUT) return 0xFFFF;
    return (uint16_t)(TIM1->CCR3 - t0);
}

static uint32_t sample_poll(void)
{
    uint32_t n = 0;
    pin_mode(0);                       /* input */
    pullup(1);
    while (!(GPIOA->IDR & PIN_TOUCH))
        if (++n > TIMEOUT) break;
    return n;
}

uint16_t touch_read(void)
{
    uint32_t sum = 0;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    for (int i = 0; i < TOUCH_SAMPLES; i++) {
        discharge();
        sum += (method == 1) ? sample_capture() : sample_poll();
    }
    discharge();                       /* leave it held low */
    __set_PRIMASK(primask);
    if (sum > 0xFFFF) sum = 0xFFFF;
    g_dbg.touch_raw = (uint16_t)sum;
    hw_rand_mix(sum);
    return (uint16_t)sum;
}

static uint32_t threshold(void)
{
    uint32_t b = base16 >> 4;
    uint32_t t = b / TOUCH_THR_DIV;
    return t < TOUCH_THR_MIN ? TOUCH_THR_MIN : t;
}

static void learn_baseline(void)
{
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) sum += touch_read();
    base16 = sum;                       /* = average x16 */
}

void touch_init(void)
{
    GPIOA->AFR[0] = (GPIOA->AFR[0] & ~(0xFu << (4 * TOUCH_PIN_N))) | (2u << (4 * TOUCH_PIN_N));

    RCC->APBENR2 |= RCC_APBENR2_TIM1EN;
    TIM1->CR1 = 0;
    TIM1->PSC = 0;
    TIM1->ARR = 0xFFFF;
    TIM1->CCMR2 = (TIM1->CCMR2 & ~0xFFu) | TIM_CCMR2_CC3S_0;   /* CC3 = input TI3, no filter */
    TIM1->CCER = TIM_CCER_CC3E;                                /* rising edge */
    TIM1->EGR = 1;
    TIM1->CR1 = TIM_CR1_CEN;

    /* Try capture; if it never fires (or reads nothing), fall back to polling. */
    method = 1;
    uint32_t r = touch_read();
    if (r >= (uint32_t)TOUCH_SAMPLES * TIMEOUT || r == 0) {
        method = 2;
        TIM1->CR1 = 0;
        RCC->APBENR2 &= ~RCC_APBENR2_TIM1EN;
    }
    g_dbg.touch_method = method;
    learn_baseline();
}

int touch_poll(void)
{
    uint32_t raw = touch_read();
    uint32_t base = base16 >> 4;
    uint32_t thr = threshold();

    if (!touched) {
        if (raw > base + thr) touched = 1;
    } else {
        if (raw < base + thr / 2) touched = 0;
    }

    if (touched) {
        if (++held > (uint32_t)TOUCH_STUCK_S * TOUCH_SCAN_HZ) {
            base16 = raw << 4;          /* stuck: accept as the new normal */
            touched = 0;
            held = 0;
        }
    } else {
        held = 0;
        /* Track drift: slowly when rising, quickly when falling. */
        if (raw > base) {
            if (raw < base + thr / 2) base16 += raw - base;   /* 1/16 per poll */
        }
        else base16 -= (base - raw) << 2;                /* 1/4 per poll */
    }

    g_dbg.touch_base = (uint16_t)(base16 >> 4);
    g_dbg.touch_thr = (uint16_t)thr;
    return touched;
}

uint8_t touch_level(void)
{
    uint32_t base = base16 >> 4, raw = g_dbg.touch_raw;
    if (raw <= base) return 0;
    uint32_t v = ((raw - base) * 255u) / threshold();
    return v > 255 ? 255 : (uint8_t)v;
}
