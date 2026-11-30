"""Erzeugt src/d3d/d3d.def und src/d3d/forward.cpp für die eigene D3D.dll.

Liest die Exporttabelle der Original-D3D.dll (Nvidia-Stand) samt Ordinalzahlen und die nachgebauten Exporte aus
src/d3d/*.cpp (Zeilen "// EXPORT: name"). Nachgebaute Namen werden selbst exportiert. Alle anderen zeigen auf einen
Sprung-Thunk in forward.cpp, der beim ersten Aufruf D3D_orig.dll lädt und ins Original springt. Echte
DEF-Weiterleitungen ("name=D3D_orig.name") löst der x86-Linker hier nicht auf (LNK2001, auch im Minimalbeispiel).
Ordinalzahlen bleiben wie im Original. SPPD_GUID ist ein Datenexport und muss selbst gebaut sein.

Aufruf: uv run --no-project python -I tools/gen_d3d_def.py [--dll <Original-D3D.dll>]
"""

from __future__ import annotations

import argparse
import re
import struct
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
DEFAULT_DLL = Path("D:/development/projects/re/stta-community-patch/work/nvidia/D3D.dll")
DATA_EXPORTS = {"SPPD_GUID"}
NL = "\n"
QUOTE = '"'


def exports(path: Path) -> list[tuple[int, str]]:
    d = path.read_bytes()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    opt = pe + 24
    sec = opt + struct.unpack_from("<H", d, pe + 20)[0]
    count = struct.unpack_from("<H", d, pe + 6)[0]
    sections = [struct.unpack_from("<8sIIII", d, sec + 40 * i) for i in range(count)]

    def off(rva: int) -> int:
        for _, vsize, va, rsize, raw in sections:
            if va <= rva < va + max(vsize, rsize):
                return rva - va + raw
        raise ValueError(hex(rva))

    erva = struct.unpack_from("<I", d, opt + 96)[0]
    _, _, _, _, _, base, _, nnames, _, names, ordinals = struct.unpack_from("<IIHHIIIIIII", d, off(erva))
    result = []
    for i in range(nnames):
        nrva = struct.unpack_from("<I", d, off(names) + 4 * i)[0]
        ordinal = base + struct.unpack_from("<H", d, off(ordinals) + 2 * i)[0]
        start = off(nrva)
        result.append((ordinal, d[start:d.index(b"\0", start)].decode()))
    return sorted(result)


def thunk_source(table: list[tuple[int, str]], thunks: list[tuple[int, str]]) -> str:
    size = max(o for o, _ in table) + 1
    by_ord = dict(thunks)
    out = [
        "// erzeugt von tools/gen_d3d_def.py, nicht von Hand ändern",
        "// Sprung-Thunks für Exporte, die noch nicht nachgebaut sind: beim ersten Aufruf D3D_orig.dll laden und alle",
        "// Zeiger auflösen (pushad/popad, Register und Stapel bleiben unberührt), dann ins Original springen.",
        "#include \"hook.h\"",
        "",
        "namespace {",
        f"void* g_fwd[{size}];",
        f"const char* const kNames[{size}] = {{",
    ]
    for o in range(size):
        out.append(f"    {QUOTE + by_ord[o] + QUOTE if o in by_ord else 'nullptr'},")
    out += [
        "};",
        "void __cdecl resolve_all() {",
        "    HMODULE orig = d3d::ensure_orig();  // lädt D3D_orig.dll einmal und setzt die D3D_HOOKs",
        f"    for (int i = 0; i < {size}; ++i) {{",
        "        if (kNames[i]) g_fwd[i] = reinterpret_cast<void*>(GetProcAddress(orig, kNames[i]));",
        "    }",
        "}",
        "}  // namespace",
        "",
        "struct tag_spw_dobjnode;",
        'extern "C" {',
    ]
    for o, n in thunks:
        head = f"__declspec(naked) void fwd_{o}() {{"
        if "@" in n:
            # C++-Name mit echter Signatur, damit der Compiler genau den gemangelten Exportnamen erzeugt
            head = f'}}  // extern "C"{NL}__declspec(naked) void __cdecl {CPP_SIGNATURES[n]} {{'
        out += [
            f"// {n}",
            head,
            "    __asm {",
            f"        cmp dword ptr [g_fwd + {4 * o}], 0",
            "        jne go",
            "        pushad",
            "        call resolve_all",
            "        popad",
            "    go:",
            f"        jmp dword ptr [g_fwd + {4 * o}]",
            "    }",
            "}",
        ]
        if "@" in n:
            out.append('extern "C" {')
    out.append('}  // extern "C"')
    return NL.join(out) + NL


def cpp_signature(mangled: str) -> str:
    """Signatur für die gemangelten SPPD_RenderNode*-Exporte (void __cdecl f(tag_spw_dobjnode*, float*[, ulong]))."""
    m = re.fullmatch(r"\?(\w+)@@YAXPAUtag_spw_dobjnode@@PAM(K?)@Z", mangled)
    if not m:
        raise ValueError(f"unbekanntes Namensschema: {mangled}")
    extra = ", unsigned long" if m.group(2) else ""
    return f"{m.group(1)}(tag_spw_dobjnode*, float*{extra})"


CPP_SIGNATURES: dict[str, str] = {}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dll", type=Path, default=DEFAULT_DLL)
    args = ap.parse_args()
    own = set()
    for src in (REPO / "src" / "d3d").glob("*.cpp"):
        own |= set(re.findall(r"^\s*//\s*EXPORT:\s*([A-Za-z_?][\w@?]*)", src.read_text(encoding="utf-8"), re.M))
    table = exports(args.dll)
    names = {n for _, n in table}
    problems = [f"{m} gibt es in der Original-DLL nicht" for m in sorted(own - names)]
    lines = ["; erzeugt von tools/gen_d3d_def.py, nicht von Hand ändern", "LIBRARY D3D", "EXPORTS"]
    thunks = []
    for ordinal, name in table:
        if name in own:
            data = " DATA" if name in DATA_EXPORTS else ""
            lines.append(f"    {name} @{ordinal}{data}")
        else:
            if name in DATA_EXPORTS:
                problems.append(f"Datenexport {name} muss selbst gebaut werden")
            # Gemangelte Namen: DEF-Parser und /EXPORT schneiden einen Alias am "@" ab. Darum hat der Thunk dort
            # die echte C++-Signatur, und die DEF-Datei nennt den gemangelten Namen ohne Alias.
            if "@" in name:
                CPP_SIGNATURES[name] = cpp_signature(name)
                lines.append(f"    {name} @{ordinal}")
            else:
                lines.append(f"    {name}=fwd_{ordinal} @{ordinal}")
            thunks.append((ordinal, name))
    d3d = REPO / "src" / "d3d"
    (d3d / "d3d.def").write_text(NL.join(lines) + NL, encoding="utf-8", newline=NL)
    (d3d / "forward.cpp").write_text(thunk_source(table, thunks), encoding="utf-8", newline=NL)
    for p in problems:
        print("PROBLEM:", p, file=sys.stderr)
    print(f"src/d3d/d3d.def, forward.cpp: {len(table)} Exporte, davon {len(own & names)} eigen, {len(thunks)} Thunks")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
