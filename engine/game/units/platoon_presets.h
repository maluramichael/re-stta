// Neuer Zug aus einer Vorlage wie platoon_new_preset_4af160 (Training) und platoon_new_from_template_4af050 (neue
// Kampagne), als game_data::PlatoonFile zum Schreiben über game_data::write_platoon bzw. save_platoon
// (docs/engine/dateien-formate.md 3.5, docs/engine/objekte-einheiten.md 2.5 bis 2.7, docs/engine/oberflaeche.md 3.2).
//
// Ablauf im Original (Nvidia-Stand, Basis 0x400000):
// - platoon_new_4aedc0: leerer Zug mit Vorgaben (Name "NoName" 0x56d474, LtName "Lt Name" 0x56d46c, PlatoonName
//   "PlatName" 0x56d460, CurrentLevel "c1m2" 0x56d458; alles andere 0, keine Aufrüstungen, UP 0).
// - Je belegtem Platz der Tabelle (preset_table.h): unit_new_4aef70 (ein rand() im Wertefaktor), Platz +0x40, Name per
//   strncpy64_4aef50, Gesicht +0x84, Rang +0x54, unit_slot_assign_4aeec0(Zug, Einheit, 0x7b bei weiblichem Gesicht,
//   sonst 0x7a) mit Vorgaben der Ausrüstung auf Stufe 1, block_5c_copy_scaled_4b04e0(Einheit, 1) (zweites rand()),
//   table_level_reset_4ae7b0 (Ränge 1..Rang aus st_promote.txt, Erfahrung = Schwelle des Rangs).
// - nur 0x4af160: Levelname der Vorlage nach +0xd8, Führer best_slot_le6_4affd0 (LtName = sein Name, Profile = sein
//   Gesicht), PlatoonName "OCS Team" (0x56d4c0), Insignia 9; bei which 1 und 3 Waffen für die Plätze 36..47
//   (row_slot_set_4b1180, Ausrüstungsplatz 0).
// - nur 0x4af050: Zugblock (0x88 Byte) nach +0x50 (LtName, PlatoonName, Insignia, Profile), Level bleibt "c1m2"; Platz
//   36 nimmt Name und Gesicht aus dem Block. Kein Führer, keine Zusatzwaffen.
// - Zufall und Zeit: Je Soldat zwei rand(); in die Datei gehen nur die Werte des zweiten (Wertefaktor 0.96 bis 1.05,
//   rand() % 10), der erste Faktor wird vom zweiten überschrieben. Die Zeit steht nur in der Kopfzeile l2 (ctime beim
//   Schreiben, fn_4afa00). GUID ist die feste Formatkennung 0x55c830, nichts sonst ist zufällig.
#pragma once

#include "core/random.h"
#include "core/result.h"
#include "game/units/attr_table.h"
#include "game/units/loadout.h"
#include "game/units/preset_table.h"
#include "game/units/promote_table.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game_data/locale.h"
#include "game_data/platoon_file.h"
#include "game_data/unit_type_lookup.h"

#include <cstdint>
#include <ctime>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace restta::game::units {

// Vorgaben von platoon_new_4aedc0 (kurze Formatkonstanten wie in game_data/platoon_file.cpp).
inline constexpr std::string_view kNewPlatoonSaveName = "NoName";     // 0x56d474 -> +0x10
inline constexpr std::string_view kNewPlatoonLieutenant = "Lt Name";  // 0x56d46c -> +0x50
inline constexpr std::string_view kNewPlatoonName = "PlatName";       // 0x56d460 -> +0x90
inline constexpr std::string_view kNewPlatoonLevel = "c1m2";          // 0x56d458 -> +0xd8 (auch 0x4af050)

// Kennungen der Diagnostics.
inline constexpr std::string_view kPresetDiagNoText = "preset.no_text";      // Namensquelle ohne Text, Vorgabe genommen
inline constexpr std::string_view kPresetDiagNameCut = "preset.name_cut";    // Text über 63 Zeichen gekürzt
inline constexpr std::string_view kPresetDiagNoLeader = "preset.no_leader";  // Vorlage ohne Soldaten

// Liefert den Text zu einem Tabelleneintrag (Name eines Soldaten, Zugname); nullopt oder leer, wenn unbekannt. Ohne
// Text nimmt der Zug die Vorgabe des Originals (Soldat "Name" 0x56afd4 wie unit_new_4aef70, Zug "PlatName") und meldet
// kPresetDiagNoText (Entscheidung 13.10).
using PresetNameSource = std::function<std::optional<std::string>(const PresetText&)>;

// Texte aus der Locale-Tabelle (PresetText::locale_line); locale muss länger leben als die Quelle.
PresetNameSource locale_name_source(const game_data::LocaleTable& locale);

// Ausrüstungswerte des Typkatalogs für die Regeln in loadout.h: mount_bits -> hardpoints, default_weapon und
// default_weapon2 -> default_weapons, default_tech und default_tech2 -> default_tech. Einträge über kTypeCount
// entfallen.
LoadoutCatalog loadout_catalog(std::span<const TypeEntry> types);

// Was ein neuer Zug braucht. attr und promote aus units/st_db_attr.txt und units/st_promote.txt, catalog aus
// loadout_catalog(type_table()), types der Typkatalog (TypeCatalog) für die Typnamen der Unit-Zeile.
struct PresetContext {
    const AttrTable& attr;
    const PromoteTable& promote;
    const LoadoutCatalog& catalog;
    const game_data::UnitTypeLookup& types;
    PresetNameSource names;
};

// Zugblock von platoon_new_from_template_4af050 (0x88 Byte, nach Zug +0x50 kopiert).
struct PlatoonTemplate {
    std::string lieutenant;    // +0x00 -> +0x50 LtName; zugleich Name des Soldaten auf Platz 36
    std::string platoon_name;  // +0x40 -> +0x90 PlatoonName
    int32_t insignia = 0;      // +0x80 -> +0xd0 Insignia
    int32_t profile = 0;       // +0x84 -> +0xd4 Profile; zugleich Gesicht des Soldaten auf Platz 36
};

// Die Soldaten einer Vorlage, Plätze und Reihenfolge der rand()-Aufrufe wie die Schleife in 0x4af160 bzw. 0x4af050
// (zwei je belegtem Platz, Plätze aufsteigend). template_slot: Platz, dessen Name und Gesicht aus template_block kommen
// (nur 0x4af050, kTemplateLeaderSlot), sonst -1.
// ABWEICHUNG: Namen über 63 Zeichen werden gekürzt (strncpy64_4aef50 schreibt dann kein Nullbyte).
PlatoonSoldiers preset_soldiers(const PresetUnits& units, const PresetContext& ctx, MsvcRand& rng,
                                const PlatoonTemplate* template_block = nullptr, int template_slot = -1,
                                Diagnostics* diag = nullptr);

// Führer wie best_slot_le6_4affd0: der erste belegte Platz, dann jeder spätere mit höherem Rang (mit Vorzeichen), der
// höchstens 6 ist. -1 ohne Soldaten.
// ORIGINAL: Der erste belegte Platz gilt auch mit Rang über 6 (Test in test_platoon_presets.cpp).
int preset_leader_slot(const PlatoonSoldiers& soldiers);

// Neuer Zug wie platoon_new_preset_4af160(which) mit preset = which 0..3 (Index in platoon_presets()). rng: Zufall
// mit gesetzter Saat (das Original zieht aus dem CRT-rand des Spiels). now: Zeit der Kopfzeile l2 (Ortszeit, Sache des
// Aufrufers); sie steht als ctime-Text in PlatoonFile::created, write_platoon(p, p.created) schreibt sie.
// Error: preset außerhalb 0..3.
// ABWEICHUNG: Das Original nimmt which außerhalb 0..3 als Zeiger auf Levelname und Tabelle zugleich (kein Aufrufer
// tut das, Tabelle 0x58bf4c enthält nur 0..3).
// ABWEICHUNG: Ohne belegten Platz bleiben LtName und Profile auf den Vorgaben (Original: Nullzeiger, Absturz); Platz
// ohne Soldaten bei den Zusatzwaffen wird übergangen (Original: Absturz in 0x4b1180).
Result<game_data::PlatoonFile> new_platoon_from_preset(int preset, const PresetContext& ctx, MsvcRand& rng,
                                                       const std::tm& now, Diagnostics* diag = nullptr);

// Neuer Kampagnenzug wie platoon_new_from_template_4af050(block) aus template_units(). Zufall und Zeit wie oben.
// ABWEICHUNG: Texte des Blocks über 63 Zeichen werden gekürzt (Original: feste Puffer zu 0x40 Byte).
game_data::PlatoonFile new_platoon_from_template(const PlatoonTemplate& block, const PresetContext& ctx, MsvcRand& rng,
                                                 const std::tm& now, Diagnostics* diag = nullptr);

}  // namespace restta::game::units
