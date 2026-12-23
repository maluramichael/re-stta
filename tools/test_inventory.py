"""The two rules of tools/inventory.py. Usage: uv run --no-project python -m unittest tools/test_inventory.py"""

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from inventory import fold  # noqa: E402


def row(size, source, calls):
    return {"bytes": str(size), "quelle": source, "ruft": calls}


class Fold(unittest.TestCase):
    def test_part_joins_its_owner_and_unnamed_entries_vanish(self):
        rows = {"0x10": row(16, "USER_DEFINED", "0x20 0x05"), "0x20": row(4, "USER_DEFINED", "0x30"),
                "0x40": row(8, "DEFAULT", "")}
        bodies = [("0x40", 0x40, 0x47), ("0x20", 0x20, 0x23), ("0x10", 0x10, 0x1F)]
        rows, ranges = fold(rows, bodies, {"0x20": "0x10"})
        self.assertEqual(rows, {"0x10": row(20, "USER_DEFINED", "0x05 0x30")})
        self.assertEqual(ranges, [["0x10", 0x10, 0x23]])  # adjacent ranges of one function become one


if __name__ == "__main__":
    unittest.main()
