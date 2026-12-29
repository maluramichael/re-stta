"""Fortschritt der Engine restta messen, festhalten und als Chart zeigen.

Vorlage: re-playbook/templates/tools/progress.py (Handbuch 16, Entscheidung 13.49). Daneben misst tools/progress.py
getrennt den Nachbau mit Hooks (Funktionen und Byte); dieses Skript ändert dessen Block in der README nicht.

Deterministisch: Die Ausgaben hängen nur an eingecheckten Dateien, gleicher Stand ergibt Byte für Byte dieselben
Ausgaben, auch auf GitHub ohne Spieldaten.
  Eingaben (eingecheckt):
  - progress/features.txt        Bereich | Funktion | Testfälle (Teile von Testnamen, Regeln im Kopf der Datei)
  - progress/engine-results.json bestandene und gescheiterte Fälle des letzten vollen Testlaufs (--record)
  - progress/engine-results-<system>.json  only the 'platform: ' cases of a run on Linux or macOS (--record --platform)
  - progress/engine-wins.json    missions won by the autopilot with a player's inputs only (tools/autopilot.py --record),
                                 each counts as the case 'win: <mission>'
  - docs/release-gaps.md         every open feature in a player's words; --check fails when it differs from the open ones
  - progress/engine-verlauf.csv  eine Zeile je aufgezeichnetem geänderten Stand
  Ausgaben (eingecheckt, nur von diesem Skript geschrieben):
  - docs/engine-progress.svg     chart: a bar with the state of today, below it tested and known features, one point a day
  - docs/engine-progress-dark.svg  the same for the dark mode of GitHub
  - docs/engine-progress.md      Tabelle je Bereich
  - README.md                    Block zwischen <!-- engine-status:start --> und <!-- engine-status:end -->, direkt
                                 vor dem Block des Nachbaus, beide oben vor den Bildern und jeder Überschrift

Aufzeichnen ist ein eigener Schritt mit Spieldaten: --record liest test-results.json (schreibt restta_tests bei
einem Lauf ohne Filter neben sich) und übernimmt es nur, wenn kein Fall übersprungen wurde.
A run older than the last line of engine-verlauf.csv is not taken either.
  {"failures": 0, "cases": {"name": true, ...}, "skipped": [...], "progress": {}}

Aufruf:
  uv run --no-project python -I tools/engine_progress.py             Ausgaben aus den Eingaben neu schreiben
  uv run --no-project python -I tools/engine_progress.py --record    letzten vollen Testlauf übernehmen, dann schreiben
      (build/Release/test-results.json, anderer Build-Ordner: --results DATEI)
  ... --record --platform linux|macos --results FILE                 take only the platform cases of that system's run
  uv run --no-project python -I tools/engine_progress.py --run       restta_tests im Hintergrundmodus (RESTTA_DATA
      nötig), dann --record
  uv run --no-project python -I tools/engine_progress.py --check     nichts schreiben, Exit 1, wenn Ausgaben veraltet
  uv run --no-project python -I tools/engine_progress.py --backfill  frühere Stände aus der Git-History rekonstruieren
Auf GitHub (ohne uv): python -I tools/engine_progress.py --check
"""

from __future__ import annotations

import argparse
import csv
import html
import io
import json
import os
import re
import subprocess
import sys
from datetime import date, datetime
from pathlib import Path

# Projekt
GAME = "Starship Troopers: Terran Ascendancy"  # title of the chart
TEST_EXE = "restta_tests.exe"
BACKGROUND_ENV = "RESTTA_BACKGROUND"  # Hintergrundmodus für --run (Handbuch 18)
DATA_ENV = "RESTTA_DATA"
TEST_SOURCES = "engine/tests"  # für --backfill

REPO = Path(__file__).resolve().parent.parent
BUILD = REPO / "build" / "Release"
FEATURES = REPO / "progress" / "features.txt"
RESULTS = REPO / "progress" / "engine-results.json"
HISTORY = REPO / "progress" / "engine-verlauf.csv"
SVG = REPO / "docs" / "engine-progress.svg"
SVG_DARK = REPO / "docs" / "engine-progress-dark.svg"
MD = REPO / "docs" / "engine-progress.md"
README = REPO / "README.md"
WINS = REPO / "progress" / "engine-wins.json"
GAPS = REPO / "docs" / "release-gaps.md"
PLATFORMS = ("linux", "macos")
PLATFORM_CASE = "platform: "
WIN_CASE = "win: "
HEADER = ["zeit", "commit", "funktionen", "funktionen_gesamt", "quelle"]

Features = list[tuple[str, str, list[str]]]


def parse_features(text: str) -> Features:
    out = []
    for number, line in enumerate(text.splitlines(), 1):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        parts = [p.strip() for p in line.split("|")]
        if len(parts) != 3 or not all(parts):
            sys.exit(f"progress/features.txt Zeile {number}: erwartet 'Bereich | Funktion | Testfälle'")
        area, name, tests = parts
        out.append((area, name, [] if tests == "-" else [t.strip() for t in tests.split(",") if t.strip()]))
    return out


def git(*args: str) -> str:
    return subprocess.run(["git", *args], cwd=REPO, capture_output=True, text=True, encoding="utf-8").stdout


def read_text(path: Path) -> str:
    # Zeilenenden vereinheitlichen: mit core.autocrlf kommen Dateien auf Windows mit CRLF aus dem Checkout.
    return path.read_text(encoding="utf-8").replace("\r\n", "\n") if path.exists() else ""


def by_time(rows: list[dict]) -> list[dict]:
    return sorted(rows, key=lambda r: datetime.fromisoformat(r['zeit']))


def load_history() -> list[dict]:
    text = read_text(HISTORY)
    return list(csv.DictReader(io.StringIO(text))) if text else []


def history_text(rows: list[dict]) -> str:
    buf = io.StringIO()
    w = csv.DictWriter(buf, fieldnames=HEADER, lineterminator="\n")
    w.writeheader()
    w.writerows(rows)
    return buf.getvalue()


def load_results() -> dict:
    text = read_text(RESULTS)
    return json.loads(text) if text else {"cases": [], "failed": []}


def platform_file(system: str) -> Path:
    return RESULTS.with_name(f"{RESULTS.stem}-{system}.json")


def load_wins() -> dict:
    """Missions the autopilot won (tools/autopilot.py --record): mission -> seed, commit, route."""
    text = read_text(WINS)
    return json.loads(text).get("missions", {}) if text else {}


def with_platforms(results: dict) -> dict:
    """The Windows results plus the platform cases of the other systems and the missions won by the autopilot."""
    cases, failed = list(results.get("cases", [])), list(results.get("failed", []))
    cases += [WIN_CASE + mission for mission in load_wins()]
    for system in PLATFORMS:
        text = read_text(platform_file(system))
        if text:
            other = json.loads(text)
            cases += other["cases"]
            failed += other["failed"]
    return {"cases": cases, "failed": failed}


def is_done(tests: list[str], passed: list[str], failed: list[str]) -> bool:
    """Jeder Teil trifft mindestens einen bestandenen Fall und keinen gescheiterten."""
    return bool(tests) and all(
        any(t in name for name in passed) and not any(t in name for name in failed) for t in tests)


def measure(features: Features, results: dict) -> dict[str, list[tuple[str, bool]]]:
    passed, failed = results.get("cases", []), results.get("failed", [])
    areas: dict[str, list[tuple[str, bool]]] = {}
    for area, name, tests in features:
        areas.setdefault(area, []).append((name, is_done(tests, passed, failed)))
    return areas


def count(areas: dict) -> tuple[int, int]:
    return sum(d for v in areas.values() for _, d in v), sum(len(v) for v in areas.values())


def unmatched(features: Features, results: dict) -> list[str]:
    """Testfall-Teile, die keinen Fall des aufgezeichneten Laufs treffen: noch nicht gebaut oder vertippt."""
    names = results.get("cases", []) + results.get("failed", [])
    if not names:
        return []
    # A "win: " case exists only after the autopilot won the mission; until then it is open, not mistyped.
    return sorted({t for _, _, tests in features for t in tests
                   if not t.startswith(WIN_CASE) and not any(t in n for n in names)})


GAP_ITEM = re.compile(r"^- ((?:\*\*.+?\*\*(?:, )?)+)", re.M)  # an item opens with one or more bold feature names
GAP_NAME = re.compile(r"\*\*(.+?)\*\*")


def open_features(features: Features, results: dict) -> list[str]:
    passed, failed = results.get("cases", []), results.get("failed", [])
    return [name for _, name, tests in features if not is_done(tests, passed, failed)]


def gap_problems(features: Features, results: dict, text: str) -> list[str]:
    """Open features that docs/release-gaps.md does not name, and names in it that are not open (any more).
    A list item opens with the bold feature name(s): '- **<feature name>**: what a player misses, card'."""
    listed = [name for item in GAP_ITEM.findall(text) for name in GAP_NAME.findall(item)]
    open_ = open_features(features, results)
    return ([f"open feature not in docs/release-gaps.md: {n}" for n in open_ if n not in listed]
            + [f"docs/release-gaps.md names no open feature: {n}" for n in listed if n not in open_])


LIGHT = {"bg": "#ffffff", "ink": "#1f2328", "mute": "#59636e", "grid": "#d1d9e0", "tested": "#0969da"}
DARK = {"bg": "#0d1117", "ink": "#e6edf3", "mute": "#9198a1", "grid": "#30363d", "tested": "#4493f8"}


def day_text(day: str) -> str:
    """2026-12-05 as "5 Dec 2026", the same on every system and in every language."""
    d = date.fromisoformat(day)
    return f"{d.day} {'Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec'.split()[d.month - 1]} {d.year}"


def smooth_path(xs: list[float], ys: list[float]) -> str:
    """A curve through all points that never overshoots them (monotone cubic), so it shows no number that never was."""
    path = f"M{xs[0]:.1f},{ys[0]:.1f}"
    if len(xs) < 2:
        return path
    slope = [(ys[i + 1] - ys[i]) / (xs[i + 1] - xs[i]) for i in range(len(xs) - 1)]
    inner = [0 if a * b <= 0 else 2 * a * b / (a + b) for a, b in zip(slope, slope[1:])]
    tangent = [slope[0], *inner, slope[-1]]
    for i in range(len(xs) - 1):
        h = (xs[i + 1] - xs[i]) / 3
        path += (f"C{xs[i] + h:.1f},{ys[i] + tangent[i] * h:.1f} "
                 f"{xs[i + 1] - h:.1f},{ys[i + 1] - tangent[i + 1] * h:.1f} {xs[i + 1]:.1f},{ys[i + 1]:.1f}")
    return path


def svg(rows: list[dict], done: int, total: int, color: dict[str, str]) -> str:
    """The bar shows done of total, the curve the history (sorted by time) with the last state of each day."""
    width, height, margin = 820, 330, 28
    full = width - 2 * margin
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}" '
           'font-family="-apple-system,Segoe UI,Helvetica,Arial,sans-serif">',
           f'<rect width="{width}" height="{height}" rx="10" fill="{color["bg"]}" stroke="{color["grid"]}"/>']

    def text(x: float, y: float, s: str, size: int, fill: str = "ink", anchor: str = "start", weight: int = 400) -> None:
        out.append(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" fill="{color[fill]}" text-anchor="{anchor}" '
                   f'font-weight="{weight}">{html.escape(s)}</text>')

    text(margin, 36, GAME, 17, weight=600)
    text(width - margin, 36, f"{done} of {total} known features tested", 14, "mute", "end")
    out.append(f'<rect x="{margin}" y="54" width="{full}" height="16" rx="8" fill="{color["grid"]}"/>')
    if done:
        out.append(f'<rect x="{margin}" y="54" width="{max(16, full * done / total):.1f}" height="16" rx="8" '
                   f'fill="{color["tested"]}"/>')
    text(margin, 112, "Features over time", 13, weight=600)
    text(margin + 140, 112, "tested", 12, "tested", weight=600)
    text(margin + 190, 112, "known", 12, "mute")

    days = {r["zeit"][:10]: (int(r["funktionen"]), int(r["funktionen_gesamt"])) for r in rows}
    left, right, top, bottom = margin + 34, width - margin, 136, 286
    most = max([n for state in days.values() for n in state] or [total])
    step = 20 if most <= 60 else 50 * -(-most // 300)  # at most six steps
    y_max = max(1, -(-most // step)) * step

    def y(value: int) -> float:
        return bottom - (bottom - top) * value / y_max

    for value in range(0, y_max + 1, step):
        out.append(f'<line x1="{left}" x2="{right}" y1="{y(value):.1f}" y2="{y(value):.1f}" stroke="{color["grid"]}"/>')
        text(left - 8, y(value) + 4, str(value), 11, "mute", "end")
    if not days:
        text((left + right) / 2, (top + bottom) / 2 - 8, "no recorded test run yet", 13, "mute", "middle")
        return "\n".join([*out, "</svg>"]) + "\n"

    # Whole days, not timestamps: those would depend on the time zone of the machine.
    first, last = min(days), max(days)
    start = date.fromisoformat(first).toordinal()
    span = max(1, date.fromisoformat(last).toordinal() - start)
    xs = [left + (date.fromisoformat(d).toordinal() - start) / span * (right - left) for d in days]
    tested, known = ([y(state[i]) for state in days.values()] for i in (0, 1))
    if len(days) == 1:  # one point is no curve
        out.append(f'<circle cx="{xs[0]:.1f}" cy="{known[0]:.1f}" r="4" fill="none" stroke="{color["mute"]}" stroke-width="1.5"/>')
        out.append(f'<circle cx="{xs[0]:.1f}" cy="{tested[0]:.1f}" r="4" fill="{color["tested"]}"/>')
    else:
        curve = smooth_path(xs, tested)
        out.append(f'<path d="{curve}L{xs[-1]:.1f},{bottom}L{xs[0]:.1f},{bottom}Z" fill="{color["tested"]}" opacity=".14"/>')
        out.append(f'<path d="{smooth_path(xs, known)}" fill="none" stroke="{color["mute"]}" stroke-width="1.5" '
                   'stroke-dasharray="4 4"/>')
        out.append(f'<path d="{curve}" fill="none" stroke="{color["tested"]}" stroke-width="2.5" stroke-linecap="round"/>')
        text(right, bottom + 22, day_text(last), 11, "mute", "end")
    text(left, bottom + 22, day_text(first), 11, "mute")
    return "\n".join([*out, "</svg>"]) + "\n"


def picture(folder: str, alt: str) -> str:
    """The chart over the full width, light or dark as the reader has set GitHub."""
    return (f'<p align="center">\n<picture>\n<source media="(prefers-color-scheme: dark)" srcset="{folder}{SVG_DARK.name}">\n'
            f'<img src="{folder}{SVG.name}" alt="{alt}" width="100%">\n</picture>\n</p>')


NATIVE_BLOCK = r"<!-- status:start -->.*?<!-- status:end -->"  # Nachbau, geschrieben von tools/progress.py
ENGINE_BLOCK = r"<!-- engine-status:start -->.*?<!-- engine-status:end -->"
# Was nicht vor den Statusblöcken stehen darf: Galerie, Bilder (außer Badges und dem Kopfbild docs/images/banner.*) und
# andere Überschriften (außer "What you get").
BELOW_STATUS = re.compile(
    r"^(?:<!-- gallery:start -->|## (?!Status$|What you get$)|(?!\[!\[|[^\n]*(?:/assets/badge/|docs/images/banner\.))[^\n]*(?:!\[|<img\b))", re.M)


def place_status(text: str, block: str) -> str:
    """Engine-Block oben unter Titel, Badges und Kurzbeschreibung, direkt vor dem Block des Nachbaus. Steht dieser
    nicht oben, wandern beide dorthin."""
    full = f"<!-- engine-status:start -->\n{block}\n<!-- engine-status:end -->"
    text = re.sub(rf"{ENGINE_BLOCK}\n*", "", text, flags=re.S)
    native = re.search(NATIVE_BLOCK, text, flags=re.S)
    if not native:
        sys.exit("README.md: Block <!-- status:start --> des Nachbaus fehlt")
    if BELOW_STATUS.search(text[: native.start()]):
        rest = re.sub(rf"(?:^## (?:Status|Progress)\n+)?{NATIVE_BLOCK}\n*", "", text, count=1, flags=re.S | re.M)
        first = BELOW_STATUS.search(rest)
        at = first.start() if first else len(rest)
        text = rest[:at].rstrip("\n") + f"\n\n## Status\n\n{native.group(0)}\n\n" + rest[at:]
        native = re.search(NATIVE_BLOCK, text, flags=re.S)
    return text[: native.start()] + full + "\n\n" + text[native.start():]


def render(features: Features, results: dict, rows: list[dict]) -> dict[Path, str]:
    """Alle Ausgaben als Text, nur aus den Eingaben (keine Uhr, kein Testlauf)."""
    rows = by_time(rows)
    areas = measure(features, results)
    done, total = count(areas)
    summary = f"{done} of {total} known features tested"
    as_of = f"As of {day_text(rows[-1]['zeit'][:10])}" if rows else "No recorded test run yet"
    md = ["# Engine progress", "",
          "Generated by `tools/engine_progress.py` from the last recorded full test run with game data. \"Known\" is our "
          "own list of what the game can do (`progress/features.txt`). A feature counts as tested only when all of its "
          "test cases pass (results: `progress/engine-results.json`, history: `progress/engine-verlauf.csv`). The "
          "progress of the hook rebuild is measured separately in `docs/fortschritt.md`.", "",
          f"**{summary}.** {as_of}.", "", picture("", summary), "", "| Area | Tested | Features |", "|---|---|---|"]
    for area, items in areas.items():
        names = ", ".join(f"**{n}**" if ok else n for n, ok in items)
        md.append(f"| {area} | {sum(d for _, d in items)} of {len(items)} | {names} |")
    md += ["", "Bold: tested. Plain: open."]

    block = (f"**{summary}.** {as_of}, details in [docs/engine-progress.md](docs/engine-progress.md).\n\n"
             + picture("docs/", summary))
    return {SVG: svg(rows, done, total, LIGHT), SVG_DARK: svg(rows, done, total, DARK), MD: "\n".join(md) + "\n",
            README: place_status(read_text(README), block)}


def record(features: Features, rows: list[dict], source: Path) -> tuple[dict, list[dict]] | None:
    if not source.exists():
        print(f"keine {source}: erst {TEST_EXE} ohne Filter mit {DATA_ENV} laufen lassen (oder --run)")
        return None
    # A run from before the last recorded state is a leftover of an older build, for example build/Release of a checkout
    # that has not been built for days. Taking it would replace newer results with older ones, and the pre-push hook
    # records on every push.
    if rows and source.stat().st_mtime < datetime.fromisoformat(rows[-1]["zeit"]).timestamp():
        print(f"{source} is older than the last recorded state ({rows[-1]['zeit']}), not taken: "
              "build and run the tests again (or --run)")
        return None
    raw = json.loads(source.read_text(encoding="utf-8"))
    if raw.get("skipped"):
        print(f"letzter Lauf ohne Spieldaten ({len(raw['skipped'])} Fälle übersprungen), nicht übernommen")
        return None
    cases = raw.get("cases", {})
    if not cases:
        print("letzter Lauf ohne Fälle, nicht übernommen")
        return None
    if raw.get("failures", 1):
        print(f"letzter Lauf mit {raw.get('failures')} Fehlern, Stand wird trotzdem übernommen")
    results = {"cases": sorted(k for k, v in cases.items() if v is True),
               "failed": sorted(k for k, v in cases.items() if v is not True)}
    return results, with_row(features, results, rows)


def with_row(features: Features, results: dict, rows: list[dict]) -> list[dict]:
    done, total = count(measure(features, with_platforms(results)))
    new = {"zeit": datetime.now().astimezone().isoformat(timespec="minutes"),
           "commit": git("rev-parse", "--short=7", "HEAD").strip(), "funktionen": done, "funktionen_gesamt": total,
           "quelle": "gemessen"}
    changed = not rows or rows[-1]["quelle"] != "gemessen" or any(
        str(rows[-1][k]) != str(new[k]) for k in ("funktionen", "funktionen_gesamt"))
    return rows + [new] if changed else rows


def record_platform(source: Path, system: str) -> bool:
    cases = json.loads(source.read_text(encoding="utf-8")).get("cases", {}) if source.exists() else {}
    own = {k: v for k, v in cases.items() if k.startswith(PLATFORM_CASE)}
    if not own:
        print(f"no '{PLATFORM_CASE}' case ran in {source}, nothing recorded")
        return False
    data = {"cases": sorted(k for k, v in own.items() if v is True),
            "failed": sorted(k for k, v in own.items() if v is not True)}
    platform_file(system).write_text(json.dumps(data, indent=1) + "\n", encoding="utf-8", newline="\n")
    return True


def run_tests() -> bool:
    if not os.environ.get(DATA_ENV):
        print(f"--run braucht {DATA_ENV} (Spielordner)")
        return False
    r = subprocess.run([str(BUILD / TEST_EXE)], cwd=REPO, env=dict(os.environ, **{BACKGROUND_ENV: "1"}),
                       capture_output=True, text=True, encoding="utf-8", errors="replace")
    summary = [line for line in r.stdout.splitlines() if " ok, " in line]
    print(summary[-1] if summary else f"{TEST_EXE} ohne Zusammenfassung (Exit {r.returncode})")
    return True


def backfill(features: Features) -> list[dict]:
    """Frühere Stände: an den Commits, die Tests geändert haben, die Fälle, die es damals gab. Committet wurde nur mit
    bestandenem Test, also gilt ein vorhandener Fall als bestanden (Quelle "rekonstruiert")."""
    rows: list[dict] = []
    log = git("log", "--first-parent", "--format=%H %cI", "HEAD", "--", TEST_SOURCES).splitlines()
    name = re.compile(r'^TEST\("((?:[^"\\]|\\.)*)"', re.M)
    for line in reversed(log):
        sha, when = line.split(" ", 1)
        names = sorted(set(name.findall(git("grep", "-h", "-e", '^TEST("', sha, "--", TEST_SOURCES))))
        if not names:
            continue
        done, total = count(measure(features, {"cases": names}))
        if rows and rows[-1]["funktionen"] == done:
            continue
        rows.append({"zeit": when[:16] + when[19:], "commit": sha[:7], "funktionen": done, "funktionen_gesamt": total,
                     "quelle": "rekonstruiert"})
    return rows


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser()
    g = ap.add_mutually_exclusive_group()
    g.add_argument("--record", action="store_true")
    g.add_argument("--run", action="store_true")
    g.add_argument("--check", action="store_true")
    g.add_argument("--backfill", action="store_true")
    ap.add_argument("--platform", choices=PLATFORMS, help="with --record: a run on that system, platform cases only")
    ap.add_argument("--results", type=Path, default=BUILD / "test-results.json", help="Eingabe für --record")
    a = ap.parse_args()
    features = parse_features(read_text(FEATURES))
    results = load_results()
    rows = load_history()

    if a.backfill:
        measured = [r for r in rows if r["quelle"] != "rekonstruiert"]
        first = min((datetime.fromisoformat(r["zeit"]) for r in measured), default=None)
        rows = by_time(measured + [r for r in backfill(features)
                                   if first is None or datetime.fromisoformat(r["zeit"]) < first])
    if a.run and not run_tests():
        return 1
    if a.platform:
        if not a.record or not record_platform(a.results, a.platform):
            return 1
        rows = with_row(features, results, rows)
    elif a.record or a.run:
        got = record(features, rows, a.results)
        if got is None:
            return 1
        results, rows = got
    outputs = render(features, with_platforms(results), rows)

    problems = gap_problems(features, with_platforms(results), read_text(GAPS))
    if a.check:
        for problem in problems:
            print(problem)
        stale = [p.relative_to(REPO).as_posix() for p, text in outputs.items() if read_text(p) != text]
        if stale:
            print("Fortschritt der Engine veraltet, bitte tools/engine_progress.py laufen lassen und committen: "
                  + ", ".join(stale))
        if problems:
            print("docs/release-gaps.md passt nicht zu den offenen Funktionen (Liste: progress/features.txt)")
        if stale or problems:
            return 1
        print("Fortschritt der Engine passt zum Stand")
        return 0

    inputs = {}
    if (a.record or a.run) and not a.platform:
        inputs[RESULTS] = json.dumps(results, indent=1, ensure_ascii=False) + "\n"
    if a.record or a.run or a.backfill:
        inputs[HISTORY] = history_text(rows)
    for path, text in {**inputs, **outputs}.items():
        path.parent.mkdir(exist_ok=True)
        if read_text(path) != text:
            path.write_text(text, encoding="utf-8", newline="\n")
    for token in unmatched(features, with_platforms(results)):
        print(f"Hinweis: kein Testfall passt auf '{token}' (progress/features.txt)")
    for problem in problems:
        print(f"Hinweis: {problem}")
    done, total = count(measure(features, with_platforms(results)))
    print(f"Funktionen {done} von {total}; {len(rows)} Stände im Verlauf")
    return 0


if __name__ == "__main__":
    sys.exit(main())
