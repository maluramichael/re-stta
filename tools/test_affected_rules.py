"""uv run --no-project python -I tools/test_affected_rules.py     the table of tools/affected.py for re-stta"""
import re
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import affected  # noqa: E402
import affected_rules as rules  # noqa: E402
import simtests  # noqa: E402

ROOT = affected.ROOT


def chosen(path):
    """What the rule of `path` adds, as case names, or EVERYTHING; the record or the include graph adds to it."""
    found = affected.rule_for(path)
    if found is None or found[0] == rules.EVERYTHING:
        return found and found[0]
    return {case for pattern in found[0] for case in CASES if pattern == SOURCE.get(case) or re.search(pattern, case)}


GRAPH = affected.Graph([affected.texts(None)])
SOURCE = {case: source for source, names in GRAPH.cases.items() for case in names}
CASES = set(SOURCE)


def kinds(cases, kind):
    return {c.partition(" ")[2] for c in cases if c.startswith(kind + " ")}


class Rules(unittest.TestCase):
    def test_mods_only_selects_no_mission(self):
        for path in ("engine/mods/mod_scripts.cpp", "engine/tests/mods/test_mods.cpp"):
            self.assertEqual(chosen(path), set(), path)  # C++: the record or the include graph chooses
        got = chosen("docs/modding.md")
        self.assertIn("mods: Schnittstelle steht in docs/modding.md", got)
        self.assertEqual(kinds(got, "sim") | kinds(got, "route"), set())

    def test_one_mission_script_selects_that_mission_only(self):
        got = chosen("engine/mission/scripts/c2m2.cpp")
        self.assertEqual(kinds(got, "route"), {"09_c2m2"})
        self.assertEqual(kinds(got, "sim"), set())  # c2m2-sieg is a draft
        got = chosen("engine/mission/scripts/c1m2_table.cpp")
        self.assertEqual(kinds(got, "route"), {"02_c1m2"})
        self.assertIn("c1m2-sieg", kinds(got, "sim"))
        self.assertNotIn("c1m5-sieg", kinds(got, "sim"))

    def test_training_and_shared_scripts(self):
        self.assertEqual(kinds(chosen("engine/mission/scripts/c1m1b.cpp"), "route"), {rules.TRAINING})
        self.assertEqual(kinds(chosen("engine/mission/scripts/c1m45_zones.cpp"), "route"), {"05_c1m5", "04_c1m4"})
        self.assertEqual(chosen("engine/mission/scripts/script_support.cpp"), rules.EVERYTHING)

    def test_simulation_core_runs_the_smoke_set(self):
        for path in ("engine/game/tech.cpp", "engine/ai/bug.cpp", "engine/mission/move.cpp", "engine/world/a.h"):
            got = chosen(path)
            self.assertEqual(kinds(got, "sim"), set(rules.SMOKE_SIMS), path)
            self.assertEqual(got, {f"sim {n}" for n in rules.SMOKE_SIMS}, path)

    def test_a_data_file_in_the_core_runs_all_unit_tests(self):
        self.assertTrue({c for c in CASES if c.startswith("game: ")} <= chosen("engine/platform/utf8.manifest"))

    def test_unknown_path_selects_everything(self):
        for path in ("src/xp/xp_thunks.c", "CMakeLists.txt", "engine/CMakeLists.txt", "engine/app/route.cpp",
                     "tools/affected.py", "tools/affected_rules.py"):
            self.assertEqual(chosen(path), rules.EVERYTHING, path)
        s = affected.select(["docs/a.md", "something/new.cpp"], GRAPH)
        self.assertEqual(s.everything, ["something/new.cpp: no rule knows this path"])

    def test_docs_select_nothing(self):
        s = affected.select(["docs/engine.md", "README.md", "progress/verlauf.csv", "tools/release-notes.md",
                             ".github/workflows/build.yml", "tools/check.py"], GRAPH)
        self.assertEqual((s.cases, s.everything, s.error), ({}, [], ""))

    def test_a_route_runs_with_the_sections_after_it(self):
        got = chosen("tests/playthrough/08_c2m1.route")
        self.assertEqual(kinds(got, "route"), {"08_c2m1", "09_c2m2", "22_ende"})
        self.assertIn("engine/tests/app/test_route_files.cpp", {SOURCE[c] for c in got})

    def test_a_sim_script_runs_itself_and_the_test_that_reads_it(self):
        got = chosen("tools/restta-scripts/c1m2-sieg.txt")
        self.assertEqual(kinds(got, "sim"), {"c1m2-sieg"})
        self.assertIn("engine/tests/app/test_mission_fight.cpp", {SOURCE[c] for c in got})

    def test_a_script_simtests_skips_is_no_case(self):
        scripts = sorted((ROOT / "tools/restta-scripts").glob("*.txt"))
        runs = simtests.plan([s for s in scripts if re.match(rules.SIM_SET, s.name)], "", Path("out"))[1]
        self.assertEqual(set(rules.sim_scripts(ROOT)), {run["script"].stem for run in runs})

    def test_every_named_script_and_section_exists(self):
        scripts = rules.sim_scripts(ROOT)
        for name in (*rules.SMOKE_SIMS, *rules.DRAWING):
            self.assertIn(name, scripts)
        for name in (rules.ENDING, rules.MENU):
            self.assertIn(name, rules.sections(ROOT))
        self.assertTrue((ROOT / "tests" / "playthrough" / rules.TRAINING).is_dir())


class Cases(unittest.TestCase):
    def test_names_from_several_literals_and_escapes(self):
        text = 'TEST(\n    "a: one "\n    "two") {\n}\nTEST("b: \\"x\\" \\\\r") {\n'
        self.assertEqual(affected.cases_in(text), ["a: one two", 'b: "x" \\r'])

    def test_every_test_source_gives_its_cases(self):
        for source, names in GRAPH.cases.items():
            if re.match(rules.TESTS, source):
                text = (ROOT / source).read_text(encoding="utf-8")
                self.assertEqual(len(names), len(re.findall(r"^\s*TEST\(", text, re.M)), source)

    def test_a_filter_is_never_a_folder(self):
        self.assertEqual(rules.CASE_FILTER("mission: every level has its folder below missions/"),
                         "mission: every level has its folder below missions")

    def test_the_lines_of_the_test_program(self):
        output = ("ok           a: one\r\nübersprungen b: two  (RESTTA_DATA fehlt)\r\n    x.cpp:3: CHECK(x)\r\n"
                  "FEHLER       c: three\r\nFEHLER: kein Testfall lief\r\n")
        self.assertEqual(re.findall(rules.SKIPPED, output, re.M), ["b: two"])
        self.assertEqual(re.findall(rules.FAILED, output, re.M), ["c: three"])
        self.assertEqual(re.findall(rules.STATUS, output, re.M), ["a: one", "b: two", "c: three"])

    def test_programs_of_their_own(self):
        others = affected.other_cases()
        self.assertEqual(others["sim c1m4-sieg"], ("tools/restta-scripts/c1m4-sieg.txt", True))
        self.assertEqual(others["route 22_ende"], ("tests/playthrough/22_ende.route", True))
        self.assertIn("route training", others)
        command = rules.OTHER_COMMAND("sim c1m4-sieg", "G", Path("b"))
        self.assertEqual(command[-6:], ["--data", "G", "--names", "c1m4-sieg", "--jobs", "1"])


if __name__ == "__main__":
    unittest.main()
