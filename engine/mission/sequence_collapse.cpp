// Einsturz einer Wand und Trümmer (mission/sequence_class_table.h SequenceCollapses, set_map_structure aus
// mission/sequence_player.h; Paket w10-sequenzen).
//
// Belege (Nvidia-Stand):
// - c1m7_ss5_message_509c80 Fall 0 (CollapseWall): 0x1c17 an die Wand, dann spawn_random_debris_4722c0(0x589230, 15,
//   0x33, 7000.0).
// - entry_eb_message_494d30 (Klasse 0xeb): Nachricht 1 sucht je das nächste Kartenobjekt mit dem Klassennamen der
//   heilen und der zerstörten Fassung (Tabellen 0x58d190, 0x58d4e8, obj_nearest_by_name1c_c8_54ab50), zeigt das heile,
//   verbirgt das zerstörte und legt mit Typschalter 2 (0x58def0) das Einsturzmodell (0x58d840) verborgen an der Lage
//   der heilen Instanz ohne Drehung an. 0x1c17: beide Kartenobjekte aus, Einsturzmodell sichtbar und seine Spur einmal;
//   an ihrem Ende noch einmal 0x1c17: zerstörtes Objekt an, Modell frei.
// - spawn_random_debris_4722c0: je Fels am Punkt plus 0x55c494 (1.8) in der Höhe, Richtung (2r - 1, 2r - 1, 2r)
//   normiert, Tempo force * (2/3 + r/3) als 0x1c13; r = rand() / 32767.
// - entry_bc_message_472440: 0x1c13 teilt durch die Masse (+0x9c), Drehachse und Drehtempo (r + 1.5) zufällig;
//   Nachricht 8 je Bild: z-Tempo - 9.8 je s, Strahl entlang der Bewegung; beim Treffer ruht der Fels bei Tempo <= 2
//   (0x55c358), sonst neue Geschwindigkeit (Richtung + 2 · Normale) · Tempo · 0.25 (0x55c418). Felsen bleiben liegen.
#include "mission/sequence_class_table.h"

#include "core/files.h"
#include "core/log.h"
#include "game/units/unit_anim_table.h"
#include "world/world.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::mission {

namespace units = game::units;

namespace {

constexpr float kHalfPi = 1.57079632679f;
constexpr float kRandScale = 1.0f / 32767.0f;  // 0x55c4ac
constexpr float kGravity = 9.8f;               // 0x55c464
constexpr float kRestSpeed = 2.0f;             // 0x55c358
constexpr float kBounce = 0.25f;               // 0x55c418
constexpr float kSpinBase = 1.5f;              // 0x55c354
constexpr float kFallLimit = 50.0f;            // ABWEICHUNG: Fels ohne Boden verschwindet 50 m unter dem Wurfpunkt

float random_unit(MsvcRand& rng) {
    return static_cast<float>(rng.next()) * kRandScale;
}

// Nächste Instanz mit dem Klassennamen, Abstand zur Lage der Struktur.
std::optional<uint32_t> nearest_instance(const world::MapFile& map, std::string_view class_name, vec3 at) {
    std::optional<uint32_t> best;
    float best_d2 = 0.0f;
    for (size_t i = 0; i < map.instances.size(); ++i) {
        const world::Instance& inst = map.instances[i];
        if (!files::iequals(inst.class_name, class_name)) continue;
        const vec3 d = vec3{inst.to_world.m[12], inst.to_world.m[13], inst.to_world.m[14]} - at;
        const float d2 = dot(d, d);
        if (!best || d2 < best_d2) {
            best = static_cast<uint32_t>(i);
            best_d2 = d2;
        }
    }
    return best;
}

void remove_unit(units::UnitList& units, const SequencePlayer::Hooks& hooks, units::UnitId id) {
    if (id == units::kNoUnit) return;
    if (hooks.remove)
        hooks.remove(id);
    else
        units.remove(id);
}

}  // namespace

std::optional<vec3> set_map_structure(world::World& world, const units::Unit& unit, MapStructureState state) {
    const units::StructureWithoutModel* s = units::structure_without_model(unit.type);
    if (!s || s->reason != units::NoModelReason::MapObject || s->map_object.empty() || !world.loaded())
        return std::nullopt;
    const world::MapFile& map = world.map();
    const std::optional<uint32_t> intact = nearest_instance(map, s->map_object, unit.position);
    if (!intact) return std::nullopt;
    const auto show = [&world](uint32_t instance, bool visible) {
        if (visible)
            world.set_instance_flags(instance, 0, world::kInstanceHidden);
        else
            world.set_instance_flags(instance, world::kInstanceHidden, 0);
    };
    show(*intact, state == MapStructureState::Intact);
    if (!s->map_object_damaged.empty())
        if (const auto damaged = nearest_instance(map, s->map_object_damaged, unit.position))
            show(*damaged, state == MapStructureState::Destroyed);
    const mat4& m = map.instances[*intact].to_world;
    return vec3{m.m[12], m.m[13], m.m[14]};
}

void SequenceCollapses::start(units::UnitList& units, const SequencePlayer::Hooks& hooks, const Collapse& collapse) {
    start_wall(units, hooks, collapse);
    throw_debris(units, hooks, collapse.data);
}

void SequenceCollapses::start_wall(units::UnitList& units, const SequencePlayer::Hooks& hooks,
                                   const Collapse& collapse) {
    const std::optional<vec3> at =
        hooks.map_structure ? hooks.map_structure(collapse.structure, MapStructureState::Collapsing) : std::nullopt;
    if (at) {
        Wall w;
        w.structure = collapse.structure;
        w.seconds = collapse.data.model_seconds;
        SpawnRequest req;
        req.model = std::string(collapse.data.model);
        req.side = units::Side::Computer;
        req.position = *at;
        req.yaw = -kHalfPi;  // ohne Drehung (unit_model_to_world schlägt die Vierteldrehung auf)
        req.flags = units::UnitNoSelect | units::UnitInvulnerable;
        w.model = hooks.spawn ? hooks.spawn(req) : units::kNoUnit;
        if (units::Unit* u = units.find(w.model)) {
            u->place(*at, req.yaw);
            u->radius = 0.0f;
            u->set_anim(units::UnitAnim::Special, collapse.tick);  // Animation 0 "collapse" einmal
        }
        walls_.push_back(w);
        log::info("Wand stürzt ein: %s an (%.1f, %.1f, %.1f)", req.model.c_str(), at->x, at->y, at->z);
    } else {
        log::info("Sequenz: Einsturz ohne Kartenobjekt (Einheit %u)", collapse.structure);
    }
}

void SequenceCollapses::throw_debris(units::UnitList& units, const SequencePlayer::Hooks& hooks,
                                     const SequenceCollapseData& data) {
    if (!hooks.rng) {
        log::info("Sequenz: Trümmer ohne Zufall des Einsatzes ausgelassen");
        return;
    }
    const units::StructureModel* rock = units::structure_model(static_cast<units::TypeId>(data.debris_type));
    if (!rock || rock->models.empty() || data.debris_mass <= 0.0f || !hooks.spawn) return;
    MsvcRand& rng = *hooks.rng;
    const vec3 start = data.debris_point + vec3{0.0f, 0.0f, data.debris_lift};
    for (int32_t i = 0; i < data.debris_count; ++i) {
        // vermutet: die Klasse wählt die Variante beim Anlegen per rand (Typ 0x33, drei Felsmodelle).
        const size_t variant = static_cast<size_t>(rng.next()) % rock->models.size();
        vec3 dir;
        dir.x = 2.0f * random_unit(rng) - 1.0f;
        dir.y = 2.0f * random_unit(rng) - 1.0f;
        dir.z = 2.0f * random_unit(rng);
        dir = normalize(dir);
        const float speed = data.debris_force * (2.0f / 3.0f + random_unit(rng) / 3.0f) / data.debris_mass;
        for (int k = 0; k < 3; ++k) (void)rng.next();  // Drehachse; ABWEICHUNG: die Engine dreht nur um z
        const float spin = random_unit(rng) + kSpinBase;
        SpawnRequest req;
        req.model = std::string(rock->models[variant].path);
        req.side = units::Side::Computer;
        req.position = start;
        req.flags = units::UnitNoSelect | units::UnitInvulnerable;
        const units::UnitId id = hooks.spawn(req);
        units::Unit* u = units.find(id);
        if (!u) continue;
        u->place(start, 0.0f);
        u->radius = 0.0f;  // Kulisse: niemand weicht ihr aus
        debris_.push_back({id, dir * speed, spin, start.z});
    }
}

void SequenceCollapses::tick(units::UnitList& units, const SequencePlayer::Hooks& hooks, double seconds,
                             uint64_t tick) {
    const float dt = static_cast<float>(seconds);
    for (Wall& w : walls_) {
        w.seconds -= seconds;
        if (w.seconds > 1e-6) continue;
        if (hooks.map_structure) (void)hooks.map_structure(w.structure, MapStructureState::Destroyed);
        remove_unit(units, hooks, w.model);
        w.model = units::kNoUnit;
        w.seconds = -1.0;
    }
    std::erase_if(walls_, [](const Wall& w) { return w.seconds < 0.0; });

    std::erase_if(debris_, [&](Debris& d) {
        units::Unit* u = units.find(d.unit);
        if (!u) return true;
        d.velocity.z -= dt * kGravity;
        vec3 p = u->position + d.velocity * dt;
        std::optional<float> floor;
        if (hooks.floor)
            floor = hooks.floor(vec3{p.x, p.y, std::max(u->position.z, p.z) + 0.1f});
        else if (hooks.ground)
            floor = hooks.ground(p.x, p.y);
        bool rest = false;
        if (floor && p.z <= *floor && d.velocity.z < 0.0f) {
            p.z = *floor;
            const float speed = length(d.velocity);
            if (speed <= kRestSpeed) {
                d.velocity = {};
                rest = true;
            } else {
                // ABWEICHUNG: Normale des Bodens senkrecht statt der des getroffenen Dreiecks.
                d.velocity = (d.velocity / speed + vec3{0.0f, 0.0f, 2.0f}) * (speed * kBounce);
            }
        }
        if (p.z < d.floor_from - kFallLimit) {
            remove_unit(units, hooks, d.unit);
            return true;
        }
        u->position = p;
        u->draw_position.store(tick, p);
        if (!rest) {
            u->yaw += d.spin * dt;
            u->draw_yaw.store(tick, units::Heading{u->yaw});
        }
        return rest;
    });
}

std::vector<std::string> SequenceCollapses::debug_lines(const units::UnitList& units) const {
    std::vector<std::string> out;
    char line[160];
    for (const Wall& w : walls_) {
        const units::Unit* u = units.find(w.model);
        std::snprintf(line, sizeof line, "einsturz: struktur=%u modell=%u rest=%.2f s lage=(%.1f, %.1f, %.1f)",
                      w.structure, w.model, w.seconds, u ? u->position.x : 0.0f, u ? u->position.y : 0.0f,
                      u ? u->position.z : 0.0f);
        out.emplace_back(line);
    }
    if (!debris_.empty()) {
        std::snprintf(line, sizeof line, "trümmer_fliegen: %zu", debris_.size());
        out.emplace_back(line);
    }
    return out;
}

}  // namespace restta::mission
