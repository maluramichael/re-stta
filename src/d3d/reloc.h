// Relocation-Rückrechnung für die Byteprüfung der D3D_HOOKs (src/d3d/hook.cpp), ohne Windows-Abhängigkeit
// und darum in tests/tests.cpp getestet.
#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace d3d {

// window: Bytes ab window_va, wie sie im verschoben geladenen Modul stehen. Jede absolute 32-Bit-Adresse laut
// relocs (sortiert, Ghidra-Adressen), die ganz im Fenster liegt, wird um delta zurückgerechnet. Danach stehen im
// Fenster die Bytes der Datei (Vorzugsbasis), vergleichbar mit den erwarteten Bytes eines Hooks. Ein Eintrag, der
// nur teilweise im Fenster liegt, bleibt unverändert: Das Fenster muss darum 3 Byte vor und nach dem verglichenen
// Bereich mitnehmen.
inline void unrelocate(uint8_t* window, size_t len, uint32_t window_va, const std::vector<uint32_t>& relocs,
                       intptr_t delta) {
    for (auto it = std::lower_bound(relocs.begin(), relocs.end(), window_va);
         it != relocs.end() && *it + 4 <= window_va + len; ++it) {
        uint32_t v;
        std::memcpy(&v, window + (*it - window_va), 4);
        v -= static_cast<uint32_t>(delta);
        std::memcpy(window + (*it - window_va), &v, 4);
    }
}

}  // namespace d3d
