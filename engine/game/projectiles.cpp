// Geschosse, Schussbilder und Schaden (Kopf in game/projectiles.h).
#include "game/projectiles.h"

#include "game/credit.h"

#include "core/files.h"
#include "game/units/hit_volume.h"
#include "game/weapon_table.h"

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
// ABWEICHUNG: Spucke als schlichtes Viereck (Original: Sprite mit Schweif, entry_b2_message_451d10).
constexpr float kSpitSize = 0.4f;
constexpr render::Argb kSpitColour = 0xff80c040;
// ABWEICHUNG: Netz (Original: Modell "Export/Pows/Netsphere.pow" 0x5651f4 mit Explosionssprites) und Plasmakugel
// (Sprite "sprites/effects/bugplasma.ppm" 0x565210 mit Schweif 25 m, draw_beam_quad_4563c0) als schlichte Vierecke.
constexpr float kNetSize = 0.8f;
constexpr float kPlasmaSize = 0.6f;
constexpr render::Argb kNetColour = 0xff40ff60;
constexpr render::Argb kPlasmaColour = 0xffff9818;  // Farbe 0xff, 0x98, 0x18 aus 0x456710 (table_5bb148_int)
constexpr std::string_view kBeamTexture = "sprites/effects/fx_02.ppm";
constexpr std::string_view kFlashTexture = "sprites/effects/muzzlf03.ppm";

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

// Weicher Feuerball um p im Sichtraum, innen hell, zum Rand hin nichts; t läuft von 0 bis 1.
void fireball(render::SceneSink& sink, vec3 p_view, float radius, float t) {
    constexpr int kSides = 16;
    const float size = radius * (0.3f + 0.7f * t);
    const auto k = static_cast<uint32_t>(255.0f * (1.0f - t));
    const render::Argb core = 0xff000000u | (k << 16) | ((k / 2) << 8) | (k / 8);
    const auto rim = [&](int i) {
        const float angle = -6.2831853f * static_cast<float>(i) / kSides;
        const vec3 at{p_view.x + std::cos(angle) * size, p_view.y + std::sin(angle) * size, p_view.z};
        return render::PolyVertex{at, 0xff000000u, 0.0f, 0.0f};
    };
    for (int i = 0; i < kSides; ++i) {
        const std::array<render::PolyVertex, 3> v = {{{p_view, core, 0.0f, 0.0f}, rim(i), rim(i + 1)}};
        sink.submit_polygon(render::PolyKind::Additive, v, render::kNoTexture);
    }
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

vec3 centre_of(const Unit& u) {
    return u.position + vec3{0.0f, 0.0f, u.height * 0.5f};
}

// Meldung eines Einschlags des Geschosses bei at; other: getroffene Einheit, kNoUnit ohne.
void report_impact(EventQueue& events, const Projectile& p, UnitId other, vec3 at) {
    GameEvent e;
    e.kind = EventKind::ProjectileHit;
    e.unit = p.owner;
    e.other = other;
    e.a = -1;  // Instanz der Karte: der Strahltest liefert nur den Abstand
    e.b = p.type;
    e.pos = at;
    events.push(std::move(e));
}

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

OwnRayTest own_ray_test_for(const world::World& world) {
    return [&world](vec3 from, vec3 to, std::string_view own_class, vec3 own_at) -> std::optional<float> {
        const vec3 d = to - from;
        const float len = length(d);
        if (len < kTinyLength) return std::nullopt;
        int32_t own = -1;
        float best = 0.0f;
        const auto& instances = world.map().instances;
        for (size_t i = 0; i < instances.size(); ++i) {
            const world::Instance& inst = instances[i];
            if (!files::iequals(inst.class_name, own_class)) continue;
            const vec3 o = vec3{inst.to_world.m[12], inst.to_world.m[13], inst.to_world.m[14]} - own_at;
            const float d2 = dot(o, o);
            if (own < 0 || d2 < best) {
                own = static_cast<int32_t>(i);
                best = d2;
            }
        }
        auto hit = world.raycast(world::Ray{from, d}, 1.0f, world::kClassRayTest, own);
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

void ProjectileSystem::set_armor(const Unit& u, float armor) {
    const float max = vitals(u).armor_max;  // legt den Eintrag an
    armor_[u.id] = std::min(armor, max);
}

DamageResult ProjectileSystem::apply_damage(UnitList& units, EventQueue& events, TypeId source_type, UnitId shooter,
                                            vec3 source_position, Unit& target, float distance, vec3 at, vec3 dir,
                                            float frame_seconds, uint64_t tick, float factor) {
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
    hit.d_health *= factor;
    hit.d_armor *= factor;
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
    // Schadensmeldung an das Opfer (Nachricht 0x219, letzte Zeile von fn_4a5280): Grundlage der Vergeltung, des
    // Niederschlags und des Zuckens.
    target.last_attacker = shooter;
    target.last_hit_tick = tick;
    reactions_.push_back({target.id, hit.d_health, hit.source_flags, hit.mark400});

    GameEvent e;
    e.kind = EventKind::UnitDamaged;
    e.unit = target.id;
    e.other = shooter;
    e.value = lost;
    e.pos = at;
    // Seit Welle 8: Quelle für die Klappziele (0x473b10 sucht die Kennung der Quelle in den Waffenlisten +0xd0 der
    // Einheiten; ein Geschoss steht in keiner).
    e.a = source_type;
    const uint32_t sf = attr_[source_type].flags;
    e.b = (sf & kFlagProjectile) != 0 && (sf & kFlagWeapon) == 0 ? 1 : 0;
    events.push(std::move(e));

    // Tod: Gesundheit <= g_volume_min (0x55c324 = 0), wie die Antwort 0x21c der Klappziele (0x473b10) und
    // entry_c8_message_413930 (Nachricht 0x219: Zustand 8, Meldung 0x91a).
    if (target.health <= 0.0f) {
        target.flags |= UnitDead;
        target.killer = shooter;
        // Wie die Abschüsse nur für Opfer der Partei Computer (das Original prüft die Partei hier nicht).
        if (Unit* by = units.find(shooter); by && target.side == units::Side::Computer)
            credit_kill(*by, target.type, source_type, attr_);
        target.state = UnitState::Dying;
        target.velocity = {};
        target.set_anim(UnitAnim::Die, tick);
        dying_since_[target.id] = tick;
        r.killed = true;
        ++counters_.kills;
        // Integration Welle 8: Ursache je Tod im Log (Prüfung der Läufe, z.B. Beschuss eigener Leute).
        const Unit* by = units.find(shooter);
        log::info("Tod: Einheit %u (Typ %d) durch Typ %d von Einheit %u (Typ %d), Abstand %.1f", target.id, target.type,
                  source_type, shooter, by ? by->type : -1, static_cast<double>(distance));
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
    q.flight = p.flight;
    q.start = p.from;
    q.aim = p.aim;
    const float spd = valid_type(p.type) ? attr_[p.type].stats.spd : 0.0f;
    switch (p.flight) {
        case ProjectileFlight::Ballistic: {
            // 0x453ec0 Nachricht 0x23b (Ziel ohne Steuerung +0xc4): T = Abstand / SPD, waagerecht (Ziel - Start) / T,
            // senkrecht dz / T - T · 0x55c5f4 (= -4.9). ABWEICHUNG: Ziele mit Steuerung (bewegte Einheiten) zielt das
            // Original mit Vorhalt und Streuung (rand() % 1000 bei 0x45429a); hier immer auf den Zielpunkt beim
            // Abschuss.
            const float speed = p.speed > 0.0f ? p.speed : std::max(1.0f, spd);
            const vec3 d = p.aim - p.from;
            const float dist = length(d);
            q.flight_time = std::max(dist / speed, 1e-3f);
            const float ft = q.flight_time;
            q.velocity = {d.x / ft, d.y / ft, d.z / ft + ft * kGrenadeHalfGravity};
            q.lifetime = std::max(p.lifetime, q.flight_time + 1.0f);
            break;
        }
        case ProjectileFlight::Homing:
            q.speed = p.speed > 0.0f ? p.speed : kNetSpeedFactor * spd;  // 0x4526a0: 2 · Bildzeit · SPD je Tick
            q.lifetime = std::max(p.lifetime, static_cast<float>(kPlasmaLifetimeSeconds));
            break;
        case ProjectileFlight::Plasma:
            q.lifetime = static_cast<float>(kPlasmaLifetimeSeconds);
            break;
        case ProjectileFlight::Spit:
            q.gravity = kSpitGravity;
            q.lifetime = static_cast<float>(kSpitLifetimeSeconds);
            break;
        case ProjectileFlight::Rocket:
            q.speed = p.speed > 0.0f ? p.speed : std::max(1.0f, spd * 0.2777778f);  // Beweger: SPD in km/h
            q.lifetime = static_cast<float>(kRocketLifetimeSeconds);
            break;
        case ProjectileFlight::Straight:
            break;
    }
    q.draw_position.reset(p.from);
    projectiles_.push_back(q);
    ++counters_.projectiles;
    return projectiles_.back().id;
}

bool ProjectileSystem::step_straight(UnitList& units, EventQueue& events, Projectile& p, float dt, uint64_t tick) {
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
        auto t = segment_cylinder(a, b, {u.position, u.radius + p.radius, u.position.z, u.position.z + u.height});
        if (t && *t < best_t) {
            best_t = *t;
            hit_unit = u.id;
            hit_world = false;
        }
    });

    const Unit* aim = units.find(p.target);
    if (best_t <= 1.0f && hit_world && aim && aim->alive()) {
        // 13.40 b (zu WeaponSystem::sight_blocked): Trifft das Geschoss die Welt innerhalb des Radius des Ziels (Rand
        // eines Wanzenlochs), gilt das Ziel als getroffen.
        const vec3 at = a + (b - a) * best_t;
        const float ox = at.x - aim->position.x, oy = at.y - aim->position.y;
        if (ox * ox + oy * oy <= aim->radius * aim->radius) {
            hit_unit = aim->id;
            hit_world = false;
        }
    }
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
            for (const UnitId id : victims) {
                Unit* u = units.find(id);
                const float d = id == hit_unit ? 0.0f : distance(centre_of(*u), impact);
                apply_damage(units, events, p.type, p.owner, impact, *u, d, centre_of(*u), dir, dt, tick);
            }
        } else if (Unit* u = units.find(hit_unit)) {
            apply_damage(units, events, p.type, p.owner, impact, *u, 0.0f, impact, dir, dt, tick);
        }
        if (hit_unit != kNoUnit) ++counters_.projectile_hits;
        if (hit_world) ++counters_.world_hits;
        report_impact(events, p, hit_unit, impact);
        visuals_.push_back({ShotVisualKind::Impact, impact, impact, tick, 1});
        return false;
    }
    if (p.age >= p.lifetime) {
        ++counters_.expired;
        return false;
    }
    p.position = b;
    p.draw_position.store(tick, b);
    return true;
}

bool ProjectileSystem::step_ballistic(UnitList& units, EventQueue& events, Projectile& p, float dt, uint64_t tick) {
    // 0x453ec0 Nachricht 0x214: Lage aus der Zeit seit dem Abschuss, z = z0 + (vz - t · 4.9) · t.
    const vec3 a = p.position;
    p.age += dt;
    const float t = p.age;
    const vec3 b{p.start.x + p.velocity.x * t, p.start.y + p.velocity.y * t,
                 p.start.z + (p.velocity.z - t * kGrenadeHalfGravity) * t};
    // Nachricht 0x213: Explosion am Zielpunkt (Abstand² <= 4), nach der Flugzeit oder an der Welt.
    // ABWEICHUNG: Der Weltstrahl prüft die Strecke seit dem letzten Tick; das Original prüft 1 m voraus in Richtung der
    // Startgeschwindigkeit (ray_vs_bounds_54a280, ray_sphere_tree_trace_549420). Einheiten trifft die Granate im Flug
    // nicht (beide Strahltests gehen gegen Karte und Kugelbaum der Kartenobjekte).
    vec3 at = b;
    bool hit_world = false;
    const float seg = length(b - a);
    if (ray_ && seg > kTinyLength) {
        if (auto d = ray_(a, b)) {
            at = a + (b - a) * std::clamp(*d / seg, 0.0f, 1.0f);
            hit_world = true;
        }
    }
    const vec3 to_aim = b - p.aim;
    if (hit_world || dot(to_aim, to_aim) <= kGrenadeDetonateSq || p.flight_time < p.age) {
        if (hit_world) ++counters_.world_hits;
        explode(units, events, p, at, dt, tick);
        return false;
    }
    if (p.age >= p.lifetime) {
        ++counters_.expired;
        return false;
    }
    p.position = b;
    p.draw_position.store(tick, b);
    return true;
}

void ProjectileSystem::explode(UnitList& units, EventQueue& events, const Projectile& p, vec3 at, float dt,
                               uint64_t tick) {
    // 0x453ec0 Nachricht 0x213: fn_4a5280(Granate, Einheit, Abstand, Lage der Einheit, Richtung) für jede Einheit der
    // Liste +0xf0 der Granate außer ihr selbst, Abstand zur Lage der Einheit plus 0x55c358 = 2 m in z. Eigene Leute und
    // der Schütze zählen mit (fn_4a5280 kennt keine Partei). Vermutet: die Liste +0xf0 sind die Einheiten im Radius
    // RANGE des Geschosses (der Abstand wird in fn_4a5280 ohnehin auf RANGE geklemmt).
    const float blast = attr_[p.type].stats.range;
    std::vector<UnitId> victims;
    units.for_each([&](const Unit& u) {
        if (!u.alive() || u.has(UnitHidden)) return;
        const vec3 c = u.position + vec3{0.0f, 0.0f, kBlastHeightOffset};
        if (distance(c, at) <= std::max(blast, 0.0f)) victims.push_back(u.id);
    });
    UnitId first = kNoUnit;
    for (const UnitId id : victims) {
        Unit* u = units.find(id);
        if (!u) continue;
        const vec3 c = u->position + vec3{0.0f, 0.0f, kBlastHeightOffset};
        const float d = distance(c, at);
        const vec3 dir = d > kTinyLength ? (c - at) / d : vec3{0.0f, 0.0f, 1.0f};
        if (apply_damage(units, events, p.type, p.owner, at, *u, d, u->position, dir, dt, tick).applied &&
            first == kNoUnit)
            first = id;
    }
    if (first != kNoUnit) ++counters_.projectile_hits;
    report_impact(events, p, kNoUnit, at);  // die Granate trifft keine Einheit, sie explodiert
    visuals_.push_back({ShotVisualKind::Impact, at, at, tick, 1});
}

bool ProjectileSystem::step_homing(UnitList& units, EventQueue& events, Projectile& p, float dt, uint64_t tick) {
    p.age += dt;
    if (p.holds != kNoUnit) {
        // Netz hängt am Bug (0x4526a0 Nachricht 0x213, Bit 1): Lage des Bugs, Gesundheit sinkt je Sekunde um HP des
        // Geschosstyps mal 0.01 (+0x6c, 0x452814); bei <= 0 Abbau (0x114).
        Unit* bug = units.find(p.holds);
        CaptureState* c = capture_mut(p.holds);
        if (!bug || !c || c->collected) {
            if (c) c->net_alive = false;
            return false;
        }
        p.position = bug->position;
        p.draw_position.store(tick, p.position);
        p.net_health -= dt * attr_[p.type].stats.hp * kNetDecayFactor;
        if (!(p.net_health > 0.0f)) {
            c->net_alive = false;
            return false;
        }
        return true;
    }
    Unit* t = units.find(p.target);
    // ABWEICHUNG: Ein totes Ziel fängt das Netz nicht (das Original fragt nur 0x24c; ein toter Bug antwortet dort 0).
    if (!t || !t->alive() || t->has(UnitHidden)) return false;  // 0x11a ohne Ergebnis: Abbau
    const vec3 d = t->position - p.position;
    if (dot(d, d) >= kNetArriveSq) {
        const float len = length(d);
        const float step = dt * p.speed;
        p.position = p.position + d / len * std::min(step, len);
        p.draw_position.store(tick, p.position);
        // ABWEICHUNG: Das Original hebt das Netz über den Boden (grid_tri_height_544540, Boden + 1 m); ohne Bodenhöhe
        // in dieser Klasse folgt es der Strecke zum Ziel.
        if (p.age >= p.lifetime) {
            ++counters_.expired;
            return false;
        }
        return true;
    }
    if (captured(t->id)) return false;  // schon gefangen (0x24c ungleich 0): Abbau
    capture(units, events, p, *t, tick);
    return true;
}

void ProjectileSystem::capture(UnitList& units, EventQueue& events, Projectile& p, Unit& bug, uint64_t tick) {
    (void)units;
    // 0x4526a0: Netz an den Bug (Bit 1, Lage des Bugs), Gesundheit = HP des Geschosstyps; 0x230 an den Bug: der setzt
    // +0xe4 = Netz und meldet 0x91d (bug_message_431da0) an die Mission.
    p.holds = bug.id;
    p.position = bug.position;
    p.draw_position.store(tick, p.position);
    p.net_health = attr_[p.type].stats.hp;
    if (!(p.net_health > 0.0f)) p.net_health = kNetDecayFactor;  // ABWEICHUNG: ohne HP hielte das Netz keinen Tick
    ++counters_.projectile_hits;
    CaptureState c;
    c.bug = bug.id;
    c.bug_type = bug.type;
    c.shooter = p.owner;
    c.net = p.id;
    c.captured_tick = tick;
    captures_.push_back(c);
    // Vermutet: Der gefangene Bug handelt nicht mehr (Antwort 1 auf 0x2f mit +0xe4, cmd_allowed_for_type_429d40 lässt
    // ihn als Ziel aus). Die Engine hält ihn über UnitScripted aus der KI (ai/bug_ai) und den Befehlen des Spielers,
    // beendet Auftrag und Bewegung; die Waffen feuern nicht mehr (WeaponSystem).
    bug.flags |= UnitScripted;
    bug.order = UnitOrder{};
    bug.velocity = {};
    bug.target = kNoUnit;
    if (bug.state != UnitState::Dying && bug.state != UnitState::Dead) bug.state = UnitState::Idle;
    bug.set_anim(UnitAnim::Idle, tick);
    GameEvent e;
    e.kind = EventKind::BugCaptured;
    e.unit = bug.id;
    e.other = p.owner;
    e.a = bug.type;
    e.pos = bug.position;
    events.push(std::move(e));
}

bool ProjectileSystem::step_spit(UnitList& units, EventQueue& events, Projectile& p, float dt, uint64_t tick) {
    // 0x451d10 Nachricht 0x214: vz -= Bildzeit · 9, Lage += Bildzeit · Geschwindigkeit; die Strecke prüft fn_4a59c0
    // gegen Kugelbaum und Gelände, ein Treffer ruft obj_place_452200. Nach 10 s fällt sie ebenfalls auf.
    const vec3 a = p.position;
    p.velocity.z -= p.gravity * dt;
    const vec3 b = a + p.velocity * dt;
    p.age += dt;
    float best_t = 2.0f;
    const float seg = length(b - a);
    if (ray_ && seg > kTinyLength)
        if (auto d = ray_(a, b)) best_t = std::clamp(*d / seg, 0.0f, 1.0f);
    units.for_each([&](const Unit& u) {
        if (u.id == p.owner || !u.alive() || u.has(UnitHidden)) return;
        const auto t = segment_cylinder(a, b, {u.position, u.radius + p.radius, u.position.z, u.position.z + u.height});
        if (t && *t < best_t) best_t = *t;
    });
    if (best_t > 1.0f && p.age < p.lifetime) {
        p.position = b;
        p.draw_position.store(tick, b);
        return true;
    }
    // obj_place_452200 und grid_cb_impact_sound_451bc0: alles im Umkreis RANGE um den Aufschlag, Abstand und Richtung
    // zur Lage, ohne Rücksicht auf die Partei.
    const vec3 at = a + (b - a) * std::min(best_t, 1.0f);
    const float blast = attr_[p.type].stats.range;
    std::vector<UnitId> victims;
    units.for_each([&](const Unit& u) {
        if (u.alive() && !u.has(UnitHidden) && distance(u.position, at) <= blast) victims.push_back(u.id);
    });
    for (const UnitId id : victims) {
        Unit* u = units.find(id);
        if (!u) continue;
        const float d = distance(u->position, at);
        const vec3 dir = d > kTinyLength ? (u->position - at) / d : vec3{0.0f, 0.0f, 1.0f};
        apply_damage(units, events, p.type, p.owner, at, *u, d, u->position, dir, dt, tick);
    }
    if (!victims.empty()) ++counters_.projectile_hits;
    if (victims.empty() && best_t <= 1.0f) ++counters_.world_hits;
    report_impact(events, p, kNoUnit, at);
    visuals_.push_back({ShotVisualKind::Impact, at, at, tick, 1});
    return false;
}

bool ProjectileSystem::step_plasma(Projectile& p, float dt) {
    // 0x456710 Nachricht 0x214: Lage += Bildzeit · SPD · Richtung; über z = 250 (0x55c484) oder nach dem Zeitgeber
    // 100 s weg. Kein Treffer, kein Schaden (fn_4a5280 wird aus 0x456710 nie gerufen).
    p.age += dt;
    p.position = p.position + p.velocity * dt;
    if (p.position.z > kPlasmaCeiling || p.age >= p.lifetime) {
        ++counters_.expired;
        return false;
    }
    return true;
}

bool ProjectileSystem::step_rocket(UnitList& units, EventQueue& events, Projectile& p, float dt, uint64_t tick) {
    // 0x456ad0 Nachricht 0x213: Der Beweger steuert auf den Zielort des Ziels (solange es das Ziel gibt); Explosion
    // bei Abstand² <= 4, an der Welt oder nach 8 s (Zeitgeber 8000 ms). ABWEICHUNG: gerade auf den Punkt statt mit
    // Wendekreis, Explosion wie bei der Granate (Abstand zur Lage plus 2 m in z; die Rakete rechnet mit +1 und -2,5).
    p.age += dt;
    if (const Unit* t = units.find(p.target); t && t->alive()) p.aim = centre_of(*t);
    const vec3 a = p.position;
    const vec3 d = p.aim - a;
    const float len = length(d);
    const float step = std::min(dt * p.speed, len);
    const vec3 b = len > kTinyLength ? a + d / len * step : a;
    if (ray_ && step > kTinyLength) {
        if (auto hit = ray_(a, b)) {
            ++counters_.world_hits;
            explode(units, events, p, a + (b - a) * std::clamp(*hit / step, 0.0f, 1.0f), dt, tick);
            return false;
        }
    }
    const vec3 rest = p.aim - b;
    if (dot(rest, rest) <= kGrenadeDetonateSq || p.age >= p.lifetime) {
        explode(units, events, p, b, dt, tick);
        return false;
    }
    p.position = b;
    p.draw_position.store(tick, b);
    return true;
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
        bool alive = false;
        switch (p.flight) {
            case ProjectileFlight::Straight:
                alive = step_straight(units, events, p, dt, tick);
                break;
            case ProjectileFlight::Ballistic:
                alive = step_ballistic(units, events, p, dt, tick);
                break;
            case ProjectileFlight::Homing:
                alive = step_homing(units, events, p, dt, tick);
                break;
            case ProjectileFlight::Rocket:
                alive = step_rocket(units, events, p, dt, tick);
                break;
            case ProjectileFlight::Spit:
                alive = step_spit(units, events, p, dt, tick);
                break;
            case ProjectileFlight::Plasma:
                alive = step_plasma(p, dt);
                if (alive) p.draw_position.store(tick, p.position);
                break;
        }
        if (alive) keep.push_back(p);
    }
    projectiles_ = std::move(keep);

    // Schussbilder: leben life_ticks Ticks ab ihrem Tick (gezeichnet, solange DrawTime::tick davor liegt).
    std::erase_if(visuals_, [tick](const ShotVisual& v) { return tick >= v.created_tick + v.life_ticks; });
}

// ---------------------------------------------------------------- Fang

CaptureState* ProjectileSystem::capture_mut(UnitId bug) {
    for (CaptureState& c : captures_)
        if (c.bug == bug) return &c;
    return nullptr;
}

const CaptureState* ProjectileSystem::capture_of(UnitId bug) const {
    return const_cast<ProjectileSystem*>(this)->capture_mut(bug);
}

bool ProjectileSystem::captured(UnitId bug) const {
    const CaptureState* c = capture_of(bug);
    return c && !c->collected;
}

bool ProjectileSystem::collect(UnitList& units, EventQueue& events, UnitId bug, uint64_t tick) {
    CaptureState* c = capture_mut(bug);
    if (!c || c->collected || !c->net_alive) return false;
    Unit* u = units.find(bug);
    if (!u) return false;
    credit_capture(units, *c);  // Weg ohne Anforderung (Skript)
    c->collected = true;
    c->net_alive = false;
    // Netz weg: 0x50de30 Befehl 3 schickt 0x426 und 0x429 an das Netz, das Schiff trägt den Bug (Bit 1 in +0x1c).
    std::erase_if(projectiles_, [&](const Projectile& p) { return p.id == c->net; });
    // Vermutet: Der Bug verschwindet mit dem Schiff (Nachricht 2 der Klasse 0xba: 0x114 an den Bug). Hier sofort
    // verborgen; die Einheit bleibt in der Liste (Zählungen, Skripte), lebend.
    u->flags |= UnitHidden | UnitNoSelect;
    u->set_anim(UnitAnim::Idle, tick);
    GameEvent e;
    e.kind = EventKind::CaptureCollected;
    e.unit = bug;
    e.a = c->bug_type;
    e.b = 1;  // 0x91f mit 1 (abgeholt)
    e.pos = u->position;
    events.push(std::move(e));
    return true;
}

// Angefordert: Hier schickt das Original 0x428 (entry_e1_message_493700), nicht schon beim Netztreffer.
void ProjectileSystem::mark_pickup(UnitList& units, UnitId bug, int32_t sequence) {
    if (CaptureState* c = capture_mut(bug)) {
        credit_capture(units, *c);
        c->pickup_requested = true;
        c->sequence = sequence;
    }
}

void ProjectileSystem::clear_pickup(UnitId bug) {
    if (CaptureState* c = capture_mut(bug)) c->pickup_requested = false;
}

void ProjectileSystem::draw(render::SceneSink& sink, const world::CameraView& view, const DrawTime& time) const {
    const mat4& m = view.world_to_view;
    const auto tex = [this](std::string_view path) { return textures_ ? textures_(path) : render::kNoTexture; };
    const render::TextureId beam_tex = tex(kBeamTexture);
    const render::TextureId flash_tex = tex(kFlashTexture);

    for (const Projectile& p : projectiles_) {
        vec3 at = p.draw_position.at(time);
        float size = kProjectileSize;
        render::Argb colour = kProjectileColour;
        if (p.flight == ProjectileFlight::Homing) {
            size = kNetSize;
            colour = kNetColour;
            if (p.holds != kNoUnit) at.z += 1.0f;  // Netz um den Bug, vermutet etwa auf halber Höhe
        } else if (p.flight == ProjectileFlight::Plasma) {
            size = kPlasmaSize;
            colour = kPlasmaColour;
        } else if (p.flight == ProjectileFlight::Spit) {
            size = kSpitSize;
            colour = kSpitColour;
        }
        billboard(sink, transform_point(m, at), size, colour, render::kNoTexture);
    }

    for (const ShotVisual& v : visuals_) {
        if (time.tick < v.created_tick || time.tick >= v.created_tick + v.life_ticks) continue;
        const vec3 a = transform_point(m, v.from);
        const vec3 b = transform_point(m, v.to);  // bei Blast unbenutzt (to.x = Radius)
        switch (v.kind) {
            case ShotVisualKind::Beam:
                strip(sink, a, b, kBeamWidth, kBeamColour, beam_tex);
                break;
            case ShotVisualKind::Tracer:
                strip(sink, a, b, kTracerWidth, kTracerColour, render::kNoTexture);
                break;
            case ShotVisualKind::MuzzleFlash:
                billboard(sink, a, kFlashSize, kFlashColour, flash_tex);
                break;
            case ShotVisualKind::Impact:
                billboard(sink, a, kImpactSize, kImpactColour, render::kNoTexture);
                break;
            case ShotVisualKind::Blast:
                // Wächst bis zum Radius und verblasst.
                fireball(sink, a, v.to.x,
                         static_cast<float>(time.tick - v.created_tick + 1) / static_cast<float>(v.life_ticks));
                break;
        }
    }
}

void ProjectileSystem::forget(UnitId id) {
    armor_.erase(id);
    armor_max_.erase(id);
    dying_since_.erase(id);
    std::erase_if(captures_, [id](const CaptureState& c) { return c.bug == id; });
}

void ProjectileSystem::clear() {
    armor_.clear();
    armor_max_.clear();
    dying_since_.clear();
    captures_.clear();
    projectiles_.clear();
    visuals_.clear();
    reactions_.clear();
    counters_ = {};
    next_id_ = 1;
}

}  // namespace restta::game
