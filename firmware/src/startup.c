/*
 * Startup for the PY32C682: vector table, RAM init, reset into main().
 *
 * The C682 has no published vector table. Every peripheral vector points at
 * one handler (irq_handler in hw.c); the only peripheral interrupt we enable
 * is the RTC, whose number is found at boot (see hw_rtc_init).
 */
#include <stdint.h>

extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _estack;
extern int main(void);
extern void SysTick_Handler(void);
extern void irq_handler(void);

void Reset_Handler(void);
static void fault_handler(void);

__attribute__((section(".vectors"), used))
static void (*const vectors[16 + 32])(void) = {
    (void (*)(void))(&_estack),
    Reset_Handler,
    fault_handler,          /* NMI */
    fault_handler,          /* HardFault */
    0, 0, 0, 0, 0, 0, 0,
    fault_handler,          /* SVCall */
    0, 0,
    fault_handler,          /* PendSV */
    SysTick_Handler,
    [16 ... 47] = irq_handler,
};

void Reset_Handler(void)
{
    uint32_t *src = &_sidata;
    for (uint32_t *dst = &_sdata; dst < &_edata;) *dst++ = *src++;
    for (uint32_t *dst = &_sbss; dst < &_ebss;) *dst++ = 0;
    main();
    for (;;) {}
}

/* No C library is linked; GCC may still emit calls to these. */
#include <stddef.h>
void *memset(void *d, int c, size_t n)
{
    uint8_t *p = d;
    while (n--) *p++ = (uint8_t)c;
    return d;
}
void *memcpy(void *d, const void *s, size_t n)
{
    uint8_t *p = d;
    const uint8_t *q = s;
    while (n--) *p++ = *q++;
    return d;
}

/* A giveaway must never sit with LEDs stuck on: reset on any fault. */
static void fault_handler(void)
{
    *(volatile uint32_t *)0xE000ED0CUL = 0x05FA0004UL; /* SCB->AIRCR = SYSRESETREQ */
    for (;;) {}
}
