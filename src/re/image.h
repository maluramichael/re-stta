// Eigenes Image der Exe bei 0x400000 ohne Originalcode (#3175, docs/architektur.md, "Plan: eigenständige stta.exe").
// Reine Rechenlogik, getestet in tests/tests.cpp.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>

namespace re {

// Ein Adressbereich einer Funktion (src/re/bodies.inc aus Ghidra, bis inklusive).
struct Body {
    uint32_t entry, lo, hi;
};

// Füllt im Dateiinhalt file die Rümpfe mit 0xCC, deren Eingang hooked(entry) als ersetzt meldet. Der Abschnitt liegt
// ab VA va, seine Rohdaten ab Dateiversatz raw, raw_size Byte. Bereiche außerhalb davon und Rümpfe nicht ersetzter
// Funktionen bleiben. Rückgabe: Zahl der gefüllten Byte.
template <class Pred>
size_t wipe_bodies(uint8_t* file, size_t file_size, uint32_t va, uint32_t raw, uint32_t raw_size,
                   std::span<const Body> bodies, Pred hooked) {
    size_t n = 0;
    for (const Body& b : bodies) {
        if (b.hi < b.lo || b.lo < va || b.hi >= va + raw_size || !hooked(b.entry)) continue;
        const size_t off = raw + (b.lo - va), len = b.hi - b.lo + 1;
        if (off + len > file_size) continue;
        std::memset(file + off, 0xCC, len);
        n += len;
    }
    return n;
}

}  // namespace re
