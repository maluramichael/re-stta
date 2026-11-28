"""Fortschritt des Nachbaus messen und Namen aus dem Code nach symbols/ übernehmen.

Liest src/re/game/*.cpp:
- RE_HOOK(0xADR, name, ...)            nachgebaute Funktion (mit "// FUNCTION: STTA 0xADR" darüber, reccmp-Syntax)
- name = re::orig<...>(0xADR)          benannte, noch originale Funktion
- name = re::global<...>(0xADR)        benanntes Global
und vergleicht mit progress/<stand>-<modul>-functions.csv (ghidra/inventory.py).

Schreibt symbols/<stand>-StarshipTroopers-code.txt (Namen aus dem Code, Format wie symbols/) und
docs/fortschritt.md. Mit --check nur prüfen (Exitcode 1 bei Widersprüchen), nichts schreiben.

Aufruf: uv run --no-project python -I tools/progress.py [--check]
"""

from __future__ import annotations

import argparse
import csv
import re
import sys
from dataclasses import dataclass
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
HOOK = re.compile(r"RE_HOOK\(\s*(0x[0-9a-fA-F]+)\s*,\s*(\w+)\s*,")
ANNOT = re.compile(r"//\s*FUNCTION:\s*STTA\s+(0x[0-9a-fA-F]+)")
NAMED = re.compile(r"(\w+)\s*(?:\)\s*\[\w+\]\s*)?=\s*re::(orig|global)<.*?>\(\s*(0x[0-9a-fA-F]+)\s*\)", re.S)


@dataclass(frozen=True)
class Name:
    addr: int
    name: str
    kind: str  # f oder l
    status: str  # nachgebaut, original, global
    file: str


def scan(src: Path) -> tuple[list[Name], list[str]]:
    names: list[Name] = []
    problems: list[str] = []
    for path in sorted(src.glob("*.cpp")):
        text = path.read_text(encoding="utf-8")
        rel = path.relative_to(REPO).as_posix()
        annotated = {int(a, 16) for a in ANNOT.findall(text)}
        hooked = set()
        for a, n in HOOK.findall(text):
            addr = int(a, 16)
            hooked.add(addr)
            names.append(Name(addr, n, "f", "nachgebaut", rel))
        for n, what, a in NAMED.findall(text):
            if n.startswith(("sub_", "unk_")):
                continue  # Platzhalter für noch unbekannte Funktionen, kein Name für Ghidra
            addr = int(a, 16)
            if what == "orig":
                names.append(Name(addr, n, "f", "original", rel))
            else:
                names.append(Name(addr, n, "l", "global", rel))
        for addr in sorted(hooked - annotated):
            problems.append(f"{rel}: RE_HOOK 0x{addr:x} ohne '// FUNCTION: STTA 0x{addr:x}'")
        for addr in sorted(annotated - hooked):
            problems.append(f"{rel}: '// FUNCTION: STTA 0x{addr:x}' ohne RE_HOOK")
    by_addr: dict[tuple[int, str], Name] = {}
    for n in names:
        key = (n.addr, n.kind)
        old = by_addr.get(key)
        if old and old.name != n.name:
            problems.append(f"0x{n.addr:x}: zwei Namen {old.name} ({old.file}) und {n.name} ({n.file})")
        if not old or n.status == "nachgebaut":
            by_addr[key] = n
    return sorted(by_addr.values(), key=lambda n: (n.addr, n.kind)), problems


def load_functions(path: Path) -> dict[int, dict]:
    with path.open(encoding="utf-8") as fh:
        return {int(r["adresse"], 16): r for r in csv.DictReader(fh)}


def load_fid(path: Path) -> set[int]:
    if not path.exists():
        return set()
    return {int(line.split()[1], 16) for line in path.read_text(encoding="utf-8").splitlines() if line.strip()}


def leaves(funcs: dict[int, dict], done: set[int], fid: set[int]) -> list[tuple[int, int, int]]:
    """(adresse, nachgebaute Aufrufer, Byte) aller offenen Funktionen, deren Callees schon erledigt sind."""
    calls = {a: [int(c, 16) for c in (r.get("ruft") or "").split()] for a, r in funcs.items()}
    ok = done | fid | {a for a, r in funcs.items() if r["thunk"] == "1"}
    callers: dict[int, int] = {}
    for a in done:
        for c in calls.get(a, []):
            callers[c] = callers.get(c, 0) + 1
    out = [(a, callers.get(a, 0), int(r["bytes"])) for a, r in funcs.items()
           if a not in ok and all(c in ok or c == a for c in calls[a])]
    return sorted(out, key=lambda t: (-t[1], t[2]))


def print_leaves(funcs: dict[int, dict], done: set[int], fid: set[int], n: int) -> None:
    if not any(r.get("ruft") is not None for r in funcs.values()):
        print("CSV ohne Spalte 'ruft': erst ghidra/inventory.py laufen lassen")
        return
    found = leaves(funcs, done, fid)
    print(f"{len(found)} Blattkandidaten, die ersten {min(n, len(found))} (Adresse, nachgebaute Aufrufer, Byte, Name):")
    for a, c, b in found[:n]:
        print(f"0x{a:06x} {c:3d} {b:5d} {funcs[a]['name']}")


def pct(a: float, b: float) -> str:
    return f"{100 * a / b:.2f} %" if b else "-"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--stand", default="nvidia")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--blaetter", type=int, metavar="N",
                    help="nur die N besten Blattkandidaten zeigen (alle Callees nachgebaut, CRT oder Thunk), "
                         "zuerst die mit den meisten nachgebauten Aufrufern")
    args = ap.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")

    names, problems = scan(REPO / "src" / "re" / "game")
    funcs = load_functions(REPO / "progress" / f"{args.stand}-StarshipTroopers-functions.csv")
    fid = load_fid(REPO / "symbols" / f"{args.stand}-StarshipTroopers-fid.txt")
    for n in names:
        if n.kind == "f" and n.addr not in funcs:
            problems.append(f"{n.file}: {n.name} 0x{n.addr:x} ist in Ghidra kein Funktionsanfang")

    total_n = len(funcs)
    total_b = sum(int(r["bytes"]) for r in funcs.values())
    done = [n for n in names if n.status == "nachgebaut" and n.addr in funcs]
    done_b = sum(int(funcs[n.addr]["bytes"]) for n in done)
    lib_b = sum(int(funcs[a]["bytes"]) for a in fid if a in funcs)
    code_named = {n.addr for n in names if n.kind == "f"}
    ghidra_named = {a for a, r in funcs.items() if r["quelle"] != "DEFAULT"}
    named = code_named | ghidra_named

    for p in problems:
        print("PROBLEM", p)
    summary = (
        f"Exe {args.stand}: {total_n} Funktionen, {total_b} Byte. "
        f"Nachgebaut {len(done)} ({pct(len(done), total_n)}), {done_b} Byte ({pct(done_b, total_b)}). "
        f"Benannt {len(named)} ({pct(len(named), total_n)}). CRT laut Function ID {len(fid)} ({lib_b} Byte)."
    )
    print(summary)
    if args.check:
        return 1 if problems else 0
    if args.blaetter:
        print_leaves(funcs, {n.addr for n in done}, fid, args.blaetter)
        return 0

    sym = REPO / "symbols" / f"{args.stand}-StarshipTroopers-code.txt"
    sym.write_text("".join(f"{n.name} 0x{n.addr:08x} {n.kind}\n" for n in names), encoding="utf-8", newline="\n")

    rows = "\n".join(
        f"| `0x{n.addr:06x}` | `{n.name}` | {n.status} | {funcs[n.addr]['bytes'] if n.addr in funcs else '-'} | `{n.file}` |"
        for n in names
    )
    d3d_total = sum(1 for _ in open(REPO / "progress" / f"{args.stand}-D3D-functions.csv", encoding="utf-8")) - 1
    d3d_own = sorted(
        n
        for src in (REPO / "src" / "d3d").glob("*.cpp")
        for n in re.findall(r"^\s*//\s*EXPORT:\s*([A-Za-z_?][\w@?]*)", src.read_text(encoding="utf-8"), re.M)
    )
    d3d_def = REPO / "src" / "d3d" / "d3d.def"
    d3d_exports = sum(1 for ln in d3d_def.read_text(encoding="utf-8").splitlines() if "@" in ln) if d3d_def.exists() else 0
    doc = f"""# Fortschritt (erzeugt von `tools/progress.py`, nicht von Hand ändern)

Stand `{args.stand}`, Modul `StarshipTroopers.exe`. Grundlage: `progress/{args.stand}-StarshipTroopers-functions.csv`
(Funktionen laut Ghidra-Analyse, `ghidra/inventory.py`) und die Marker in `src/re/game/*.cpp`.

| | Anzahl | Anteil | Byte | Anteil |
|---|---:|---:|---:|---:|
| Funktionen gesamt | {total_n} | | {total_b} | |
| nachgebaut (`RE_HOOK`) | {len(done)} | {pct(len(done), total_n)} | {done_b} | {pct(done_b, total_b)} |
| benannt (Code oder Ghidra) | {len(named)} | {pct(len(named), total_n)} | | |
| CRT laut Function ID | {len(fid)} | {pct(len(fid), total_n)} | {lib_b} | {pct(lib_b, total_b)} |

`D3D.dll` ({d3d_total} Funktionen laut Ghidra): eigene DLL (`src/d3d`), {len(d3d_own)} von {d3d_exports} Exporten nachgebaut ({", ".join(f"`{n}`" for n in d3d_own)}), die übrigen springen über Thunks in die Original-DLL (`D3D_orig.dll`).

## Namen aus dem Code

| Adresse | Name | Status | Byte | Datei |
|---|---|---|---:|---|
{rows}
"""
    (REPO / "docs" / "fortschritt.md").write_text(doc, encoding="utf-8", newline="\n")
    print(f"geschrieben: {sym.relative_to(REPO)}, docs/fortschritt.md")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
