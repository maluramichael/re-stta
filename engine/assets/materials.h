// Materialliste export/pows/materials.dat: Texturpfad je Materialindex der PDO-Dreiecke.
//
// Belege (docs/engine/grafik-assets.md 2.7): geladen in WinMain als "EXPORT/Pows/materials.dat" über
// loaded_block_5bc1d4_set_5340a0 (0x5340a0) mit file_load_sized_strict_5346f0 (0x5346f0, Längenwort, data/blob.h);
// spw_type_build_5340e0 (0x5340e0) gibt "names + index * 0x104" als Texturnamen an SPPD_TextureGetID.
// Daten: 407 Pfade der Form "EXPORT/Pows/tsource\<name>.ppm" (gemischte Trenner, so lassen).
//
// Umsetzung: Paket w2-modelle.
#pragma once

#include "core/files.h"
#include "core/result.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace restta::assets {

inline constexpr size_t kMaterialPathBytes = 0x104;  // char[0x104], nullterminiert
inline constexpr const char* kMaterialsPath = "EXPORT/Pows/materials.dat";

struct MaterialNames {
    std::vector<std::string> paths;  // Index = Materialindex der PDO-Dreiecke, Pfad wie in der Datei
};

// Ganze Datei mit Längenwort. Fehler, wenn die Nutzdaten kein Vielfaches von 0x104 sind.
Result<MaterialNames> parse_materials(std::span<const uint8_t> file);
Result<MaterialNames> load_materials(const files::FileSystem& fs);

}  // namespace restta::assets
