"""Check the markers of the reference build and write the names from its code to symbols/.

Reads src/re/game/*.cpp:
- RE_HOOK(0xADR, name, ...)            function in C++ (with "// FUNCTION: STTA 0xADR" above it, reccmp syntax)
- name = re::orig<...>(0xADR)          named function, still the original
- name = re::global<...>(0xADR)        named global
and compares them with progress/<stand>-<modul>-functions.csv (tools/inventory.py).

Writes symbols/<stand>-StarshipTroopers-code.txt (names from the code, format as in symbols/). With --check it only
checks (exit code 1 on contradictions) and writes nothing.

Usage: uv run --no-project python -I tools/progress.py [--check]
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
        print("CSV ohne Spalte 'ruft': erst tools/inventory.py laufen lassen")
        return
    found = leaves(funcs, done, fid)
    print(f"{len(found)} Blattkandidaten, die ersten {min(n, len(found))} (Adresse, nachgebaute Aufrufer, Byte, Name):")
    for a, c, b in found[:n]:
        print(f"0x{a:06x} {c:3d} {b:5d} {funcs[a]['name']}")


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
    problems += [f"{n.file}: {n.name} 0x{n.addr:x} ist in Ghidra kein Funktionsanfang"
                 for n in names if n.kind == "f" and n.addr not in funcs]
    done = [n for n in names if n.status == "nachgebaut" and n.addr in funcs]
    for p in problems:
        print("PROBLEM", p)
    print(f"{len(names)} names, {len(problems)} problems")
    if args.check:
        return 1 if problems else 0
    if args.blaetter:
        print_leaves(funcs, {n.addr for n in done}, fid, args.blaetter)
        return 0

    sym = REPO / "symbols" / f"{args.stand}-StarshipTroopers-code.txt"
    write_if_changed(sym, "".join(f"{n.name} 0x{n.addr:08x} {n.kind}\n" for n in names))
    print(f"written: {sym.relative_to(REPO)}")
    return 1 if problems else 0


def write_if_changed(path: Path, text: str) -> None:
    # A rewrite of the same content turns the CRLF of a checkout with core.autocrlf into LF: git status then lists the
    # file as modified with an empty diff, and that blocks the next rebase. read_text() hides the line ending.
    if not path.exists() or path.read_text(encoding="utf-8") != text:
        path.write_text(text, encoding="utf-8", newline="\n")


if __name__ == "__main__":
    sys.exit(main())
