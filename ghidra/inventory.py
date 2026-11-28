"""Funktionsliste beider Module aus dem eigenen Projekt nach progress/<stand>-<modul>-functions.csv schreiben.

Aufruf: uv run --no-project python -I ghidra/inventory.py [--stand nvidia]
Öffnet work/ghidra/re-stta read-only. Die CSV ist die Basis von tools/progress.py.
"""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
GHIDRA = Path("C:/tools/ghidra_12.1.4_PUBLIC/support/analyzeHeadless.bat")
PROGRAMS = {"StarshipTroopers": "StarshipTroopers.exe", "D3D": "D3D.dll"}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--stand", default="nvidia")
    args = ap.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")
    outdir = REPO / "progress"
    outdir.mkdir(exist_ok=True)
    rc = 0
    for modul, program in PROGRAMS.items():
        out = outdir / f"{args.stand}-{modul}-functions.csv"
        cmd = [
            str(GHIDRA), str(REPO / "work" / "ghidra"), f"re-stta/{args.stand}",
            "-process", program, "-readOnly", "-noanalysis",
            "-scriptPath", str(REPO / "ghidra"), "-postScript", "ExportFunctionList.java", str(out),
        ]
        res = subprocess.run(cmd, stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace")
        lines = [ln.strip() for ln in res.stdout.splitlines() if "ExportFunctionList.java>" in ln]
        print("\n".join(lines) or res.stdout[-2000:])
        if not lines:
            rc = 1
    return rc


if __name__ == "__main__":
    sys.exit(main())
