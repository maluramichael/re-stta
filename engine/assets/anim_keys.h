// Globale Schlüsselpools der Modellanimation: export/pows/tset.dat (Positionen) und qtset.dat (Drehungen mit Zeit).
// Die Spuren der Modelle (assets/pdo.h) speichern je Schlüssel ein gepacktes u32 mit beiden Indizes.
//
// Belege (docs/engine/grafik-assets.md 2.8):
// - Laden beim Start in WinMain: "EXPORT/Pows/tset.dat" über 0x534020, "EXPORT/Pows/qtset.dat" über 0x534060, beide mit
//   file_load_sized_534780 (Längenwort, data/blob.h).
// - Abtasten in anim_track_sample_53f5d0 (0x53f5d0): Drehung = qtset + (packed & 0xffff) * 0x18, Zeit bei +0x10,
//   Kehrwert der Dauer bei +0x14; Position = tset + off * 1.5 mit off = (packed >> 13) & 0x7fff8.
// - Zeitbasis 4800 Ticks je Sekunde: spw_animate_object 0x5422a0 rechnet "mittlere Bilddauer * 4800 (0x55ca0c) *
// Tempo".
//
// Umsetzung: Paket w2-modelle.
#pragma once

#include "core/files.h"
#include "core/math.h"
#include "core/result.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace restta::assets {

inline constexpr int kTicksPerSecond = 4800;
inline constexpr size_t kPosKeyBytes = 12;                           // tset.dat: f32 x, y, z
inline constexpr size_t kRotKeyBytes = 24;                           // qtset.dat: f32 qx, qy, qz, qw, zeit, kehrwert
inline constexpr const char* kPosKeysPath = "EXPORT/Pows/tset.dat";  // Schreibweise wie WinMain
inline constexpr const char* kRotKeysPath = "EXPORT/Pows/qtset.dat";

struct PosKey {
    vec3 p;
};

struct RotKey {
    vec4 q;                  // (x, y, z, w); Reihenfolge belegt durch den Einheitsschlüssel (0, 0, 0, 1) an Satz 0
    float time = 0;          // Ticks (kTicksPerSecond)
    float inv_duration = 0;  // 1 / (Zeit des nächsten Schlüssels der Spur - time), 0 beim letzten (Daten)
};

// Gepackter Schlüssel: untere 16 Bit Drehung, obere 16 Bit Position.
constexpr uint32_t rot_index(uint32_t packed) {
    return packed & 0xffffu;
}
// Gleichwertig zur Rechnung des Originals ((packed >> 13) & 0x7fff8) / 8: 0x7fff8 ist 0xffff << 3, die Maske lässt
// also genau die 16 Bit 16..31 von packed übrig (Test "assets: pos_index wie das Original").
constexpr uint32_t pos_index(uint32_t packed) {
    return packed >> 16;
}
constexpr uint32_t pack_key(uint32_t pos, uint32_t rot) {
    return (pos << 16) | (rot & 0xffffu);
}

struct KeyPools {
    std::vector<PosKey> pos;  // tset.dat
    std::vector<RotKey> rot;  // qtset.dat
};

// Ganze Datei mit Längenwort. Fehler, wenn die Nutzdaten kein Vielfaches der Satzgröße sind.
Result<std::vector<PosKey>> parse_pos_keys(std::span<const uint8_t> file);
Result<std::vector<RotKey>> parse_rot_keys(std::span<const uint8_t> file);

// Beide Pools über die Dateischicht (kPosKeysPath, kRotKeysPath).
Result<KeyPools> load_key_pools(const files::FileSystem& fs);

}  // namespace restta::assets
