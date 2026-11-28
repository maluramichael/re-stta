// Prüfsumme der Spielstände (platoons/*.plt): Summe aller Bytes, als 4 Byte an die Datei gehängt.
// Original 0x403450. Getestet in tests/tests.cpp.
#pragma once
#include <cstdint>

namespace re {

inline int32_t byte_sum(const uint8_t* data, int len) {
    int32_t sum = 0;
    for (int i = 0; i < len; ++i) sum += data[i];
    return sum;
}

}  // namespace re
