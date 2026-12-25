// The royal warrior's leap in the mission (game/pounce.h): wind-up on the spot, ballistic flight, landing. The unit is
// airborne for all of it, so movement leaves it alone and weapons give it neither claw nor flinch.
#include "ai/bug_ai.h"

#include "game/pounce.h"

#include <cmath>

namespace restta::ai {

using game::units::kNoUnit;
using game::units::Unit;
using game::units::UnitAnim;
using game::units::UnitList;

namespace {

constexpr float kLandSeconds = 0.8f;  // without models (tests)
constexpr float kDone = 1e-4f;

void face(Unit& u, vec3 point) {
    u.yaw = std::atan2(point.y - u.position.y, point.x - u.position.x);
}

}  // namespace

bool BugAi::may_pounce(const Unit& u, const Unit& t) const {
    if (!world_.ground || u.airborne) return false;
    const vec3 d = t.position - u.position;
    if (!(dot(d, d) > game::kPounceMinDistanceSq)) return false;
    // The target counts every bug that has it (+0x20c), the leaper included: one is the limit.
    for (const auto& [id, other] : brains_) {
        if (id != u.id && other.target == t.id) return false;
    }
    return true;
}

void BugAi::start_pounce(Unit& u, BugBrain& b, const Unit& t, uint64_t tick) {
    b.pounce = Pounce{};
    b.pounce->left = game::kPounceWindupSeconds;
    b.state = BugAiState::Pounce;
    u.airborne = true;
    u.order = {};
    u.velocity = {};
    face(u, t.position);
    u.set_anim(UnitAnim::Leap, tick);
}

void BugAi::end_pounce(Unit& u, BugBrain& b, uint64_t tick) {
    b.pounce.reset();
    b.state = BugAiState::Choose;
    u.airborne = false;
    u.velocity = {};
    if (u.alive()) u.set_anim(UnitAnim::Idle, tick);
}

void BugAi::wind_up(UnitList& units, Unit& u, BugBrain& b, uint64_t tick) const {
    Pounce& p = *b.pounce;
    const Unit* t = b.target != kNoUnit ? units.find(b.target) : nullptr;
    if (!u.alive() || !t || !can_be_target(*t)) {
        end_pounce(u, b, tick);
        return;
    }
    face(u, t->position);
    u.target = t->id;
    u.order = {};
    u.set_anim(UnitAnim::Leap, tick);
    p.left -= elapsed_s_;
    if (p.left <= kDone) {
        p.velocity = game::pounce_velocity(u.position, t->position, u.yaw);
        p.phase = Pounce::Phase::Air;
    }
}

void BugAi::pounce_flight(Unit& u, BugBrain& b, uint64_t tick) {
    Pounce& p = *b.pounce;
    p.velocity.z -= game::kPounceGravity * elapsed_s_;
    u.position = u.position + p.velocity * elapsed_s_;
    u.velocity = p.velocity;
    if (u.alive()) {
        const float leap = world_.clip_seconds ? world_.clip_seconds(u, "pounceleap") : 0.0f;
        u.set_anim(p.age < leap ? UnitAnim::Leap : UnitAnim::LeapLoop, tick);
    }
    const float floor = world_.ground(u.position.x, u.position.y).value_or(u.position.z);
    if (p.velocity.z >= 0.0f || u.position.z > floor) return;
    u.position.z = floor;
    u.velocity = {};
    if (!u.alive()) {
        end_pounce(u, b, tick);
        return;
    }
    const float clip = world_.clip_seconds ? world_.clip_seconds(u, "pounceland") : 0.0f;
    p.left = clip > 0.0f ? clip : kLandSeconds;
    p.phase = Pounce::Phase::Land;
    u.landing = true;
    u.set_anim(UnitAnim::LeapLand, tick);
}

void BugAi::pounce_step(UnitList& units, Unit& u, BugBrain& b, uint64_t tick) {
    Pounce& p = *b.pounce;
    p.age += elapsed_s_;
    // Each step may end the pounce, p is gone then.
    if (p.phase == Pounce::Phase::Windup) {
        wind_up(units, u, b, tick);
    } else if (p.phase == Pounce::Phase::Air) {
        pounce_flight(u, b, tick);
    } else {
        p.left -= elapsed_s_;
        if (!u.alive() || p.left <= kDone) end_pounce(u, b, tick);
    }
    u.draw_position.store(tick, u.position);
    u.draw_yaw.store(tick, game::units::Heading{u.yaw});
}

}  // namespace restta::ai
