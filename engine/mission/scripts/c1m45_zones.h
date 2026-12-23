// What C1M4 and C1M5 share: the mirror of the MISSCONT zone table (0x5b8620), the unit filters of the node triggers
// and zone counters, and the playback rate of a sequence (field30_exchangef_51cbf0). Evidence in c1m4.cpp and c1m5.cpp.
#pragma once

#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/retrieval.h"
#include "mission/script.h"

#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

namespace restta::mission::scripts {

// Flags einer Zone (Tabelle 0x5b8620 +0x00). kZoneRetrieval und kZoneFlag80 gehen bei RetrievalAction::Create als
// GameEvent::b an die Rückholung (Schalter des Eintrags); nur Zonen mit kZoneRetrieval geben den Ruf frei und holen
// Soldaten an Bord (table_entries_update_4f2ea0 Zustand 3 nur bei Bit 0, missioncont_count_unit_4f3470 zählt nur dann).
enum C1ZoneFlag : uint32_t {
    kZoneRetrieval = 0x1,  // table_add_entry_4f2a80 b != 0
    kZoneFlag2 = 0x2,      // table_add_entry_4f2a80 c != 0
    kZoneActive = 0x4,
    kZoneLocked = 0x10,
    kZoneUnlocked = 0x20,
    kZoneFlag80 = 0x80,  // table_set_flag80_4f33e0
};

// One entry of the zone table as the script mirrors it.
struct C1Zone {
    std::string_view door;        // Notiz der Tür, deren Nachbar "RZone" die Zone ist; Name der Zone in RetrievalZone
    uint32_t node = 0xffffffffu;  // Knoten RZone (nav::NodeIndex), kNoIndex ohne Wegnetz
    vec3 pos;                     // Lage des Knotens RZone (Nullvektor ohne Wegnetz)
    uint32_t flags = 0;
    int count = 0;  // Soldaten des Spielers in der Zone (Tabelle +0x08)
    int state = 0;  // letzter RetrievalState der Rückholung (mission::RetrievalZoneState), nur Debug
};

// Flag 0x10000 der Einheit (+0x18), das die Knotenauslöser (0x913) und die Zähler der Zonen (rzone_table_update_4f2b10)
// verlangen. Vermutet: menschliche, bewegliche Einheiten. Beleg dafür, dass es nicht nur das Strike-Team ist: der
// Handler schließt bei SS1 zusätzlich den Typ 0xc9 (Transporter) aus, C1M5 bei SS3 und SS4 den Typ 0x74 (Pioniere).
bool c1_human_mobile(const game::units::Unit& u);

// Zähler der Zonen: nur Mitglieder des Strike-Teams (vermutet; Transporter und Pioniere fahren über Sequenzen und
// wechseln im Original vermutlich keine Region, sonst gäbe Ziel 2 die Zonen T1/T2 nie frei).
bool c1_zone_member(const game::units::Unit& u);

// Node and position of each zone: first neighbour "RZone" of the door node (node_find_rzone_4b8230). Without a path
// net nothing changes.
void c1_find_zone_nodes(ScriptHost& host, std::span<C1Zone> zones);

// Tabelle 0x5b8620 von MISSCONT: Spiegelung der Flags und RetrievalZone an die Rückholung (Name = Notiz der Tür, Lage =
// Knoten RZone, Schalter des Eintrags nur bei Create).
void c1_zone_action(ScriptHost& host, C1Zone& zone, RetrievalAction action);

// foreach_others_79c0_4b6c90 mit link_bits22_except_rwall_4c79c0: Kostenklasse aller Kanten des Zonenknotens, deren
// anderes Ende nicht "RWall" heißt (link_set_bits22_488330).
void c1_zone_link_class(ScriptHost& host, const C1Zone& zone, int cost_class);

// Soldiers of the strike team in each zone, counted from the region under every unit (rzone_table_update_4f2b10).
void c1_update_zone_counts(ScriptHost& host, std::span<C1Zone> zones);

// RetrievalState (last state per zone, debug only) and UnitRetrieved (units on board, each once); any other event
// is ignored.
void c1_track_retrieval(const game::GameEvent& e, std::span<C1Zone> zones, std::vector<game::units::UnitId>& retrieved);

// field30_exchangef_51cbf0: playback rate of a sequence; the engine reports changes only (sent = last rate sent).
void c1_set_rate(ScriptHost& host, float& sent, int32_t sequence, float rate);

}  // namespace restta::mission::scripts
