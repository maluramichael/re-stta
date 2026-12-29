"""Prepares the test folder for the own D3D.dll: checks that it holds the original D3D.dll of the Nvidia build (SHA256),
keeps a copy as D3D.dll.original and puts one as D3D_orig.dll (target of the forwards). Does something only once, later
it reports the state. Way back: copy D3D.dll.original over D3D.dll.

    uv run --no-project python -I tools/setup_d3d.py [--dir <game folder>]     without --dir: STTA_GAME_DIR or
                                                                               .local/paths.env
"""
from __future__ import annotations

import argparse
import hashlib
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import machine

WANT = "47da49497be2f0c0688411e01936e530beefc0e3284002c22ed639b109168faa"


def sha256(file: Path) -> str:
    try:
        return hashlib.sha256(file.read_bytes()).hexdigest()
    except OSError as error:
        sys.exit(f"cannot read {file}: {error.strerror}")


def prepare(folder: Path) -> str:
    orig, backup, current = folder / "D3D_orig.dll", folder / "D3D.dll.original", folder / "D3D.dll"
    if orig.exists():
        if (found := sha256(orig)) != WANT:
            sys.exit(f"D3D_orig.dll has SHA256 {found}, expected {WANT}")
        return "D3D_orig.dll is there and checked"
    if (found := sha256(current)) != WANT:
        sys.exit(f"D3D.dll in {folder} is not the Nvidia original (SHA256 {found})")
    shutil.copy2(current, backup)
    shutil.copy2(current, orig)
    return f"original saved: {backup}, forward target: {orig}"


def main(argv: list[str] | None = None) -> None:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--dir", default="")
    o = p.parse_args(argv)
    folder = o.dir or machine.local_path("STTA_GAME_DIR")
    if not folder:
        sys.exit("no game folder: pass --dir, or set STTA_GAME_DIR or .local/paths.env")
    print(prepare(Path(folder)))


if __name__ == "__main__":
    main()
