import unittest
from pathlib import Path

import video


class VideoTest(unittest.TestCase):
    def test_paced_haelt_auf_menues_und_laesst_befehle_gleich(self):
        text = video.paced("click NewGame\nshot ~/x/a-kampagne-besprechung.png\nshot ~/x/a-c1m2-sieg.png\n",
                           Path("S"))
        self.assertEqual(text, "click NewGame\nshot S/a-kampagne-besprechung.png\nwait 240\nshot S/a-c1m2-sieg.png\n")

    def test_paced_nummeriert_die_schritte(self):
        self.assertEqual(video.paced("step Move out\nstep Board\n", Path("S")),
                         "step Step 1/2: Move out\nstep Step 2/2: Board\n")

    def test_paced_kuerzt_die_haengerstelle(self):
        text = video.paced('waitfor log "A" 3000\nwaitfor log "B" 3000\n', Path("S"), "B")
        self.assertEqual(text, 'waitfor log "A" 3000\nwaitfor log "B" 600\n')

    def test_paced_weist_cheats_ab(self):
        with self.assertRaises(ValueError):
            video.paced("teleport 1,2\n", Path("S"))

    def test_summary_zaehlt_ohne_echozeilen(self):
        log = ('[1] Einsatz geladen: C1M2, 10 Schritte\n[2] Missionssteuerung: Ausgang gewonnen (x)\n'
               '[2] dbg| > waitfor log "Missionssteuerung: Ausgang gewonnen" 60\n[3] Einsatz geladen: C1M3, x\n'
               '[4] Hilfen: 1 (fester Seed 1)\n')
        self.assertEqual(video.summary(log), {"won": 1, "loaded": ["C1M2", "C1M3"], "helps": "1 (fester Seed 1)"})


if __name__ == "__main__":
    unittest.main()
