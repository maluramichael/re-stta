// Exe-Tabellen der Zugvorlagen und der Gesichter (architektur.md 15, Entscheidung 13.1; docs/engine/
// objekte-einheiten.md 2.5, docs/engine/ton-video.md 2.6, docs/engine/oberflaeche.md 3.2).
//
// Quelle: StarshipTroopers.exe, Nvidia-Stand (Basis 0x400000). Aufbau, Zahl der Einträge und Leser stehen im Kopf von
// preset_table.cpp; jede Zeile prüft tests/game/test_preset_table.cpp gegen die Exe der Installation.
//
// Namen der Soldaten und der Zugname "OCS Team" (0x56d4c0) sind Texte, die der Spieler liest. Außer "Johnny"
// (LocaleData line471) steht keiner davon in einer Datei der Installation, nur in der Exe. Die Tabellen tragen darum
// statt des Texts die Quellenadresse und die Locale-Zeile (PresetText); den Text liefert der Aufrufer
// (game/units/platoon_presets.h, PresetNameSource; aus der Namensdatei der Installation, NameFile). Entscheidung 13.10.
#pragma once

#include "game/units/unit_types.h"
#include "game_data/platoon_layout.h"

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

namespace restta::game::units {

// Ein Text der Tabellen: Adresse der Zeichenkette in der Exe (Zeiger im Tabelleneintrag) und Zeile von
// Locale/LocaleData.<sprache> mit demselben Text, -1 ohne solche Zeile. source 0 heißt "kein Text" (Nullzeiger).
struct PresetText {
    uint32_t source = 0;
    int locale_line = -1;

    bool empty() const { return source == 0; }
    bool operator==(const PresetText&) const = default;
};

// Ein Platz einer Vorlage (12 Byte, Leser platoon_new_preset_4af160 bzw. platoon_new_from_template_4af050).
struct PresetUnit {
    PresetText name;   // +0x00 char*: Name des Soldaten (Soldat +0x00); Nullzeiger = Platz bleibt leer
    int32_t rank = 0;  // +0x04 -> Soldat +0x54
    int32_t face = 0;  // +0x08 -> Soldat +0x84, Index in face_table()

    bool used() const { return !name.empty(); }
};

inline constexpr int kPresetSlots = game_data::kPlatoonUnitSlots;  // 0x39, Schleife in 0x4af160 und 0x4af050
using PresetUnits = std::array<PresetUnit, kPresetSlots>;

inline constexpr int kPresetCount = 4;  // which 0..3, Sprungtabelle 0x4af398

// Eine Vorlage von platoon_new_preset_4af160.
struct PlatoonPreset {
    uint32_t address = 0;        // Einheitentabelle in der Exe (57 x 12 Byte)
    std::string_view level;      // CurrentLevel des Zugs (interner Levelname, Ordner unter missions/)
    uint32_t level_source = 0;   // Zeiger, aus dem 0x4af160 den Levelnamen lädt (+0x04 eines Eintrags der
                                 // Leveltabelle 0x596478)
    bool extra_weapons = false;  // which 1 und 3: Waffen für die Plätze 36..47 (preset_extra_weapons())
    PresetUnits units{};
};

// Die vier Vorlagen, Index = which (Training: TR_1..TR_4 wählen 0, 3, 1, 2 über 0x58bf4c, oberflaeche.md 3.2).
std::span<const PlatoonPreset> platoon_presets();

// Vorlage eines neuen Kampagnenzugs (platoon_new_from_template_4af050, Tabelle 0x592db0, 57 x 12 Byte). Platz
// kTemplateLeaderSlot (Eintrag 0x592f60) bekommt Name und Gesicht aus dem Zugblock, nur der Rang kommt von hier.
const PresetUnits& template_units();
inline constexpr uint32_t kTemplateUnitsAddress = 0x592db0;
inline constexpr int kTemplateLeaderSlot = game_data::kLieutenantSlot;  // (0x592f60 - 0x592db0) / 12

// Text des Zugnamens, den 0x4af160 nach +0x90 kopiert ("OCS Team", nicht in LocaleData).
inline constexpr PresetText kPresetPlatoonName{0x56d4c0, -1};
// Insignie aller Vorlagenzüge (0x4af160: mov [pl+0xd0], 9 bei 0x4af298).
inline constexpr int32_t kPresetInsignia = 9;

// Zusätzliche Waffe bei which 1 und 3: row_slot_set_4b1180(Platz, Zeile, 0) mit den Attributzeilen 0x73c8, 0x65c4,
// 0x6798 (geteilt durch die Zeilengröße 0x9c: Typen 190, 167, 170), immer in Ausrüstungsplatz 0.
struct PresetWeapon {
    int slot = 0;           // Platz im Zug
    TypeId item = kNoType;  // Typ der Waffe
};
std::span<const PresetWeapon> preset_extra_weapons();

// Eintrag der Gesichtertabelle 0x592488 (20 Byte, table_592488_entry 0x4b0040 = 0x592488 + i * 20).
struct FaceEntry {
    int32_t index = 0;          // +0x00, gleich dem Index
    int32_t female = 0;         // +0x04: 1 = weiblich (table_592488_field4_of_84_4aeab0, 0x4af160)
    std::string_view icon;      // +0x08: Porträt (Pfad), leer = Zeiger auf die leere Zeichenkette 0x5b188c
    std::string_view icon_lit;  // +0x0c: Porträt hervorgehoben (Pfad)
    int32_t voice_group = 0;    // +0x10: Sprachgruppe (sound_table_592498_each_4f4810, ton-video.md 2.6)
};
inline constexpr int kFaceCount = 117;
inline constexpr uint32_t kFaceTableAddress = 0x592488;
std::span<const FaceEntry> face_table();

// Feld +4 == 1 des Gesichts face.
// ABWEICHUNG: außerhalb 0..116 false (das Original liest ohne Grenzprüfung hinter die Tabelle).
bool face_is_female(int face);
inline Sex sex_of_face(int face) {
    return sex_from(face_is_female(face));
}

// Porträt (renderer_view_reset_4aebb0, 0x4aebb0)
// Kantenlänge, mit der das Original ein Porträt zeichnet (Block 0x5b79c8: +0x14 und +0x18 = 0x40, UV 0 bis 1).
inline constexpr int kPortraitSize = 64;
// Spielpfad des Porträts: +0x0c (hervorgehoben) bei lit, sonst +0x08. Leer bei den Einträgen ohne Bild.
// ABWEICHUNG: außerhalb 0..116 leer wie face_is_female.
std::string_view face_image(int face, bool lit);
// Welche der beiden Fassungen ein Soldat zeigt (entry_kind_check_4aeca0, 0x4aeca0, über die Grundtypen +0x48 bis
// +0x50): mit Spezialist nur bei den Typen 116, 117, 124 und 125 die hervorgehobene, ohne Spezialist genau dann, wenn
// er einen Anzug trägt. Aufrufer: Soldatenblatt 0x524e90 und Nachbesprechung 0x51f080; der Bildschirm des neuen Zugs
// 0x526d40 nimmt immer die normale.
bool face_lit(TypeId suit, TypeId specialist);

}  // namespace restta::game::units
