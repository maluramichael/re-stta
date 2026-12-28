// Ausrüstungsregeln: Tragfähigkeit, Prüfung, Eintragen, Vorgaben, Typzuweisung, Aufrüstungen
// (docs/engine/objekte-einheiten.md 3.3, 3.4; Tabellen in loadout_table.h).
#pragma once

#include "game/units/attr_table.h"
#include "game/units/loadout_table.h"
#include "game/units/soldier.h"
#include "game/units/unit_types.h"

#include <array>
#include <cstdint>
#include <set>

namespace restta::game::units {

// Kampfgeschirr: steht dieser Typ in einem der vier Ausrüstungsplätze, gilt die Zeile Harness. Im Original vergleicht
// table_row_for_object_4b0ff0 mit Feld +0 der Attributzeile 203 (global_5b7b3c + 0x7bb4 = 203 * 0x9c), das ist die
// Kennung 203, wenn st_db_attr.txt die Zeile enthält.
inline constexpr TypeId kHarnessType = 203;

// Was der Typkatalog 0x58e9f0 für die Ausrüstung liefert. Der Katalog kommt erst in Welle 4 als Exe-Tabelle; bis
// dahin füllt der Aufrufer diese Struktur (Tests mit erfundenen Typen).
struct LoadoutType {
    uint32_t hardpoints = 0;                                  // Katalog +0x0c: Tragepunktbits 0..3
    std::array<TypeId, 2> default_weapons{kNoType, kNoType};  // Katalog +0x10, +0x14
    std::array<TypeId, 2> default_tech{kNoType, kNoType};     // Katalog +0x18, +0x1c
};

struct LoadoutCatalog {
    std::array<LoadoutType, kTypeCount> types{};

    // Eintrag des Typs; außerhalb 0..213 ein leerer Eintrag.
    const LoadoutType& operator[](TypeId t) const;
    // Gemeinsame Tragepunktbits zweier Typen (unit_type_flags_and_49b780).
    uint32_t common_hardpoints(TypeId a, TypeId b) const { return (*this)[a].hardpoints & (*this)[b].hardpoints; }
};

// Schalter table_58cd38_get4(3) des Originals (Bedeutung des Schalters offen, vermutet ein Schummel- oder
// Testschalter). row_check_4b1050 behandelt jeden Wert ungleich 0 als "Stufe egal", table_entry_match_4b1830 nur
// den Wert 1 als "Aufrüstung frei".
struct LoadoutRules {
    int32_t switch_3 = 0;
};

// Alles, was die Regeln lesen.
struct LoadoutContext {
    const AttrTable& attr;
    const LoadoutCatalog& catalog;
    LoadoutRules rules{};
};

// Aufrüstungen des Platoons: UP=%d (pl+0x158) und die Merker [UPGRADES] (pl+0x248, 214 int, gesetzt = 1).
struct PlatoonUpgrades {
    int32_t points = 0;
    std::array<bool, kTypeCount> unlocked{};
    std::set<TypeId> locked;  // types and devices held back by a research of a mod (game/research.h)
};

// Ergebnis von row_check_4b1050.
enum class EquipCheck : int { NotApplicable = -1, Ok = 0, LevelTooLow = 1, TooMany = 2 };

// Höchstes gesetztes Bit (0x49b7b0), -1 für 0.
int highest_bit(uint32_t v);

// Zeile der Tragfähigkeit für den Soldaten (table_row_for_object_4b0ff0): Spezialist -> Specialist; Anzug -> SuitClass0
// + Class der Attributzeile des Anzugs; sonst Harness, wenn Typ 203 in einem Ausrüstungsplatz steht, sonst Plain.
// ABWEICHUNG: Class außerhalb 0..3 ergibt nullptr (das Original liest 0x56d2b8 + Class * 24 auch außerhalb der Tabelle;
// Class 3 trifft dort genau die Zeile Specialist und bleibt darum erlaubt).
const CarryRow* carry_row_for(const Soldier& s, const LoadoutContext& ctx);

// Prüfung (row_check_4b1050) für den Gegenstand item:
// -1, wenn (Flags & 9) != 9, wenn der Gegenstand Flag 0x10 hat und der Soldat kein Spezialist ist, wenn wirksamer Typ
// und Gegenstand keine gemeinsamen Tragepunktbits haben oder die Zeile für das höchste gemeinsame Bit 0 Plätze hat;
// 2, wenn diese Plätze die Höchstzahl [0] übersteigen; sonst 0, außer der Schalter ist 0 und die Stufe des Soldaten
// liegt unter Grade Needed (dann 1). ABWEICHUNG: Ein gemeinsames Bit über 4 (Zeile hätte keinen Eintrag) ergibt -1; das
// Original liest in die nächste Zeile. Im Katalog des Originals kommen nur die Bits 0..3 vor.
EquipCheck check_item(const Soldier& s, TypeId item, const LoadoutContext& ctx);

// Eintragen (row_slot_set_4b1180), nur bei Prüfung 0: Zeilenwert 1 setzt Platz slot (vorher beide Waffenplätze leeren,
// wenn die bisherige Waffe 0 mehr als einen Platz belegt, 0x4b1100/0x4b1160); Zeilenwert 2 setzt Waffe 0 und Waffe 1
// gleich oder -1 je nach Zeile [5]; sonst Meldung "Too many slots" (0x56dcb8, Code "0x56dcb8" in diag).
// Rückgabe: true, wenn etwas eingetragen wurde (das Original liefert 1 für "nichts" und Zeilenwert 1, 0 für Zeilenwert
// 2). ABWEICHUNG: slot außerhalb 0..3 trägt nichts ein (das Original schreibt hinter den Satz).
struct ItemSlot {
    TypeId item = kNoType;
    int slot = 0;
};
bool equip_item(Soldier& s, ItemSlot put, const LoadoutContext& ctx, Diagnostics* diag = nullptr);

// Vorgaben aus dem Katalog des wirksamen Typs (unit_apply_type_rows_and_fields_4b04c0 = 0x4b0420 + 0x4b0490):
// beide Waffenplätze leeren, Vorgabewaffe 0 eintragen; ist Vorgabewaffe 1 gesetzt, wird ebenfalls Vorgabewaffe 0 in
// Platz 1 eingetragen; Technikplätze = Vorgabetechnik.
// ORIGINAL: Waffe 1 kommt aus Katalog +0x10 statt +0x14 (Fehler des Originals, im Katalog ist +0x14 überall -1,
// darum ohne Wirkung; Spielregel bleibt, Test in test_loadout.cpp).
void apply_defaults(Soldier& s, const LoadoutContext& ctx);

// Typ zuweisen (unit_slot_assign_4aeec0): Flag 0x10 -> Spezialist; sonst Spezialist -1 und Flag 0x4 -> Anzug, sonst
// Anzug -1 und Grundtyp. Fehlt danach der Grundtyp: 123 bei weiblichem Gesicht, sonst 122. Dann Vorgaben und
// revalidate_equipment mit platoon. Rückgabe: wirksamer Typ vor der Zuweisung.
// sex: Feld +4 des Gesichts in der Tabelle 0x592488 (sex_of_face).
struct TypeChange {
    TypeId type = kNoType;
    Sex sex = Sex::Male;
    const PlatoonUpgrades* platoon = nullptr;
};
TypeId assign_type(Soldier& s, const TypeChange& change, const LoadoutContext& ctx);

// Ausrüstung nach Aufrüstungen prüfen (slots88_revalidate_4b1560): Flags des Soldaten löschen; war er tot ohne Flag 8,
// false (der Aufrufer gibt ihn frei). Mit Platoon: jeder Platz mit einem Grundtyp, dessen Aufrüstung freigeschaltet
// ist, bekommt den aufgerüsteten Typ (Plätze 0, 1 über equip_item, 2, 3 direkt). Sonst true.
bool revalidate_equipment(Soldier& s, const PlatoonUpgrades* platoon, const LoadoutContext& ctx);

// Merker der Aufrüstung zu t (value_248_by_entry_4b1750): ist t ein aufgerüsteter Typ, der Merker seines Grundtyps,
// sonst der Merker von t.
// ABWEICHUNG: Steht t in keiner Aufrüstung, gilt der Merker von t (das Original liest dann über einen Nullzeiger).
bool upgrade_unlocked(const PlatoonUpgrades& p, TypeId t);

// Ist t die gerade gültige Fassung (entry_56d318_matches_4b17e0)? Aufrüstung freigeschaltet: nur der aufgerüstete Typ,
// sonst nur der Grundtyp. Typen ohne Aufrüstung: false.
bool is_current_variant(const PlatoonUpgrades& p, TypeId t);

// Darf die Aufrüstung des Grundtyps base gekauft werden (table_entry_match_4b1830)? Schalter == 1, oder ein Eintrag
// mit diesem Grundtyp kostet höchstens p.points.
bool upgrade_affordable(const PlatoonUpgrades& p, TypeId base, const LoadoutRules& rules);

}  // namespace restta::game::units
