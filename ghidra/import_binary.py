"""Baut das eigene Ghidra-Projekt aus den Dateien eines Stands und importiert die Symbole.

Prüft zuerst die SHA256 der Exe und der DLL (Werte aus stta-community-patch/docs/dateien.md),
importiert dann jede Datei mit dem normalen PE-Loader und voller Auto-Analyse in das Projekt
work/ghidra/<projekt> (Ordner /<stand>) und spielt danach per ghidra/ImportSymbols.java
symbols/<stand>-<modul>.txt und -code.txt (als USER_DEFINED) und symbols/<stand>-<modul>-fid.txt
(als ANALYSIS) ein. Mit --symbols-only nur die Symbole ins vorhandene Projekt (nach tools/progress.py).

Aufruf: uv run --no-project python -I ghidra/import_binary.py [--stand nvidia] [--overwrite]
"""

from __future__ import annotations

import argparse
import hashlib
import re
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
DEFAULT_WORK = Path("D:/development/projects/re/stta-community-patch/work")
DEFAULT_GHIDRA = Path("C:/tools/ghidra_12.1.4_PUBLIC/support/analyzeHeadless.bat")

# SHA256 laut stta-community-patch/docs/dateien.md
FILES = {
    "nvidia": {
        "StarshipTroopers": ("StarshipTroopers.exe", "e0a4c8ad40ab6b36024c711c39f16ddb7f3534f70324f4f25ecf74b35dc9c74e"),
        "D3D": ("D3D.dll", "47da49497be2f0c0688411e01936e530beefc0e3284002c22ed639b109168faa"),
    },
    "v1.1": {
        "StarshipTroopers": ("StarshipTroopers.exe", "9681f2041499859391fdac0d40a11c4ff7ed85f4d5b584b487e833cb0976889e"),
        "D3D": ("D3D.dll", "f426e14e4fe1709f8ba2b0f20695bc0dc0d1852d4357f511cf2f6d1a20e1e5c3"),
    },
    "v1.0": {
        "StarshipTroopers": ("StarshipTroopers.exe", "b4edfd881b480689a8eb35f584d8f925fed08f3336acc78a2be9f8faae5523b2"),
        "D3D": ("D3D.dll", "1a48209613ce9ab5c0ab1f6412433031b32b00dcc75027f3d56a67817117d44d"),
    },
}


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--stand", default="nvidia", choices=sorted(FILES))
    ap.add_argument("--work", type=Path, default=DEFAULT_WORK, help="Ordner mit <stand>/StarshipTroopers.exe usw.")
    ap.add_argument("--ghidra", type=Path, default=DEFAULT_GHIDRA, help="analyzeHeadless.bat")
    ap.add_argument("--project-dir", type=Path, default=REPO / "work" / "ghidra")
    ap.add_argument("--project", default="re-stta")
    ap.add_argument("--overwrite", action="store_true", help="vorhandene Programme im Projekt ersetzen")
    ap.add_argument("--symbols-only", action="store_true",
                    help="nur symbols/ ins vorhandene Projekt einspielen und speichern, kein Import, keine Analyse")
    args = ap.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")

    args.project_dir.mkdir(parents=True, exist_ok=True)
    logdir = REPO / "work" / "logs"
    logdir.mkdir(parents=True, exist_ok=True)

    failed = False
    for modul, (fname, want) in FILES[args.stand].items():
        binary = args.work / args.stand / fname
        got = sha256(binary)
        if got != want:
            print(f"{binary}: SHA256 {got} statt {want}, Abbruch", file=sys.stderr)
            return 2
        sym_args = []
        for suffix, source in (("", "USER_DEFINED"), ("-fid", "ANALYSIS"), ("-code", "USER_DEFINED")):
            p = REPO / "symbols" / f"{args.stand}-{modul}{suffix}.txt"
            if p.exists():
                sym_args.append(f"{p}@{source}")
        source_args = ["-process", fname, "-noanalysis"] if args.symbols_only else ["-import", str(binary)]
        # Funktionsanfänge, die die Analyse nicht findet (nur per Direktwert erreichbar), vor den Namen anlegen
        entries = REPO / "symbols" / f"{args.stand}-{modul}-entries.txt"
        entry_args = ["-postScript", "CreateFunctions.java", str(entries)] if entries.exists() else []
        # Code, den die Analyse ausgelassen hat (Sprungtabellenziele, Reste hinter nicht zurückkehrenden Aufrufen):
        # disassemblieren und in den Rumpf der davorliegenden Funktion aufnehmen
        disasm = REPO / "symbols" / f"{args.stand}-{modul}-disasm.txt"
        if disasm.exists():
            entry_args += ["-postScript", "Disassemble.java",
                           *[a for a in disasm.read_text(encoding="utf-8").split() if a]]
        cmd = [
            str(args.ghidra), str(args.project_dir), f"{args.project}/{args.stand}",
            *source_args,
            "-scriptPath", str(REPO / "ghidra"),
            *entry_args,
            "-postScript", "ImportSymbols.java", *sym_args,
        ]
        if args.overwrite and not args.symbols_only:
            cmd.append("-overwrite")
        log = logdir / f"import-{args.stand}-{modul}.log"
        what = "Symbole einspielen" if args.symbols_only else "Import und Analyse"
        print(f"{args.stand}/{fname}: {what}, Log {log}", flush=True)
        with log.open("w", encoding="utf-8") as fh:
            rc = subprocess.run(cmd, stdin=subprocess.DEVNULL, stdout=fh, stderr=subprocess.STDOUT).returncode
        text = log.read_text(encoding="utf-8", errors="replace")
        m = re.search(r"ImportSymbols: .*?(?= \(GhidraScript\)|$)", text, re.M)
        if rc != 0 or not m:
            reason = "Datei schon im Projekt? --overwrite" if "conflicting" in text.lower() else "siehe Log"
            print(f"  fehlgeschlagen (rc={rc}, {reason})", file=sys.stderr)
            failed = True
            continue
        c = re.search(r"CreateFunctions: .*?(?= \(GhidraScript\)|$)", text, re.M)
        if c:
            print(f"  {c.group(0)}")
            if not c.group(0).endswith("Fehler 0"):
                failed = True
        print(f"  {m.group(0)}")
        if not m.group(0).endswith("Fehler 0"):
            failed = True
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
