"""Tests for tools/engine_progress.py: the list of gaps and the wins of the autopilot.

uv run --no-project python -I tools/test_engine_progress.py
"""

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import engine_progress as ep  # noqa: E402

FEATURES = ep.parse_features("""A | Done feature | game: ok
A | Open feature | game: later
B | C1M2 winnable | win: C1M2
B | C1M3 winnable | win: C1M3
B | Intro movies | -
""")
RESULTS = {"cases": ["game: ok test", "win: C1M2"], "failed": []}


class GapsTest(unittest.TestCase):
    def test_every_open_feature_must_be_named(self):
        self.assertEqual(ep.open_features(FEATURES, RESULTS), ["Open feature", "C1M3 winnable", "Intro movies"])
        text = "- **Open feature**: x\n- **C1M3 winnable**, **Intro movies**: y\n"
        self.assertEqual(ep.gap_problems(FEATURES, RESULTS, text), [])

    def test_a_missing_open_feature_fails(self):
        problems = ep.gap_problems(FEATURES, RESULTS, "- **Open feature**: x\n- **Intro movies**: y\n")
        self.assertEqual(problems, ["open feature not in docs/release-gaps.md: C1M3 winnable"])

    def test_a_done_or_unknown_name_fails(self):
        text = "- **Open feature**: x\n- **C1M3 winnable**, **Intro movies**, **C1M2 winnable**: y\n- **Typo**: z\n"
        problems = ep.gap_problems(FEATURES, RESULTS, text)
        self.assertEqual(problems, ["docs/release-gaps.md names no open feature: C1M2 winnable",
                                    "docs/release-gaps.md names no open feature: Typo"])

    def test_bold_words_inside_the_text_are_no_entries(self):
        text = "- **Open feature**: a **bold** word\n  **C1M3 winnable** later\n- **C1M3 winnable**, **Intro movies**: y\n"
        self.assertEqual(ep.gap_problems(FEATURES, RESULTS, text), [])

    def test_the_repository_is_consistent(self):
        features = ep.parse_features(ep.read_text(ep.FEATURES))
        results = ep.with_platforms(ep.load_results())
        self.assertEqual(ep.gap_problems(features, results, ep.read_text(ep.GAPS)), [])


class WinsTest(unittest.TestCase):
    def test_a_recorded_win_is_a_case(self):
        names = ep.with_platforms({"cases": [], "failed": []})["cases"]
        self.assertEqual([n for n in names if n.startswith(ep.WIN_CASE)], [ep.WIN_CASE + m for m in ep.load_wins()])

    def test_winnable_lines_ask_for_the_recorded_win(self):
        for area, name, tests in ep.parse_features(ep.read_text(ep.FEATURES)):
            if name.endswith(" winnable") or " winnable " in name:
                self.assertEqual(tests, [ep.WIN_CASE + name.split()[0]], name)


if __name__ == "__main__":
    unittest.main()
