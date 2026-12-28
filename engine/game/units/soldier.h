// Soldat des Platoons (Satz 0xbc Byte im Original, unit_new_4aef70) und seine Zeile im Spielstand
// (docs/engine/objekte-einheiten.md 2.5, 3.2, 3.3; docs/engine/dateien-formate.md 2.7).
//
// Die .plt samt Unit-Zeile liest und schreibt nur game_data/platoon_file.h (29 Felder roh in game_data::SavedUnit, %f
// über game_data::format_crt_f6). Hier steht die Bedeutung der Felder: soldier_from_saved (was fn_4af440 nach dem
// sscanf mit dem Satz macht) und to_saved bzw. save_slot und soldiers_to_platoon (was fn_4afa00 vor dem fprintf tut).
#pragma once

#include "core/random.h"
#include "core/result.h"
#include "game/units/attr_table.h"
#include "game/units/career.h"
#include "game/units/equipment_rules.h"
#include "game/units/promote_table.h"
#include "game/units/unit_types.h"
#include "game_data/platoon_file.h"
#include "game_data/platoon_layout.h"
#include "game_data/unit_type_lookup.h"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::game::units {

struct LoadoutCatalog;  // loadout.h

// Die sieben Werte des Soldaten in der Reihenfolge des Blocks +0x5c (copy_fields_38_to_block_4b1430) und der
// Spielstandzeile (Felder 3..9). Gleich der Spaltenfolge von st_promote.txt (PromoteColumn).
enum class SoldierStat : int { Str, Acc, Range, Hp, Spd, Psi, Arm };
inline constexpr int kSoldierStatCount = 7;
using SoldierStats = std::array<float, kSoldierStatCount>;

// Flags +0x44 (objekte-einheiten.md 2.5; slots88_revalidate_4b1560, fn_4afa00).
enum SoldierFlag : uint32_t {
    kSoldierDead = 0x2,      // tot; ohne kSoldierFlag8 verwirft slots88_revalidate_4b1560 den Soldaten
    kSoldierNotSaved = 0x4,  // der Platz wird als "Unit%d=" (leer) geschrieben (fn_4afa00)
    kSoldierFlag8 = 0x8,     // vom Medevac geholt (game/medevac.h): bleibt trotz kSoldierDead im Platoon (0x4b1560)
};
// Maske des Schreibers (u+0x44 &= 0x21a) steht als game_data::kSavedFlagsMask in platoon_file.h.
static_assert(kSoldierNotSaved == game_data::kFlagNotSaved);

inline constexpr TypeId kDefaultSoldierType = 122;     // 0x7a, Grundtyp in unit_new_4aef70 (Katalog: MI, männlich)
inline constexpr TypeId kDefaultSoldierTypeFem = 123;  // 0x7b, Grundtyp weiblich (unit_slot_assign_4aeec0)
inline constexpr TypeId kReserveBaseType = 116;        // 0x74, Grundtyp der Plätze 54..56 ohne Grundtyp (fn_4afa00)
inline constexpr int kDefaultFace = 22;                // 0x16, unit_new_4aef70
inline constexpr int kSoldierNameMax = 63;             // Puffer +0x00 mit 64 Byte (strncpy64_4aef50)
inline constexpr std::string_view kDefaultSoldierName = "Name";  // 0x56afd4, unit_new_4aef70
inline constexpr int kAwardCount = 8;
inline constexpr int kEquipmentSlots = 4;

// Ausrüstungsplätze +0x88..+0x94 (row_slot_set_4b1180 schreibt +0x88 + Index * 4).
enum EquipmentSlot : int { kWeapon0 = 0, kWeapon1 = 1, kTech0 = 2, kTech1 = 3 };

// Satz 0xbc Byte als benannte Felder. Kommentar: Offset im Original und Beleg.
struct Soldier {
    std::string name{kDefaultSoldierName};  // +0x00, höchstens 63 Zeichen
    int32_t slot = 0;                       // +0x40: Platz im Platoon (fn_4af440 setzt den Schleifenindex vor sscanf)
    uint32_t flags = 0;                     // +0x44: SoldierFlag
    TypeId base = kDefaultSoldierType;      // +0x48: Grundtyp ("nonsuit", Meldung 0x56d644)
    TypeId suit = kNoType;                  // +0x4c: Anzug
    TypeId specialist = kNoType;            // +0x50: Spezialist
    int32_t rank = 0;                       // +0x54: Rang 0..8
    int32_t level = 1;                      // +0x58: Stufe 1..50 (im Original Zeiger auf den Eintrag der
                                            //        Stufentabelle 0x56ccb8; row_check_4b1050 liest dessen +0)
    SoldierStats stats{};                   // +0x5c..+0x74: STR, ACC, RANGE, HP, SPD, PSI, ARM
    int32_t kills = 0;                      // +0x78: Zähler, vermutet Abschüsse (Auszeichnung ab 21)
    int32_t experience = 0;                 // +0x7c
    int32_t missions = 0;                   // +0x80: Zahl der Einsätze
    int32_t face = kDefaultFace;            // +0x84: Index in die Gesichtertabelle 0x592488 (+4 = weiblich)
    std::array<TypeId, kEquipmentSlots> equipment{kNoType, kNoType, kNoType, kNoType};  // +0x88..+0x94
    std::array<int32_t, kAwardCount> awards{};  // +0x98..+0xb4: Auszeichnungen und Merker (objekte-einheiten.md 3.5)
    int32_t unknown_b8 = 0;                     // +0xb8: beim Anlegen 0 (heap_alloc_zero), Nutzung nicht gefunden
    game_data::ModValues mod_data;              // of Lua mods: not in the original, moves with the soldier
    // Places 4..7 of the mods (equipment_rules.h), saved in mod_data.
    std::array<TypeId, kPlaceCount - kEquipmentSlots> extra{kNoType, kNoType, kNoType, kNoType};

    // The item on place 0..7: the original's four, then the extra ones.
    TypeId item(int place) const {
        return place < kEquipmentSlots ? equipment[static_cast<size_t>(place)]
                                       : extra[static_cast<size_t>(place - kEquipmentSlots)];
    }
    TypeId& item(int place) {
        return place < kEquipmentSlots ? equipment[static_cast<size_t>(place)]
                                       : extra[static_cast<size_t>(place - kEquipmentSlots)];
    }

    // Spezialist vor Anzug vor Grundtyp: der letzte der drei, der nicht -1 ist, sonst der Grundtyp
    // (last_not_minus1_of3_at48_4aea90).
    TypeId effective_type() const;
    float stat(SoldierStat s) const { return stats[static_cast<size_t>(s)]; }
};

// The item on a place the soldier can use: the extra places count only while a mod opens them, else kNoType.
inline TypeId item_in_use(const Soldier& s, int place, const EquipmentRules* equipment) {
    const bool open = place < kEquipmentSlots || (equipment && equipment->open(place));
    return open ? s.item(place) : kNoType;
}

// The weapons a soldier carries, packed like the weapon slots of a unit: an empty place leaves no gap.
inline std::array<TypeId, kMaxWeaponPlaces> carried_weapons(const Soldier& s, const EquipmentRules* equipment) {
    std::array<TypeId, kMaxWeaponPlaces> carried{};
    carried.fill(kNoType);
    size_t n = 0;
    for (const int place : kWeaponPlaceOrder)
        if (const TypeId t = item_in_use(s, place, equipment); valid_type(t)) carried[n++] = t;
    return carried;
}

// The devices of mods that act for their carrier: in an open place, a leader_only one only on a squad leader.
std::vector<const ModDevice*> acting_devices(const Soldier& s, const EquipmentRules& rules);

// The equipment of the mods as far as it changes a soldier's values. from_squad: devices squad mates share
// (squad_devices.h), they count for acc and range only, and a device the soldier carries too counts once.
struct Gear {
    const EquipmentRules* rules = nullptr;
    std::span<const TypeId> from_squad;
};

// Die sieben Werte einer Attributzeile in Soldatenreihenfolge (copy_fields_38_to_block_4b1430):
// STR = +0x54, ACC = +0x38, RANGE = +0x48, HP = +0x44, SPD = +0x50, PSI = +0x4c, ARM = +0x40.
SoldierStats attr_block(const AttrRecord& r);

// Wirksame Werte (add_slot_block_4b1470): eigener Block plus Block des Spezialisten, sonst des Anzugs; ohne beide nur
// der eigene Block. With mods the rank and medal bonuses of career and the percent values of the carried devices come
// on top.
SoldierStats effective_stats(const Soldier& s, const AttrTable& attr, const CareerRules* career = nullptr,
                             const Gear& gear = {});

// Zufallsfaktor des Werteblocks (block_5c_copy_scaled_4b04e0, Modus 1): (105 - rand() % 10) * 0.01 in float
// (0x55c840 = 105.0, 0x55c370 = 0.01), also 0.96 bis 1.05. Zieht genau ein rand().
float stat_scale(MsvcRand& rng);
// Werteblock aus der Attributzeile des Grundtyps mal scale (0x4b04e0); scale 1 entspricht Modus 0.
void copy_scaled_stats(Soldier& s, const AttrTable& attr, float scale);

// Rang hochzählen bis target (promote_apply_levels_4ae720): je Rang die Zeile von st_promote.txt auf die sieben Werte
// addieren; danach level aus der Erfahrung.
void apply_ranks(Soldier& s, int target_rank, const PromoteTable& promote, const CareerRules* career = nullptr);
// Stufe zurücksetzen (table_level_reset_4ae7b0): Erfahrung = Schwelle der ersten Stufe des aktuellen Rangs, Rang 0,
// dann Ränge bis zum Rang dieser Stufe wieder aufbauen (promote_to_table_level_4ae680). Wirkt also wie "Werte für den
// Rang neu addieren".
void reset_level(Soldier& s, const PromoteTable& promote, const CareerRules* career = nullptr);

// Tabellen, die das Anlegen braucht. catalog: Werte des Typkatalogs 0x58e9f0 (Exe-Tabelle ab Welle 4, bis dahin vom
// Aufrufer gefüllt, loadout.h).
struct SoldierTables {
    const AttrTable& attr;
    const LoadoutCatalog& catalog;
    const PromoteTable& promote;
    const CareerRules* career = nullptr;  // tables of mods
};

// Neuer Soldat wie unit_new_4aef70: Name "Name", Grundtyp 122, Gesicht 22, Rang 0, Werte mit Zufallsfaktor (ein
// rand()), Stufe zurücksetzen, Typ 122 zuweisen (unit_slot_assign_4aeec0 ohne Platoon).
Soldier new_soldier(const SoldierTables& t, MsvcRand& rng);

// Soldat wie unit_new_named_4aeff0(type, rank, face, name): erst new_soldier (ein rand()), dann Name (leer = nicht
// übernehmen, wie name == NULL), Gesicht, Rang, Typ zuweisen, Werte neu mit Zufallsfaktor (zweites rand()), Stufe
// zurücksetzen (Ränge 1..rank aus st_promote addieren), Vorgaben aus dem Katalog (0x4b04c0). Zieht genau zwei rand().
// ABWEICHUNG: Namen über 63 Zeichen werden gekürzt (strncpy64_4aef50 schreibt bei 64 Zeichen kein Nullbyte).
struct SoldierSpec {
    TypeId type = kDefaultSoldierType;
    int rank = 0;
    int face = kDefaultFace;
    std::string_view name;
};
Soldier make_soldier(const SoldierSpec& spec, const SoldierTables& t, MsvcRand& rng);

// Geschlecht und Gesicht eines Zufallsrekruten (random_name_entry_add_4b0320): weiblich = rand() % 2
// (rand_mod2_4b0230), Gesicht männlich rand() % 60 + 22, weiblich rand() % 22 + 84 (random_range_4b0250). Grundtyp 122
// + weiblich. Danach zieht das Original zwei rand() für den Namen (random_name_4b0280, Namenstabellen der Exe, nicht
// hier) und make_soldier({type, 0, face, name}).
struct RecruitRoll {
    bool female = false;
    int face = kDefaultFace;
    TypeId type = kDefaultSoldierType;
};
RecruitRoll roll_recruit(MsvcRand& rng);

// ---- Spielstand: Soldat aus und nach game_data::SavedUnit ----
// Zuordnung der 29 Felder der Unit-Zeile (Formate 0x56d974 und 0x56d6a8, objekte-einheiten.md 2.5):
//   name = Feld 1 (+0x00), flags = Feld 2 (+0x44), stats = Felder 3..9 (+0x5c..+0x74),
//   ints_a = rank, kills, experience, missions, face (Felder 10..14: +0x54, +0x78, +0x7c, +0x80, +0x84),
//   type_names = base, suit, specialist, equipment[0..3] (Felder 15..21: +0x48, +0x4c, +0x50, +0x88..+0x94),
//   ints_b = awards (Felder 22..29: +0x98..+0xb4). Typen als Typname des Katalogs, -1 als "NULL" (0x56da1c).

// Kennungen der Diagnostics dieser Umwandlung. Beim Lesen meldet soldier_from_saved außerdem
// game_data::kPltDiagNoTypes (0x56d644) und kPltDiagNoBase (0x56d5e0) wie game_data::check_platoon_types.
inline constexpr std::string_view kSoldierDiagTypeName = "unit.type_name";  // unbekannter Typname, als -1 gelesen
inline constexpr std::string_view kSoldierDiagNameCut = "unit.name_cut";    // Name über 63 Zeichen gekürzt
inline constexpr std::string_view kSoldierDiagBadType = "unit.bad_type";    // Typ ohne Namen im Katalog, als NULL
inline constexpr std::string_view kSoldierDiagSaveNoTypes = "unit.save_no_types";  // Schreiber: drei Typen NULL
                                                                                   // (0x56d9f4)
inline constexpr std::string_view kSoldierDiagSaveNoBase = "unit.save_no_base";    // Schreiber: Grundtyp NULL
                                                                                   // (0x56d9d8)

// Satz eines belegten Platzes wie fn_4af440 nach dem sscanf mit 29 Feldern: Felder übernehmen, +0x40 = slot (der
// Leser setzt den Schleifenindex vor sscanf), Typnamen über types (ohne Groß-/Kleinschreibung wie
// unit_type_index_by_name_49b890; "NULL" und unbekannte Namen werden -1), level aus der Erfahrung
// (table_56cca8_by_threshold_4ae580). Alle drei Grundtypen -1: kPltDiagNoTypes (Meldung 0x56d644), erster -1:
// kPltDiagNoBase (0x56d5e0); das Original meldet nur und lädt weiter. unknown_b8 bleibt 0 (unit_new_4aef70).
// Hinweis für den Lader: Das Original legt jede gelesene Einheit mit unit_new_4aef70 an und zieht dabei ein rand();
// wer die Zufallsfolge des Originals braucht, zieht es dort.
// ABWEICHUNG: Name über 63 Zeichen wird gekürzt (Original: Überlauf des 64-Byte-Puffers in +0x40 und folgende).
Soldier soldier_from_saved(const game_data::SavedUnit& u, int slot, const game_data::UnitTypeLookup& types,
                           Diagnostics* diag = nullptr);

// Felder des Soldaten in die Reihenfolge der Unit-Zeile, Typen als Name oder "NULL" (fn_4afa00 vor dem fprintf
// mit 0x56d974), ohne die Regeln für den Platz (save_slot). Diagnosen wie im Schreiber: drei Typen NULL
// (kSoldierDiagSaveNoTypes, Meldung 0x56d9f4), Grundtyp NULL (kSoldierDiagSaveNoBase, 0x56d9d8); geschrieben wird
// trotzdem.
// ABWEICHUNG: Ein Typ, den types nicht kennt (außerhalb 0..213), wird "NULL" mit kSoldierDiagBadType (Original:
// Zeiger außerhalb des Katalogs).
game_data::SavedUnit to_saved(const Soldier& s, const game_data::UnitTypeLookup& types, Diagnostics* diag = nullptr);

// Ein Platz wie die Schleife in fn_4afa00: nullopt (Platz "Unit%d=", 0x56d968) bei Flag 4 oder leerem Namen. Sonst
// ändert es den Soldaten selbst, wie das Original (bleibt im Speicher): flags &= game_data::kSavedFlagsMask (0x21a);
// auf den Plätzen 54..56 wird ein fehlender Grundtyp 116 + weiblich (table_592488_field4_of_84_4aeab0 + 0x74). Dann
// to_saved. sex: Gesicht laut Tabelle 0x592488 (sex_of_face), gefragt nur in diesem Fall.
struct SaveSlot {
    int slot = 0;
    Sex sex = Sex::Male;
};
std::optional<game_data::SavedUnit> save_slot(Soldier& s, SaveSlot at, const game_data::UnitTypeLookup& types,
                                              Diagnostics* diag = nullptr);

// Die 57 Plätze des Zugs (+0x164, 0x39 Zeiger); leer = kein Soldat.
// The soldiers by slot. Only the slots of the layout are used; what a file holds beyond them stays in the file.
struct PlatoonSoldiers : std::array<std::optional<Soldier>, game_data::kPlatoonSlotCapacity> {
    game_data::PlatoonLayout layout{};
};

// Ob ein Gesicht weiblich ist (Feld +4 der Gesichtertabelle 0x592488, table_592488_field4_of_84_4aeab0).
using FaceIsFemale = std::function<bool(int face)>;

// What the mods change about reading a platoon; default: the original.
struct PlatoonRead {
    const CareerRules* career = nullptr;
    game_data::PlatoonLayout layout{};
};

// Alle belegten Plätze des Layouts über soldier_from_saved (Schleife Unit0..Unit56 in fn_4af440). Die Texte der
// Diagnostics beginnen mit "Unit<n>: ".
PlatoonSoldiers soldiers_from_platoon(const game_data::PlatoonFile& p, const game_data::UnitTypeLookup& types,
                                      Diagnostics* diag = nullptr, const PlatoonRead& read = {});

// Alle Plätze über save_slot nach out.units (Schleife in fn_4afa00); die übrigen Felder von out bleiben. Ändert die
// Soldaten wie das Original. face_female wird nur für die Plätze 54..56 ohne Grundtyp gefragt; leer gilt als
// männlich. Die Texte der Diagnostics beginnen mit "Unit<n>: ".
struct PlatoonWrite {
    const game_data::UnitTypeLookup& types;
    FaceIsFemale face_female;
    Diagnostics* diag = nullptr;
};
void soldiers_to_platoon(PlatoonSoldiers& soldiers, game_data::PlatoonFile& out, const PlatoonWrite& w);

}  // namespace restta::game::units
