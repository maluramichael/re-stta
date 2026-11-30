// Spieloptionen: Inhalt des Registry-Werts "Options" des Originals (0x3c Byte), mit Namen.
// Belege: options_defaults 0x402f10, options_read 0x402f90, options_get 0x402fd0, options_apply 0x402fe0,
// uuid_equal 0x403a00 gegen die Kennung bei 0x55c2f8; Tabellen in docs/engine/start-schleife.md 2.5 und
// docs/engine/dateien-formate.md 2.11.
//
// Nutzer: Ton (Qualität, Hardware, Lautstärken), Renderer und Grafik-Assets (Detailstufe +0x10, Auswertung 0x4edb00),
// Effekte (+0x18), Oberfläche (Optionsmenü). Gespeichert wird in der eigenen Einstellungsdatei (config/settings.h,
// Welle 3); das Blob-Format bleibt für das Einlesen alter Registry-Werte.
//
// Feldnamen mit Offset im Namen sind ungeklärt. +0x18 deuten zwei Spezifikationen verschieden (Partikel-Detail laut
// start-schleife.md über emitter_mgr_on_message_4fc750, Ton-Entfernungsstufe laut dateien-formate.md); der Name
// bleibt neutral, bis ein Paket es belegt.
//
// Umsetzung von from_blob/to_blob: Paket w3-config. Öffentliche Schnittstelle eingefroren.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace restta::config {

inline constexpr size_t kOptionsBlobSize = 0x3c;

struct GameOptions {
    int32_t detail_10 = 2;         // +0x10, Detailstufe (vermutet, grafik-assets.md 3.4), Auswertung 0x4edb00
    int32_t unknown_14 = 1;        // +0x14
    int32_t level_18 = 2;          // +0x18, Stufe 0/1/2 -> Faktor 0.3/0.6/1.0 (Nutzer strittig, siehe oben)
    int32_t flag_1c = 2;           // +0x1c, != 0 setzt Global 0x56078c
    int32_t sound_quality = 1;     // +0x20, 0 = 22000 Hz, 2 = 48000 Hz, sonst 44100 Hz (sound_init_4f3ab0)
    int32_t hardware_sound = 1;    // +0x24, 0 = nur Software-Ton
    float value_28 = 1.0f;         // +0x28, nach 0x5b92ac (Ton, offen)
    float volume_effects = 1.0f;   // +0x2c, Zuordnung vermutet
    float volume_music = 0.3f;     // +0x30, Zuordnung vermutet
    float volume_speech = 0.8f;    // +0x34, Zuordnung vermutet
    uint32_t unknown_38 = 0;       // +0x38, von options_defaults nicht gesetzt

    // Liest das Blob; nullopt, wenn die Kennung (GUID bei +0x00) nicht passt. Dann gelten die Standardwerte.
    static std::optional<GameOptions> from_blob(std::span<const uint8_t, kOptionsBlobSize> blob);
    std::array<uint8_t, kOptionsBlobSize> to_blob() const;
};

}  // namespace restta::config
