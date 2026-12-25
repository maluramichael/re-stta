"""Autopilot-Video (1920x1080 mit Ton): nimmt ein Kampagnenskript mit `restta.exe -showcase-record` auf.

Die Videofassung des Skripts hält auf den Menübildschirmen an (nach jedem `shot ...kampagne-...`), damit man sie
lesen kann. Die `step`-Zeilen (Einblendung oben rechts) bekommen Nummer und Anzahl. Mit --cut TEXT wartet es auf die bekannte Hängerstelle `waitfor log "TEXT"` nur 20 s. Die Befehle an das Spiel bleiben dieselben. Ergebnis:
<out>/<JJJJMMTT>-re-stta-<commit>.mp4 und daneben .txt (Commit, Dauer, Endpunkt, Hilfen).

    uv run --no-project python -I tools/video.py --data <Spielordner> --out <Videoordner>
"""

import argparse
import datetime
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "tools" / "restta-scripts" / "kampagne-c1-sieg.txt"
FORBIDDEN = ("teleport", "god", "give", "set")


def paced(script: str, shots: Path, cut: str = "") -> str:
    """Videofassung: Pausen auf den Menüs, Bilder nach `shots`, das Warten auf `cut` auf 600 Ticks gekürzt."""
    out = []
    total = sum(line.startswith("step ") for line in script.splitlines())
    number = 0
    for line in script.splitlines():
        if line.startswith("step "):
            number += 1
            line = f"step Step {number}/{total}: {line[5:]}"
        words = line.split()
        if words and words[0] in FORBIDDEN:
            raise ValueError(f"Entwicklerbefehl im Skript: {line}")
        if words and words[0] == "shot":
            name = words[1].rsplit("/", 1)[-1]
            out.append(f"shot {shots.as_posix()}/{name}")
            if "-kampagne-" in name:
                out.append(f"wait {240 if 'besprechung' in name else 120}")
            continue
        if cut and line.startswith(f'waitfor log "{cut}"'):
            line = f'waitfor log "{cut}" 600'
        out.append(line)
    return "\n".join(out) + "\n"


def summary(log: str) -> dict:
    """Gewonnene Einsätze, zuletzt geladener Einsatz und Hilfenzeile aus restta.log."""
    lines = [line for line in log.splitlines() if "dbg|" not in line]
    loaded = [m[1] for line in lines if (m := re.search(r"Einsatz geladen: (\w+)", line))]
    helps = [m[1] for line in lines if (m := re.search(r"Hilfen: (.+)", line))]
    return {
        "won": sum("Ausgang gewonnen" in line for line in lines),
        "loaded": loaded,
        "helps": helps[-1] if helps else "unbekannt",
    }


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("--data", required=True, help="Spielordner")
    p.add_argument("--out", required=True, type=Path, help="Zielordner der Videos")
    p.add_argument("--exe", type=Path, default=ROOT / "build" / "Release" / "restta.exe")
    p.add_argument("--script", type=Path, default=SCRIPT)
    p.add_argument("--cut", default="", help="Logzeile, an der der Autopilot hängt: dort nur 20 s warten")
    p.add_argument("--seed", type=int, default=4)  # the seed that wins kampagne-c1-sieg
    p.add_argument("--ticks", type=int, default=0, help="Probelauf: nach so vielen Ticks enden")
    p.add_argument("--timeout-s", type=int, default=9000)
    a = p.parse_args()

    commit = subprocess.run(["git", "-C", str(ROOT), "rev-parse", "--short", "HEAD"], capture_output=True,
                            text=True, check=True).stdout.strip()
    a.out.mkdir(parents=True, exist_ok=True)
    stem = f"{datetime.date.today():%Y%m%d}-re-stta-{commit}"
    work = ROOT / "work" / "video" / stem
    (work / "shots").mkdir(parents=True, exist_ok=True)
    script = work / "video.txt"
    script.write_text(paced(a.script.read_text(encoding="utf-8"), work / "shots", a.cut), encoding="utf-8")
    video = a.out / f"{stem}.mp4"
    cmd = [str(a.exe), "nomovies", "--data", a.data, "--settings", str(work / "restta.ini"), "--background",
           "--seed", str(a.seed), "--script", str(script), "-showcase-record", str(video)]
    if a.ticks:
        cmd += ["--ticks", str(a.ticks)]
    # Exit 3 (Skript abgebrochen) ist das erwartete Ende, solange die Kampagne nicht durchläuft.
    code = subprocess.run(cmd, timeout=a.timeout_s, check=False).returncode
    if not video.exists():
        print(f"keine Videodatei, Exit {code}, Log {a.exe.parent / 'restta.log'}")
        return 1
    log = (a.exe.parent / "restta.log").read_text(encoding="utf-8", errors="replace")
    (work / "restta.log").write_text(log, encoding="utf-8")
    seconds = float(subprocess.run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of",
                                    "csv=p=0", str(video)], capture_output=True, text=True, check=True).stdout)
    s = summary(log)
    source = a.script.read_text(encoding="utf-8")
    # Handbuch 30: jede Zeile, die Zustand oder Log liest oder ein Ziel über eine Kennung wählt (Regeln wie route.h).
    state_reads = len(re.findall(r"^\s*(?:waitfor (?:state|log)\b|waitcmd\b|(?:if|while)\b.*\bcmd\b|.*\blabel:\d+|"
                                 r".*\bnearest:|click 0x).*$", source, re.MULTILINE))
    text = (f"Commit: {commit}\n"
            f"Dauer: {int(seconds // 3600)}:{int(seconds % 3600 // 60):02}:{int(seconds % 60):02}\n"
            f"Weg: eigene Engine restta.exe, {a.script.name}, Seed {a.seed}, ohne Intro-Filme\n"
            f"Endpunkt: {s['won']} Einsätze gewonnen ({', '.join(s['loaded'][:s['won']])}), "
            f"zuletzt geladen {s['loaded'][-1] if s['loaded'] else '-'}, Exit {code}\n"
            f"Hilfen: {s['helps']}; dazu liest das Skript an {state_reads} Stellen Spielzustand oder Log "
            f"(Zeilen mit Warten auf Zustand, Abfragen, Zielkennungen). Keine Cheats, kein Teleport, kein --dev.\n")
    video.with_suffix(".txt").write_text(text, encoding="utf-8")
    print(video)
    print(text, end="")
    return 0


if __name__ == "__main__":
    sys.exit(main())
