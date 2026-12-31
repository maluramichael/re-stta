"""Headless script tests of the engine (decisions 13.42 and 13.43, handbook 29).

    uv run --no-project python -I tools/simtests.py [--exe build/Release/restta.exe] [--data <game folder>]
                                                   [--only part] [--names a,b] [--timeout-sec n] [--jobs n]

Runs tools/restta-scripts/determinismus*.txt, gefecht-*.txt, kampagne-*-sieg.txt and c<K>m<E>*-sieg.txt whose header
names "--headless". --names a,b: exactly these scripts of the folder (tools/affected.py). --only: all scripts of the
folder whose name contains the text. Every run is unseen or in the background, silent, with its own restta.ini in a new
folder below the temp folder; shot paths with "~/" or below the user folder point there too, so test runs overwrite no
existing pictures. The folder stays (output, log, pictures). Without --data the game folder is RESTTA_DATA.

Header lines of a script (comments before the first command):
  # simtests: <switches>    switches of this script, e.g. --mission C1M2 --seed 1. Without the line --mission and --seed
                            count wherever they are in the header.
  # entwurf: <reason>       the script has never won its mission: without --only it is listed as skipped.
  # vergleich: <switches>   several: one run per line with these switches (instead of --headless --speed 0); all runs
                            have to print the same simhash values at the same ticks.
  # auflösung: BxH          resolution in restta.ini. Without the line "Width=B ... Height=H" of the header counts, else
                            640x480 (test runs never depend on the resolution of the machine).
Exit code 0: all good; 1: a run or a comparison failed, or nothing to do.
--jobs: runs side by side, default RESTTA_JOBS or 3, 1 = one after another; the slowest scripts start first. Every run
writes only into its own folder (--log), so several can also share one exe.
"""
from __future__ import annotations

import argparse
import datetime
import fnmatch
import os
import re
import subprocess
import sys
import tempfile
import time
from collections import deque
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import machine  # noqa: F401  (utf-8 output)
from autopilot import PRIORITY, default_jobs

ROOT = Path(__file__).resolve().parent.parent
SCRIPTS = ROOT / "tools" / "restta-scripts"
# The set without --only and --names. tools/affected.py selects from the same one.
SIM_SET = r"^(determinismus.*|gefecht-.*|kampagne-.*-sieg|c\dm\d[a-z]?.*-sieg)\.txt$"
# The longest first: otherwise it starts last and the others wait for it. Measured, the rest is short and alike.
SLOWEST = ("kampagne-c1-sieg", "determinismus-c1m2")


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8-sig", errors="replace") if path.is_file() else ""


def header(text: str) -> dict:
    lines = []
    for line in text.splitlines():
        if line.strip() and not line.lstrip().startswith("#"):
            break
        lines.append(line)
    found: dict = {"args": None, "compare": [], "size": None, "draft": None}
    for line in lines:
        if match := re.match(r"#\s*entwurf:\s*(.+)$", line, re.I):
            found["draft"] = match[1].strip()
        elif match := re.match(r"#\s*simtests:\s*(.+)$", line, re.I):
            found["args"] = match[1].split()
        elif match := re.match(r"#\s*vergleich:\s*(.+)$", line, re.I):
            found["compare"].append(match[1].strip())
        elif match := re.match(r"#\s*auflösung:\s*(\d+)x(\d+)", line, re.I):
            found["size"] = (match[1], match[2])
    joined = "\n".join(lines)
    found["headless"] = "--headless" in joined.lower()
    if found["size"] is None:
        match = re.search(r"Width=(\d+).*?Height=(\d+)", joined, re.I)
        found["size"] = (match[1], match[2]) if match else ("640", "480")
    if found["args"] is None:
        found["args"] = []
        for switch, value in (("--mission", "[A-Za-z0-9_]+"), ("--seed", r"\d+")):
            if match := re.search(rf"{switch}\s+({value})", joined, re.I):
                found["args"] += [switch, match[1]]
    return found


def redirect_shots(text: str, home: str, folder: Path) -> str:
    """Shot paths below the user folder become "~/" (so below the folder of the run), their folders are made."""
    homes = r"[/\\]".join(re.escape(part) for part in re.split(r"[/\\]", home)) if home else ""
    lines = []
    for line in text.splitlines():
        if re.match(r"\s*shot\s", line, re.I):
            if homes:
                line = re.sub(rf"{homes}(?=[/\\])", "~", line, flags=re.I)
            if match := re.match(r'\s*shot\s+"?~[/\\](.+?)"?\s*$', line, re.I):
                (folder / match[1].replace("\\", "/")).parent.mkdir(parents=True, exist_ok=True)  # "\" on POSIX too
        lines.append(line)
    return "".join(f"{line}\n" for line in lines)


def mission_failure(log: str) -> str:
    """A winning script can end with exit 0 although the mission is lost (quit 0 at the end, waitfor log finds earlier
    lines): it counts only when the log has a won mission and no lost one. The words are the ones of the engine."""
    outcomes = [line for line in log.splitlines() if re.search(r"Ausgang (gewonnen|verloren) \(", line, re.I)]
    for line in outcomes:
        if match := re.search(r"Ausgang verloren \((.+)\)", line, re.I):
            return f"lost ({match[1]})"
    return "" if outcomes else "no mission won"


def command(exe: Path, data: str, folder: Path, script: Path, mode: str, switches: list[str]) -> list[str]:
    return [str(exe), "nomovies", "--data", data, "--settings", str(folder / "restta.ini"), "--log",
            str(folder / "restta.log"), "--background", "--nosound", *mode.split(), *switches, "--script",
            str(folder / script.name)]


def start(run: dict, exe: Path, data: str) -> None:
    folder, script = run["folder"], run["script"]
    folder.mkdir(parents=True, exist_ok=True)
    copy = redirect_shots(read(script), os.environ.get("USERPROFILE", ""), folder)
    (folder / script.name).write_text(copy, encoding="utf-8")
    width, height = run["header"]["size"]
    (folder / "restta.ini").write_text(f"[Display]\nwidth={width}\nheight={height}\n", encoding="utf-8")
    run["started"] = time.monotonic()
    # below normal: whoever uses the machine comes first
    run["process"] = subprocess.Popen(command(exe, data, folder, script, run["mode"], run["header"]["args"]),
                                      cwd=folder, env={**os.environ, "USERPROFILE": str(folder)},
                                      stdin=subprocess.DEVNULL, creationflags=PRIORITY)


def complete(run: dict, limit: int) -> None:
    process, folder = run["process"], run["folder"]
    error = ""
    if process.poll() is None:
        process.kill()
        error = f"stopped after {limit} s"
    run["exit"] = process.wait()
    run["seconds"] = round(time.monotonic() - run["started"], 1)
    times = [line for line in read(folder / "restta.log").splitlines() if "spielzeit in" in line.lower()]
    speed = re.search(r"Speed-Modus:\s*(.+)$", times[-1], re.I) if times else None
    run["speed"] = speed[1] if speed else ""
    output = read(folder / "debug_out.txt").splitlines()
    run["hashes"] = [line for line in output if re.match(r"(simhash: [0-9a-f]{16}|tick: \d+)$", line, re.I)]
    if not error:
        first = next((line for line in output if line.upper().startswith("FEHLER:")), "")
        error = re.sub(r"^FEHLER:\s*", "", first, flags=re.I)
    run["error"] = error


def judge(run: dict, reference: dict) -> str:
    """The runs are judged in the order of the scripts: the first run of a comparison is the reference of the others."""
    name = run["script"].stem
    if run["exit"] != 0 or run["error"]:
        return f"FAILED: exit {run['exit']} {run['error']}".rstrip()
    if name.lower().endswith("-sieg") and (outcome := mission_failure(read(run["folder"] / "restta.log"))):
        return f"FAILED: {outcome}"
    if not run["header"]["compare"]:
        return "ok"
    values = [line for line in run["hashes"] if line.startswith("simhash:")]
    if not values or "simhash: 0000000000000000" in values:
        return "FAILED: no simhash values"
    first = reference.get(name)
    if first is None:
        reference[name] = run["hashes"]
        return f"ok, {len(values)} simhash values"
    if first != run["hashes"]:
        at = 0
        while at < min(len(first), len(run["hashes"])) and first[at] == run["hashes"][at]:
            at += 1
        one, other = (first[at:at + 1] or [""])[0], (run["hashes"][at:at + 1] or [""])[0]
        return f"FAILED: differs (line {at + 1}: '{one}' against '{other}')"
    return f"ok, same as run 1 ({len(values)} values)"


def choose(folder: Path, only: str, names: str) -> list[Path]:
    everything = sorted(folder.glob("*.txt"), key=lambda path: path.name.lower())
    if only:
        return [p for p in everything if fnmatch.fnmatch(p.stem.lower(), f"*{only.lower()}*")]
    if names:
        wanted = names.lower().split(",")
        chosen = [p for p in everything if p.stem.lower() in wanted]
        if len(chosen) != len(wanted):
            sys.exit(f"script missing: {names}")
        return chosen
    return [p for p in everything if re.match(SIM_SET, p.name, re.I)]


def plan(scripts: list[Path], only: str, out: Path) -> tuple[list[list[str]], list[dict]]:
    """The table rows in the order of the scripts, and the runs; a run fills its row, the last field, later."""
    rows: list[list[str]] = []
    runs: list[dict] = []
    for script in scripts:
        head = header(read(script))
        skipped = ""
        if not only and script.name.lower().endswith("-sieg.txt") and not head["headless"]:
            skipped = "skipped: the header does not name --headless"
        elif not only and head["draft"]:
            skipped = f"skipped: draft, {head['draft']}"
        elif "--dev" in head["args"]:
            skipped = "FAILED: --dev is not allowed in test runs"
        if skipped:
            rows.append([script.stem, "-", "-", "-", "", skipped])
            continue
        for index, mode in enumerate(head["compare"] or ["--headless --speed 0"], 1):
            rows.append([script.stem, mode, "", "", "", ""])
            runs.append({"script": script, "header": head, "mode": mode, "folder": out / f"{script.stem}-{index}",
                         "row": rows[-1]})
    return rows, runs


def table(rows: list[list[str]]) -> str:
    rows = [["Script", "Run", "Exit", "Seconds", "Game time", "Result"], *rows]
    widths = [max(len(row[i]) for row in rows) for i in range(len(rows[0]))]
    return "\n".join("  ".join(cell.ljust(width) for cell, width in zip(row, widths)).rstrip() for row in rows)


def run_side_by_side(runs: list[dict], exe: Path, data: str, jobs: int, limit: int) -> None:
    queue = deque(sorted(runs, key=lambda r: SLOWEST.index(r["script"].stem) if r["script"].stem in SLOWEST
                         else len(SLOWEST)))
    active: list[dict] = []
    while queue or active:
        while queue and len(active) < jobs:
            active.append(queue.popleft())
            start(active[-1], exe, data)
        time.sleep(0.1)
        for run in [r for r in active if r["process"].poll() is not None or time.monotonic() - r["started"] > limit]:
            complete(run, limit)
            active.remove(run)


def main(argv: list[str] | None = None) -> int:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--exe", default=str(ROOT / "build" / "Release" / "restta.exe"))
    p.add_argument("--data", default=os.environ.get("RESTTA_DATA", ""))
    p.add_argument("--only", default="")
    p.add_argument("--names", default="")
    p.add_argument("--timeout-sec", type=int, default=900)
    p.add_argument("--jobs", type=int, default=0)
    o = p.parse_args(argv)
    jobs = o.jobs if o.jobs > 0 else default_jobs()
    exe = Path(o.exe).resolve()
    if not exe.is_file():
        print(f"exe missing: {o.exe}")
        return 1
    if not o.data or not Path(o.data).is_dir():
        print("game folder missing (--data or RESTTA_DATA)")
        return 1
    out = Path(tempfile.gettempdir()) / f"restta-simtests-{datetime.datetime.now():%Y%m%d-%H%M%S}-{os.getpid()}"

    clock = time.monotonic()
    rows, runs = plan(choose(SCRIPTS, o.only, o.names), o.only, out)
    run_side_by_side(runs, exe, o.data, jobs, o.timeout_sec)
    reference: dict = {}
    for run in runs:
        run["row"][2:] = [str(run["exit"]), str(run["seconds"]), run["speed"], judge(run, reference)]
    failed = sum(row[5].startswith("FAILED") for row in rows)
    print(table(rows))
    print(f"output: {out}")
    print(f"{len(runs)} runs, {jobs} side by side: {time.monotonic() - clock:.0f} s")
    if not runs:
        print("no script ran")
        return 1
    if failed:
        print(f"{failed} failures")
        return 1
    print(f"{len(runs)} runs ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
