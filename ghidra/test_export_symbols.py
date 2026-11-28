"""Test der Filterlogik von export_symbols.py, ohne Ghidra.

Aufruf: uv run --no-project python -I ghidra/test_export_symbols.py
"""

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from export_symbols import classify, parse_tsv  # noqa: E402

SAMPLE = "\n".join([
    "# D3D.dll\t10000000\tabc",
    "SPPD_Create\t0x10003110\tf\tIMPORTED\tGlobal\t.text",
    "Ordinal_10\t0x10003110\tl\tIMPORTED\tGlobal\t.text",
    "Ordinal_99\t0x10003200\tl\tIMPORTED\tGlobal\t.text",
    "?SPPD_RenderNodeClipped@@YAXPAUtag_spw_dobjnode@@PAMK@Z\t0x1000ca10\tl\tIMPORTED\tGlobal\t.text",
    "SPPD_RenderNodeClipped\t0x1000ca10\tf\tANALYSIS\tGlobal\t.text",
    "_malloc\t0x10018991\tf\tANALYSIS\tGlobal\t.text",
    "caseD_1f\t0x10002400\tl\tANALYSIS\tswitchD_10002358\t.text",
    "switchD\t0x10002358\tl\tANALYSIS\tswitchD_10002358\t.text",
    "default\t0x10002410\tl\tANALYSIS\tswitchD_10002358\t.text",
    "StackBase\t0xffdff004\tl\tANALYSIS\tGlobal\ttdb",
    "Hand_Benannt\t0x10001000\tl\tUSER_DEFINED\tGlobal\t.data",
    "Mit Leerzeichen\t0x10001004\tl\tUSER_DEFINED\tGlobal\t.data",
    "",
])


class ClassifyTest(unittest.TestCase):
    def test_sample(self):
        header, syms = parse_tsv(SAMPLE)
        self.assertEqual(header, "D3D.dll\t10000000\tabc")
        proven, fid, dropped = classify(syms)
        self.assertEqual(
            [s.line() for s in proven],
            [
                "Hand_Benannt 0x10001000 l",
                "SPPD_Create 0x10003110 f",
                "Ordinal_99 0x10003200 l",
                "SPPD_RenderNodeClipped 0x1000ca10 f",
                "?SPPD_RenderNodeClipped@@YAXPAUtag_spw_dobjnode@@PAMK@Z 0x1000ca10 l",
            ],
        )
        self.assertEqual([s.line() for s in fid], ["_malloc 0x10018991 f"])
        self.assertEqual(dropped["switch/case der Analyse"], 3)
        self.assertEqual(dropped["Ordinal_N neben Exportname"], 1)
        self.assertEqual(dropped["außerhalb des Abbilds (TEB o.ä.)"], 1)
        self.assertEqual(dropped["Leerzeichen im Namen"], 1)


if __name__ == "__main__":
    unittest.main()
