// Attributtabelle der Einheitentypen aus units/st_db_attr.txt (docs/engine/objekte-einheiten.md 2.2, 3.1;
// docs/engine/dateien-formate.md 2.6).
//
// Im Original lesen zwei Lader dieselbe Datei mit demselben Format 0x56b428:
// - fn_4b0980 (Aufruf aus global_5b7b3c_reload_4aed70): Tabelle für Platoon und Ausrüstung, speichert keine Verweise.
// - unit_db_attr_load_495990 (Aufruf aus der Nachrichtenfunktion 0x497f50 des Einheitenverwalters, src/re/game/
//   text_w24_6.cpp): Tabelle mgr+0xa0, hängt die Verweise an +0x84 an; daraus legt uniman_create_unit_497420 die
//   Kinder an (Waffe des Bugs, Munition der Waffe).
// Beide Tabellen haben dieselben Werte. Dieser Parser liefert sie einmal, mit den Verweisen wie 0x495990.
#pragma once

#include "core/files.h"
#include "core/result.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace restta::game::units {

// Typindex 0..213, -1 = keiner. Gehört später in den Typkatalog (unit_types.h, Paket E1, gesperrt).
using TypeId = int16_t;
inline constexpr int kTypeCount = 214;  // 0xd6, Schleife am Ende von 0x495990, Tabelle 0x8268 = 214 * 0x9c Byte

// Format 0x56b428 hat 37 Umwandlungen: 28 Wertespalten, Flagspalte, 8 Verweise. Weniger als 29 Treffer beenden
// das Lesen (cmp eax, 0x1d in fn_4b0980).
inline constexpr int kAttrMinFields = 29;
inline constexpr int kAttrMaxLinks = 8;
inline constexpr int kAttrMaxFields = kAttrMinFields + kAttrMaxLinks;

// Typflags (Satz +0x94, Spalte 29). Belegt bzw. vermutet laut objekte-einheiten.md 2.2.
enum AttrFlag : uint32_t {
    kFlagPlayerItem = 0x1,       // mit kFlagWeapon: vom Spieler ausrüstbar ((f & 9) == 9, row_check_4b1050)
    kFlagSuit = 0x4,             // Anzug (unit_slot_assign_4aeec0)
    kFlagWeapon = 0x8,           // Waffe, Quelle von Schaden (fn_4a5280)
    kFlagSpecialist = 0x10,      // Spezialist (0x4aeec0, 0x4b0ff0)
    kFlagAmmo = 0x40,            // Munition (vermutet, alle Munitionszeilen)
    kFlagProjectile = 0x80,      // Geschoss, Quelle von Schaden (fn_4a5280)
    kFlagInstantDamage = 0x100,  // Schaden sofort, nicht geteilt (fn_4a5280)
    kFlagMark400 = 0x400,        // bei Quelle und Ziel: Kennzeichen im Schadenssatz (fn_4a5280, Bedeutung offen)
    kFlagFx800 = 0x800,          // gemeinsame Bits lösen Effektnachrichten 0x1c15, 0x1c14, 0x1c13 aus (fn_4a5280)
    kFlagFx1000 = 0x1000,
    kFlagFx2000 = 0x2000,
    kFlagTerran = 0x10000,       // Terraner (fn_4a5280)
    kFlagArachnid = 0x20000,     // Arachniden (fn_4a5280)
};

// Spalten 10 bis 28 (Kopfzeile der Datei), Satz +0x38 bis +0x80, in Dateireihenfolge. Namen aus der Kopfzeile;
// Bedeutung laut objekte-einheiten.md 2.2, wo nichts steht, ist sie offen.
struct AttrStats {
    float acc = 0;      // Spalte 10 ACC, +0x38: Treffsicherheit (copy_fields_38_to_block_4b1430)
    float mor = 0;      // Spalte 11 MOR, +0x3c: Moral, nicht in den Soldaten kopiert
    float arm = 0;      // Spalte 12 ARM, +0x40: Panzerung; Waffen: Schaden an der Panzerung (negativ, fn_4a5280)
    float hp = 0;       // Spalte 13 HP, +0x44: Gesundheit; Waffen: Schaden an der Gesundheit (negativ)
    float range = 0;    // Spalte 14 RANGE, +0x48: Reichweite; Waffen: Radius des Schadensabfalls
    float psi = 0;      // Spalte 15 PSI, +0x4c
    float spd = 0;      // Spalte 16 SPD, +0x50: Tempo; Waffen: Teiler des Schadens je Treffer
    float str = 0;      // Spalte 17 STR, +0x54: Stärke; Waffen: Rückstoß beim Ziel
    float ammo = 0;     // Spalte 18 AMMO, +0x58: Munitionsverbrauch (vermutet)
    float mass = 0;     // Spalte 19 MASS, +0x5c (vermutet Masse)
    float force = 0;    // Spalte 20 FORCE, +0x60 (vermutet Kraft)
    float size = 0;     // Spalte 21 SIZE, +0x64 (vermutet Größe)
    float ru = 0;       // Spalte 22 RU, +0x68, offen
    float nhr = 0;      // Spalte 23 NHR, +0x6c, vermutet Drehrate
    float nhl = 0;      // Spalte 24 NHL, +0x70, vermutet Drehrate
    float intel = 0;    // Spalte 25 INT, +0x74, offen
    float gnt = 0;      // Spalte 26 GNT, +0x78, offen
    float ability = 0;  // Spalte 27 ABILITY, +0x7c, offen
    float arrival = 0;  // Spalte 28 ARRIVAL, +0x80, offen
};
inline constexpr int kAttrStatCount = 19;

struct AttrRecord {
    TypeId id = -1;               // Spalte 1 Type, +0x00
    int operator_kind = 0;        // Spalte 2 Operator, +0x14: 1, 2 oder 4, Bedeutung offen
    int rank = 0;                 // Spalte 3 RANK, +0x18: Ausbaustufe 0/1 (pow_path_numbered_49b7f0)
    int grade_needed = 0;         // Spalte 4 Grade Needed, +0x1c: Mindeststufe zum Ausrüsten (row_check_4b1050)
    int experience_value = 0;     // Spalte 5 Experience Value, +0x24, Verwendung offen
    int num_clips = 0;            // Spalte 6 NumClips, +0x28 (vermutet Magazine)
    int num_harness_clips = 0;    // Spalte 7 NumHarnessClips, +0x2c (vermutet Magazine mit Kampfgeschirr)
    float context_value = 0;      // Spalte 8 ContextSensitiveValue, +0x30: Munition: Preis (0x46d0d0)
    int class_index = 0;          // Spalte 9 Class, +0x34: Anzüge: Stufe für die Tragfähigkeit (0x4b0ff0)
    AttrStats stats;              // Spalten 10 bis 28
    uint32_t flags = 0;           // Spalte 29, +0x94: Bitmaske AttrFlag
    std::vector<TypeId> links;    // Spalten 30 bis 37, Liste +0x84 (nur 0x495990): Kindtypen
};

struct AttrTable {
    std::array<AttrRecord, kTypeCount> rows{};
    std::array<bool, kTypeCount> present{};

    // Satz der Kennung; außerhalb 0..213 oder nicht belegt ein leerer Satz (Kennung -1).
    const AttrRecord& operator[](TypeId id) const;
    // nullptr, wenn nicht belegt.
    const AttrRecord* find(TypeId id) const;
    int count() const;  // Zahl der belegten Sätze
};

// Liest den Dateiinhalt nach den Regeln von fn_4b0980 (Verweise wie 0x495990):
// - Zeilen enden nur an '\n'; '\r' bleibt in der Zeile und zählt als Leerraum.
// - Zeilen, die irgendwo "//" enthalten, werden übersprungen (strstr, 0x563db0).
// - Eine Zeile ohne ein einziges Byte (auch das Dateiende) beendet das Lesen.
// - Weniger als 29 Felder im Format 0x56b428 beenden das Lesen.
// - Neue Kennung (ungleich der Vorzeile) belegt den Satz neu; gleiche Kennung wie die Vorzeile überschreibt die
//   Werte, behält die Flags und hängt die Verweise an. Höchstens 8 Verweise je Zeile.
// - Flagspalte als uint32 (siehe attr_table.cpp, Format 0x56b428).
// Fehler nur, wenn kein einziger Satz gelesen wurde. Auffälligkeiten gehen nach diag.
Result<AttrTable> parse_db_attr(std::string_view text, Diagnostics* diag = nullptr);

// units/st_db_attr.txt (0x56b4b0) über die Dateischicht lesen und parsen.
Result<AttrTable> load_db_attr(const files::FileSystem& fs, Diagnostics* diag = nullptr);

namespace detail {

// Leser nach den Regeln der %d- und %f-Umwandlung im Einlesekern der statisch gelinkten MSVC-CRT (crt_input_54fe69,
// hinter sscanf 0x54d6d9 und fscanf 0x54e84a; Nachbau src/re/game/crt_54.cpp). Gemeinsam für die drei Tabellen.
// Später durch data/scan.h (Paket w2-ini) ersetzbar.
class CrtScanner {
public:
    enum class Got { Value, Mismatch, End };

    explicit CrtScanner(std::string_view text) : text_(text) {}
    // %d: Leerraum, Vorzeichen, Dezimalziffern. Ohne Überlaufprüfung, Rechnung modulo 2^32 (Bitmuster).
    Got scan_int(uint32_t& out);
    // %f: Leerraum, Vorzeichen, Ziffern, Dezimalpunkt, Ziffern, Exponent nach mindestens einer Ziffer.
    Got scan_float(float& out);
    void skip_space();
    bool at_end();  // nur noch Leerraum
    size_t pos() const { return pos_; }

private:
    int peek() const { return pos_ < text_.size() ? static_cast<unsigned char>(text_[pos_]) : -1; }
    std::string_view text_;
    size_t pos_ = 0;
};

}  // namespace detail

}  // namespace restta::game::units
