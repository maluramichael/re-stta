// Nur für Tests: die Original-Exe einer Installation als Quelle zum Gegenprüfen der Exe-Tabellen im Repo
// (Entscheidung 13.1, docs/engine/architektur.md 15). Das Startprotokoll liest nur den PE-Kopf (app/startup_log.cpp).
//
// Nutzung in einem Datentest: den Spielordner aus test::data_dir() holen und ohne ihn per SKIP aussteigen, darüber
// ein test::ExeImage anlegen und ohne Nvidia-Stand (is_nvidia() falsch) ebenfalls per SKIP aussteigen, dann Werte
// gegenprüfen, etwa CHECK_EQ mit exe.u32(0x58e9f0 + 4) und tabelle[0].feld.
//
// Adressen sind virtuelle Adressen des Nvidia-Stands (Basis 0x400000), wie in symbols/ und den Docs.
#pragma once

#include "core/binary.h"
#include "core/files.h"

#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <vector>

namespace test {

class ExeImage {
public:
    // PE-Zeitstempel der Nvidia-Exe (29.10.2001 09:44:03 UTC, stta-community-patch/docs/dateien.md).
    static constexpr uint32_t kNvidiaTimeStamp = 0x3bdd24e3;

    explicit ExeImage(const std::string& game_dir, const char* name = "StarshipTroopers.exe") {
        const restta::files::FileSystem fs(game_dir);
        auto bytes = fs.read_all(name);
        if (!bytes || bytes->size() < 0x200) return;  // kleiner als ein PE-Kopf: keine Exe
        bytes_ = std::move(*bytes);
        const uint32_t pe = restta::load_le32(bytes_.data() + 0x3c);
        if (pe > bytes_.size() - 0xf8 || std::memcmp(bytes_.data() + pe, "PE\0\0", 4) != 0) return;
        const uint8_t* h = bytes_.data() + pe;
        timestamp_ = restta::load_le32(h + 8);
        const uint32_t sections = restta::load_le16(h + 6);
        const uint32_t opt_size = restta::load_le16(h + 20);
        image_base_ = restta::load_le32(h + 24 + 28);
        size_t at = pe + 24 + opt_size;
        for (uint32_t i = 0; i < sections && at + 40 <= bytes_.size(); ++i, at += 40) {
            const uint8_t* s = bytes_.data() + at;
            sections_.push_back({restta::load_le32(s + 12), restta::load_le32(s + 8), restta::load_le32(s + 20),
                                 restta::load_le32(s + 16)});
        }
        ok_ = !sections_.empty();
    }

    bool ok() const { return ok_; }
    uint32_t timestamp() const { return timestamp_; }
    bool is_nvidia() const { return ok_ && timestamp_ == kNvidiaTimeStamp; }

    // n Bytes ab der virtuellen Adresse va; leer, wenn sie nicht ganz in den Dateidaten eines Abschnitts liegen
    // (auch nicht initialisierte Daten wie .bss sind leer).
    std::span<const uint8_t> bytes(uint32_t va, size_t n) const {
        if (!ok_ || va < image_base_) return {};
        const uint32_t rva = va - image_base_;
        for (const Section& s : sections_) {
            if (rva < s.rva || rva - s.rva >= s.raw_size) continue;
            const uint64_t off = static_cast<uint64_t>(s.raw_offset) + (rva - s.rva);
            if (rva - s.rva + n > s.raw_size || off + n > bytes_.size()) return {};
            return {bytes_.data() + off, n};
        }
        return {};
    }
    uint32_t u32(uint32_t va) const {
        const auto b = bytes(va, 4);
        return b.size() == 4 ? restta::load_le32(b.data()) : 0;
    }
    int32_t i32(uint32_t va) const { return static_cast<int32_t>(u32(va)); }
    float f32(uint32_t va) const {
        const uint32_t v = u32(va);
        float f = 0;
        std::memcpy(&f, &v, 4);
        return f;
    }
    // Nullterminierte Zeichenkette ab va (höchstens max Bytes).
    std::string cstring(uint32_t va, size_t max = 256) const {
        std::string s;
        for (size_t i = 0; i < max; ++i) {
            const auto b = bytes(va + static_cast<uint32_t>(i), 1);
            if (b.empty() || b[0] == 0) break;
            s += static_cast<char>(b[0]);
        }
        return s;
    }

private:
    struct Section {
        uint32_t rva, virtual_size, raw_offset, raw_size;
    };
    std::vector<uint8_t> bytes_;
    std::vector<Section> sections_;
    uint32_t timestamp_ = 0;
    uint32_t image_base_ = 0;
    bool ok_ = false;
};

}  // namespace test
