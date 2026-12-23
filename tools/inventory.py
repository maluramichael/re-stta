"""Write the function list of both modules from re-stta-ghidra to progress/nvidia-<module>-functions.csv.

Usage: uv run --no-project python -I tools/inventory.py
Needs the private repository re-stta-ghidra cloned next to this one (docs/ghidra.md). Brings its local project up
to date with its text files and reads it read-only. The CSV is the base of tools/progress.py.
Also writes src/re/bodies.inc (exe) and src/d3d/bodies.inc (D3D.dll): body ranges of all functions (addresses
only), from which re_make_image and d3d_make_image erase the bodies of replaced functions (docs/architektur.md).

Two rules differ from the plain function list of the Ghidra project: a function without a name is no function
there (padding, data: docs/ghidra.md) and is left out, and the functions in MERGED count as part of the hooked
function whose rebuild contains their code.
"""

from __future__ import annotations

import csv
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
GHIDRA_REPO = REPO.parent / "re-stta-ghidra"
# module name in this repository: (program in re-stta-ghidra, folder of bodies.inc, name in its header)
MODULES = {
    "StarshipTroopers": ("starshiptroopers.exe", "re", "StarshipTroopers.exe"),
    "D3D": ("d3d.dll", "d3d", "D3D.dll"),
}
# function: the hooked function whose rebuild holds its code (src/re/game/crt_w23.cpp, crt_w26.cpp)
MERGED = {"StarshipTroopers": {"0x00552059": "0x00552046", "0x00557fc9": "0x00555b61"}}


def fold(rows: dict[str, dict], bodies: list[tuple[str, int, int]], merged: dict[str, str]):
    """Applies the two rules above. rows: CSV rows by address, bodies: (entry, first, last)."""
    for part, owner in merged.items():
        src = rows.pop(part)
        dst = rows[owner]
        dst["bytes"] = str(int(dst["bytes"]) + int(src["bytes"]))
        dst["ruft"] = " ".join(set(dst["ruft"].split()) - {part} | set(src["ruft"].split()) - {owner})
    for a in [a for a, r in rows.items() if r["quelle"] == "DEFAULT"]:
        del rows[a]
    for r in rows.values():
        r["ruft"] = " ".join(sorted(r["ruft"].split()))  # Ghidra returns a set, keep the diffs stable
    ranges: list[list] = []
    for entry, first, last in sorted((merged.get(e, e), a, z) for e, a, z in bodies):
        if entry not in rows:
            continue
        if ranges and ranges[-1][0] == entry and ranges[-1][2] + 1 == first:
            ranges[-1][2] = last
        else:
            ranges.append([entry, first, last])
    return rows, ranges


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8")
    if not (GHIDRA_REPO / "tools" / "ghidra.py").exists():
        sys.exit(f"inventory.py: {GHIDRA_REPO} is missing, clone re-stta-ghidra next to this repository")
    sys.path.insert(0, str(GHIDRA_REPO / "tools"))
    import ghidra  # lock, project build and headless call of the Ghidra repository

    cfg = ghidra.config()
    with ghidra.lock():
        for modul, (program, folder, title) in MODULES.items():
            p = ghidra.Program(cfg, ghidra.programs(cfg, program)[0])
            if p.update():
                sys.exit(f"inventory.py: {program}: entries of re-stta-ghidra failed to apply")
            out = REPO / "progress" / f"nvidia-{modul}-functions.csv"
            bodies = p.work / "bodies.txt"
            res = subprocess.run(
                [str(ghidra.headless_path(cfg)), str(ghidra.project_dir()), cfg["project"], *p.process_args(),
                 "-readOnly", "-scriptPath", str(REPO / "tools"),
                 "-postScript", "ExportFunctionList.java", str(out), str(bodies)],
                stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace")
            # analyzeHeadless exits 0 when a script fails, so look for the OK line
            if res.returncode or "OK ExportFunctionList" not in res.stdout:
                sys.exit(f"inventory.py: {program}: Ghidra run failed\n{res.stdout[-3000:]}")
            with out.open(encoding="utf-8", newline="") as fh:
                reader = csv.DictReader(fh)
                fields, functions = reader.fieldnames, {r["adresse"]: r for r in reader}
            found = [ln.split() for ln in bodies.read_text().splitlines() if ln.strip()]
            functions, ranges = fold(functions, [(f"0x{e}", int(a, 16), int(z, 16)) for e, a, z in found],
                                     MERGED.get(modul, {}))
            with out.open("w", encoding="utf-8", newline="") as fh:
                writer = csv.DictWriter(fh, fields, lineterminator="\n")
                writer.writeheader()
                writer.writerows(functions[a] for a in sorted(functions))
            inc = REPO / "src" / folder / "bodies.inc"
            head = f"// Erzeugt von tools/inventory.py: {{Eingang, von, bis inklusive}} je Rumpfbereich von {title}.\n"
            body = "".join(f"{{{e}, 0x{a:08x}, 0x{z:08x}}},\n" for e, a, z in ranges)
            inc.write_text(head + body, encoding="utf-8", newline="\n")
            print(f"{out.relative_to(REPO)}, {len(functions)} functions, {len(ranges)} body ranges to {inc.relative_to(REPO)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
