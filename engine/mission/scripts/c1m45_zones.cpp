// Shared parts of C1M4 and C1M5, see c1m45_zones.h.
#include "mission/scripts/c1m45_zones.h"

#include "core/files.h"
#include "game/events.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace restta::mission::scripts {

namespace {

constexpr std::string_view kRZone = "RZone";  // 0x56ddcc (node_find_rzone_4b8230)
constexpr std::string_view kRWall = "RWall";  // 0x56ed5c (0x4c79c0, rzone_table_update_4f2b10)

// Erster Nachbarknoten mit Notiz "RZone" (node_find_rzone_4b8230 bzw. find_rzone_4f2c90 über list_foreach_others).
nav::NodeIndex linked_rzone(const nav::NavMesh& mesh, nav::NodeIndex n) {
    if (n == nav::kNoIndex) return nav::kNoIndex;
    for (const nav::LinkIndex l : mesh.node(n).links) {
        const nav::NodeIndex o = mesh.link(l).other(n);
        if (o != nav::kNoIndex && files::iequals(mesh.node(o).note, kRZone)) return o;
    }
    return nav::kNoIndex;
}

// Zone der Region unter p wie rzone_table_update_4f2b10: Saatknoten "RZone" selbst, bei "RWall" die erste
// benachbarte RZone; sonst keine.
nav::NodeIndex zone_at(const nav::NavMesh& mesh, vec3 p) {
    const auto r = mesh.region_at(p);
    if (!r) return nav::kNoIndex;
    const nav::NodeIndex seed = mesh.region(*r).node;
    if (seed == nav::kNoIndex) return nav::kNoIndex;
    const std::string& note = mesh.node(seed).note;
    if (files::iequals(note, kRZone)) return seed;
    if (files::iequals(note, kRWall)) return linked_rzone(mesh, seed);
    return nav::kNoIndex;
}

}  // namespace

bool c1_human_mobile(const game::units::Unit& u) {
    using game::units::UnitKind;
    return u.side == game::units::Side::Human && (u.kind == UnitKind::Soldier || u.kind == UnitKind::Vehicle);
}

bool c1_zone_member(const game::units::Unit& u) {
    return u.alive() && u.has(game::units::UnitStrikeTeam);
}

void c1_find_zone_nodes(ScriptHost& host, std::span<C1Zone> zones) {
    nav::NavMesh* mesh = host.nav();
    if (!mesh) return;
    for (C1Zone& z : zones) {
        z.node = linked_rzone(*mesh, mesh->find_by_note(z.door));
        if (z.node != nav::kNoIndex) z.pos = mesh->node(z.node).pos;
    }
}

void c1_zone_action(ScriptHost& host, C1Zone& zone, RetrievalAction action) {
    switch (action) {
        case RetrievalAction::Activate:
            zone.flags |= kZoneActive;
            break;
        case RetrievalAction::Deactivate:
            zone.flags &= ~static_cast<uint32_t>(kZoneActive);
            break;
        case RetrievalAction::Lock:
            zone.flags |= kZoneLocked;
            break;
        case RetrievalAction::Unlock:
            zone.flags |= kZoneUnlocked;
            break;
        case RetrievalAction::Create:
            break;
        default:
            break;
    }
    (void)mission::retrieval_zone(host.events(), action, zone.door, zone.pos,
                                  action == RetrievalAction::Create ? static_cast<int32_t>(zone.flags) : 0);
}

void c1_zone_link_class(ScriptHost& host, const C1Zone& zone, int cost_class) {
    nav::NavMesh* mesh = host.nav();
    if (!mesh || zone.node == nav::kNoIndex) return;
    const std::vector<nav::LinkIndex> links = mesh->node(zone.node).links;
    for (const nav::LinkIndex l : links) {
        const nav::NodeIndex o = mesh->link(l).other(zone.node);
        if (o != nav::kNoIndex && files::iequals(mesh->node(o).note, kRWall)) continue;
        mesh->set_link_class(l, cost_class);
    }
}

void c1_update_zone_counts(ScriptHost& host, std::span<C1Zone> zones) {
    const nav::NavMesh* mesh = host.nav();
    for (C1Zone& z : zones) z.count = 0;
    if (!mesh) return;
    host.units().for_each([&](const game::units::Unit& u) {
        if (!c1_zone_member(u)) return;
        const nav::NodeIndex n = zone_at(*mesh, u.position);
        if (n == nav::kNoIndex) return;
        for (C1Zone& z : zones)
            if (z.node == n) ++z.count;
    });
}

void c1_track_retrieval(const game::GameEvent& e, std::span<C1Zone> zones,
                        std::vector<game::units::UnitId>& retrieved) {
    if (e.kind == game::EventKind::RetrievalState) {
        if (e.a >= 0 && e.a < static_cast<int32_t>(zones.size())) zones[static_cast<size_t>(e.a)].state = e.b;
    } else if (e.kind == game::EventKind::UnitRetrieved) {
        if (e.unit != game::units::kNoUnit && std::find(retrieved.begin(), retrieved.end(), e.unit) == retrieved.end())
            retrieved.push_back(e.unit);
    }
}

void c1_set_rate(ScriptHost& host, float& sent, int32_t sequence, float rate) {
    if (sent == rate) return;
    sent = rate;
    game::GameEvent e;
    e.kind = game::EventKind::SequenceRate;
    e.a = sequence;
    e.value = rate;
    host.events().push(std::move(e));
}

}  // namespace restta::mission::scripts
