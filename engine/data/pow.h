// POW-Container (einzige Nutzer: export/terrain/<karte>/terrain.ter, 25 Dateien). Einziger POW-Leser der Engine
// (Entscheidung docs/engine/architektur.md: ersetzt data/pow.h, assets/pow.h und formats/pow.h der Spezifikationen).
// Die Deutung der Blöcke (TERR, FOBF, MATF und deren Einträge, auch MATS) gehört der Welt (world/terrain_file.h).
//
// Belege: pow_open_record_54cb50, pow_read_header_54c8b0, pow_read_chunk_header_54c960, pow_read_sub_entry_54ca60,
// pow_chunk_load_data_54ccd0; Feldtabellen in docs/engine/welt-terrain.md 2.2 und docs/engine/dateien-formate.md 2.9.
//
// Aufbau (little endian): Dateikopf 0x130 (Name char[256], +0x100 Länge nach dem Kopf, +0x104 Blockzahl,
// +0x108 Eintragszahl gesamt), je Block Kopf 0x20 (+0x08 Kennung, +0x0c Länge, +0x10 Einträge, +0x14 Position),
// je Eintrag Kopf 0x18 (+0x04 Kennung, +0x08 Datenlänge, +0x0c Datenposition), danach die Daten.
//
// Umsetzung: Paket w2-pow (pow.cpp). Öffentliche Schnittstelle eingefroren, private Teile frei.
#pragma once

#include "core/result.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::data {

inline constexpr size_t kPowHeaderSize = 0x130;
inline constexpr size_t kPowBlockHeaderSize = 0x20;
inline constexpr size_t kPowEntryHeaderSize = 0x18;

using FourCC = std::array<char, 4>;
constexpr bool fourcc_is(const FourCC& f, std::string_view s) {
    return s.size() == 4 && f[0] == s[0] && f[1] == s[1] && f[2] == s[2] && f[3] == s[3];
}

struct PowEntry {
    FourCC tag{};
    uint32_t size = 0;    // Datenlänge
    uint32_t offset = 0;  // Dateiposition der Daten
};

struct PowBlock {
    FourCC tag{};
    uint32_t size = 0;    // Länge aller Einträge samt Köpfen
    uint32_t offset = 0;  // Dateiposition (Kopf +0x14)
    std::vector<PowEntry> entries;
};

class PowFile {
public:
    // Besitzt die Dateibytes. Prüft alle Längen gegen die Dateigröße; Fehlertext statt Absturz.
    static Result<PowFile> parse(std::vector<uint8_t> file);

    const std::string& name() const { return name_; }  // Kopf +0x000
    const std::vector<PowBlock>& blocks() const { return blocks_; }
    // Alle Blöcke einer Kennung in Dateireihenfolge.
    std::vector<const PowBlock*> find(std::string_view tag) const;
    // Daten eines Eintrags als Ausschnitt (gültig, solange die PowFile lebt).
    std::span<const uint8_t> data(const PowEntry& e) const;

private:
    std::vector<uint8_t> bytes_;
    std::string name_;
    std::vector<PowBlock> blocks_;
};

}  // namespace restta::data
