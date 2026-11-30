// Dateien mit Längenwort: u32 Gesamtlänge (einschließlich dieses Worts), danach die Nutzdaten. So liegen
// export/pows/tset.dat, qtset.dat, materials.dat und alle *.pdo vor (docs/engine/dateien-formate.md 2.9).
//
// Belege: file_load_sized_534780 (0x534780, tset.dat und qtset.dat) und file_load_sized_strict_5346f0 (0x5346f0,
// materials.dat) lesen das Wort und dann genau "Wort - 4" Byte; spw_object_file_load_5344a0 (0x5344a0) liest .pdo
// genauso, legt das Wort aber mit in den Block (Offsets im Modell zählen ab Dateianfang).
//
// Umsetzung: Paket w2-modelle.
#pragma once

#include "core/result.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace restta::data {

inline constexpr size_t kSizeWordBytes = 4;

// Nutzdaten hinter dem Längenwort, genau "Wort - 4" Byte; Bytes hinter dem angegebenen Ende bleiben unbeachtet wie
// im Original (es liest nur so viel). Fehler: Datei kürzer als 4 Byte, Wort kleiner als 4 oder größer als die Datei,
// keine Nutzdaten (Wort == 4).
Result<std::span<const uint8_t>> sized_payload(std::span<const uint8_t> file);

// Pfad, unter dem das Original ein Modell öffnet: Endung durch ".pdo" ersetzen, ohne Endung anhängen; Ordner und
// Trenner bleiben (wie _splitpath/_makepath mit "pdo" 0x5aca0c in 0x5344a0). "Export/Pows/box.pow" wird
// "Export/Pows/box.pdo".
std::string pdo_path_for(std::string_view pow_path);

// Name, unter dem das Original ein Modell sucht und einmal lädt: Dateiname ohne Ordner und Endung
// (fname aus _splitpath, verglichen in spw_find_type_by_name_5456e0 0x5456e0). "Export/Pows/box.pow" wird "box".
std::string model_name_for(std::string_view path);

}  // namespace restta::data
