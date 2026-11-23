# Blinkendog: design inputs for the KiCad build

A dog-shaped PCB Christmas giveaway. A CR2032 powers a PY32C682 MCU that animates two "eyes" made of red/orange/yellow 0603 LEDs when you touch ("boop") the dog's nose. The `design/` folder holds everything worked out so far in the planning project. Use it as the input for the KiCad project in `boards/blinkendog/` (see `.backplane/intent.md`).

**Not decided yet: which puppy.** Luke hasn't picked the final artwork. The circuit is the same for all of them, so the schematic can be drawn now. Only the board outline, LED coordinates and silkscreen/mask art depend on the pup. Scout, Doge and Corgi (the side-on poses) are the newest round. Patch, Pepper and Holly are the earlier front-facing set.

## Files

| Path | What it is |
| --- | --- |
| `design/circuit/circuit-pinout-bom.md` | Full circuit write-up: power, LED matrix, touch, SWD, pin table, current budget, BOM rationale, firmware outline. Read the **Update** section first. It supersedes the old "back matrix, mirrored" text further down. |
| `design/circuit/netlist.csv` | `Ref,Pin,Net` for every connection. Use it as the source of truth for the schematic. |
| `design/circuit/pins.csv` | MCU pin map: pin number, port name, IO type, net, function, touch channel. |
| `design/circuit/bom.csv` | BOM with value, KiCad footprint, LCSC number, MPN and JLC Basic/Extended status. |
| `design/concepts/boop-pup-concepts.html` | Interactive concept page (open in a browser). All six pups drawn to scale in mm, with animated eyes and colour notes. The JS in it is the master source for every shape and coordinate below. |
| `design/artwork/<pup>.svg` | Static full-colour render of each pup, 1 unit = 1 mm, eyes in the "idle" frame. This is the visual reference for the mask/silk/copper/HASL art. It is **not** split into fab layers yet. |
| `design/outlines/<pup>-outline.svg` | Board outline for Edge.Cuts: one merged polygon (`#edge`), the hang hole (`#hang-hole`, 2.2 mm) and the nose touch-pad area (`#nose-touch-pad`). 1 unit = 1 mm, same coordinates as the artwork. |
| `design/placement/<pup>-led-placement.csv` | X/Y (mm, SVG coordinates so Y points down, matching KiCad) and rotation for D1–D50, plus the TOUCH1 centroid and hang-hole centre. |
| `design/references/uploaded-reference-*.png` | Images Luke uploaded to the project as style references. |

## Circuit in short

- **MCU** U1 PY32C682W14S7TU, SOP-16 (LCSC C52711776). All 14 GPIOs are used: 5 rows, 5 columns, touch, SWDIO, SWCLK, NRST.
- **Power**: CR2032 straight to VBAT, no regulator, no reverse diode. C1 100 nF at pins 7/8, C2 10 µF, C3 1206 footprint left DNP for 47–100 µF.
- **LEDs**: two 5×5 multiplexed eyes, 50 × red 0603 (C2286). Rows ROW1–5 are cathodes shared by both eyes and sunk by the MCU (rows 1–4 on the 80 mA COM_L pins 3–6, which must stay there). Each column pin COLn drives two 1 kΩ resistors: Rn to COLLn (left eye, D1–D25) and R(n+5) to COLRn (right eye, D26–D50). No row MOSFETs.
- **LED numbering**: left eye D(1 + 5·(row−1) + (col−1)), right eye the same plus 25. Both eyes face the same way, with no mirroring.
- **Touch**: PA4 → R11 1 kΩ → TOUCH_PAD (nose), copper under soldermask. Use a hatched GND pour with 0.5–1 mm clearance. No solid ground, battery or LED traces behind the nose.
- **SWD**: TP1–TP5, 1.5 mm round pogo pads at 2.54 mm pitch (VBAT, GND, SWDIO, SWCLK, NRST). Program with the battery out.

## Key layout decisions (from the artwork round)

- **Round eyes.** Each eye keeps the 5×5 electrical matrix. The four corner LEDs (matrix positions r1c1, r1c5, r5c1, r5c5, i.e. D1, D5, D21, D25 and D26, D30, D46, D50) are moved off the eye down to the cheek, so each eye is a 3-5-5-5-3 disc of 21 LEDs plus 4 "blush" LEDs. The placement CSVs already include this. Role column = `cheek`.
- **LED grid.** 2.6 mm pitch, every LED rotated 45°. This pitch clears the stock `LED_0603_1608Metric` footprint. Eye centres are (25.5, 31) and (46.5, 31) before any head tilt, and each eye disc is r = 9 mm.
- **Side-on pups (Scout, Doge, Corgi).** The head is rotated −14° about (36, 31) and moved +4 mm in X (`translate(40 31) rotate(-14) translate(-36 -31)`). LEDs, nose pad and hang hole turn with the head, so their rotation in the CSV is 31° (45 − 14).
- **Board size.** About 60–69 × 78–87 mm depending on the pup (concept page says ~70–75 × 80 mm). The concept drawings add a ~0.55 mm decorative edge stroke that isn't in the outline SVGs.
- **Front = LEDs and art only, back = MCU + passives + coin cell.** That's the artwork thread's plan: CR2032 holder in the belly, MCU and pogo pads behind the eyes, a keep-out behind the nose. The concept page has a back-view sketch.
- **Decorative copper.** The side-on pups use traces under the mask, plated vias as "whisker freckles", thin exposed-HASL contour lines, and a HASL tag or bow tie. Mask colour per pup: Scout black, Doge yellow, Corgi red, Patch white, Pepper black, Holly red, all with white silk.

## Open points

1. **Pick the pup.** Until then, any outline is a placeholder.
2. **Front-only vs two-sided assembly (conflict to resolve).** The circuit doc suggests putting the MCU, LEDs and passives all on the front for JLC *Economic* PCBA and hand-soldering the battery holder on the back. The artwork round instead put the MCU and passives on the back next to the holder. That's cleaner looking, but it needs *Standard* (two-sided) PCBA, which the C70377 holder forces anyway if JLC fits it. Confirm with Luke before placing U1.
3. **Verify the SOP-16 pinout/footprint.** The datasheet drawing and pin table disagree. `pins.csv` follows the table. Check it against the LCSC/EasyEDA symbol and footprint for C52711776, e.g. via `easyeda2kicad`.
4. **CR2032 holder footprint.** Import C70377 from LCSC (easyeda2kicad). Keep the nose pad at least 3 mm outside the holder outline.
5. **Standby current.** The datasheet claims < 8 µA in low-power touch mode, but without a measured table. Measure it on the first board, and check that the Puya SDK supports touch wake on this part.
6. **Resistor value.** 1 kΩ is the only verified JLC Basic value under 10 kΩ. Go to 1.5 kΩ if bring-up shows the LEDs are too bright.
7. **Fab layers for the art.** The artwork SVGs still need splitting into F.Mask openings, F.Silkscreen, F.Cu decorative copper and HASL areas for the chosen pup.
8. **LED colour.** Red is in the BOM. The concepts suggest orange or yellow on some pups. Any colour with Vf ≈ 2 V works, but not white, blue or green.
