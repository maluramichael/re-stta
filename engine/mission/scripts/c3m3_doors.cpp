// Retrieval zones of C3M3 at the doors, see c3m3_doors.h.
#include "mission/scripts/c3m3_doors.h"

#include "core/files.h"
#include "nav/nav_mesh.h"

#include <vector>

namespace restta::mission::scripts {

namespace {

// Erster Nachbarknoten mit Notiz "RZone" (0x56ddcc) der Tür; kNoIndex ohne.
nav::NodeIndex door_rzone(const nav::NavMesh& mesh, std::string_view door) {
    const nav::NodeIndex n = mesh.find_by_note(door);
    if (n == nav::kNoIndex) return nav::kNoIndex;
    for (const nav::LinkIndex l : mesh.node(n).links) {
        const nav::NodeIndex o = mesh.link(l).other(n);
        if (o != nav::kNoIndex && files::iequals(mesh.node(o).note, "RZone")) return o;
    }
    return nav::kNoIndex;
}

}  // namespace

vec3 c3m3_door_position(ScriptHost& host, std::string_view door) {
    if (const nav::NavMesh* mesh = host.nav()) {
        const nav::NodeIndex z = door_rzone(*mesh, door);
        if (z != nav::kNoIndex) return mesh->node(z).pos;
    }
    return host.node_position(door).value_or(vec3{});
}

void c3m3_door_zone(ScriptHost& host, RetrievalAction action, std::string_view door, int32_t flags) {
    (void)mission::retrieval_zone(host.events(), action, door, c3m3_door_position(host, door), flags);
}

void c3m3_door_link_class(ScriptHost& host, std::string_view door, int cost_class) {
    nav::NavMesh* mesh = host.nav();
    if (!mesh) return;
    const nav::NodeIndex z = door_rzone(*mesh, door);
    if (z == nav::kNoIndex) return;
    const std::vector<nav::LinkIndex> links = mesh->node(z).links;
    for (const nav::LinkIndex l : links) {
        const nav::NodeIndex o = mesh->link(l).other(z);
        if (o != nav::kNoIndex && files::iequals(mesh->node(o).note, "RWall")) continue;  // 0x56ed5c
        mesh->set_link_class(l, cost_class);
    }
}

}  // namespace restta::mission::scripts
