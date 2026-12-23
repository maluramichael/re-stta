// Gemeinsame Helfer der Tests des Bewegers (test_move.cpp, test_move_separation.cpp): feste Werte, Simulation mit
// Ereignissen, Laufbefehl wie die Gesten, kleine Wegnetze. Anonymer Namensraum, damit jede Testdatei ihre eigene
// Kopie bekommt (architektur.md 7).
#pragma once

#include "test.h"

#include "core/frame_clock.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/commands.h"
#include "mission/move.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

#include <cstdint>
#include <utility>
#include <vector>

namespace {

namespace movetest {

using namespace restta;
using namespace restta::mission;
using game::EventKind;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitList;

// Feste Werte für Rechnungen von Hand: 2 m/s, sofortige Beschleunigung, sofortiges Drehen, Ankunft 0,5 m, kein
// Bremsweg (Routenende steuert wie 0x49c720).
inline MoveParams fixed_params(float accel = 1e6f) {
    MoveParams p;
    p.max_speed = 2.0f;
    p.acceleration = accel;
    p.turn_rate = 100.0f;
    p.follow.radius = 0.5f;
    p.follow.advance_radius = 0.1f;
    p.follow.arrive_radius = 0.5f;
    p.follow.brake_distance = 0.0f;
    return p;
}

// Ein Teilschritt von 1/16 s (unter 1/15 s: SubStepper teilt nicht), Strecke 0,125 m je Tick bei 2 m/s.
inline FrameTime sixteenth() {
    FrameTime t;
    t.seconds = 0.0625;
    t.seconds_avg = 0.0625;
    return t;
}

inline Unit soldier(vec3 pos, float yaw = 0.0f) {
    Unit u;
    u.kind = game::units::UnitKind::Soldier;
    u.side = game::units::Side::Human;
    u.place(pos, yaw);
    return u;
}

inline int count_events(const game::EventQueue& q, EventKind k, UnitId id, uint64_t tick) {
    int n = 0;
    for (const game::GameEvent& e : q.events())
        if (e.kind == k && e.unit == id && e.tick == tick) ++n;
    return n;
}

// Simulation mit Ereignissen: Ticks ab 1, begin_tick wie die Szene.
struct Sim {
    UnitList units;
    game::EventQueue events;
    uint64_t tick = 0;
    FrameTime time = sixteenth();

    void step(MovementSystem& ms) {
        ++tick;
        events.begin_tick(tick);
        ms.tick(units, events, time, tick);
    }
    bool happened(EventKind k, UnitId id) const { return count_events(events, k, id, tick) > 0; }
    // Laufbefehl wie die Gesten (DirectCommandSink).
    void move(std::vector<UnitId> ids, vec3 point, int formation = -1, vec3 facing = {}) {
        DirectCommandSink sink(units, &events);
        Command c;
        c.kind = CommandKind::Move;
        c.units = std::move(ids);
        c.point = point;
        c.formation = formation;
        c.facing = facing;
        sink.issue(c);
    }
};

constexpr uint32_t kCorner = 0x10000u;

struct Net {
    nav::NavFile file;
    int line = 1;
    void node(int32_t id, uint32_t flags, float x, float y) {
        nav::FileNode n;
        n.id = id;
        n.flags = flags;
        n.pos = {x, y, 0.0f};
        n.radius = 2.0f;
        n.line = line++;
        file.nodes.push_back(n);
    }
    nav::FileNode& get(int32_t id) {
        for (nav::FileNode& n : file.nodes)
            if (n.id == id) return n;
        REQUIRE(false);
        return file.nodes.front();
    }
    void link(int32_t a, int32_t b, uint32_t flags = 256, float w = 10.0f) {
        get(a).links.push_back(nav::FileLink{a, b, flags, w, 1});
        get(b).links.push_back(nav::FileLink{b, a, flags, w, 1});
    }
};

// A (0..10, 0..10), B (10..20, 0..10), C (10..20, 10..20): Weg von A nach C nur über B.
inline nav::NavMesh l_mesh() {
    Net n;
    n.node(100, 0, 5, 5);
    n.node(101, 0, 15, 5);
    n.node(102, 0, 15, 15);
    n.node(1, kCorner, 0, 0);
    n.node(2, kCorner, 10, 0);
    n.node(3, kCorner, 10, 10);
    n.node(4, kCorner, 0, 10);
    n.node(5, kCorner, 20, 0);
    n.node(6, kCorner, 20, 10);
    n.node(7, kCorner, 20, 20);
    n.node(8, kCorner, 10, 20);
    n.link(1, 2);
    n.link(2, 3);
    n.link(3, 4);
    n.link(4, 1);
    n.link(2, 5);
    n.link(5, 6);
    n.link(6, 3);
    n.link(6, 7);
    n.link(7, 8);
    n.link(8, 3);
    n.link(100, 101, 0);
    n.link(101, 102, 0);
    auto r = nav::NavMesh::build(n.file);
    REQUIRE(r.ok());
    return r.take();
}

}  // namespace movetest

}  // namespace
