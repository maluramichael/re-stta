# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
"""Saat-Messung des Autopiloten (Handbuch 30, Karte #3547, docs/autopilot.md Abschnitt 10).

Spielt dieselbe Route (restta.exe --script tests/playthrough) nacheinander mit den Saaten 1..N, je im Hintergrund,
kopflos und mit Zeitgrenze, und sammelt je Saat Exit-Code, gespielte Abschnitte, Siege und Hilfen in einer Tabelle.
Grund (Handbuch 30): Routen waren unbemerkt an einen Startwert angepasst, und die Zahl der Hilfen schwankt je Startwert;
ein einzelner Lauf belegt keine Ursache.

  uv run --no-project python -I tools/autopilot.py --exe build/Release/restta.exe --data <Spielordner> --seeds 1-8
  uv run --no-project python -I tools/autopilot.py ... --seeds 1,2,5 --from 02 --to 03 --ticks 200000
  uv run --no-project python -I tools/autopilot.py --seed 5                   one seed (like --seeds 5)
  uv run --no-project python -I tools/autopilot.py --dry-run --seeds 1-3     nur die Kommandozeilen zeigen
  uv run --no-project python -I tools/autopilot.py ... --via-launcher         Start über restta-launcher.exe -play (Kette ab Programmstart)
  uv run --no-project python -I tools/autopilot.py ... --record               gewonnene Einsätze nach progress/engine-wins.json
      (nur ein voller Lauf der ganzen Strecke; Regeln und Zählung: Abschnitt "Siege" in docs/autopilot.md)

Die Grenze eines Laufs sind Logikticks (--ticks, Handbuch 30: "Läufe in Spielbildern begrenzen, nicht in Sekunden");
die Wanduhr (--timeout-s) ist nur eine Wache gegen Hänger. --jobs seeds run side by side (default RESTTA_JOBS or 3).
Jede Saat bekommt einen eigenen Ordner unter --out mit restta.ini, Log, debug_out.txt und dem übersetzten Verlauf.
Ein grüner Lauf ab dem Start behält dort die Stände je Abschnitt (autopilot/seed-N/, engine/app/route_states.h); --from
steigt mit ihnen ein und ergibt denselben Lauf wie die ganze Strecke.
Exit-Code 0, wenn jede Saat durchläuft oder an einer bekannten Lücke endet; sonst 1.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import statistics
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# Exit-Codes (engine/app/route.h, engine/app/debug_console.h)
EXIT_DONE = 0
EXIT_SCRIPT_FAILED = 3
EXIT_SCRIPT_UNFINISHED = 4
EXIT_GAP = 20
EXIT_GAP_CLOSED = 21
EXIT_WATCHDOG = 124

# Below normal: whoever uses the machine comes first (no such flag outside Windows).
PRIORITY = getattr(subprocess, "BELOW_NORMAL_PRIORITY_CLASS", 0)

DEFAULT_TICKS = 400000  # about 3.7 hours of game time at 30 ticks per second; the route up to C2M2 takes about 300000
DEFAULT_TIMEOUT_S = 3600
LAUNCHER_EXE = "restta-launcher.exe"
WIN_MARK = "Missionssteuerung: Ausgang gewonnen"

WINS_FILE = ROOT / "progress" / "engine-wins.json"
MISSION_RE = re.compile(r"(C[1-3]M[1-7][A-D]?|ENDGAME)\b")
SEED_HELP = "fester Seed"  # the seed is part of a recorded win, every other kind of help disqualifies it

ROUTE_PLAN_RE = re.compile(r"Route: \d+ Abschnitte, (Hilfen: .*)$")
ROUTE_HELP_RE = re.compile(r"Route: Hilfe [^:]+: .*\(([^()]*):\d+\)\s*$")
HELPS_RE = re.compile(r"Hilfen: (\d+)(?: \(([^)]*)\))?\s*$")
ROUTE_RE = re.compile(r"route: (abschnitt|ende|gap geschlossen|gap|fertig|beginn|einstieg|probe)(?: (.*))?$")
FAILURE_RE = re.compile(r"FEHLER: (.*)$")


@dataclass
class RunInfo:
    helps: int | None = None
    helps_by_kind: dict[str, int] = field(default_factory=dict)
    route_helps_by_kind: dict[str, int] = field(default_factory=dict)  # what the route itself holds (line "Route: ...")
    route_help_places: list[str] = field(default_factory=list)  # section of each help in the route ("C1M5 family")
    started: list[str] = field(default_factory=list)  # Abschnitte, die begonnen haben
    finished: list[str] = field(default_factory=list)  # Abschnitte, die zu Ende liefen
    gap: str = ""  # "NAME: MELDUNG" der Lücke, an der der Lauf endete
    gap_closed: str = ""
    wins: int = 0
    failure: str = ""  # erste Fehlerzeile der Debug-Schnittstelle


def parse_seeds(text: str) -> list[int]:
    """'1-8', '1..8', '1,3,5', '5' und Mischungen wie '1-3,7' in eine aufsteigende Liste ohne Doppelte."""
    seeds: set[int] = set()
    for part in text.split(","):
        part = part.strip().replace("..", "-")
        if not part:
            continue
        match = re.fullmatch(r"(\d+)(?:-(\d+))?", part)
        if not match:
            raise ValueError(f"Saat '{part}': erwartet N oder A-B")
        low = int(match.group(1))
        high = int(match.group(2) or low)
        if high < low or high > 4294967295:
            raise ValueError(f"Saat '{part}': ungültiger Bereich")
        if high - low > 1000:
            raise ValueError(f"Saat '{part}': mehr als 1000 Saaten auf einmal")
        seeds.update(range(low, high + 1))
    if not seeds:
        raise ValueError("keine Saat angegeben")
    return sorted(seeds)


def parse_helps_line(line: str) -> tuple[int, dict[str, int]] | None:
    """'Hilfen: 3 (fester Seed 1, Eingriff in Daten 1, Cheat 1)' -> (3, {...}); Artnamen enthalten Leerzeichen."""
    match = HELPS_RE.search(line)
    if not match:
        return None
    kinds: dict[str, int] = {}
    for part in (match.group(2) or "").split(","):
        part = part.strip()
        if not part:
            continue
        name, _, number = part.rpartition(" ")
        if not name or not number.isdigit():
            return None
        kinds[name] = int(number)
    return int(match.group(1)), kinds


def parse_log(log_text: str, debug_text: str = "") -> RunInfo:
    """Wertet restta.log und debug_out.txt aus: Hilfen (letzte Zeile gilt), Marken der Route, Siege, erster Fehler."""
    info = RunInfo()
    for raw in log_text.splitlines():
        plan = ROUTE_PLAN_RE.search(raw)
        if plan:  # the helps in the route's lines, before the run starts: not the total of the run
            parsed_plan = parse_helps_line(plan.group(1))
            info.route_helps_by_kind = parsed_plan[1] if parsed_plan else {}
            continue
        help_line = ROUTE_HELP_RE.search(raw)
        if help_line:
            info.route_help_places.append(help_line.group(1))
            continue
        parsed = parse_helps_line(raw)
        if parsed:
            info.helps, info.helps_by_kind = parsed
        if WIN_MARK in raw and "dbg|" not in raw:  # not the line of the command 'waitfor log "..."'
            info.wins += 1
    for raw in (debug_text or log_text).splitlines():
        # Die Zeile des Befehls ("> [3] echo "route: ...") trägt dieselbe Marke wie seine Ausgabe: nur die Ausgabe zählt.
        mark = None if 'echo "route:' in raw else ROUTE_RE.search(raw)
        if mark:
            apply_mark(info, mark.group(1), (mark.group(2) or "").strip())
        failure = FAILURE_RE.search(raw)
        if failure and not info.failure:
            info.failure = failure.group(1).strip()
    return info


def apply_mark(info: RunInfo, kind: str, rest: str) -> None:
    if kind == "abschnitt":
        info.started.append(rest)
    elif kind == "ende":
        info.finished.append(rest)
    elif kind == "gap":
        info.gap = rest
    elif kind == "gap geschlossen":
        info.gap_closed = rest


def classify(exit_code: int | None, info: RunInfo) -> str:
    """Kurzes Urteil zu einem Lauf; None als Exit-Code heißt: die Wache hat ihn beendet."""
    if exit_code is None:
        return "Zeitgrenze (Wache)"
    verdicts = {
        EXIT_DONE: "durch",
        EXIT_GAP: "Lücke bekannt",
        EXIT_GAP_CLOSED: "Lücke geschlossen: Zeile gap entfernen",
        EXIT_SCRIPT_FAILED: "Hänger",
        EXIT_SCRIPT_UNFINISHED: "Grenze (Ticks) erreicht",
        EXIT_WATCHDOG: "Zeitgrenze (Testrahmen)",
    }
    return verdicts.get(exit_code, f"Fehler (Exit {exit_code})")


def is_green(exit_code: int | None) -> bool:
    return exit_code in (EXIT_DONE, EXIT_GAP)


@dataclass
class Row:
    seed: int
    exit_code: int | None
    seconds: float
    info: RunInfo

    @property
    def verdict(self) -> str:
        return classify(self.exit_code, self.info)

    @property
    def last_section(self) -> str:
        if self.info.finished:
            return self.info.finished[-1]
        return self.info.started[-1] if self.info.started else "-"


def relative(file: Path) -> str:
    try:
        return file.resolve().relative_to(ROOT).as_posix()
    except ValueError:
        return file.name


Missions = dict[str, tuple[str, str, tuple[str, ...]]]


def route_missions(script: Path) -> Missions:
    """Missions of a route (file or folder) in playing order: mission -> (its last section, the file of that section
    relative to the repository when it lies in it, all its sections). A section of the engine is a route file (stem of
    the name, '02_c1m2'); it belongs to a mission when one of its 'step' lines starts with the mission code
    ('step C1M2 briefing'). The menu and the training intro belong to none."""
    files = sorted(script.glob("*.route")) if script.is_dir() else [script]
    missions: Missions = {}
    for file in files:
        steps = (re.match(r"step (.+?)\s*$", line) for line in read_text(file).splitlines())
        for code in dict.fromkeys(m.group(1) for s in steps if s and (m := MISSION_RE.match(s.group(1)))):
            missions[code] = (file.stem, relative(file), (*missions.get(code, ("", "", ()))[2], file.stem))
    return missions


def won_missions(row: Row, missions: Missions) -> list[str]:
    """Missions this run won with a player's inputs only: the run came through (or stopped at a known gap), the last
    section of the mission ran to its end, and no help but the fixed seed belongs to it. A help of the route counts
    against the mission of its section; any other help (a cheat, a direct start) or one in a section of no mission
    counts against the whole run. Every won mission logs one win line, so the first 'wins' of the finished missions (in
    playing order) are the won ones."""
    info = row.info
    if not is_green(row.exit_code):
        return []
    other = {k: n - info.route_helps_by_kind.get(k, 0) for k, n in info.helps_by_kind.items() if k != SEED_HELP}
    if any(n > 0 for n in other.values()):
        return []
    helped = set()
    for section in info.route_help_places:
        owners = {m for m, (_, _, sections) in missions.items() if section in sections}
        if not owners:
            return []
        helped |= owners
    done = [m for m, (last, _, _) in missions.items() if last in info.finished]
    return [m for m in done[: info.wins] if m not in helped]


def wins_record(rows: list[Row], missions: Missions, commit: str, old: dict | None = None) -> dict:
    """The lowest seed that won each mission of this route, in playing order. Missions of other routes (the campaign
    and the training are two) stay as they were in old; the missions of this route are taken from the rows alone."""
    found: dict[str, dict] = {}
    for row in sorted(rows, key=lambda r: r.seed):
        for mission in won_missions(row, missions):
            found.setdefault(mission, {"seed": row.seed, "commit": commit, "route": missions[mission][1]})
    kept = {m: v for m, v in (old or {}).items() if m not in missions}
    return {"missions": {**kept, **{m: found[m] for m in missions if m in found}}}


def head_commit() -> str:
    done = subprocess.run(["git", "rev-parse", "--short=7", "HEAD"], cwd=ROOT, capture_output=True, text=True, check=False)
    return done.stdout.strip() or "unknown"


def format_table(rows: list[Row]) -> str:
    """Tabelle je Saat plus Zusammenfassung (Spannweite der Hilfen: Handbuch 30 verlangt mehrere Startwerte)."""
    head = ["Saat", "Exit", "Ergebnis", "Abschnitte", "zuletzt", "Siege", "Hilfen", "Sekunden"]
    body = [
        [
            str(r.seed),
            "-" if r.exit_code is None else str(r.exit_code),
            r.verdict,
            f"{len(r.info.finished)}/{len(r.info.started)}",
            r.last_section,
            str(r.info.wins),
            "?" if r.info.helps is None else str(r.info.helps),
            f"{r.seconds:.0f}",
        ]
        for r in rows
    ]
    widths = [max(len(line[i]) for line in [head, *body]) for i in range(len(head))]
    lines = ["  ".join(cell.ljust(widths[i]) for i, cell in enumerate(line)).rstrip() for line in [head, *body]]
    lines.insert(1, "  ".join("-" * w for w in widths))
    lines.append("")
    lines.extend(summary_lines(rows))
    return "\n".join(lines)


def summary_lines(rows: list[Row]) -> list[str]:
    green = [r for r in rows if is_green(r.exit_code)]
    out = [f"{len(green)} von {len(rows)} Saaten grün (durch oder bekannte Lücke)"]
    done = [r for r in rows if r.exit_code == EXIT_DONE]
    out.append(f"{len(done)} von {len(rows)} Saaten bis zum Ende durchgelaufen")
    helps = [r.info.helps for r in rows if r.info.helps is not None]
    if helps:
        out.append(f"Hilfen: kleinste {min(helps)}, mittlere {statistics.median(helps):g}, größte {max(helps)}")
    for r in rows:
        if r.info.failure and not is_green(r.exit_code):
            out.append(f"Saat {r.seed}: {r.info.failure}")
    return out


def build_command(exe: str, data: str, script: str, seed: int, ini: str, options: "Options") -> list[str]:
    """Kommandozeile eines Laufs: im Hintergrund, kopflos, Zeitraffer, mit Saat, Route und Grenze in Ticks."""
    args = ["nomovies", "--data", data, "--settings", ini, "--log", str(Path(ini).with_name("restta.log")), "--background", "--nosound", "--headless", "--speed", "0"]
    args += ["-autopilot-seed", str(seed), "--ticks", str(options.ticks), "--script", script]
    for name, value in (("-autopilot-from", options.from_), ("-autopilot-to", options.to)):
        if value:
            args += [name, value]
    if not options.via_launcher:
        return [exe, *args]
    # Programmstart wie ein Spieler: der Launcher (Knopf Play, Schalter -play) legt restta.exe neben sich an und gibt ihren
    # Exit-Code weiter (-play im Kern aus anvil); -quit schließt sein Fenster danach (sonst bleibt der Prozess stehen).
    return [str(Path(exe).with_name(LAUNCHER_EXE)), *args, "-background", "-play", "-quit"]


def build_env(options: "Options", home: str) -> dict[str, str]:
    """Umgebung eines Laufs: Hintergrundmodus, eigener Benutzerordner (Spielstände). The sections go as switches."""
    env = dict(os.environ)
    env["RESTTA_BACKGROUND"] = "1"
    env["USERPROFILE"] = home
    for name in ("RESTTA_PLAY_FROM", "RESTTA_PLAY_TO"):  # of the caller, they would cut the route unseen
        env.pop(name, None)
    if options.probe_gaps:
        env["RESTTA_PLAY_PROBE_GAPS"] = "1"
    else:
        env.pop("RESTTA_PLAY_PROBE_GAPS", None)
    return env


@dataclass
class Options:
    exe: str
    data: str
    script: str
    out: Path
    ticks: int = DEFAULT_TICKS
    timeout_s: int = DEFAULT_TIMEOUT_S
    from_: str = ""
    to: str = ""
    probe_gaps: bool = False
    via_launcher: bool = False


def read_text(path: Path) -> str:
    try:
        return path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return ""


def run_seed(seed: int, options: Options) -> Row:
    """Ein Lauf: eigener Ordner, restta.ini mit 640x480, Prozess mit Wache, Log und Ausgabe einsammeln."""
    folder = (options.out / f"saat-{seed}").resolve()  # der Prozess läuft in diesem Ordner: alle Pfade absolut
    folder.mkdir(parents=True, exist_ok=True)
    ini = folder / "restta.ini"
    ini.write_text("[Display]\nwidth=640\nheight=480\n", encoding="utf-8")
    log = folder / "restta.log"
    log.unlink(missing_ok=True)
    cmd = build_command(str(Path(options.exe).resolve()), str(Path(options.data).resolve()), str(Path(options.script).resolve()), seed, str(ini), options)
    started = time.monotonic()
    exit_code: int | None
    try:
        done = subprocess.run(cmd, cwd=folder, env=build_env(options, str(folder)), timeout=options.timeout_s, check=False,
                              creationflags=PRIORITY)
        exit_code = done.returncode
    except subprocess.TimeoutExpired:
        exit_code = None
    seconds = time.monotonic() - started
    return Row(seed, exit_code, seconds, parse_log(read_text(log), read_text(folder / "debug_out.txt")))


def default_jobs() -> int:
    """RESTTA_JOBS or 3: at most that many games of one test run at once."""
    text = os.environ.get("RESTTA_JOBS", "")
    return max(1, int(text)) if text.isdigit() else 3


def parse_arguments(argv: list[str]) -> tuple[argparse.Namespace, list[int]]:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--exe", default=str(ROOT / "build" / "Release" / "restta.exe"), help="restta.exe der Engine")
    ap.add_argument("--data", default=os.environ.get("RESTTA_DATA", ""), help="Spielordner (Vorgabe: RESTTA_DATA)")
    ap.add_argument("--script", default=str(ROOT / "tests" / "playthrough"), help="Route: Datei .route oder Ordner")
    ap.add_argument("--seeds", default="1-8", help="Saaten, z.B. 1-8 oder 1,2,5 (Vorgabe 1-8)")
    ap.add_argument("--seed", type=int, default=0, help="one seed, instead of --seeds")
    ap.add_argument("--ticks", type=int, default=DEFAULT_TICKS, help="Grenze je Lauf in Logikticks")
    ap.add_argument("--timeout-s", type=int, default=DEFAULT_TIMEOUT_S, help="Wache je Lauf in Sekunden (nur gegen Hänger)")
    ap.add_argument("--from", dest="from_", default="", help="-autopilot-from: ab diesem Abschnitt, mit dem Stand des letzten grünen Laufs derselben Saat unter --out")
    ap.add_argument("--to", default="", help="-autopilot-to: bis zu diesem Abschnitt")
    ap.add_argument("--probe-gaps", action="store_true", help="RESTTA_PLAY_PROBE_GAPS: Zeilen hinter gap spielen")
    ap.add_argument("--via-launcher", action="store_true", help="Start über restta-launcher.exe -play (Programmstart wie ein Spieler)")
    ap.add_argument("--out", default=str(ROOT / "work" / "autopilot"), help="Ordner für Läufe, Logs und Tabelle")
    ap.add_argument("--jobs", type=int, default=default_jobs(), help="seeds side by side (default RESTTA_JOBS or 3)")
    ap.add_argument("--dry-run", action="store_true", help="nur die Kommandozeilen zeigen, nichts starten")
    ap.add_argument("--record", action="store_true", help="gewonnene Einsätze nach progress/engine-wins.json (ganze Strecke)")
    args = ap.parse_args(argv)
    if args.ticks < 1 or args.timeout_s < 1 or args.jobs < 1:
        ap.error("--ticks, --timeout-s und --jobs ab 1")
    if args.record and (args.from_ or args.to or args.probe_gaps or args.via_launcher):
        ap.error("--record nur für die ganze Strecke ohne --from, --to, --probe-gaps und --via-launcher")
    try:
        seeds = parse_seeds(str(args.seed) if args.seed > 0 else args.seeds)
    except ValueError as error:
        ap.error(str(error))
    return args, seeds


def main(argv: list[str] | None = None) -> int:
    args, seeds = parse_arguments(sys.argv[1:] if argv is None else argv)
    options = Options(args.exe, args.data, args.script, Path(args.out), args.ticks, args.timeout_s, args.from_, args.to, args.probe_gaps, args.via_launcher)
    if args.dry_run:
        for seed in seeds:
            ini = str(options.out / f"saat-{seed}" / "restta.ini")
            print(" ".join(build_command(options.exe, options.data or "<Spielordner>", options.script, seed, ini, options)))
        return 0
    if not Path(options.exe).is_file():
        print(f"Exe fehlt: {options.exe}", file=sys.stderr)
        return 1
    if options.via_launcher and not Path(options.exe).with_name(LAUNCHER_EXE).is_file():
        print(f"Launcher fehlt: {Path(options.exe).with_name(LAUNCHER_EXE)}", file=sys.stderr)
        return 1
    if not options.data or not Path(options.data).is_dir():
        print("Spielordner fehlt (--data oder RESTTA_DATA)", file=sys.stderr)
        return 1
    def play(seed: int) -> Row:
        print(f"Saat {seed} ...", flush=True)
        return run_seed(seed, options)

    # The launcher writes its own log and settings beside the exe: one at a time with it.
    with ThreadPoolExecutor(1 if args.via_launcher else args.jobs) as pool:
        rows = list(pool.map(play, seeds))
    table = format_table(rows)
    if options.from_ or options.to:
        table += "\nTeillauf: zählt nicht als Abnahme (Handbuch 30), vor dem Push die ganze Strecke fahren"
    print(table)
    options.out.mkdir(parents=True, exist_ok=True)
    (options.out / "tabelle.txt").write_text(table + "\n", encoding="utf-8")
    if args.record:
        old = json.loads(read_text(WINS_FILE) or "{}").get("missions", {})
        record = wins_record(rows, route_missions(Path(options.script)), head_commit(), old)
        WINS_FILE.write_text(json.dumps(record, indent=1) + "\n", encoding="utf-8", newline="\n")
        print(f"{len(record['missions'])} gewonnene Einsätze nach {WINS_FILE.relative_to(ROOT).as_posix()}: "
              + ", ".join(record["missions"]))
    return 0 if all(is_green(r.exit_code) for r in rows) else 1


if __name__ == "__main__":
    sys.exit(main())
