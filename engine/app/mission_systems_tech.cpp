// Tech items of the soldiers and the nova bomb in the mission (app/mission_systems_tech.h).
#include "app/mission_systems.h"

#include <utility>

namespace restta::app {

namespace units = game::units;

namespace {

struct RocketWorld {
    const units::AttrTable& attr;
    const world::World& world;
    game::ProjectileSystem& projectiles;
};

// Micro rockets of the Marauder suits: values from the attribute table, the world stops a rocket, the explosion picture
// is that of the projectiles. Damage and sound come from the caller.
std::unique_ptr<game::MicroRocketSystem> make_rockets(const RocketWorld& w, MsvcRand& rng,
                                                      game::MicroRocketSystem::Hooks h) {
    const units::AttrRecord& launcher = w.attr[game::kMicroRocketType];
    game::MicroRocketSpecs specs;
    specs.reach = w.attr[game::kMicroRocketReachType].stats.range;
    specs.salvos = launcher.num_harness_clips;
    specs.pack_price = w.attr[game::kMicroRocketAmmoType].context_value;
    specs.blast = launcher.stats.range;
    h.blocked = [ray = game::ray_test_for(w.world)](vec3 a, vec3 b) { return ray(a, b).has_value(); };
    h.targetable = [&attr = w.attr](const units::Unit& u) {
        return (attr[u.type].flags & game::kMicroRocketTargetFlags) != 0;
    };
    h.explosion = [&projectiles = w.projectiles](vec3 at, float size, uint64_t tick) {
        projectiles.add_visual({game::ShotVisualKind::Blast, at, {size, 0.0f, 0.0f}, tick, game::kBlastTicks});
    };
    auto rockets = std::make_unique<game::MicroRocketSystem>(rng, specs);
    rockets->set_hooks(std::move(h));
    return rockets;
}

// Shield domes of the command suit and the psychic; their net objects go into the path net.
std::unique_ptr<game::ShieldSystem> make_shields(game::ShieldSystem::Hooks h) {
    auto shields = std::make_unique<game::ShieldSystem>();
    shields->set_hooks(std::move(h));
    return shields;
}

}  // namespace

void MissionTech::tick(units::UnitList& units, game::EventQueue& events, const FrameTime& t) {
    frame_seconds = t.seconds_avg;
    if (items) items->tick(units, events, t.tick);
    if (nova) nova->tick(units, events, t.tick);
    if (rockets) rockets->tick({units, events, t.seconds, t.tick});
    if (psychic) psychic->tick(units, events, t.seconds);
    if (shields) shields->tick(units, events, t.seconds, t.tick);
}

std::vector<vec3> MissionTech::clouds() const {
    std::vector<vec3> out;
    if (items)
        for (const game::TechSystem::Gas& g : items->gas())
            if (g.landed) out.push_back(g.position);
    return out;
}

void MissionTech::draw(render::SceneSink& sink, const world::CameraView& view, const DrawTime& time) const {
    if (nova && items && drawer) drawer->draw(*nova, *items, sink, view);
    if (rockets) game::draw_micro_rockets(rockets->salvos(), sink, view, time);
    if (shields && shield_drawer) shield_drawer->draw(*shields, sink, view, time.tick);
    if (psychic && drawn_units) game::draw_psychic({*psychic, *drawn_units, psychic_textures}, sink, view);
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
    game::ShieldSystem::Hooks s;
    s.sound = sound;
    s.loop = [this](int channel, int effect, const vec3* at) -> int {
        if (!audio_) return audio::kNoChannel;
        return audio_->follow_effect(channel, effect, at ? std::optional<vec3>(*at) : std::nullopt);
    };
    if (nav_) {
        s.block = [this](vec3 at, float radius) { return nav_->add_dynamic_object(at, radius, ""); };
        s.unblock = [this](uint32_t net) { (void)nav_->remove_dynamic_object(net); };
    }
    tech_.shields = make_shields(std::move(s));
    tech_.psychic = std::make_unique<game::PsychicSystem>(*attr_, *tech_.shields);
    tech_.psychic->set_sound(sound);
    tech_.drawn_units = &rt_.units();
    tech_.nova = std::make_unique<game::NovaBombSystem>();
    tech_.nova->set_damage(damage);
    tech_.nova->set_sound(sound);
    game::MicroRocketSystem::Hooks r;
    r.damage = damage;
    r.sound = sound;
    tech_.rockets = make_rockets({*attr_, scene_.world(), *projectiles_}, rt_.rng(), std::move(r));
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
