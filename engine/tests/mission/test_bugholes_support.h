// Gemeinsames der Tests der Wanzenlöcher (test_bugholes*.cpp): Level, Einheiten, Runner, Wegnetz der Installation.
// Alles im anonymen Namensraum: jede Testdatei bekommt ihre eigene Kopie.
#pragma once

#include "test.h"

#include "core/debug_commands.h"
#include "core/files.h"
#include "core/frame_clock.h"
#include "core/random.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/bughole_file.h"
#include "mission/bugholes.h"
#include "mission/level_table.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"
#include "world/terrain_file.h"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace {

using restta::FrameClock;
using restta::MsvcRand;
using restta::vec3;
using restta::game::EventKind;
using restta::game::EventQueue;
using restta::game::units::kNoType;
using restta::game::units::kNoUnit;
using restta::game::units::Side;
using restta::game::units::Unit;
using restta::game::units::UnitId;
using restta::game::units::UnitKind;
using restta::game::units::UnitList;
using restta::mission::Bughole;
using restta::mission::Bugholes;
using restta::mission::BugholeSite;
using restta::mission::HoleKind;
using restta::mission::HoleMode;
using restta::mission::HoleState;
using restta::mission::LevelEntry;

inline LevelEntry test_level() {
    LevelEntry l;
    l.name = "TEST";
    l.bughole_workers = 2;     // +0xac
    l.bughole_centrebugs = 3;  // +0xb0: Mitte 3 - 1 = 2
    l.unknown_b4 = 1;          // Zahl im Modus alarmiert
    l.timer_b8_ms = 1000;      // passiv
    l.timer_bc_ms = 500;       // alarmiert
    l.total_bugs = -1;
    l.unknown_c4 = 100;  // Höchstzahl lebender Bugs
    l.view_distance = 500.0f;
    return l;
}

inline UnitId add_hole_unit(UnitList& units, vec3 pos) {
    Unit u;
    u.kind = UnitKind::Structure;
    u.type = restta::mission::kBugholeUnitType;
    u.side = Side::Computer;
    u.place(pos, 0.0f);
    return units.add(u);
}

inline UnitId add_soldier(UnitList& units, vec3 pos) {
    Unit u;
    u.kind = UnitKind::Soldier;
    u.type = 0x5a;
    u.side = Side::Human;
    u.place(pos, 0.0f);
    return units.add(u);
}

constexpr bool kFeature = true;   // Loch mit Weltobjekten (Feature-Loch)
constexpr bool kDynamic = false;  // dynamisches Loch

inline BugholeSite site(vec3 pos, bool feature) {
    BugholeSite s;
    s.position = pos;
    s.direction_node = vec3{pos.x + 10.0f, pos.y, pos.z};
    s.feature = feature;
    s.note = "1_1";
    return s;
}

inline restta::mission::BugholeFile file_of(const char* text) {
    auto r = restta::mission::parse_bughole(text);
    REQUIRE(r.ok());
    return r.take();
}

struct Runner {
    FrameClock clock;
    EventQueue events;
    uint64_t tick = 0;
    std::vector<restta::game::GameEvent> spawned;
    void run(Bugholes& holes, UnitList& units, int n) {
        for (int i = 0; i < n; ++i) {
            ++tick;
            events.begin_tick(tick);
            clock.begin_tick(static_cast<double>(tick) / 30.0);
            holes.tick(units, events, clock.time(), tick);
            for (const auto& e : events.events())
                if (e.kind == EventKind::BugSpawned && e.tick == tick) spawned.push_back(e);
        }
    }
};

// Wegnetz, Karte und bh-Dateien eines Einsatzes aus RESTTA_DATA, wie die Engine sie an create gibt.
struct MissionNet {
    restta::nav::NavMesh mesh;
    restta::world::MapFile map;
    std::vector<restta::mission::MissionBughole> files;
    int nodes = 0;  // Typ-9-Knoten mit Bit 24
};

inline MissionNet load_mission_net(const restta::files::FileSystem& fs, std::string_view name) {
    MissionNet net;
    auto nf = restta::nav::load_nav_file(fs, name);
    REQUIRE(nf.ok());
    auto mesh = restta::nav::NavMesh::build(*nf);
    REQUIRE(mesh.ok());
    net.mesh = mesh.take();
    for (const auto& n : net.mesh.nodes()) {
        if (n.type() != restta::nav::kTypeBughole || !(n.flags & restta::mission::kNodeBughole)) continue;
        ++net.nodes;
        restta::Diagnostics fd;
        auto f = restta::mission::load_bughole(fs, name, n.note, &fd);
        if (!f) continue;
        restta::mission::MissionBughole mb;
        mb.note = n.note;
        mb.file = f.take();
        net.files.push_back(std::move(mb));
    }
    auto map = restta::world::load_map_file(fs, name);
    REQUIRE(map.ok());
    net.map = map.take();
    return net;
}

inline restta::game::GameEvent control_event(int32_t id, int32_t what, float value = 0.0f, vec3 pos = {}) {
    restta::game::GameEvent e;
    e.kind = EventKind::BugholeControl;
    e.a = id;
    e.b = what;
    e.value = value;
    e.pos = pos;
    return e;
}

inline restta::game::GameEvent mark_event(const char* text, int32_t a, int32_t b = 0, float value = 0.0f) {
    restta::game::GameEvent e;
    e.kind = EventKind::ScriptSignal;
    e.text = text;
    e.a = a;
    e.b = b;
    e.value = value;
    return e;
}

// Ein Loch mit der bh-Datei text an der Stelle x; site bestimmt, ob es dynamisch oder Feature-Loch ist.
inline UnitId add_hole_at(Bugholes& holes, UnitList& units, float x, const char* text, bool feature) {
    const auto file = file_of(text);
    const UnitId u = add_hole_unit(units, {x, 0, 0});
    holes.add(*units.find(u), site({x, 0, 0}, feature), &file, test_level());
    return u;
}

// Ein dynamisches Loch mit der bh-Datei text an der Stelle x.
inline UnitId add_hole(Bugholes& holes, UnitList& units, float x, const char* text) {
    return add_hole_at(holes, units, x, text, kDynamic);
}

// Ein Feature-Loch mit der bh-Datei text an der Stelle x.
inline UnitId add_feature_hole(Bugholes& holes, UnitList& units, float x, const char* text) {
    return add_hole_at(holes, units, x, text, kFeature);
}

inline bool invulnerable(const UnitList& units, UnitId u) {
    return units.find(u)->has(restta::game::units::UnitInvulnerable);
}

}  // namespace
