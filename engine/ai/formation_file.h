// Formationen-Datei formations.txt im Spielordner (docs/engine/ki-missionen.md 2.10, Arbeitspaket P7, Parserteil).
//
// Belege (Nvidia-Stand): UNIMAN entry_89_message_497f50 schickt sich beim Anlegen Nachricht 0x12d mit "formations.txt"
// (0x56b880); der Leser steht im selben Rumpf ab 0x4991cc:
// - fopen "r", Zeilen über file_read_line_497ef0 (nur '\n' trennt, höchstens 255 Zeichen, Rest der Zeile entfällt).
// - Ein Puffer mit 0x28 = 40 Plätzen zu 0x20 Byte, einmal vor der Datei vorbelegt (0x4991fc): Blickrichtung (0,-1,0),
//   Versatz (0,0,0), +0x18 = -1.
// - Je Zeile der Reihe nach sscanf mit " [ %s ] " (0x56b7fc, 1 Feld: neuer Abschnitt), " Orientation [ %d ] = ( %f , %f
// ,
//   %f) " (0x56b7d4, 4 Felder), " Offset [ %d ] = ( %f , %f , %f) " (0x56b7b0, 4 Felder), " Count = %d " (0x56b7a0).
// - Beim nächsten Abschnitt und am Dateiende: named_array_add_499cd0(Name, Count, Count, Puffer) kopiert die ersten
// Count
//   Plätze des gemeinsamen Puffers.
// - Danach je Formation (0x4994ec): Logzeile "Formation %s loaded" (0x56b770), Blickrichtungen normieren
//   (vec3_normalize_53ca50), Versätze relativ zu Platz 0 (siehe prepare_formation).
// Die Formationen Prog_0 ... Prog_9 legt derselbe Rumpf ohne Datei an; sie gehören nicht hierher.
#pragma once

#include "core/files.h"
#include "core/math.h"
#include "core/result.h"

#include <string>
#include <string_view>
#include <vector>

namespace restta::ai {

inline constexpr int kFormationSlots = 40;  // Puffergröße 0x28 im Leser (0x4991fc)

struct FormationSlot {
    vec3 orientation{0.0f, -1.0f, 0.0f};  // Vorbelegung 0x4991fc
    vec3 offset{};
};

struct Formation {
    std::string name;          // Text aus "[ Name ]" (sscanf %s: bis zum ersten Leerraum)
    int count = 0;             // Count dieses Abschnitts oder, ohne Count-Zeile, der zuletzt gelesene Wert
    bool count_given = false;  // Count-Zeile steht in diesem Abschnitt
    // Die ersten count Plätze des gemeinsamen Puffers beim Abschluss des Abschnitts, wie 0x499cd0 sie kopiert.
    std::vector<FormationSlot> slots;
    // Indizes aus den Klammern in Dateireihenfolge (die Datei schreibt sie nicht sortiert, z.B. Offset[ 4] vor [ 3]).
    std::vector<int> offset_indices;
    std::vector<int> orientation_indices;
    int line = 0;  // Zeile der Abschnittsüberschrift (1-basiert)
};

struct FormationFile {
    std::vector<Formation> formations;  // Reihenfolge wie in der Datei

    const Formation* find(std::string_view name) const;  // genaue Schreibung
};

// Liest die Datei wie der Leser ab 0x4991cc. Diagnosen (Zeile, Kennung, Text):
//   formation.index    Index außerhalb 0..39 (übergangen; Original schreibt ohne Prüfung über den Puffer hinaus)
//   formation.count    Count unter 0 oder über 40 (auf 0..40 begrenzt; Original kopiert über den Puffer hinaus)
//   formation.orphan   Orientation-, Offset- oder Count-Zeile vor dem ersten Abschnitt (wirkt wie im Original auf
//                      den gemeinsamen Puffer, also auf die erste Formation)
//   formation.line     sonstige nicht leere Zeile (übergangen)
//   formation.long     Zeile über 255 Zeichen (gekürzt wie file_read_line_497ef0)
// Die Logzeile "Formation %s loaded" schreibt der Aufrufer je Eintrag von formations.
// Fehler nur, wenn kein einziger Abschnitt "[ Name ]" gelesen wurde. Signatur wie alle Parser (architektur.md 9).
Result<FormationFile> parse_formation_file(std::string_view text, Diagnostics* diag = nullptr);

// formations.txt im Spielordner (0x56b880) über die Dateischicht lesen und parsen. Bytes wie gelesen: CR vor LF
// zählt beim Lesen als Leerraum; das Original öffnet mit "r" (Textmodus), das ändert nur die Grenze von 255 Zeichen.
Result<FormationFile> load_formation_file(const files::FileSystem& fs, Diagnostics* diag = nullptr);

// Wie die Schleife ab 0x4994ec nach dem Laden: Blickrichtung jedes Platzes auf Länge 1 bringen (Länge 0 bleibt, wie
// vec3_normalize_53ca50), Versatz jedes Platzes minus Versatz von Platz 0. Ohne Plätze keine Wirkung.
void prepare_formation(Formation& formation);

}  // namespace restta::ai
