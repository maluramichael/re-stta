// Startplatz des Strike-Teams je Einsatz (Vorbereitung Welle 7, architektur.md 7; Befund Integration Welle 6: außer
// in C1M1A steht das Strike-Team bei (0, 0), weil nur das Skript C1M1A die Landung auslöst).
//
// Eingefroren seit der Vorbereitung von Welle 7, Umsetzung Paket w7-einsatzstart (mission/start_positions.cpp und die
// Tabelle mission/start_positions_table.cpp nach architektur.md 15). Die Tabelle hält je Level der Leveltabelle
// 0x596478 (25 Einträge, gleiche Reihenfolge) den Startplatz, wie ihn das Original setzt: in den Skripten über die
// Landung (C1M1A: c1m1a_message_4e6b20 L_4e71ef "launch_v" an einem Knoten, dispatch_133_497b60 ->
// formation_apply_492390), sonst über das, was das Paket am Nachbau belegt (Create der Skriptklassen 6 bis 0x1d,
// Registrierung tables_register_all_4ed8e0, Platzierung, Knoten des Wegnetzes). Nur Namen, Zahlen und Adressen, keine
// Spieltexte.
//
// Nutzung (Integration): Hat das Skript nach Create keine Landung gemeldet (ScriptSignal "launch_v") oder gibt es für
// die Klasse kein Skript, setzt MissionSystems das Strike-Team mit resolve_start und land_strike_team ab.
#pragma once

#include "core/math.h"
#include "mission/units.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace restta::nav {
class NavMesh;
}

namespace restta::mission {

enum class StartKind : uint8_t {
    Unknown,        // nicht belegt (Logzeile, Strike-Team bleibt, wo die Platzierung es hinlegt)
    ScriptLanding,  // das Skript landet selbst (Marke "launch_v"); node/point sind der Ort der Landung
    NavNode,        // Knoten des Wegnetzes mit Notiz node
    Point,          // fester Punkt point (x, y in m; z kommt vom Boden)
    Dropship,       // point is the spot of the landing dropship: the team waits inside until its door opens
};

struct StartPlacement {
    std::string_view level;  // Name wie Leveltabelle +0x04 ("C1M2")
    StartKind kind = StartKind::Unknown;
    std::string_view node;          // Notiz des Knotens ("SS1"), leer ohne
    vec3 point;                     // bei Point (und als Ersatz, wenn der Knoten fehlt)
    vec3 facing{0.0f, 1.0f, 0.0f};  // Blickrichtung der Formation (Entscheidung 16 a: (0, 1, 0) bis belegt)
    std::string_view formation;     // Abschnitt in formations.txt ("launch_v"), leer: alle an einem Punkt
    uint32_t source = 0;            // Adresse des Belegs im Nvidia-Stand (0: vermutet, Kommentar in der Tabelle)
};

// Die 25 Einträge in Reihenfolge der Leveltabelle.
std::span<const StartPlacement> start_placements();
// Eintrag nach Levelname ohne Groß-/Kleinschreibung; nullptr ohne.
const StartPlacement* find_start_placement(std::string_view level);

struct ResolvedStart {
    vec3 position;  // z auf dem Boden (ground), sonst der Wert aus Knoten bzw. Tabelle
    vec3 facing;
    std::string formation;
    std::string how;  // für das Log: "knoten SS1", "punkt", "ersatzpunkt"
};

// Ort im geladenen Einsatz: Knoten über NavMesh::find_by_note, sonst point; z über ground. Leer bei Unknown oder wenn
// weder Knoten noch Punkt taugen (ein Punkt außerhalb der Karte: ground liefert nichts).
std::optional<ResolvedStart> resolve_start(const StartPlacement& start, const nav::NavMesh* nav,
                                           const GroundFn& ground);

}  // namespace restta::mission
