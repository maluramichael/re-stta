"""Prüft, ob Binaries unter Windows XP laden: jeder Import muss in der XP-Fassung der DLL exportiert sein,
Subsystem- und OS-Version höchstens 5.1.

    uv run --no-project python -I tools/check_xp.py work/xp build/Release/stta.exe build/Release/stta-re.dll ...

work/xp: System-DLLs von XP SP3 (XP-Testrechner), geholt mit
    xpctl.py --host <XP-Testrechner> get C:/WINDOWS/system32/kernel32.dll work/xp/kernel32.dll   (ebenso user32, ...)
Eigene DLLs (D3D.dll, fmod.dll, DINPUT.dll, ...) prüft das Skript nicht. Rückgabe 1, wenn etwas fehlt.
"""

from __future__ import annotations

import struct
import sys
from pathlib import Path


class Pe:
    def __init__(self, path: Path):
        self.d = path.read_bytes()
        pe = struct.unpack_from("<I", self.d, 0x3C)[0]
        nsec, optsz = struct.unpack_from("<H", self.d, pe + 6)[0], struct.unpack_from("<H", self.d, pe + 20)[0]
        self.opt = pe + 24
        self.secs = []
        for i in range(nsec):
            o = self.opt + optsz + 40 * i
            vs, va, rs, ro = struct.unpack_from("<IIII", self.d, o + 8)
            self.secs.append((va, max(vs, rs), ro))

    def off(self, rva: int) -> int:
        for va, size, ro in self.secs:
            if va <= rva < va + size:
                return rva - va + ro
        raise ValueError(hex(rva))

    def cstr(self, rva: int) -> str:
        o = self.off(rva)
        return self.d[o : self.d.index(b"\0", o)].decode("latin-1")

    def dir(self, i: int) -> tuple[int, int]:
        return struct.unpack_from("<II", self.d, self.opt + 96 + 8 * i)

    def versions(self) -> tuple[tuple[int, int], tuple[int, int]]:
        os_v = struct.unpack_from("<HH", self.d, self.opt + 40)
        sub_v = struct.unpack_from("<HH", self.d, self.opt + 48)
        return os_v, sub_v

    def exports(self) -> set[str]:
        rva, _ = self.dir(0)
        if not rva:
            return set()
        o = self.off(rva)
        n_names, _, names = struct.unpack_from("<III", self.d, o + 24)[0], 0, struct.unpack_from("<I", self.d, o + 32)[0]
        return {self.cstr(struct.unpack_from("<I", self.d, self.off(names) + 4 * i)[0]) for i in range(n_names)}

    def imports(self) -> list[tuple[str, str]]:
        rva, _ = self.dir(1)
        out = []
        o = self.off(rva)
        while True:
            oft, _, _, name, ft = struct.unpack_from("<IIIII", self.d, o)
            o += 20
            if not name:
                return out
            dll = self.cstr(name).lower()
            t = self.off(oft or ft)
            while v := struct.unpack_from("<I", self.d, t)[0]:
                out.append((dll, f"#{v & 0xFFFF}" if v & 0x80000000 else self.cstr(v + 2)))
                t += 4


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8")
    xp = Path(sys.argv[1])
    exports = {p.name.lower(): Pe(p).exports() for p in xp.glob("*.dll")}
    bad = 0
    for f in map(Path, sys.argv[2:]):
        pe = Pe(f)
        os_v, sub_v = pe.versions()
        problems = [f"Subsystem-Version {sub_v[0]}.{sub_v[1]}"] if sub_v > (5, 1) else []
        problems += [f"OS-Version {os_v[0]}.{os_v[1]}"] if os_v > (5, 1) else []
        unknown = set()
        for dll, name in pe.imports():
            if dll not in exports:
                unknown.add(dll)
            elif name not in exports[dll]:
                problems.append(f"{dll}!{name}")
        bad += bool(problems)
        print(f"{f}: {'XP ok' if not problems else 'fehlt unter XP: ' + ', '.join(problems)}"
              + (f" (nicht geprüft: {', '.join(sorted(unknown))})" if unknown else ""))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
