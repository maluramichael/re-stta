"""Prüft die erwarteten Bytes aller D3D_HOOK-Einträge in src/d3d gegen die Original-D3D.dll (ohne Spielstart).

Die Datei auf der Platte liegt an ihrer Vorzugsbasis 0x10000000, die Adressen im Code sind Ghidra-Adressen;
der Vergleich ist darum direkt. Zur Laufzeit korrigiert src/d3d/hook.cpp die Bytes um die Ladeverschiebung.
Aufruf: uv run --no-project python -I tools/check_d3d_hooks.py [--dll <D3D.dll>] [--show 0x10003ea0 ...]
"""

from __future__ import annotations

import argparse
import csv
import re
import struct
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
DLL = Path(__file__).resolve().parents[2] / "stta-community-patch/work/nvidia/D3D.dll")
HOOK = re.compile(r'D3D_HOOK\(\s*0x([0-9a-fA-F]+)\s*,\s*(\w+)\s*,\s*"([0-9a-fA-F ]+)"\s*\)')


def reader(path: Path):
    d = path.read_bytes()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
    nsec = struct.unpack_from("<H", d, pe + 6)[0]
    s = pe + 24 + struct.unpack_from("<H", d, pe + 20)[0]
    secs = [struct.unpack_from("<8sIIII", d, s + 40 * i)[1:] for i in range(nsec)]

    def read(va: int, n: int) -> bytes:
        for vs, rva, rs, rp in secs:
            if rva <= va - base < rva + rs:
                o = va - base - rva + rp
                return d[o : o + n]
        raise ValueError(f"{va:#x} liegt in keinem Abschnitt")

    return read


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--dll", type=Path, default=DLL)
    ap.add_argument("--show", nargs="*", default=[])
    a = ap.parse_args()
    read = reader(a.dll)
    if a.show:
        for s in a.show:
            print(s, read(int(s, 16), 16).hex(" "))
        return 0
    # Weniger als 5 erwartete Bytes nur für Fragmente, die ganz angegeben sind (Größe laut Ghidra-Funktionsliste).
    with open(REPO / "progress/nvidia-D3D-functions.csv", encoding="utf-8") as fh:
        sizes = {int(r["adresse"], 16): int(r["bytes"]) for r in csv.DictReader(fh)}
    bad = seen = 0
    for f in sorted((REPO / "src/d3d").rglob("*.cpp")):
        for m in HOOK.finditer(f.read_text(encoding="utf-8")):
            va, name, want = int(m.group(1), 16), m.group(2), bytes.fromhex(m.group(3).replace(" ", ""))
            seen += 1
            got = read(va, len(want))
            if (len(want) < 5 and sizes.get(va) != len(want)) or got != want:
                bad += 1
                print(f"FALSCH {va:#x} {name}: erwartet {want.hex(' ')}, Original {got.hex(' ')} ({f.name})")
    print("alle D3D-Hooks passen" if not bad else f"{bad} von {seen} D3D-Hooks falsch", f"({seen} geprüft)")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
