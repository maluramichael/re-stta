// Private helpers of the movement system (mission/move.h), shared by move.cpp and the files split off it.
#pragma once

#include "core/math.h"
#include "game/units/unit.h"
#include "nav/obstacles.h"

#include <cmath>

namespace restta::mission::move_detail {

inline constexpr float kPi = 3.14159265358979323846f;

inline float plane_len(vec3 v) {
    return std::sqrt(v.x * v.x + v.y * v.y);
}
inline float plane_dist_sq(vec3 a, vec3 b) {
    const float dx = b.x - a.x, dy = b.y - a.y;
    return dx * dx + dy * dy;
}

// vec3_normalize_53ca50 in der Ebene: Länge 0 (oder NaN) bleibt unverändert.
inline vec3 normalize_plane(vec3 v) {
    const float s = v.x * v.x + v.y * v.y;
    if (s == 0.0f || s != s) return vec3{v.x, v.y, 0.0f};
    const float inv = 1.0f / std::sqrt(s);
    return vec3{v.x * inv, v.y * inv, 0.0f};
}

inline bool movable(const game::units::Unit& u) {
    return u.alive() && !u.airborne && !u.shielded() && u.kind != game::units::UnitKind::Structure &&
           u.kind != game::units::UnitKind::Object;
}

// Steht der Nachbar dem Trennen überhaupt im Weg (verladen oder sterbend nicht; Soldatenzustand 8/9 im Original)?
inline bool tangible(const game::units::Unit& u) {
    return !u.has(game::units::UnitHidden) && u.state != game::units::UnitState::Dying;
}

inline nav::Walker walker_of(const game::units::Unit& u) {
    return u.kind == game::units::UnitKind::Bug ? nav::Walker::Bug : nav::Walker::Other;
}

}  // namespace restta::mission::move_detail
