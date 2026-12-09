"""Setzt das Abnahmeskript der Stufe 8 "C1 durchspielbar" zusammen (Integration Welle 9).

tools/restta-scripts/kampagne-c1.txt enthält den Weg durch die Menüs (neue Kampagne, Besprechungen, Speichern und
Laden) und an jeder Stelle eine Marke "# >>> hier läuft cXmY-sieg.txt <<<". Dieses Skript ersetzt jede Marke durch die
Befehle im Einsatz aus tools/restta-scripts/cXmY-sieg.txt (Zeilen zwischen "# >>> Befehle im Einsatz" und
"# <<< Befehle im Einsatz") und schreibt tools/restta-scripts/kampagne-c1-sieg.txt. So stehen die Befehle je Einsatz
nur einmal im Repo; Direktstart (--mission) und Kampagne nutzen dieselben Zeilen.

Aufruf: uv run --no-project python -I tools/compose_kampagne.py [--check]
--check: nur prüfen, ob kampagne-c1-sieg.txt aktuell ist (Exit 1, wenn nicht).
"""
import pathlib
import sys

DIR = pathlib.Path(__file__).resolve().parent / "restta-scripts"
BEGIN = "# >>> Befehle im Einsatz"
END = "# <<< Befehle im Einsatz"
MARK = "# >>> hier läuft "
MISSIONS = [f"c1m{n}" for n in range(2, 8)]
HEAD = [
    "# ERZEUGT von tools/compose_kampagne.py aus kampagne-c1.txt und c1m2-sieg.txt bis c1m7-sieg.txt; nicht von Hand",
    "# ändern. Aufruf und Ablauf: Kopf von kampagne-c1.txt; im Zeitraffer (--headless) mit einer festen Saat (--seed):",
    "#   restta.exe --data <Spielordner> --settings <Temp>/restta.ini --headless --background --nosound --seed 5 \\",
    "#              --script <Repo>/tools/restta-scripts/kampagne-c1-sieg.txt",
]


def mission_lines(name: str) -> list[str]:
    lines = (DIR / f"{name}-sieg.txt").read_text(encoding="utf-8").splitlines()
    try:
        start = next(i for i, line in enumerate(lines) if line.startswith(BEGIN))
        end = next(i for i, line in enumerate(lines) if line.startswith(END))
    except StopIteration:
        raise SystemExit(f"{name}-sieg.txt: Marken '{BEGIN}' und '{END}' fehlen") from None
    return lines[start + 1 : end]


def compose() -> str:
    out = list(HEAD)
    seen = []
    for line in (DIR / "kampagne-c1.txt").read_text(encoding="utf-8").splitlines():
        if line.startswith(MARK):
            name = line[len(MARK) :].split("-sieg.txt")[0]
            seen.append(name)
            out.append(f"# ---------------------------------------------------------------- Befehle {name.upper()}")
            out.extend(mission_lines(name))
        else:
            out.append(line)
    # Die Abnahme der Stufe 8 verlangt jeden Einsatz in Spielreihenfolge: eine fehlende Marke fiele sonst nicht auf.
    if seen != MISSIONS:
        raise SystemExit(f"kampagne-c1.txt: Marken {seen}, erwartet {MISSIONS}")
    return "\n".join(out) + "\n"


def main() -> int:
    text = compose()
    target = DIR / "kampagne-c1-sieg.txt"
    if "--check" in sys.argv[1:]:
        current = target.read_text(encoding="utf-8") if target.exists() else ""
        if current != text:
            print(f"{target.name} veraltet: uv run --no-project python -I tools/compose_kampagne.py")
            return 1
        print(f"{target.name} aktuell")
        return 0
    target.write_text(text, encoding="utf-8", newline="")
    print(f"{target.name}: {text.count(chr(10))} Zeilen")
    return 0


if __name__ == "__main__":
    sys.exit(main())
