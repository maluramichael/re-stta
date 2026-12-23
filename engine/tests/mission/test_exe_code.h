// Zahlen im Code der Exe für die Datentests der Missionsskripte: Bytefolgen innerhalb einer Funktion.
#pragma once

#include "exe_image.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace restta::test_mission {

// Kommt pattern in den len Bytes ab start vor?
inline bool code_contains(const test::ExeImage& exe, uint32_t start, size_t len, const std::vector<uint8_t>& pattern) {
    const auto b = exe.bytes(start, len);
    if (b.size() < pattern.size()) return false;
    return std::search(b.begin(), b.end(), pattern.begin(), pattern.end()) != b.end();
}

// in_code(start, len, pattern) für eine Exe.
struct CodeIn {
    const test::ExeImage& exe;
    bool operator()(uint32_t start, size_t len, const std::vector<uint8_t>& pattern) const {
        return code_contains(exe, start, len, pattern);
    }
};

// Die vier Byte von u (little endian), davor der Opcode prefix, wenn er nicht 0 ist.
inline std::vector<uint8_t> le32(uint8_t prefix, uint32_t u) {
    std::vector<uint8_t> p;
    if (prefix) p.push_back(prefix);
    for (int i = 0; i < 4; ++i) p.push_back(static_cast<uint8_t>(u >> (8 * i)));
    return p;
}

inline uint32_t float_bits(float f) {
    uint32_t u = 0;
    std::memcpy(&u, &f, 4);
    return u;
}

// Wie le32 mit den Bits eines float.
inline std::vector<uint8_t> le32f(uint8_t prefix, float f) {
    return le32(prefix, float_bits(f));
}

}  // namespace restta::test_mission
