// Datendateien der Einheiten (PLParser), gebunden über die F-Zeilen der Platzierung (mission/mission_files.h;
// docs/engine/ki-missionen.md 2.4).
//
// Belege (Nvidia-Stand, Basis 0x400000; Nachbau src/re/game/text_49.cpp):
// PLParser (plparse_keyword_492e40, string_next_token_492f40, plparse_commands_493060, plparse_scale_493570):
// - Zeilen über read_line_492df0 aus dem Dateiinhalt: bis '\n' oder Nullbyte, höchstens 0x100 Zeichen (der Rest einer
//   längeren Zeile ist die nächste Zeile), ein Nullbyte am Zeilenanfang beendet die Datei.
// - Schlüssel bis zum '=' gegen die Tabelle 0x56aef8 (21 Paare Name, Befehl) mit _strcmpi; Leerraum nach dem ersten
//   Zeichen und vor dem '=' (oder kein '=') ergibt Befehl -1, die Zeile wird übergangen. Leerraum VOR dem Schlüssel
//   gehört zum Schlüssel: unbekannt. Unbekannter Schlüssel: Logzeile "PLParser: Invalid command [%s] in placement
//   file [%s], UnitID=%d, Type=%d" 0x56b06c (mit dem Schlüssel, weil das '=' schon durch 0 ersetzt ist) und Ende der
//   Datei. Wert: erstes Wort hinter '=', Anführungszeichen fassen Leerraum ein und fallen weg; ein offenes
//   Anführungszeichen ergibt keinen Wert.
#pragma once

#include "core/result.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace restta::mission {

// Befehlsnummern der Schlüsseltabelle 0x56aef8 (Sprungtabelle 0x493514 in plparse_commands_493060).
enum class UnitDataKey : int32_t {
    User = 0,          // Nachricht 0x221 mit dem Text
    Rank = 1,          // +0x58
    AddWeapon = 2,     // gelesen, ohne Wirkung
    AddAmmo = 3,       // gelesen, ohne Wirkung
    Hp = 4,            // gelesen, ohne Wirkung
    Arm = 5,           // gelesen, ohne Wirkung
    Exp = 6,           // gelesen, ohne Wirkung
    AndFlagsC = 7,     // Bits in +0x18 löschen
    OrFlags = 8,       // Bits in +0x18 setzen
    ExcAndFlagsC = 9,  // +0x3c
    ExcOrFlags = 10,
    IncAndFlagsC = 11,  // +0x38
    IncOrFlags = 12,
    ProfileId = 13,        // Nachricht 0x222
    Label = 14,            // Bezeichner +0x100 (0x49b310)
    Name = 15,             // "%d %d" 0x56b0b8, Nachricht 0x223
    Grade = 16,            // gelesen, ohne Wirkung
    SetDormant = 17,       // Wahrheitswert, Nachricht 0x225
    DormantActivity = 18,  // Nachricht 0x226
    Visible = 19,          // Wahrheitswert, Nachricht 0x228
    HpScale = 20,          // "%f"; in 0x493060 nur gelesen, angewandt von plparse_scale_493570
};
inline constexpr int kUnitDataKeyCount = 21;

// Eintrag der Schlüsseltabelle 0x56aef8 (8 Byte: Zeiger auf den Namen, Befehlsnummer).
struct UnitDataKeyName {
    std::string_view name;
    int32_t command = 0;
};
std::span<const UnitDataKeyName> unit_data_keys();

// Eine erkannte Zeile in Dateireihenfolge.
struct UnitDataCommand {
    UnitDataKey key = UnitDataKey::User;
    std::optional<std::string> value;  // erstes Wort hinter '=' ohne Anführungszeichen; nullopt ohne Wert
    int line = 0;
};

// Wirkung mehrerer AndFlagsC/OrFlags-Zeilen auf ein Flagwort: neu = (alt & keep) | set.
struct FlagEdit {
    uint32_t keep = 0xffffffffu;
    uint32_t set = 0;
    uint32_t apply(uint32_t flags) const { return (flags & keep) | set; }
    bool operator==(const FlagEdit&) const = default;
};

struct UnitData {
    std::vector<UnitDataCommand> commands;  // alle erkannten Zeilen bis zum Ende bzw. zum unbekannten Schlüssel
    // Wirkung nach plparse_commands_493060 (je Feld die letzte wirksame Zeile):
    std::optional<std::string> user;                  // 0x221
    std::optional<int32_t> rank;                      // +0x58 (atoi)
    FlagEdit flags_18;                                // AndFlagsC, OrFlags
    FlagEdit flags_3c;                                // ExcAndFlagsC, ExcOrFlags
    FlagEdit flags_38;                                // IncAndFlagsC, IncOrFlags
    std::optional<int32_t> profile_id;                // 0x222
    std::optional<std::string> label;                 // +0x100
    std::optional<std::pair<int32_t, int32_t>> name;  // 0x223, zwei Textnummern
    std::optional<bool> dormant;                      // 0x225
    std::optional<int32_t> dormant_activity;          // 0x226
    std::optional<bool> visible;                      // 0x228
    // Faktor für +0x84 nach plparse_scale_493570, nullopt: keine Wirkung. ORIGINAL: Gültig ist ein Wert mit
    // 0 < f < 100 (0x55c324, 0x55c318); ist einmal ein gültiger gelesen, multipliziert das Original am Ende mit dem
    // zuletzt gelesenen Wert, auch wenn der ungültig war.
    std::optional<float> hp_scale;
    bool stopped = false;  // unbekannter Schlüssel hat das Lesen beendet
};

// Liest den Dateiinhalt (Bytes wie auf der Platte) nach plparse_commands_493060 und plparse_scale_493570.
// Fehler: keiner. Diagnosen mit Zeile: plparser.invalid (Logzeile 0x56b06c ohne Datei, Einheit und Typ, die kennt
// nur der Aufrufer; das Original schreibt sie zweimal, aus 0x493060 und 0x493570), plparser.skipped (Zeile mit '='
// übergangen, weil Leerraum vor dem '=' steht, z.B. "Rank = 7"; Zeilen ohne '=' sind Kommentare und bleiben ohne
// Diagnose), plparser.no_value (bekannter Schlüssel ohne Wert, ohne Wirkung; bei User ABWEICHUNG: das Original
// ruft dann string_next_token_492f40 mit Nullzeiger und stürzt ab), plparser.bad_value (Wahrheitswert weder true
// noch false, Name ohne zwei Zahlen: ABWEICHUNG, das Original reicht einen nicht beschriebenen Stapelwert weiter),
// plparser.long_line (Zeile über 0x100 Zeichen, der Rest gilt als nächste Zeile).
Result<UnitData> parse_unit_data(std::string_view text, Diagnostics* diag = nullptr);

}  // namespace restta::mission
