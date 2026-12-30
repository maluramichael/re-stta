import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I leaves the folder out
import video  # noqa: E402


class VideoTest(unittest.TestCase):
    def test_record_command_uses_routes_without_music(self):
        cmd = video.command(Path("restta.exe"), "data", Path("s.ini"), Path("v.mp4"), 1, 3.0)
        for switch in ("-showcase-nomusic", "-autopilot-seed", "-showcase-record"):
            self.assertIn(switch, cmd)
        self.assertNotIn("--dev", cmd)

    def test_summary_zaehlt_ohne_echozeilen(self):
        log = ('[1] Einsatz geladen: C1M2, 10 Schritte\n[2] Missionssteuerung: Ausgang gewonnen (x)\n'
               '[2] dbg| > waitfor log "Missionssteuerung: Ausgang gewonnen" 60\n[3] Einsatz geladen: C1M3, x\n'
               '[4] Hilfen: 1 (fester Seed 1)\n')
        self.assertEqual(video.summary(log), {"won": 1, "loaded": ["C1M2", "C1M3"], "helps": "1 (fester Seed 1)"})

    def test_cuts_keep_the_start_of_a_still_and_join_the_rest(self):
        log = "freeze_start: 100\nfreeze_duration: 30\nfreeze_end: 130\nfreeze_start: 500\n"
        self.assertEqual(video.cuts(log), [(115.0, 129.0)])
        graph = video.cut_command(Path("a.mp4"), Path("b.mp4"), [(115.0, 129.0)])[7]
        self.assertIn("trim=start=0.0:end=115.0", graph)
        self.assertIn("trim=start=129.0,", graph)
        self.assertIn("concat=n=2", graph)


if __name__ == "__main__":
    unittest.main()
