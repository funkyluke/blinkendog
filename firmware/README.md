# Blinkendog firmware

Bare-metal C for the PY32C682 (Cortex-M0+, 16 KB flash, 2 KB RAM). No vendor HAL. It needs only `arm-none-eabi-gcc` and `make`.

## What it does

| When | What the eyes do |
| --- | --- |
| Battery inserted | LED sweep (every LED once, from the top-left) → Sparkle → Sleepy → sleep |
| Boop | One of 9 random animations, never the same one twice in a row: Blink, Surprised, Happy squint, Look around, Heart eyes, Dizzy (a 2×2 pupil spinning in and winding down), Sparkle, Glance (a 2×2 pupil looks left and right twice, then ^^), Dark glance (the same with a dark pupil on a bright eye; its Sleepy keeps the dark pupil). Then always Sleepy → sleep. |
| Boop again during the animation | Heart eyes play next (easter egg). A boop during Sleepy also brings the hearts back. |
| Finger held on the nose | Nothing more happens until the finger is lifted. After 20 s the touch is treated as normal (for example, the dog lying on metal). |

**Both eyes always show the same image.** On the board, the rows and the column pins are shared between the eyes: each column pin drives Rn for the left eye and Rn+5 for the right. That makes **Wink** and opposite-spinning spirals impossible in firmware.

Each eye is the 21-LED disc of the 5×5 matrix (the four corners have no LED). Drawing code uses front-view coordinates. `src/board.h` maps them to the matrix, which is rotated 180° on this board.

## Build

```
make                    # build/blinkendog.hex / .bin / .elf
make TOUCH_DEBUG=1      # bring-up: the eyes show the touch signal, never sleeps
make BRIGHTNESS=160     # dimmer (0..255)
make TOUCH_THR_DIV=12   # more sensitive touch (default 8; bigger = more sensitive)
make DEBUG_IN_STOP=1    # keep SWD working while asleep (more current)
```

Toolchain on this PC: Arm GNU Toolchain 14.2 (`C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin`) and ezwinports make (winget). Open a new terminal after installing them so PATH picks them up.

Preview the animations without hardware (runs the real `anim.c` on the PC):

```
cd tools/preview
python -m ziglang cc -O1 -I../../src sim.c -o sim.exe
./sim.exe > frames.txt && python render.py frames.txt out
```

## Flashing (J-Link)

J-Link doesn't support the PY32C682 out of the box. Puya's PY32T0xx device pack ships the flash loader for it (`PY32C682xx_16.FLM`; the C682 is the same die as the PY32T020). The setup step downloads that pack from Puya and registers a `PY32C682` device with J-Link:

```
python tools/jlink/jlink.py setup         # once per PC (already done on this one)
make && python tools/jlink/jlink.py flash # flash build/blinkendog.hex, verify, run
python tools/jlink/jlink.py flash --erase # mass-erase first
python tools/jlink/jlink.py dbg --watch   # live g_dbg readout (TOUCH_DEBUG build)
```

It needs the J-Link Software Pack from segger.com (it isn't on winget). The device is also visible to J-Link GDB Server and Ozone as `PY32C682`.

**Wiring to the pogo pads:**

| Pad | J-Link Ultra (20-pin) | ST-Link V2 clone with J-Link OB firmware |
| --- | --- | --- |
| TP1 VBAT | pin 1 VTref (sense only) | 3.3V out, **battery removed** |
| TP2 GND | pin 4 (any GND) | GND |
| TP3 SWDIO | pin 7 | SWDIO |
| TP4 SWCLK | pin 9 | SWCLK |
| TP5 NRST | pin 15 RESET | RST |

With the J-Link Ultra, leave the **battery in**: the board runs from the coin cell, and J-Link only senses the voltage on VTref. The Ultra can't supply 3.3 V. The clone does the opposite: it powers the board itself, so take the battery out, or the 3.3 V supply back-feeds the cell.

SWD is off while the dog sleeps (Stop mode). The firmware stays awake for ~8 s after power-on (the sweep and sparkle), so re-insert the battery and flash within that window. A `make DEBUG_IN_STOP=1` or `TOUCH_DEBUG=1` build keeps SWD available all the time. If the connection is flaky, try `--speed 100`.

## Bring-up checklist (first board)

1. **Flash a normal build.** On power-on, the LED sweep must start at the **top-left** LED of each eye and go across, row by row. If it starts elsewhere, flip `FLIP_X` / `FLIP_Y` in `src/board.h`. A dark LED in the sweep is a soldering problem.
2. **Touch.** Flash `make TOUCH_DEBUG=1`. With no finger the eyes are dark. Approaching the nose fills the rows from the bottom, and touching lights the full eye. If a touch doesn't fill the eye, raise `TOUCH_THR_DIV`. If the eye fills with no finger, lower it.
3. **Sleep current.** Flash the normal build, wait for the dog to fall asleep, then measure the battery current. Expect about 5 µA (3.9 µA Stop + ~1.5 µA for checking the nose 10×/s).
4. **With a debugger attached**, the `g_dbg` struct shows what the firmware found:
   - `hclk_hz`: measured core clock. Expect ~24 MHz.
   - `rtc_irqn`: RTC interrupt number. Expect 2.
   - `touch_method`: 1 = TIM1 capture, 2 = pin-polling fallback.
   - `touch_raw` / `touch_base` / `touch_thr`: touch reading, baseline and threshold.
   - `wakes`, `boops`: counters.

## Guesses that bring-up confirms

Puya hasn't published a reference manual or SDK for the PY32C682. Puya's device pack shows it is the same die as the PY32T020 (both use the "068" flash loader), so this code uses the T020's register header (`vendor/puya`, BSD-3). The T020's peripheral addresses, including the touch block at 0x40003800, match the C682 datasheet. Where the details are unknown, the firmware measures or falls back instead of guessing:

| Unknown | How the firmware handles it |
| --- | --- |
| Core clock after reset | Measured against the 32 kHz LSI at boot (`hclk_hz`) |
| RTC interrupt number | Found at boot by watching which interrupt goes pending (`rtc_irqn`) |
| TIM1 capture on PA4 (AF2 per the datasheet table) | If capture never fires, falls back to polling the pin (`touch_method` = 2) |
| Puya's low-power touch library (closed; published for the PY32T020, not the C682) | Not used yet; it might run on the shared die later. Touch is measured as the pad's charge time through the internal pull-up while the chip wakes from Stop 10× a second on the RTC. |

## Files

| File | What it is |
| --- | --- |
| `src/main.c` | State machine: power-on, boop → animation → sleepy → Stop |
| `src/anim.c` | The animations (20 ms steps, front-view 5×5 image) |
| `src/display.c` | LED multiplexing from SysTick, 6-bit PWM per LED with gamma, ~317 Hz refresh |
| `src/touch.c` | Nose sensing, baseline tracking, stuck-touch recovery |
| `src/hw.c` | GPIO, LSI/RTC wake timer, Stop mode, clock measurement, RNG |
| `src/board.h` | Pin map and eye orientation |
| `src/config.h` | Tunables |
| `py32c682.ld`, `src/startup.c` | Linker script and vector table |
| `tools/preview/` | PC simulator and GIF renderer for the animations |
