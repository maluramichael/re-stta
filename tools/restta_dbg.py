"""Client für den Live-Kanal der Debug-Schnittstelle von restta (docs/engine.md, Abschnitt Debug-Schnittstelle).

Die Engine läuft mit --debug-dir ORDNER. Der Client schreibt die Befehle nach ORDNER/cmd.tmp, benennt die Datei in
cmd.txt um (erst wenn die vorige Anfrage abgeholt ist) und wartet auf ORDNER/out.txt mit seiner Kennung.

Aufruf:
    uv run --no-project python -I tools/restta_dbg.py ORDNER "befehl" ["befehl" ...] [--timeout s]

Jedes Argument ist eine Befehlszeile; mehrere laufen nacheinander in einer Anfrage. Ausgabe: die Antwort der Engine
ohne Kopf- und Schlusszeile, UTF-8. Exit-Code 0 bei "@ende ok", 1 bei "@ende fehler", 2 bei Zeitüberschreitung oder
wenn der Ordner fehlt.

Nur Standardbibliothek.
"""

from __future__ import annotations

import argparse
import os
import sys
import time
from pathlib import Path

POLL_S = 0.05


def send(folder: Path, lines: list[str], timeout: float) -> int:
    token = f"{os.getpid()}-{time.time_ns()}"
    cmd = folder / "cmd.txt"
    tmp = folder / "cmd.tmp"
    out = folder / "out.txt"
    deadline = time.monotonic() + timeout

    tmp.write_text("@req " + token + "\n" + "\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    # Erst umbenennen, wenn die Engine die vorige Anfrage abgeholt hat (os.rename scheitert unter Windows, solange
    # cmd.txt existiert; unter POSIX würde es ersetzen, darum vorher prüfen).
    while True:
        if not cmd.exists():
            try:
                os.rename(tmp, cmd)
                break
            except OSError:
                pass
        if time.monotonic() > deadline:
            tmp.unlink(missing_ok=True)
            print(f"restta_dbg: Zeitüberschreitung, {cmd} wird nicht abgeholt (läuft die Engine mit --debug-dir?)",
                  file=sys.stderr)
            return 2
        time.sleep(POLL_S)

    while time.monotonic() <= deadline:
        try:
            text = out.read_text(encoding="utf-8", errors="replace")
        except OSError:
            text = ""
        rows = text.splitlines()
        if rows and rows[0].startswith("@antwort ") and rows[0].split(" ")[2:3] == [token] \
                and rows[-1].startswith("@ende "):
            for row in rows[1:-1]:
                print(row)
            try:
                out.unlink()  # damit die nächste Anfrage keine alte Antwort liest
            except OSError:
                pass
            return 0 if rows[-1] == "@ende ok" else 1
        time.sleep(POLL_S)
    print(f"restta_dbg: Zeitüberschreitung nach {timeout:g} s, keine Antwort in {out}", file=sys.stderr)
    return 2


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
        sys.stderr.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser(description="Befehle an restta über den Live-Kanal (--debug-dir) schicken.")
    ap.add_argument("folder", help="Ordner von --debug-dir")
    ap.add_argument("commands", nargs="+", help="Befehlszeilen, z.B. \"click Training\"")
    ap.add_argument("--timeout", type=float, default=60.0, help="Sekunden bis zum Abbruch (Vorgabe 60)")
    a = ap.parse_args()
    folder = Path(a.folder)
    if not folder.is_dir():
        print(f"restta_dbg: Ordner {folder} fehlt", file=sys.stderr)
        return 2
    return send(folder, a.commands, a.timeout)


if __name__ == "__main__":
    sys.exit(main())
