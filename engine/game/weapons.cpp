// Waffen im Einsatz (Kopf in game/weapons.h).
//
// Belege (Nvidia-Stand, Ghidra-Projekt read-only, Nachbau src/re/game/text_w24_*.cpp als naked asm):
// - Nachrichtenfunktionen der Waffenklassen 0x462c80 (Leichtgewehr), 0x468f70 (Smart Rifle), 0x4601e0 (Granatwerfer),
//   0x45b800 (Klauen); Prüfung attack_check_flags_42d650, Sichtlinie fn_4a6340; Werte in game/weapon_table.cpp.
// - Zielwahl target_find_nearest_423260, Leerlauf unit_command_update_424f70 (Fall 0), unterwegs
//   dispatch_by_mode64_429e90, Feuern cmd_target_step_4241d0 (dreht zum Ziel, schickt 0x23b an die Waffe).
// - Klappziele: Klasse 0xf7, Rückruf 0x473b10 (flag_toggle_4739f0, grid_visit_dist_check_474650,
//   dist_check_cb_474690).
#include "game/weapons.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::game {

using namespace units;

namespace {

// Vermutet: Mündung 1.2 m über der Lage (im Original Ort "g" des Waffenmodells, 0x561128, an der Hand des Trägers).
constexpr float kMuzzleHeight = 1.2f;
// ABWEICHUNG: Die Klaue (0x45b800) hat keinen eigenen Takt; im Original schlägt der Bug im Takt seiner
// Angriffsanimation (Ereignis an die Waffe, nicht gelesen). Hier höchstens ein Schlag je Sekunde.
constexpr float kMeleeIntervalSeconds = 1.0f;
// Feueranimation bleibt so viele Ticks nach dem letzten Schuss stehen (vermutet).
constexpr uint64_t kFireAnimTicks = 10;

const char* mode_name(Behaviour b) {
    switch (b) {
        case Behaviour::Normal: return "Normal";
        case Behaviour::Stealth: return "Stealth";
        case Behaviour::Aggressive: return "Aggressive";
        case Behaviour::Berserk: return "Berserk";
    }
    return "?";
}

vec3 facing_of(const Unit& u) { return {std::cos(u.yaw), std::sin(u.yaw), 0.0f}; }

bool moving_order(const Unit& u) { return u.order.kind == OrderKind::Move || u.order.kind == OrderKind::Follow; }

// Typen, die target_find_nearest_423260 nie wählt: (Typ < 0x1d oder (Typ > 0x1e und Typ != 0x2d)) muss gelten.
bool type_selectable(TypeId t) {
    const uint32_t u = static_cast<uint32_t>(t);
    return u < 0x1d || (u > 0x1e && u != 0x2d);
}
// is_33_36_or_39_3b_4a5730: Kulissenobjekte 0x33 bis 0x36 und 0x39 bis 0x3b werden ohne Auftrag nicht gewählt.
bool type_scenery(TypeId t) { return (t >= 0x33 && t <= 0x36) || (t >= 0x39 && t <= 0x3b); }

}  // namespace

int original_mode(Behaviour b) {
    switch (b) {
        case Behaviour::Stealth: return 0;
        case Behaviour::Normal: return 1;
        case Behaviour::Aggressive: return 2;
        case Behaviour::Berserk: return 3;
    }
    return 1;
}

WeaponSystem::WeaponSystem(const TypeCatalog& catalog, const AttrTable& attr, const WeaponMods& mods, MsvcRand& rng,
                           ProjectileSystem& projectiles, RayTest ray)
    : catalog_(catalog), attr_(attr), mods_(mods), rng_(rng), projectiles_(projectiles), ray_(std::move(ray)) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

WeaponSystem::~WeaponSystem() = default;

// ---------------------------------------------------------------- Ausrüsten

WeaponState WeaponSystem::make_weapon(TypeId weapon, bool harness) const {
    WeaponState w;
    if (!valid_type(weapon)) return w;
    const AttrRecord& r = attr_[weapon];
    const TypeEntry* e = catalog_.entry(weapon);
    const WeaponClassEntry& c = weapon_class(e ? e->class_id : -1);
    w.type = weapon;
    w.range = r.stats.range;
    w.min_range = c.min_range;
    const WeaponRuntime rt = make_runtime(weapon, harness);
    w.ammo = rt.ammo < 0.0f ? -1 : static_cast<int32_t>(std::ceil(rt.ammo));
    w.cooldown_ticks = 0;
    w.shots = 0;
    return w;
}

WeaponRuntime WeaponSystem::make_runtime(TypeId weapon, bool harness) const {
    WeaponRuntime rt;
    const AttrRecord& r = attr_[weapon];
    const TypeEntry* e = catalog_.entry(weapon);
    rt.class_id = e ? e->class_id : -1;
    const WeaponClassEntry& c = weapon_class(rt.class_id);
    switch (c.cooldown) {
        case CooldownRule::Spd: rt.interval = r.stats.spd; break;  // 0x462c80: Waffe +0x90
        case CooldownRule::InverseSpd:
            // 0x468f70: g_volume_max / Waffe +0x90. ABWEICHUNG: SPD 0 ergäbe Division durch 0 (Takt unendlich, die
            // Waffe schösse nie); hier dann jeder Tick.
            rt.interval = r.stats.spd > 0.0f ? 1.0f / r.stats.spd : 0.0f;
            break;
        case CooldownRule::None: rt.interval = kMeleeIntervalSeconds; break;
    }
    rt.since_shot = rt.interval;  // beim Anlegen (Nachricht 1) steht +0x08 auf dem Takt: sofort bereit
    rt.ammo_per_shot = r.stats.ammo;
    rt.ammo = -1.0f;
    if (c.kind != FireKind::Melee) {
        // Munition als Kind der Waffe (Verweis mit Flag 0x40, uniman_create_unit_497420); Inhalt je Magazin = AMMO der
        // Munition (+0x98 des Munitionsobjekts), Zahl der Magazine NumClips bzw. NumHarnessClips der Waffe (vermutet:
        // entry_consume_dispatch_113_42e050 legt bei leerem Magazin das nächste an).
        for (TypeId link : r.links) {
            const AttrRecord& a = attr_[link];
            if (a.id >= 0 && (a.flags & kFlagAmmo) != 0) {
                const int clips = harness ? r.num_harness_clips : r.num_clips;
                rt.ammo = std::max(0.0f, static_cast<float>(clips) * a.stats.ammo);
                break;
            }
        }
    }
    return rt;
}

int WeaponSystem::equip(Unit& u) {
    std::vector<TypeId> list;
    const TypeEntry* e = catalog_.entry(u.type);
    if (e && valid_type(e->default_weapon)) {
        list.push_back(e->default_weapon);  // Katalog +0x10 (unit_apply_type_rows_4b0420)
    } else if (const AttrRecord* r = attr_.find(u.type)) {
        for (TypeId link : r->links)  // Kinder mit Flag 0x8: Waffe des Bugs (Typ 26 -> Klaue 148)
            if (const AttrRecord* l = attr_.find(link); l && (l->flags & kFlagWeapon) != 0) {
                list.push_back(link);
                break;
            }
    }
    return equip(u, list, false);
}

int WeaponSystem::equip(Unit& u, std::span<const TypeId> weapons, bool harness) {
    u.weapons = {};
    UnitSlots& s = units_[u.id];
    s = UnitSlots{};
    int n = 0;
    for (TypeId t : weapons) {
        if (n >= kWeaponSlots) break;
        if (!valid_type(t) || !attr_.find(t)) continue;
        u.weapons[static_cast<size_t>(n)] = make_weapon(t, harness);
        s.slots[static_cast<size_t>(n)] = make_runtime(t, harness);
        ++n;
    }
    return n;
}

// ---------------------------------------------------------------- Abfragen

float WeaponSystem::attack_range(const Unit& u) const {
    for (const WeaponState& w : u.weapons)
        if (w.type != kNoType) return std::max(0.0f, w.range - kInRangeMargin);
    return 0.0f;
}

const WeaponRuntime* WeaponSystem::runtime(UnitId id, int slot) const {
    auto it = units_.find(id);
    if (it == units_.end() || slot < 0 || slot >= kWeaponSlots) return nullptr;
    return &it->second.slots[static_cast<size_t>(slot)];
}

bool WeaponSystem::is_pop_target(const Unit& u) const {
    const TypeEntry* e = catalog_.entry(u.type);
    return e && e->class_id == kPopTargetClass;
}

bool WeaponSystem::target_raised(UnitId id) const {
    auto it = pops_.find(id);
    return it != pops_.end() && it->second.raised;
}

float WeaponSystem::sight_factor(const Unit& target) const {
    // Antwort auf 0x250: Terraner +0x68 (Tarnung 0.5, sonst 1.0), Klappziele 1.0 (0x473b10 +0x48).
    return target.behaviour == Behaviour::Stealth ? kStealthSightFactor : 1.0f;
}

bool WeaponSystem::valid_target(const Unit& a, const Unit& b, bool explicit_order) const {
    if (a.id == b.id || !b.alive() || b.has(UnitHidden)) return false;
    // Vermutet: Gegner sind die Einheiten der anderen Partei (Maske aus Nachricht 0x123 gegen Objekt +0x14).
    if (a.side == b.side) return false;
    if (b.kind == UnitKind::Object) return false;  // Objekte ohne Typ (Käfig) sind keine Ziele
    if (is_pop_target(b) && !target_raised(b.id)) return false;  // abgeklappt: ohne Flag 0x400000 (vermutet)
    if (explicit_order) return true;
    if (!type_selectable(b.type) || type_scenery(b.type)) return false;
    // target_find_nearest_423260: in den Modi 0 und 1 nicht die Typen 0x10 und 0x1b (field1c_not_10_1b).
    if (original_mode(a.behaviour) < 2 && (b.type == 0x10 || b.type == 0x1b)) return false;
    return true;
}

vec3 WeaponSystem::muzzle_of(const Unit& u) const { return u.position + vec3{0.0f, 0.0f, kMuzzleHeight}; }

vec3 WeaponSystem::aim_point(const Unit& u) const {
    // locator_resolve_checked_42d5d0: ohne Ort am Modell Nachricht 0x24d; Klappziele antworten mit Lage + 2.5 (0x473b10).
    // Andere Einheiten: Mitte der Höhe (vermutet, im Original ein Ort des Modells).
    if (is_pop_target(u)) return u.position + vec3{0.0f, 0.0f, kPopTargetAimHeight};
    return u.position + vec3{0.0f, 0.0f, u.height * 0.5f};
}

bool WeaponSystem::sight_blocked(const UnitList& units, vec3 from, vec3 to, UnitId shooter, UnitId target) const {
    const float len = length(to - from);
    if (ray_) {
        if (auto d = ray_(from, to); d && *d < len - 0.05f) return true;  // ray_vs_bounds_54a280 / Kartenobjekte
    }
    // fn_4a6340: trifft der Strahl im Kugelbaum ein Objekt, das nicht das Ziel ist, ist die Sicht versperrt (vermutet:
    // Einheiten stehen im Kugelbaum). Strecke gegen die Zylinder der übrigen Einheiten.
    bool blocked = false;
    units.for_each([&](const Unit& u) {
        if (blocked || u.id == shooter || u.id == target || !u.alive() || u.has(UnitHidden)) return;
        if (u.kind == UnitKind::Object) return;
        if (is_pop_target(u) && !target_raised(u.id)) return;
        // Abstand der Strecke zur Achse in der Ebene, Höhe grob über den Zylinder.
        const vec3 d = to - from;
        const float dd = d.x * d.x + d.y * d.y;
        float t = dd > 1e-6f ? ((u.position.x - from.x) * d.x + (u.position.y - from.y) * d.y) / dd : 0.0f;
        t = std::clamp(t, 0.0f, 1.0f);
        const vec3 p = from + d * t;
        const float dx = p.x - u.position.x, dy = p.y - u.position.y;
        if (dx * dx + dy * dy <= u.radius * u.radius && p.z >= u.position.z && p.z <= u.position.z + u.height)
            blocked = true;
    });
    return blocked;
}

// ---------------------------------------------------------------- Klappziele

WeaponSystem::PopTarget& WeaponSystem::pop(const Unit& u) {
    // Nachricht 1 (0x473b10): +0x38 = 0 (freigegeben, abgeklappt), Zeitzähler 30.0 (0x41f00000) mit Balken: im ersten
    // Tick klappt es ab und blendet den Balken aus. Hier gleich dieser Zustand.
    return pops_[u.id];
}

void WeaponSystem::set_raised(Unit& u, PopTarget& p, bool up, uint64_t tick) {
    p.raised = up;  // flag_toggle_4739f0: +0x38 Bit 0 und Objektflag 0x400000
    // Zeichnen (game/units/unit_draw): Idle = aufgeklappt, Special = abgeklappt (Spuren +0x0c bzw. +0x10 des Modells).
    if (u.alive()) u.set_anim(up ? UnitAnim::Idle : UnitAnim::Special, tick);
    p.anim_set = true;
}

bool WeaponSystem::terran_near(const UnitList& units, const Unit& target) const {
    // grid_visit_dist_check_474650: Rasterabfrage mit Maske 0x10000 (Terraner), dist_check_cb_474690: Antwort auf 0x255
    // ungleich 0 und Abstand² <= 900 (grünes Ziel 3600). 0x255 liefert den Verhaltensmodus: C1M1A vergleicht die
    // Antwort mit 0, 2 und 3 für Tarnung, Angriffslust, Berserker (send_255_equals_4e88e0 aus c1m1a_update_4e7680);
    // ungleich 0 heißt also nicht getarnt (die Antwortstelle im Klassencode ist nicht gefunden). Vermutet: nur
    // Einheiten der Partei Mensch.
    const float limit = target.type == 43 ? kPopTargetGreenRadiusSq : kPopTargetRadiusSq;
    bool near = false;
    units.for_each([&](const Unit& u) {
        if (near || !u.alive() || u.side != Side::Human || original_mode(u.behaviour) == 0) return;
        if ((attr_[u.type].flags & kFlagTerran) == 0) return;
        const vec3 d = u.position - target.position;
        if (dot(d, d) <= limit) near = true;
    });
    return near;
}

int WeaponSystem::raise_targets(UnitList& units, TypeId type, bool up, uint64_t tick) {
    int n = 0;
    units.for_each([&](Unit& u) {
        if (u.type != type || u.side != Side::Computer || !u.alive() || !is_pop_target(u)) return;
        PopTarget& p = pop(u);
        set_raised(u, p, up, tick);
        if (!up) {  // 0x23b mit 0: Zeitzähler 0, Balken aus
            p.timer = 0.0f;
            p.timer_running = false;
        }
        ++n;
    });
    return n;
}

int WeaponSystem::enable_targets(UnitList& units, TypeId type, bool on) {
    int n = 0;
    units.for_each([&](Unit& u) {
        if (u.type != type || u.side != Side::Computer || !is_pop_target(u)) return;
        pop(u).enabled = on;  // 0x241: 1 löscht Bit 0x10, sonst setzt es
        ++n;
    });
    return n;
}

void WeaponSystem::on_pop_target_hit(EventQueue& events, Unit& target, UnitId shooter, TypeId weapon) {
    // 0x219 an das Klappziel (0x473b10): passt die Waffe nicht zum Ziel, Nachricht 0x932 an die Mission. Blau (42) und
    // Rot (44) nehmen Leicht- und Smart-Gewehre (0xa7, 0xa8, 0xbe, 0xbf), Grün (43) die Raketen 0x53, 0x54.
    bool ok = true;
    if (target.type == 42 || target.type == 44)
        ok = weapon == 167 || weapon == 168 || weapon == 190 || weapon == 191;
    else if (target.type == 43)
        ok = weapon == 83 || weapon == 84;
    if (!ok) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.unit = target.id;
        e.other = shooter;
        e.a = 0x932;
        e.b = weapon;
        e.text = std::string(kSignalPopWrongWeapon);
        events.push(std::move(e));
    }
    PopTarget& p = pop(target);
    if (target.alive()) {
        if (!p.timer_running) p.timer_running = true;  // 0x23f: Balken ein, der Zeitzähler läuft
    } else {
        p.raised = false;  // Gesundheit <= 0: abklappen (0x23e an die Mission = UnitKilled)
        p.timer_running = false;
    }
}

void WeaponSystem::tick_pop_targets(UnitList& units, EventQueue& events, float dt, uint64_t tick) {
    events.read(event_cursor_, [&](const GameEvent& e) {
        if (e.kind == EventKind::ScriptSignal) {
            if (e.text == kSignalPopRaise) raise_targets(units, static_cast<TypeId>(e.a), e.b != 0, tick);
            if (e.text == kSignalPopEnable) enable_targets(units, static_cast<TypeId>(e.a), e.b != 0);
            return;
        }
        if (e.kind != EventKind::UnitDamaged) return;
        Unit* t = units.find(e.unit);
        if (!t || !is_pop_target(*t)) return;
        TypeId weapon = kNoType;
        if (const Unit* s = units.find(e.other))
            for (const WeaponState& w : s->weapons)
                if (w.type != kNoType) {
                    weapon = w.type;
                    break;
                }
        on_pop_target_hit(events, *t, e.other, weapon);
    });
    units.for_each([&](Unit& u) {
        if (!u.alive() || !is_pop_target(u)) return;
        PopTarget& p = pop(u);
        // 0x213: freigegeben und ein Terraner in der Nähe: Balken ein, aufklappen, Zeitzähler 0.
        if (p.enabled && terran_near(units, u)) {
            p.timer_running = true;
            if (!p.raised) set_raised(u, p, true, tick);
            p.timer = 0.0f;
        }
        // Läuft der Zähler 30 s ohne Nähe, klappt das Ziel ab und der Balken geht aus.
        if (p.timer_running) {
            p.timer += dt;
            if (!(p.timer < kPopTargetHoldSeconds)) {
                p.timer = 0.0f;
                p.timer_running = false;
                set_raised(u, p, false, tick);
            }
        }
        if (!p.anim_set || (u.anim != UnitAnim::Idle && u.anim != UnitAnim::Special)) {
            set_raised(u, p, p.raised, tick);
            p.anim_set = true;
        }
    });
}

// ---------------------------------------------------------------- Zielwahl und Feuern

UnitId WeaponSystem::choose_target(UnitList& units, Unit& u, int mode) {
    if (u.order.kind == OrderKind::Attack) {
        if (u.order.target == kNoUnit) return kNoUnit;  // ABWEICHUNG: Angriff auf den Boden ist nicht umgesetzt
        Unit* t = units.find(u.order.target);
        if (!t || !t->alive()) {
            // unit_command_update_424f70 Fall 1: Ziel tot (0x21c == 1) oder weg: Befehl beenden (entry_pop_last_49afd0).
            u.order.kind = OrderKind::None;
            u.order.target = kNoUnit;
            return kNoUnit;
        }
        return valid_target(u, *t, true) ? t->id : kNoUnit;
    }
    if (u.kind == UnitKind::Bug) {
        // Bugs wählen ihr Ziel in der KI (ai/bug_ai schreibt target); hier nur prüfen.
        const Unit* t = units.find(u.target);
        return t && valid_target(u, *t, true) ? t->id : kNoUnit;
    }
    // target_find_nearest_423260: Gegner in RANGE des Trägers mal Sichtfaktor des Gegners, der nächste; das bisherige
    // Ziel bleibt, solange es gültig und erfasst ist (vermutet vereinfacht: Zähler +0x84 und Modus 3).
    const float sight = projectiles_.values_of(u).sight_range;
    UnitId best = kNoUnit;
    float best_d2 = 1e17f;  // ohne Ziel 1e17 (target_find_nearest_423260)
    units.for_each([&](const Unit& c) {
        if (!valid_target(u, c, false)) return;
        const vec3 d = c.position - u.position;
        const float d2 = dot(d, d);
        const float r = sight * sight_factor(c);
        if (!(d2 < r * r)) return;
        if (c.id == u.target) {
            best = c.id;
            best_d2 = -1.0f;  // bleibt
            return;
        }
        if (d2 < best_d2) {
            best = c.id;
            best_d2 = d2;
        }
    });
    if (best == kNoUnit || !moving_order(u)) return best;
    // Unterwegs (dispatch_by_mode64_429e90): Tarnung nur in 7.5 m, Angriffslust in 12 m, sonst jeder erfasste Gegner.
    const Unit* t = units.find(best);
    const vec3 d = t->position - u.position;
    const float d2 = dot(d, d);
    if (mode == 0 && !(d2 < kStealthEngageSq)) return kNoUnit;
    if (mode == 2 && !(d2 < kAggressiveEngageSq)) return kNoUnit;
    return best;
}

void WeaponSystem::fire(UnitList& units, EventQueue& events, Unit& u, int slot, Unit& target, float dt,
                        uint64_t tick) {
    WeaponState& w = u.weapons[static_cast<size_t>(slot)];
    WeaponRuntime& rt = units_[u.id].slots[static_cast<size_t>(slot)];
    const WeaponClassEntry& c = weapon_class(rt.class_id);
    ++counters_.attempts;

    const bool standing = !moving_order(u);
    if (standing) {
        // cmd_target_step_4241d0 dreht die Einheit zum Ziel (turn_toward_point_423eb0). ABWEICHUNG: sofort statt
        // schrittweise (turn_step_vec_4240b0); die Bewegung (mission/move) besitzt yaw sonst allein.
        const vec3 d = target.position - u.position;
        if (d.x * d.x + d.y * d.y > 1e-8f) {
            u.yaw = std::atan2(d.y, d.x);
            u.draw_yaw.store(tick, Heading{u.yaw});
        }
    }

    if (c.kind == FireKind::Melee) {
        // 0x45b800 Nachricht 0x23f: Reichweite SIZE der Klaue + RANGE der Klaue + SIZE des Ziels (Abstand der Lagen),
        // Kegel gegen die Richtung des Angreifers (nicht bei Rhino 0x16 und Ziel 0x41); dann 0x23b: fn_4a5280 ohne Wurf.
        const AttrRecord& r = attr_[w.type];
        const float reach = r.stats.size + r.stats.range + projectiles_.values_of(target).size;
        vec3 d = target.position - u.position;
        uint32_t flags = 0;
        if (reach * reach < dot(d, d)) flags |= FireOutOfRange;
        const float len = length(d);
        const vec3 dir = len > 1e-6f ? d / len : vec3{};
        if (u.type != 0x16 && target.type != 0x41 && dot(dir, facing_of(u)) < c.cone_cos) flags |= FireNotAimed;
        if (rt.since_shot < rt.interval) flags |= FireCooldown;
        rt.last_check = flags;
        if (flags != 0) return;
        rt.since_shot = 0.0f;
        rt.last_fire_tick = tick;
        ++w.shots;
        ++counters_.shots;
        ++counters_.melee;
        GameEvent e;
        e.kind = EventKind::WeaponFired;
        e.unit = u.id;
        e.a = slot;
        e.b = w.type;
        e.pos = u.position;
        events.push(std::move(e));
        u.set_anim(UnitAnim::Fire, tick);
        projectiles_.apply_damage(units, events, w.type, u.id, u.position, target, 0.0f, target.position, dir, dt,
                                  tick);
        return;
    }

    const vec3 from = muzzle_of(u);
    const vec3 to = aim_point(target);
    const vec3 d = to - from;
    const float dist = length(d);
    const vec3 dir = dist > 1e-6f ? d / dist : vec3{};

    // attack_check_flags_42d650 in der Reihenfolge des Originals.
    uint32_t flags = 0;
    if (w.range < dist) flags |= FireOutOfRange;
    if (dist < c.min_range) flags |= FireTooClose;
    if (rt.ammo >= 0.0f && !(rt.ammo > 0.0f)) flags |= FireNoAmmo;
    // ABWEICHUNG: Kegel nur in der Ebene (im Original gegen die Richtung des Orts "g" am Modell, mit Neigung).
    vec3 flat{d.x, d.y, 0.0f};
    const float flat_len = length(flat);
    flat = flat_len > 1e-6f ? flat / flat_len : vec3{};
    if (dot(flat, facing_of(u)) < c.cone_cos) flags |= FireNotAimed;
    if (rt.since_shot < rt.interval) flags |= FireCooldown;
    if (sight_blocked(units, from, to, u.id, target.id)) flags |= FireNoSight;
    // Wurf in jedem Versuch: rand() % 100 + 1 > trunc(ACC) + 40 heißt verfehlt (ACC: Träger +0x78 oder fest).
    const float acc = c.fixed_accuracy >= 0.0f ? c.fixed_accuracy : projectiles_.values_of(u).accuracy;
    const int roll = rng_.next() % 100 + 1;
    if (static_cast<int>(acc) + kHitChanceBase < roll) flags |= FireMissed;
    if (c.cone_ignored) flags &= ~static_cast<uint32_t>(FireNotAimed);
    rt.last_check = flags;

    if (flags != 0 && flags != FireMissed) return;  // nicht gefeuert
    const bool hit = flags == 0;
    // Munition: Strahl je Sekunde (Bildzeit mal AMMO), sonst je Schuss AMMO; auch beim Fehlschuss.
    if (rt.ammo >= 0.0f) {
        const float use = c.kind == FireKind::Beam ? dt * rt.ammo_per_shot : rt.ammo_per_shot;
        rt.ammo = std::max(0.0f, rt.ammo + use);
    }
    ++w.shots;
    ++counters_.shots;
    rt.last_fire_tick = tick;
    GameEvent e;
    e.kind = EventKind::WeaponFired;
    e.unit = u.id;
    e.a = slot;
    e.b = w.type;
    e.pos = from;
    events.push(std::move(e));
    u.set_anim(UnitAnim::Fire, tick);
    if (!hit) {
        // ORIGINAL: Ein Fehlschuss setzt die Zeit seit dem Schuss nicht zurück (0x462c80, 0x468f70 kehren mit 0x80
        // vor "+0x08 = 0" zurück); die Waffe versucht es im nächsten Tick wieder. Test in test_weapons.cpp.
        ++counters_.misses;
        return;
    }
    ++counters_.hits;
    rt.since_shot = 0.0f;

    switch (c.kind) {
        case FireKind::Beam: {
            projectiles_.apply_damage(units, events, w.type, u.id, from, target, 0.0f, to, dir, dt, tick);
            // Strahlende zittert (rand() & 3 bei 0x463252): 1 z, 2 y und z, 3 x, y und z um 0.15 (nur Darstellung).
            vec3 end = to;
            const int j = rng_.next() & 3;
            if (j == 3) end.x += kBeamJitter;
            if (j >= 2) end.y += kBeamJitter;
            if (j >= 1) end.z += kBeamJitter;
            projectiles_.add_visual({ShotVisualKind::Beam, from, end, tick, 1});
            break;
        }
        case FireKind::Bullet:
            projectiles_.apply_damage(units, events, w.type, u.id, from, target, 0.0f, to, dir, dt, tick);
            projectiles_.add_visual({ShotVisualKind::Tracer, from, to, tick, 1});
            projectiles_.add_visual({ShotVisualKind::MuzzleFlash, from, from, tick, 1});
            break;
        case FireKind::Launcher: {
            // 0x4601e0: Geschoss = erstes Kind der Munition (Attributsatz +0x84), angelegt über 0x113 an der Mündung.
            // Vermutet: Fluggeschwindigkeit = SPD des Geschosses (Granate 40), gerade Bahn (ABWEICHUNG: die Bahn
            // rechnet im Original die Klasse des Geschosses, nicht gelesen).
            TypeId shell = kNoType;
            for (TypeId link : attr_[w.type].links)
                if ((attr_[link].flags & kFlagAmmo) != 0) {
                    for (TypeId p : attr_[link].links)
                        if ((attr_[p].flags & kFlagProjectile) != 0) {
                            shell = p;
                            break;
                        }
                    break;
                }
            if (shell == kNoType) break;
            const float speed = std::max(1.0f, attr_[shell].stats.spd);
            LaunchParams lp;
            lp.type = shell;
            lp.weapon = w.type;
            lp.owner = u.id;
            lp.target = target.id;
            lp.from = from;
            lp.velocity = dir * speed;
            lp.lifetime = w.range / speed * 2.0f;
            projectiles_.launch(lp, tick);
            projectiles_.add_visual({ShotVisualKind::MuzzleFlash, from, from, tick, 1});
            break;
        }
        case FireKind::Melee: break;
    }
}

void WeaponSystem::tick(UnitList& units, EventQueue& events, const FrameTime& time, uint64_t tick) {
    last_units_ = &units;
    last_tick_ = tick;
    const float dt = static_cast<float>(time.seconds_avg);
    tick_pop_targets(units, events, dt, tick);

    units.for_each([&](Unit& u) {
        if (!u.alive()) return;
        int slot = -1;
        for (int i = 0; i < kWeaponSlots; ++i)
            if (u.weapons[static_cast<size_t>(i)].type != kNoType) {
                slot = i;
                break;
            }
        if (slot < 0) return;
        UnitSlots& s = units_[u.id];
        // Waffen, die nicht über equip kamen (anderer Weg des Anlegens): Laufzeit aus dem Typ nachholen.
        for (int i = 0; i < kWeaponSlots; ++i) {
            WeaponState& w = u.weapons[static_cast<size_t>(i)];
            WeaponRuntime& rt = s.slots[static_cast<size_t>(i)];
            if (w.type == kNoType) continue;
            if (rt.class_id < 0 && rt.interval == 0.0f && rt.ammo < 0.0f && rt.ammo_per_shot == 0.0f) {
                rt = make_runtime(w.type, false);
                if (w.ammo >= 0) rt.ammo = static_cast<float>(w.ammo);
            }
            // 0x213 der Waffe: Zeit seit dem Schuss += frame_seconds_avg.
            rt.since_shot += dt;
        }

        const UnitId tid = choose_target(units, u, original_mode(u.behaviour));
        u.target = tid;
        if (tid != kNoUnit) {
            if (Unit* t = units.find(tid)) fire(units, events, u, slot, *t, dt, tick);
            s.engaged = true;
            if (!moving_order(u) && u.state == UnitState::Idle) u.state = UnitState::Attacking;
        } else if (s.engaged) {
            s.engaged = false;
            if (u.state == UnitState::Attacking) u.state = UnitState::Idle;
        }
        const WeaponRuntime& rt0 = s.slots[static_cast<size_t>(slot)];
        if (u.anim == UnitAnim::Fire && tick > rt0.last_fire_tick + kFireAnimTicks) u.set_anim(UnitAnim::Idle, tick);

        // Anzeige für HUD und Debug: Ticks bis zum nächsten möglichen Schuss, Munition.
        for (int i = 0; i < kWeaponSlots; ++i) {
            WeaponState& w = u.weapons[static_cast<size_t>(i)];
            const WeaponRuntime& rt = s.slots[static_cast<size_t>(i)];
            if (w.type == kNoType) continue;
            const float left = rt.interval - rt.since_shot;
            w.cooldown_ticks = left > 0.0f && dt > 0.0f ? static_cast<int32_t>(std::ceil(left / dt - 1e-4f)) : 0;
            // Volle Einheiten nach oben; ein Rundungsrest des Strahls unter 1/1000 zählt nicht.
            w.ammo = rt.ammo < 0.0f ? -1 : static_cast<int32_t>(std::ceil(rt.ammo - 1e-3f));
        }
    });
}

void WeaponSystem::forget(UnitId id) {
    units_.erase(id);
    pops_.erase(id);
    projectiles_.forget(id);
}

// ---------------------------------------------------------------- Debug-Schnittstelle

std::vector<std::string> WeaponSystem::debug_lines() const {
    std::vector<std::string> out;
    char buf[512];
    int armed = 0;
    if (last_units_) {
        last_units_->for_each([&](const Unit& u) {
            bool any = false;
            for (int i = 0; i < kWeaponSlots; ++i) {
                const WeaponState& w = u.weapons[static_cast<size_t>(i)];
                if (w.type == kNoType) continue;
                any = true;
                const WeaponRuntime* rt = runtime(u.id, i);
                const TypeEntry* e = catalog_.entry(w.type);
                std::snprintf(buf, sizeof buf,
                              "einheit %u %s platz %d: waffe %d %s klasse 0x%x reichweite %.1f min %.2f takt %.3f "
                              "abklingzeit %d schüsse %u munition %d ziel %u modus %s %s prüfung 0x%x",
                              u.id, u.label.empty() ? "-" : u.label.c_str(), i, w.type,
                              e ? std::string(e->name).c_str() : "?", rt ? static_cast<unsigned>(rt->class_id) : 0u,
                              static_cast<double>(w.range), static_cast<double>(w.min_range),
                              rt ? static_cast<double>(rt->interval) : 0.0, w.cooldown_ticks, w.shots, w.ammo,
                              u.target, mode_name(u.behaviour), u.alive() ? "lebt" : "tot",
                              rt ? rt->last_check : 0u);
                out.emplace_back(buf);
            }
            if (any) ++armed;
        });
        last_units_->for_each([&](const Unit& u) {
            if (!is_pop_target(u)) return;
            auto it = pops_.find(u.id);
            const bool raised = it != pops_.end() && it->second.raised;
            const bool enabled = it == pops_.end() || it->second.enabled;
            const float timer = it != pops_.end() && it->second.timer_running ? it->second.timer : 0.0f;
            const Vitals v = projectiles_.vitals(u);
            std::snprintf(buf, sizeof buf, "klappziel %u typ %d: %s %s gesundheit %.2f panzerung %.2f zeit %.1f", u.id,
                          u.type, !u.alive() ? "getroffen" : (raised ? "oben" : "unten"),
                          enabled ? "aktiv" : "gesperrt", static_cast<double>(u.health),
                          static_cast<double>(v.armor), static_cast<double>(timer));
            out.emplace_back(buf);
        });
    }
    for (const Projectile& p : projectiles_.projectiles()) {
        std::snprintf(buf, sizeof buf, "geschoss %u typ %d von %u: %.1f,%.1f,%.1f alter %.2f", p.id, p.type, p.owner,
                      static_cast<double>(p.position.x), static_cast<double>(p.position.y),
                      static_cast<double>(p.position.z), static_cast<double>(p.age));
        out.emplace_back(buf);
    }
    const CombatCounters& cc = projectiles_.counters();
    std::snprintf(buf, sizeof buf, "bewaffnet: %d", armed);
    out.emplace_back(buf);
    std::snprintf(buf, sizeof buf, "geschosse: %zu", projectiles_.projectiles().size());
    out.emplace_back(buf);
    std::snprintf(buf, sizeof buf, "versuche: %llu", static_cast<unsigned long long>(counters_.attempts));
    out.emplace_back(buf);
    std::snprintf(buf, sizeof buf, "schüsse: %llu", static_cast<unsigned long long>(counters_.shots));
    out.emplace_back(buf);
    std::snprintf(buf, sizeof buf, "fehlschüsse: %llu", static_cast<unsigned long long>(counters_.misses));
    out.emplace_back(buf);
    std::snprintf(buf, sizeof buf, "nahkampf: %llu", static_cast<unsigned long long>(counters_.melee));
    out.emplace_back(buf);
    std::snprintf(buf, sizeof buf, "treffer: %llu", static_cast<unsigned long long>(cc.hits));
    out.emplace_back(buf);
    std::snprintf(buf, sizeof buf, "tote: %llu", static_cast<unsigned long long>(cc.kills));
    out.emplace_back(buf);
    return out;
}

void WeaponSystem::register_debug(debug::Registry& registry) {
    reg_ = debug::Registration(
        registry, registry.add("weapons",
                               "weapons: Waffen je Einheit (Typ, Reichweite, Takt, Abklingzeit, Schüsse, Munition, "
                               "Ziel), Klappziele, fliegende Geschosse, Summen der Treffer und Toten",
                               [this](const debug::Args&, debug::Output& out) {
                                   for (const std::string& l : debug_lines()) out.line(l);
                                   return debug::Outcome::done();
                               }));
}

}  // namespace restta::game
