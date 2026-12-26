"""uv run --no-project python -I tools/test_check_files.py"""
import importlib.util
import unittest
from pathlib import Path

spec = importlib.util.spec_from_file_location("check_files", Path(__file__).with_name("check_files.py"))
check = importlib.util.module_from_spec(spec)
spec.loader.exec_module(check)


class Problem(unittest.TestCase):
    def test_refused(self):
        for path, data in [("a/M01.PDO", b"x"), ("x.txt", b"MZ\x90"), ("x.md", b"PK\x03\x04"), ("notes", b"a\0b"),
                           ("big.png", b"x" * 1_000_001), ("a.cpp", b"int FUN_00401230();"), ("engine/b.cpp", b"int sub_401230();"),
                           ("src/re/c.cpp", b"int FUN_00401230();"), ("a.h", b"undefined4 x;")]:
            self.assertIsNotNone(check.problem(path, data), path)

    def test_fine(self):
        for path, data in [("a.png", b"\x89PNG\0"), ("a.cpp", b"// StarshipTroopers.exe 0x004012b0\nint x;"),
                           ("docs/a.md", b"FUN_00401230 is the timer"), ("LICENSE", b"MIT"), ("src/re/a.cpp", b"auto* const sub_401700 = 0;"),
                           ("engine/a.cpp", b"int x;  // after sub_402450\n")]:
            self.assertIsNone(check.problem(path, data), path)


if __name__ == "__main__":
    unittest.main()
