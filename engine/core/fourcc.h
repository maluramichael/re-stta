// Vierzeichen-Kennung von Blöcken in Containerformaten (POW in data/pow.h, RIFF/AVI in video/avi.h, WAV in
// audio/wav.h). Ein Typ für alle Formate (Nahtstelle aus Welle 2, docs/engine.md): vier Bytes in Dateireihenfolge.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace restta {

using FourCC = std::array<char, 4>;

// Aus einem Literal: fourcc("TERR").
constexpr FourCC fourcc(const char (&s)[5]) {
    return {s[0], s[1], s[2], s[3]};
}

// Vier Bytes ab p in Dateireihenfolge.
inline FourCC fourcc_at(const uint8_t* p) {
    return {static_cast<char>(p[0]), static_cast<char>(p[1]), static_cast<char>(p[2]), static_cast<char>(p[3])};
}

// Vergleich mit Text; false, wenn s nicht genau vier Zeichen hat.
constexpr bool fourcc_is(const FourCC& f, std::string_view s) {
    return s.size() == 4 && f[0] == s[0] && f[1] == s[1] && f[2] == s[2] && f[3] == s[3];
}

// Lesbare Form für Log und Fehlertexte; nicht druckbare Bytes werden '.'.
inline std::string fourcc_text(const FourCC& f) {
    std::string s(4, '.');
    for (size_t i = 0; i < 4; ++i) {
        const auto u = static_cast<unsigned char>(f[i]);
        if (u >= 0x20 && u <= 0x7e) s[i] = f[i];
    }
    return s;
}

}  // namespace restta
