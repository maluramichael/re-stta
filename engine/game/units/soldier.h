// Soldat des Platoons (Satz 0xbc Byte im Original, unit_new_4aef70) und seine Zeile im Spielstand
// (docs/engine/objekte-einheiten.md 2.5, 3.2, 3.3; docs/engine/dateien-formate.md 2.7).
//
// Den INI-Rahmen der .plt, die Prüfsumme und die Plätze Unit0..Unit56 liest und schreibt game_data/platoon_file.h; hier
// steht nur die Bedeutung eines Werts "Unit%d=<wert>": parse_unit_value (Leser fn_4af440, sscanf mit dem Format
// 0x56d6a8) und format_unit_value (Schreiber fn_4afa00, fprintf mit dem Format 0x56d974).
#pragma once

#include "core/random.h"
#include "core/result.h"
#include "game/units/attr_table.h"
#include "game/units/promote_table.h"
#include "game/units/unit_types.h"
#include "game_data/unit_type_lookup.h"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace restta::game::units {

struct LoadoutCatalog;  // loadout.h

// Die sieben Werte des Soldaten in der Reihenfolge des Blocks +0x5c (copy_fields_38_to_block_4b1430) und der
// Spielstandzeile (Felder 3..9). Gleich der Spaltenfolge von st_promote.txt (PromoteColumn).
enum class SoldierStat : int { Str, Acc, Range, Hp, Spd, Psi, Arm };
inline constexpr int kSoldierStatCount = 7;
using SoldierStats = std::array<float, kSoldierStatCount>;

// Flags +0x44 (objekte-einheiten.md 2.5; slots88_revalidate_4b1560, fn_4afa00).
enum SoldierFlag : uint32_t {
    kSoldierDead = 0x2,       // tot; ohne kSoldierFlag8 verwirft slots88_revalidate_4b1560 den Soldaten
    kSoldierNotSaved = 0x4,   // der Platz wird als "Unit%d=" (leer) geschrieben
    kSoldierFlag8 = 0x8,      // hält einen toten Soldaten im Platoon (0x4b1560), Bedeutung sonst offen
};
inline constexpr uint32_t kSoldierSaveMask = 0x21a;  // fn_4afa00 maskiert +0x44 vor dem Schreiben

inline constexpr TypeId kDefaultSoldierType = 122;     // 0x7a, Grundtyp in unit_new_4aef70 (Katalog: MI, männlich)
inline constexpr TypeId kDefaultSoldierTypeFem = 123;  // 0x7b, Grundtyp weiblich (unit_slot_assign_4aeec0)
inline constexpr TypeId kReserveBaseType = 116;        // 0x74, Grundtyp der Plätze 54..56 ohne Grundtyp (fn_4afa00)
inline constexpr int kDefaultFace = 22;                // 0x16, unit_new_4aef70
inline constexpr int kSoldierNameMax = 63;             // Puffer +0x00 mit 64 Byte (strncpy64_4aef50)
inline constexpr std::string_view kDefaultSoldierName = "Name";  // 0x56afd4, unit_new_4aef70
inline constexpr int kAwardCount = 8;
inline constexpr int kEquipmentSlots = 4;
inline constexpr int kUnitLineFields = 29;             // fn_4af440: sscanf muss genau 0x1d liefern

// Ausrüstungsplätze +0x88..+0x94 (row_slot_set_4b1180 schreibt +0x88 + Index * 4).
enum EquipmentSlot : int { kWeapon0 = 0, kWeapon1 = 1, kTech0 = 2, kTech1 = 3 };

// Satz 0xbc Byte als benannte Felder. Kommentar: Offset im Original und Beleg.
struct Soldier {
    std::string name{kDefaultSoldierName};   // +0x00, höchstens 63 Zeichen
    int32_t slot = 0;                        // +0x40: Platz im Platoon (fn_4af440 setzt den Schleifenindex vor sscanf)
    uint32_t flags = 0;                      // +0x44: SoldierFlag
    TypeId base = kDefaultSoldierType;       // +0x48: Grundtyp ("nonsuit", Meldung 0x56d644)
    TypeId suit = kNoType;                   // +0x4c: Anzug
    TypeId specialist = kNoType;             // +0x50: Spezialist
    int32_t rank = 0;                        // +0x54: Rang 0..8
    int32_t level = 1;                       // +0x58: Stufe 1..50 (im Original Zeiger auf den Eintrag der
                                             //        Stufentabelle 0x56ccb8; row_check_4b1050 liest dessen +0)
    SoldierStats stats{};                    // +0x5c..+0x74: STR, ACC, RANGE, HP, SPD, PSI, ARM
    int32_t kills = 0;                       // +0x78: Zähler, vermutet Abschüsse (Auszeichnung ab 21)
    int32_t experience = 0;                  // +0x7c
    int32_t missions = 0;                    // +0x80: Zahl der Einsätze
    int32_t face = kDefaultFace;             // +0x84: Index in die Gesichtertabelle 0x592488 (+4 = weiblich)
    std::array<TypeId, kEquipmentSlots> equipment{kNoType, kNoType, kNoType, kNoType};  // +0x88..+0x94
    std::array<int32_t, kAwardCount> awards{};  // +0x98..+0xb4: Auszeichnungen und Merker (objekte-einheiten.md 3.5)
    int32_t unknown_b8 = 0;                  // +0xb8: beim Anlegen 0 (heap_alloc_zero), Nutzung nicht gefunden

    // Spezialist vor Anzug vor Grundtyp: der letzte der drei, der nicht -1 ist, sonst der Grundtyp
    // (last_not_minus1_of3_at48_4aea90).
    TypeId effective_type() const;
    float stat(SoldierStat s) const { return stats[static_cast<size_t>(s)]; }
};

// Die sieben Werte einer Attributzeile in Soldatenreihenfolge (copy_fields_38_to_block_4b1430):
// STR = +0x54, ACC = +0x38, RANGE = +0x48, HP = +0x44, SPD = +0x50, PSI = +0x4c, ARM = +0x40.
SoldierStats attr_block(const AttrRecord& r);

// Wirksame Werte (add_slot_block_4b1470): eigener Block plus Block des Spezialisten, sonst des Anzugs; ohne beide nur
// der eigene Block.
SoldierStats effective_stats(const Soldier& s, const AttrTable& attr);

// Zufallsfaktor des Werteblocks (block_5c_copy_scaled_4b04e0, Modus 1): (105 - rand() % 10) * 0.01 in float
// (0x55c840 = 105.0, 0x55c370 = 0.01), also 0.96 bis 1.05. Zieht genau ein rand().
float stat_scale(MsvcRand& rng);
// Werteblock aus der Attributzeile des Grundtyps mal scale (0x4b04e0); scale 1 entspricht Modus 0.
void copy_scaled_stats(Soldier& s, const AttrTable& attr, float scale);

// Rang hochzählen bis target (promote_apply_levels_4ae720): je Rang die Zeile von st_promote.txt auf die sieben Werte
// addieren; danach level aus der Erfahrung.
void apply_ranks(Soldier& s, int target_rank, const PromoteTable& promote);
// Stufe zurücksetzen (table_level_reset_4ae7b0): Erfahrung = Schwelle der ersten Stufe des aktuellen Rangs, Rang 0,
// dann Ränge bis zum Rang dieser Stufe wieder aufbauen (promote_to_table_level_4ae680). Wirkt also wie "Werte für den
// Rang neu addieren".
void reset_level(Soldier& s, const PromoteTable& promote);

// Tabellen, die das Anlegen braucht. catalog: Werte des Typkatalogs 0x58e9f0 (Exe-Tabelle ab Welle 4, bis dahin vom
// Aufrufer gefüllt, loadout.h).
struct SoldierTables {
    const AttrTable& attr;
    const LoadoutCatalog& catalog;
    const PromoteTable& promote;
};

// Neuer Soldat wie unit_new_4aef70: Name "Name", Grundtyp 122, Gesicht 22, Rang 0, Werte mit Zufallsfaktor (ein
// rand()), Stufe zurücksetzen, Typ 122 zuweisen (unit_slot_assign_4aeec0 ohne Platoon).
Soldier new_soldier(const SoldierTables& t, MsvcRand& rng);

// Soldat wie unit_new_named_4aeff0(type, rank, face, name): erst new_soldier (ein rand()), dann Name (leer = nicht
// übernehmen, wie name == NULL), Gesicht, Rang, Typ zuweisen, Werte neu mit Zufallsfaktor (zweites rand()), Stufe
// zurücksetzen (Ränge 1..rank aus st_promote addieren), Vorgaben aus dem Katalog (0x4b04c0). Zieht genau zwei rand().
// ABWEICHUNG: Namen über 63 Zeichen werden gekürzt (strncpy64_4aef50 schreibt bei 64 Zeichen kein Nullbyte).
Soldier make_soldier(TypeId type, int rank, int face, std::string_view name, const SoldierTables& t, MsvcRand& rng);

// Geschlecht und Gesicht eines Zufallsrekruten (random_name_entry_add_4b0320): weiblich = rand() % 2 (rand_mod2_4b0230),
// Gesicht männlich rand() % 60 + 22, weiblich rand() % 22 + 84 (random_range_4b0250). Grundtyp 122 + weiblich. Danach
// zieht das Original zwei rand() für den Namen (random_name_4b0280, Namenstabellen der Exe, nicht hier) und
// make_soldier(type, 0, face, name).
struct RecruitRoll {
    bool female = false;
    int face = kDefaultFace;
    TypeId type = kDefaultSoldierType;
};
RecruitRoll roll_recruit(MsvcRand& rng);

// ---- Spielstandzeile (Format 0x56d974 / 0x56d6a8) ----
//   "%[^"]" %d %f %f %f %f %f %f %f %d %d %d %d %d %s %s %s %s %s %s %s %d %d %d %d %d %d %d %d
//   Name, Flags, 7 Werte, Rang, Abschüsse, Erfahrung, Einsätze, Gesicht, Grundtyp, Anzug, Spezialist, 4 Ausrüstung,
//   8 Auszeichnungen. Typen als Typname des Katalogs, -1 als "NULL" (0x56da1c).

// Wert nach "Unit%d=" lesen wie fn_4af440: sscanf mit 0x56d6a8 über data::Scanner, Typnamen über types (ohne
// Groß-/Kleinschreibung, unit_type_index_by_name_49b890; unbekannt und "NULL" werden -1), danach level aus der
// Erfahrung (table_56cca8_by_threshold_4ae580).
// Fehler, wenn sscanf nicht genau 29 Felder liefert (das Original bricht dann das Laden des ganzen Platoons ab,
// Meldung 0x56d55c). Diagnosen: kein Typ (Code "0x56d644"), kein Grundtyp ("0x56d5e0"), unbekannter Typname
// ("typname", nur hier), gekürzter Name ("name").
// slot bleibt 0 (der Lader setzt den Platz). Hinweis für den Lader: Das Original legt jede gelesene Einheit mit
// unit_new_4aef70 an und zieht dabei ein rand(); wer die Zufallsfolge des Originals braucht, zieht es dort.
// ABWEICHUNG: Name über 63 Zeichen wird gekürzt (Original: Überlauf des 64-Byte-Puffers in +0x40 und folgende),
// Typnamen beliebiger Länge (Original: Stapelpuffer).
Result<Soldier> parse_unit_value(std::string_view value, const game_data::UnitTypeLookup& types,
                                 Diagnostics* diag = nullptr);

// Wert nach "Unit%d=" schreiben wie fn_4afa00 (ohne Zeilenende): Flags wie gespeichert (prepare_for_save vorher),
// Werte mit "%f", Typen als Name oder "NULL". Diagnosen wie im Schreiber: drei Typen leer ("0x56d9f4"), kein Grundtyp
// ("0x56d9d8").
// ABWEICHUNG: Ein Typ, den types nicht kennt (außerhalb 0..213), wird "NULL" (Original: Zeiger außerhalb des Katalogs).
std::string format_unit_value(const Soldier& s, const game_data::UnitTypeLookup& types, Diagnostics* diag = nullptr);

// Schreibt fn_4afa00 den Platz als leer ("Unit%d=")? Leer bei Flag 4 oder leerem Namen.
bool saved_as_empty(const Soldier& s);
// Änderungen, die fn_4afa00 vor dem Schreiben am Soldaten selbst macht (bleiben im Speicher): Flags & 0x21a; auf den
// Plätzen 54..56 ohne Grundtyp wird er 116 + weiblich (table_592488_field4_of_84_4aeab0 + 0x74). female: Gesicht
// weiblich laut Tabelle 0x592488 (Exe-Tabelle, später).
void prepare_for_save(Soldier& s, int slot, bool female);

}  // namespace restta::game::units
