# Blinkendog

A dog-shaped PCB for a Christmas giveaway. Boop the nose and the dog's two LED eyes animate, then it falls asleep. It runs from a CR2032 coin cell.

| Folder | What it is |
| --- | --- |
| `boards/blinkendog/` | KiCad project: schematic and board, the source of truth |
| `firmware/` | PY32C682 firmware: animations, touch, sleep, J-Link flashing (see its README) |
| `mfg/20261124-0239/` | Manufacturing files as ordered: gerbers, BOM, positions, manifest |
| `design/` | Planning inputs from before the KiCad build: circuit notes, pup concepts, outlines, LED placements |
| `graphics.svg` | Inkscape drawing of the shiba, added during the board build for its outline and art |

## Design decisions

### The dog

- **The pup is a sitting shiba with a yellow bandana,** front-facing and full-body. It replaces the six pups in `design/`.
- **The board follows the dog's outline:** 81 × 96.67 mm, 2 layers, 1.6 mm FR-4, 1 oz copper, lead-free HASL.
- **Black soldermask with white silkscreen.** The art is drawn with the fab layers: white silkscreen for the light fur, copper under the mask for shading, and mask openings (bare HASL) for the highlights.
- **The eyes are the LEDs and the nose is the touch pad.** There is no hang hole on the final board.

### Assembly

- **Two-sided assembly.** The front carries only the LEDs and the art. The MCU, all passives, the pogo pads and the coin cell holder are on the back. The holder requires the fab's two-sided (Standard) assembly anyway.
- **Ordered:** 5 boards, all 5 assembled, generated on 2026-11-24 (`mfg/20261124-0239/`).
- **The coin cell sits in the lower body,** well away from the nose, so the cell and holder don't swamp the touch sensing.

### Circuit

- **MCU: PY32C682W14S7TU** (SOP-16, the fab's part C52711776), run straight from the cell.
  - There is no regulator and no reverse-polarity diode; the holder is keyed.
  - All 14 GPIOs are used: 5 rows, 5 columns, touch, SWDIO, SWCLK, NRST.
  - The PY32C682 is the same die as Puya's PY32T020 touch MCU. The firmware uses the T020 register map and Puya's own PY32C682 flash loader.
- **Decoupling:** C1 100 nF (0402) at the supply pins and C2 10 µF (0603). C3 47 µF (1206) has a footprint but is **not fitted**; fit it if the cell sags under LED load.
- **LEDs: 42 × yellow 0805**, KENTO KT-0805Y (the fab's C2296, a Basic part). They replace the planned red 0603.
  - Yellow keeps Vf around 2 V, which works from a coin cell through a resistor.
  - The LED footprint has no silkscreen, so it doesn't clutter the art.
- **Two 5×5 multiplexed matrices, one per eye.** Rows are shared cathodes, sunk by the MCU's 80 mA COM_L pins (ROW1–4) and PA3 (ROW5). There are no row MOSFETs.
  - Each column pin drives two 1 kΩ resistors, one per eye: R1–R5 go to the left eye, R6–R10 to the right.
  - **Because the eyes share rows and column pins, both always show the same image.** A wink is impossible.
- **Round eyes.** The four corner LEDs of each matrix are left out (no cheek/blush LEDs), so each eye is a 3-5-5-5-3 disc of 21 LEDs. D1, D5, D21, D25, D26, D30, D46 and D50 don't exist.
- **LED grid:** 2.54 mm pitch, every LED turned 45°, eye centres about 23 mm apart.
  - Both matrices sit rotated 180°: matrix row 1 is the bottom row and column 1 is on the viewer's right.
  - The firmware flips the image (`FLIP_X` / `FLIP_Y` in `firmware/src/board.h`).
- **Touch:** PA4 → R11 1 kΩ → TOUCH1, a 10 mm round pad on F.Cu under the soldermask.
  - A keep-out on B.Cu ("KO Touch") keeps the ground pour out from behind the nose.
- **Programming:** TP1–TP5 are 1.5 mm pogo pads at 2.54 mm pitch: VBAT, GND, SWDIO, SWCLK, NRST.
- **Resistors:** 1 kΩ throughout (11 × 0402, the fab's C11702, Basic). LED current is about 1 mA per LED at 1/5 duty.

### Layout

- **The back has a GND pour** with 0.5 mm clearance, cut away behind the nose.
- **Rules:** default net class 0.2 mm track and 0.2 mm clearance. Vias are 0.6 mm with a 0.3 mm drill. Copper stays 0.5 mm from the board edge.
- **Routing:** each eye's column nets drop to the back through a column of vias between the LEDs. Rows and columns then run on the back to U1, which sits below the head.
- **MCU footprint:** U1 uses an SOP-16 footprint imported from the fab's library. The schematic follows the datasheet's pin table. The firmware's pin map was checked against the schematic netlist.

### Firmware

See [`firmware/README.md`](firmware/README.md). In short:

- **Boop:** one of 6 random animations plays (Blink, Surprised, Happy squint, Look around, Heart eyes, Dizzy spiral), never the same twice in a row, then always Sleepy.
- **Easter egg:** a second boop during an animation brings up Heart eyes.
- **Power-on:** an LED sweep (also an orientation and soldering test), then Sparkle.
- **Sleep:** the chip sits in Stop mode and checks the nose 10 times a second, for an expected ~5 µA.
- **Touch is done in software** (pad charge time) instead of Puya's closed touch library.
- **Flashing:** J-Link with Puya's official PY32C682 flash loader (`python firmware/tools/jlink/jlink.py setup`).

## Still open

1. **Standby current:** measure on the first board (target ~5 µA).
2. **Brightness:** change R1–R10 to 1.5 kΩ, or lower `BRIGHTNESS` in the firmware, if the eyes are too bright or draw too much from the cell.
3. **Touch sensitivity:** tune with the `make TOUCH_DEBUG=1` build on real boards.
4. **C3:** fit it only if the cell voltage sags during animations.

## Planning inputs (`design/`)

These are kept for reference. They predate the decisions above, so where they disagree (red 0603 LEDs, 50 LEDs, mirrored matrices, the six pup outlines, the hang hole), this README and the KiCad files win.

| Path | What it is |
| --- | --- |
| `design/circuit/circuit-pinout-bom.md` | Original circuit write-up: power, LED matrix, touch, SWD, pin table, current budget |
| `design/circuit/netlist.csv`, `pins.csv`, `bom.csv` | Machine-readable versions of the above |
| `design/concepts/boop-pup-concepts.html` | Interactive concept page with the six earlier pups |
| `design/artwork/`, `design/outlines/`, `design/placement/` | Earlier pup art, outlines and LED placements |
| `design/references/` | Style references |
