"""Texte für die leeren localedata-Zeilen ab 1002 aus den Exes 1.0 und 1.1 holen (Text-Fix, docs/locale.md).

Die englische CD-Datei endet bei line1001, die Nvidia-Exe fragt Zeilen bis 1103 ab. Die fehlenden Texte stehen als
Literale in den älteren Exes. Im Repo steht nur die Zuordnung Zeile -> (Stand, Adresse) in
tools/locale_extra_map.txt, keine Spieltexte, je Zeile eine Adresse für jede Exe mit dem Text. Das Setup liest
die Texte beim Installieren aus der Exe des Spielers (locale_extract in src/setup/patchcore.h). Dieses Skript liest die Texte über diese Adressen aus den Exes und
schreibt sie als stta-re-locale.txt (Format wie localedata: lineN=Text) in den Spielordner; stta-re.dll lädt die
Datei beim Start.

  uv run --no-project python -I tools/gen_locale_extra.py            # Datei in den Spielordner schreiben
  uv run --no-project python -I tools/gen_locale_extra.py --map LISTE # Zuordnung neu erzeugen: Adresse jedes Texts
                                                                      # aus LISTE (lineN=Text) in seiner Exe suchen
"""

from __future__ import annotations

import argparse
import re
import struct
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
WORK = Path(__file__).resolve().parents[2] / "stta-community-patch/work"
EXES = {"v1.0": WORK / "v1.0/StarshipTroopers.exe", "v1.1": WORK / "v1.1/StarshipTroopers.exe"}
MAP = REPO / "tools/locale_extra_map.txt"


class Pe:
    def __init__(self, path: Path):
        self.d = path.read_bytes()
        pe = struct.unpack_from("<I", self.d, 0x3C)[0]
        self.base = struct.unpack_from("<I", self.d, pe + 24 + 28)[0]
        sec = pe + 24 + struct.unpack_from("<H", self.d, pe + 20)[0]
        n = struct.unpack_from("<H", self.d, pe + 6)[0]
        # (virtuelle Adresse, Rohgröße, Rohoffset)
        self.sections = [struct.unpack_from("<12xIII", self.d, sec + 40 * i) for i in range(n)]

    def va(self, off: int) -> int:
        for rva, size, raw in self.sections:
            if raw <= off < raw + size:
                return self.base + rva + off - raw
        raise ValueError(hex(off))

    def cstr(self, va: int) -> bytes:
        for rva, size, raw in self.sections:
            if rva <= va - self.base < rva + size:
                off = va - self.base - rva + raw
                return self.d[off : self.d.index(b"\0", off)]
        raise ValueError(hex(va))


def build_map(liste: Path) -> int:
    # Je Zeile eine Adresse für jede Exe mit dem Literal: das Setup nimmt die Zeilen der Exe des Spielers.
    pes = {k: Pe(p) for k, p in EXES.items()}
    out = []
    for raw in liste.read_text(encoding="latin-1").splitlines():
        m = re.match(r"line(\d+)=(.*)$", raw)
        if not m:
            continue
        n, text = int(m[1]), m[2].encode("latin-1")
        found = [(stand, pe.d.find(b"\0" + text + b"\0"), pe) for stand, pe in pes.items()]
        found = [(stand, off, pe) for stand, off, pe in found if off >= 0]
        if not found:
            print(f"FEHLER line{n}: Literal in keiner Exe")
            return 1
        out += [f"{n} {stand} 0x{pe.va(off + 1):x}" for stand, off, pe in found]
    MAP.write_text("\n".join(out) + "\n", encoding="utf-8")
    print(f"{len(out)} Zeilen nach {MAP}")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--map", type=Path, help="Zuordnung aus einer Textliste neu erzeugen")
    ap.add_argument("--out", type=Path, help="Vorgabe: stta-re-locale.txt im Spielordner (STTA_GAME_DIR)")
    args = ap.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")
    if args.map:
        return build_map(args.map)
    if not args.out:
        reader = [REPO / "tools/local-path.ps1", "STTA_GAME_DIR"]
        folder = subprocess.run(["pwsh", "-NoProfile", "-File", *reader], capture_output=True, text=True, check=True)
        if not folder.stdout.strip():
            ap.error("no game folder: pass --out, or set STTA_GAME_DIR or .local/paths.env")
        args.out = Path(folder.stdout.strip()) / "stta-re-locale.txt"
    pes = {k: Pe(p) for k, p in EXES.items()}
    texts: dict[str, str] = {}
    for raw in MAP.read_text(encoding="utf-8").split("\n"):
        if raw:
            n, stand, va = raw.split()
            texts.setdefault(n, pes[stand].cstr(int(va, 16)).decode("latin-1"))  # erste Adresse je Zeile gilt
    lines = [f"line{n}={t}" for n, t in texts.items()]
    args.out.write_text("\n".join(lines) + "\n", encoding="latin-1", newline="\r\n")
    print(f"{len(lines)} Zeilen nach {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
