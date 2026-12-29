"""Scale benchmark of the engine (docs/engine/scale.md): builds restta_simbench and prints its table (Windows).

    uv run --no-project python -I tools/simbench.py                                     idle, march, fight with 100 to
                                                                                        5000 units
    uv run --no-project python -I tools/simbench.py --draw --scenes fight --units 1000  also the time of a drawn frame
                                                                                        (hidden window)

The game folder comes from --data, else RESTTA_DATA (environment or .local/paths.env). Run it on an idle machine.
"""
from __future__ import annotations

import argparse
import os
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import machine
from machine import REPO, run

BUILD = REPO / "build"


def main(argv: list[str] | None = None) -> int:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--data", default="")
    p.add_argument("--scenes", default="idle,march,fight")
    p.add_argument("--units", default="100,500,1000,2000,5000")
    p.add_argument("--draw", action="store_true")
    p.add_argument("--out", default="")
    p.add_argument("--timeout-min", type=int, default=60)
    o = p.parse_args(argv)
    machine.require_windows("the benchmark build")
    data = o.data or machine.local_path("RESTTA_DATA")
    if not data:
        print("Game folder missing (--data or RESTTA_DATA)")
        return 1
    out = Path(o.out).resolve() if o.out else BUILD / "simbench.md"

    if not (BUILD / "CMakeCache.txt").is_file():
        run("cmake", "-S", REPO, "-B", BUILD, "-G", "Visual Studio 17 2022", "-A", "Win32")
    run("cmake", "--build", BUILD, "--config", "Release", "--parallel", "4", "--target", "restta_simbench")

    line = [str(BUILD / "Release/restta_simbench.exe"), "--data", data, "--out", str(out), "--scenes", o.scenes,
            "--units", o.units, *(["--draw"] if o.draw else [])]
    try:
        code = subprocess.run(line, env={**os.environ, "RESTTA_BACKGROUND": "1"}, stdin=subprocess.DEVNULL,
                              timeout=o.timeout_min * 60).returncode
    except subprocess.TimeoutExpired:
        print(f"No result after {o.timeout_min} minutes, stopped.")
        return 1
    print(out.read_text(encoding="utf-8", errors="replace"), end="")
    return code


if __name__ == "__main__":
    sys.exit(main())
