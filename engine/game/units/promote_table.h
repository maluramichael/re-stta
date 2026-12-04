// Beförderungswerte aus units/st_promote.txt (docs/engine/objekte-einheiten.md 2.4, Parserteil von E4;
// docs/engine/dateien-formate.md 2.6). Lader im Original: promote_table_load 0x4aff40 (Aufruf aus
// global_5b7b3c_reload_4aed70), Tabelle 0x5b7a00 mit 9 x 7 float. Nutzer: promote_apply_levels_4ae720.
// Stufentabelle, Höchstzahlen, apply_ranks und debrief gehören später nach progression.h (E4).
#pragma once

#include "core/files.h"
#include "core/result.h"

#include <array>
#include <string_view>

namespace restta::game::units {

inline constexpr int kPromoteRanks = 8;    // Zeilen in der Datei, Ränge 1 bis 8
inline constexpr int kPromoteColumns = 7;  // sieben Soldatenwerte

// Spalten in der Reihenfolge des Soldatenblocks +0x5c (promote_apply_levels_4ae720).
enum class PromoteColumn : int { Str, Acc, Range, Hp, Spd, Psi, Arm };

struct PromoteTable {
    // Zeile r = Zuwachs beim Erreichen von Rang r. Zeile 0 bleibt 0 (wie 0x5b7a00).
    std::array<std::array<float, kPromoteColumns>, kPromoteRanks + 1> rows{};

    // Zuwachs für Rang r; außerhalb 0..8 alles 0.
    const std::array<float, kPromoteColumns>& gain(int rank) const;
    float gain(int rank, PromoteColumn c) const { return gain(rank)[static_cast<size_t>(c)]; }
};

// Acht Mal fscanf("%f %f %f %f %f %f %f") wie 0x4aff40; Zeilenumbrüche zählen als Leerraum, die Zeilen der Datei
// müssen also nicht genau sieben Zahlen tragen. Fehlt eine Zahl: Fehler (Logzeile des Originals
// "Error reading promotion file!"). Rest nach der 56. Zahl geht als Diagnose nach diag.
Result<PromoteTable> parse_promote(std::string_view text, Diagnostics* diag = nullptr);

// units/st_promote.txt (0x56dc9c, Modus "rt") über die Dateischicht.
// ABWEICHUNG: Fehlt die Datei, stürzt das Original ab (fscanf auf NULL). Hier kommt ein Fehler zurück; der Aufrufer
// schreibt ihn ins Log und nimmt PromoteTable{} (Beförderung ohne Zuwachs).
Result<PromoteTable> load_promote(const files::FileSystem& fs, Diagnostics* diag = nullptr);

}  // namespace restta::game::units
