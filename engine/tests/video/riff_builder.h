// Schreiber für RIFF-Bytes der Video-Tests (synthetische AVIs): Werte in Little Endian, Blöcke und Listen, deren
// Länge beim Schließen eingetragen wird.
#pragma once

#include "core/binary.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace test::avi {

// Füllbyte nach einem Block ungerader Länge.
enum class Pad : bool { No, Yes };

struct Riff {
    std::vector<uint8_t> b;

    void u8(uint8_t v) { b.push_back(v); }
    void u16(uint16_t v) {
        b.push_back(static_cast<uint8_t>(v & 0xff));
        b.push_back(static_cast<uint8_t>(v >> 8));
    }
    void u32(uint32_t v) {
        u16(static_cast<uint16_t>(v & 0xffff));
        u16(static_cast<uint16_t>(v >> 16));
    }
    void id(const char* fourcc) { b.insert(b.end(), fourcc, fourcc + 4); }
    // Beginnt einen Block, liefert die Lage seiner Daten.
    size_t begin(const char* cid) {
        id(cid);
        u32(0);
        return b.size();
    }
    size_t begin_list(const char* type) {
        const size_t data = begin("LIST");
        id(type);
        return data;
    }
    // Schließt einen Block: Länge eintragen, Füllbyte nach ungerader Länge (Pad::No lässt es weg).
    void end(size_t data, Pad pad = Pad::Yes) {
        const size_t size = b.size() - data;
        restta::store_le32(&b[data - 4], static_cast<uint32_t>(size));
        if (pad == Pad::Yes && (size & 1)) u8(0);
    }
    void chunk(const char* cid, const std::vector<uint8_t>& data, Pad pad = Pad::Yes) {
        const size_t at = begin(cid);
        b.insert(b.end(), data.begin(), data.end());
        end(at, pad);
    }
};

}  // namespace test::avi
