/* Tunables. Most can also be set from the make command line (make X=1). */
#ifndef CONFIG_H
#define CONFIG_H

/* --- Display ------------------------------------------------------------ */
/* Length of one PWM unit in microseconds. A row gets 63 units (6-bit PWM),
 * a full 5-row frame 315 units: 10 us -> 3.15 ms/frame, ~317 Hz refresh. */
#define PWM_UNIT_US        10
/* Overall brightness cap, 0..255 (255 = full 1/5 duty per LED). */
#ifndef BRIGHTNESS
#define BRIGHTNESS         255
#endif
/* Animation step in milliseconds (50 steps per second). */
#define STEP_MS            20

/* --- Touch -------------------------------------------------------------- */
/* How often the nose is checked while asleep (Hz). 10 Hz feels instant and
 * costs ~1.5 uA on top of the ~3.9 uA Stop current. */
#define TOUCH_SCAN_HZ      10
/* Samples summed per reading. */
#define TOUCH_SAMPLES      16
/* Touch threshold above baseline: baseline / TOUCH_THR_DIV, but at least
 * TOUCH_THR_MIN counts. Lower the divisor if touches are missed, raise it if
 * the dog wakes on its own. */
#ifndef TOUCH_THR_DIV
#define TOUCH_THR_DIV      8
#endif
#define TOUCH_THR_MIN      12
/* A touch held this long (seconds) is treated as the new normal
 * (e.g. the dog lying on a metal table). */
#define TOUCH_STUCK_S      20

/* --- Bring-up switches -------------------------------------------------- */
/* make TOUCH_DEBUG=1: never sleep; the eyes show the touch signal as a bar
 * (rows fill from the bottom as the finger gets closer; full eye = touched). */
#ifndef TOUCH_DEBUG
#define TOUCH_DEBUG        0
#endif
/* make DEBUG_IN_STOP=1: keep the SWD port alive in Stop (costs current). */
#ifndef DEBUG_IN_STOP
#define DEBUG_IN_STOP      0
#endif

#endif
