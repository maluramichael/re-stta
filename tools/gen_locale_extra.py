"""Texte für die leeren localedata-Zeilen ab 1002 aus den Exes 1.0 und 1.1 holen (Text-Fix, docs/locale.md).

Die englische CD-Datei endet bei line1001, die Nvidia-Exe fragt Zeilen bis 1103 ab. Die fehlenden Texte stehen als
Literale in den älteren Exes. Im Repo steht nur die Zuordnung Zeile -> (Stand, Adresse) in
tools/locale_extra_map.txt, keine Spieltexte. Dieses Skript liest die Texte über diese Adressen aus den Exes und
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
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
WORK = Path("D:/development/projects/re/stta-community-patch/work")
EXES = {"v1.0": WORK / "v1.0/StarshipTroopers.exe", "v1.1": WORK / "v1.1/StarshipTroopers.exe"}
MAP = REPO / "tools/locale_extra_map.txt"
OUT = Path("D:/Games/stta/restta/stta-re-locale.txt")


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


def line_stand(n: int) -> str:
    # Zeilen 1004-1054 kamen mit 1.1 dazu (Literal in 1.0), 1055-1077 mit dem Nvidia-Stand (Literal in 1.1)
    return "v1.0" if n <= 1054 else "v1.1"


def build_map(liste: Path) -> int:
    pes = {k: Pe(p) for k, p in EXES.items()}
    out = []
    for raw in liste.read_text(encoding="latin-1").splitlines():
        m = re.match(r"line(\d+)=(.*)$", raw)
        if not m:
            continue
        n, text = int(m[1]), m[2].encode("latin-1")
        stand = line_stand(n)
        d = pes[stand].d
        off = d.find(b"\0" + text + b"\0")
        if off < 0:
            print(f"FEHLER line{n}: Literal nicht in {stand}")
            return 1
        out.append(f"{n} {stand} 0x{pes[stand].va(off + 1):x}")
    MAP.write_text("\n".join(out) + "\n", encoding="utf-8")
    print(f"{len(out)} Zeilen nach {MAP}")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--map", type=Path, help="Zuordnung aus einer Textliste neu erzeugen")
    ap.add_argument("--out", type=Path, default=OUT)
    args = ap.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")
    if args.map:
        return build_map(args.map)
    pes = {k: Pe(p) for k, p in EXES.items()}
    lines = []
    for raw in MAP.read_text(encoding="utf-8").split("\n"):
        if raw:
            n, stand, va = raw.split()
            lines.append(f"line{n}=" + pes[stand].cstr(int(va, 16)).decode("latin-1"))
    args.out.write_text("\n".join(lines) + "\n", encoding="latin-1", newline="\r\n")
    print(f"{len(lines)} Zeilen nach {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
