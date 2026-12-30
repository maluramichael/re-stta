"""uv run --no-project python -I tools/test_scripts.py

Scripts and routes must play the same every run (RST-6700): no "wait N", which counts drawn frames outside speed mode
(use waitticks or waitfor), and every script of tools/restta-scripts pins its seed in the header. A route has no seed
of its own, tools/autopilot.py always passes one. A route counts its ticks in a mission from something visible there: from
the click on LaunchTeam to the mission takes longer in the first mission after the program start (RST-6247). Needs no game data: the pre-push hook and the CI run it.
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def frame_waits(text):
    return [number for number, line in enumerate(text.splitlines(), 1) if re.match(r"\s*wait(\s|$)", line)]


def pins_seed(text):
    """The switches of a script as tools/simtests.py reads them: the line "# simtests:", else the whole header.
    A script that checks a recording (--replay) takes the seed from it."""
    header = []
    for line in text.splitlines():
        if line.strip() and not line.lstrip().startswith("#"):
            break
        header.append(line)
    switches = [line for line in header if re.match(r"#\s*simtests:", line)] or header
    return bool(re.search(r"--seed\s+\d+|--replay\b", "\n".join(switches)))


def launch_waits(text):
    """Lines with a waitticks after a click on LaunchTeam and before the first waitfor."""
    found, launched = [], False
    for number, line in enumerate(text.splitlines(), 1):
        if re.match(r"\s*click LaunchTeam\b", line):
            launched = True
        elif re.match(r"\s*waitfor\b", line):
            launched = False
        elif launched and re.match(r"\s*waitticks\b", line):
            found.append(number)
    return found


def read(path):
    return path.read_text(encoding="utf-8-sig")


class Scripts(unittest.TestCase):
    def test_the_check_itself(self):
        self.assertEqual(frame_waits("waitticks 5\nwaitfor ui x\n  wait 100\nwaitcmd a b\n"), [3])
        self.assertEqual(launch_waits("click LaunchTeam\nstep a\nwaitticks 9\nwaitfor ui x\nwaitticks 9\n"), [3])
        self.assertTrue(pins_seed("# simtests: --mission C1M2 --seed 1\nquit\n"))
        self.assertTrue(pins_seed("# restta.exe --seed 3\nquit\n"))
        self.assertTrue(pins_seed("# restta.exe --replay x.rinp\nquit\n"))
        self.assertFalse(pins_seed("# restta.exe --seed N\nquit\n# --seed 1\n"))
        self.assertFalse(pins_seed("# simtests: --mission C1M2\n# --seed 1\nquit\n"))

    def test_no_frame_waits(self):
        files = [*(ROOT / "tools" / "restta-scripts").glob("*.txt"), *(ROOT / "tests" / "playthrough").rglob("*.route")]
        self.assertTrue(files)
        found = [f"{path.relative_to(ROOT).as_posix()}:{line}" for path in sorted(files)
                 for line in frame_waits(read(path))]
        self.assertEqual(found, [], "use waitticks N or waitfor instead of wait N")

    def test_routes_count_from_the_mission(self):
        found = [f"{path.name}:{line}" for path in sorted((ROOT / "tests" / "playthrough").rglob("*.route"))
                 for line in launch_waits(read(path))]
        self.assertEqual(found, [], "waitfor something of the mission before waitticks")

    def test_every_script_pins_a_seed(self):
        found = [path.name for path in sorted((ROOT / "tools" / "restta-scripts").glob("*.txt"))
                 if not pins_seed(read(path))]
        self.assertEqual(found, [], "add --seed N to the header line '# simtests:'")


if __name__ == "__main__":
    unittest.main()
