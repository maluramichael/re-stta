// Wanzenloch-Dateien missions/<m>/bh_<Notiz>.txt (docs/engine/ki-missionen.md 2.6, Arbeitspaket P5, Parser-Teil).
//
// Belege (Nvidia-Stand, Basis 0x400000, Nachbau src/re/game/text_43.cpp, text_43_w152.cpp):
// - Pfad "missions/%s/bh_%s.txt" 0x564640: Missionsname aus dem Leveleintrag (+4, z.B. "C1M2"), Notiz des Typ-9-Knotens
//   (+0x44 im Netzknoten, höchstens 7 Zeichen). send_300_mission_text_43cf10 lädt die Datei einmal je Name
//   (find_or_load_by_name_487470, ganze Datei binär) und schickt sie als Nachricht 0x12c an das Wanzenloch; eine
//   fehlende Datei bleibt ohne Meldung, das Loch behält seine Vorgaben (bughole_init_43cba0).
// - bughole_text_parse_43b990 (Ablauf per dumpbin gegen die Exe geprüft) liest Byte für Byte, macht A bis Z klein
//   (tolower 0x54e2c2, Gebietsschema "C"), eine Zeile endet an '\n' oder an der Dateilänge. Das '\r' von CRLF bleibt
//   in der Zeile. Ausgewertet wird eine Zeile nur, wenn der Puffer mehr als 2 Byte hält (Inhalt mindestens 2 Zeichen);
//   sonst wird der Puffer NICHT geleert (Klebe-Regel, siehe parse_bughole).
// - Schlüssel: Präfixvergleich strncmp mit der Länge des Tabellennamens, Tabelle 0x563b40 (22 Zeiger), erster Treffer
//   gewinnt; vor dem ersten Treffer auf bug_type einmal Nachricht 0x34a ("Vorgabeliste leeren", vermutet).
//   Unbekannt: Logzeile 0x563f64 "[BUGHOLE] Fail to recognise string: %s".
// - Auswertung bughole_read_key_43bae0 per sscanf mit den Formaten 0x564450 "%s = %i %d", 0x564444 "%s = %s %d",
//   0x5643e0 "%s = %s", 0x5643c8 "%s = %d", 0x564378 "%s = %f", 0x564344 "%s = %i". Das %s davor liest den Schlüssel
//   bis zum ersten Leerraum: "id=5" oder "startmode 2" liefern darum zu wenige Felder und bleiben ohne Wirkung.
// - Typnamen für bug_type: Tabelle 0x563b98 (15 Paare Name, Kürzel), Präfixvergleich mit der Länge des Tabellennamens.
//
// Die Datei beschreibt, was das Loch beim Anlegen bekommt. Was davon wirkt, hängt teils vom Zustand des Lochs ab
// (+0x10: Erzeugungspunkt, Käfig, Wand); diese Bezeichner stehen darum in Dateireihenfolge in designators, die
// Logik des Lochs (Welle 6) wertet sie aus.
#pragma once

#include "core/files.h"
#include "core/result.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mission {

// Schlüssel der Tabelle 0x563b40, Wert = Index (bughole_read_key_43bae0 springt nach dem Index).
enum class BugholeKey : uint8_t {
    Comment = 0,      // "//"
    Passive = 1,      // Modus 0
    Alert = 2,        // Modus 1
    Special = 3,      // Modus 2
    BugType = 4,
    Activated = 5,
    Id = 6,
    StartMode = 7,
    SpawningPoint = 8,
    TankerHole = 9,
    Dormant = 10,
    Threshold = 11,
    EggCluster = 12,
    NumWorkers = 13,
    CentreBugs = 14,
    TotalBugs = 15,
    Cage = 16,
    HopperCage = 17,
    TrainingCage = 18,
    Queen = 19,
    Erupted = 20,
    Wall = 21,
};
inline constexpr int kBugholeKeyCount = 22;

// Die 22 Schlüssel in Tabellenreihenfolge (0x563b40).
std::span<const std::string_view> bughole_keys();

// Eintrag der Typtabelle 0x563b98 (8 Byte: Zeiger auf Namen, Zeiger auf Kürzel).
struct BugKindName {
    std::string_view name;  // Präfix für bug_type ("warrior")
    std::string_view code;  // Kürzel ("w"), im Parser ungenutzt
};
inline constexpr int kBugKindCount = 15;
// Ohne bug_type legt bughole_init_43cba0 diesen Typ mit 100 % an (Nachricht 0x34b(0xd, 100)).
inline constexpr int kDefaultBugKind = 13;  // "warrior"
inline constexpr int32_t kDefaultBugPercent = 100;
std::span<const BugKindName> bug_kinds();

// Bits, die die Datei in +0x18 des Lochs setzt bzw. löscht.
enum BugholeFlag : uint32_t {
    kBugholeInactive = 0x1,       // activated = false setzt, true löscht
    kBugholeTanker = 0x4000,      // tanker_hole
    kBugholeDormant = 0x8000,     // dormant
    kBugholeEggCluster = 0x80000, // egg_cluster
};

// Modus passive, alert, special ("%s = %i %d"): erster Wert über Nachricht 0x346(Wert, Modus), zweiter über 0x345
// nur, wenn er ungleich 0 ist. Deutung Anzahl und Zeit in ms vermutet (ki-missionen.md 2.6). Bei mehreren Zeilen
// desselben Modus steht hier die letzte (vermutet: der Empfänger überschreibt).
struct BugholeMode {
    std::optional<int32_t> count;    // 0x346
    std::optional<int32_t> time_ms;  // 0x345, nur Werte ungleich 0
};

struct BugholeBugType {
    int kind = 0;           // Index in bug_kinds()
    int32_t percent = 0;    // Anteil, Nachricht 0x34b(kind, percent)
    int line = 0;
};

// Bezeichner, deren Wirkung vom Zustand des Lochs abhängt (spawning_point, cage, hopper_cage, training_cage, queen,
// erupted, wall); Logzeilen bei falschem Zustand oder doppeltem Bezeichner gibt erst die Logik des Lochs aus.
struct BugholeDesignator {
    BugholeKey key = BugholeKey::Comment;
    int line = 0;
};

struct BugholeFile {
    std::array<BugholeMode, 3> modes{};          // passive, alert, special
    // Erste bug_type-Zeile gesehen: Nachricht 0x34a ging ab, die Vorgabe warrior 100 gilt nicht mehr, auch wenn keine
    // Zeile einen Typ trifft (bug_type = larva).
    bool replaces_bug_types = false;
    std::vector<BugholeBugType> bug_types;       // in Dateireihenfolge
    std::optional<bool> activated;               // letzte wirksame Zeile; true löscht kBugholeInactive
    std::optional<int32_t> id;                   // +4
    std::optional<int32_t> start_mode;           // +0x90, nur 0 bis 2
    uint32_t flags_set = 0;                      // kBugholeTanker, kBugholeDormant, kBugholeEggCluster
    std::optional<float> threshold;              // +0xc0
    std::optional<int32_t> num_workers;          // +0x124
    std::optional<int32_t> centre_bugs;          // +0x1f4
    std::optional<int32_t> total_bugs;           // +0x140
    std::vector<BugholeDesignator> designators;  // in Dateireihenfolge
};

// "missions/<mission>/bh_<note>.txt" wie 0x564640.
std::string bughole_path(std::string_view mission, std::string_view note);

// Liest den Dateiinhalt (Bytes wie auf der Platte) nach bughole_text_parse_43b990 und bughole_read_key_43bae0.
// Eigenheiten, die nachgebildet sind (ORIGINAL, je ein Test):
// - Klebe-Regel: Eine Zeile mit weniger als 2 Zeichen (Leerzeile, "\r" aus CRLF) leert den Puffer nicht; die nächste
//   Zeile wird dahinter angehängt, ausgewertet wird aber nur der Text bis zum Nullbyte der kurzen Zeile. Eine Leerzeile
//   mitten in der Datei verschluckt so die folgende Zeile (Logzeile "Fail to recognise string" mit dem kurzen Rest).
// - Die letzte Zeile ohne Zeilenende wird ausgewertet.
// - Schlüssel und Typnamen sind Präfixe ("warriors" trifft warrior, "larva" trifft larval nicht).
// - "startmode 2", "special 0 0", "id=5": zu wenige sscanf-Felder, ohne Wirkung.
// Fehler: keiner (jede Datei ergibt eine Beschreibung). Diagnosen mit Zeile: bughole.unknown (Logzeile 0x563f64),
// bughole.worker (0x5643e8), bughole.threshold (0x56434c), bughole.num_workers (0x564318), bughole.centre_bugs
// (0x5642ec), bughole.total_bugs (0x5642c0), bughole.no_effect (Zeile ohne Wirkung ohne Logzeile im Original:
// zu wenige Felder, Wert außerhalb, bug_type ohne passenden Namen), bughole.radix (%i-Wert mit führender 0: hier
// dezimal gelesen, siehe bughole_file.cpp).
Result<BugholeFile> parse_bughole(std::string_view text, Diagnostics* diag = nullptr);

// Liest bughole_path(mission, note) über fs. Fehler: Datei fehlt (das Original lässt dann die Vorgaben stehen).
Result<BugholeFile> load_bughole(const files::FileSystem& fs, std::string_view mission, std::string_view note,
                                 Diagnostics* diag = nullptr);

}  // namespace restta::mission
