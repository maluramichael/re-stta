"""The campaign with a mod platoon from setup to the loaded save (tools/restta-scripts/mod-platoon-campaign.txt):
starts a new campaign, fills its strike team with tools/fill_platoon.py and plays C1M2 with tools/testmods/platoon.
Runs unseen and without sound; saves, screenshots and the log go into --out.

    uv run --no-project python -I tools/mod_platoon_campaign.py --exe <restta.exe> --data <game folder> --out <folder>
"""
import argparse
import os
import subprocess
import sys
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))  # python -I leaves the folder out
from fill_platoon import fill  # noqa: E402

NEW_CAMPAIGN = """waitfor ui NewGame 900
waitfor state "bildschirmblende: aus" 300
click NewGame
waitfor ui NP_Cancel 300
waitfor state "bildschirmblende: aus" 300
click 0x19
waitticks 5
key R
waitfor ui NP_OK 120
click NP_OK
waitfor ui c5 600
quit 0
"""


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--exe", type=Path, required=True)
    ap.add_argument("--data", type=Path, required=True)
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--shots", action="store_true", help="draw in a hidden window, --headless shots stay empty")
    args = ap.parse_args()
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    (out / "new.txt").write_text(NEW_CAMPAIGN, encoding="utf-8")
    run = [str(args.exe.resolve()), "--data", str(args.data.resolve()), "--settings", str(out / "restta.ini"),
           "--mods", str(TOOLS / "testmods" / "platoon"), "--background", "--nosound", "--speed", "0", "--seed", "1"]
    if not args.shots:
        run.append("--headless")
    env = {**os.environ, "RESTTA_BACKGROUND": "1"}

    def play(script: Path, log: str) -> int:
        return subprocess.run([*run, "--script", str(script), "--log", str(out / log)], cwd=out, env=env,
                              stdin=subprocess.DEVNULL, timeout=900).returncode

    code = play(out / "new.txt", "new.log")
    if code:
        print(f"new campaign: exit code {code}, see {out / 'new.log'}")
        return code
    inplay = out / "platoons" / "inplay.plt"
    inplay.write_bytes(fill(inplay.read_bytes()))
    code = play(TOOLS / "restta-scripts" / "mod-platoon-campaign-run.txt", "run.log")
    print(f"campaign run: exit code {code}, log {out / 'run.log'}")
    return code


if __name__ == "__main__":
    sys.exit(main())
