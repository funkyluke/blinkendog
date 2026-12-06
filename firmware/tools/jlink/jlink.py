#!/usr/bin/env python3
"""J-Link helper for the Blinkendog (PY32C682).

  python tools/jlink/jlink.py setup           install the PY32C682 device into J-Link (once)
  python tools/jlink/jlink.py flash [--erase] flash build/blinkendog.hex and run it
  python tools/jlink/jlink.py dbg [--watch]   read the firmware's g_dbg struct (use a
                                              TOUCH_DEBUG or DEBUG_IN_STOP build)

J-Link doesn't know the PY32C682, but Puya's PY32T0xx device pack ships a flash
loader for it (PY32C682xx_16.FLM; the C682 is the same die as the PY32T020).
`setup` downloads that pack from Puya and registers the device as "PY32C682"
in %APPDATA%/SEGGER/JLinkDevices, where every J-Link tool (Commander, GDB
Server, Ozone) finds it.

Options: --speed kHz (default 1000), --jlink path/to/JLink.exe
"""
import argparse
import glob
import io
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import urllib.request
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
FW = os.path.normpath(os.path.join(HERE, "..", ".."))
PACK_URL = "https://www.puyasemi.com/uploadfiles/Puya.PY32T0xx_DFP.1.0.7.pack"
FLM_IN_PACK = "CMSIS/Flash/PY32C682xx_16.FLM"
DEVICE = "PY32C682"

DEVICE_XML = """<DataBase>
  <!-- Blinkendog: PY32C682 (16 KB flash, 2 KB RAM). Loader from Puya's PY32T0xx DFP. -->
  <Device>
    <ChipInfo Vendor="Puya" Name="PY32C682" Core="JLINK_CORE_CORTEX_M0"
              WorkRAMAddr="0x20000000" WorkRAMSize="0x800" />
    <FlashBankInfo Name="Internal Flash" BaseAddr="0x08000000" MaxSize="0x4000"
                   Loader="PY32C682xx_16.FLM" LoaderType="FLASH_ALGO_TYPE_OPEN"
                   AlwaysPresent="1" />
  </Device>
</DataBase>
"""


def devices_dir():
    appdata = os.environ.get("APPDATA") or os.path.expanduser("~/.config")
    return os.path.join(appdata, "SEGGER", "JLinkDevices", "Puya", DEVICE)


def find_jlink(explicit):
    if explicit:
        return explicit
    for name in ("JLink.exe", "JLinkExe"):
        p = shutil.which(name)
        if p:
            return p
    cands = sorted(glob.glob(r"C:\Program Files*\SEGGER\JLink*\JLink.exe"))
    if cands:
        return cands[-1]                      # newest version folder
    sys.exit("JLink.exe not found. Install the J-Link Software Pack from "
             "segger.com/downloads/jlink, or pass --jlink <path>.")


def cmd_setup(args):
    print(f"Downloading {PACK_URL} ...")
    req = urllib.request.Request(PACK_URL, headers={"User-Agent": "Mozilla/5.0"})
    data = urllib.request.urlopen(req, timeout=120).read()
    flm = zipfile.ZipFile(io.BytesIO(data)).read(FLM_IN_PACK)
    if flm[:4] != b"\x7fELF":
        sys.exit("The pack's FLM is not an ELF file; aborting.")
    d = devices_dir()
    os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, "PY32C682xx_16.FLM"), "wb") as f:
        f.write(flm)
    with open(os.path.join(d, "PY32C682.xml"), "w") as f:
        f.write(DEVICE_XML)
    print(f"Installed device '{DEVICE}' in {d}")


def run_commander(jlink, speed, lines):
    script = "\n".join(["si SWD", f"speed {speed}", f"device {DEVICE}", "connect"] + lines + ["q"])
    with tempfile.NamedTemporaryFile("w", suffix=".jlink", delete=False) as f:
        f.write(script + "\n")
        path = f.name
    try:
        r = subprocess.run([jlink, "-nogui", "1", "-ExitOnError", "1", "-CommandFile", path],
                           capture_output=True, text=True)
    finally:
        os.unlink(path)
    return r.returncode, r.stdout + r.stderr


def cmd_flash(args):
    if not os.path.isdir(devices_dir()):
        cmd_setup(args)
    hexfile = os.path.join(FW, "build", "blinkendog.hex")
    if not os.path.exists(hexfile):
        sys.exit("build/blinkendog.hex missing: run make first.")
    lines = ["r", "h"]
    if args.erase:
        lines.append("erase")
    lines += [f"loadfile {hexfile}", "verifybin " + hexfile.replace(".hex", ".bin") + " 0x08000000",
              "r", "g"]
    rc, out = run_commander(find_jlink(args.jlink), args.speed, lines)
    keep = [l for l in out.splitlines()
            if re.search(r"(error|fail|O\.K\.|Verify|Found|VTref|Cortex|Flash download|Programming)", l, re.I)]
    print("\n".join(keep) or out)
    if rc != 0 or re.search(r"\b(error|failed)\b", out, re.I):
        print("\nFlashing FAILED. Things to try: --speed 100; check wiring (VTref, GND, "
              "SWDIO, SWCLK, NRST); while the dog sleeps SWD is off, so re-insert the "
              "battery and flash within the first ~8 s.")
        sys.exit(1)
    print("\nFlashed and running.")


def elf_symbol(name):
    nm = shutil.which("arm-none-eabi-nm") or "arm-none-eabi-nm"
    out = subprocess.run([nm, os.path.join(FW, "build", "blinkendog.elf")],
                         capture_output=True, text=True).stdout
    m = re.search(r"^([0-9a-f]{8}) \w " + re.escape(name) + "$", out, re.M)
    if not m:
        sys.exit(f"{name} not found in build/blinkendog.elf")
    return int(m.group(1), 16)


def cmd_dbg(args):
    addr = elf_symbol("g_dbg")
    jlink = find_jlink(args.jlink)
    while True:
        rc, out = run_commander(jlink, args.speed, [f"mem8 0x{addr:08X} 20"])
        # Commander prints 16 bytes per line: gather the lines from addr on.
        hexs = "".join(h.replace(" ", "") for h in
                       re.findall(r"^[0-9A-F]{8} = ((?:[0-9A-F]{2} ?)+)", out, re.M))
        i = out.find(f"{addr:08X} = ")
        if i < 0 or len(hexs) < 40:
            print(out)
            sys.exit("Could not read g_dbg (is the dog asleep? use a TOUCH_DEBUG build).")
        b = bytes.fromhex(hexs[:40])
        # dbg_t in src/hw.h: u32 hclk, i8 irqn, u8 method, u16 raw, base, thr, u32 wakes, boops
        hclk, irqn, meth, raw, base, thr, wakes, boops = struct.unpack_from("<IbBHHHII", b, 0)
        print(f"hclk={hclk/1e6:.2f} MHz  rtc_irq={irqn}  touch_method={meth}  "
              f"touch raw={raw} base={base} thr={thr} (signal {raw - base:+d})  "
              f"wakes={wakes} boops={boops}")
        if not args.watch:
            break


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("command", choices=["setup", "flash", "dbg"])
    ap.add_argument("--erase", action="store_true", help="mass-erase before flashing")
    ap.add_argument("--watch", action="store_true", help="dbg: keep reading")
    ap.add_argument("--speed", type=int, default=1000, help="SWD clock in kHz")
    ap.add_argument("--jlink", help="path to JLink.exe")
    args = ap.parse_args()
    {"setup": cmd_setup, "flash": cmd_flash, "dbg": cmd_dbg}[args.command](args)


if __name__ == "__main__":
    main()
