// Missionsdateien eines Einsatzes: Platzierung missions/<m>/placement.txt, Datendateien der Einheiten (PLParser) und
// der Bugs, dazu alle Wanzenloch-Dateien (docs/engine/ki-missionen.md 2.1, 2.3 bis 2.5, Arbeitspaket P4; Missionstexte
// und interface.txt liegen in game_data, architektur.md 12). Die Einheiten selbst legt erst Welle 6 an; hier entstehen
// nur benannte Strukturen mit den Eigenheiten des Originals.
//
// Belege (Nvidia-Stand, Basis 0x400000; Nachbau src/re/game/text_48.cpp, text_49.cpp, text_43.cpp, text_43_w152.cpp):
//
// placement_file_import_487a90 (naked asm im Nachbau, Ablauf gegen die Exe geprüft):
// - Pfad "missions/%s/placement.txt" 0x56a6dc mit dem Levelnamen (+4), Logzeile "Importing placement file: [%s]..."
//   0x56a820, fopen mit "rb" 0x560a74: '\r' bleibt in der Zeile (zählt für sscanf als Leerraum), 0x1a beendet nichts.
//   Fehlt die Datei, kehrt die Funktion ohne Meldung zurück (c1m1a und endgame haben keine).
// - Zeilen liest read_line_48bf30: bis '\n' (ohne Längengrenze); endet die Datei vor einem '\n', liefert sie 0 und
//   die angefangene Zeile wird nicht mehr ausgewertet.
// - Zeilenart: sscanf(" %c") 0x56a818 in eine Variable, die über die Zeilen erhalten bleibt; Byte - 'A' über die
//   Bytetabelle 0x487f24 (16 Einträge für 'A' bis 'P'): A 0, C 1, F 2, I 3, P 4, sonst 5 (übergangen). Alles außerhalb
//   'A' bis 'P' (Kommentar '#', Kleinbuchstaben) wird übergangen.
//   A: bt_fatal "ST_PLACEMENT_LINE_APPENDAGE not implemented yet!" 0x56a6f8 (0x531f30: mit aktivem Log Abbruch, sonst
//      läuft es weiter, docs/grundbibliothek.md).
//   C: " %c %s %d %d %d %d " 0x56a7f4, nur mit 6 Feldern: Spieler anlegen (Nachricht 0x124 mit dem Namen), dessen +8
//      kommt in die Spielertabelle (32 Plätze, vorher genullt) an Platz lowest_set_bit(erste Zahl) (0x53c5e0, -1 bei
//      0).
//   F: " %c %s " 0x56a7ec, nur mit 2 Feldern: Name merken, Merker setzen (kein Bezug auf eine P-Zeile).
//   I: " %c %d %d %d " 0x56a808, gelesen und nicht genutzt.
//   P: Zuerst wird eine wartende Einheit der vorigen P-Zeile angelegt (mit dem gemerkten F-Namen, wenn der Merker
//      gesetzt ist; danach Merker gelöscht). Dann " %c %s %d ( %f , %f , %f ) ( %f , %f, %f )" 0x56a7c0; unter 9
//      Feldern bt_message "Could not open placed unit, LINE=[%s]" 0x56a72c (also NICHT bei fehlender Datendatei;
//      ki-missionen.md 7 Frage 9). Blickrichtung: z = 0, normieren (0x53ca50), Länge 0 ergibt (1, 0, 0). Spieler aus
//      der Tabelle an Platz lowest_set_bit(Maske), Typ über unit_type_index_by_name_49b890 (_strcmpi). Typ mit Flag
//      0x80 im Attributsatz (+0x94, Geschoss): Logzeile "Placement file loader: Ignoring projectile type \"%s\""
//      0x56a788, keine Einheit. Typ 8, 0x22, 0x3f, 0x4f, 0xc6, 0xc7 (Bytetabelle 0x487f3c für Typ - 8, 0xc0 Einträge):
//      Logzeile "Placement file loader: Ignoring unit type: \"%s\"" 0x56a754, keine Einheit. Sonst wartet die
//      Einheit bis zur nächsten P-Zeile oder zum Dateiende.
// - Anlegen: Datendatei über find_or_load_by_name_487470 (Liste 0x5b2450, Vergleich strncmp mit 0x104 Zeichen, also
//   genaue Schreibung; ganze Datei binär über CreateFileA; fehlt sie, gibt es keine Meldung und die Einheit hat
//   keine Daten), Einheit über dispatch_113_49ade0, dabei bei vorhandenen Daten plparse_commands_493060
//   (uniman_create_unit_497420), dann (nur innerhalb der Schleife, nicht für die letzte Einheit am Dateiende)
//   plparse_scale_493570, dann Bindung des Namens an die Einheit (list_5b2458_entry_set_487560).
//
// PLParser der Datendateien: mission/unit_data_file.h; Bug-Datendateien: mission/bug_data_file.h.
#pragma once

#include "core/files.h"
#include "core/math.h"
#include "core/result.h"
#include "game_data/unit_type_lookup.h"
#include "mission/bug_data_file.h"
#include "mission/bughole_file.h"
#include "mission/level_table.h"
#include "mission/unit_data_file.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mission {

// placement.txt

// I-Zeile (Schreiber 0x4876c0: Einheiten, belegte Spieler, größte Einheitenkennung). Vom Leser nicht genutzt.
struct PlacementInfo {
    int32_t units = 0;
    int32_t players = 0;
    int32_t max_unit_id = 0;
    int line = 0;
};

// C-Zeile. Feldnamen nach dem Schreiber 0x4876c0 (Felder des Spielereintrags); belegt ist nur die erste Zahl als
// Kennung und Platzmaske (Human 1, Computer 2).
struct PlacementPlayer {
    std::string name;
    int32_t id = 0;  // +0x08, zugleich Platzmaske (Platz = niedrigstes gesetztes Bit)
    int32_t unknown_14 = 0;
    int32_t unknown_18 = 0;
    int32_t unknown_1c = 0;
    int slot = -1;  // lowest_set_bit(id), -1 bei 0
    int line = 0;
};

struct PlacementUnit {
    std::string type_name;    // wie in der Datei
    int type = -1;            // Index über UnitTypeLookup
    uint32_t owner_mask = 0;  // 1 Mensch, 2 Computer
    int player = -1;          // Index in Placement::players (letzte C-Zeile dieses Platzes), -1 ohne
    vec3 position;
    vec3 facing;           // wie gelesen; wirksam ist placement_facing(facing)
    std::string data_ref;  // F-Verweis wie in der Datei (".\\MISSIONS\\C1M7\\Zim_Data.txt"), leer ohne
    int data_file = -1;    // Index in MissionFiles::data_files (nur load_mission_files), -1 ohne
    // ORIGINAL: plparse_scale_493570 (HPScale) läuft nur für Einheiten, die beim Lesen der nächsten P-Zeile entstehen;
    // die Einheit, die erst am Dateiende angelegt wird, bekommt es nicht.
    bool runs_hp_scale = true;
    int line = 0;       // Zeile der P-Zeile
    int data_line = 0;  // Zeile der gebundenen F-Zeile, 0 ohne
};

struct Placement {
    std::optional<PlacementInfo> info;     // letzte gültige I-Zeile
    std::vector<PlacementPlayer> players;  // gültige C-Zeilen in Dateireihenfolge
    std::vector<PlacementUnit> units;      // in Anlegereihenfolge (= Dateireihenfolge der P-Zeilen)
};

// "missions/<mission>/placement.txt" wie 0x56a6dc.
std::string placement_path(std::string_view mission);

// Platzierungstypen, die der Leser übergeht (Bytetabelle 0x487f3c): 8, 0x22, 0x3f, 0x4f, 0xc6, 0xc7.
bool placement_type_ignored(int type);
// Zeilenart nach dem ersten Zeichen (Bytetabelle 0x487f24): 0 A, 1 C, 2 F, 3 I, 4 P, 5 übergangen.
int placement_line_kind(char c);

// Wirksame Blickrichtung wie 0x487a90: z = 0, normiert; Länge 0 ergibt (1, 0, 0).
vec3 placement_facing(vec3 facing);

// Pfad eines F-Verweises für die Dateischicht: '\' zu '/', führendes "./" weg (files::normalize); Groß- und
// Kleinschreibung löst FileSystem auf.
std::string data_file_path(std::string_view ref);

// Prüfung auf Geschosse: Flag 0x80 im Attributsatz des Typs (+0x94, game::units::kFlagProjectile). Ohne Prüfung
// (leer) wird kein Typ als Geschoss übergangen (in der Installation hat keine P-Zeile einen Geschosstyp).
using ProjectileTest = std::function<bool(int type)>;

// Liest den Dateiinhalt (Bytes wie auf der Platte) nach placement_file_import_487a90. Eigenheiten (ORIGINAL, je ein
// Test): die letzte Zeile ohne '\n' fällt weg; eine Leerzeile wiederholt die Zeilenart der vorigen Zeile (nach einer
// P-Zeile legt sie die wartende Einheit an und meldet "Could not open placed unit"); eine F-Zeile gilt für die
// Einheit, die als nächste angelegt wird (auch vor der ersten P-Zeile oder nach einer übergangenen P-Zeile), von
// mehreren gilt die letzte; eine A-Zeile bricht ab.
// Fehler: A-Zeile (bt_fatal des Originals; zusätzlich Diagnose placement.appendage mit Zeile).
// Diagnosen mit Zeile: placement.bad_unit (Logzeile 0x56a72c), placement.ignored_type (0x56a754),
// placement.projectile (0x56a788), placement.unknown_type (ABWEICHUNG: Typname unbekannt, keine Einheit; das
// Original läse vor der Attributtabelle), placement.no_player (kein Spieler auf dem Platz der Maske, Einheit ohne
// Spieler; Original: Spielerkennung 0 bzw. Lesen außerhalb der Tabelle bei Maske 0), placement.bad_player,
// placement.bad_data, placement.bad_info (zu wenige Felder, übergangen), placement.unknown_line (Zeilenart
// übergangen, außer '#'), placement.no_newline (letzte Zeile ohne Zeilenende übergangen), placement.data_unused
// (F-Verweis, der keiner Einheit zugeordnet wird oder von einer späteren F-Zeile ersetzt wird).
Result<Placement> parse_placement(std::string_view text, const game_data::UnitTypeLookup& types,
                                  Diagnostics* diag = nullptr, const ProjectileTest& is_projectile = {});

// Typen der Platzierung: Namen über types, Geschosse über is_projectile (leer: keine, siehe ProjectileTest).
struct PlacementTypes {
    const game_data::UnitTypeLookup& types;
    ProjectileTest is_projectile;
};

// Liest placement_path(mission) über fs. Fehler: Datei fehlt oder parse_placement scheitert.
Result<Placement> load_placement(const files::FileSystem& fs, std::string_view mission,
                                 const game_data::UnitTypeLookup& types, Diagnostics* diag = nullptr);
Result<Placement> load_placement(const files::FileSystem& fs, std::string_view mission, const PlacementTypes& types,
                                 Diagnostics* diag = nullptr);

// Alles eines Einsatzes

struct MissionDataFile {
    std::string ref;     // Verweis wie in der ersten F-Zeile (Schlüssel wie 0x487420: genaue Schreibung)
    std::string path;    // data_file_path(ref)
    bool found = false;  // Datei vorhanden (sonst wie im Original: Einheit ohne Daten, ohne Meldung)
    std::string text;    // Inhalt
    UnitData unit;       // PLParser-Wirkung (gilt für jede Einheit mit dieser Datei)
};

struct MissionBughole {
    std::string note;  // Notiz des Knotens (aus dem Dateinamen bh_<note>.txt)
    BugholeFile file;
};

struct MissionFiles {
    std::string mission;                      // Levelname (LevelEntry::name)
    std::optional<Placement> placement;       // nullopt ohne placement.txt (c1m1a, endgame)
    std::vector<MissionDataFile> data_files;  // je verschiedenem Verweis einmal, in Reihenfolge des ersten Auftretens
    // Je Einheit der Platzierung (gleicher Index): Bugdaten, wenn die Einheit ein Bug mit gefundener Datendatei ist.
    std::vector<std::optional<BugData>> unit_bug_data;
    // Alle bh_*.txt des Ordners, nach Namen sortiert, auch Dateien ohne passenden Knoten (c1m2/bh_sample.txt). Das
    // Original lädt nur bh_<Notiz>.txt zu den Notizen der Typ-9-Knoten (0x43cf10); die Notiz hier ist der Teil des
    // Dateinamens in dessen Schreibung (auf der Platte klein, im Netz z.B. "B_1"). Nutzer vergleichen darum ohne
    // Groß-/Kleinschreibung (files::iequals) oder laden je Knoten mit load_bughole.
    std::vector<MissionBughole> bugholes;
};

// Sammelt alle Missionsdateien eines Einsatzes: placement.txt (fehlt sie, kein Fehler), die Datendateien der F-Zeilen
// (je Verweis einmal geladen, PLParser; bei Bugs zusätzlich die Bugdaten je Einheit) und alle bh_*.txt des Ordners.
// Diagnosen der einzelnen Dateien kommen mit dem Pfad vor dem Text nach diag, dazu mission.data_missing (F-Datei
// fehlt) und mission.bughole_read (bh-Datei nicht lesbar).
// Fehler: Ordner missions/<name> fehlt oder parse_placement scheitert (A-Zeile).
Result<MissionFiles> load_mission_files(const files::FileSystem& fs, const LevelEntry& level,
                                        const game_data::UnitTypeLookup& types, Diagnostics* diag = nullptr);
Result<MissionFiles> load_mission_files(const files::FileSystem& fs, const LevelEntry& level,
                                        const PlacementTypes& types, Diagnostics* diag = nullptr);

}  // namespace restta::mission
