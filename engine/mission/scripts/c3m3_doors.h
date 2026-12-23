// Retrieval zones of C3M3 at the doors "RDoor", "SDoor" and "TDoor": position, zone messages and the cost class of the
// links around the zone node. Used by the script C3M3 (c3m3.h).
#pragma once

#include "core/math.h"
#include "mission/retrieval.h"
#include "mission/script.h"

#include <cstdint>
#include <string_view>

namespace restta::mission::scripts {

// Zonen an einer Tür ("RDoor", "SDoor", "TDoor"): Name der Zone ist die Notiz der Tür, ihre Lage der erste
// Nachbarknoten "RZone" (node_find_rzone_4b8230); ohne Wegnetz die Lage der Tür.
vec3 c3m3_door_position(ScriptHost& host, std::string_view door);

// Message action for the retrieval zone of the door (named like the door, at c3m3_door_position).
void c3m3_door_zone(ScriptHost& host, RetrievalAction action, std::string_view door, int32_t flags = 0);

// Kostenklasse der Kanten des Zonenknotens außer zur "RWall" (link_bits22_except_rwall_4c79c0).
void c3m3_door_link_class(ScriptHost& host, std::string_view door, int cost_class);

}  // namespace restta::mission::scripts
