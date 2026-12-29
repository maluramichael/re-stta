"""Builds the rebuild (reference), the engine and restta-setup.exe with a version number and runs all tests that need no
game data (Windows). The same steps as in .github/workflows/build.yml, so the setup is the same here and on GitHub.

    uv run --no-project python -I tools/build_setup.py [--version 0.3.0]

CMake directly, toolset v143 (no v141_xp, the XP thunks are in src/xp), tests with ctest. The setup holds own code only
(engine, launcher, licence): no game files and nothing foreign (#4031, #5470). re_tests and test_patchcore need no game
data, the engine tests skip their data cases without RESTTA_DATA. Without --version the last one stays in the CMake
cache.

Template: re-playbook/templates/tools/build_setup.py (handbook 13).
"""
from __future__ import annotations

import argparse
import hashlib
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import machine
from machine import REPO, run

SETUP = REPO / "build/src/setup/Release/restta-setup.exe"
BACKGROUND_ENV = "STTA_RE_BACKGROUND"


def main(argv: list[str] | None = None) -> None:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--version", default="")
    o = p.parse_args(argv)
    machine.require_windows("the setup")
    run("cmake", "-S", ".", "-B", "build", "-G", "Visual Studio 17 2022", "-A", "Win32",
        *([f"-DRESTTA_VERSION={o.version}"] if o.version else []), failure="cmake (configure) failed")
    run("cmake", "--build", "build", "--config", "Release", "--", "/m", "/v:minimal", failure="cmake --build failed")
    if not SETUP.is_file():
        sys.exit(f"setup missing: {SETUP}")
    os.environ[BACKGROUND_ENV] = "1"  # no window in front, no sound (handbook 18 and 22)
    run("ctest", "--test-dir", "build", "-C", "Release", "--output-on-failure", failure="tests failed")
    print(f"Setup {o.version or '(version from the CMake cache)'}: {SETUP}")
    print(f"SHA256 {hashlib.sha256(SETUP.read_bytes()).hexdigest()}")


if __name__ == "__main__":
    main()
