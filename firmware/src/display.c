/*
 * LED multiplexer: 5 shared rows (sink) x 5 shared columns (source), 6-bit
 * binary-code modulation per row driven from SysTick.
 *
 * Each row is lit for 63 PWM units, split into 6 slots of 1, 2, 4 ... 32
 * units. In slot b a column is on if bit b of its 6-bit level is set.
 */
#include "display.h"
#include "hw.h"
#include "config.h"

uint8_t fb[5][5];
const uint8_t EYE_MASK[5] = { 0x0E, 0x1F, 0x1F, 0x1F, 0x0E };

/* planes[buf][row][bit] = column mask (bit c = matrix column c+1) */
static uint8_t planes[2][5][6];
static volatile uint8_t active;          /* buffer the ISR is showing */
static volatile uint8_t pending;         /* 1 = other buffer ready, swap at frame start */
static volatile uint32_t ms;
static uint32_t us_acc;
static uint32_t unit_cycles;
static uint8_t row, bit;

/* Matrix row index (ROW1..ROW5) -> port A pin */
static const uint16_t ROW_PIN[5] = { PIN_ROW1, PIN_ROW2, PIN_ROW3, PIN_ROW4, PIN_ROW5 };

/* Column mask -> pins to set on port A / port B. Bit 0 = COL1 (PB2). */
#define CA(m) ((((m) & 2) ? PIN_COL2 : 0) | (((m) & 4) ? PIN_COL3 : 0) | \
               (((m) & 8) ? PIN_COL4 : 0) | (((m) & 16) ? PIN_COL5 : 0))
#define CB(m) (((m) & 1) ? PIN_COL1B : 0)
#define R4(f, m) f(m), f(m + 1), f(m + 2), f(m + 3)
#define R16(f, m) R4(f, m), R4(f, m + 4), R4(f, m + 8), R4(f, m + 12)
static const uint16_t COL_A[32] = { R16(CA, 0), R16(CA, 16) };
static const uint8_t  COL_B[32] = { R16(CB, 0), R16(CB, 16) };

void SysTick_Handler(void)
{
    uint8_t m = planes[active][row][bit];
    GPIOA->BSRR = ROWS_A;                                 /* all rows off */
    GPIOA->BSRR = (COLS_A << 16) | COL_A[m];              /* set wins over reset */
    GPIOB->BSRR = (COLS_B << 16) | COL_B[m];
    GPIOA->BRR = ROW_PIN[row];                            /* this row on */

    SysTick->LOAD = (unit_cycles << bit) - 1;
    SysTick->VAL = 0;

    if (++bit == 6) {
        bit = 0;
        if (++row == 5) {
            row = 0;
            if (pending) { active ^= 1; pending = 0; }
            us_acc += 315 * PWM_UNIT_US;
            while (us_acc >= 1000) { us_acc -= 1000; ms++; }
        }
    }
}

uint32_t display_ms(void) { return ms; }

void display_show(void)
{
    while (pending) __WFI();                              /* ISR still owns it */
    uint8_t (*p)[6] = planes[active ^ 1];
    for (int r = 0; r < 5; r++) {
        int y = FLIP_Y ? 4 - r : r;
        for (int b = 0; b < 6; b++) p[r][b] = 0;
        for (int c = 0; c < 5; c++) {
            int x = FLIP_X ? 4 - c : c;
            uint32_t v = fb[y][x];
            v = (v * BRIGHTNESS) / 255;
            uint32_t lvl = (v * v + 512) >> 10;           /* gamma 2 -> 0..63 */
            if (lvl > 63) lvl = 63;
            for (int b = 0; b < 6; b++)
                if (lvl & (1u << b)) p[r][b] |= 1u << c;
        }
    }
    pending = 1;
}

void display_start(void)
{
    unit_cycles = hw_us(PWM_UNIT_US);
    row = bit = 0;
    for (int b = 0; b < 2; b++)
        for (int r = 0; r < 5; r++)
            for (int k = 0; k < 6; k++) planes[b][r][k] = 0;
    pending = 0;
    GPIOA->BSRR = ROWS_A;
    SysTick->LOAD = unit_cycles - 1;
    SysTick->VAL = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
}

void display_stop(void)
{
    SysTick->CTRL = 0;
    hw_leds_off();
}

void display_pause(void)
{
    SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;
    hw_leds_off();
}

void display_resume(void)
{
    SysTick->VAL = 0;
    SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
}
