// Waffen im Einsatz (Kopf in game/weapons.h).
//
// Belege (Nvidia-Stand, Ghidra-Projekt read-only, Nachbau src/re/game/text_w24_*.cpp als naked asm):
// - Nachrichtenfunktionen der Waffenklassen 0x462c80 (Leichtgewehr), 0x468f70 (Smart Rifle), 0x4601e0 (Granatwerfer),
//   0x45b800 (Klauen); Prüfung attack_check_flags_42d650, Sichtlinie fn_4a6340; Werte in game/weapon_table.cpp.
// - Zielwahl target_find_nearest_423260, Leerlauf unit_command_update_424f70 (Fall 0), unterwegs
//   dispatch_by_mode64_429e90, Feuern cmd_target_step_4241d0 (dreht zum Ziel, schickt 0x23b an die Waffe).
// - Klappziele: Klasse 0xf7, Rückruf 0x473b10 (flag_toggle_4739f0, grid_visit_dist_check_474650,
//   dist_check_cb_474690).
// - Seit Welle 10: Niederschlag (0x413930 Nachricht 0x219), Zucken der Bugs (msg_335_handle_43db70), Angriffstakt aus
//   den Animationsereignissen (game/weapon_table.h bug_timing), Spucke (0x45d1f0, 0x451d10), Magazine nach
//   mode_value_42e260, Bedarf am Depot nach unit_message_427ad0 Fall 0x261.
// - Seit Welle 9: Schadensmeldung am Soldaten (entry_c8_message_413930, Fall 0x219), Sonderwaffen
//   (first_entry_type_in_set_42cfa0), Waffenwahl (select_best_entry_42b8b0, list_select_next_423a40), Befehlsschritt
//   (cmd_target_step_4241d0: Rückgabebits von 0x23b, zu nah dreht nur zum Ziel).
//
// Seit Welle 9 (w9-gefecht), das Gefecht aus der Nähe (Belege aus Ghidra, Nvidia-Stand, Einzelheiten in weapons.cpp):
// - Vergeltung: Das Original gibt Soldaten den Angreifer NICHT als Ziel. Nachricht 0x219 (entry_c8_message_413930)
// setzt
//   nur +0x6c (getroffen) und tauscht eine Sonderwaffe in der Hand gegen eine gewöhnliche (select_best_entry_42b8b0,
//   Bit 0x100 in +0x2c), bis sich das Ziel ändert (target_find_nearest_423260 stellt die alte Waffe wieder her). Den
//   Angreifer nehmen nur Bugs (msg_335_handle_43db70, siehe ai/bug_ai.h).
// - Zielwahl: Ein neues Ziel hält 0,4 s (kTargetRetainSeconds), danach gewinnt wieder der nächste erfasste Gegner; nur
//   Berserker bleiben an ihrem Ziel. Ein Wanzenloch hält also niemanden fest, wenn ein Krieger näher kommt.
// - Sonderwaffen (Granatwerfer, Raketen, Fanggewehr; is_special_weapon) feuern nur auf einen Befehl Attack, einen
//   Schuss je Befehl; Berserker wechseln dafür auf eine gewöhnliche Waffe. Eine Prüfung auf Kameraden neben dem Ziel
//   gibt es im Original nicht.
// - Aktive Waffe: Unit::active_weapon (im Original der erste Eintrag der Liste +0xd0); bei leerer Waffe Wechsel auf die
//   nächste mit Munition (list_select_next_423a40).
// - Anhalten zum Kämpfen (dispatch_by_mode64_429e90): Ein Soldat unterwegs (Auftrag Move) bleibt stehen, in Tarnung und
//   Normal sobald er getroffen wurde und das Ziel in Reichweite ist, in Angriffslust sobald das Ziel unter 12 m ist;
//   der Auftrag bleibt und läuft weiter, wenn die Lage vorbei ist. Hier: state = Attacking bei Auftrag Move (halted()).
//   Die Bewegung (mission/move) muss dann stehen bleiben (Verbindung der Integration).
//
// Seit Welle 10 (w10-gefecht-original), am Original ausgerichtet (Adressen in weapons.cpp und game/weapon_table.h):
// - Angriffstakt der Bugs aus der Angriffsanimation (Krieger 1 / SPD plus "attackpause" = 2,8 s statt 1,6 s), Treffer
//   im Bild des Ereignisses 0x21b; Spucker spucken (Geschoss 78 im Bogen mit Vorhalt) statt wirkungslos zu feuern.
// - Niederschlag: Ein Treffer mit Typflag 0x200 hält einen Soldaten für die Länge der Animation fest ("liegt"); Bugs
//   zucken (zurückgestoßen von Quellen mit 0x400, sonst ab 10 Schaden in 200 ms), das bricht ihren Angriff ab.
// - Sichtlinie gegen die Dreiecke der Modelle (units::UnitBodies, fn_4a6340), ohne Modelle ein Rumpfzylinder.
// - Anhalten nur mit freier Sicht, ein neuer Befehl hebt es auf; Strukturen halten an wie jedes Ziel.
#include "game/weapons.h"

#include "core/zones.h"
#include "game/pounce.h"
#include "game/route.h"
#include "game/units/unit_anim_table.h"
#include "game/weapons_internal.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <string>

namespace restta::game {

using namespace units;
using weapons_detail::kMeleeIntervalSeconds;
using weapons_detail::moving_order;

namespace {

// Vermutet: Mündung 1.2 m über der Lage (im Original Ort "g" des Waffenmodells, 0x561128, an der Hand des Trägers).
constexpr float kMuzzleHeight = 1.2f;
// Feueranimation bleibt so viele Ticks nach dem letzten Schuss stehen (vermutet).
constexpr uint64_t kFireAnimTicks = 10;

// Typen, die target_find_nearest_423260 nie wählt: (Typ < 0x1d oder (Typ > 0x1e und Typ != 0x2d)) muss gelten.
bool type_selectable(TypeId t) {
    const uint32_t u = static_cast<uint32_t>(t);
    return u < 0x1d || (u > 0x1e && u != 0x2d);
}
// is_33_36_or_39_3b_4a5730: Kulissenobjekte 0x33 bis 0x36 und 0x39 bis 0x3b werden ohne Auftrag nicht gewählt.
bool type_scenery(TypeId t) {
    return (t >= 0x33 && t <= 0x36) || (t >= 0x39 && t <= 0x3b);
}

bool loaded(const WeaponRuntime& rt) {
    return rt.ammo < 0.0f || rt.ammo > 0.0f;
}  // Antwort auf 0x248

// Takt der Waffe nach der Regel ihrer Klasse (CooldownRule).
float cooldown_interval(CooldownRule rule, TypeId weapon, const AttrRecord& r) {
    switch (rule) {
        case CooldownRule::Spd:
            return r.stats.spd;  // 0x462c80: Waffe +0x90
        case CooldownRule::InverseSpd:
            // 0x468f70: g_volume_max / Waffe +0x90. ABWEICHUNG: SPD 0 ergäbe Division durch 0 (Takt unendlich, die
            // Waffe schösse nie); hier dann jeder Tick.
            return r.stats.spd > 0.0f ? 1.0f / r.stats.spd : 0.0f;
        case CooldownRule::Never:
            return 0.0f;
        case CooldownRule::None: {
            const BugTiming* t = bug_timing(weapon);
            return t && t->swing_seconds >= 0.0 ? static_cast<float>(swing_seconds(*t, r.stats.spd) + t->pause_seconds)
                                                : kMeleeIntervalSeconds;
        }
    }
    return WeaponRuntime{}.interval;
}

// Anzeige für HUD und Debug: Ticks bis zum nächsten möglichen Schuss, Munition.
void show_slots(Unit& u, const UnitSlots& s, float dt) {
    for (int i = 0; i < kWeaponSlots; ++i) {
        WeaponState& w = u.weapons[static_cast<size_t>(i)];
        const WeaponRuntime& rt = s.slots[static_cast<size_t>(i)];
        if (w.type == kNoType) continue;
        const float left = rt.interval - rt.since_shot;
        w.cooldown_ticks = left > 0.0f && dt > 0.0f ? static_cast<int32_t>(std::ceil(left / dt - 1e-4f)) : 0;
        // Volle Einheiten nach oben; ein Rundungsrest des Strahls unter 1/1000 zählt nicht.
        w.ammo = rt.ammo < 0.0f ? -1 : static_cast<int32_t>(std::ceil(rt.ammo - 1e-3f));
    }
}

}  // namespace

int original_mode(Behaviour b) {
    switch (b) {
        case Behaviour::Stealth:
            return 0;
        case Behaviour::Normal:
            return 1;
        case Behaviour::Aggressive:
            return 2;
        case Behaviour::Berserk:
            return 3;
    }
    return 1;
}

WeaponSystem::WeaponSystem(const WeaponSystemDeps& deps, RayTest ray)
    : catalog_(deps.catalog),
      attr_(deps.attr),
      mods_(deps.mods),
      rng_(deps.rng),
      projectiles_(deps.projectiles),
      ray_(std::move(ray)) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

WeaponSystem::~WeaponSystem() = default;

vec3 spit_velocity(vec3 from, vec3 target, vec3 target_velocity) {
    // |D + V t| = s t in der Ebene, kleinste positive Lösung.
    const float dx = target.x - from.x, dy = target.y - from.y;
    const float vx = target_velocity.x, vy = target_velocity.y;
    const float a = vx * vx + vy * vy - kSpitSpeed * kSpitSpeed;
    const float b = 2.0f * (dx * vx + dy * vy);
    const float c = dx * dx + dy * dy;
    float t = -1.0f;
    if (std::fabs(a) > 1e-6f) {
        const float disc = b * b - 4.0f * a * c;
        if (disc >= 0.0f) {
            const float root = std::sqrt(disc);
            const float t1 = (-b - root) / (2.0f * a), t2 = (-b + root) / (2.0f * a);
            t = t1 > 0.0f && (t2 <= 0.0f || t1 < t2) ? t1 : t2;
        }
    } else if (b < 0.0f) {
        t = -c / b;
    }
    float ax = dx + vx * t, ay = dy + vy * t;
    if (!(t > 0.0f)) {
        t = std::sqrt(c) / kSpitSpeed;
        ax = dx;
        ay = dy;
    }
    t = std::max(t, 1e-3f);
    return {ax / t, ay / t, (target.z - from.z) / t + t * kGrenadeHalfGravity};
}

// Ausrüsten

WeaponState WeaponSystem::make_weapon(TypeId weapon, bool harness) const {
    WeaponState w;
    if (!valid_type(weapon)) return w;
    const AttrRecord& r = attr_[weapon];
    const TypeEntry* e = catalog_.entry(weapon);
    const WeaponClassEntry& c = weapon_class(e ? e->class_id : -1);
    w.type = weapon;
    // Klaue: Reichweite ab dem Träger SIZE + RANGE der Klaue (0x45b800 Nachricht 0x23f, dazu SIZE des Ziels); die
    // Bug-KI rechnet damit, wo sie anhält (approach_target_435c10 fragt die Klaue).
    w.range = c.kind == FireKind::Melee ? r.stats.size + r.stats.range : r.stats.range;
    if (c.class_id == kTankerFlameClass) w.range = r.stats.range * kTankerFlameRangeFactor;
    if (c.class_id == kBugGasClass) w.range = r.stats.range * kBugGasRangeFactor;
    w.min_range = is_heavy_rocket_launcher(weapon) ? kHeavyRocketMinRange : c.min_range;
    if (const auto it = rules_.weapons.find(weapon); it != rules_.weapons.end())
        w.min_range = it->second.min_range.value_or(w.min_range);
    const WeaponRuntime rt = make_runtime(weapon, harness);
    w.ammo = rt.ammo < 0.0f ? -1 : static_cast<int32_t>(std::ceil(rt.ammo));
    w.max_ammo = w.ammo;  // Nenner des Munitionsbalkens (13.37 c)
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
    rt.interval = cooldown_interval(c.cooldown, weapon, r);
    rt.since_shot = rt.interval;  // beim Anlegen (Nachricht 1) steht +0x08 auf dem Takt: sofort bereit
    rt.ammo_per_shot = r.stats.ammo;
    rt.ammo = -1.0f;
    if (c.kind != FireKind::Melee && c.kind != FireKind::Spit && c.kind != FireKind::Phlegm &&
        rt.class_id != kRevolverClass) {
        load_clips(rt, r, harness);
    }
    return rt;
}

void WeaponSystem::load_clips(WeaponRuntime& rt, const AttrRecord& r, bool harness) const {
    // Munition als Kind der Waffe (Verweis mit Flag 0x40, uniman_create_unit_497420); Inhalt je Magazin = AMMO der
    // Munition (+0x98 des Munitionsobjekts), Zahl der Magazine NumClips bzw. NumHarnessClips der Waffe (vermutet:
    // entry_consume_dispatch_113_42e050 legt bei leerem Magazin das nächste an).
    for (const TypeId link : r.links) {
        const AttrRecord& a = attr_[link];
        if (a.id < 0 || (a.flags & kFlagAmmo) == 0) continue;
        // mode_value_42e260: ohne Angabe 5 bzw. 10 Magazine.
        int clips = harness ? r.num_harness_clips : r.num_clips;
        if (clips <= 0) clips = harness ? kDefaultHarnessClips : kDefaultClips;
        rt.ammo = std::max(0.0f, static_cast<float>(clips) * a.stats.ammo);
        rt.ammo_type = link;
        rt.clip = a.stats.ammo;
        rt.full = rt.ammo;
        return;
    }
}

int WeaponSystem::equip(Unit& u) {
    std::vector<TypeId> list;
    const TypeEntry* e = catalog_.entry(u.type);
    if (e && valid_type(e->default_weapon)) {
        list.push_back(e->default_weapon);  // Katalog +0x10 (unit_apply_type_rows_4b0420)
    } else if (const AttrRecord* r = attr_.find(u.type)) {
        for (const TypeId link : r->links)  // Kinder mit Flag 0x8: Waffe des Bugs (Typ 26 -> Klaue 148)
            if (const AttrRecord* l = attr_.find(link); l && (l->flags & kFlagWeapon) != 0) {
                list.push_back(link);
                break;
            }
    }
    return equip(u, list);
}

int WeaponSystem::equip(Unit& u, std::span<const TypeId> weapons, bool harness) {
    u.weapons = {};
    u.active_weapon = 0;
    harness = harness || carries_harness_clips(u.type);  // id_class_41fae0: Anzüge und Pioniere
    UnitSlots& s = units_[u.id];
    s = UnitSlots{};
    s.seen_serial = u.order.serial;
    int n = 0;
    for (const TypeId t : weapons) {
        if (n >= kWeaponSlots) break;
        if (!valid_type(t) || !attr_.find(t)) continue;
        u.weapons[static_cast<size_t>(n)] = make_weapon(t, harness);
        s.slots[static_cast<size_t>(n)] = make_runtime(t, harness);
        ++n;
    }
    return n;
}

// Abfragen

float WeaponSystem::attack_range(const Unit& u) const {
    const int slot = active_slot(u);
    return slot < 0 ? 0.0f : std::max(0.0f, u.weapons[static_cast<size_t>(slot)].range - rules_.in_range_margin);
}

bool WeaponSystem::no_sight(const Unit& u) const {
    const int slot = active_slot(u);
    const WeaponRuntime* rt = slot < 0 ? nullptr : runtime(u.id, slot);
    return rt && (rt->last_check & FireNoSight) != 0;
}

int WeaponSystem::active_slot(const Unit& u) {
    if (u.active_weapon >= 0 && u.active_weapon < kWeaponSlots &&
        u.weapons[static_cast<size_t>(u.active_weapon)].type != kNoType)
        return u.active_weapon;
    for (int i = 0; i < kWeaponSlots; ++i)
        if (u.weapons[static_cast<size_t>(i)].type != kNoType) return i;
    return -1;
}

bool WeaponSystem::halted(UnitId id) const {
    auto it = units_.find(id);
    if (it == units_.end()) return false;
    const UnitSlots& s = it->second;
    return s.halted || s.down_left > 0.0f || s.swing.active || s.flinch_left > 0.0f || s.head == TankerHead::Lowering ||
           s.head == TankerHead::Aborting;
}

bool WeaponSystem::down(UnitId id) const {
    auto it = units_.find(id);
    return it != units_.end() && it->second.down_left > 0.0f;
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

float WeaponSystem::sight_factor(const Unit& target) {
    // Antwort auf 0x250: Terraner +0x68 (Tarnung 0.5, sonst 1.0), Klappziele 1.0 (0x473b10 +0x48).
    if (target.unseen) return 0.0f;                                     // cloak of the MISt (game/cloak.h)
    if (target.shadowed && !target.cloaked) return kShadowSightFactor;  // psychic shadow (game/psychic.h)
    return target.behaviour == Behaviour::Stealth ? kStealthSightFactor : 1.0f;
}

TypeId WeaponSystem::active_weapon(const Unit& u) {
    const int slot = active_slot(u);
    return slot < 0 ? kNoType : u.weapons[static_cast<size_t>(slot)].type;
}

// Waffe in der Hand

void WeaponSystem::switch_weapon(Unit& u, int slot) {
    if (slot < 0 || slot == active_slot(u)) return;
    u.active_weapon = slot;
    ++counters_.switches;
}

int WeaponSystem::best_ordinary_slot(const Unit& u, const UnitSlots& s) {
    int last_resort = -1;
    for (int i = 0; i < kWeaponSlots; ++i) {
        const TypeId t = u.weapons[static_cast<size_t>(i)].type;
        if (t == kNoType || is_special_weapon(t)) continue;
        if (t == kLastResortWeaponType) {
            last_resort = i;
            continue;
        }
        if (loaded(s.slots[static_cast<size_t>(i)])) return i;
    }
    return last_resort;
}

int WeaponSystem::next_loaded_slot(const Unit& u, const UnitSlots& s, int from) {
    int last_resort = -1;
    for (int k = 1; k < kWeaponSlots; ++k) {
        const int i = (from + k) % kWeaponSlots;
        const TypeId t = u.weapons[static_cast<size_t>(i)].type;
        if (t == kNoType || t == 0xc0) continue;
        if (t == kLastResortWeaponType) {
            last_resort = i;
            continue;
        }
        if (loaded(s.slots[static_cast<size_t>(i)])) return i;
    }
    return last_resort;
}

void WeaponSystem::update_weapon_in_hand(Unit& u, UnitSlots& s) {
    if (u.kind != UnitKind::Soldier) return;
    int slot = active_slot(u);
    // Ein neuer Befehl löscht "getroffen" (Nachricht 0x266 in 0x413930: +0x6c = 0) und damit das Anhalten.
    if (u.order.serial != s.seen_serial) {
        s.seen_serial = u.order.serial;
        s.hit = false;
    }
    // 0x219 (entry_c8_message_413930): getroffen merken (+0x6c); eine Sonderwaffe in der Hand weicht einer
    // gewöhnlichen (Bit 0x100 in +0x2c, alte Waffe in +0x24).
    if (u.last_hit_tick != s.seen_hit_tick) {
        s.seen_hit_tick = u.last_hit_tick;
        s.hit = true;
        if (s.switched_from < 0 && is_special_weapon(u.weapons[static_cast<size_t>(slot)].type)) {
            const int better = best_ordinary_slot(u, s);
            if (better >= 0) {
                s.switched_from = slot;
                switch_weapon(u, better);
                slot = better;
            }
        }
    }
    // Berserker feuern von selbst keine Sonderwaffe und greifen zur gewöhnlichen (cmd_target_step_4241d0).
    if (u.behaviour == Behaviour::Berserk && u.order.kind != OrderKind::Attack &&
        is_special_weapon(u.weapons[static_cast<size_t>(slot)].type)) {
        const int better = best_ordinary_slot(u, s);
        if (better >= 0) {
            switch_weapon(u, better);
            slot = better;
        }
    }
    // Leere Waffe: die nächste mit Munition (cmd_target_step_4241d0 bei Bit 0x10 oder 0x248 = 0).
    if (!loaded(s.slots[static_cast<size_t>(slot)])) switch_weapon(u, next_loaded_slot(u, s, slot));
}

void WeaponSystem::update_halt(const UnitList& units, Unit& u, UnitSlots& s, const Unit* target) {
    // dispatch_by_mode64_429e90: in Tarnung und Normal hält an, wer getroffen wurde (+0x6c) und sein Ziel in Reichweite
    // hat (range_flag_update_4235f0: Abstand unter RANGE - 2); in Angriffslust, wer ein Ziel unter 12 m in Reichweite
    // hat. Berserker stürmen weiter. Strukturen sind Ziele wie alle anderen (keine Ausnahme im Original).
    // ABWEICHUNG (Audit nach Welle 9): In jedem Modus nur mit freier Sicht. Das Original verlangt sie nur in
    // Angriffslust (cmd_target_step_4241d0 liefert 3 ohne Sicht); in Tarnung und Normal bliebe ein Soldat hinter einer
    // Wand stehen, ohne zu schießen.
    bool halt = false;
    if (target && u.kind == UnitKind::Soldier && u.order.kind == OrderKind::Move &&
        !is_special_weapon(active_weapon(u))) {
        const int mode = original_mode(u.behaviour);
        const vec3 d = target->position - u.position;
        const float d2 = dot(d, d);
        const float range = attack_range(u);
        const bool in_range = d2 < range * range;
        // On a route the soldier stops for every target close by, in any mode (order 5 of 0x424f70; not bug holes).
        // Attack-move does the same at any distance in reach: at a bug hole he would stand until his ammo is gone.
        const bool engage = (u.order.attack_move || (u.order.route && d2 < kRouteEngage * kRouteEngage)) &&
                            target->type != units::kBugholeType;
        halt = in_range &&
               ((mode <= 1 && s.hit) || (mode == 2 && d2 < rules_.aggressive_engage * rules_.aggressive_engage) ||
                engage) &&
               !sight_blocked(units, {muzzle_of(u), aim_point(*target), u.id, target->id});
    }
    if (halt) {
        if (!s.halted) ++counters_.halts;
        if (u.state == UnitState::Idle || u.state == UnitState::Moving) u.state = UnitState::Attacking;
    } else if (s.halted && u.state == UnitState::Attacking && moving_order(u)) {
        u.state = UnitState::Moving;
    }
    s.halted = halt;
}

// Die Flamme des Tankers läuft nur mit erhobenem Kopf (+0x194 == 2). Laufen senkt ihn (Nachricht 0x215 in den
// Zuständen 1, 2 und 6, 0x44de05), so lange steht der Tanker; kommt in dieser Zeit wieder ein Angriff, flammt er
// sofort. ABWEICHUNG: Ein abgebrochenes Heben senkt die volle Zeit (Original: ab der erreichten Haltung).
void WeaponSystem::update_head(const Unit& u, UnitSlots& s, const Unit* target, float dt) {
    if (s.head_left > 0.0f) {
        s.head_left -= dt;
        if (s.head_left <= 1e-4f) {
            s.head_left = 0.0f;
            s.head = s.head == TankerHead::Raising ? TankerHead::Up : TankerHead::Down;
        }
    }
    const float range = u.weapons[static_cast<size_t>(active_slot(u))].range;
    const bool attack = target && length(aim_point(*target) - muzzle_of(u)) <= range;
    const bool walk = target ? !attack : moving_order(u);
    if (attack && s.head == TankerHead::Down) {
        s.head = TankerHead::Raising;
        s.head_left = kTankerHeadUpSeconds;
    } else if (attack && s.head == TankerHead::Lowering) {
        s.head = TankerHead::Up;
        s.head_left = 0.0f;
    } else if (walk && (s.head == TankerHead::Up || s.head == TankerHead::Raising)) {
        s.head = s.head == TankerHead::Up ? TankerHead::Lowering : TankerHead::Aborting;
        s.head_left = kTankerHeadDownSeconds;
    }
}

bool WeaponSystem::valid_target(const Unit& a, const Unit& b, TargetChoice choice) const {
    if (!b.alive() || b.has(UnitHidden)) return false;
    // Vermutet: Gegner sind die Einheiten der anderen Partei (Maske aus Nachricht 0x123 gegen Objekt +0x14).
    if (!units::hostile(a, b)) return false;
    if (b.kind == UnitKind::Object) return false;                // Objekte ohne Typ (Käfig) sind keine Ziele
    if (is_pop_target(b) && !target_raised(b.id)) return false;  // abgeklappt: ohne Flag 0x400000 (vermutet)
    // cmd_allowed_for_type_429d40 (seit Welle 8): erste Waffe gegen Typ des Ziels, gefangene Bugs nie. Im Original nur
    // in der Zielwahl ohne Befehl (target_find_nearest_423260); für Befehle vermutet gleich (das Fanggewehr hat auf
    // einem Wanzenloch keine Wirkung, ein gefangener Bug ist mit Befehl die Anforderung des Fangschiffs, siehe tick).
    if (!weapon_may_target(active_weapon(a), b.type, projectiles_.captured(b.id))) return false;
    if (choice == TargetChoice::Ordered) return true;
    if (!type_selectable(b.type) || type_scenery(b.type)) return false;
    // target_find_nearest_423260: in den Modi 0 und 1 nicht die Typen 0x10 und 0x1b (field1c_not_10_1b).
    if (original_mode(a.behaviour) < 2 && (b.type == 0x10 || b.type == 0x1b)) return false;
    return true;
}

vec3 WeaponSystem::muzzle_of(const Unit& u) {
    return u.position + vec3{0.0f, 0.0f, kMuzzleHeight};
}

vec3 WeaponSystem::aim_point(const Unit& u) const {
    // locator_resolve_checked_42d5d0: ohne Ort am Modell Nachricht 0x24d; Klappziele antworten mit Lage + 2.5
    // (0x473b10). Andere Einheiten: Mitte der Höhe (vermutet, im Original ein Ort des Modells).
    if (is_pop_target(u)) return u.position + vec3{0.0f, 0.0f, kPopTargetAimHeight};
    return u.position + vec3{0.0f, 0.0f, u.height * 0.5f};
}

bool WeaponSystem::world_blocks(const vec3& from, const vec3& to, const Unit* aim, float len) const {
    // fn_4a6340: Das Kartenobjekt eines Ziels ohne eigenes Modell (Schneehügel) gehört zum Ziel (Knoten +0xc8 = Ziel)
    // und versperrt nicht; ohne diese Regel stand der Hügel selbst in der Sicht (C2M1: Flamme auf Hügel 14).
    const units::StructureWithoutModel* own = aim && own_ray_ ? units::structure_without_model(aim->type) : nullptr;
    if (own && (own->reason != units::NoModelReason::MapObject || own->map_object.empty())) own = nullptr;
    if (ray_ || own) {
        // 13.40 b (bleibt): Ein Treffer der Welt innerhalb des Radius des Ziels versperrt nicht. fn_4a6340 gibt
        // "sichtbar" zurück, wenn der erste Treffer im Kugelbaum das Ziel selbst ist (Knoten +0xc8 = Ziel); der Rand
        // eines Wanzenlochs (Radius 5 m) gehört hier zur Karte statt zur Einheit (Lauf C1M2: Loch 4 von keinem Platz
        // sichtbar).
        const float slack = std::max(0.05f, aim ? aim->radius : 0.0f);
        const auto d = own ? own_ray_(from, to, own->map_object, aim->position) : ray_(from, to);
        return d && *d < len - slack;  // ray_vs_bounds_54a280 / Kartenobjekte
    }
    return false;
}

namespace {

// Most units are nowhere near a line: tested before the mesh lookup.
bool near_line(units::UnitBodies* bodies, const Unit& u, const vec3& from, const vec3& to) {
    constexpr float kAnyHeight = std::numeric_limits<float>::infinity();
    return !bodies || segment_cylinder(from, to, {u.position, bodies->reach(u), -kAnyHeight, kAnyHeight});
}

std::optional<float> meet(const HitMesh* mesh, const Unit& u, const vec3& from, const vec3& to) {
    if (!mesh) return segment_cylinder(from, to, units::body_cylinder(u));
    return segment_mesh(*mesh, world_to_unit_model(from, u.position, u.yaw),
                        world_to_unit_model(to, u.position, u.yaw));
}

}  // namespace

std::optional<float> WeaponSystem::body_hit(const Unit& u, const vec3& from, const vec3& to) const {
    if (!near_line(bodies_.get(), u, from, to)) return std::nullopt;
    return meet(bodies_ ? bodies_->mesh(u) : nullptr, u, from, to);
}

bool WeaponSystem::sight_blocked(const UnitList& units, const Sightline& line) const {
    const prof::Scope zone(prof::Zone::SightCheck);
    const vec3 from = line.from;
    const vec3 to = line.to;
    const UnitId shooter = line.shooter;
    const UnitId target = line.target;
    const float len = length(to - from);
    const Unit* aim = units.find(target);
    if (world_blocks(from, to, aim, len)) return true;
    // fn_4a6340: trifft der Strahl im Kugelbaum (Maske 0x5ad720 = alle) zuerst ein Objekt, das nicht das Ziel ist, ist
    // die Sicht versperrt; Einheiten mit den Dreiecken ihres Modells (fn_548fb0).
    bool blocked = false;
    // A body in the grid reaches at most kWideRadius beyond its position.
    constexpr float kPad = UnitIndex::kWideRadius;
    const IndexBox box{std::min(from.x, to.x) - kPad, std::min(from.y, to.y) - kPad, std::max(from.x, to.x) + kPad,
                       std::max(from.y, to.y) + kPad};
    index_.each_in(units, box, std::nullopt, [&](const Unit& u) {
        if (blocked || u.id == shooter || u.id == target || !u.alive() || u.has(UnitHidden)) return;
        if (u.kind == UnitKind::Object) return;
        if (is_pop_target(u) && !target_raised(u.id)) return;
        if (!near_line(bodies_.get(), u, from, to)) return;
        const HitMesh* mesh = bodies_ ? bodies_->mesh(u) : nullptr;
        // ABWEICHUNG (nur ohne Modell; 13.40 a): Wer auf der Fläche eines Wanzenlochs steht, versperrt die Sicht auf
        // das Loch nicht. Arbeiter-Bugs stehen genau darauf (Lauf C1M2), und das Loch hat keinen Beweger, der sie
        // wegschiebt.
        if (!mesh && aim && aim->kind == UnitKind::Structure) {
            const float ox = aim->position.x - u.position.x, oy = aim->position.y - u.position.y;
            const float r = std::max(u.radius, aim->radius);
            if (ox * ox + oy * oy <= r * r) return;
        }
        blocked = meet(mesh, u, from, to).has_value();
    });
    return blocked;
}

// Zielwahl und Feuern

std::optional<UnitId> WeaponSystem::fixed_target(UnitList& units, Unit& u) const {
    // Heilen und Reparatur ersetzen die Zielsuche (Befehle 0xe und 0xf in unit_command_update_424f70).
    if (game::units::is_treatment(u.order.kind)) return kNoUnit;
    if (u.order.kind == OrderKind::Attack) {
        if (u.order.target == kNoUnit) return kNoUnit;  // ABWEICHUNG: Angriff auf den Boden ist nicht umgesetzt
        Unit* t = units.find(u.order.target);
        if (!t || !t->alive()) {
            // unit_command_update_424f70 Fall 1: Ziel tot (0x21c == 1) oder weg: Befehl beenden
            // (entry_pop_last_49afd0).
            u.order.kind = OrderKind::None;
            u.order.target = kNoUnit;
            return kNoUnit;
        }
        return valid_target(u, *t, TargetChoice::Ordered) ? t->id : kNoUnit;
    }
    if (u.kind == UnitKind::Bug) {
        // Bugs wählen ihr Ziel in der KI (ai/bug_ai schreibt target); hier nur prüfen.
        const Unit* t = units.find(u.target);
        return t && valid_target(u, *t, TargetChoice::Ordered) ? t->id : kNoUnit;
    }
    return std::nullopt;
}

struct WeaponSystem::TargetScan {
    UnitId best = kNoUnit;
    bool old_seen = false;
};

UnitId WeaponSystem::choose_target(UnitList& units, Unit& u, UnitSlots& s, int mode) {
    if (const std::optional<UnitId> fixed = fixed_target(units, u)) return *fixed;
    // target_find_nearest_423260: Gegner in RANGE des Trägers mal Sichtfaktor des Gegners, der nächste. Das bisherige
    // Ziel bleibt nur in Berserker oder während der Haltezeit +0x84; jede Wahl außerhalb davon setzt sie auf 0,4 s.
    // target_find_nearest_423260 kennt keine Ausnahme für ein verdecktes Ziel: Das bisherige bleibt nach den Regeln
    // oben, sonst gewinnt das nächste, auch wenn eine Wand dazwischen steht.
    // ABWEICHUNG (13.40 c, nur ohne Modelle): Konnte der letzte Versuch das bisherige Ziel nicht treffen (keine
    // Sichtlinie, außer Reichweite, zu nah), geht ein anderes erfasstes vor, weil der Rumpfzylinder mehr verdeckt als
    // die Dreiecke des Originals (Lauf C1M2: verdecktes Wanzenloch als Ziel, während ein Krieger im Team angriff).
    const int slot = active_slot(u);
    const bool hidden_target =
        !bodies_ && u.target != kNoUnit && slot >= 0 &&
        (s.slots[static_cast<size_t>(slot)].last_check & (FireNoSight | FireOutOfRange | FireTooClose)) != 0;
    const bool keep = (mode == 3 || s.retain > 0.0f) && !hidden_target;
    const TargetScan scan = scan_targets(units, u, keep, hidden_target);
    UnitId best = scan.best;
    const bool old_seen = scan.old_seen;
    if (best == kNoUnit && old_seen) best = u.target;
    if (!old_seen) s.hit = false;  // +0x6c = 0, wenn das bisherige Ziel nicht mehr erfasst ist
    if (best == kNoUnit)
        s.retain = -1.0f;
    else if (mode != 3 && s.retain <= 0.0f)
        s.retain = static_cast<float>(rules_.retain_seconds);
    if (best == kNoUnit || !moving_order(u)) return best;
    // Unterwegs (dispatch_by_mode64_429e90): Tarnung nur in 7.5 m, Angriffslust in 12 m, sonst jeder erfasste Gegner.
    const Unit* t = units.find(best);
    const vec3 d = t->position - u.position;
    const float d2 = dot(d, d);
    if (u.order.route) return d2 < kRouteEngage * kRouteEngage ? best : kNoUnit;  // every mode, 0x424f70 case 5
    if (u.order.attack_move) return best;
    if (mode == 0 && !(d2 < rules_.stealth_engage * rules_.stealth_engage)) return kNoUnit;
    if (mode == 2 && !(d2 < rules_.aggressive_engage * rules_.aggressive_engage)) return kNoUnit;
    return best;
}

// keep: das bisherige Ziel bleibt, wenn erfasst; hidden: es geht nur vor, wenn kein anderes erfasst ist.
WeaponSystem::TargetScan WeaponSystem::scan_targets(const UnitList& units, const Unit& u, bool keep,
                                                    bool hidden) const {
    const prof::Scope zone(prof::Zone::TargetSearch);
    const float sight = projectiles_.values_of(u).sight_range;
    TargetScan scan;
    float best_d2 = 1e17f;  // ohne Ziel 1e17 (target_find_nearest_423260)
    bool kept = false;
    // Only hostile units count: leave the own side out already in the index, except for arena fighters.
    const std::optional<Side> own = u.targets_consorts ? std::nullopt : std::optional<Side>(allegiance(u));
    index_.each_in(units, IndexBox::around(u.position, sight), own, [&](const Unit& c) {
        if (kept || !valid_target(u, c, TargetChoice::Free)) return;
        const vec3 d = c.position - u.position;
        const float d2 = dot(d, d);
        const float r = sight * sight_factor(c);
        if (!(d2 < r * r)) return;
        if (c.id == u.target) {
            scan.old_seen = true;
            if (keep) {
                scan.best = c.id;
                kept = true;
                return;
            }
            if (hidden) return;  // nur, wenn kein anderes Ziel erfasst ist
        }
        if (d2 < best_d2) {
            scan.best = c.id;
            best_d2 = d2;
        }
    });
    return scan;
}

void WeaponSystem::engage(const Step& step, Unit& u, UnitSlots& s) {
    UnitList& units = step.units;
    const uint64_t tick = step.tick;
    update_weapon_in_hand(u, s);
    const UnitId tid = choose_target(units, u, s, original_mode(u.behaviour));
    // target_find_nearest_423260: neues oder verlorenes Ziel gibt die weggesteckte Sonderwaffe zurück.
    if (s.switched_from >= 0 && (tid == kNoUnit || tid != u.target)) {
        switch_weapon(u, s.switched_from);
        s.switched_from = -1;
    }
    u.target = tid;
    const int slot = active_slot(u);
    Unit* t = tid != kNoUnit ? units.find(tid) : nullptr;
    update_halt(units, u, s, t);
    if (s.slots[static_cast<size_t>(slot)].class_id == kTankerFlameClass) update_head(u, s, t, step.dt);
    // Sonderwaffen feuern bei Soldaten nur auf einen Befehl (cmd_target_step_4241d0).
    // Wer ein Geschütz bedient, feuert die eigene Waffe nicht (Fälle 0x2f, 0x35 nur bei +0x1ec < 1).
    // With micro rockets ordered he walks into reach without firing, as the flag 0x200 path of the original does.
    const bool held = u.order.kind == OrderKind::Man || u.order.kind == OrderKind::MicroRockets ||
                      (u.kind == UnitKind::Soldier && u.order.kind != OrderKind::Attack &&
                       is_special_weapon(u.weapons[static_cast<size_t>(slot)].type));
    if (t) {
        if (!held && !s.swing.active) {
            fire(step, u, slot, *t);
            // Ein Befehl mit einer Sonderwaffe gilt für einen Schuss: Nach dem Treffer (Rückgabe 1 von 0x23b)
            // verwirft unit_command_update_424f70 den Befehl (Fall 1 mit Bit 0x1000 in +0x2c).
            const WeaponRuntime& shot = s.slots[static_cast<size_t>(slot)];
            if (u.kind == UnitKind::Soldier && u.order.kind == OrderKind::Attack &&
                is_special_weapon(u.weapons[static_cast<size_t>(slot)].type) && shot.last_check == 0 &&
                shot.last_fire_tick == tick) {
                u.order.kind = OrderKind::None;
                u.order.target = kNoUnit;
            }
        }
        s.engaged = true;
        if (!held && !moving_order(u) && u.state == UnitState::Idle) u.state = UnitState::Attacking;
    } else if (s.engaged) {
        s.engaged = false;
        if (u.state == UnitState::Attacking) u.state = UnitState::Idle;
    }
    const WeaponRuntime& rt0 = s.slots[static_cast<size_t>(slot)];
    if (u.anim == UnitAnim::Fire && !s.swing.active && tick > rt0.last_fire_tick + kFireAnimTicks)
        u.set_anim(UnitAnim::Idle, tick);
}

void WeaponSystem::tick(UnitList& units, EventQueue& events, const FrameTime& time, uint64_t tick) {
    const prof::Scope zone(prof::Zone::Weapons);
    last_units_ = &units;
    last_tick_ = tick;
    const float dt = static_cast<float>(time.seconds_avg);
    tick_bursts(units, events, dt, tick);
    charge_.tick({units, events, attr_, catalog_, projectiles_, dt, tick});
    pounce_strikes({units, events, attr_, catalog_, projectiles_, dt, tick});
    burning_ground_.tick({units, events, projectiles_, time.seconds_avg, tick});
    apply_reactions(units, tick);  // Treffer der Geschosse (Phase A)
    tick_pop_targets(units, events, dt, tick);
    tick_ammo_dumps(units, dt);
    const Step step{units, events, dt, tick};
    index_.build(units, [this](const Unit& u) { return bodies_ ? bodies_->reach(u) : units::body_cylinder(u).radius; });
    units.for_each([&](Unit& u) { tick_unit(step, u); });
    index_.clear();  // the turrets test sight after the units have moved on
}

void WeaponSystem::tick_unit(const Step& step, Unit& u) {
    UnitList& units = step.units;
    const uint64_t tick = step.tick;
    if (!u.alive()) return;
    if (projectiles_.captured(u.id)) {
        hold_captured(u, tick);  // ein gefangener Bug greift nicht an
        return;
    }
    // Befehl auf einen gefangenen Bug: Anforderung des Fangschiffs. Vermutet: command_buttons_update_4a98f0 Modus 9
    // mit dem Bug als Ziel (+0x6c) ist der Befehl der Maus auf ihn (0x24c ungleich 0, dann dispatch_f13_493a30).
    if (u.side == Side::Human && u.order.kind == OrderKind::Attack && u.order.target != kNoUnit &&
        projectiles_.captured(u.order.target)) {
        request_pickup(units, step.events, u.order.target);
        u.order.kind = OrderKind::None;
        u.order.target = kNoUnit;
    }
    if (u.emerge_left != 0.0f) return;  // tanker still coming out of its hole
    if (active_slot(u) < 0) {
        // Engineer and medic are knocked down like any soldier and have to get up again (RST-5645).
        if (auto it = units_.find(u.id); it != units_.end()) update_reaction(step, u, it->second);
        return;
    }
    UnitSlots& s = units_[u.id];
    advance_runtimes(u, s, step.dt);
    if (u.airborne) {
        strike_from_air(step, u);
        return;
    }

    if (s.retain > 0.0f) s.retain -= step.dt;  // unit_command_update_424f70: +0x84 -= Bildzeit
    // Liegen und Zucken (Zustand 6/7 bzw. 9/10): kein Ziel, kein Schuss, kein Drehen.
    if (update_reaction(step, u, s) && u.id != scope_user_ && !u.possessed) {
        engage(step, u, s);
        apply_reactions(units, tick);  // Treffer dieser Einheit wirken sofort
    }
    show_slots(u, s, step.dt);
}

void WeaponSystem::advance_runtimes(const Unit& u, UnitSlots& s, float dt) const {
    // Waffen, die nicht über equip kamen (anderer Weg des Anlegens): Laufzeit aus dem Typ nachholen.
    for (int i = 0; i < kWeaponSlots; ++i) {
        const WeaponState& w = u.weapons[static_cast<size_t>(i)];
        WeaponRuntime& rt = s.slots[static_cast<size_t>(i)];
        if (w.type == kNoType) continue;
        if (rt.class_id < 0 && rt.interval == 0.0f && rt.ammo < 0.0f && rt.ammo_per_shot == 0.0f) {
            rt = make_runtime(w.type);
            if (w.ammo >= 0) rt.ammo = static_cast<float>(w.ammo);
        }
        // 0x213 der Waffe: Zeit seit dem Schuss += frame_seconds_avg.
        rt.since_shot += dt;
    }
}

void WeaponSystem::forget(UnitId id) {
    units_.erase(id);
    pops_.erase(id);
    std::erase_if(bursts_, [id](const Burst& b) { return b.bomber == id; });
    dumps_.erase(id);
    delivered_.erase(id);
    projectiles_.forget(id);
    for (auto it = pending_.begin(); it != pending_.end();) it = it->second == id ? pending_.erase(it) : std::next(it);
}

}  // namespace restta::game
