/*
 * Low-level hardware: GPIO, LSI + RTC wake timer, Stop mode, clock measurement.
 *
 * Register map: PY32C672 headers. Their base addresses match the PY32C682
 * datasheet memory map (RCC, EXTI, PWR, RTC, GPIOA/B/F, TIM1, TIM14, DBG).
 * Clock tree and IRQ numbers are not published for the C682, so the code
 * leaves the clocks at their reset default and measures them instead.
 */
#include "hw.h"
#include "config.h"

volatile dbg_t g_dbg = { .rtc_irqn = -1 };
static uint32_t rng_state = 0x9E3779B9u;

void hw_delay_cycles(uint32_t n)
{
    n >>= 2;                         /* ~4 cycles per loop on M0+ */
    while (n--) __asm volatile ("nop");
}

/* ---------------------------------------------------------------- GPIO --- */

static void set_mode(GPIO_TypeDef *port, uint32_t pins, uint32_t mode)
{
    uint32_t moder = port->MODER;
    for (uint32_t i = 0; i < 16; i++)
        if (pins & (1u << i))
            moder = (moder & ~(3u << (2 * i))) | (mode << (2 * i));
    port->MODER = moder;
}

void hw_leds_off(void)
{
    GPIOA->BRR = ROWS_A | COLS_A;
    GPIOB->BRR = COLS_B;
}

static void gpio_init(void)
{
    RCC->IOPENR |= RCC_IOPENR_GPIOAEN | RCC_IOPENR_GPIOBEN;
    hw_leds_off();
    GPIOA->OTYPER &= ~(ROWS_A | COLS_A);
    GPIOB->OTYPER &= ~COLS_B;
    set_mode(GPIOA, ROWS_A | COLS_A, 1);   /* output */
    set_mode(GPIOB, COLS_B, 1);
    /* Touch pin: held low (discharged, no pull) between measurements. */
    GPIOA->BRR = PIN_TOUCH;
    GPIOA->PUPDR &= ~(3u << (2 * TOUCH_PIN_N));
    set_mode(GPIOA, PIN_TOUCH, 1);
}

/* ----------------------------------------------------------------- RTC --- */

static void rtc_wait_rtoff(void)
{
    uint32_t guard = 2000000;
    while (!(RTC->CRL & RTC_CRL_RTOFF) && --guard) {}
}

/* RTC tick = LSI / div (LSI is 32.768 kHz nominal). */
static void rtc_set_div(uint32_t div)
{
    rtc_wait_rtoff();
    RTC->CRL |= RTC_CRL_CNF;
    RTC->PRLH = (div - 1) >> 16;
    RTC->PRLL = (div - 1) & 0xFFFF;
    RTC->CNTH = 0;
    RTC->CNTL = 0;
    RTC->CRL &= ~RTC_CRL_CNF;
    rtc_wait_rtoff();
}

static void rtc_clear_flags(void)
{
    RTC->CRL &= ~(RTC_CRL_SECF | RTC_CRL_ALRF | RTC_CRL_OWF);
}

/* Wait for the next RTC second-flag edge (with a timeout in polls). */
static int rtc_wait_tick(void)
{
    uint32_t guard = 4000000;
    rtc_clear_flags();
    while (!(RTC->CRL & RTC_CRL_SECF))
        if (!--guard) return 0;
    return 1;
}

static void rtc_init(void)
{
    RCC->APBENR1 |= RCC_APBENR1_PWREN | RCC_APBENR1_RTCAPBEN;
    PWR->CR1 |= PWR_CR1_DBP;                       /* backup domain writable */

    RCC->CSR |= RCC_CSR_LSION;
    uint32_t guard = 2000000;
    while (!(RCC->CSR & RCC_CSR_LSIRDY) && --guard) {}

    if ((RCC->BDCR & (RCC_BDCR_RTCSEL | RCC_BDCR_RTCEN)) != (RCC_BDCR_RTCSEL_1 | RCC_BDCR_RTCEN)) {
        RCC->BDCR |= RCC_BDCR_BDRST;
        RCC->BDCR &= ~RCC_BDCR_BDRST;
        RCC->BDCR = (RCC->BDCR & ~RCC_BDCR_RTCSEL) | RCC_BDCR_RTCSEL_1;  /* LSI */
        RCC->BDCR |= RCC_BDCR_RTCEN;
    }
    RTC->CRL &= ~RTC_CRL_RSF;                       /* resync APB view */
    guard = 2000000;
    while (!(RTC->CRL & RTC_CRL_RSF) && --guard) {}
}

/*
 * Measure the core clock against the LSI: count SysTick cycles across
 * 10 RTC ticks of LSI/328 (~10 ms each).
 */
static void measure_hclk(void)
{
    rtc_set_div(328);
    SysTick->LOAD = 0xFFFFFF;
    SysTick->VAL = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

    uint32_t hz = 24000000;                        /* datasheet HSI if the RTC is dead */
    if (rtc_wait_tick()) {
        uint32_t t0 = SysTick->VAL;
        int ok = 1;
        for (int i = 0; i < 10 && ok; i++) ok = rtc_wait_tick();
        uint32_t t1 = SysTick->VAL;
        if (ok) {
            uint32_t cycles = (t0 - t1) & 0xFFFFFF;  /* SysTick counts down */
            /* 10 ticks x 328 / 32768 Hz = 0.1001 s */
            hz = (uint32_t)(((uint64_t)cycles * 32768u) / (10u * 328u));
        }
    }
    SysTick->CTRL = 0;
    g_dbg.hclk_hz = hz;
}

/*
 * Find the RTC's interrupt number: with the second interrupt enabled in the
 * RTC but nothing enabled in the NVIC, the RTC's line goes pending.
 */
static void find_rtc_irq(void)
{
    NVIC->ICER[0] = 0xFFFFFFFFu;
    NVIC->ICPR[0] = 0xFFFFFFFFu;
    rtc_clear_flags();
    RTC->CRH |= RTC_CRH_SECIE;
    rtc_wait_tick();
    rtc_wait_tick();
    uint32_t pend = NVIC->ISPR[0];
    rtc_clear_flags();
    NVIC->ICPR[0] = 0xFFFFFFFFu;

    int n = -1;
    for (int i = 0; i < 32; i++)
        if (pend & (1u << i)) { n = i; break; }
    if (n < 0) n = RTC_IRQn;                       /* C672 number as a fallback */
    g_dbg.rtc_irqn = (int8_t)n;
    NVIC->ISER[0] = 1u << n;
}

/* All peripheral vectors land here; only the RTC is ever enabled. */
void irq_handler(void)
{
    rtc_clear_flags();
    NVIC->ICPR[0] = 1u << g_dbg.rtc_irqn;
}

void hw_stop_until_rtc(void)
{
    SysTick->CTRL = 0;
    /* LPR field: 00 main regulator, 01 low-power (Stop), 10 deep low-power. */
    PWR->CR1 = (PWR->CR1 & ~PWR_CR1_LPR) | PWR_CR1_LPR_0;
    SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
    __DSB();
    __WFI();
    SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;
    g_dbg.wakes++;
    hw_rand_mix(RTC->DIVL ^ (g_dbg.wakes << 16));
}

/* --------------------------------------------------------------- random --- */

void hw_rand_mix(uint32_t v)
{
    rng_state ^= v + 0x7F4A7C15u + (rng_state << 6) + (rng_state >> 2);
    if (!rng_state) rng_state = 1;
}

uint32_t hw_rand(void)
{
    uint32_t x = rng_state;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return rng_state = x;
}

/* ----------------------------------------------------------------- init --- */

void hw_init(void)
{
    __disable_irq();
    gpio_init();
#if DEBUG_IN_STOP
    RCC->APBENR1 |= RCC_APBENR1_DBGEN;
    DBGMCU->CR |= DBGMCU_CR_DBG_STOP;              /* keep SWD alive in Stop */
#endif
    rtc_init();
    measure_hclk();
    find_rtc_irq();
    rtc_set_div(32768u / TOUCH_SCAN_HZ);
    hw_rand_mix(SysTick->VAL ^ RTC->DIVL);
    __enable_irq();
}
