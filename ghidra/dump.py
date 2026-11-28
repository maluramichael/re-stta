"""Disassembly und Decompilat von Funktionen aus dem eigenen Projekt (work/ghidra/re-stta) ausgeben.

Aufruf:
  uv run --no-project python -I ghidra/dump.py 0x401730 0x4017d0
  uv run --no-project python -I ghidra/dump.py callees:0x534830 --modul D3D --out work/dump.txt

Öffnet das Projekt read-only, ändert nichts. Ausgabe standardmäßig nach work/dump.txt und auf stdout.
"""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
GHIDRA = Path("C:/tools/ghidra_12.1.4_PUBLIC/support/analyzeHeadless.bat")
PROGRAMS = {"StarshipTroopers": "StarshipTroopers.exe", "D3D": "D3D.dll"}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("addr", nargs="+", help="0x-Adressen, optional mit callees: oder refs: davor")
    ap.add_argument("--modul", default="StarshipTroopers", choices=sorted(PROGRAMS))
    ap.add_argument("--stand", default="nvidia")
    ap.add_argument("--out", type=Path, default=REPO / "work" / "dump.txt")
    ap.add_argument("--quiet", action="store_true", help="nicht auf stdout ausgeben")
    args = ap.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")

    out = args.out.resolve()
    out.parent.mkdir(parents=True, exist_ok=True)
    if out.exists():
        out.unlink()
    cmd = [
        str(GHIDRA), str(REPO / "work" / "ghidra"), f"re-stta/{args.stand}",
        "-process", PROGRAMS[args.modul], "-readOnly", "-noanalysis",
        "-scriptPath", str(REPO / "ghidra"),
        "-postScript", "DumpFunctions.java", str(out), *args.addr,
    ]
    res = subprocess.run(cmd, stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace")
    for line in res.stdout.splitlines():
        if re.search(r"DumpFunctions.java> |ERROR", line):
            print(line.strip(), file=sys.stderr)
    if not out.exists():
        print(res.stdout[-3000:], file=sys.stderr)
        return 1
    if not args.quiet:
        print(out.read_text(encoding="utf-8"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
