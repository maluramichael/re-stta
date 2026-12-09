// Hinderniskugeln des Wegnetzes (Paket w10-wegnetz; docs/engine/ki-missionen.md 3.2).
//
// Was sie sind (belegt):
// - Alle Knoten vom Typ 2 der Wegnetz-Datei: Mitte = Knotenlage, Radius = Radius der N-Zeile. net_construct_48da00 baut
//   daraus über tree_build_24_489ed0 STTA 0x489ed0 den Kugelbaum Netz +0x24 (hier NavMesh::sphere_tree). Sie stehen um
//   Felsen, Pfeiler und Wanzenlöcher (c1m7 hat 31, c1m2 eine).
// - Dazu die dynamischen Netzobjekte (net_object_add_489930 STTA 0x489930, Knoten vom Typ 2 im selben Baum, hier
//   NavMesh::add_dynamic_object): Wanzenlöcher (fn_43c3a0, link_pair_43ce60, Notiz "BUG"), Nova-Bombe (fn_4642e0,
//   "BOMB", Radius 4), Fahrzeuge (entry_bc_message_472440), Leuchtfeuer in C1M7 (fn_4d1470, Radius 2), Lagerfeuer in
//   C1M3 (0x4b4490, Radius 3) und weitere (0x408110, 0x44dd00, 0x4526a0).
// - Nutzer ist nur der Beweger: object_steer_avoid_49cc60 ruft steer_repel_accumulate_49ca20 STTA 0x49ca20, das mit
//   collect_all_in_range_489410 STTA 0x489410 höchstens 20 Kugeln sammelt, die die Hüllkugel der Einheit schneiden
//   (Abstand² < (R + r)²). Die Wegsuche (fn_48b3c0) liest die Kugeln nicht: sie sperren keine Wege.
// - Je Kugel mit Abstand d != 0 (in 3D): Schub (d - R - r) * 0,5 / d mal Vektor zur Mitte, nur x und y (0x55c308), also
//   die halbe Überlappung von der Mitte weg. Auf der Mitte (d == 0) zählt die Kugel nicht.
// - Veto (Nachricht 0x30 an das Gehirn): Bugs (bug_message_431da0) übergehen Kugeln, deren Notiz mit "BUG" beginnt
//   (strncmp 3 Zeichen gegen 0x563788); Soldaten (0x413930) übergehen in den Zuständen 8 und 9 (verladen, sterbend)
//   alle. Das Lenken um die Kugeln steht beim Beweger (mission/move).
#pragma once

#include "core/math.h"
#include "nav/nav_mesh.h"

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace restta::nav {

inline constexpr size_t kMaxObstacleHits = 20;           // 0x49ca20 (0x14)
inline constexpr float kObstaclePushFactor = 0.5f;       // 0x55c308
inline constexpr std::string_view kBugPassNote = "BUG";  // 0x563788

// Summe der Schübe an einer Stelle.
struct ObstacleRepel {
    vec3 push;                  // z immer 0
    int count = 0;              // Kugeln, die geschoben haben
    NodeIndex last = kNoIndex;  // letzte davon (0x5cee1c), bei count == 1 die einzige
};

// Gehen Bugs durch diese Kugel hindurch?
bool bugs_ignore_obstacle(const NavNode& node);

// Kugeln, die die Kugel um pos mit radius schneiden (feste und dynamische), höchstens kMaxObstacleHits.
std::vector<NodeIndex> obstacles_in_range(const NavMesh& mesh, vec3 pos, float radius);

// Wer eine Kugel umgeht: Bugs übergehen Kugeln mit der Notiz "BUG" (Veto 0x30).
enum class Walker : uint8_t { Other, Bug };

// Schub wie 0x49ca20 für eine Einheit an pos mit Radius radius.
ObstacleRepel obstacle_repel(const NavMesh& mesh, vec3 pos, float radius, Walker walker);

}  // namespace restta::nav
