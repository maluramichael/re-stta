// Spieloptionen als 0x3c-Byte-Blob (Registry-Wert "Options" des Originals) lesen und schreiben.
//
// Aufbau (options_defaults 0x402f10, options_read 0x402f90, Tabellen in docs/engine/dateien-formate.md 2.11):
//   +0x00 GUID (16 Byte, Kennung), +0x10 .. +0x24 sechs int32, +0x28 .. +0x34 vier float, +0x38 uint32.
// Kennung: options_read vergleicht per uuid_equal 0x403a00 (UuidCompare == 0) gegen die GUID bei 0x55c2f8; passt sie
// nicht, gelten die Standardwerte (options_defaults). UuidCompare ist 0 genau bei gleichen 16 Byte, darum genügt hier
// der Bytevergleich.
// Die Diagnose bei falscher Kennung schreibt der Aufrufer (config::options_or_defaults in config/legacy_registry.h),
// weil from_blob keine Diagnostics bekommt (Schnittstelle eingefroren).
#include "config/options.h"

#include "core/binary.h"

#include <bit>
#include <cstring>

namespace restta::config {

namespace {

// {EAA64F58-035E-4EFA-824B-908DA8B8D911} in der Speicherform von GUID (Data1..3 little endian), Bytes bei 0x55c2f8
// (Nvidia-Stand; Datentest in tests/config/test_options.cpp gegen die Exe).
constexpr std::array<uint8_t, 16> kOptionsGuid = {0x58, 0x4f, 0xa6, 0xea, 0x5e, 0x03, 0xfa, 0x4e,
                                                  0x82, 0x4b, 0x90, 0x8d, 0xa8, 0xb8, 0xd9, 0x11};

int32_t get_i32(const uint8_t* p) {
    return static_cast<int32_t>(load_le32(p));
}
float get_f32(const uint8_t* p) {
    return std::bit_cast<float>(load_le32(p));
}
void put_i32(uint8_t* p, int32_t v) {
    store_le32(p, static_cast<uint32_t>(v));
}
void put_f32(uint8_t* p, float v) {
    store_le32(p, std::bit_cast<uint32_t>(v));
}

}  // namespace

std::optional<GameOptions> GameOptions::from_blob(std::span<const uint8_t, kOptionsBlobSize> blob) {
    if (std::memcmp(blob.data(), kOptionsGuid.data(), kOptionsGuid.size()) != 0) return std::nullopt;
    const uint8_t* p = blob.data();
    GameOptions o;
    o.detail_10 = get_i32(p + 0x10);
    o.unknown_14 = get_i32(p + 0x14);
    o.level_18 = get_i32(p + 0x18);
    o.flag_1c = get_i32(p + 0x1c);
    o.sound_quality = get_i32(p + 0x20);
    o.hardware_sound = get_i32(p + 0x24);
    o.value_28 = get_f32(p + 0x28);
    o.volume_effects = get_f32(p + 0x2c);
    o.volume_music = get_f32(p + 0x30);
    o.volume_speech = get_f32(p + 0x34);
    o.unknown_38 = load_le32(p + 0x38);
    return o;
}

std::array<uint8_t, kOptionsBlobSize> GameOptions::to_blob() const {
    std::array<uint8_t, kOptionsBlobSize> b{};
    std::memcpy(b.data(), kOptionsGuid.data(), kOptionsGuid.size());
    uint8_t* p = b.data();
    put_i32(p + 0x10, detail_10);
    put_i32(p + 0x14, unknown_14);
    put_i32(p + 0x18, level_18);
    put_i32(p + 0x1c, flag_1c);
    put_i32(p + 0x20, sound_quality);
    put_i32(p + 0x24, hardware_sound);
    put_f32(p + 0x28, value_28);
    put_f32(p + 0x2c, volume_effects);
    put_f32(p + 0x30, volume_music);
    put_f32(p + 0x34, volume_speech);
    store_le32(p + 0x38, unknown_38);  // options_defaults lässt +0x38 stehen; hier bleibt der gelesene Wert
    return b;
}

}  // namespace restta::config
