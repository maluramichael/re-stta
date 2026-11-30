// Missionstexte missions/<m>/missiontext.<ext> (docs/engine/dateien-formate.md 2.5, 3.3; ki-missionen.md 2.7).
//
// Belege (Nvidia-Stand, Basis 0x400000):
// - mission_text_load_51e130: Pfad "missions/%s/missiontext.%s" 0x58af0c mit der Endung der aktiven Sprache, Log
//   "Opening mission text file: [%s]" 0x58aee8, Block mit 5 Zeigern (0x14 Byte) in der Reihenfolge der Abschnitte
//   "Objectives" 0x58aedc, "Briefing" 0x58aed0, "DeBriefing" 0x58aec4, "Story" 0x58aebc, "Time" 0x58aeb4.
// - Je Abschnitt: Puffer 10000 Byte (0x2710) leeren, ini_read_section(..., Rückruf 0x4038f0, max = 10), danach
//   "\n" (0x5604e8) anhängen und auf den Heap kopieren.
// - Rückruf path_append_nonempty_4038f0 / 0x4038fc: leerer Wert liefert 0 und beendet den Abschnitt; sonst wird "\n"
//   angehängt und danach der Wert, außer er ist genau "." (Absatzregel: "." ergibt nur den Zeilenumbruch, der Punkt
//   erscheint nicht). Rückgabe 1.
// - Wegen des Rückrufs endet ein Abschnitt am ersten leeren oder fehlenden Wert; die Grenze max = 10 von 0x403820
//   (mehr als 10 leere Werte) greift dadurch nie.
// - Abschnitts- und Schlüsselnamen ohne Groß-/Kleinschreibung (GetPrivateProfileStringA): die Dateien schreiben
//   "[objectives]", "[debriefing]", "[time]".
// - Folge: jeder Text beginnt mit "\n" (außer der Abschnitt ist leer: dann genau "\n") und endet mit "\n".
// - Fehlt die Datei, liefert die API für alles "": jeder Text ist "\n" (dateien-formate.md 3.6). missions/endgame hat
//   kein missiontext.ger.
// - ORIGINAL: Die .ger-Dateien der Installation haben leere Werte mitten in Abschnitten (z.B. [story] line2 in c1m1b);
//   das Original endet dort, die folgenden Zeilen erscheinen nie. Hier ebenso, gemeldet als mission_text.ignored.
//
// Farbcodes wie "^0", "^1" bleiben im Text (Deutung: Schrift). Kodierung cp1252 bleibt.
#pragma once

#include "core/files.h"
#include "core/result.h"
#include "game_data/locale.h"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace restta::game_data {

// Reihenfolge wie der Block in 0x51e130.
enum class MissionSection : uint8_t { Objectives = 0, Briefing = 1, Debriefing = 2, Story = 3, Time = 4 };
inline constexpr int kMissionSectionCount = 5;

// Abschnittsname, wie die Exe ihn sucht ("Objectives", "Briefing", "DeBriefing", "Story", "Time").
std::string_view mission_section_name(MissionSection s);

// Puffer je Abschnitt im Original (0x51e130, 0x2710 Byte einschließlich Nullbyte).
inline constexpr size_t kMissionTextBuffer = 10000;

struct MissionText {
    std::string objectives = "\n";
    std::string briefing = "\n";
    std::string debriefing = "\n";
    std::string story = "\n";
    std::string time = "\n";

    const std::string& section(MissionSection s) const;
    std::string& section(MissionSection s);
};

// Absatzregel von 0x4038fc: "\n" anhängen, dann value, außer value ist genau ".". value leer: nichts (der Aufrufer
// beendet dann den Abschnitt).
void append_mission_line(std::string& text, std::string_view value);

// "missions/<mission>/missiontext.<ext>" wie 0x58af0c.
std::string mission_text_path(std::string_view mission, Language l);

// Fehler: keiner der fünf Abschnitte vorhanden (kein einziger Datensatz; das Original zeigte dann fünf leere Texte).
// Diagnosen: mission_text.section (Abschnitt fehlt, Text bleibt "\n"), mission_text.ignored (Schlüssel, die das
// Original nicht liest: nach dem ersten leeren Wert oder kein line<n>), mission_text.long (Wert über 999 Zeichen
// gekürzt), mission_text.overflow (Text länger als der Puffer von 10000 Byte; ABWEICHUNG: Original überläuft den
// Stapel, hier bleibt der Text ganz).
Result<MissionText> parse_mission_text(std::string_view text, Diagnostics* diag = nullptr);

// Liest mission_text_path(mission, l) über fs. Fehler: Datei fehlt (das Original zeigte dann leere Texte; ein
// Aufrufer, der das nachbilden will, nimmt MissionText{}) oder parse_mission_text scheitert.
Result<MissionText> load_mission_text(const files::FileSystem& fs, std::string_view mission, Language l,
                                      Diagnostics* diag = nullptr);

}  // namespace restta::game_data
