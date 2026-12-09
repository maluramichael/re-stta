"""Hält die Schnittstellen fest, auf die sich Mods stützen (docs/modding.md, Karte 3806).

Lauf: uv run --no-project python -I tests/test_mod_interface.py
Prüft den Quelltext (immer) und die Exporte der gebauten DLLs (wenn build/Release sie hat). Schlägt an, sobald ein
Name aus docs/modding.md verschwindet. Ein gewollter Bruch gehört in die Release-Notes und zu einer Meldung an den
Mod-Autor, danach hier und in docs/modding.md angepasst.
"""

import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# DLL -> Exporte, die stta.exe bzw. die jeweils andere DLL beim Namen aufruft.
EXPORTS = {
    "stta-re.dll": ["re_make_image", "re_image_start"],
    "D3D.dll": ["d3d_make_image", "restta_view", "restta_letterbox"],
}
# Dateinamen im Spielordner, auf die der Updater eines Mods prüft oder die er nie anfasst.
FILES_IN_LAUNCHER = ["stta-re.dll", "stta-image.bin", "stta-d3d-image.bin", "D3D_orig.dll", "D3D.dll"]


def pe_exports(path: Path) -> set[str]:
    data = path.read_bytes()
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    nsec = struct.unpack_from("<H", data, pe + 6)[0]
    opt_size = struct.unpack_from("<H", data, pe + 20)[0]
    opt = pe + 24
    export_rva = struct.unpack_from("<I", data, opt + 96)[0]  # PE32: Datenverzeichnis 0
    sections = [struct.unpack_from("<IIII", data, opt + opt_size + 40 * i + 8) for i in range(nsec)]

    def off(rva: int) -> int:
        for vsize, va, raw_size, raw in sections:
            if va <= rva < va + max(vsize, raw_size):
                return rva - va + raw
        raise ValueError(f"RVA {rva:#x} in keiner Sektion")

    if export_rva == 0:
        return set()
    e = off(export_rva)
    count, names_rva = struct.unpack_from("<I", data, e + 24)[0], struct.unpack_from("<I", data, e + 32)[0]
    names = set()
    for i in range(count):
        name_rva = struct.unpack_from("<I", data, off(names_rva) + 4 * i)[0]
        start = off(name_rva)
        names.add(data[start : data.index(b"\0", start)].decode("ascii"))
    return names


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8")
    errors = []
    launcher = (ROOT / "src/launcher/launcher.cpp").read_text(encoding="utf-8")
    sources = "".join(p.read_text(encoding="utf-8", errors="replace") for p in (ROOT / "src/re").rglob("*.cpp"))
    sources += "".join(p.read_text(encoding="utf-8", errors="replace") for p in (ROOT / "src/d3d").rglob("*.cpp"))
    for dll, names in EXPORTS.items():
        for name in names:
            if f"__declspec(dllexport) int __cdecl {name}(" not in sources:
                errors.append(f"Export {name} ({dll}) fehlt im Quelltext")
    for name in ("re_make_image", "re_image_start", "d3d_make_image"):
        if f'"{name}"' not in launcher:
            errors.append(f"stta.exe ruft {name} nicht mehr beim Namen")
    for name in ("restta_view", "restta_letterbox"):
        if f'"{name}"' not in (ROOT / "src/re/game/input.cpp").read_text(encoding="utf-8"):
            errors.append(f"stta-re.dll ruft {name} nicht mehr auf")
    for name in FILES_IN_LAUNCHER:
        if name.lower() not in (launcher + (ROOT / "src/setup/setup.c").read_text(encoding="utf-8")).lower():
            errors.append(f"Dateiname {name} kommt in Launcher und Setup nicht mehr vor")
    checked = 0
    for dll, names in EXPORTS.items():
        built = ROOT / "build/Release" / dll
        if not built.exists():
            continue
        have = pe_exports(built)
        checked += 1
        errors += [f"{dll}: Export {n} fehlt in der gebauten DLL" for n in names if n not in have]
    for e in errors:
        print("FEHLER:", e)
    print(f"Mod-Schnittstellen: {'ok' if not errors else 'GEBROCHEN'} ({checked} DLLs geprüft)")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
