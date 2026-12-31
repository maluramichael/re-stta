"""Fortschritt des Nachbaus messen und Namen aus dem Code nach symbols/ übernehmen.

Liest src/re/game/*.cpp:
- RE_HOOK(0xADR, name, ...)            nachgebaute Funktion (mit "// FUNCTION: STTA 0xADR" darüber, reccmp-Syntax)
- name = re::orig<...>(0xADR)          benannte, noch originale Funktion
- name = re::global<...>(0xADR)        benanntes Global
und vergleicht mit progress/<stand>-<modul>-functions.csv (tools/inventory.py).

Schreibt symbols/<stand>-StarshipTroopers-code.txt (Namen aus dem Code, Format wie symbols/),
docs/fortschritt.md, den Verlauf progress/verlauf.csv (neue Zeile nur bei geänderten Zahlen), die Kurve
docs/fortschritt.svg und den Statusblock der README. Mit --check nur prüfen (Exitcode 1 bei Widersprüchen),
nichts schreiben. Der pre-push-Hook (.githooks/pre-push) lässt keinen Push mit veraltetem Stand durch.

Aufruf: uv run --no-project python -I tools/progress.py [--check]
"""

from __future__ import annotations

import argparse
import csv
import re
import sys
from dataclasses import dataclass
from datetime import datetime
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


def pct(a: float, b: float) -> str:
    return f"{100 * a / b:.2f} %" if b else "-"


@dataclass(frozen=True)
class ExeCount:
    functions: int
    bytes: int
    done: int
    done_bytes: int
    named: int
    fid: int
    fid_bytes: int


def exe_count(names: list[Name], funcs: dict[int, dict], fid: set[int], done: list[Name]) -> ExeCount:
    code_named = {n.addr for n in names if n.kind == "f"}
    ghidra_named = {a for a, r in funcs.items() if r["quelle"] != "DEFAULT"}
    return ExeCount(
        functions=len(funcs),
        bytes=sum(int(r["bytes"]) for r in funcs.values()),
        done=len(done),
        done_bytes=sum(int(funcs[n.addr]["bytes"]) for n in done),
        named=len(code_named | ghidra_named),
        fid=len(fid),
        fid_bytes=sum(int(funcs[a]["bytes"]) for a in fid if a in funcs),
    )


@dataclass(frozen=True)
class D3dCount:
    functions: int
    own: list[str]  # exports of the own DLL
    exports: int
    hooked: int
    gap: int  # rebuilt code without a Ghidra function


def d3d_count(stand: str) -> D3dCount:
    with open(REPO / "progress" / f"{stand}-D3D-functions.csv", encoding="utf-8") as f:
        funcs = {int(r["adresse"], 16) for r in csv.DictReader(f)}
    own = sorted(
        n
        for src in (REPO / "src" / "d3d").glob("*.cpp")
        for n in re.findall(r"^\s*//\s*EXPORT:\s*([A-Za-z_?][\w@?]*)", src.read_text(encoding="utf-8"), re.M)
    )
    hooked = {
        int(a, 16)
        for src in (REPO / "src" / "d3d").rglob("*.cpp")
        for a in re.findall(r"D3D_HOOK\(\s*0x([0-9a-fA-F]+)", src.read_text(encoding="utf-8"))
    }
    d3d_def = REPO / "src" / "d3d" / "d3d.def"
    exports = sum(1 for ln in d3d_def.read_text(encoding="utf-8").splitlines() if "@" in ln) if d3d_def.exists() else 0
    # Nachbauten von Code ohne Ghidra-Funktion (Lücken, #3175) zählen getrennt, sonst stünde dort mehr als 100 %.
    return D3dCount(len(funcs), own, exports, len(hooked & funcs), len(hooked - funcs))


def fortschritt_doc(stand: str, exe: ExeCount, d3d: D3dCount) -> str:
    gap_note = f", dazu {d3d.gap} Stücke Code ohne Ghidra-Funktion" if d3d.gap else ""
    return f"""# Fortschritt (erzeugt von `tools/progress.py`, nicht von Hand ändern)

Stand `{stand}`, Modul `StarshipTroopers.exe`. Grundlage: `progress/{stand}-StarshipTroopers-functions.csv`
(Funktionen laut Ghidra-Analyse, `tools/inventory.py`) und die Marker in `src/re/game/*.cpp`.

| | Anzahl | Anteil | Byte | Anteil |
|---|---:|---:|---:|---:|
| Funktionen gesamt | {exe.functions} | | {exe.bytes} | |
| nachgebaut (`RE_HOOK`) | {exe.done} | {pct(exe.done, exe.functions)} | {exe.done_bytes} | {pct(exe.done_bytes, exe.bytes)} |
| benannt (Code oder Ghidra) | {exe.named} | {pct(exe.named, exe.functions)} | | |
| CRT laut Function ID | {exe.fid} | {pct(exe.fid, exe.functions)} | {exe.fid_bytes} | {pct(exe.fid_bytes, exe.bytes)} |

`D3D.dll` ({d3d.functions} Funktionen laut Ghidra): eigene DLL (`src/d3d`), {len(d3d.own)} von {d3d.exports} Exporten nachgebaut ({", ".join(f"`{n}`" for n in d3d.own)}), die übrigen springen über Thunks in die Original-DLL (`D3D_orig.dll`). Innerhalb der Original-DLL per `D3D_HOOK` ersetzt: {d3d.hooked} von {d3d.functions} Funktionen ({pct(d3d.hooked, d3d.functions)}, `src/d3d/game`, `src/d3d/hook.h`){gap_note}. Ohne Hook bleiben nur unerreichbare oder über Datenzellen ersetzte Funktionen (`docs/architektur.md`).

Namen aus dem Code (Adresse, Name, Art): `symbols/{stand}-StarshipTroopers-code.txt`. Wo eine Funktion nachgebaut ist,
zeigt ihr Marker `STTA 0x...` in `src/re/game`.

The drop on 24 December is on purpose: we removed assembly copied from the original program from the repository.
"""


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
    exe = exe_count(names, funcs, fid, done)

    for p in problems:
        print("PROBLEM", p)
    print(
        f"Exe {args.stand}: {exe.functions} Funktionen, {exe.bytes} Byte. "
        f"Nachgebaut {exe.done} ({pct(exe.done, exe.functions)}), {exe.done_bytes} Byte "
        f"({pct(exe.done_bytes, exe.bytes)}). Benannt {exe.named} ({pct(exe.named, exe.functions)}). "
        f"CRT laut Function ID {exe.fid} ({exe.fid_bytes} Byte)."
    )
    if args.check:
        return 1 if problems else 0
    if args.blaetter:
        print_leaves(funcs, {n.addr for n in done}, fid, args.blaetter)
        return 0

    sym = REPO / "symbols" / f"{args.stand}-StarshipTroopers-code.txt"
    write_if_changed(sym, "".join(f"{n.name} 0x{n.addr:08x} {n.kind}\n" for n in names))
    d3d = d3d_count(args.stand)
    write_if_changed(REPO / "docs" / "fortschritt.md", fortschritt_doc(args.stand, exe, d3d))
    write_status(exe.done, exe.functions, exe.done_bytes, exe.bytes, len(d3d.own), d3d.exports)
    print(f"geschrieben: {sym.relative_to(REPO)}, docs/fortschritt.md, progress/verlauf.csv, docs/fortschritt.svg, README.md")
    return 1 if problems else 0


def write_if_changed(path: Path, text: str) -> None:
    # A rewrite of the same content turns the CRLF of a checkout with core.autocrlf into LF: git status then lists the
    # file as modified with an empty diff, and that blocks the next rebase. read_text() hides the line ending.
    if not path.exists() or path.read_text(encoding="utf-8") != text:
        path.write_text(text, encoding="utf-8", newline="\n")


VERLAUF_KOPF = "zeit,funktionen,funktionen_gesamt,byte,byte_gesamt,d3d_exporte,d3d_exporte_gesamt"


def write_status(n: int, n_total: int, b: int, b_total: int, d3d: int, d3d_total: int) -> None:
    """Verlauf fortschreiben (nur bei geänderten Zahlen), Kurve zeichnen, Statusblock der README ersetzen."""
    path = REPO / "progress" / "verlauf.csv"
    lines = path.read_text(encoding="utf-8").splitlines() if path.exists() else [VERLAUF_KOPF]
    werte = f"{n},{n_total},{b},{b_total},{d3d},{d3d_total}"
    if lines[-1].split(",", 1)[1] != werte:
        lines.append(f"{datetime.now().astimezone().isoformat(timespec='minutes')},{werte}")
        write_if_changed(path, "\n".join(lines) + "\n")
    rows = [r.split(",") for r in lines[1:]]
    write_if_changed(REPO / "docs" / "fortschritt.svg", svg(rows))

    block = (  # README ist englisch (GitHub)
        f"**Rebuilt: {n} of {n_total} functions ({pct(n, n_total)}), {b} of {b_total} bytes ({pct(b, b_total)}). "
        f"D3D.dll: {d3d} of {d3d_total} exports.** As of {rows[-1][0][:16].replace('T', ' ')}, "
        f"history in `progress/verlauf.csv`, details in `docs/fortschritt.md`.\n\n![Progress](docs/fortschritt.svg)"
    )
    readme = REPO / "README.md"
    text = re.sub(r"(<!-- status:start -->\n).*?(<!-- status:end -->)", lambda m: m[1] + block + "\n" + m[2],
                  readme.read_text(encoding="utf-8"), flags=re.S)
    write_if_changed(readme, text)


def svg(rows: list[list[str]]) -> str:
    """Anteil nachgebauter Funktionen und Byte über die Zeit, y-Achse 0 bis 100 %."""
    w, h, l, r, t, u = 720, 260, 44, 16, 16, 28
    ts = [datetime.fromisoformat(x[0]).timestamp() for x in rows]
    t0, t1 = ts[0], max(ts[-1], ts[0] + 1)
    px = lambda s: l + (s - t0) / (t1 - t0) * (w - l - r)
    py = lambda p: t + (100 - p) / 100 * (h - t - u)

    def line(i: int, color: str) -> str:
        pts = " ".join(f"{px(s):.1f},{py(100 * int(x[i]) / int(x[i + 1])):.1f}" for s, x in zip(ts, rows))
        return f'<polyline fill="none" stroke="{color}" stroke-width="2" points="{pts}"/>'

    grid = "".join(
        f'<line x1="{l}" x2="{w - r}" y1="{py(p)}" y2="{py(p)}" stroke="#ddd"/>'
        f'<text x="{l - 6}" y="{py(p) + 4}" text-anchor="end">{p} %</text>'
        for p in (0, 25, 50, 75, 100)
    )
    return (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" font-family="sans-serif" font-size="11" fill="#555">'
        f'<rect width="{w}" height="{h}" fill="#fff"/>{grid}{line(1, "#2a6fdb")}{line(3, "#e07b00")}'
        f'<text x="{l}" y="{h - 8}">{rows[0][0][:10]}</text><text x="{w - r}" y="{h - 8}" text-anchor="end">{rows[-1][0][:10]}</text>'
        f'<text x="{l + 120}" y="{h - 8}" fill="#2a6fdb">functions</text><text x="{l + 200}" y="{h - 8}" fill="#e07b00">bytes</text>'
        "</svg>\n"
    )


if __name__ == "__main__":
    sys.exit(main())
