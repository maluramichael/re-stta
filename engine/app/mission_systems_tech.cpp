// Tech items of the soldiers and the nova bomb in the mission (app/mission_systems_tech.h).
#include "app/mission_systems.h"

#include <utility>

namespace restta::app {

namespace units = game::units;

void MissionTech::tick(units::UnitList& units, game::EventQueue& events, const FrameTime& t) {
    frame_seconds = t.seconds_avg;
    if (items) items->tick(units, events, t.tick);
    if (nova) nova->tick(units, events, t.tick);
}

std::vector<vec3> MissionTech::clouds() const {
    std::vector<vec3> out;
    if (items)
        for (const game::TechSystem::Gas& g : items->gas())
            if (g.landed) out.push_back(g.position);
    return out;
}

void MissionTech::draw(render::SceneSink& sink, const world::CameraView& view) const {
    if (nova && items && drawer) drawer->draw(*nova, *items, sink, view);
}

// Phase C before the weapons, hits through the damage path of the projectiles.
void MissionSystems::make_tech() {
    const auto damage = [this](units::UnitList& list, game::EventQueue& events, const game::AreaHit& hit,
                               uint64_t tick) {
        if (units::Unit* u = list.find(hit.target))
            (void)projectiles_->apply_damage(list, events, hit.source, hit.owner, hit.center, *u, hit.distance,
                                             u->position, hit.direction, static_cast<float>(tech_.frame_seconds), tick);
    };
    const auto sound = [this](int effect, vec3 at) {
        if (audio_) (void)audio_->play_effect(effect, at);
    };
    tech_.nova = std::make_unique<game::NovaBombSystem>();
    tech_.nova->set_damage(damage);
    tech_.nova->set_sound(sound);
    game::TechSystem::Hooks h;
    h.open_hole = [this](units::UnitId id) {
        const mission::Bughole* hole = bugholes_ ? bugholes_->find(id) : nullptr;
        return hole && hole->state == mission::HoleState::Open;
    };
    // 0x343 and 0x34f: the hole is gone for the mission like a destroyed one, without the explosion (b = 1).
    h.close_hole = [this](units::UnitId id, units::UnitId thrower) {
        units::Unit* u = rt_.units().find(id);
        if (!u) return;
        u->flags |= units::UnitDead;
        u->health = 0.0f;
        u->state = units::UnitState::Dead;
        u->killer = thrower;
        game::GameEvent k;
        k.kind = game::EventKind::UnitKilled;
        k.unit = id;
        k.other = thrower;
        k.a = u->type;
        k.b = 1;
        k.pos = u->position;
        rt_.events().push(std::move(k));
    };
    h.damage = damage;
    h.sound = sound;
    tech_.items = std::make_unique<game::TechSystem>(*attr_, *tech_.nova, std::move(h));
}

}  // namespace restta::app
