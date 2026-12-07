// Missions-Auswahl missions/<m>/interface.txt (docs/engine/dateien-formate.md 2.8, P9; ki-missionen.md 2.8).
//
// Belege (Nvidia-Stand, Basis 0x400000):
// - mission_interface_file_read_52b5d0: Pfad "missions/%s/interface.txt" 0x58cb80, Log "Opening interface file: [%s]"
//   0x58cb60 und "Closing interface file: [%s]" 0x58cb0c; vorher die 214 Einträge zu 0x1c Byte an +0, +4, +0xc, +0x14
//   genullt. Dann fünfmal ini_read_section(..., max = -1) in dieser Reihenfolge:
//     "bugs" 0x58cb58       briefing_set_0_52b6d0           Zeile = Typname, Eintrag +0 = 1
//     "tech" 0x58cb50       briefing_unit_line_52b720       "%s %d" 0x58cc24, +4 = 1, +8 = Zahl
//     "mandatory" 0x58cb44  briefing_read_mandatory_52b7a0  "%s %d", +0xc = 1, +0x10 = Zahl
//     "excluded" 0x58cb38   briefing_set_14_52b850          Zeile = Typname, +0x14 = 1
//     "visitors" 0x58cb2c   briefing_set_18_52b8a0          Zeile = Typname, +0x18 = 1
// - Jeder Rückruf liefert 0 bei leerem Wert: der Abschnitt endet am ersten leeren oder fehlenden Wert (mit max = -1
//   zählt 0x403820 keine leeren Werte).
// - Typname über unit_type_index_by_name_49b890 (_strcmpi über den Typkatalog). Unbekannt: bt_fatal mit 0x58cb9c
//   (bugs), 0x58cbe0 (tech), 0x58cc2c (mandatory), 0x58cca8 (excluded), 0x58ccf0 (visitors) und Rückgabe 0, der
//   Abschnitt endet dort. mandatory mit weiblichem Typ (Flag 2 an +0x94 der Attributtabelle 0x5b7b3c): bt_fatal
//   0x58cc74, der Eintrag bleibt gesetzt und das Lesen geht weiter.
// - Abschnittsnamen ohne Groß-/Kleinschreibung (GetPrivateProfileStringA). In der Installation gibt es 24 Dateien
//   (missions/endgame hat keine).
//
// Dieser Parser lässt Typnamen Text (architektur.md 2, game_data hängt nicht an der Spiellogik). Die Wirkung auf die
// Typen bildet resolve_mission_interface über game_data::UnitTypeLookup nach; die Prüfung auf weibliche Typen braucht
// die Attributtabelle und bleibt dem Aufrufer.
#pragma once

#include "core/files.h"
#include "core/result.h"
#include "game_data/unit_type_lookup.h"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace restta::game_data {

// Zeile aus tech oder mandatory ("%s %d").
struct InterfaceUnit {
    std::string type;
    int32_t count = 0;
    bool operator==(const InterfaceUnit&) const = default;
};

struct MissionInterface {
    std::vector<std::string> bugs;         // erwartete Gegner (Bedeutung des Felds +0 vermutet)
    std::vector<InterfaceUnit> tech;       // Ausrüstung mit Zahl (vermutet Höchstmenge im Ausrüstungsbildschirm)
    std::vector<InterfaceUnit> mandatory;  // Pflichteinheiten mit Zahl
    std::vector<std::string> excluded;
    std::vector<std::string> visitors;  // Installation: 4 Zeilen (c2m3, c2m6, c2m7, c3m5), sonst leer
};

// "missions/<mission>/interface.txt" wie 0x58cb80.
std::string mission_interface_path(std::string_view mission);

// Je Abschnitt Zeilen line0, line1, ... bis zur ersten leeren oder fehlenden (wie 0x52b5d0). Ein fehlender Abschnitt
// ist leer (wie im Original, keine Meldung).
// Fehler: keiner der fünf Abschnitte vorhanden (kein einziger Datensatz).
// Diagnosen: interface.count (tech/mandatory ohne lesbare Zahl, Zahl 0; ABWEICHUNG: das Original übernimmt den
// uninitialisierten Stapelwert), interface.name_long (Typname über 255 Zeichen; ABWEICHUNG: Original überläuft den
// Puffer von 0x100 Byte in 0x52b720/0x52b7a0), interface.ignored (Schlüssel, die das Original nicht liest: nach dem
// ersten leeren Wert oder kein line<n>), interface.long (Wert über 999 Zeichen gekürzt).
Result<MissionInterface> parse_mission_interface(std::string_view text, Diagnostics* diag = nullptr);

// Liest mission_interface_path(mission) über fs. Fehler: Datei fehlt (Original: GetPrivateProfileStringA liefert
// überall "", die Auswahl bleibt leer; wer das will, nimmt MissionInterface{}) oder der Parser scheitert.
Result<MissionInterface> load_mission_interface(const files::FileSystem& fs, std::string_view mission,
                                                Diagnostics* diag = nullptr);

// Wirkung der Datei auf die 214 Typen (Eintrag zu 0x1c Byte im Original, Feldnamen nach Abschnitt).
struct InterfaceEntry {
    bool bug = false;             // +0
    bool tech = false;            // +4
    int32_t tech_count = 0;       // +8 (vom Original vor dem Lesen nicht genullt; hier 0)
    bool mandatory = false;       // +0xc
    int32_t mandatory_count = 0;  // +0x10 (vom Original nicht genullt; hier 0)
    bool excluded = false;        // +0x14
    bool visitor = false;         // +0x18 (vom Original nicht genullt; hier false)
};
using InterfaceTable = std::array<InterfaceEntry, kUnitTypeCount>;

// Typnamen wie die Rückrufe von 0x52b5d0 auflösen: unbekannter Name beendet seinen Abschnitt (Diagnose
// interface.unknown mit der Kennung der Originalmeldung, z.B. "0x58cb9c"). Doppelte Namen setzen den Eintrag erneut
// (bei tech/mandatory gilt die letzte Zahl).
// ABWEICHUNG: +8, +0x10 und +0x18 nullt das Original nicht (Reste der vorigen Mission bleiben), hier ist alles 0.
InterfaceTable resolve_mission_interface(const MissionInterface& mi, const UnitTypeLookup& types,
                                         Diagnostics* diag = nullptr);

}  // namespace restta::game_data
