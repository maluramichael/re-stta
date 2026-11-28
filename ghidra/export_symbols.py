"""Exportiert die benannten Symbole aus den Ghidra-Projekten des Community-Patches nach symbols/.

Öffnet jedes Projekt <stand>_<modul> per analyzeHeadless -readOnly (ändert dort nichts),
lässt ghidra/ExportSymbols.java alle Funktionen und Labels ohne Ghidra-Standardnamen
ausgeben und filtert daraus, was belegt ist:

- symbols/<stand>-<modul>.txt: Namen aus der Datei selbst (Exporte, Einsprungpunkt,
  Ressourcen, von Ghidra entmangelte Exportnamen) und von Hand vergebene Namen.
- symbols/<stand>-<modul>-fid.txt: Bibliotheksfunktionen, die Ghidras Function ID über
  Hashes der Laufzeitbibliothek (MSVC CRT) zugeordnet hat. Starkes Indiz, aber kein Beleg
  aus der Datei selbst, darum getrennt.

Weggelassen: switch-/case-Labels der Analyse, Labels im künstlichen TEB-Block,
Ordinal_N, wenn an derselben Adresse ein Exportname steht.

Format beider Dateien: "Name 0xADRESSE f|l", nach Adresse sortiert (siehe CLAUDE.md).

Aufruf: uv run --no-project python -I ghidra/export_symbols.py [--stand nvidia] [--modul D3D]
"""

from __future__ import annotations

import argparse
import concurrent.futures
import re
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
DEFAULT_SRC = Path("D:/development/projects/re/stta-community-patch/work/ghidra")
DEFAULT_GHIDRA = Path("C:/tools/ghidra_12.1.4_PUBLIC/support/analyzeHeadless.bat")
STANDS = ("nvidia", "v1.1", "v1.0")
MODULES = ("StarshipTroopers", "D3D")

# Von der Ghidra-Analyse erzeugte Strukturnamen, keine Erkenntnis über das Programm.
AUTO_LABEL = re.compile(r"^(caseD_[0-9a-fA-F]+|switchD_[0-9a-f]+(::.*)?|switchdataD_[0-9a-f]+|default)$")


@dataclass(frozen=True)
class Sym:
    name: str
    addr: int
    kind: str  # f oder l
    source: str  # USER_DEFINED, IMPORTED, ANALYSIS
    namespace: str
    block: str

    def line(self) -> str:
        return f"{self.name} 0x{self.addr:08x} {self.kind}"


def parse_tsv(text: str) -> tuple[str, list[Sym]]:
    """Liest die Ausgabe von ExportSymbols.java. Erste Zeile ist ein Kopf mit '#'."""
    header = ""
    syms = []
    for raw in text.splitlines():
        if not raw:
            continue
        if raw.startswith("# "):
            header = raw[2:]
            continue
        name, addr, kind, source, namespace, block = raw.split("\t")
        syms.append(Sym(name, int(addr, 16), kind, source, namespace, block))
    return header, syms


def classify(syms: list[Sym]) -> tuple[list[Sym], list[Sym], dict[str, int]]:
    """Teilt in (belegt, fid, Zähler der verworfenen Gründe)."""
    dropped: dict[str, int] = {}

    def drop(reason: str) -> None:
        dropped[reason] = dropped.get(reason, 0) + 1

    # Adressen, an denen ein gemangelter Exportname steht: der entmangelte Funktionsname
    # dort stammt aus der Datei, nicht aus Function ID.
    mangled_at = {s.addr for s in syms if s.source == "IMPORTED" and s.name.startswith("?")}
    named_at = {s.addr for s in syms if not s.name.startswith("Ordinal_")}

    proven: list[Sym] = []
    fid: list[Sym] = []
    for s in syms:
        if s.block.startswith("!") or s.block in ("-", "tdb"):
            drop("außerhalb des Abbilds (TEB o.ä.)")
        elif " " in s.name:
            drop("Leerzeichen im Namen")
        elif s.namespace.startswith("switchD_") or AUTO_LABEL.match(s.name):
            drop("switch/case der Analyse")
        elif s.name.startswith("Ordinal_") and s.addr in named_at:
            drop("Ordinal_N neben Exportname")
        elif s.source in ("USER_DEFINED", "IMPORTED"):
            proven.append(s)
        elif s.source == "ANALYSIS" and s.kind == "f" and s.addr in mangled_at:
            proven.append(s)
        elif s.source == "ANALYSIS" and s.kind == "f":
            fid.append(s)
        else:
            drop(f"sonstige Analyse-Labels ({s.source}/{s.kind})")

    def order(lst: list[Sym]) -> list[Sym]:
        # Funktion vor Label an derselben Adresse, damit die Funktion zuerst angelegt wird.
        return sorted(set(lst), key=lambda s: (s.addr, s.kind != "f", s.name))

    return order(proven), order(fid), dropped


def run_headless(ghidra: Path, src: Path, project: str, out_tsv: Path) -> None:
    log = out_tsv.with_suffix(".log")
    cmd = [
        str(ghidra), str(src), project,
        "-process", "-readOnly", "-noanalysis",
        "-scriptPath", str(REPO / "ghidra"),
        "-postScript", "ExportSymbols.java", str(out_tsv),
    ]
    with log.open("w", encoding="utf-8") as fh:
        rc = subprocess.run(cmd, stdin=subprocess.DEVNULL, stdout=fh, stderr=subprocess.STDOUT).returncode
    if rc != 0 or not out_tsv.exists():
        raise RuntimeError(f"{project}: analyzeHeadless rc={rc}, Log {log}")


def write(path: Path, syms: list[Sym]) -> None:
    path.write_text("".join(s.line() + "\n" for s in syms), encoding="utf-8", newline="\n")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--src", type=Path, default=DEFAULT_SRC, help="Ordner mit den Projekten <stand>_<modul>.gpr")
    ap.add_argument("--ghidra", type=Path, default=DEFAULT_GHIDRA, help="analyzeHeadless.bat")
    ap.add_argument("--out", type=Path, default=REPO / "symbols")
    ap.add_argument("--raw", type=Path, default=REPO / "work" / "raw", help="Rohausgabe und Logs")
    ap.add_argument("--stand", action="append", choices=STANDS, help="nur diese Stände (mehrfach)")
    ap.add_argument("--modul", action="append", choices=MODULES, help="nur diese Module (mehrfach)")
    ap.add_argument("--no-ghidra", action="store_true", help="nur vorhandene Rohausgaben neu filtern")
    args = ap.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")

    jobs = [(s, m) for s in (args.stand or STANDS) for m in (args.modul or MODULES)]
    args.raw.mkdir(parents=True, exist_ok=True)
    args.out.mkdir(parents=True, exist_ok=True)

    if not args.no_ghidra:
        with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:
            futs = {
                pool.submit(run_headless, args.ghidra, args.src, f"{s}_{m}", args.raw / f"{s}-{m}.tsv"): (s, m)
                for s, m in jobs
            }
            for f in concurrent.futures.as_completed(futs):
                f.result()

    for s, m in jobs:
        header, syms = parse_tsv((args.raw / f"{s}-{m}.tsv").read_text(encoding="utf-8"))
        proven, fid, dropped = classify(syms)
        write(args.out / f"{s}-{m}.txt", proven)
        write(args.out / f"{s}-{m}-fid.txt", fid)
        why = ", ".join(f"{k}: {v}" for k, v in sorted(dropped.items()))
        print(f"{s}-{m}: {len(proven)} belegt, {len(fid)} fid, verworfen {sum(dropped.values())} ({why})")
        print(f"  {header}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
