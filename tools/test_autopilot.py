"""Tests für tools/autopilot.py (Saat-Messung): uv run --no-project python -I -m unittest tools/test_autopilot.py"""

import io
import sys
import unittest
from contextlib import redirect_stdout
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import autopilot as ap  # noqa: E402

# Zeilen wie die Engine sie schreibt: restta.log hat einen Zeitstempel, debug_out.txt gibt Befehl und Ausgabe getrennt.
LOG = """[   0.012] I Debug: Skript tests/playthrough
[   0.020] I Route: 2 Abschnitte, Hilfen: 1 (Zustandswissen 1)
[  41.250] I Missionssteuerung: Ausgang gewonnen (Mission completed)
[  41.300] I Hilfen: 5 (fester Seed 1, Eingriff in Daten 1, Zustandswissen 3)
"""
DEBUG = """> [1] echo "route: beginn 01_menue bis 02_c1m2"
route: beginn 01_menue bis 02_c1m2
> [2] echo "route: abschnitt 01_menue"
route: abschnitt 01_menue
route: ende 01_menue
route: abschnitt 02_c1m2
route: gap 02_c1m2: Marsch: Ankunft nur über Zustand
FEHLER: Skript Zeile 99: click Gibtsnicht: nicht gefunden
FEHLER: ein zweiter Fehler
"""


class SeedsTest(unittest.TestCase):
    def test_ranges_and_lists(self):
        self.assertEqual(ap.parse_seeds("1-4"), [1, 2, 3, 4])
        self.assertEqual(ap.parse_seeds("5"), [5])
        self.assertEqual(ap.parse_seeds("7,1-3,2"), [1, 2, 3, 7])
        self.assertEqual(ap.parse_seeds(" 1 , 3 "), [1, 3])

    def test_bad_values(self):
        for bad in ("", "a", "3-1", "1-", "-2", "1-5000", "0x5", "4294967296-4294967297"):
            with self.assertRaises(ValueError, msg=bad):
                ap.parse_seeds(bad)


class LogTest(unittest.TestCase):
    def test_helps_line_with_kinds_containing_spaces(self):
        self.assertEqual(ap.parse_helps_line("Hilfen: 0"), (0, {}))
        self.assertEqual(
            ap.parse_helps_line("[ 1.0] I Hilfen: 4 (fester Seed 1, Direktstart 1, Eingriff in Daten 1, Cheat 1)"),
            (4, {"fester Seed": 1, "Direktstart": 1, "Eingriff in Daten": 1, "Cheat": 1}),
        )
        self.assertEqual(ap.parse_helps_line("Schaufenster: fertig, Hilfen: 12 (Zustandswissen 12)"), (12, {"Zustandswissen": 12}))

    def test_other_lines_are_no_helps(self):
        for line in ("Hilfen: viele", "Hilfen: 3 (fester Seed)", "keine Hilfen", "", "Hilfen: 3 (fester Seed x)"):
            self.assertIsNone(ap.parse_helps_line(line), line)

    def test_log_and_debug_output(self):
        info = ap.parse_log(LOG, DEBUG)
        self.assertEqual(info.helps, 5)  # die letzte Zeile gilt, nicht die der Route vom Start
        self.assertEqual(info.helps_by_kind, {"fester Seed": 1, "Eingriff in Daten": 1, "Zustandswissen": 3})
        self.assertEqual(info.wins, 1)
        self.assertEqual(info.started, ["01_menue", "02_c1m2"])  # die Zeilen der Befehle zählen nicht doppelt
        self.assertEqual(info.finished, ["01_menue"])
        self.assertEqual(info.gap, "02_c1m2: Marsch: Ankunft nur über Zustand")
        self.assertEqual(info.failure, "Skript Zeile 99: click Gibtsnicht: nicht gefunden")  # der erste Fehler

    def test_empty_log(self):
        info = ap.parse_log("")
        self.assertIsNone(info.helps)
        self.assertEqual((info.wins, info.started, info.failure), (0, [], ""))


class VerdictTest(unittest.TestCase):
    def test_exit_codes(self):
        info = ap.RunInfo()
        self.assertEqual(ap.classify(0, info), "durch")
        self.assertEqual(ap.classify(20, info), "Lücke bekannt")
        self.assertIn("Zeile gap entfernen", ap.classify(21, info))
        self.assertEqual(ap.classify(3, info), "Hänger")
        self.assertIn("Ticks", ap.classify(4, info))
        self.assertIn("Wache", ap.classify(None, info))
        self.assertIn("77", ap.classify(77, info))
        self.assertTrue(ap.is_green(0) and ap.is_green(20))
        self.assertFalse(any(ap.is_green(c) for c in (3, 4, 21, 124, None)))


class TableTest(unittest.TestCase):
    def rows(self):
        done = ap.RunInfo(helps=2, wins=6, started=["01_a", "02_b"], finished=["01_a", "02_b"])
        stuck = ap.RunInfo(helps=9, wins=3, started=["01_a", "02_b"], finished=["01_a"], failure="Skript Zeile 5: x")
        gap = ap.RunInfo(helps=4, wins=0, started=["01_a"], finished=[], gap="01_a: m")
        return [ap.Row(1, 0, 61.2, done), ap.Row(2, 3, 12.0, stuck), ap.Row(3, 20, 3.0, gap)]

    def test_table_and_summary(self):
        text = ap.format_table(self.rows())
        lines = text.splitlines()
        self.assertTrue(lines[0].startswith("Saat"))
        self.assertIn("Hänger", text)
        self.assertIn("2/2", text)
        self.assertIn("2 von 3 Saaten grün", text)
        self.assertIn("1 von 3 Saaten bis zum Ende durchgelaufen", text)
        self.assertIn("Hilfen: kleinste 2, mittlere 4, größte 9", text)
        self.assertIn("Saat 2: Skript Zeile 5: x", text)  # nur nicht grüne Läufe nennen ihren Fehler
        row1 = next(line for line in lines if line.startswith("1 "))
        self.assertIn("durch", row1)
        self.assertTrue(row1.rstrip().endswith("61"))

    def test_missing_helps_show_a_question_mark(self):
        text = ap.format_table([ap.Row(1, 3, 1.0, ap.RunInfo())])
        self.assertIn("?", text)
        self.assertNotIn("Hilfen: kleinste", text)


class CommandTest(unittest.TestCase):
    def options(self, **kw):
        return ap.Options("restta.exe", "D:/Spiel", "tests/playthrough", Path("out"), **kw)

    def test_command_line(self):
        cmd = ap.build_command("restta.exe", "D:/Spiel", "tests/playthrough", 7, "out/restta.ini", self.options(ticks=5000))
        self.assertEqual(cmd[0], "restta.exe")
        self.assertEqual(cmd[cmd.index("-autopilot-seed") + 1], "7")
        self.assertEqual(cmd[cmd.index("--ticks") + 1], "5000")  # die Grenze zählt Ticks, keine Sekunden
        self.assertEqual(cmd[cmd.index("--script") + 1], "tests/playthrough")
        for needed in ("--background", "--headless", "--nosound", "--settings"):
            self.assertIn(needed, cmd)
        self.assertNotIn("--dev", cmd)  # nie Cheats in einem Messlauf
        self.assertNotIn("--mission", cmd)  # der Weg beginnt am Programmstart
        self.assertNotIn("--seed", cmd)

    def test_sections_are_switches(self):
        cmd = ap.build_command("restta.exe", "D:/Spiel", "tests/playthrough", 1, "x.ini", self.options(from_="02", to="03_c"))
        self.assertEqual(cmd[-4:], ["-autopilot-from", "02", "-autopilot-to", "03_c"])
        self.assertNotIn("-autopilot-from", ap.build_command("restta.exe", "D", "r", 1, "x.ini", self.options()))

    def test_launcher_command_starts_the_engine_like_a_player(self):
        plain = ap.build_command("D:/Spiel/restta.exe", "D:/Spiel", "tests/playthrough", 3, "out/restta.ini", self.options())
        cmd = ap.build_command(
            "D:/Spiel/restta.exe", "D:/Spiel", "tests/playthrough", 3, "out/restta.ini", self.options(via_launcher=True)
        )
        self.assertTrue(cmd[0].replace("\\", "/").endswith("D:/Spiel/restta-launcher.exe"))
        self.assertEqual(cmd[-3:], ["-background", "-play", "-quit"])  # Hintergrundmodus, Knopf Play, danach Fenster schließen
        self.assertEqual(cmd[1:-3], plain[1:])  # dieselben Schalter der Engine, vom Launcher nur weitergereicht
        self.assertNotIn("--dev", cmd)
        self.assertNotIn("--mission", cmd)
        self.assertEqual(plain[0], "D:/Spiel/restta.exe")  # ohne den Schalter startet die Engine selbst

    def test_environment(self):
        env = ap.build_env(self.options(from_="02", to="03_c", probe_gaps=True), "out/saat-1")
        self.assertEqual(env["RESTTA_BACKGROUND"], "1")
        self.assertEqual(env["USERPROFILE"], "out/saat-1")
        self.assertEqual(env["RESTTA_PLAY_PROBE_GAPS"], "1")
        self.assertNotIn("RESTTA_PLAY_FROM", env)  # the sections are switches of the engine
        plain = ap.build_env(self.options(), "x")
        for name in ("RESTTA_PLAY_FROM", "RESTTA_PLAY_TO", "RESTTA_PLAY_PROBE_GAPS"):
            self.assertNotIn(name, plain)


class DryRunTest(unittest.TestCase):
    def test_prints_one_line_per_seed_and_starts_nothing(self):
        out = io.StringIO()
        with redirect_stdout(out):
            code = ap.main(["--dry-run", "--exe", "gibt-es-nicht.exe", "--seeds", "1-3", "--ticks", "100"])
        lines = out.getvalue().splitlines()
        self.assertEqual(code, 0)
        self.assertEqual(len(lines), 3)
        for seed, line in zip((1, 2, 3), lines):
            self.assertIn(f"-autopilot-seed {seed} ", line)
            self.assertIn("--ticks 100", line)

    def test_missing_exe_is_an_error_without_dry_run(self):
        err = io.StringIO()
        sys.stderr, saved = err, sys.stderr
        try:
            code = ap.main(["--exe", "gibt-es-nicht.exe", "--seeds", "1", "--data", "."])
        finally:
            sys.stderr = saved
        self.assertEqual(code, 1)
        self.assertIn("Exe fehlt", err.getvalue())


if __name__ == "__main__":
    unittest.main()
