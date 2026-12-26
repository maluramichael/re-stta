// game/route.h: a soldier walks the waypoints back and forth (patrol) or once (goto), and another order ends the walk.
#include "test.h"

#include "game/events.h"
#include "game/route.h"
#include "mission/commands.h"

#include <vector>

namespace restta {
namespace {

namespace units = game::units;

struct Squad {
    units::UnitList list;
    game::EventQueue events;
    mission::DirectCommandSink sink{list, &events};
    units::UnitId id = 0;

    Squad() {
        units::Unit u;
        u.kind = units::UnitKind::Soldier;
        u.side = units::Side::Human;
        id = list.add(u);
        list.select(id);
    }
    units::Unit& unit() { return *list.find(id); }
    void command(mission::CommandKind kind, std::vector<vec3> points = {}) {
        mission::Command c;
        c.kind = kind;
        c.route = std::move(points);
        sink.issue(c);
    }
    // Puts the soldier on its goal, runs the step and returns the x of the next goal (-1 without a route).
    float arrive() {
        unit().position = unit().order.point;
        game::tick_routes(list);
        return unit().order.route ? unit().order.point.x : -1.0f;
    }
};

const std::vector<vec3> three_points{{10, 0, 0}, {20, 0, 0}, {30, 0, 0}};

}  // namespace

TEST("game: waypoints are patrolled back and forth") {
    Squad s;
    s.command(mission::CommandKind::SetRoute, three_points);
    CHECK(s.unit().order.kind == units::OrderKind::None);
    s.command(mission::CommandKind::Patrol);
    CHECK_NEAR(s.unit().order.point.x, 10.0f, 1e-4);
    for (const float x : {20.0f, 30.0f, 20.0f, 10.0f, 20.0f}) CHECK_NEAR(s.arrive(), x, 1e-4);
    // Short of the point by more than 5 m: stays on this leg; a leg the movement gave up goes on to the next one.
    s.unit().position = {0, 0, 0};
    game::tick_routes(s.list);
    CHECK_NEAR(s.unit().order.point.x, 20.0f, 1e-4);
    s.unit().order.kind = units::OrderKind::None;
    game::tick_routes(s.list);
    CHECK_NEAR(s.unit().order.point.x, 30.0f, 1e-4);
}

TEST("game: waypoints walked once are forgotten, another order keeps them") {
    Squad s;
    s.command(mission::CommandKind::SetRoute, three_points);
    s.command(mission::CommandKind::GotoRoute);
    s.command(mission::CommandKind::Stop);
    CHECK(!s.unit().order.route);
    game::tick_routes(s.list);
    CHECK(s.unit().order.kind == units::OrderKind::Stop);
    CHECK_EQ(s.unit().route.points.size(), size_t{3});
    s.command(mission::CommandKind::GotoRoute);
    CHECK_NEAR(s.arrive(), 20.0f, 1e-4);
    CHECK_NEAR(s.arrive(), 30.0f, 1e-4);
    CHECK_NEAR(s.arrive(), -1.0f, 1e-4);
    CHECK(s.unit().order.kind == units::OrderKind::None);
    CHECK(s.unit().route.points.empty());
}

TEST("game: waypoints need two points to patrol, eight at most") {
    Squad s;
    s.command(mission::CommandKind::SetRoute, {{10, 0, 0}});
    s.command(mission::CommandKind::Patrol);
    CHECK(!s.unit().order.route);
    s.command(mission::CommandKind::GotoRoute);
    CHECK(s.unit().order.route);
    s.command(mission::CommandKind::SetRoute, std::vector<vec3>(12, vec3{1, 1, 0}));
    CHECK_EQ(s.unit().route.points.size(), size_t{8});
}

}  // namespace restta
