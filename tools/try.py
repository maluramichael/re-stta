"""Starts the engine right at the spot that was just built (handbook 29, card #3753).

    uv run --no-project python -I tools/try.py                     list of the spots
    uv run --no-project python -I tools/try.py c1m7                window, mission C1M7 (takes the focus like any start)
    uv run --no-project python -I tools/try.py c1m7 --shot 600     unseen (background), picture after 600 frames below
                                                                   work/try/
    uv run --no-project python -I tools/try.py alle --shot 300     every spot in turn, one picture each
    uv run --no-project python -I tools/try.py c1m2 --seed 5       fixed seed of the random numbers

One line in SPOTS per new feature: name, switches of the engine. Game data: --data, RESTTA_DATA or .local/paths.env.
"""
from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import machine
from machine import REPO

SCRIPTS = REPO / "tools" / "restta-scripts"
SPOTS = {
    "menue": [],
    **{name: ["--mission", name.upper()]
       for name in ("c1m1a", "c1m2", "c1m3", "c1m4", "c1m5", "c1m6", "c1m7", "c2m1", "c2m2", "c2m3")},
    "kampagne": ["--script", str(SCRIPTS / "kampagne-c1.txt")],
}
SHOT_LIMIT_S = 120


def command(exe: str, data: str, out: Path, spot: str, seed: int, shot: int) -> list[str]:
    line = [exe, "--data", data, "--settings", str(out / "restta.ini"), *SPOTS[spot]]
    if seed:
        line += ["--seed", str(seed)]
    if shot:
        # The picture lands as restta_shot_<FRAME>.png beside the exe (app/screenshot.h), from there it moves to --out.
        line += ["--background", "--nosound", "--frames", str(shot + 2), "--shot", str(shot)]
    return line


def main(argv: list[str] | None = None) -> int:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("spot", nargs="?", default="")
    p.add_argument("--exe", default=str(REPO / "build" / "Release" / "restta.exe"))
    p.add_argument("--data", default="")
    p.add_argument("--shot", type=int, default=0)
    p.add_argument("--seed", type=int, default=0)
    p.add_argument("--out", type=Path, default=REPO / "work" / "try")
    o = p.parse_args(argv)
    spot = o.spot.lower()
    if spot != "alle" and spot not in SPOTS:
        if spot:
            print(f"Unknown spot '{o.spot}'.")
        print("Spots: " + ", ".join([*SPOTS, "alle"]))
        return 1 if spot else 0
    data = o.data or machine.local_path("RESTTA_DATA")
    if not data:
        sys.exit("no game folder: pass --data, or set RESTTA_DATA or .local/paths.env")
    out = o.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    exe = str(Path(o.exe).resolve())
    for name in (list(SPOTS) if spot == "alle" else [spot]):
        print(f"== {name}")
        line = command(exe, data, out, name, o.seed, o.shot)
        if not o.shot:
            subprocess.run(line)
            continue
        try:
            subprocess.run(line, cwd=data, timeout=SHOT_LIMIT_S, stdin=subprocess.DEVNULL)
        except subprocess.TimeoutExpired:
            print(f"time limit ({SHOT_LIMIT_S} s), stopped")
        raw = Path(exe).parent / f"restta_shot_{o.shot}.png"
        if raw.is_file():
            shutil.move(raw, out / f"{name}.png")
            print(out / f"{name}.png")
        else:
            print("no picture")
    return 0


if __name__ == "__main__":
    sys.exit(main())
