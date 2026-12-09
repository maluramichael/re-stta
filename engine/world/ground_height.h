// Bodenhöhe unter einer Einheit wie ground_height_objects_488fd0 STTA 0x488fd0 (Paket w10-wegnetz, ersetzt die
// Näherung World::ground_below aus 13.67 h).
//
// Belegt:
// - Der Beweger ruft die Funktion nach seinen Teilschritten einmal je Bild (entry_87_message_49d710, Zweig L_49e507,
//   Aufruf 0x49e527) mit dem Höhenfeld, dem Knoten der Region unter der Einheit (Beweger +0x9c) und der Lage.
// - Ergebnis ist die Gitterhöhe (grid_tri_height_544540). Trägt der Knoten Weltobjekte (Knoten +0x28, aus den F-Zeilen
//   der Wegnetz-Datei über obj_link_pair_48ad00), geht ein Strahl von (x, y, 1000) senkrecht nach unten (Länge 1000)
//   gegen genau diese Objekte, ohne Klassenmaske, Instanzen mit Flag 0x4 ausgenommen; die oberste getroffene Fläche
//   gilt, wenn sie über dem Gitter liegt.
// - Namen der F-Zeilen: tree_find_by_scanned_key_48c150 sucht die Instanz im Objektbaum der Welt mit
//   tree_find_by_key_54a3b0 STTA 0x54a3b0 (strncmp über 20 Zeichen, genaue Schreibung).
//
// Damit liegt eine Einheit nie auf einem Objekt, das ihr Knoten nicht nennt: Decken eines Tunnels, Dächer und Felsen
// neben dem Weg zählen nicht, eine Brücke nur an den Knoten, die sie nennen.
//
// world kennt das Wegnetz nicht (architektur.md 2): Wer die Funktion nutzt, löst die Namen eines Knotens einmal mit
// InstanceNames auf und übergibt die Instanzen (mission/move).
#pragma once

#include "world/world.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace restta::world {

inline constexpr float kObjectGroundRayStartZ = 1000.0f;  // 0x488fd0
inline constexpr float kObjectGroundRayLength = 1000.0f;  // 0x488fd0 (bestes Längenquadrat anfangs 1000000)
inline constexpr size_t kInstanceNameKey = 20;            // strncmp in 0x54a3b0

// Namen der Instanzen einer Karte zum Nachschlagen. Behält keine Verweise auf die Karte.
class InstanceNames {
public:
    explicit InstanceNames(const MapFile& map);
    // Index in MapFile::instances; leer ohne Instanz mit diesem Namen. Bei gleichen Namen die erste der Datei.
    std::optional<uint32_t> find(std::string_view name) const;
    // Alle bekannten unter den Namen, ohne Doppelte, in der Reihenfolge der Namen.
    std::vector<uint32_t> resolve(std::span<const std::string> names) const;

private:
    std::unordered_map<std::string, uint32_t> by_key_;
};

// Bodenhöhe an (x, y) über dem Gitter und den genannten Instanzen (Kopf oben). Leer ohne geladene Karte und außerhalb
// des Gitters. ABWEICHUNG: Dort lässt das Original die Höhe der Einheit stehen; für den Aufrufer ist das dasselbe.
std::optional<float> ground_height_objects(const World& world, std::span<const uint32_t> instances, float x, float y);

}  // namespace restta::world
