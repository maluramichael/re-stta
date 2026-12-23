// Dateinamen der Modelle aus dem Typkatalog (docs/engine/objekte-einheiten.md 2.6, Arbeitspaket E9).
//
// Das Original baut Modellpfade an zwei Stellen aus dem Typkatalog 0x58e9f0 (game/units/type_catalog.h):
// - pow_path_by_unit_type_49b850(typ, b, c): sprintf "%s/%s%s%s.pow" (0x56b980) mit Ordner "Export/POWs" (0x56b974),
//   Modellkürzel (Katalog +0x08), b, c; Puffer 0x5b4520. Trooper, Anzüge, Zivilisten: "<kürzel><geschlecht><endung>".
// - pow_path_numbered_49b7f0(typ, bits, c, d): sprintf "%s/%s_%s%d%s%S.pow" (0x56b960) mit Ordner, Tragepunktname
//   (bit_table_entry_49b7d0), Modellkürzel, Ausbaustufe + 1 (Attributsatz +0x18, Spalte RANK), c, d; Puffer 0x5b441c.
//   Waffen: "h<n>_<kürzel><stufe><h|m>[L|R]".
// Geladen wird über file_load_dispatch_wrapper_545d20 bzw. 0x545ca0 mit Anzeige, also immer
// spw_object_file_load_5344a0: das zerlegt den Pfad (_splitpath) und setzt ihn mit der Endung "pdo" (0x5aca0c) neu
// zusammen (_makepath). Auf der Platte heißen die Modelle darum "export/pows/<name>.pdo" (model_file_path).
//
// Welche Teile das Original für welchen Typ nimmt, steht in seinen Nutzern; die Funktionen unten bilden die belegten
// Nutzer nach: Ausrüstungsbildschirm (unit_hires_view_setup_523f00), Waffenmodell im Einsatz
// (unit_weapon_model_load_42d7d0) und die Animationsmodelle der Klassenfunktionen (anims_rule). Bugs, Kulisse und
// Fahrzeuge haben kein Modellkürzel; ihre Modelle stehen als feste Pfade in ihrem Klassencode.
#pragma once

#include "game/units/type_catalog.h"
#include "game/units/unit_types.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::game::units {

// Teile der Pfade (Nvidia-Stand, Basis 0x400000).
inline constexpr std::string_view kModelDir = "Export/POWs";           // 0x56b974
inline constexpr std::string_view kModelExt = "pdo";                   // 0x5aca0c, Endung auf der Platte
inline constexpr std::string_view kSexMale = "ma";                     // 0x561118
inline constexpr std::string_view kSexFemale = "fe";                   // 0x56111c
inline constexpr std::string_view kNoPart;                             // 0x5b188c (leere Zeichenkette in .data)
inline constexpr std::string_view kSuffixSetup = "hsetup";             // 0x58b46c, Ausrüstungsbildschirm
inline constexpr std::string_view kSuffixAnims = "manims";             // 0x561120
inline constexpr std::string_view kSuffixAnimsShort = "anims";         // 0x5612d4 (Fähnrich, Zombies)
inline constexpr std::string_view kSuffixEngineerAnims = "eermanims";  // 0x5611a8 ("tengin" + "eermanims")
inline constexpr std::string_view kWeaponHires = "h";                  // 0x563c74, Ausrüstungsbildschirm
inline constexpr std::string_view kWeaponMission = "m";                // 0x563450, Einsatz
inline constexpr std::string_view kHandLeft = "L";                     // 0x563448
inline constexpr std::string_view kHandRight = "R";                    // 0x56344c

// Gemeinsame Tragepunktbits zweier Katalogeinträge (unit_type_flags_and_49b780: +0x0c & +0x0c).
constexpr uint32_t common_mount_bits(const TypeEntry& a, const TypeEntry& b) {
    return a.mount_bits & b.mount_bits;
}

// Name des Tragepunkts zum höchsten gesetzten Bit (bit_table_entry_49b7d0, Zeigertabelle 0x56b61c: "h1" 0x56125c,
// "h2" 0x56558c, "h3" 0x5653a0, "h4" 0x56539c). Leer für 0 und für Bits über 3.
// ABWEICHUNG: Das Original liest bei 0 das Wort vor der Tabelle (0x56b618 = 1) und bei höheren Bits dahinter und nimmt
// den Wert als Zeiger; sprintf stürzt dann ab.
std::string_view hardpoint_name(uint32_t bits);

// "Export/POWs/<model><sex><suffix>.pow" wie pow_path_by_unit_type_49b850.
std::string unit_model_path(std::string_view model, std::string_view sex, std::string_view suffix);

// "Export/POWs/<hardpoint_name(bits)>_<model><rank + 1><kind><hand>.pow" wie pow_path_numbered_49b7f0. rank ist die
// Ausbaustufe der Waffe (Attributsatz +0x18, AttrRecord::rank). Leer, wenn hardpoint_name(bits) leer ist (ABWEICHUNG
// siehe dort).
// Hinweis: Das Format liest hand mit %S (breite Zeichen), bekommt aber schmale Texte; die Bytes "L\0\0\0", "R\0\0\0"
// und die leere Zeichenkette 0x5b188c (gefolgt von Nullbytes) ergeben so "L", "R" und "". Hier wird hand schmal
// angehängt, das Ergebnis ist dasselbe.
struct WeaponModelPart {
    std::string_view kind;  // kWeaponHires oder kWeaponMission
    std::string_view hand;  // kHandLeft, kHandRight oder kNoPart
};
std::string weapon_model_path(std::string_view model, uint32_t bits, int32_t rank, WeaponModelPart part);

// Pfad, den spw_object_file_load_5344a0 öffnet: Endung (ab dem letzten '.' im Dateinamen) durch ".pdo" ersetzt, ohne
// Endung angehängt. Ordner und Schreibung bleiben; die Dateischicht sucht ohne Groß-/Kleinschreibung.
std::string model_file_path(std::string_view pow_path);

// Dateiname ohne Ordner und Endung (_splitpath in 0x5344a0); unter diesem Namen hält das Original ein geladenes Modell
// (spw_find_type_by_name_5456e0), jedes wird also nur einmal geladen.
std::string_view model_key(std::string_view pow_path);

// Ausrüstungsbildschirm unit_hires_view_setup_523f00: Modell des wirksamen Typs mit Geschlecht aus Flag 2 der
// Attributzeile (female) und "hsetup". Leer, wenn der Typ kein Modellkürzel hat (das Original lädt dann nichts).
std::string setup_model_path(const TypeEntry& unit, bool female);

// Ausrüstungsbildschirm unit_hires_view_setup_523f00: Modelle der ersten Waffe (Soldat +0x88) mit kWeaponHires. Sind
// die gemeinsamen Bits genau 8, zwei Modelle (links "L", rechts "R"), sonst eins ohne Hand. Leer, wenn die Typen keine
// gemeinsamen Bits haben (das Original meldet "Unit [%s] is unable to hold weap..." 0x58b434 und lädt nichts).
std::vector<std::string> setup_weapon_paths(const TypeEntry& unit, const TypeEntry& weapon, int32_t weapon_rank);

// Art der Waffe im Einsatz (Objekt +0x3c in unit_weapon_model_load_42d7d0).
enum class WeaponHand : int32_t { Single = 0, Left = 1, Right = 2 };

// Einsatz unit_weapon_model_load_42d7d0 mit kWeaponMission: Left/Right nehmen die Bits 8 und "L" bzw. "R", sonst die
// gemeinsamen Bits von Träger und Waffe ohne Hand. Leer, wenn diese Bits 0 sind. Für gemeinsame Bits genau 8 gibt es in
// der Installation nur die Namen mit "L" und "R" (h4_*mL, h4_*mR); solche Waffen kommen im Einsatz vermutet immer als
// Paar mit Art 1 und 2 (Single ergäbe einen Namen ohne Datei).
// ABWEICHUNG: Das Original zeigt dann "Unit/Weapon Combination Error" (0x563454) und baut den Pfad trotzdem (Absturz,
// siehe hardpoint_name).
std::string mission_weapon_path(const TypeEntry& holder, const TypeEntry& weapon, int32_t weapon_rank, WeaponHand hand);

// Geschlechtsteil eines Animationsmodells.
enum class SexPart : uint8_t {
    None,   // kNoPart
    Male,   // immer kSexMale
    BySex,  // kSexFemale bei Flag 2 der Attributzeile von model_type, sonst kSexMale
};

struct AnimsRule {
    TypeId model_type = kNoType;  // Typ, dessen Modellkürzel genommen wird
    SexPart sex = SexPart::None;
    std::string_view suffix;
};

// Animationsmodell, das die Klassenfunktion des Typs beim Anlegen lädt (pow_path_by_unit_type_49b850), nach
// Klassenkennung (Katalog +0x04) und Typ. nullopt für Klassen ohne Modell aus dem Katalog. Belege je Klasse in
// model_names.cpp. Die Klassenfunktionen geben 0x545ca0 einen zweiten, festen Pfad mit; mit Anzeige wird er nie
// gelesen (0x545ca0 geht dann sofort zu 0x5344a0), darum fehlt er hier.
std::optional<AnimsRule> anims_rule(TypeId type, int32_t class_id);

// Pfad zur Regel: Modellkürzel von table[rule.model_type]; female ist Flag 2 der Attributzeile von rule.model_type
// (nur für SexPart::BySex). Leer, wenn model_type außerhalb der Tabelle liegt.
std::string anims_model_path(const AnimsRule& rule, std::span<const TypeEntry> table, bool female);

}  // namespace restta::game::units
