// Spielstand platoons/*.plt: Container lesen und schreiben (docs/engine/dateien-formate.md 2.7, 3.5).
//
// Belege (Nvidia-Stand, Basis 0x400000):
// - Schreiber fn_4afa00: fopen Modus "wt" (0x56dc60), also jedes '\n' als "\r\n"; Kopf [Info] 0x56dbd0, l0 0x56db6c,
//   l1 0x56db44, l2 "// Auto-Generated on %s" 0x56db24 mit ctime() (samt dessen '\n'), l3 0x56dac0, Name 0x56dab4;
//   [GUID] 0x56daac, guid=%s 0x56daa0 (UuidToString der Konstante 0x55c830, Kleinbuchstaben); [Platoon] 0x56da94,
//   LtName 0x56da84, PlatoonName 0x56da70, Profile 0x56da64, Insignia 0x56da54, CurrentLevel 0x56da40, UP 0x56da38;
//   57 Plätze "Unit%d=" 0x56d968 bzw. "Unit%d=\"%s\" %d %f x7 %d x5 %s x7 %d x8" 0x56d974; [UPGRADES] 0x56d95c,
//   "unit%d=%s" 0x56d950 fortlaufend ab 0; [END] 0x56d948. Danach file_append_checksum 0x403470: Summe aller Bytes
//   (checksum_bytes 0x403450, ohne Vorzeichen in int32) als 4 Byte little endian angehängt.
// - Leser fn_4af440 über GetPrivateProfileStringA/IntA; Prüfung vorab ini_uuid_check_4af3b0 (Prüfsumme 0x403550,
//   Abschnitt "GUID" 0x56d4cc, Schlüssel "guid" 0x56d4d4, Puffer 0x40, UuidFromStringA, Vergleich mit 0x55c830).
//   Felder: [Info] Name (Vorgabe "UnNamed" 0x56d7c4), [Platoon] LtName, PlatoonName, Profile, Insignia,
//   CurrentLevel, UP; Textfelder mit Puffer 0x40, Zahlen mit Vorgabe -1. Einheiten "Unit%d" 0x56d704 mit Puffer
//   0x400 und sscanf-Format 0x56d6a8 ("\"%[^\"]\" %d %f x7 %d x5 %s x7 %d x8"), genau 29 Felder. [UPGRADES]
//   "unit%d" 0x56d59c ab 0 bis zum ersten leeren Wert, höchstens 214 (0xd6).
// - Pfade: Tabelle 0x58b66c mit 11 Zeigern auf "platoons/sg0.plt" 0x58b760 bis "platoons/sg10.plt" 0x58b698,
//   "platoons/inplay.plt" 0x58b8ec, "platoons/training.plt" 0x58cab0.
//
// Typnamen (ST_UNIT_TYPE_*) bleiben Text; aufgelöst wird über game_data::UnitTypeLookup (check_platoon_types).
// Die Bedeutung der Einheitenzeile gehört nach game/units/soldier.h; hier bleiben ihre 29 Felder roh.
//
// Fehlerkennungen: Jeder Error-Text von parse_platoon, load_platoon und check_platoon_types beginnt mit genau einer
// der Kennungen unten, gefolgt von ": " (Front End unterscheidet per platoon_error_code).
#pragma once

#include "core/files.h"
#include "core/result.h"
#include "game_data/mod_data.h"
#include "game_data/unit_type_lookup.h"

#include <array>
#include <cstdint>
#include <ctime>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::game_data {

// Fehlerkennungen in Prüfreihenfolge (Leser fn_4af440, dateien-formate.md 3.5).
// Hinweis zum Original: ini_uuid_check_4af3b0 liefert für Prüfsumme, fehlende, unlesbare und fremde GUID dieselbe 0,
// und fn_4af440 zeigt dann immer die Meldung 0x56d890 ("checksum invalid"). Die Meldungen 0x56d830 (keine GUID) und
// 0x56d7cc (altes Format) in fn_4af440 werden darum nie erreicht. Die Kennungen trennen die Fälle trotzdem.
inline constexpr std::string_view kPltMissing = "plt.missing";    // Datei fehlt (nur load_platoon)
inline constexpr std::string_view kPltChecksum = "plt.checksum";  // Prüfsumme falsch oder Datei unter 4 Byte (0x56d890)
inline constexpr std::string_view kPltNoGuid = "plt.no_guid";     // [GUID] guid fehlt oder leer (0x56d830)
inline constexpr std::string_view kPltBadGuid = "plt.bad_guid";   // guid kein UUID-Text (UuidFromStringA scheitert)
inline constexpr std::string_view kPltOldFormat = "plt.old_format";  // guid ist eine andere GUID (0x56d7cc)
inline constexpr std::string_view kPltField = "plt.field";           // Pflichtfeld fehlt (fn_4af440 ohne Meldung)
inline constexpr std::string_view kPltUnit = "plt.unit";             // Unit%d ohne 29 Felder (0x56d55c)
inline constexpr std::string_view kPltUpgrade = "plt.upgrade";       // unbekannter Typ in [UPGRADES] (0x56d50c),
                                                                     // nur check_platoon_types

// Kennungen der Diagnostics (überstanden, Datei bleibt brauchbar).
inline constexpr std::string_view kPltDiagName = "plt.name_default";        // Name fehlt, "UnNamed" (0x56d7c4)
inline constexpr std::string_view kPltDiagUnitRest = "plt.unit_rest";       // Text nach Feld 29 (sscanf übergeht ihn)
inline constexpr std::string_view kPltDiagUpgrades = "plt.upgrades_limit";  // mehr als 214 Einträge, Rest übergangen
inline constexpr std::string_view kPltDiagNoTypes = "plt.unit_no_types";    // alle drei Grundtypen ungültig (0x56d644)
inline constexpr std::string_view kPltDiagNoBase = "plt.unit_no_base";      // erster Grundtyp ungültig (0x56d5e0)
inline constexpr std::string_view kPltDiagEmptyName =
    "plt.empty_name";  // Schreiber: leerer Name ersetzt (0x56dc14 ...)
inline constexpr std::string_view kPltDiagNotFinite = "plt.not_finite";  // Schreiber: NaN/Unendlich als 0 geschrieben
inline constexpr std::string_view kPltDiagModData = "plt.mod_data";      // [MODDATA] lines dropped (mod_data.h)

// Kennung am Anfang eines Fehlertexts ("plt.unit: ..." -> "plt.unit"), leer ohne Kennung.
std::string_view platoon_error_code(std::string_view error_text);

inline constexpr int kPlatoonUnitSlots = 57;  // Plätze +0x164, Schleifen bis 0x39 in fn_4af440/fn_4afa00
// Unit lines the engine reads and writes: 57 and up hold the soldiers of bigger platoons of mods (platoon_layout.h),
// written only when occupied. The original reads Unit0 to Unit56 and skips the rest.
inline constexpr int kPlatoonFileSlots = 124;
inline constexpr int kPlatoonMaxUpgrades = 214;  // 0xd6, wie game_data::kUnitTypeCount
inline constexpr int kSaveSlotCount = 11;        // sg0 bis sg10 (Tabelle 0x58b66c)

// Formatkennung 0x55c830 als Bytes im Speicher (UUID: Data1..Data3 little endian).
inline constexpr std::array<uint8_t, 16> kPlatoonGuid = {0xbe, 0x92, 0xd1, 0xb7, 0xee, 0xd3, 0x26, 0x41,
                                                         0xa5, 0xf1, 0x5e, 0x00, 0x45, 0xff, 0x98, 0x97};

// Typname für "keiner" in der Einheitenzeile (0x56da1c).
inline constexpr std::string_view kNoTypeName = "NULL";

// Was der Schreiber fn_4afa00 vor dem Schreiben am Speicherbild der Einheit tut, ist Sache des Aufrufers
// (Umwandlung Soldat -> SavedUnit in game/units): Flags auf kSavedFlagsMask maskieren (u+0x44 &= 0x21a), Einheiten
// mit kFlagNotSaved (Bit 2 von u+0x44) nicht speichern (Platz leer), bei den Plätzen 54 bis 56 einen fehlenden
// Grundtyp ergänzen (dateien-formate.md 2.7). write_platoon schreibt die Felder so, wie sie übergeben werden.
inline constexpr uint32_t kSavedFlagsMask = 0x21a;
inline constexpr uint32_t kFlagNotSaved = 0x4;

// Eine Einheitenzeile, Felder in Dateireihenfolge (Format 0x56d974 bzw. 0x56d6a8), Bedeutung in game/units/soldier.h.
struct SavedUnit {
    std::string name;                       // Feld 1, "%[^\"]" (u+0)
    uint32_t flags = 0;                     // Feld 2, %d (u+0x44), Bitmuster
    std::array<float, 7> values{};          // Felder 3 bis 9, %f (u+0x5c bis u+0x74)
    std::array<int32_t, 5> ints_a{};        // Felder 10 bis 14, %d (u+0x54, u+0x78, u+0x7c, u+0x80, u+0x84)
    std::array<std::string, 7> type_names;  // Felder 15 bis 21, %s: drei Grundtypen (u+0x48, u+0x4c, u+0x50),
                                            // vier weitere (u+0x88 bis u+0x94); "NULL" = keiner
    std::array<int32_t, 8> ints_b{};        // Felder 22 bis 29, %d (u+0x98 bis u+0xb4)
    ModValues mod_data;                     // not in the Unit line: [MODDATA] u<slot>

    bool operator==(const SavedUnit&) const = default;
};

struct PlatoonFile {
    // ctime()-Text aus der Zeile l2, wie er geschrieben wurde (normalerweise mit '\n' am Ende); leer, wenn die Zeile
    // fehlt. Das Original liest l2 nie; der Wert dient nur dem byte-gleichen Neuschreiben.
    std::string created;
    std::string save_name;       // [Info] Name (u+0x10)
    std::string lieutenant;      // [Platoon] LtName (+0x50)
    std::string platoon_name;    // [Platoon] PlatoonName (+0x90)
    int32_t profile = 0;         // Profile (+0xd4)
    int32_t insignia = 0;        // Insignia (+0xd0)
    std::string current_level;   // CurrentLevel, Missionsname wie "C1M1A" (+0xd8)
    int32_t upgrade_points = 0;  // UP (+0x158)
    std::array<std::optional<SavedUnit>, kPlatoonFileSlots> units;
    std::vector<std::string> upgrades;  // [UPGRADES] Typnamen in Dateireihenfolge
    ModData mod_data;                   // [MODDATA], the engine's own section

    bool operator==(const PlatoonFile&) const = default;
};

// Byte-Summe ohne Vorzeichen, modulo 2^32 (checksum_bytes 0x403450).
uint32_t platoon_checksum(std::span<const uint8_t> bytes);
// Letzte 4 Byte (little endian) gleich der Summe über den Rest (file_verify_checksum 0x403550).
bool platoon_checksum_ok(std::span<const uint8_t> file);

// UUID-Text "xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx" (Hex ohne Rücksicht auf Groß-/Kleinschreibung) zu Bytes wie
// UuidFromStringA; nullopt bei anderem Text.
std::optional<std::array<uint8_t, 16>> parse_uuid(std::string_view text);
// Bytes zu Text in Kleinbuchstaben wie UuidToStringA.
std::string format_uuid(const std::array<uint8_t, 16>& uuid);

// Liest einen Spielstand (ganze Datei samt Prüfsumme). Prüfreihenfolge wie fn_4af440: Prüfsumme, GUID vorhanden,
// GUID lesbar, GUID gleich 0x55c830, Name, LtName, PlatoonName, Profile, Insignia, CurrentLevel, UP, Unit0 bis
// Unit56, [UPGRADES]. Error (Kennung kPlt*): erste fehlgeschlagene Prüfung; Typnamen werden nicht geprüft.
Result<PlatoonFile> parse_platoon(std::span<const uint8_t> file, Diagnostics* diag = nullptr);

// Pfad eines Spielstands: slot 0 bis 10 ergibt "platoons/sg<n>.plt", kSlotInPlay und kSlotTraining die beiden
// laufenden Züge; sonst leer.
inline constexpr int kSlotInPlay = -1;    // "platoons/inplay.plt" (Kampagne, 0x58b8ec)
inline constexpr int kSlotTraining = -2;  // "platoons/training.plt" (Training, 0x58cab0)
std::string_view platoon_path(int slot);

// Liest platoon_path(slot) über die Dateischicht; Error kPltMissing bei unbekanntem Slot oder fehlender Datei.
Result<PlatoonFile> load_platoon(const files::FileSystem& fs, int slot, Diagnostics* diag = nullptr);

// Typnamen gegen den Typkatalog prüfen wie fn_4af440: in jeder Einheit drei Grundtypen; alle drei unbekannt oder
// "NULL" ergibt die Diagnostic kPltDiagNoTypes (0x56d644), ein ungültiger erster Grundtyp kPltDiagNoBase (0x56d5e0);
// sind alle drei ungültig, kommen beide (das Original fällt nach 0x56d644 in die Prüfung bei 0x4af892 durch).
// Original: nur Meldungen, kein Abbruch.
// Unbekannter Typ in [UPGRADES] ist ein Error kPltUpgrade (Original: Meldung 0x56d50c, Zug verworfen).
Status check_platoon_types(const PlatoonFile& p, const UnitTypeLookup& types, Diagnostics* diag = nullptr);

// Schreibt den Spielstand wie fn_4afa00 samt "\r\n" auf allen Systemen und angehängter Prüfsumme. ctime_text ist der
// Text von ctime() mit '\n' am Ende (z.B. p.created beim Neuschreiben, sonst ctime_text(tm)). Leere Namen werden
// wie im Original ersetzt (Name "NoName" 0x56d474, LtName "LtName" 0x56d7b4, PlatoonName "PlatName" 0x56d460).
std::vector<uint8_t> write_platoon(const PlatoonFile& p, std::string_view ctime_text, Diagnostics* diag = nullptr);

// write_platoon und über die Dateischicht nach platoon_path(slot) schreiben (erste Wurzel). Wer die Diagnostics des
// Schreibers braucht, ruft write_platoon selbst.
Status save_platoon(files::FileSystem& fs, int slot, const PlatoonFile& p, std::string_view ctime_text);

// Text wie ctime()/asctime() der MSVC-CRT: "Www Mmm DD hh:mm:ss YYYY\n", Tag zweistellig mit führender Null
// (Differenztest gegen asctime von msvcrt.dll; die statische CRT des Originals ist vermutet gleich), Namen englisch
// unabhängig vom Gebietsschema. Umrechnung der Zeit in Ortszeit ist Sache des Aufrufers.
std::string ctime_text(const std::tm& t);

// %f (6 Nachkommastellen) wie printf der MSVC-CRT, ohne Gebietsschema: genauer Dezimalwert, auf 17 gültige Stellen
// gerundet, dann auf 6 Nachkommastellen; beide Male bei '5' aufwärts (vom Betrag her). Nicht endlich ergibt
// "0.000000" (ABWEICHUNG, siehe platoon_file.cpp). Für die Einheitenzeile und Tests.
std::string format_crt_f6(float v);

}  // namespace restta::game_data
