// Kopf und Belege in mission/teleporter.h.
#include "mission/teleporter.h"

#include "core/log.h"

#include <algorithm>

namespace restta::mission {

using game::units::Unit;
using game::units::UnitId;

namespace {

bool lists(const nav::NavNode& n, const std::string& name) {
    return std::find(n.objects.begin(), n.objects.end(), name) != n.objects.end();
}

// Einheiten, die ein Versetzen mitnimmt: bewegliche, lebende (teleporter_init: Liste +0x8c aus 0x913).
bool mobile(const Unit& u) {
    return u.alive() && (u.kind == game::units::UnitKind::Soldier || u.kind == game::units::UnitKind::Bug ||
                         u.kind == game::units::UnitKind::Vehicle);
}

}  // namespace

std::vector<TeleportStone> find_teleport_stones(const nav::NavMesh& net) {
    std::vector<TeleportStone> out;
    const auto& nodes = net.nodes();
    for (nav::NodeIndex i = 0; i < nodes.size(); ++i) {
        const nav::NavNode& s = nodes[i];
        if (s.type() != 6 || s.links.size() != 1 || s.objects.empty()) continue;
        TeleportStone st;
        st.name = s.objects.front();
        st.note = s.note;
        st.dest = net.link(s.links.front()).other(i);
        if (st.dest == nav::kNoIndex || nodes[st.dest].type() != 0) continue;
        for (nav::NodeIndex p = 0; p < nodes.size(); ++p)
            if (nodes[p].type() == 0 && (nodes[p].flags & kTeleportPadFlag) && lists(nodes[p], st.name)) {
                st.pad = p;
                break;
            }
        if (st.pad != nav::kNoIndex) out.push_back(std::move(st));
    }
    return out;
}

int TeleporterSystem::build(const nav::NavMesh& net, std::span<const MapFeature> features,
                            game::units::UnitList& units) {
    net_ = &net;
    stones_.clear();
    pads_.clear();
    for (TeleportStone& st : find_teleport_stones(net)) {
        const auto f =
            std::find_if(features.begin(), features.end(), [&](const MapFeature& m) { return m.name == st.name; });
        if (f == features.end()) continue;
        Unit u;
        u.kind = game::units::UnitKind::Object;
        u.side = game::units::Side::Computer;
        u.label = st.name;
        u.flags = game::units::UnitUsable;
        u.radius = 2.5f;
        u.height = 3.0f;
        u.place(f->position, 0.0f);
        Gate g;
        g.unit = units.add(std::move(u));
        g.stone = std::move(st);
        stones_.push_back(std::move(g));
    }
    return static_cast<int>(stones_.size());
}

bool TeleporterSystem::busy() const {
    return std::any_of(pads_.begin(), pads_.end(), [](const Pad& p) { return p.state != 0; });
}

std::vector<UnitId> TeleporterSystem::on_pad(const game::units::UnitList& units, nav::NodeIndex pad) const {
    std::vector<UnitId> out;
    units.for_each([&](const Unit& u) {
        if (!mobile(u)) return;
        const auto r = net_->region_at(u.position);
        if (r && net_->region(*r).node == pad) out.push_back(u.id);
    });
    return out;
}

void TeleporterSystem::halt(game::units::UnitList& units, nav::NodeIndex pad) const {
    for (const UnitId id : on_pad(units, pad)) {
        Unit* u = units.find(id);
        if (!u) continue;
        u->order = game::units::UnitOrder{};  // 0x17
        if (cloak_) cloak_(*u, game::units::Cloak::On);
    }
}

// 0x22d: Klick auf einen Stein.
void TeleporterSystem::on_use(game::units::UnitList& units, UnitId stone_unit) {
    const auto g = std::find_if(stones_.begin(), stones_.end(), [&](const Gate& s) { return s.unit == stone_unit; });
    if (g == stones_.end()) return;
    const nav::NodeIndex node = g->stone.pad;
    auto p = std::find_if(pads_.begin(), pads_.end(), [&](const Pad& q) { return q.node == node; });
    if (p == pads_.end()) {
        pads_.push_back(Pad{node});
        p = pads_.end() - 1;
    }
    if (p->state != 0) return;  // läuft schon
    p->state = 1;
    p->timer = 0.0;
    p->gate = static_cast<size_t>(g - stones_.begin());
    halt(units, node);
    log::info("Teleporter: Stein %s (%s) benutzt", g->stone.name.c_str(), g->stone.note.c_str());
}

// list_8c_process: jede Einheit auf der Plattform kommt zum Ziel plus ihrer Verschiebung gegen die Plattformmitte.
void TeleporterSystem::move_pad_units(game::units::UnitList& units, const TeleportStone& st, const GroundFn& ground) {
    const nav::NavNode& from = net_->node(st.pad);
    const nav::NavNode& to = net_->node(st.dest);
    int moved = 0;
    for (const UnitId id : on_pad(units, st.pad)) {
        Unit* u = units.find(id);
        if (!u) continue;
        vec3 pos = to.pos + (u->position - from.pos);
        const std::optional<float> z = ground ? ground(pos.x, pos.y) : std::nullopt;
        pos.z = z ? *z : to.pos.z;  // Boden am Ziel, nicht die Höhe der Plattform
        u->place(pos, u->yaw);
        u->order = game::units::UnitOrder{};
        ++moved;
    }
    log::info("Teleporter: %d Einheiten von %s nach %s versetzt", moved, st.note.c_str(),
              to.note.empty() ? "Ziel" : to.note.c_str());
}

void TeleporterSystem::tick(game::units::UnitList& units, game::EventQueue& events, const FrameTime& t,
                            const GroundFn& ground) {
    if (!net_ || stones_.empty()) return;
    events.read(cursor_, [&](const game::GameEvent& e) {
        if (e.kind == game::EventKind::UnitUsed) on_use(units, e.unit);
    });
    for (Pad& p : pads_) {
        if (p.state == 0) continue;
        p.timer += t.seconds;
        if (p.timer <= kTeleportDelaySeconds) continue;
        p.timer = 0.0;
        if (p.state == 2) {
            p.state = 0;  // tele_reset_gate: Beschäftigt-Merker weg
            if (cloak_) units.for_each([this](Unit& u) { cloak_(u, game::units::Cloak::Off); });
            continue;
        }
        move_pad_units(units, stones_[p.gate].stone, ground);
        p.state = 2;
    }
}

}  // namespace restta::mission
