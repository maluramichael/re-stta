import unittest
from pathlib import Path

import video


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


if __name__ == "__main__":
    unittest.main()
