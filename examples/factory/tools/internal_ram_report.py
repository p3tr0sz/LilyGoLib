#!/usr/bin/env python3
"""List the static symbols that sit in the ESP32-S3's internal DRAM, largest first.

Reads the firmware ELF with xtensa-esp32s3-elf-nm and keeps the symbols in internal
DRAM (0x3FC88000-0x3FD00000) of at least --min bytes (1024 by default): the candidates
to move to PSRAM (psram_static.h) or to allocate only while an app holds them
(docs/app-lifecycle-plan.md). Task stacks are not static and don't show up here.

Usage: internal_ram_report.py [--elf firmware.elf] [--nm xtensa-esp32s3-elf-nm] [--min 1024]
"""
import argparse
import os
import subprocess
import sys
from pathlib import Path

DRAM_START = 0x3FC88000
DRAM_END = 0x3FD00000

HERE = Path(__file__).resolve()
DEFAULT_ELF = HERE.parents[4] / "LilyGoLib-PlatformIO/.pio/build/twatch_ultra/firmware.elf"
DEFAULT_NM = Path.home() / ".platformio/packages/toolchain-xtensa-esp32s3/bin/xtensa-esp32s3-elf-nm"


def dram_symbols(nm, elf):
    """(size, type, name) for every sized symbol whose address is in internal DRAM."""
    out = subprocess.run([str(nm), "-S", "--size-sort", "-C", str(elf)],
                         check=True, capture_output=True, text=True).stdout
    symbols = []
    for line in out.splitlines():
        parts = line.split(maxsplit=3)
        if len(parts) < 4:
            continue
        address, size, kind, name = parts
        try:
            address, size = int(address, 16), int(size, 16)
        except ValueError:
            continue
        if DRAM_START <= address < DRAM_END:
            symbols.append((size, kind, name))
    symbols.sort(reverse=True)
    return symbols


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--elf", default=str(DEFAULT_ELF))
    parser.add_argument("--nm", default=os.environ.get("XTENSA_NM", str(DEFAULT_NM)))
    parser.add_argument("--min", type=int, default=1024, help="smallest symbol to list, bytes")
    args = parser.parse_args()

    for path, what in ((args.elf, "ELF"), (args.nm, "nm")):
        if not Path(path).exists():
            sys.exit(f"{what} not found: {path}")

    symbols = dram_symbols(args.nm, args.elf)
    listed = [s for s in symbols if s[0] >= args.min]
    for size, kind, name in listed:
        print(f"{size:8d}  {kind}  {name}")
    total = sum(s[0] for s in symbols)
    listed_total = sum(s[0] for s in listed)
    print(f"\n{len(listed)} symbols of {args.min} B or more: {listed_total / 1024:.1f} KB"
          f" of {total / 1024:.1f} KB static data in internal DRAM ({len(symbols)} symbols)")


if __name__ == "__main__":
    main()
