// Geschosse, Schussbilder und Schaden (Kopf in game/projectiles.h).
#include "game/projectiles.h"

#include "render/scene_sink.h"
#include "world/camera.h"
#include "world/world.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace restta::game {

using namespace units;

namespace {

constexpr float kTinyLength = 1e-6f;

// Größen und Farben der Schussbilder.
// ABWEICHUNG: Das Original zeichnet den Strahl des Leichtgewehrs mit draw_quad_line_4628f0 (Textur
// "sprites/effects/fx_02.ppm", 0x56544c) und die Leuchtspur der Smart Rifle mit draw_quad_seg_468b90 sowie
// Mündungsfeuer "sprites/effects/muzzlf03.ppm" (0x56540c) und einem Licht (light_entry_add_53ed30); Breiten, Farben
// und das Licht sind nicht gelesen. Hier schlichte Streifen und Vierecke mit vermuteten Maßen.
constexpr float kBeamWidth = 0.08f;
constexpr float kTracerWidth = 0.03f;
constexpr float kFlashSize = 0.25f;
constexpr float kImpactSize = 0.2f;
constexpr float kProjectileSize = 0.15f;
constexpr render::Argb kBeamColour = 0xff60a0ff;
constexpr render::Argb kTracerColour = 0xffffe080;
constexpr render::Argb kFlashColour = 0xffffffff;
constexpr render::Argb kImpactColour = 0xffffa040;
constexpr render::Argb kProjectileColour = 0xffffc040;
constexpr std::string_view kBeamTexture = "sprites/effects/fx_02.ppm";
constexpr std::string_view kFlashTexture = "sprites/effects/muzzlf03.ppm";

// Kleinstes t in [0, 1], an dem die Strecke a -> b den senkrechten Zylinder (Mitte c in x, y, Radius r, Höhe z0 bis
// z1) berührt; leer ohne Berührung.
std::optional<float> segment_cylinder(vec3 a, vec3 b, vec3 c, float r, float z0, float z1) {
    const float dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
    const float fx = a.x - c.x, fy = a.y - c.y;
    float t0 = 0.0f, t1 = 1.0f;
    const float qa = dx * dx + dy * dy;
    const float qc = fx * fx + fy * fy - r * r;
    if (qa < kTinyLength) {
        if (qc > 0.0f) return std::nullopt;  // senkrechte Strecke außerhalb des Kreises
    } else {
        const float qb = 2.0f * (fx * dx + fy * dy);
        const float disc = qb * qb - 4.0f * qa * qc;
        if (disc < 0.0f) return std::nullopt;
        const float s = std::sqrt(disc);
        t0 = std::max(t0, (-qb - s) / (2.0f * qa));
        t1 = std::min(t1, (-qb + s) / (2.0f * qa));
        if (t0 > t1) return std::nullopt;
    }
    // Höhe: z(t) = a.z + dz * t muss in [z0, z1] liegen.
    if (std::fabs(dz) < kTinyLength) {
        if (a.z < z0 || a.z > z1) return std::nullopt;
    } else {
        float tz0 = (z0 - a.z) / dz, tz1 = (z1 - a.z) / dz;
        if (tz0 > tz1) std::swap(tz0, tz1);
        t0 = std::max(t0, tz0);
        t1 = std::min(t1, tz1);
        if (t0 > t1) return std::nullopt;
    }
    return t0;
}

// Viereck um p im Sichtraum (zur Kamera gedreht).
void billboard(render::SceneSink& sink, vec3 p_view, float size, render::Argb colour, render::TextureId tex) {
    const std::array<render::PolyVertex, 4> v = {{
        {{p_view.x - size, p_view.y + size, p_view.z}, colour, 0.0f, 0.0f},
        {{p_view.x + size, p_view.y + size, p_view.z}, colour, 1.0f, 0.0f},
        {{p_view.x + size, p_view.y - size, p_view.z}, colour, 1.0f, 1.0f},
        {{p_view.x - size, p_view.y - size, p_view.z}, colour, 0.0f, 1.0f},
    }};
    sink.submit_polygon(render::PolyKind::Additive, v, tex);
}

// Streifen von a nach b im Sichtraum, quer zur Blickrichtung.
void strip(render::SceneSink& sink, vec3 a, vec3 b, float width, render::Argb colour, render::TextureId tex) {
    const vec3 d = b - a;
    vec3 side{-d.y, d.x, 0.0f};
    const float len = length(side);
    side = len > kTinyLength ? side * (width / len) : vec3{width, 0.0f, 0.0f};
    const std::array<render::PolyVertex, 4> v = {{
        {a + side, colour, 0.0f, 0.0f},
        {b + side, colour, 1.0f, 0.0f},
        {b - side, colour, 1.0f, 1.0f},
        {a - side, colour, 0.0f, 1.0f},
    }};
    sink.submit_polygon(render::PolyKind::Additive, v, tex);
}

vec3 centre_of(const Unit& u) { return u.position + vec3{0.0f, 0.0f, u.height * 0.5f}; }

}  // namespace

CombatValues combat_values_from_attr(const AttrRecord& r) {
    CombatValues v;
    v.accuracy = r.stats.acc;
    v.sight_range = r.stats.range;
    v.armor = r.stats.arm;
    v.size = r.stats.size;
    return v;
}

RayTest ray_test_for(const world::World& world) {
    return [&world](vec3 from, vec3 to) -> std::optional<float> {
        const vec3 d = to - from;
        const float len = length(d);
        if (len < kTinyLength) return std::nullopt;
        auto hit = world.raycast(world::Ray{from, d}, 1.0f);
        if (!hit) return std::nullopt;
        return hit->t * len;
    };
}

ProjectileSystem::ProjectileSystem(const AttrTable& attr, const WeaponMods& mods, RayTest ray)
    : attr_(attr), mods_(mods), ray_(std::move(ray)) {}

CombatValues ProjectileSystem::values_of(const Unit& u) const {
    if (values_)
        if (auto v = values_(u)) return *v;
    return combat_values_from_attr(attr_[u.type]);
}

Vitals ProjectileSystem::vitals(const Unit& u) const {
    auto it = armor_.find(u.id);
    if (it == armor_.end()) {
        const float a = values_of(u).armor;
        it = armor_.emplace(u.id, a).first;
        armor_max_[u.id] = a;
    }
    Vitals v;
    v.armor = it->second;
    v.armor_max = armor_max_[u.id];
    v.health = u.health;
    v.health_max = u.max_health;
    return v;
}

DamageResult ProjectileSystem::apply_damage(UnitList& units, EventQueue& events, TypeId source_type, UnitId shooter,
                                            vec3 source_position, Unit& target, float distance, vec3 at, vec3 dir,
                                            float frame_seconds, uint64_t tick) {
    (void)units;
    DamageResult r;
    if (!target.alive()) return r;
    const DamageSource src = DamageSource::from_attr(attr_[source_type], source_position);
    DamageTarget dst;
    dst.type = target.type;
    dst.flags = attr_[target.type].flags;
    dst.position = target.position;
    DamageHit hit;
    // fn_4a5280: false bei Quelle ohne Flag 0x88 oder Ziel mit 0x88 (kein Schaden, Rückgabe 0).
    if (!compute_hit(src, dst, distance, &at, dir == vec3{} ? nullptr : &dir, nullptr, mods_, frame_seconds,
                     invulnerable_, hit))
        return r;
    r.d_health = hit.d_health;
    r.d_armor = hit.d_armor;
    if (target.has(UnitInvulnerable)) hit.apply = false;  // Skript (UnitFlag), wie der Spielschalter +0x80
    if (!hit.apply) return r;

    Vitals v = vitals(target);
    apply_hit(v, hit.d_health, hit.d_armor);
    const float lost = (target.health - v.health) + (armor_[target.id] - v.armor);
    target.health = v.health;
    armor_[target.id] = v.armor;
    r.applied = true;
    ++counters_.hits;

    GameEvent e;
    e.kind = EventKind::UnitDamaged;
    e.unit = target.id;
    e.other = shooter;
    e.value = lost;
    e.pos = at;
    events.push(std::move(e));

    // Tod: Gesundheit <= g_volume_min (0x55c324 = 0), wie die Antwort 0x21c der Klappziele (0x473b10) und
    // entry_c8_message_413930 (Nachricht 0x219: Zustand 8, Meldung 0x91a).
    if (target.health <= 0.0f) {
        target.flags |= UnitDead;
        target.killer = shooter;
        target.state = UnitState::Dying;
        target.velocity = {};
        target.set_anim(UnitAnim::Die, tick);
        dying_since_[target.id] = tick;
        r.killed = true;
        ++counters_.kills;
        GameEvent k;
        k.kind = EventKind::UnitKilled;
        k.unit = target.id;
        k.other = shooter;
        k.a = target.type;
        k.pos = target.position;
        events.push(std::move(k));
    }
    return r;
}

uint32_t ProjectileSystem::launch(const LaunchParams& p, uint64_t tick) {
    (void)tick;
    Projectile q;
    q.id = next_id_++;
    q.type = p.type;
    q.weapon = p.weapon;
    q.owner = p.owner;
    q.target = p.target;
    q.position = p.from;
    q.velocity = p.velocity;
    q.gravity = p.gravity;
    q.lifetime = p.lifetime;
    q.radius = p.radius;
    q.draw_position.reset(p.from);
    projectiles_.push_back(std::move(q));
    ++counters_.projectiles;
    return projectiles_.back().id;
}

void ProjectileSystem::tick(UnitList& units, EventQueue& events, const FrameTime& time, uint64_t tick) {
    const float dt = static_cast<float>(time.seconds_avg);

    // Sterbende werden Dead.
    for (auto it = dying_since_.begin(); it != dying_since_.end();) {
        Unit* u = units.find(it->first);
        if (!u) {
            it = dying_since_.erase(it);
            continue;
        }
        if (tick >= it->second + kDyingTicks) {
            if (u->state == UnitState::Dying) {
                u->state = UnitState::Dead;
                u->set_anim(UnitAnim::Dead, tick);
            }
            it = dying_since_.erase(it);
        } else {
            ++it;
        }
    }

    std::vector<Projectile> keep;
    keep.reserve(projectiles_.size());
    for (Projectile& p : projectiles_) {
        const vec3 a = p.position;
        p.velocity.z -= p.gravity * dt;
        const vec3 b = a + p.velocity * dt;
        p.age += dt;

        float best_t = 2.0f;
        UnitId hit_unit = kNoUnit;
        bool hit_world = false;
        const float seg = length(b - a);
        if (ray_ && seg > kTinyLength) {
            if (auto d = ray_(a, b)) {
                best_t = std::clamp(*d / seg, 0.0f, 1.0f);
                hit_world = true;
            }
        }
        units.for_each([&](const Unit& u) {
            if (u.id == p.owner || !u.alive() || u.has(UnitHidden)) return;
            auto t = segment_cylinder(a, b, u.position, u.radius + p.radius, u.position.z, u.position.z + u.height);
            if (t && *t < best_t) {
                best_t = *t;
                hit_unit = u.id;
                hit_world = false;
            }
        });

        if (best_t <= 1.0f) {
            const vec3 impact = a + (b - a) * best_t;
            vec3 dir = b - a;
            dir = seg > kTinyLength ? dir / seg : vec3{};
            const float blast = attr_[p.type].stats.range;
            if (blast > 0.0f) {
                // Umkreis mit Abfall (fn_4a5280 mit Abstand zum Explosionszentrum, Logzeile 0x56bc34). Vermutet: alle
                // Einheiten, deren Mitte im Radius RANGE des Geschosses liegt; die getroffene mit Abstand 0.
                std::vector<UnitId> victims;
                units.for_each([&](const Unit& u) {
                    if (!u.alive() || u.has(UnitHidden)) return;
                    if (u.id == hit_unit || distance(centre_of(u), impact) <= blast) victims.push_back(u.id);
                });
                for (UnitId id : victims) {
                    Unit* u = units.find(id);
                    const float d = id == hit_unit ? 0.0f : distance(centre_of(*u), impact);
                    apply_damage(units, events, p.type, p.owner, impact, *u, d, centre_of(*u), dir, dt, tick);
                }
            } else if (Unit* u = units.find(hit_unit)) {
                apply_damage(units, events, p.type, p.owner, impact, *u, 0.0f, impact, dir, dt, tick);
            }
            if (hit_unit != kNoUnit) ++counters_.projectile_hits;
            if (hit_world) ++counters_.world_hits;
            GameEvent e;
            e.kind = EventKind::ProjectileHit;
            e.unit = p.owner;
            e.other = hit_unit;
            e.a = -1;  // Instanz der Karte: der Strahltest liefert nur den Abstand
            e.b = p.type;
            e.pos = impact;
            events.push(std::move(e));
            visuals_.push_back({ShotVisualKind::Impact, impact, impact, tick, 1});
            continue;
        }
        if (p.age >= p.lifetime) {
            ++counters_.expired;
            continue;
        }
        p.position = b;
        p.draw_position.store(tick, b);
        keep.push_back(std::move(p));
    }
    projectiles_ = std::move(keep);

    // Schussbilder: leben life_ticks Ticks ab ihrem Tick (gezeichnet, solange DrawTime::tick davor liegt).
    std::erase_if(visuals_, [tick](const ShotVisual& v) { return tick >= v.created_tick + v.life_ticks; });
}

void ProjectileSystem::draw(render::SceneSink& sink, const world::CameraView& view, const DrawTime& time) const {
    const mat4& m = view.world_to_view;
    const auto tex = [this](std::string_view path) { return textures_ ? textures_(path) : render::kNoTexture; };
    const render::TextureId beam_tex = tex(kBeamTexture);
    const render::TextureId flash_tex = tex(kFlashTexture);

    for (const Projectile& p : projectiles_)
        billboard(sink, transform_point(m, p.draw_position.at(time)), kProjectileSize, kProjectileColour,
                  render::kNoTexture);

    for (const ShotVisual& v : visuals_) {
        if (time.tick < v.created_tick || time.tick >= v.created_tick + v.life_ticks) continue;
        const vec3 a = transform_point(m, v.from);
        const vec3 b = transform_point(m, v.to);
        switch (v.kind) {
            case ShotVisualKind::Beam: strip(sink, a, b, kBeamWidth, kBeamColour, beam_tex); break;
            case ShotVisualKind::Tracer: strip(sink, a, b, kTracerWidth, kTracerColour, render::kNoTexture); break;
            case ShotVisualKind::MuzzleFlash: billboard(sink, a, kFlashSize, kFlashColour, flash_tex); break;
            case ShotVisualKind::Impact: billboard(sink, a, kImpactSize, kImpactColour, render::kNoTexture); break;
        }
    }
}

void ProjectileSystem::forget(UnitId id) {
    armor_.erase(id);
    armor_max_.erase(id);
    dying_since_.erase(id);
}

void ProjectileSystem::clear() {
    armor_.clear();
    armor_max_.clear();
    dying_since_.clear();
    projectiles_.clear();
    visuals_.clear();
    counters_ = {};
    next_id_ = 1;
}

}  // namespace restta::game
