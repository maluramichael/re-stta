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
//      kommt in die Spielertabelle (32 Plätze, vorher genullt) an Platz lowest_set_bit(erste Zahl) (0x53c5e0, -1 bei 0).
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
// PLParser (plparse_keyword_492e40, string_next_token_492f40, plparse_commands_493060, plparse_scale_493570):
// - Zeilen über read_line_492df0 aus dem Dateiinhalt: bis '\n' oder Nullbyte, höchstens 0x100 Zeichen (der Rest einer
//   längeren Zeile ist die nächste Zeile), ein Nullbyte am Zeilenanfang beendet die Datei.
// - Schlüssel bis zum '=' gegen die Tabelle 0x56aef8 (21 Paare Name, Befehl) mit _strcmpi; Leerraum nach dem ersten
//   Zeichen und vor dem '=' (oder kein '=') ergibt Befehl -1, die Zeile wird übergangen. Leerraum VOR dem Schlüssel
//   gehört zum Schlüssel: unbekannt. Unbekannter Schlüssel: Logzeile "PLParser: Invalid command [%s] in placement
//   file [%s], UnitID=%d, Type=%d" 0x56b06c (mit dem Schlüssel, weil das '=' schon durch 0 ersetzt ist) und Ende der
//   Datei. Wert: erstes Wort hinter '=', Anführungszeichen fassen Leerraum ein und fallen weg; ein offenes
//   Anführungszeichen ergibt keinen Wert.
//
// Bug-Datendateien (parse_state_lines_43e670 aus der Nachrichtenfunktion der Bugs bug_message_431da0, Nachricht
// 0x12c, und fn_43dec0; Ablauf per dumpbin geprüft): Byte für Byte in Kleinbuchstaben, Zeile bis '\n' oder
// Dateilänge, JEDE Zeile wird ausgewertet (auch leere), Schlüssel per Präfix aus der Tabelle 0x564658 (7 Zeiger),
// unbekannt: Logzeile "Fail to recognise string: %s\nin(bughole:stBugHole_PlaceStringParsing)" 0x564734.
#pragma once

#include "core/files.h"
#include "core/math.h"
#include "core/result.h"
#include "game_data/unit_type_lookup.h"
#include "mission/bughole_file.h"
#include "mission/level_table.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace restta::mission {

// ---------------------------------------------------------------------------------------------------------------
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
    int32_t id = 0;          // +0x08, zugleich Platzmaske (Platz = niedrigstes gesetztes Bit)
    int32_t unknown_14 = 0;
    int32_t unknown_18 = 0;
    int32_t unknown_1c = 0;
    int slot = -1;           // lowest_set_bit(id), -1 bei 0
    int line = 0;
};

struct PlacementUnit {
    std::string type_name;      // wie in der Datei
    int type = -1;              // Index über UnitTypeLookup
    uint32_t owner_mask = 0;    // 1 Mensch, 2 Computer
    int player = -1;            // Index in Placement::players (letzte C-Zeile dieses Platzes), -1 ohne
    vec3 position;
    vec3 facing;                // wie gelesen; wirksam ist placement_facing(facing)
    std::string data_ref;       // F-Verweis wie in der Datei (".\\MISSIONS\\C1M7\\Zim_Data.txt"), leer ohne
    int data_file = -1;         // Index in MissionFiles::data_files (nur load_mission_files), -1 ohne
    // ORIGINAL: plparse_scale_493570 (HPScale) läuft nur für Einheiten, die beim Lesen der nächsten P-Zeile entstehen;
    // die Einheit, die erst am Dateiende angelegt wird, bekommt es nicht.
    bool runs_hp_scale = true;
    int line = 0;               // Zeile der P-Zeile
    int data_line = 0;          // Zeile der gebundenen F-Zeile, 0 ohne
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

// Liest placement_path(mission) über fs. Fehler: Datei fehlt oder parse_placement scheitert.
Result<Placement> load_placement(const files::FileSystem& fs, std::string_view mission,
                                 const game_data::UnitTypeLookup& types, Diagnostics* diag = nullptr,
                                 const ProjectileTest& is_projectile = {});

// ---------------------------------------------------------------------------------------------------------------
// Einheiten-Datendateien (PLParser)

// Befehlsnummern der Schlüsseltabelle 0x56aef8 (Sprungtabelle 0x493514 in plparse_commands_493060).
enum class UnitDataKey : int32_t {
    User = 0,             // Nachricht 0x221 mit dem Text
    Rank = 1,             // +0x58
    AddWeapon = 2,        // gelesen, ohne Wirkung
    AddAmmo = 3,          // gelesen, ohne Wirkung
    Hp = 4,               // gelesen, ohne Wirkung
    Arm = 5,              // gelesen, ohne Wirkung
    Exp = 6,              // gelesen, ohne Wirkung
    AndFlagsC = 7,        // Bits in +0x18 löschen
    OrFlags = 8,          // Bits in +0x18 setzen
    ExcAndFlagsC = 9,     // +0x3c
    ExcOrFlags = 10,
    IncAndFlagsC = 11,    // +0x38
    IncOrFlags = 12,
    ProfileId = 13,       // Nachricht 0x222
    Label = 14,           // Bezeichner +0x100 (0x49b310)
    Name = 15,            // "%d %d" 0x56b0b8, Nachricht 0x223
    Grade = 16,           // gelesen, ohne Wirkung
    SetDormant = 17,      // Wahrheitswert, Nachricht 0x225
    DormantActivity = 18, // Nachricht 0x226
    Visible = 19,         // Wahrheitswert, Nachricht 0x228
    HpScale = 20,         // "%f"; in 0x493060 nur gelesen, angewandt von plparse_scale_493570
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
    std::optional<std::string> user;             // 0x221
    std::optional<int32_t> rank;                 // +0x58 (atoi)
    FlagEdit flags_18;                           // AndFlagsC, OrFlags
    FlagEdit flags_3c;                           // ExcAndFlagsC, ExcOrFlags
    FlagEdit flags_38;                           // IncAndFlagsC, IncOrFlags
    std::optional<int32_t> profile_id;           // 0x222
    std::optional<std::string> label;            // +0x100
    std::optional<std::pair<int32_t, int32_t>> name;  // 0x223, zwei Textnummern
    std::optional<bool> dormant;                 // 0x225
    std::optional<int32_t> dormant_activity;     // 0x226
    std::optional<bool> visible;                 // 0x228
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

// ---------------------------------------------------------------------------------------------------------------
// Bug-Datendateien

// Schlüssel der Tabelle 0x564658 in Tabellenreihenfolge ("//", "state", "group", "group_dist", "aggression",
// "psi_level", "brain_bughole_group").
inline constexpr int kBugDataKeyCount = 7;
std::span<const std::string_view> bug_data_keys();

// Gehirn-Typen für brain_bughole_group (fn_43dec0 prüft den Typ +0x1c der Einheit auf 0xd und 0xe).
inline constexpr bool bug_type_has_brain(int type) { return type == 0xd || type == 0xe; }

struct BugData {
    std::optional<int32_t> state;         // +0x18, nur 1 oder 2 (letzte gültige Zeile)
    // Je group-Zeile ein Gruppenschlüssel (keyed_list_add_49b340), der letzte steht in +0xb8. ORIGINAL: Wegen des
    // Präfixvergleichs trifft "group_dist = 10" schon "group" und liest 10 als Gruppe; Eintrag 3 (group_dist,
    // Radius +0xbc) wird nie erreicht.
    std::vector<int32_t> groups;
    // +0x54 aus aggression und psi_level (beide schreiben dasselbe Feld, die letzte Zeile gewinnt).
    std::optional<int32_t> level_54;
    std::optional<int32_t> psi_level;     // letzter psi_level, höchstens 5 (setzt zusätzlich Werte am Gehirnobjekt)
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
inline constexpr bool bug_type_reads_bug_data(int type) { return type >= 13 && type <= 28; }

// ---------------------------------------------------------------------------------------------------------------
// Alles eines Einsatzes

struct MissionDataFile {
    std::string ref;     // Verweis wie in der ersten F-Zeile (Schlüssel wie 0x487420: genaue Schreibung)
    std::string path;    // data_file_path(ref)
    bool found = false;  // Datei vorhanden (sonst wie im Original: Einheit ohne Daten, ohne Meldung)
    std::string text;    // Inhalt
    UnitData unit;       // PLParser-Wirkung (gilt für jede Einheit mit dieser Datei)
};

struct MissionBughole {
    std::string note;    // Notiz des Knotens (aus dem Dateinamen bh_<note>.txt)
    BugholeFile file;
};

struct MissionFiles {
    std::string mission;                     // Levelname (LevelEntry::name)
    std::optional<Placement> placement;      // nullopt ohne placement.txt (c1m1a, endgame)
    std::vector<MissionDataFile> data_files; // je verschiedenem Verweis einmal, in Reihenfolge des ersten Auftretens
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
                                        const game_data::UnitTypeLookup& types, Diagnostics* diag = nullptr,
                                        const ProjectileTest& is_projectile = {});

}  // namespace restta::mission
