"""Keep the engine free of inline assembly and pin the hook rebuild's reviewed exceptions.

    uv run --no-project python -I tests/test_report_no_original_content.py
"""
from __future__ import annotations

import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ALLOWLIST = ROOT / "tests/asm_blocks_allowed.txt"
ASM = re.compile(r"\b__asm\b|\basm\s+volatile\b|\b__declspec\s*\(\s*naked\s*\)", re.I)
SOURCE = {".c", ".cc", ".cpp", ".h", ".hpp", ".inl"}


def files() -> list[str]:
    result = subprocess.run(["git", "ls-files", "-co", "--exclude-standard", "-z"], cwd=ROOT,
                            capture_output=True, check=True)
    return [path.decode() for path in result.stdout.split(b"\0") if path]


def allowed_blocks() -> dict[str, str]:
    result = {}
    for line in ALLOWLIST.read_text(encoding="utf-8").splitlines():
        if not line or line.startswith("#"):
            continue
        path, reason = line.split("  ", 1)
        if path in result or not reason.strip():
            raise AssertionError(f"duplicate or empty allowlist entry: {path}")
        result[path] = reason.strip()
    return result


def violations(source_files: dict[str, str], allowed: set[str]) -> list[str]:
    found = []
    for path, text in source_files.items():
        if Path(path).suffix.lower() not in SOURCE:
            continue
        if ASM.search(text) and (path.startswith("engine/") or path.startswith(("src/re/", "src/d3d/")) and path not in allowed):
            found.append(path)
    return sorted(found)


class NoOriginalContent(unittest.TestCase):
    def test_tracked_hook_assembly_matches_allowlist_and_engine_has_none(self):
        tracked = set(files())
        allowed = allowed_blocks()
        sources = {path: (ROOT / path).read_text(encoding="utf-8", errors="replace")
                   for path in tracked if path.startswith(("engine/", "src/re/", "src/d3d/"))}
        present = {path for path, text in sources.items() if ASM.search(text)}
        self.assertEqual(present, set(allowed), "allowlist must name every remaining hook assembly file exactly once")
        self.assertEqual(violations(sources, set(allowed)), [])

    def test_synthetic_engine_assembly_is_refused(self):
        self.assertEqual(violations({"engine/tests/example.cpp": "void copied() { __asm { nop } }"},
                                    set(allowed_blocks())), ["engine/tests/example.cpp"])


if __name__ == "__main__":
    unittest.main()
