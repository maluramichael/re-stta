// Datendateien der Bugs, gebunden über die F-Zeilen der Platzierung (mission/mission_files.h;
// docs/engine/ki-missionen.md 2.5).
//
// Belege (Nvidia-Stand, Basis 0x400000; Nachbau src/re/game/text_43.cpp, text_43_w152.cpp):
// parse_state_lines_43e670 aus der Nachrichtenfunktion der Bugs bug_message_431da0, Nachricht 0x12c, und fn_43dec0
// (Ablauf per dumpbin geprüft): Byte für Byte in Kleinbuchstaben, Zeile bis '\n' oder Dateilänge, JEDE Zeile wird
// ausgewertet (auch leere), Schlüssel per Präfix aus der Tabelle 0x564658 (7 Zeiger), unbekannt: Logzeile "Fail to
// recognise string: %s\nin(bughole:stBugHole_PlaceStringParsing)" 0x564734.
#pragma once

#include "core/result.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace restta::mission {

// Schlüssel der Tabelle 0x564658 in Tabellenreihenfolge ("//", "state", "group", "group_dist", "aggression",
// "psi_level", "brain_bughole_group").
inline constexpr int kBugDataKeyCount = 7;
std::span<const std::string_view> bug_data_keys();

// Gehirn-Typen für brain_bughole_group (fn_43dec0 prüft den Typ +0x1c der Einheit auf 0xd und 0xe).
constexpr bool bug_type_has_brain(int type) {
    return type == 0xd || type == 0xe;
}

struct BugData {
    std::optional<int32_t> state;  // +0x18, nur 1 oder 2 (letzte gültige Zeile)
    // Je group-Zeile ein Gruppenschlüssel (keyed_list_add_49b340), der letzte steht in +0xb8. ORIGINAL: Wegen des
    // Präfixvergleichs trifft "group_dist = 10" schon "group" und liest 10 als Gruppe; Eintrag 3 (group_dist,
    // Radius +0xbc) wird nie erreicht.
    std::vector<int32_t> groups;
    // +0x54 aus aggression und psi_level (beide schreiben dasselbe Feld, die letzte Zeile gewinnt).
    std::optional<int32_t> level_54;
    std::optional<int32_t> psi_level;  // letzter psi_level, höchstens 5 (setzt zusätzlich Werte am Gehirnobjekt)
    std::optional<int32_t> brain_bughole_group;  // +0x30c am Gehirnobjekt, nur bei Gehirn-Typen
};

// Liest den Dateiinhalt nach parse_state_lines_43e670 und fn_43dec0 für eine Einheit vom Typ unit_type (der Typ
// entscheidet über brain_bughole_group). Fehler: keiner. Diagnosen mit Zeile: bug.unknown (Logzeile 0x564734, auch
// für Leerzeilen und das leere Stück hinter dem letzten '\n'), bug.not_brain (0x5646e4), bug.parse_failed
// (0x5646bc), bug.no_effect (zu wenige sscanf-Felder bei state, group, psi_level: ABWEICHUNG, das Original nimmt
// einen nicht beschriebenen Stapelwert; bei state und aggression: ohne Wirkung wie im Original), bug.radix (%i mit
// führender 0, hier dezimal gelesen).
Result<BugData> parse_bug_data(std::string_view text, int unit_type, Diagnostics* diag = nullptr);

// Bugs im Sinne der Datendateien: Typen 13 bis 28 (BUG_BRAIN bis BUG_PSYCHO_WORKER, Kategorien in
// game/units/type_catalog.h). Dass genau diese über bug_message_431da0 laufen, ist vermutet.
constexpr bool bug_type_reads_bug_data(int type) {
    return type >= 13 && type <= 28;
}

}  // namespace restta::mission
