"""Prüft die erwarteten Bytes aller RE_HOOK-Einträge gegen die Original-Exe, ohne das Spiel zu starten.

Meldet je Hook "ok" oder die tatsächlichen Bytes. Mit --show 0x401730 0x53c0c0 ... werden nur die ersten Bytes
der genannten Adressen ausgegeben (zum Ausfüllen neuer RE_HOOK-Zeilen).

Aufruf: uv run --no-project python -I tools/check_hooks.py [--show 0xADR ...]
"""

from __future__ import annotations

import argparse
import csv
import re
import struct
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
EXE = Path(__file__).resolve().parents[2] / "stta-community-patch/work/nvidia/StarshipTroopers.exe")
HOOK = re.compile(r'RE_HOOK\(\s*(0x[0-9a-fA-F]+)\s*,\s*(\w+)\s*,\s*"([0-9a-fA-F ]+)"\s*\)')


def loader(path: Path):
    d = path.read_bytes()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
    sec = pe + 24 + struct.unpack_from("<H", d, pe + 20)[0]
    count = struct.unpack_from("<H", d, pe + 6)[0]
    sections = [struct.unpack_from("<8sIIII", d, sec + 40 * i) for i in range(count)]

    def read(va: int, n: int) -> bytes:
        rva = va - base
        for _, _, start, rsize, raw in sections:
            if start <= rva < start + rsize:
                return d[rva - start + raw : rva - start + raw + n]
        raise ValueError(hex(va))

    return read


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--show", nargs="*", help="nur Bytes dieser Adressen zeigen")
    ap.add_argument("--exe", type=Path, default=EXE)
    args = ap.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")
    read = loader(args.exe)
    if args.show:
        for a in args.show:
            print(a, read(int(a, 16), 12).hex(" "))
        return 0
    # Größe je Funktion laut Ghidra: weniger als 5 erwartete Bytes nur für Fragmente, die genau so lang sind
    with open(REPO / "progress/nvidia-StarshipTroopers-functions.csv", encoding="utf-8") as f:
        sizes = {int(r["adresse"], 16): int(r["bytes"]) for r in csv.DictReader(f)}
    bad = 0
    for src in sorted((REPO / "src" / "re" / "game").glob("*.cpp")):
        for addr, name, want in HOOK.findall(src.read_text(encoding="utf-8")):
            exp = bytes.fromhex(want.replace(" ", ""))
            got = read(int(addr, 16), len(exp))
            if len(exp) < 5 and sizes.get(int(addr, 16)) != len(exp):
                print(f"FEHLER {name} {addr}: weniger als 5 Bytes (nur für ein Fragment erlaubt, das ganz angegeben ist)")
                bad += 1
            elif got != exp:
                print(f"FEHLER {name} {addr}: erwartet {exp.hex(' ')}, Exe hat {got.hex(' ')}")
                bad += 1
    print("alle Hooks passen" if not bad else f"{bad} Hooks passen nicht")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
