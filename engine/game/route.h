// Waypoints of the soldiers (HUD COM7 to COM9). The original stores up to eight points in the soldier (message 0x21f),
// starts them with 0x26a (1: once, 0: patrol) as its order 5 (unit_command_update_424f70 0x424f70) and walks them back
// and forth (index_pingpong_424d30 0x424d30). Here a leg is a Move order with UnitOrder::route, so every other order
// ends the walk and keeps the points.
#pragma once

#include "game/units/unit.h"

#include <algorithm>
#include <span>

namespace restta::game {

inline constexpr size_t kMaxRoutePoints = 8;  // 96 bytes at +0x74 of the input state (0x480d40)
inline constexpr float kRouteArrive = 5.0f;   // m, +0x28 of the order entry that 0x26a adds
inline constexpr float kRouteEngage = 20.0f;  // m, a target this close stops the walk (0x55c3b8 = 400)

inline void set_route(units::Unit& u, std::span<const vec3> points) {
    u.route = {};
    u.route.points.assign(points.begin(), points.begin() + std::min(points.size(), kMaxRoutePoints));
}

// The order to the next point.
inline void walk_leg(units::Unit& u) {
    u.order = {};
    u.order.kind = units::OrderKind::Move;
    u.order.point = u.route.points[static_cast<size_t>(u.route.next)];
    u.order.route = true;
}

// 0x26a: going once needs one point, a patrol two. false: nothing to walk.
inline bool start_route(units::Unit& u, bool once) {
    if (u.route.points.size() < (once ? 1u : 2u)) return false;
    u.route.once = once;
    walk_leg(u);
    return true;
}

// Index of the point after this one; false when a single walk is done.
inline bool next_point(units::Route& r) {
    const int n = static_cast<int>(r.points.size());
    r.next += r.back ? -1 : 1;
    if (r.next >= 0 && r.next < n) return true;
    if (r.once) return false;
    r.back = !r.back;
    r.next = r.back ? n - 2 : 1;
    return r.next >= 0 && r.next < n;
}

// Once per tick before movement: a soldier that reached its point, or whose movement gave up, takes the next one.
// ponytail: with two unreachable points the path is searched again every other tick.
inline void tick_routes(units::UnitList& list) {
    list.for_each([](units::Unit& u) {
        if (!u.order.route || !u.alive()) return;
        if (u.order.kind == units::OrderKind::Move && units::distance_xy(u.position, u.order.point) > kRouteArrive)
            return;
        if (u.order.kind != units::OrderKind::Move && u.order.kind != units::OrderKind::None) return;
        if (next_point(u.route)) {
            walk_leg(u);
        } else {  // the original forgets the waypoints after a single walk (clear_fields_424f10)
            u.route = {};
            u.order = {};
        }
    });
}

}  // namespace restta::game
