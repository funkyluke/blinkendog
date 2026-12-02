/*
 * Blinkendog board: pin map and eye orientation.
 * Source: boards/blinkendog schematic (netlist checked 2026-12-02).
 *
 *   U1 pin  port   net        role
 *   1       PB2    COL1       column, source (high = on)
 *   2       PA8    COL2
 *   10      PA0    COL3
 *   11      PA1    COL4
 *   12      PA2    COL5
 *   3       PA11   ROW1       row, sink (low = on), 80 mA COM_L pin
 *   4       PA13   ROW2       COM_L
 *   5       PA15   ROW3       COM_L
 *   6       PA14   ROW4       COM_L
 *   13      PA3    ROW5       normal pin
 *   15      PA4    TOUCH_MCU  nose pad through R11 1k (TIM1_CH3 = AF2)
 *   14/16   PF4/PF3           SWDIO/SWCLK (left alone)
 *
 * Each column pin drives BOTH eyes (Rn left, Rn+5 right) and the rows are
 * shared, so the two eyes always show the same image.
 */
#ifndef BOARD_H
#define BOARD_H

#include "py32t020x6.h"   /* PY32T020: same die as the PY32C682 */

/* Port A bits */
#define PIN_COL2   (1u << 8)
#define PIN_COL3   (1u << 0)
#define PIN_COL4   (1u << 1)
#define PIN_COL5   (1u << 2)
#define PIN_ROW1   (1u << 11)
#define PIN_ROW2   (1u << 13)
#define PIN_ROW3   (1u << 15)
#define PIN_ROW4   (1u << 14)
#define PIN_ROW5   (1u << 3)
#define TOUCH_PIN_N 4
#define PIN_TOUCH  (1u << TOUCH_PIN_N)
/* Port B bits */
#define PIN_COL1B  (1u << 2)

#define ROWS_A  (PIN_ROW1 | PIN_ROW2 | PIN_ROW3 | PIN_ROW4 | PIN_ROW5)
#define COLS_A  (PIN_COL2 | PIN_COL3 | PIN_COL4 | PIN_COL5)
#define COLS_B  (PIN_COL1B)

/*
 * Eye orientation. Drawing code uses screen coordinates as seen from the
 * front: y = 0 is the top row, x = 0 the viewer's left. On the board,
 * matrix row 1 (ROW1) is the BOTTOM row and column 1 is on the viewer's
 * RIGHT (D2 at x=134.8, D4 at x=129.8; D2 y=71.3 below D22 y=61.2), so both
 * axes are flipped. The power-on sweep lights the top-left LED first: if it
 * starts anywhere else, change these.
 */
#define FLIP_Y 1
#define FLIP_X 1

#endif
