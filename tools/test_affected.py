"""uv run --no-project python -I tools/test_affected.py"""
import importlib.util
import sys
import unittest
from pathlib import Path

spec = importlib.util.spec_from_file_location("affected", Path(__file__).with_name("affected.py"))
affected = importlib.util.module_from_spec(spec)
sys.modules[spec.name] = affected  # dataclass looks its module up there
spec.loader.exec_module(affected)


def selected(*paths):
    return affected.select(list(paths))[0]


class Affected(unittest.TestCase):
    def test_mods_only_selects_no_mission(self):
        got = selected("engine/mods/mod_scripts.cpp", "engine/tests/mods/test_mods.cpp", "docs/modding.md")
        self.assertEqual((got.sims, got.routes, got.rebuild), (frozenset(), frozenset(), False))
        self.assertIn("mods", got.units)

    def test_one_mission_script_selects_that_mission_only(self):
        got = selected("engine/mission/scripts/c2m2.cpp")
        self.assertEqual(got.routes, {"09_c2m2"})
        self.assertEqual(got.sims, frozenset())  # c2m2-sieg is a draft
        got = selected("engine/mission/scripts/c1m2_table.cpp")
        self.assertEqual(got.routes, {"02_c1m2"})
        self.assertIn("c1m2-sieg", got.sims)
        self.assertNotIn("c1m5-sieg", got.sims)

    def test_training_and_shared_scripts(self):
        self.assertEqual(selected("engine/mission/scripts/c1m1b.cpp").routes, {affected.TRAINING})
        self.assertEqual(selected("engine/mission/scripts/c1m45_zones.cpp").routes, {"05_c1m5", "04_c1m4"})
        self.assertEqual(selected("engine/mission/scripts/script_support.cpp"), affected.EVERYTHING)

    def test_simulation_core_runs_the_smoke_set(self):
        for path in ("engine/game/tech.cpp", "engine/ai/bug.cpp", "engine/mission/move.cpp", "engine/world/a.h"):
            got = selected(path)
            self.assertEqual((got.units, got.sims), ({affected.ALL}, set(affected.SMOKE)), path)

    def test_unknown_path_selects_everything(self):
        for path in ("src/xp/xp_thunks.c", "CMakeLists.txt", "engine/CMakeLists.txt", "something/new.cpp",
                     "engine/app/route.cpp"):
            self.assertEqual(selected(path), affected.EVERYTHING, path)
        self.assertEqual(selected("docs/a.md", "something/new.cpp"), affected.EVERYTHING)

    def test_docs_select_nothing(self):
        self.assertFalse(selected("docs/engine.md", "README.md", "progress/verlauf.csv", "tools/release-notes.md",
                                  ".github/workflows/build.yml", "tools/affected.py"))

    def test_a_route_runs_with_the_sections_after_it(self):
        self.assertEqual(selected("tests/playthrough/08_c2m1.route").routes, {"08_c2m1", "09_c2m2", "22_ende"})
        self.assertEqual(affected.ranges(frozenset(("a", "b", "d")), ["a", "b", "c", "d"]), [(0, 1), (3, 3)])

    def test_the_unit_shards_are_one_folder_and_the_rest(self):
        # restta_tests: "!<filter>" leaves out what <filter> selects, so the two runs together are one full run.
        (folder,), (rest,) = affected.UNIT_SHARDS
        self.assertEqual(rest, "!" + folder)
        self.assertTrue(folder.endswith("/"))

    def test_every_named_script_and_section_exists(self):
        scripts = affected.sim_scripts(affected.ROOT)
        for name in (*affected.SMOKE, *affected.DRAWING):
            self.assertIn(name, scripts)
        for name in (affected.ENDING, affected.MENU):
            self.assertIn(name, affected.sections(affected.ROOT))
        self.assertTrue((affected.ROOT / "tests" / "playthrough" / affected.TRAINING).is_dir())


if __name__ == "__main__":
    unittest.main()
