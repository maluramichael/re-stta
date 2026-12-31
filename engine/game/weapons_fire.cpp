// Feuern, Angriff der Bugs, Niederschlag und Zucken (Kopf in game/weapons.h, Belege im Kopf von weapons.cpp).
#include "game/weapons.h"
#include "game/weapons_internal.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace restta::game {

using namespace units;
using weapons_detail::kMeleeIntervalSeconds;
using weapons_detail::moving_order;

namespace {

vec3 facing_of(const Unit& u) {
    return {std::cos(u.yaw), std::sin(u.yaw), 0.0f};
}

// Klaue, Spucke, Plasma und Schleim greifen über start_swing an, die übrigen Arten schießen.
bool bug_attack(FireKind kind) {
    return kind == FireKind::Melee || kind == FireKind::Spit || kind == FireKind::Plasma || kind == FireKind::Phlegm;
}

// cmd_target_step_4241d0 dreht die Einheit zum Ziel (turn_toward_point_423eb0). ABWEICHUNG: sofort statt
// schrittweise (turn_step_vec_4240b0); die Bewegung (mission/move) besitzt yaw sonst allein.
void face_point(Unit& u, vec3 point, uint64_t tick) {
    const vec3 d = point - u.position;
    if (d.x * d.x + d.y * d.y > 1e-8f) {
        u.yaw = std::atan2(d.y, d.x);
        u.draw_yaw.store(tick, Heading{u.yaw});
    }
}

TypeId first_projectile(const AttrTable& attr, TypeId ammo) {
    for (const TypeId p : attr[ammo].links)
        if ((attr[p].flags & kFlagProjectile) != 0) return p;
    return kNoType;
}

// 0x4601e0: Geschoss = erstes Kind der Munition (Attributsatz +0x84).
TypeId launcher_shell(const AttrTable& attr, TypeId weapon) {
    for (const TypeId link : attr[weapon].links)
        if ((attr[link].flags & kFlagAmmo) != 0) return first_projectile(attr, link);
    return kNoType;
}

// 0x46b9d0: Netz = erstes Kind der Munition (list_first auf +0x84 des Munitionstyps).
TypeId capture_net(const AttrTable& attr, TypeId weapon) {
    for (const TypeId link : attr[weapon].links)
        if ((attr[link].flags & kFlagAmmo) != 0) return attr[link].links.empty() ? kNoType : attr[link].links.front();
    return kNoType;
}

}  // namespace

struct WeaponSystem::Shot {
    Unit& u;
    Unit* target = nullptr;  // nullptr: a point of the ground, only for the launchers and the flamer (shoots_at_ground)
    int slot = 0;
    WeaponState& w;
    WeaponRuntime& rt;
    const WeaponClassEntry& c;
    vec3 from{};  // Mündung
    vec3 to{};    // Zielpunkt
    vec3 d{};     // to - from
    vec3 dir{};   // d normiert
    float dist = 0.0f;

    UnitId target_id() const { return target ? target->id : kNoUnit; }
};

struct WeaponSystem::Firing {
    // 0x23f an die Waffe (approach_target_435c10), erst dann beginnt der Angriff; kein Wurf, keine Sichtprobe.
    // Klaue (0x45b800): SIZE der Klaue + RANGE der Klaue + SIZE des Ziels (Abstand der Lagen), Kegel gegen die
    // Richtung des Angreifers (nicht bei Rhino 0x16 und Ziel 0x41). Spucke (0x45d1f0): RANGE der Waffe, Kegel in
    // der Ebene. Plasma (0x448e60 Nachricht 0x31c): 10 < Abstand <= 15.
    static uint32_t bug_check_flags(const WeaponSystem& ws, const Shot& s, const Unit& target) {
        const WeaponClassEntry& c = s.c;
        const AttrRecord& r = ws.attr_[s.w.type];
        const vec3 d = target.position - s.u.position;
        const float dist = length(d);
        const vec3 dir = dist > 1e-6f ? d / dist : vec3{};
        const vec3 facing = facing_of(s.u);
        uint32_t flags = 0;
        if (c.kind == FireKind::Melee) {
            const float reach = r.stats.size + r.stats.range + ws.projectiles_.values_of(target).size;
            if (reach * reach < dot(d, d)) flags |= FireOutOfRange;
            if (s.u.type != 0x16 && target.type != 0x41 && dot(dir, facing) < c.cone_cos) flags |= FireNotAimed;
        } else if (c.kind == FireKind::Spit || c.kind == FireKind::Phlegm) {
            if (r.stats.range * r.stats.range < dot(d, d)) flags |= FireOutOfRange;
            if (dir.x * facing.x + dir.y * facing.y < c.cone_cos) flags |= FireNotAimed;
        } else {
            if (!(dist > kPlasmaMinRange)) flags |= FireTooClose;
            if (dist > kPlasmaMaxRange) flags |= FireOutOfRange;
        }
        if (s.rt.since_shot < s.rt.interval) flags |= FireCooldown;
        return flags;
    }

    static void fire_bug(WeaponSystem& ws, const Step& step, const Shot& s, Unit& target) {
        const uint32_t flags = bug_check_flags(ws, s, target);
        s.rt.last_check = flags;
        if (flags != 0) return;
        ws.start_swing(step, s.u, s.slot, target);
    }

    // attack_check_flags_42d650 in der Reihenfolge des Originals.
    static uint32_t ranged_check_flags(WeaponSystem& ws, const UnitList& units, const Shot& s) {
        const WeaponClassEntry& c = s.c;
        uint32_t flags = 0;
        if (s.w.range < s.dist) flags |= FireOutOfRange;
        if (s.dist < s.w.min_range) flags |= FireTooClose;
        if (s.rt.ammo >= 0.0f && !(s.rt.ammo > 0.0f)) flags |= FireNoAmmo;
        // ABWEICHUNG: Kegel nur in der Ebene (im Original gegen die Richtung des Orts "g" am Modell, mit Neigung).
        vec3 flat{s.d.x, s.d.y, 0.0f};
        const float flat_len = length(flat);
        flat = flat_len > 1e-6f ? flat / flat_len : vec3{};
        if (dot(flat, facing_of(s.u)) < c.cone_cos) flags |= FireNotAimed;
        if (s.rt.since_shot < s.rt.interval) flags |= FireCooldown;
        // Die Psychokinese prüft nur den Abstand (0x466ef0 Nachricht 0x23f), sie wirkt durch Wände.
        if (c.kind != FireKind::Psychic && ws.sight_blocked(units, {s.from, s.to, s.u.id, s.target_id()}))
            flags |= FireNoSight;
        // Wurf in jedem Versuch: rand() % 100 + 1 > trunc(ACC) + 40 heißt verfehlt (ACC: Träger +0x78 oder fest).
        float acc = c.fixed_accuracy >= 0.0f ? c.fixed_accuracy : ws.projectiles_.values_of(s.u).accuracy;
        if (const auto it = ws.rules_.weapons.find(s.w.type); it != ws.rules_.weapons.end())
            acc = it->second.accuracy.value_or(acc);
        const int roll = ws.rng_.next() % 100 + 1;
        if (static_cast<int>(acc) + ws.rules_.hit_chance_base < roll) flags |= FireMissed;
        if (c.cone_ignored) flags &= ~static_cast<uint32_t>(FireNotAimed);
        return flags;
    }

    static bool release_shot(WeaponSystem& ws, const Step& step, const Shot& s, bool hit) {
        WeaponRuntime& rt = s.rt;
        // Munition: Strahl und Flamme je Sekunde (Bildzeit mal AMMO), sonst je Schuss AMMO; auch beim Fehlschuss.
        if (rt.ammo >= 0.0f) {
            const bool continuous =
                s.c.kind == FireKind::Beam || s.c.kind == FireKind::Flame || s.c.kind == FireKind::Spark;
            const float use = continuous ? step.dt * rt.ammo_per_shot : rt.ammo_per_shot;
            rt.ammo = std::max(0.0f, rt.ammo + use);
        }
        ++s.w.shots;
        ++ws.counters_.shots;
        rt.last_fire_tick = step.tick;
        GameEvent e;
        e.kind = EventKind::WeaponFired;
        e.unit = s.u.id;
        e.a = s.slot;
        e.b = s.w.type;
        e.pos = s.from;
        step.events.push(std::move(e));
        s.u.set_anim(UnitAnim::Fire, step.tick);
        if (!hit) {
            // ORIGINAL: Ein Fehlschuss setzt die Zeit seit dem Schuss nicht zurück (0x462c80, 0x468f70 kehren mit 0x80
            // vor "+0x08 = 0" zurück); die Waffe versucht es im nächsten Tick wieder. Test in test_weapons.cpp.
            ++ws.counters_.misses;
            return false;
        }
        ++ws.counters_.hits;
        rt.since_shot = 0.0f;
        return true;
    }

    static void fire_beam(WeaponSystem& ws, const Step& step, const Shot& s) {
        ws.projectiles_.apply_damage(step.units, step.events, s.w.type, s.u.id, s.from, *s.target, 0.0f, s.to, s.dir,
                                     step.dt, step.tick);
        // Strahlende zittert (rand() & 3 bei 0x463252): 1 z, 2 y und z, 3 x, y und z um 0.15 (nur Darstellung).
        vec3 end = s.to;
        const int j = ws.rng_.next() & 3;
        if (j == 3) end.x += kBeamJitter;
        if (j >= 2) end.y += kBeamJitter;
        if (j >= 1) end.z += kBeamJitter;
        ws.projectiles_.add_visual({ShotVisualKind::Beam, s.from, end, step.tick, 1, s.u.id, s.rt.class_id});
    }

    // Distance to what ends a flame (0x4a5c00, called at 0x48f789): the ground, a map object or a unit.
    // ORIGINAL: a flame that meets its own target first flies on over its whole range. The test drops the hit on the
    // target, but the ground behind it was already ruled out by the shorter distance.
    static RayTest flame_stop(const WeaponSystem& ws, const UnitList& units, const Shot& s) {
        return [&](vec3 from, vec3 to) {
            const float len = length(to - from);
            std::optional<float> stop = ws.ray_ ? ws.ray_(from, to) : std::nullopt;
            UnitId met = kNoUnit;
            units.for_each([&](const Unit& v) {
                if (v.id == s.u.id || !v.alive() || v.has(UnitHidden) || v.kind == UnitKind::Object) return;
                const auto t = units::body_hit(ws.bodies_.get(), v, from, to);
                if (!t || (stop && *t * len >= *stop)) return;
                stop = *t * len;
                met = v.id;
            });
            return s.target && met == s.target_id() ? std::nullopt : stop;
        };
    }

    // Jeder Gegner näher als der Radius am Strahl nimmt je Bild Schaden, die eigene Partei nie
    // (grid_cell_segment_hit_4900f0, SPD 0: HP je Sekunde). ABWEICHUNG: eine gerade Strecke von der Mündung bis
    // zum Ziel statt der Teilchen, die bis flame_stop fliegen. Gemessen wird zum Zielpunkt der Einheit statt zu ihrer
    // Lage.
    // Die Gaswolke des Cherrybombers (kBugGasClass) ist dieselbe Teilchenart.
    static void fire_flame(WeaponSystem& ws, const Step& step, const Shot& s) {
        const float radius = s.rt.class_id == kTankerFlameClass ? kTankerFlameRadius
                             : s.rt.class_id == kBugGasClass    ? kBugGasRadius
                                                                : kFlameRadius;
        const vec3 line = s.to - s.from;
        step.units.for_each([&](Unit& v) {
            if (!v.alive() || v.has(UnitHidden) || !units::hostile(s.u, v)) return;
            const vec3 p = ws.aim_point(v);
            const float along = std::clamp(dot(p - s.from, line) / std::max(dot(line, line), 1e-6f), 0.0f, 1.0f);
            const vec3 off = p - (s.from + line * along);
            if (dot(off, off) < radius * radius)
                ws.projectiles_.apply_damage(step.units, step.events, s.w.type, s.u.id, s.from, v, 0.0f, p, s.dir,
                                             step.dt, step.tick);
        });
        vec3 end = s.to;
        if (s.rt.class_id != kBugGasClass)  // the gas leaves no fire
            end = ws.burning_ground_.shoot(
                {s.u.id, s.w.type, s.from, s.dir, ws.attr_[s.w.type].stats.range,
                 s.rt.class_id == kTankerFlameClass ? FlameSource::Tanker : FlameSource::Flamer},
                ws.rng_, flame_stop(ws, step.units, s));
        ws.projectiles_.add_visual({ShotVisualKind::Beam, s.from, end, step.tick, 1, s.u.id, s.rt.class_id});
    }

    // Vereinfacht: das Ziel und bis zu drei weitere Einheiten, die dem ersten Knick des Blitzes am nächsten
    // sind (nearest_unit_cb_45c700, jede Partei). ABWEICHUNG: ohne die weitere Verzweigung je Stück.
    static void fire_spark(WeaponSystem& ws, const Step& step, const Shot& s) {
        const vec3 knee = s.from + s.dir * std::min(kSparkSegment, s.dist);
        const float reach = s.w.range - kSparkSegment;
        std::vector<std::pair<float, UnitId>> near;
        step.units.for_each([&](const Unit& v) {
            if (v.id == s.u.id || v.id == s.target_id() || !v.alive() || v.has(UnitHidden)) return;
            const float d = length(ws.aim_point(v) - knee);
            if (d <= reach) near.emplace_back(d, v.id);
        });
        std::sort(near.begin(), near.end());
        near.resize(std::min(near.size(), static_cast<size_t>(kSparkForks)));
        near.insert(near.begin(), {0.0f, s.target_id()});
        for (const auto& [gap, id] : near) {
            Unit* v = step.units.find(id);
            const vec3 p = ws.aim_point(*v);
            ws.projectiles_.apply_damage(step.units, step.events, s.w.type, s.u.id, s.from, *v, 0.0f, p, s.dir, step.dt,
                                         step.tick);
            ws.projectiles_.add_visual({ShotVisualKind::Beam, id == s.target_id() ? s.from : knee, p, step.tick, 1});
        }
    }

    // 0x466ef0 Nachricht 0x23b: Richtung waagerecht normiert, z = 0.3, Effekt am Ziel.
    static void fire_psychic(WeaponSystem& ws, const Step& step, const Shot& s) {
        vec3 push{s.d.x, s.d.y, 0.0f};
        const float len = length(push);
        if (len > 1e-6f) push = push / len;
        push.z = 0.3f;
        ws.projectiles_.apply_damage(step.units, step.events, s.w.type, s.u.id, s.from, *s.target, 0.0f, s.to,
                                     push / length(push), step.dt, step.tick);
        ws.projectiles_.add_visual({ShotVisualKind::Impact, s.to, s.to, step.tick, 15});
    }

    static void fire_bullet(WeaponSystem& ws, const Step& step, const Shot& s) {
        ws.projectiles_.apply_damage(step.units, step.events, s.w.type, s.u.id, s.from, *s.target, 0.0f, s.to, s.dir,
                                     step.dt, step.tick);
        ws.projectiles_.add_visual({ShotVisualKind::Tracer, s.from, s.to, step.tick, 1, s.u.id, s.rt.class_id});
        ws.projectiles_.add_visual({ShotVisualKind::MuzzleFlash, s.from, s.from, step.tick, 1});
    }

    // 0x4601e0: Geschoss = erstes Kind der Munition (Attributsatz +0x84), angelegt über 0x113 an der Mündung;
    // dann 0x23b an das Geschoss mit Ziel, Träger und Zielpunkt. Die Granate (Klasse 0xb0, 0x453ec0) fliegt
    // im Bogen mit Flugzeit Abstand / SPD zum Zielpunkt und trifft im Flug keine Einheit (seit Welle 8; vorher
    // flog sie gerade und explodierte am ersten Kameraden vor der Mündung, Befund C3M4 in weapons.h).
    static void fire_launcher(WeaponSystem& ws, const Step& step, const Shot& s) {
        const TypeId shell = launcher_shell(ws.attr_, s.w.type);
        if (shell == kNoType) return;
        LaunchParams lp;
        lp.type = shell;
        lp.weapon = s.w.type;
        lp.owner = s.u.id;
        lp.target = s.target_id();
        lp.from = s.from;
        lp.aim = s.to;
        const TypeEntry* se = ws.catalog_.entry(shell);
        lp.flight = se && se->class_id == kRocketClass ? ProjectileFlight::Rocket : ProjectileFlight::Ballistic;
        ws.projectiles_.launch(lp, step.tick);
        ws.projectiles_.add_visual({ShotVisualKind::MuzzleFlash, s.from, s.from, step.tick, 1});
        if (lp.flight == ProjectileFlight::Ballistic)
            ws.projectiles_.add_visual(
                {ShotVisualKind::GrenadeLaunch, s.from, s.from, step.tick, 1, s.u.id, s.rt.class_id});
    }

    // 0x46b9d0: Netz = erstes Kind der Munition (list_first auf +0x84 des Munitionstyps; Fanggewehr 186/187:
    // Munition 11, Netz 89), angelegt an der Mündung, dann 0x23b mit Ziel und Träger an das Netz (Klasse 0xd9).
    static void fire_capture(WeaponSystem& ws, const Step& step, const Shot& s) {
        const TypeId net = capture_net(ws.attr_, s.w.type);
        if (net == kNoType || !valid_type(net)) return;
        LaunchParams lp;
        lp.type = net;
        lp.weapon = s.w.type;
        lp.owner = s.u.id;
        lp.target = s.target_id();
        lp.from = s.from;
        lp.flight = ProjectileFlight::Homing;
        ws.projectiles_.launch(lp, step.tick);
        ++ws.counters_.nets;
    }

    // Wirkung des Treffers je Waffenart.
    static void deliver(WeaponSystem& ws, const Step& step, const Shot& s) {
        switch (s.c.kind) {
            case FireKind::Beam:
                fire_beam(ws, step, s);
                break;
            case FireKind::Flame:
                fire_flame(ws, step, s);
                break;
            case FireKind::Spark:
                fire_spark(ws, step, s);
                break;
            case FireKind::Scope:
                break;  // returned in fire
            case FireKind::Psychic:
                fire_psychic(ws, step, s);
                break;
            case FireKind::Bullet:
                fire_bullet(ws, step, s);
                break;
            case FireKind::Launcher:
                fire_launcher(ws, step, s);
                break;
            case FireKind::Capture:
                fire_capture(ws, step, s);
                break;
            case FireKind::Melee:
            case FireKind::Plasma:
            case FireKind::Spit:
            case FireKind::Phlegm:
                break;
        }
    }
};

bool claw_blocked_by_slope(const Unit& bug, const Unit& target) {
    const int slot = WeaponSystem::active_slot(bug);
    if (slot < 0 || !is_claw_weapon(bug.weapons[static_cast<size_t>(slot)].type)) return false;
    if (bug.type == kRhinoType || target.type == 0x41) return false;
    const vec3 d = target.position - bug.position;
    const float level = std::sqrt(d.x * d.x + d.y * d.y);
    return level < weapon_class(0xa6).cone_cos * length(d);
}

void WeaponSystem::fire(const Step& step, Unit& u, int slot, const ShotAim& aim) {
    WeaponState& w = u.weapons[static_cast<size_t>(slot)];
    WeaponRuntime& rt = units_[u.id].slots[static_cast<size_t>(slot)];
    const WeaponClassEntry& c = weapon_class(rt.class_id);
    if (c.kind == FireKind::Scope) return;  // only from the scope (game/sniper_rifle.h)
    ++counters_.attempts;

    // Integration Welle 9: Wer unterwegs zum Kämpfen angehalten hat (dispatch_by_mode64_429e90, update_halt), steht und
    // dreht sich zum Ziel; sonst blieb er mit Auftrag Move abgewandt stehen (Ergebnis 0x20) und fiel ohne Gegenwehr.
    const bool standing = !aim.target || !moving_order(u) || units_[u.id].halted;
    if (standing) face_point(u, aim.at, step.tick);

    Shot shot{u, aim.target, slot, w, rt, c};
    if (bug_attack(c.kind)) {
        if (aim.target) Firing::fire_bug(*this, step, shot, *aim.target);
        return;
    }

    shot.from = muzzle_of(u);
    shot.to = aim.at;
    shot.d = shot.to - shot.from;
    shot.dist = length(shot.d);
    shot.dir = shot.dist > 1e-6f ? shot.d / shot.dist : vec3{};

    const uint32_t flags = Firing::ranged_check_flags(*this, step.units, shot);
    rt.last_check = flags;
    if (rt.class_id == kTankerFlameClass && units_[u.id].head != TankerHead::Up) return;

    if (flags != 0 && flags != FireMissed) return;  // nicht gefeuert
    // 0x46b9d0 kehrt bei jedem Ergebnis ungleich 0 zurück, die Flamme (0x45f7a0, #3251) ebenso (auch bei 0x80).
    if ((c.kind == FireKind::Capture || c.kind == FireKind::Flame) && flags != 0) return;
    if (Firing::release_shot(*this, step, shot, flags == 0)) Firing::deliver(*this, step, shot);
}

void WeaponSystem::tick_bursts(UnitList& units, EventQueue& events, float dt, uint64_t tick) {
    std::vector<UnitId> due;
    std::erase_if(bursts_, [&](Burst& b) {
        b.left -= dt;
        if (b.left > 0.0f) return false;
        due.push_back(b.bomber);
        return true;
    });
    for (const UnitId id : due) {
        Unit* bomber = units.find(id);
        if (!bomber) continue;
        const vec3 at = bomber->position;
        bomber->flags |= UnitHidden;  // 0x360 ersetzt ihn durch die Explosion (0x114)
        const float radius = attr_[static_cast<TypeId>(kBugExplosionType)].stats.range;
        GameEvent e;
        e.kind = EventKind::WeaponFired;
        e.unit = id;
        e.b = kBugExplosionType;
        e.pos = at;
        events.push(std::move(e));
        projectiles_.add_visual({ShotVisualKind::Blast, at, {radius, 0.0f, 0.0f}, tick, kBlastTicks});
        std::vector<UnitId> victims;
        units.for_each([&](const Unit& v) {
            if (v.alive() && !v.has(UnitHidden) && length(v.position - at) <= radius) victims.push_back(v.id);
        });
        for (const UnitId victim : victims) {
            Unit* v = units.find(victim);
            const float d = length(v->position - at);
            const vec3 dir = d > 1e-6f ? (v->position - at) / d : vec3{0.0f, 0.0f, 1.0f};
            projectiles_.apply_damage(units, events, static_cast<TypeId>(kBugExplosionType), id, at, *v, d, v->position,
                                      dir, dt, tick);
        }
    }
}

// Angriff der Bugs, Niederschlag, Zucken (Welle 10)

float WeaponSystem::clip_length(const Unit& u, std::string_view clip, float fallback) const {
    if (bodies_)
        if (const auto s = bodies_->clip_seconds(u, clip); s && *s > 0.0f) return *s;
    return fallback;
}

void WeaponSystem::strike_from_air(const Step& step, Unit& u) {
    Unit* t = u.strike != kNoUnit ? step.units.find(u.strike) : nullptr;
    const int slot = active_slot(u);
    if (!t || !t->alive() || slot < 0) return;
    swing_hit({step.units, step.events, 0.0f, step.tick}, u, slot, *t);
}

void WeaponSystem::start_swing(const Step& step, Unit& u, int slot, Unit& target) {
    const uint64_t tick = step.tick;
    const Step first{step.units, step.events, 0.0f, tick};
    const TypeId type = u.weapons[static_cast<size_t>(slot)].type;
    UnitSlots& s = units_[u.id];
    WeaponRuntime& rt = s.slots[static_cast<size_t>(slot)];
    const BugTiming* t = bug_timing(type);
    Swing sw;
    sw.active = true;
    sw.slot = slot;
    sw.target = target.id;
    sw.hits_left = 1;
    sw.length = kMeleeIntervalSeconds;
    if (t && t->swing_seconds >= 0.0) {
        const float anim = static_cast<float>(swing_seconds(*t, attr_[type].stats.spd));
        sw.length = anim + static_cast<float>(t->pause_seconds);
        sw.hits_left = std::max(1, t->hits);
        sw.next_hit = anim * t->hit_fraction;
        sw.hit_step = anim / static_cast<float>(sw.hits_left);
        if (t->hop_seconds > 0.0) {
            // ABWEICHUNG: Der Spucker bleibt während der Sprünge stehen (die Bewegung kennt keinen Sprung).
            for (int side = 0; side < kHopSides; ++side) {
                do sw.length += static_cast<float>(t->hop_seconds);
                while (rng_.next() % kHopRollModulus != 1);
            }
        }
    }
    // Schleim der Larve: Der Treffer kommt erst nach dem Flug; bis dahin spuckt sie nicht neu.
    if (weapon_class(rt.class_id).kind == FireKind::Phlegm) {
        sw.next_hit += kPhlegmFlightSeconds;
        sw.length = std::max(sw.length, sw.next_hit);
    }
    rt.interval = sw.length;
    rt.since_shot = 0.0f;
    rt.last_fire_tick = tick;
    s.swing = sw;
    u.set_anim(UnitAnim::Fire, tick);
    advance_swing(first, u, s);
}

void WeaponSystem::advance_swing(const Step& step, Unit& u, UnitSlots& s) {
    const uint64_t tick = step.tick;
    Swing& sw = s.swing;
    if (!sw.active) return;
    sw.time += step.dt;
    // Ereignisse der Animation (0x21b): bis hierher fällige Treffer.
    while (sw.hits_left > 0 && sw.time >= static_cast<double>(sw.next_hit - 1e-4f)) {
        --sw.hits_left;
        sw.next_hit += sw.hit_step;
        s.slots[static_cast<size_t>(sw.slot)].last_fire_tick = tick;
        // Die Klaue trifft ohne erneute Prüfung (0x45b800: send_11a, dann fn_4a5280), solange es das Ziel gibt.
        if (Unit* target = step.units.find(sw.target); target && target->alive() && !target->has(UnitHidden))
            swing_hit(step, u, sw.slot, *target);
    }
    if (sw.time >= static_cast<double>(sw.length - 1e-4f)) {
        sw.active = false;
        if (u.anim == UnitAnim::Fire) u.set_anim(UnitAnim::Idle, tick);
    } else if (u.anim == UnitAnim::Idle || u.anim == UnitAnim::Walk || u.anim == UnitAnim::Run) {
        u.set_anim(UnitAnim::Fire, tick);
    }
}

void WeaponSystem::swing_hit(const Step& step, Unit& u, int slot, Unit& target) {
    EventQueue& events = step.events;
    const uint64_t tick = step.tick;
    WeaponState& w = u.weapons[static_cast<size_t>(slot)];
    const WeaponClassEntry& c = weapon_class(units_[u.id].slots[static_cast<size_t>(slot)].class_id);
    ++w.shots;
    ++counters_.shots;
    GameEvent e;
    e.kind = EventKind::WeaponFired;
    e.unit = u.id;
    e.a = slot;
    e.b = w.type;
    e.pos = c.kind == FireKind::Melee ? u.position : muzzle_of(u);
    events.push(std::move(e));

    if (c.kind == FireKind::Plasma) {
        // 0x23b an die Waffe 0x45c490 hat keine Wirkung; das Ereignis 4 der Angriffsanimation (anim_event_448cb0)
        // schickt 0x23c: eine Kugel Typ 0x4c an der Stelle "w", ohne Schaden (Klasse 0xad).
        LaunchParams lp;
        lp.type = static_cast<TypeId>(kPlasmaProjectileType);
        lp.weapon = w.type;
        lp.owner = u.id;
        lp.target = target.id;
        lp.from = muzzle_of(u);
        // Vermutet: Die Stelle "w" (0x563c24) der Angriffsanimation zeigt nach oben (die Kugel steigt, bis sie über
        // 250 m verschwindet); ihre Richtung ist nicht gelesen.
        lp.velocity = vec3{0.0f, 0.0f, 1.0f} * std::max(1.0f, attr_[lp.type].stats.spd);
        lp.flight = ProjectileFlight::Plasma;
        projectiles_.launch(lp, tick);
        return;
    }
    if (c.kind == FireKind::Spit) {
        // 0x45d1f0 Nachricht 0x23b: Geschoss 0x4e mit Vorhalt (circle_solve_out3_4a5df0).
        LaunchParams lp;
        lp.type = static_cast<TypeId>(kSpitProjectileType);
        lp.weapon = w.type;
        lp.owner = u.id;
        lp.target = target.id;
        lp.from = muzzle_of(u);
        lp.velocity = spit_velocity(lp.from, target.position, target.velocity);
        lp.flight = ProjectileFlight::Spit;
        projectiles_.launch(lp, tick);
        return;
    }
    ++counters_.hits;
    if (c.kind == FireKind::Phlegm) {
        const vec3 from = muzzle_of(u), to = aim_point(target);
        const vec3 line = to - from;
        const float far = length(line);
        projectiles_.apply_damage(step.units, events, w.type, u.id, from, target, 0.0f, to,
                                  far > 1e-6f ? line / far : vec3{}, step.dt, tick);
        projectiles_.add_visual({ShotVisualKind::Tracer, from, to, tick, 6});
        return;
    }
    ++counters_.melee;
    const vec3 d = target.position - u.position;
    const float len = length(d);
    const vec3 dir = len > 1e-6f ? d / len : vec3{};
    projectiles_.apply_damage(step.units, events, w.type, u.id, u.position, target, 0.0f, target.position, dir, step.dt,
                              tick);
}

void WeaponSystem::apply_reactions(UnitList& units, uint64_t tick) {
    for (const HitReaction& r : projectiles_.take_reactions()) {
        Unit* u = units.find(r.unit);
        if (!u || !u->alive()) continue;
        UnitSlots& s = units_[u->id];
        if (u->kind == UnitKind::Soldier) {
            // entry_c8_message_413930 Nachricht 0x219: wer schon liegt, fällt nicht neu.
            if (s.down_left > 0.0f || (r.source_flags & kFlagKnockdown) == 0 ||
                (r.source_flags & kFlagNoKnockdown) != 0)
                continue;
            const bool heavy = !(r.d_health >= kHeavyHitDamage);
            s.down_left = heavy ? clip_length(*u, "H1_knockedoverF", kKnockedOverSeconds)
                                : clip_length(*u, "H1_bodyhitF", kBodyHitSeconds);
            s.halted = false;
            u->velocity = {};
            u->set_anim(UnitAnim::Hit, tick);
            ++counters_.knockdowns;
            continue;
        }
        if (u->kind != UnitKind::Bug) continue;
        // msg_335_handle_43db70.
        s.wound_now -= r.d_health;
        if (u->airborne) continue;  // a flying or pouncing bug does not flinch out of its clip
        const BugTiming* t = bug_timing(active_weapon(*u));
        if (!t) continue;
        double seconds = 0.0;
        if (r.mark400)
            seconds = t->knockback_seconds;
        else if (s.since_wound > kBugWoundPauseSeconds && s.wound_last > kBugWoundThreshold)
            seconds = t->wounded_seconds;
        if (!(seconds > 0.0)) continue;
        s.flinch_left = static_cast<float>(seconds);
        s.since_wound = 0.0f;
        s.swing.active = false;  // Bit 0x2000 gelöscht: der Angriff ist abgebrochen
        u->velocity = {};
        u->set_anim(UnitAnim::Hit, tick);
        ++counters_.flinches;
    }
}

bool WeaponSystem::update_reaction(const Step& step, Unit& u, UnitSlots& s) {
    const float dt = step.dt;
    const uint64_t tick = step.tick;
    if (u.kind == UnitKind::Bug) {
        s.since_wound += dt;
        s.wound_clock += dt;
        if (s.wound_clock >= kBugWoundWindowSeconds - 1e-4f) {  // field78_shift_43dd20 alle 200 ms
            s.wound_clock = 0.0f;
            s.wound_last = s.wound_now;
            s.wound_now = 0.0f;
        }
    }
    float& left = u.kind == UnitKind::Soldier ? s.down_left : s.flinch_left;
    if (left > 0.0f) {
        left -= dt;
        if (left > 1e-4f) {
            u.set_anim(UnitAnim::Hit, tick);
            return false;
        }
        left = 0.0f;
        if (u.anim == UnitAnim::Hit) u.set_anim(UnitAnim::Idle, tick);
    }
    advance_swing(step, u, s);
    return true;
}

}  // namespace restta::game
