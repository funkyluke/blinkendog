# Dog PCB: circuit, pinout and BOM

Circuit for the CR2032 touch-activated dog giveaway around the PUYA PY32C682W14S7TU (LCSC C52711776, SOP-16). All MCU numbers below are from the PY32C682 datasheet (V0.5, 2024-05-21) found via LCSC. Part numbers were checked on their jlcpcb.com part pages. Machine-readable files for KiCad/Backplane are in the project files under `dog-pcb/`: `bom.csv`, `pins.csv`, `netlist.csv`.

## Update: both matrices are now the puppy's eyes (front side)

The two 5×5 matrices are now the left and right eye, side by side on the front, and the nose is the touch pad. What changes:

- **No mirroring.** Both eyes face the same way, so the left eye's column 1 and the right eye's column 1 both sit on the left. `netlist.csv` is updated: D1–D25 is the left eye (R1–R5, nets COLL1–5), D26–D50 is the right eye (R6–R10, nets COLR1–5). Circuit, pins, parts and current budget are otherwise unchanged.
- **Economic PCBA becomes possible.** Put the MCU, LEDs, resistors and caps all on the front and have JLC assemble that side with Economic PCBA. Solder the CR2032 holder (C70377, Standard-only) by hand on the back. It is two big tabs, about 5 minutes for 5 boards. Letting JLC fit the holder instead forces Standard PCBA for the whole order.
- **The MCU will be on the front.** Hide it in the design, for example under a collar or bandana at the bottom of the head, or in the forehead between the ears.
- **The battery must not sit behind the nose.** A coin cell and its holder right behind the touch pad act like a ground plane and kill most of the touch sensitivity. Put the cell behind the eyes/forehead and keep the nose at least 3 mm outside the holder outline, with hatched (not solid) ground near it.
- **Eye size.** 5×5 0603 LEDs at 2.2–2.5 mm pitch make each eye about 11–12 mm across. Two of those plus a gap fit across a 35 mm head.
- **Nose finish.** Under soldermask (as in the brief) is the safe choice. A bare silver HASL nose looks nicer and is more sensitive, but your finger then touches the pin's trace directly (only R11 in between), so there is more ESD risk. Copper under black soldermask with a white silkscreen highlight still reads as a nose.

## Summary

- **Everything in the brief fits the SOP-16**, with nothing to spare: 14 GPIOs = 5 rows + 5 columns + 1 touch + SWDIO + SWCLK + NRST.
- **Row MOSFETs are not needed.** The chip has 4 high-sink "COM\_L" pins rated 80 mA sink with VOL ≤ 0.4 V at 20 mA (VCC ≥ 2.7 V). Rows 1 to 4 go there. Row 5 goes on a normal pin, which is within spec (VOL ≤ 0.4 V at 8 mA). This removes 5 placements and a BOM line.
- **One resistor per column per matrix (10 total), not 50.** With 1:5 row scanning only one LED per column per matrix is ever on, so each lit LED always has its own 1 kΩ resistor. The two matrices are never paralleled directly.
- **Unique populated BOM lines: 5** (MCU, LED, 1 kΩ, 100 nF, 10 µF) **+ battery holder = 6**. Only the MCU and holder are Extended parts.
- **Biggest cost flag:** the only CR2032 SMD holder I could verify (C70377) is Extended and "Standard PCBA only". LEDs on both faces also require Standard (double-sided) PCBA. So the front/back design will be a Standard PCBA order, not Economic.

## Circuit

**Power.** BT1 (CR2032) + to VBAT, − to GND. No regulator, no reverse-protection diode (the holder is keyed by shape). C1 100 nF right at pin 8/7, C2 10 µF nearby, C3 1206 footprint left unpopulated for 47 to 100 µF if testing shows sag.

**LED matrices.** Two 5×5 grids of red 0603 LEDs. Cathodes of each row (both matrices) join on net ROWn, which the MCU pulls low to enable that row. Each MCU column pin COLn drives two resistors: Rn (1 kΩ) to the front column net COLFn and Rn+5 (1 kΩ) to the back column net COLBn. Anodes connect to their column net.

- Front: D1 to D25, D(5·(r−1)+c) at row r, column c.
- (Superseded, see Update above: eyes are no longer mirrored.) Back: D26 to D50. **The back matrix column order is mirrored** (back column c connects to COLB(6−c)), so a pattern reads the same way from behind instead of mirror-image. Skip this if you prefer mirrored.

**Touch.** PA4 → R11 (1 kΩ, same part as the column resistors so no extra line) → TOUCH\_PAD, a \~10×10 mm copper pad under soldermask. The datasheet says the Cmod capacitor is internal and optional, so no external cap. Keep 0.5 to 1 mm clearance to a hatched GND pour around it, and keep LEDs and their traces away from the opposite side of the pad (the dog's ear or forehead is a good spot).

**SWD pads.** 5 round pads (1.5 mm, 2.54 mm pitch for a pogo jig): VBAT, GND, SWDIO, SWCLK, NRST. Program with the battery removed. A programmer supplying 3.3 V into a fitted CR2032 would back-feed the coin cell.

## Pin assignment

| Pin | Name | Pin type | Net | Use |
| --- | --- | --- | --- | --- |
| 1 | PB2 | COM\_C | COL1 | column (source) |
| 2 | PA8 | COM\_C | COL2 | column |
| 3 | PA11 | COM\_L, 80 mA sink | ROW1 | row (sink) |
| 4 | PA13 | COM\_L | ROW2 | row |
| 5 | PA15 | COM\_L | ROW3 | row |
| 6 | PA14 | COM\_L | ROW4 | row |
| 7 | VSS |  | GND |  |
| 8 | VCC |  | VBAT |  |
| 9 | PF2-NRST |  | NRST | reset pad (spare touch/GPIO if ever needed) |
| 10 | PA0 | COM\_C | COL3 | column |
| 11 | PA1 | COM\_C | COL4 | column |
| 12 | PA2 | COM\_P | COL5 | column |
| 13 | PA3 | COM | ROW5 | row, normal pin |
| 14 | PF4-SWDIO |  | SWDIO | SWD (default option bytes) |
| 15 | PA4 | COM | TOUCH\_MCU | touch, TK\_IN15 |
| 16 | PF3-SWCLK |  | SWCLK | SWD (default option bytes) |

With default option bytes, SWD is on PF3/PF4 and PA13/PA14 are plain GPIO, which is what frees two of the COM\_L pins for rows. Columns can be swapped freely among pins 1, 2, 10, 11, 12 for routing; rows 1 to 4 must stay on pins 3 to 6. Every pin is touch-capable, but a pin can't be GPIO and touch at the same time, so touch needs its own pin.

**Pinout warning:** in the datasheet, the SOP-16 drawing and the pin table disagree. I used the table (it is per-pin, has one VCC/VSS, and matches the channel counts). Check against the LCSC/EasyEDA symbol and footprint before layout.

## Current and GPIO check

Datasheet limits (table 5-2, 5-24): VCC/VSS total 120 mA; per pin sink 20 mA (COM), 80 mA (COM\_L); source 20 mA (COM), 30 mA (COM\_P). Supply 1.8 to 5.5 V.

LED current with 1 kΩ, red Vf ≈ 1.75 V at \~1 mA, about 0.2 V lost in the pins:

| Cell voltage (under load) | Per LED | Worst row, 10 LEDs on |
| --- | --- | --- |
| 3.2 V (fresh) | \~1.25 mA | \~12.5 mA |
| 3.0 V | \~1.05 mA | \~10.5 mA |
| 2.7 V (sagging/aged) | \~0.75 mA | \~7.5 mA |

- **Column pins** carry at most 2 LEDs, \~2.5 mA, far under 20 mA.
- **Rows 1 to 4** carry up to \~12.5 mA on 80 mA-rated pins, VOL ≤ 0.4 V.
- **Row 5** (PA3) carries the same; spec is VOL ≤ 0.4 V at 8 mA, so expect \~0.1 to 0.2 V more drop and slightly dimmer LEDs on that row. Fix in firmware by giving row 5 a slightly longer slot.
- **Battery peak** is only over \~10 mA with a fresh cell and a full row lit. To keep ≤10 mA, cap lit LEDs per row in the animation, or PWM inside the row slot. If bring-up shows it's too bright, 1.5 kΩ is the next step (I could only verify 1 kΩ and 10 kΩ as Basic in this series).
- MCU run current is 1.7 mA typ at 24 MHz; run the animation at a lower clock.

**Brightness.** At 1:5 duty each LED averages \~0.2 mA. Fine indoors, not in daylight.

**LED colour.** Red (or orange/yellow) only. White, blue and true green need 2.7 to 3 V and will not light properly from a CR2032 through a resistor.

**Standby.** The datasheet claims whole-chip < 8 µA in low-power touch mode with touch wakeup, but gives no current table for it (Stop is 3.5 to 3.9 µA typ, Deep-stop \~2.7 µA). On a \~220 mAh CR2032, 8 µA is roughly 3 years standby; each 4 s animation costs very little. Treat < 8 µA as something to measure on the first board. In standby, drive rows high and columns low (or both low) so no LED leaks.

## BOM

| Ref | Qty | Part | LCSC | JLC type | KiCad footprint |
| --- | --- | --- | --- | --- | --- |
| U1 | 1 | PY32C682W14S7TU, SOP-16 | C52711776 | Extended | Package\_SO:SOIC-16\_3.9x9.9mm\_P1.27mm (check) |
| D1–D50 | 50 | KENTO KT-0603R red LED 0603 | C2286 | Basic | LED\_SMD:LED\_0603\_1608Metric |
| R1–R11 | 11 | UNI-ROYAL 0402WGF1001TCE 1 kΩ 1% 0402 | C11702 | Basic | Resistor\_SMD:R\_0402\_1005Metric |
| C1 | 1 | Samsung CL05B104KO5NNNC 100 nF 16 V X7R 0402 | C1525 | Basic | Capacitor\_SMD:C\_0402\_1005Metric |
| C2 | 1 | Samsung CL10A106KP8NNNC 10 µF 10 V X5R 0603 | C19702 | Basic | Capacitor\_SMD:C\_0603\_1608Metric |
| C3 | DNP | 47 to 100 µF 1206 MLCC, choose after testing | — | — | Capacitor\_SMD:C\_1206\_3216Metric |
| BT1 | 1 | Q&J CR2032-BS-6-1 SMD holder | C70377 | Extended, Standard PCBA only | import from LCSC (easyeda2kicad) |
| TP1–TP5 | — | SWD pogo pads | PCB only |  | TestPoint:TestPoint\_Pad\_D1.5mm |
| TOUCH1 | — | touch pad | PCB only |  | custom |

Placements per board: 65 (+ BT1). Extended-part fees apply to 2 lines (MCU, holder). Alternatives verified on JLC: KENTO 0805 red C84256 is not needed but is Basic if you want bigger LEDs; AO3400A (C20917, Basic, Vth ≤ 1.45 V, 48 mΩ at 2.5 V) is the MOSFET to use if you ever want a hardware row driver.

## Flags against the brief

1. **Row drivers:** not needed, see above. Recommend dropping them.
2. **Pins:** fits exactly. No spare GPIO except NRST.
3. **< 8 µA standby:** datasheet feature claim without a measured table. Also depends on Puya's touch library/SDK supporting the low-power touch-wake mode on this chip; confirm the SDK before committing.
4. **Assembly:** front/back LEDs plus the C70377 holder both push this to JLC Standard PCBA. If you want Economic PCBA, put all parts on one side and hand-solder the holder.
5. **Layout space:** a CR2032 holder is \~20 mm across. On a 35×35 mm board it will share the back with the back matrix (5×5 at 2.5 to 3 mm pitch is \~12 to 15 mm). Tight but possible; plan the dog outline around it.
6. **Resistor value:** 1 kΩ is the only sub-10 kΩ value I could confirm as Basic. 680 Ω/820 Ω/1.5 kΩ were not verified.
7. **Datasheet pinout inconsistency:** confirm pin numbers before layout.

## Firmware outline

On touch wake: switch HSI to a low clock, set rows/columns as push-pull outputs, scan rows at ≥ 100 Hz frame (≈ 2 ms per row), run the animation 3 to 5 s, then set all LED pins to the off state, re-arm the touch low-power scan, and enter Stop. Keep BOR low or off so battery sag during the animation doesn't reset the chip (POR/PDR is 1.6 to 1.8 V).
