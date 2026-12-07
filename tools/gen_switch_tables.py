"""Byte-Indextabellen der switch-Anweisungen aus dem Original-.text in eigene Arrays (#3175).

Findet in src/re/game Lesezugriffe `byte ptr [reg + 0x4xxxxx]` mit Adresse in .text (0x401000..0x55bcac),
bestimmt die Länge aus `cmp reg, N` vor dem `ja` (Länge N+1) und
  --liste   zeigt Fundstellen und Längen (Standard)
  --write   schreibt src/re/game/switch_tables.cpp/.h und ersetzt die Adressen durch re_sw_<adresse>.
Aufruf: uv run --no-project python -I tools/gen_switch_tables.py [--write]
"""
import re
import sys
import pathlib

EXE = pathlib.Path("D:/Games/stta/restta/StarshipTroopers.exe")
TEXT_LO, TEXT_HI = 0x401000, 0x401000 + 0x15ACAC
ROOT = pathlib.Path(__file__).resolve().parent.parent
GAME = ROOT / "src" / "re" / "game"
ref = re.compile(r"byte ptr \[(e[a-z]{2}) \+ (?:0x|re_sw_)([0-9a-f]{6})\]")  # Original oder schon umgeschrieben
cmp_ = re.compile(r"^\s*cmp (e[a-z]{2}), (0x[0-9a-f]+|\d+)\s*$")
lea = re.compile(r"^\s*(?:lea|mov) (e[a-z]{2}), ")

# Von Hand belegte Längen, wo kein cmp direkt davor steht: Adresse -> (Länge, Beleg)
MANUAL = {
    # Index aus [esp + 0x28], dort bei 0x486968 mit cmp eax, 0x14 / ja geprüft; Tabelle endet vor 0x90-Füllung.
    0x48699C: (21, "text_48.cpp, gleiche Variable wie 0x486968"),
}

exe = EXE.read_bytes()
tables = {}  # addr -> len
sites = []   # (file, line_no, addr)
problems = []
for f in sorted(GAME.glob("*.cpp")):
    lines = f.read_text(encoding="utf-8").splitlines()
    for i, line in enumerate(lines):
        for m in ref.finditer(line):
            reg, a = m.group(1), int(m.group(2), 16)
            if not TEXT_LO <= a < TEXT_HI:
                continue
            sites.append((f, i, a))
            n = None
            for j in range(i - 1, max(i - 10, -1), -1):
                c = cmp_.match(lines[j])
                if c and c.group(1) == reg:
                    if any(l.strip().startswith("ja ") for l in lines[j + 1 : i]):
                        n = int(c.group(2), 0) + 1
                    break
            if n is None and a in MANUAL:
                n = MANUAL[a][0]
            if n is None:
                problems.append(f"{f.name}:{i + 1}: 0x{a:x} ohne Grenze")
                continue
            if tables.get(a, n) != n:
                problems.append(f"{f.name}:{i + 1}: 0x{a:x} Länge {n} != {tables[a]}")
            tables[a] = max(n, tables.get(a, 0))

print(f"{len(sites)} Fundstellen, {len(tables)} Tabellen, {len(set(s[0] for s in sites))} Dateien")
for p in problems:
    print("PROBLEM", p)
for a in sorted(tables):
    data = exe[a - 0x400000 : a - 0x400000 + tables[a]]
    print(f"0x{a:x} {tables[a]:4d}  max {max(data)}")

if "--write" in sys.argv and not problems:
    h = ["// Byte-Indextabellen der switch-Anweisungen aus .text der Nvidia-Exe (#3175), erzeugt von tools/gen_switch_tables.py.",
         "// Die naked-Nachbauten lesen sie statt der Originaladressen, damit .text im Image ganz gelöscht werden kann.",
         "#pragma once", "", 'extern "C" {']
    c = ["// clang-format off: erzeugte Tabellen, je Tabelle eine Zeile", '#include "switch_tables.h"', "", 'extern "C" {']
    for a in sorted(tables):
        data = exe[a - 0x400000 : a - 0x400000 + tables[a]]
        h.append(f"extern const unsigned char re_sw_{a:06x}[{len(data)}];")
        c.append(f"// 0x{a:x}, Index 0..{len(data) - 1}")
        c.append(f"const unsigned char re_sw_{a:06x}[{len(data)}] = {{{', '.join(str(b) for b in data)}}};")
    h.append("}")
    c.append("}")
    (GAME / "switch_tables.h").write_text("\n".join(h) + "\n", encoding="utf-8", newline="\n")
    (GAME / "switch_tables.cpp").write_text("\n".join(c) + "\n", encoding="utf-8", newline="\n")
    for f in sorted(set(s[0] for s in sites)):
        raw = f.read_bytes()
        text = raw.decode("utf-8")
        nl = "\r\n" if "\r\n" in text else "\n"
        new = ref.sub(lambda m: f"byte ptr [{m.group(1)} + re_sw_{int(m.group(2), 16):06x}]"
                      if TEXT_LO <= int(m.group(2), 16) < TEXT_HI else m.group(0), text)
        if '#include "switch_tables.h"' not in new:
            lines = new.split(nl)
            last = max(i for i, l in enumerate(lines) if l.startswith("#include"))
            lines.insert(last + 1, '#include "switch_tables.h"')
            new = nl.join(lines)
        f.write_bytes(new.encode("utf-8"))
    print("geschrieben")
