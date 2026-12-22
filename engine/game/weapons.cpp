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
#include "game/weapons.h"

#include "core/log.h"
#include "game/units/unit_anim_table.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <string>

namespace restta::game {

using namespace units;

namespace {

// Vermutet: Mündung 1.2 m über der Lage (im Original Ort "g" des Waffenmodells, 0x561128, an der Hand des Trägers).
constexpr float kMuzzleHeight = 1.2f;
// Takt einer Nahkampfwaffe ohne Eintrag in bug_timing (keine in den Daten).
constexpr float kMeleeIntervalSeconds = 1.0f;
// ABWEICHUNG (nur ohne Modelle, sonst gelten die Dreiecke wie in fn_4a6340): Halbbreite des Rumpfzylinders, der die
// Sicht versperrt, aus den Modellen gemessen (Test "game: Sicht Rumpf der Modelle"): Soldaten fest, Bugs nach ihrer
// Größe, weil ihre Modelle mit SIZE geladen werden.
constexpr float kSoldierBodyHalfWidth = 0.3f;
constexpr float kOtherBodyHalfWidthPerRadius = 0.75f;
// Feueranimation bleibt so viele Ticks nach dem letzten Schuss stehen (vermutet).
constexpr uint64_t kFireAnimTicks = 10;
// Munitionsdepot (Integration Welle 9, Nachbau src/re/game/text_46.cpp unit_refill_in_range_46d0d0 und
// entry_be_message_46d730): Klasse 0xbe, Reichweite SIZE des Depots plus 4,5 m (0x55c718) im Raum.
constexpr int32_t kAmmoDumpClass = 0xbe;
constexpr float kRefillReach = 4.5f;

const char* mode_name(Behaviour b) {
    switch (b) {
        case Behaviour::Normal:
            return "Normal";
        case Behaviour::Stealth:
            return "Stealth";
        case Behaviour::Aggressive:
            return "Aggressive";
        case Behaviour::Berserk:
            return "Berserk";
    }
    return "?";
}

vec3 facing_of(const Unit& u) {
    return {std::cos(u.yaw), std::sin(u.yaw), 0.0f};
}

bool moving_order(const Unit& u) {
    return u.order.kind == OrderKind::Move || u.order.kind == OrderKind::Follow;
}

// Typen, die target_find_nearest_423260 nie wählt: (Typ < 0x1d oder (Typ > 0x1e und Typ != 0x2d)) muss gelten.
bool type_selectable(TypeId t) {
    const uint32_t u = static_cast<uint32_t>(t);
    return u < 0x1d || (u > 0x1e && u != 0x2d);
}
// is_33_36_or_39_3b_4a5730: Kulissenobjekte 0x33 bis 0x36 und 0x39 bis 0x3b werden ohne Auftrag nicht gewählt.
bool type_scenery(TypeId t) {
    return (t >= 0x33 && t <= 0x36) || (t >= 0x39 && t <= 0x3b);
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

WeaponSystem::WeaponSystem(const TypeCatalog& catalog, const AttrTable& attr, const WeaponMods& mods, MsvcRand& rng,
                           ProjectileSystem& projectiles, RayTest ray)
    : catalog_(catalog), attr_(attr), mods_(mods), rng_(rng), projectiles_(projectiles), ray_(std::move(ray)) {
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
    switch (c.cooldown) {
        case CooldownRule::Spd:
            rt.interval = r.stats.spd;
            break;  // 0x462c80: Waffe +0x90
        case CooldownRule::InverseSpd:
            // 0x468f70: g_volume_max / Waffe +0x90. ABWEICHUNG: SPD 0 ergäbe Division durch 0 (Takt unendlich, die
            // Waffe schösse nie); hier dann jeder Tick.
            rt.interval = r.stats.spd > 0.0f ? 1.0f / r.stats.spd : 0.0f;
            break;
        case CooldownRule::Never:
            rt.interval = 0.0f;
            break;
        case CooldownRule::None: {
            const BugTiming* t = bug_timing(weapon);
            rt.interval = t && t->swing_seconds >= 0.0
                              ? static_cast<float>(swing_seconds(*t, r.stats.spd) + t->pause_seconds)
                              : kMeleeIntervalSeconds;
            break;
        }
    }
    rt.since_shot = rt.interval;  // beim Anlegen (Nachricht 1) steht +0x08 auf dem Takt: sofort bereit
    rt.ammo_per_shot = r.stats.ammo;
    rt.ammo = -1.0f;
    if (c.kind != FireKind::Melee && c.kind != FireKind::Spit && c.kind != FireKind::Phlegm &&
        rt.class_id != kRevolverClass) {
        // Munition als Kind der Waffe (Verweis mit Flag 0x40, uniman_create_unit_497420); Inhalt je Magazin = AMMO der
        // Munition (+0x98 des Munitionsobjekts), Zahl der Magazine NumClips bzw. NumHarnessClips der Waffe (vermutet:
        // entry_consume_dispatch_113_42e050 legt bei leerem Magazin das nächste an).
        for (const TypeId link : r.links) {
            const AttrRecord& a = attr_[link];
            if (a.id >= 0 && (a.flags & kFlagAmmo) != 0) {
                // mode_value_42e260: ohne Angabe 5 bzw. 10 Magazine.
                int clips = harness ? r.num_harness_clips : r.num_clips;
                if (clips <= 0) clips = harness ? kDefaultHarnessClips : kDefaultClips;
                rt.ammo = std::max(0.0f, static_cast<float>(clips) * a.stats.ammo);
                rt.ammo_type = link;
                rt.clip = a.stats.ammo;
                rt.full = rt.ammo;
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
        for (const TypeId link : r->links)  // Kinder mit Flag 0x8: Waffe des Bugs (Typ 26 -> Klaue 148)
            if (const AttrRecord* l = attr_.find(link); l && (l->flags & kFlagWeapon) != 0) {
                list.push_back(link);
                break;
            }
    }
    return equip(u, list, false);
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
    return slot < 0 ? 0.0f : std::max(0.0f, u.weapons[static_cast<size_t>(slot)].range - kInRangeMargin);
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

float WeaponSystem::sight_factor(const Unit& target) const {
    // Antwort auf 0x250: Terraner +0x68 (Tarnung 0.5, sonst 1.0), Klappziele 1.0 (0x473b10 +0x48).
    return target.behaviour == Behaviour::Stealth ? kStealthSightFactor : 1.0f;
}

TypeId WeaponSystem::active_weapon(const Unit& u) const {
    const int slot = active_slot(u);
    return slot < 0 ? kNoType : u.weapons[static_cast<size_t>(slot)].type;
}

// Waffe in der Hand

void WeaponSystem::switch_weapon(Unit& u, int slot) {
    if (slot < 0 || slot == active_slot(u)) return;
    u.active_weapon = slot;
    ++counters_.switches;
}

namespace {
// Wort der Flugbahn in der Ausgabe des Debug-Befehls "weapons".
const char* flight_name(ProjectileFlight flight) {
    switch (flight) {
        case ProjectileFlight::Straight:
            return "gerade";
        case ProjectileFlight::Ballistic:
            return "bogen";
        case ProjectileFlight::Homing:
            return "netz";
        case ProjectileFlight::Plasma:
            return "plasma";
        case ProjectileFlight::Rocket:
            return "rakete";
        case ProjectileFlight::Spit:
            return "spucke";
    }
    return "";
}
bool loaded(const WeaponRuntime& rt) {
    return rt.ammo < 0.0f || rt.ammo > 0.0f;
}  // Antwort auf 0x248
}  // namespace

int WeaponSystem::best_ordinary_slot(const Unit& u, const UnitSlots& s) const {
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

int WeaponSystem::next_loaded_slot(const Unit& u, const UnitSlots& s, int from) const {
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
        halt = in_range && ((mode <= 1 && s.hit) || (mode == 2 && d2 < kAggressiveEngageSq)) &&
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

bool WeaponSystem::valid_target(const Unit& a, const Unit& b, bool explicit_order) const {
    if (!b.alive() || b.has(UnitHidden)) return false;
    // Vermutet: Gegner sind die Einheiten der anderen Partei (Maske aus Nachricht 0x123 gegen Objekt +0x14).
    if (!units::hostile(a, b)) return false;
    if (b.kind == UnitKind::Object) return false;                // Objekte ohne Typ (Käfig) sind keine Ziele
    if (is_pop_target(b) && !target_raised(b.id)) return false;  // abgeklappt: ohne Flag 0x400000 (vermutet)
    // cmd_allowed_for_type_429d40 (seit Welle 8): erste Waffe gegen Typ des Ziels, gefangene Bugs nie. Im Original nur
    // in der Zielwahl ohne Befehl (target_find_nearest_423260); für Befehle vermutet gleich (das Fanggewehr hat auf
    // einem Wanzenloch keine Wirkung, ein gefangener Bug ist mit Befehl die Anforderung des Fangschiffs, siehe tick).
    if (!weapon_may_target(active_weapon(a), b.type, projectiles_.captured(b.id))) return false;
    if (explicit_order) return true;
    if (!type_selectable(b.type) || type_scenery(b.type)) return false;
    // target_find_nearest_423260: in den Modi 0 und 1 nicht die Typen 0x10 und 0x1b (field1c_not_10_1b).
    if (original_mode(a.behaviour) < 2 && (b.type == 0x10 || b.type == 0x1b)) return false;
    return true;
}

vec3 WeaponSystem::muzzle_of(const Unit& u) const {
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

bool WeaponSystem::sight_blocked(const UnitList& units, const Sightline& line) const {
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
    units.for_each([&](const Unit& u) {
        if (blocked || u.id == shooter || u.id == target || !u.alive() || u.has(UnitHidden)) return;
        if (u.kind == UnitKind::Object) return;
        if (is_pop_target(u) && !target_raised(u.id)) return;
        if (const HitMesh* mesh = bodies_ ? bodies_->mesh(u) : nullptr) {
            blocked = segment_mesh(*mesh, world_to_unit_model(from, u.position, u.yaw),
                                   world_to_unit_model(to, u.position, u.yaw))
                          .has_value();
            return;
        }
        // ABWEICHUNG (nur ohne Modell; 13.40 a): Wer auf der Fläche eines Wanzenlochs steht, versperrt die Sicht auf
        // das Loch nicht. Arbeiter-Bugs stehen genau darauf (Lauf C1M2), und das Loch hat keinen Beweger, der sie
        // wegschiebt.
        if (aim && aim->kind == UnitKind::Structure) {
            const float ox = aim->position.x - u.position.x, oy = aim->position.y - u.position.y;
            const float r = std::max(u.radius, aim->radius);
            if (ox * ox + oy * oy <= r * r) return;
        }
        const float body =
            u.kind == UnitKind::Soldier ? kSoldierBodyHalfWidth : u.radius * kOtherBodyHalfWidthPerRadius;
        blocked = segment_cylinder(from, to, {u.position, body, u.position.z, u.position.z + u.height}).has_value();
    });
    return blocked;
}

// Klappziele

PopTarget& WeaponSystem::pop(const Unit& u) {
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
            p.timer = 0.0;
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

int WeaponSystem::scale_targets(UnitList& units, TypeId type, float factor) const {
    int n = 0;
    units.for_each([&](Unit& u) {
        if (u.type != type || u.side != Side::Computer || !is_pop_target(u)) return;
        u.health *= factor;
        u.max_health *= factor;
        ++n;
    });
    return n;
}

void WeaponSystem::on_pop_target_hit(EventQueue& events, Unit& target, UnitId shooter, TypeId weapon) {
    // 0x219 an das Klappziel (0x473b10): passt die Waffe nicht zum Ziel, Nachricht 0x932 an die Mission. Blau (42) und
    // Rot (44) nehmen Leicht- und Smart-Gewehre (0xa7, 0xa8, 0xbe, 0xbf), Grün (43) die Raketen 0x53, 0x54. weapon ist
    // der Geschosstyp nach 0x473b10: der Typ der Waffe, deren Kennung die Quelle des Schadens ist (Suche in den
    // Waffenlisten +0xd0 aller Einheiten über 0x11b und list_find_by_id_423880), sonst 0x53 (Geschoss).
    // ORIGINAL: Der Schaden gilt auch bei falscher Waffe (fn_4a5280 wendet ihn vor 0x219 an); das Ziel fällt also auch
    // dann, die Mission bekommt nur zusätzlich 0x932. Test in test_weapons_combat.cpp.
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

void WeaponSystem::tick_pop_targets(UnitList& units, EventQueue& events, float dt, uint64_t tick) {
    events.read(event_cursor_, [&](const GameEvent& e) {
        if (e.kind == EventKind::ScriptSignal) {
            if (e.text == kSignalPopRaise) raise_targets(units, static_cast<TypeId>(e.a), e.b != 0, tick);
            if (e.text == kSignalPopEnable) enable_targets(units, static_cast<TypeId>(e.a), e.b != 0);
            if (e.text == kSignalPopScale) {
                const int n = scale_targets(units, static_cast<TypeId>(e.a), e.value);
                log::info("Klappziele Typ %d Gesundheit mal %.3f: %d", e.a, static_cast<double>(e.value), n);
            }
            return;
        }
        if (e.kind == EventKind::SequenceMessage) {
            on_sequence_message(units, events, e, tick);
            return;
        }
        if (e.kind == EventKind::SequenceEnded) {
            // Sequenz des Fangschiffs zu Ende ohne Abholen: neu anforderbar.
            auto it = pending_.find(e.a);
            if (it != pending_.end()) {
                projectiles_.clear_pickup(it->second);
                pending_.erase(it);
            }
            return;
        }
        if (e.kind == EventKind::UnitKilled && e.a == kCherrybomberType) {
            if (rng_.next() % kBurstRoll < kBurstFrom) return;
            if (const Unit* b = units.find(e.unit))
                bursts_.push_back({b->id, clip_length(*b, "attack2", kBurstSeconds)});
            return;
        }
        if (e.kind != EventKind::UnitDamaged) return;
        Unit* t = units.find(e.unit);
        if (!t || !is_pop_target(*t)) return;
        // Seit Welle 8: Typ der Quelle aus dem Ereignis (ProjectileSystem::apply_damage, a = Typ, b = 1 Geschoss).
        TypeId weapon = kNoType;
        if (e.b != 0)
            weapon = kPopTargetProjectileType;
        else if (e.a > 0)
            weapon = static_cast<TypeId>(e.a);
        else if (const Unit* s = units.find(e.other))
            weapon = active_weapon(*s);  // Ereignis ohne Quelle (anderer Erzeuger): erste Waffe des Schützen
        on_pop_target_hit(events, *t, e.other, weapon);
    });
    units.for_each([&](Unit& u) {
        if (!u.alive() || !is_pop_target(u)) return;
        PopTarget& p = pop(u);
        // 0x213: freigegeben und ein Terraner in der Nähe: Balken ein, aufklappen, Zeitzähler 0.
        if (p.enabled && terran_near(units, u)) {
            p.timer_running = true;
            if (!p.raised) set_raised(u, p, true, tick);
            p.timer = 0.0;
        }
        // Läuft der Zähler 30 s ohne Nähe, klappt das Ziel ab und der Balken geht aus.
        if (p.timer_running) {
            p.timer += dt;
            if (!(p.timer < kPopTargetHoldSeconds)) {
                p.timer = 0.0;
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
        return valid_target(u, *t, true) ? t->id : kNoUnit;
    }
    if (u.kind == UnitKind::Bug) {
        // Bugs wählen ihr Ziel in der KI (ai/bug_ai schreibt target); hier nur prüfen.
        const Unit* t = units.find(u.target);
        return t && valid_target(u, *t, true) ? t->id : kNoUnit;
    }
    return std::nullopt;
}

UnitId WeaponSystem::choose_target(UnitList& units, Unit& u, UnitSlots& s, int mode) {
    if (const std::optional<UnitId> fixed = fixed_target(units, u)) return *fixed;
    // target_find_nearest_423260: Gegner in RANGE des Trägers mal Sichtfaktor des Gegners, der nächste. Das bisherige
    // Ziel bleibt nur in Berserker oder während der Haltezeit +0x84; jede Wahl außerhalb davon setzt sie auf 0,4 s.
    const float sight = projectiles_.values_of(u).sight_range;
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
    UnitId best = kNoUnit;
    float best_d2 = 1e17f;  // ohne Ziel 1e17 (target_find_nearest_423260)
    bool old_seen = false, kept = false;
    units.for_each([&](const Unit& c) {
        if (kept || !valid_target(u, c, false)) return;
        const vec3 d = c.position - u.position;
        const float d2 = dot(d, d);
        const float r = sight * sight_factor(c);
        if (!(d2 < r * r)) return;
        if (c.id == u.target) {
            old_seen = true;
            if (keep) {
                best = c.id;
                kept = true;
                return;
            }
            if (hidden_target) return;  // nur, wenn kein anderes Ziel erfasst ist
        }
        if (d2 < best_d2) {
            best = c.id;
            best_d2 = d2;
        }
    });
    if (best == kNoUnit && old_seen) best = u.target;
    if (!old_seen) s.hit = false;  // +0x6c = 0, wenn das bisherige Ziel nicht mehr erfasst ist
    if (best == kNoUnit)
        s.retain = -1.0f;
    else if (!(mode == 3 || s.retain > 0.0f))
        s.retain = kTargetRetainSeconds;
    if (best == kNoUnit || !moving_order(u)) return best;
    // Unterwegs (dispatch_by_mode64_429e90): Tarnung nur in 7.5 m, Angriffslust in 12 m, sonst jeder erfasste Gegner.
    const Unit* t = units.find(best);
    const vec3 d = t->position - u.position;
    const float d2 = dot(d, d);
    if (mode == 0 && !(d2 < kStealthEngageSq)) return kNoUnit;
    if (mode == 2 && !(d2 < kAggressiveEngageSq)) return kNoUnit;
    return best;
}

void WeaponSystem::fire(UnitList& units, EventQueue& events, Unit& u, int slot, Unit& target, float dt, uint64_t tick) {
    WeaponState& w = u.weapons[static_cast<size_t>(slot)];
    WeaponRuntime& rt = units_[u.id].slots[static_cast<size_t>(slot)];
    const WeaponClassEntry& c = weapon_class(rt.class_id);
    ++counters_.attempts;

    // Integration Welle 9: Wer unterwegs zum Kämpfen angehalten hat (dispatch_by_mode64_429e90, update_halt), steht und
    // dreht sich zum Ziel; sonst blieb er mit Auftrag Move abgewandt stehen (Ergebnis 0x20) und fiel ohne Gegenwehr.
    const bool standing = !moving_order(u) || units_[u.id].halted;
    if (standing) {
        // cmd_target_step_4241d0 dreht die Einheit zum Ziel (turn_toward_point_423eb0). ABWEICHUNG: sofort statt
        // schrittweise (turn_step_vec_4240b0); die Bewegung (mission/move) besitzt yaw sonst allein.
        const vec3 d = target.position - u.position;
        if (d.x * d.x + d.y * d.y > 1e-8f) {
            u.yaw = std::atan2(d.y, d.x);
            u.draw_yaw.store(tick, Heading{u.yaw});
        }
    }

    if (c.kind == FireKind::Melee || c.kind == FireKind::Spit || c.kind == FireKind::Plasma ||
        c.kind == FireKind::Phlegm) {
        // 0x23f an die Waffe (approach_target_435c10), erst dann beginnt der Angriff; kein Wurf, keine Sichtprobe.
        // Klaue (0x45b800): SIZE der Klaue + RANGE der Klaue + SIZE des Ziels (Abstand der Lagen), Kegel gegen die
        // Richtung des Angreifers (nicht bei Rhino 0x16 und Ziel 0x41). Spucke (0x45d1f0): RANGE der Waffe, Kegel in
        // der Ebene. Plasma (0x448e60 Nachricht 0x31c): 10 < Abstand <= 15.
        const AttrRecord& r = attr_[w.type];
        const vec3 d = target.position - u.position;
        const float dist = length(d);
        const vec3 dir = dist > 1e-6f ? d / dist : vec3{};
        const vec3 facing = facing_of(u);
        uint32_t flags = 0;
        if (c.kind == FireKind::Melee) {
            const float reach = r.stats.size + r.stats.range + projectiles_.values_of(target).size;
            if (reach * reach < dot(d, d)) flags |= FireOutOfRange;
            if (u.type != 0x16 && target.type != 0x41 && dot(dir, facing) < c.cone_cos) flags |= FireNotAimed;
        } else if (c.kind == FireKind::Spit || c.kind == FireKind::Phlegm) {
            if (r.stats.range * r.stats.range < dot(d, d)) flags |= FireOutOfRange;
            if (dir.x * facing.x + dir.y * facing.y < c.cone_cos) flags |= FireNotAimed;
        } else {
            if (!(dist > kPlasmaMinRange)) flags |= FireTooClose;
            if (dist > kPlasmaMaxRange) flags |= FireOutOfRange;
        }
        if (rt.since_shot < rt.interval) flags |= FireCooldown;
        rt.last_check = flags;
        if (flags != 0) return;
        start_swing({units, events, dt, tick}, u, slot, target);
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
    if (dist < w.min_range) flags |= FireTooClose;
    if (rt.ammo >= 0.0f && !(rt.ammo > 0.0f)) flags |= FireNoAmmo;
    // ABWEICHUNG: Kegel nur in der Ebene (im Original gegen die Richtung des Orts "g" am Modell, mit Neigung).
    vec3 flat{d.x, d.y, 0.0f};
    const float flat_len = length(flat);
    flat = flat_len > 1e-6f ? flat / flat_len : vec3{};
    if (dot(flat, facing_of(u)) < c.cone_cos) flags |= FireNotAimed;
    if (rt.since_shot < rt.interval) flags |= FireCooldown;
    // Die Psychokinese prüft nur den Abstand (0x466ef0 Nachricht 0x23f), sie wirkt durch Wände.
    if (c.kind != FireKind::Psychic && sight_blocked(units, {from, to, u.id, target.id})) flags |= FireNoSight;
    // Wurf in jedem Versuch: rand() % 100 + 1 > trunc(ACC) + 40 heißt verfehlt (ACC: Träger +0x78 oder fest).
    const float acc = c.fixed_accuracy >= 0.0f ? c.fixed_accuracy : projectiles_.values_of(u).accuracy;
    const int roll = rng_.next() % 100 + 1;
    if (static_cast<int>(acc) + kHitChanceBase < roll) flags |= FireMissed;
    if (c.cone_ignored) flags &= ~static_cast<uint32_t>(FireNotAimed);
    rt.last_check = flags;
    if (rt.class_id == kTankerFlameClass && units_[u.id].head != TankerHead::Up) return;

    if (flags != 0 && flags != FireMissed) return;  // nicht gefeuert
    // 0x46b9d0 kehrt bei jedem Ergebnis ungleich 0 zurück, die Flamme (0x45f7a0, #3251) ebenso (auch bei 0x80).
    if ((c.kind == FireKind::Capture || c.kind == FireKind::Flame) && flags != 0) return;
    const bool hit = flags == 0;
    // Munition: Strahl und Flamme je Sekunde (Bildzeit mal AMMO), sonst je Schuss AMMO; auch beim Fehlschuss.
    if (rt.ammo >= 0.0f) {
        const bool continuous = c.kind == FireKind::Beam || c.kind == FireKind::Flame || c.kind == FireKind::Spark;
        const float use = continuous ? dt * rt.ammo_per_shot : rt.ammo_per_shot;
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
        case FireKind::Flame: {
            // Jeder Gegner näher als der Radius am Strahl nimmt je Bild Schaden, die eigene Partei nie
            // (grid_cell_segment_hit_4900f0, SPD 0: HP je Sekunde). ABWEICHUNG: eine gerade Strecke von der Mündung bis
            // zum Ziel statt der Teilchen. Im Original fliegen sie bis RANGE und enden am ersten getroffenen Objekt
            // (ray_cast_bounds_4a5c00 bei 0x48f550; vermutlich auch an Einheiten, 0x549500 überspringt dort den Träger
            // über +0xc8). Gemessen wird zum Zielpunkt der Einheit statt zu ihrer Lage.
            // Die Gaswolke des Cherrybombers (kBugGasClass) ist dieselbe Teilchenart.
            const float radius = rt.class_id == kTankerFlameClass ? kTankerFlameRadius
                                 : rt.class_id == kBugGasClass    ? kBugGasRadius
                                                                  : kFlameRadius;
            const vec3 line = to - from;
            units.for_each([&](Unit& v) {
                if (!v.alive() || v.has(UnitHidden) || !units::hostile(u, v)) return;
                const vec3 p = aim_point(v);
                const float along = std::clamp(dot(p - from, line) / std::max(dot(line, line), 1e-6f), 0.0f, 1.0f);
                const vec3 off = p - (from + line * along);
                if (dot(off, off) < radius * radius)
                    projectiles_.apply_damage(units, events, w.type, u.id, from, v, 0.0f, p, dir, dt, tick);
            });
            projectiles_.add_visual({ShotVisualKind::Beam, from, to, tick, 1});
            break;
        }
        case FireKind::Spark: {
            // Vereinfacht: das Ziel und bis zu drei weitere Einheiten, die dem ersten Knick des Blitzes am nächsten
            // sind (nearest_unit_cb_45c700, jede Partei). ABWEICHUNG: ohne die weitere Verzweigung je Stück.
            const vec3 knee = from + dir * std::min(kSparkSegment, dist);
            const float reach = w.range - kSparkSegment;
            std::vector<std::pair<float, UnitId>> near;
            units.for_each([&](const Unit& v) {
                if (v.id == u.id || v.id == target.id || !v.alive() || v.has(UnitHidden)) return;
                const float d = length(aim_point(v) - knee);
                if (d <= reach) near.emplace_back(d, v.id);
            });
            std::sort(near.begin(), near.end());
            near.resize(std::min(near.size(), static_cast<size_t>(kSparkForks)));
            near.insert(near.begin(), {0.0f, target.id});
            for (const auto& [gap, id] : near) {
                Unit* v = units.find(id);
                const vec3 p = aim_point(*v);
                projectiles_.apply_damage(units, events, w.type, u.id, from, *v, 0.0f, p, dir, dt, tick);
                projectiles_.add_visual({ShotVisualKind::Beam, id == target.id ? from : knee, p, tick, 1});
            }
            break;
        }
        case FireKind::Psychic: {
            // 0x466ef0 Nachricht 0x23b: Richtung waagerecht normiert, z = 0.3, Effekt am Ziel.
            vec3 push{d.x, d.y, 0.0f};
            const float len = length(push);
            if (len > 1e-6f) push = push / len;
            push.z = 0.3f;
            projectiles_.apply_damage(units, events, w.type, u.id, from, target, 0.0f, to, push / length(push), dt,
                                      tick);
            projectiles_.add_visual({ShotVisualKind::Impact, to, to, tick, 15});
            break;
        }
        case FireKind::Bullet:
            projectiles_.apply_damage(units, events, w.type, u.id, from, target, 0.0f, to, dir, dt, tick);
            projectiles_.add_visual({ShotVisualKind::Tracer, from, to, tick, 1});
            projectiles_.add_visual({ShotVisualKind::MuzzleFlash, from, from, tick, 1});
            break;
        case FireKind::Launcher: {
            // 0x4601e0: Geschoss = erstes Kind der Munition (Attributsatz +0x84), angelegt über 0x113 an der Mündung;
            // dann 0x23b an das Geschoss mit Ziel, Träger und Zielpunkt. Die Granate (Klasse 0xb0, 0x453ec0) fliegt
            // im Bogen mit Flugzeit Abstand / SPD zum Zielpunkt und trifft im Flug keine Einheit (seit Welle 8; vorher
            // flog sie gerade und explodierte am ersten Kameraden vor der Mündung, Befund C3M4 in weapons.h).
            TypeId shell = kNoType;
            for (const TypeId link : attr_[w.type].links)
                if ((attr_[link].flags & kFlagAmmo) != 0) {
                    for (const TypeId p : attr_[link].links)
                        if ((attr_[p].flags & kFlagProjectile) != 0) {
                            shell = p;
                            break;
                        }
                    break;
                }
            if (shell == kNoType) break;
            LaunchParams lp;
            lp.type = shell;
            lp.weapon = w.type;
            lp.owner = u.id;
            lp.target = target.id;
            lp.from = from;
            lp.aim = to;
            const TypeEntry* se = catalog_.entry(shell);
            lp.flight = se && se->class_id == kRocketClass ? ProjectileFlight::Rocket : ProjectileFlight::Ballistic;
            projectiles_.launch(lp, tick);
            projectiles_.add_visual({ShotVisualKind::MuzzleFlash, from, from, tick, 1});
            break;
        }
        case FireKind::Capture: {
            // 0x46b9d0: Netz = erstes Kind der Munition (list_first auf +0x84 des Munitionstyps; Fanggewehr 186/187:
            // Munition 11, Netz 89), angelegt an der Mündung, dann 0x23b mit Ziel und Träger an das Netz (Klasse 0xd9).
            TypeId net = kNoType;
            for (const TypeId link : attr_[w.type].links)
                if ((attr_[link].flags & kFlagAmmo) != 0) {
                    if (!attr_[link].links.empty()) net = attr_[link].links.front();
                    break;
                }
            if (net == kNoType || !valid_type(net)) break;
            LaunchParams lp;
            lp.type = net;
            lp.weapon = w.type;
            lp.owner = u.id;
            lp.target = target.id;
            lp.from = from;
            lp.flight = ProjectileFlight::Homing;
            projectiles_.launch(lp, tick);
            ++counters_.nets;
            break;
        }
        case FireKind::Melee:
        case FireKind::Plasma:
        case FireKind::Spit:
        case FireKind::Phlegm:
            break;
    }
}

// Angriff der Bugs, Niederschlag, Zucken (Welle 10)

float WeaponSystem::clip_length(const Unit& u, std::string_view clip, float fallback) const {
    if (bodies_)
        if (const auto s = bodies_->clip_seconds(u, clip); s && *s > 0.0f) return *s;
    return fallback;
}

void WeaponSystem::start_swing(const Step& step, Unit& u, int slot, Unit& target) {
    const uint64_t tick = step.tick;
    const Step first{step.units, step.events, 0.0f, tick};
    const TypeId type = u.weapons[static_cast<size_t>(slot)].type;
    UnitSlots& s = units_[u.id];
    WeaponRuntime& rt = s.slots[static_cast<size_t>(slot)];
    if (type == kHopperClawType) {
        // ABWEICHUNG (Hopper): Im Original trifft er einmal je Anflug und erst wieder, nachdem er mehr als 15 m weg war
        // (dist_flags_update_4305a0). Die Bewegung kennt keinen Flug; hier der Treffer sofort und dann als Takt die
        // Zeit für 15 m hin und zurück mit seinem Tempo. Kein laufender Angriff: Er bleibt dabei nicht stehen.
        rt.interval = 2.0f * kHopperPassDistance / std::max(u.max_speed, 1.0f);
        rt.since_shot = 0.0f;
        rt.last_fire_tick = tick;
        u.set_anim(UnitAnim::Fire, tick);
        swing_hit(first, u, slot, target);
        return;
    }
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

// Fang

void WeaponSystem::hold_captured(Unit& u, uint64_t tick) {
    // Vermutet (siehe ProjectileSystem::capture): Ein gefangener Bug bleibt stehen und greift nicht an.
    (void)tick;
    u.flags |= UnitScripted;
    u.order = UnitOrder{};
    u.velocity = {};
    u.target = kNoUnit;
    if (u.state == UnitState::Attacking || u.state == UnitState::Moving) u.state = UnitState::Idle;
}

int32_t WeaponSystem::request_pickup(UnitList& units, EventQueue& events, UnitId bug) {
    const CaptureState* c = projectiles_.capture_of(bug);
    if (!c || c->collected || c->pickup_requested || !c->net_alive) return 0;
    const Unit* u = units.find(bug);
    if (!u) return 0;
    // entry_e1_message_493700 Nachricht 0xf13: Bug der Arachniden (0x20000) mit Netz (0x24c ungleich 0): Sequenz
    // "Export/SSE/Specimen_Capture.SSE" (scripted_sequence_load_51ad50, table_instance_new_1f_51ba50 mit dem Bug als
    // Darsteller) an der Lage des Bugs, z plus Antwort des Netzes auf 0x428 (vermutet 0, base_value_4536a0 nicht
    // gelesen). Das Fangschiff (Klasse 0xba, Name "CaptureShip" 0x589ee4) legt die Sequenz selbst an.
    const int32_t seq = kCaptureSequenceBase + static_cast<int32_t>(bug);
    GameEvent e;
    e.kind = EventKind::SequenceStart;
    e.text = std::string(kCaptureSequencePath);
    e.a = seq;
    e.b = 0;
    e.unit = bug;
    e.pos = u->position;
    events.push(std::move(e));
    projectiles_.mark_pickup(units, bug, seq);
    pending_[seq] = bug;
    ++counters_.pickups;
    return seq;
}

void WeaponSystem::on_sequence_message(UnitList& units, EventQueue& events, const GameEvent& e, uint64_t tick) {
    // Befehl 3 "CapShipPickUpBug" des Fangschiffs (0x50de30 Nachricht 0xc14, specimen_capture.sse bei Schlüssel
    // 53120) meldet 0x91f. Schnittstelle zum Abspieler (mission/sequence_player): SequenceMessage mit text =
    // "CapShipPickUpBug" (ohne Groß-/Kleinschreibung) oder a = 0x91f; der Bug ist unit, sonst der Darsteller der
    // Sequenz mit Kennung b, sonst der älteste angeforderte Fang.
    auto lower = [](std::string_view s) {
        std::string o(s);
        for (char& ch : o)
            if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
        return o;
    };
    const bool pickup = e.a == kCapturePickupMessage || lower(e.text) == lower(kCapturePickupCommand);
    if (!pickup) return;
    UnitId bug = kNoUnit;
    if (e.unit != kNoUnit && projectiles_.captured(e.unit)) bug = e.unit;
    if (bug == kNoUnit) {
        auto it = pending_.find(e.b);
        if (it != pending_.end()) bug = it->second;
    }
    if (bug == kNoUnit) {
        uint64_t oldest = ~0ull;
        for (const CaptureState& c : projectiles_.captures())
            if (!c.collected && c.pickup_requested && c.captured_tick < oldest) {
                oldest = c.captured_tick;
                bug = c.bug;
            }
    }
    if (bug == kNoUnit) return;
    if (projectiles_.collect(units, events, bug, tick)) ++counters_.collected;
    for (auto it = pending_.begin(); it != pending_.end();) it = it->second == bug ? pending_.erase(it) : std::next(it);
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
    const bool held = u.kind == UnitKind::Soldier && u.order.kind != OrderKind::Attack &&
                      is_special_weapon(u.weapons[static_cast<size_t>(slot)].type);
    if (t) {
        if (!held && !s.swing.active) {
            fire(units, step.events, u, slot, *t, step.dt, tick);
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
    last_units_ = &units;
    last_tick_ = tick;
    const float dt = static_cast<float>(time.seconds_avg);
    tick_bursts(units, events, dt, tick);
    apply_reactions(units, tick);  // Treffer der Geschosse (Phase A)
    tick_pop_targets(units, events, dt, tick);
    tick_ammo_dumps(units);

    units.for_each([&](Unit& u) {
        if (!u.alive()) return;
        if (projectiles_.captured(u.id)) {
            hold_captured(u, tick);  // ein gefangener Bug greift nicht an
            return;
        }
        // Befehl auf einen gefangenen Bug: Anforderung des Fangschiffs. Vermutet: command_buttons_update_4a98f0 Modus 9
        // mit dem Bug als Ziel (+0x6c) ist der Befehl der Maus auf ihn (0x24c ungleich 0, dann dispatch_f13_493a30).
        if (u.side == Side::Human && u.order.kind == OrderKind::Attack && u.order.target != kNoUnit &&
            projectiles_.captured(u.order.target)) {
            request_pickup(units, events, u.order.target);
            u.order.kind = OrderKind::None;
            u.order.target = kNoUnit;
        }
        if (active_slot(u) < 0) return;
        UnitSlots& s = units_[u.id];
        // Waffen, die nicht über equip kamen (anderer Weg des Anlegens): Laufzeit aus dem Typ nachholen.
        for (int i = 0; i < kWeaponSlots; ++i) {
            const WeaponState& w = u.weapons[static_cast<size_t>(i)];
            WeaponRuntime& rt = s.slots[static_cast<size_t>(i)];
            if (w.type == kNoType) continue;
            if (rt.class_id < 0 && rt.interval == 0.0f && rt.ammo < 0.0f && rt.ammo_per_shot == 0.0f) {
                rt = make_runtime(w.type, false);
                if (w.ammo >= 0) rt.ammo = static_cast<float>(w.ammo);
            }
            // 0x213 der Waffe: Zeit seit dem Schuss += frame_seconds_avg.
            rt.since_shot += dt;
        }

        if (s.retain > 0.0f) s.retain -= dt;  // unit_command_update_424f70: +0x84 -= Bildzeit
        // Liegen und Zucken (Zustand 6/7 bzw. 9/10): kein Ziel, kein Schuss, kein Drehen.
        const Step step{units, events, dt, tick};
        if (update_reaction(step, u, s)) {
            engage(step, u, s);
            apply_reactions(units, tick);  // Treffer dieser Einheit wirken sofort
        }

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

// unit_refill_in_range_46d0d0 je Depot: jede lebende, nicht verborgene Einheit derselben Partei im Abstand SIZE + 4,5 m
// (Raum) bekommt je Waffe mit Magazinen den Bedarf (Nachricht 0x261) nachgefüllt, höchstens so viele Magazine, wie der
// Vorrat des Depots durch den Preis der Munition (ContextSensitiveValue, +0x30) bezahlt; der Vorrat sinkt um den Preis.
// ORIGINAL: Der Bedarf zählt ganze Magazine (Nachricht 0x261, unit_message_427ad0: Höchstzahl nach
// mode_value_42e260 minus gehaltene); ein angebrochenes zählt hier nicht als fehlend (vermutet). Test in
// test_weapons_dump.cpp.
// ABWEICHUNGEN: Die Maske der Freunde (Nachricht 0x123) ist hier die Partei. Der zweite Durchgang für die
// Marauder-Typen 0x62 bis 0x65 (Mikroraketen 0xc5) und das Nachrüsten des Nervengases 0xc3 fehlen, weil die Engine
// keine Technik-Gegenstände führt (liegt 0xc5 in einem Waffenplatz, füllt ihn die Schleife wie jede Waffe); Anzeige des
// Depots und Ton 0x321 beim Betreten fehlen.
int WeaponSystem::tick_ammo_dumps(UnitList& units) {
    int refilled = 0;
    units.for_each([&](Unit& dump) {
        if (!dump.alive() || !valid_type(dump.type)) return;
        const TypeEntry* e = catalog_.entry(dump.type);
        if (!e || e->class_id != kAmmoDumpClass) return;
        auto it = dumps_.find(dump.id);
        if (it == dumps_.end()) it = dumps_.emplace(dump.id, attr_[dump.type].context_value).first;
        float& stock = it->second;
        const float reach = dump.radius + kRefillReach;
        units.for_each([&](Unit& u) {
            // unit_refill_in_range_46d0d0: Partei des Depots, Typflag Terraner (0x10000), nicht tot.
            if (u.id == dump.id || !u.alive() || u.side != dump.side || u.has(UnitHidden) ||
                u.state == UnitState::Dying || (attr_[u.type].flags & kFlagTerran) == 0)
                return;
            const vec3 d = u.position - dump.position;
            if (!(reach * reach > dot(d, d))) return;
            const auto us = units_.find(u.id);
            if (us == units_.end()) return;
            for (int i = 0; i < kWeaponSlots; ++i) {
                WeaponRuntime& rt = us->second.slots[static_cast<size_t>(i)];
                if (rt.ammo < 0.0f || rt.ammo_type == kNoType || !(rt.clip > 0.0f)) continue;
                const int need = static_cast<int>((rt.full - rt.ammo) / rt.clip);
                if (need <= 0) continue;
                const float price = attr_[rt.ammo_type].context_value;
                if (!(price > 0.0f)) continue;
                const int cnt = std::min(need, static_cast<int>(stock / price));
                if (cnt <= 0) continue;
                rt.ammo = std::min(rt.full, rt.ammo + static_cast<float>(cnt) * rt.clip);
                stock -= static_cast<float>(cnt) * price;
                refilled += cnt;
                u.weapons[static_cast<size_t>(i)].ammo = static_cast<int32_t>(std::ceil(rt.ammo - 1e-3f));
                log::info("Nachschub: Einheit %u Platz %d +%d Magazine (Munition Typ %d), Depot %u Rest %.0f", u.id, i,
                          cnt, rt.ammo_type, dump.id, static_cast<double>(stock));
            }
        });
    });
    return refilled;
}

std::optional<float> WeaponSystem::dump_stock(UnitId id) const {
    const auto it = dumps_.find(id);
    if (it == dumps_.end()) return std::nullopt;
    return it->second;
}

void WeaponSystem::forget(UnitId id) {
    units_.erase(id);
    pops_.erase(id);
    std::erase_if(bursts_, [id](const Burst& b) { return b.bomber == id; });
    dumps_.erase(id);
    projectiles_.forget(id);
    for (auto it = pending_.begin(); it != pending_.end();) it = it->second == id ? pending_.erase(it) : std::next(it);
}

// Debug-Schnittstelle

void WeaponSystem::debug_weapons(std::vector<std::string>& out, int& armed) const {
    char buf[512];
    last_units_->for_each([&](const Unit& u) {
        bool any = false;
        for (int i = 0; i < kWeaponSlots; ++i) {
            const WeaponState& w = u.weapons[static_cast<size_t>(i)];
            if (w.type == kNoType) continue;
            any = true;
            const WeaponRuntime* rt = runtime(u.id, i);
            const TypeEntry* e = catalog_.entry(w.type);
            // angreifer: Unit::last_attacker (0x219); vergeltung: ja, wenn das Ziel der Angreifer ist.
            std::snprintf(buf, sizeof buf,
                          "einheit %u %s platz %d: waffe %d %s klasse 0x%x reichweite %.1f min %.2f takt %.3f "
                          "abklingzeit %d schüsse %u munition %d ziel %u modus %s %s prüfung 0x%x aktiv %s "
                          "angreifer %u vergeltung %s gesundheit %.1f panzerung %.1f%s%s",
                          u.id, u.label.empty() ? "-" : u.label.c_str(), i, w.type,
                          e ? std::string(e->name).c_str() : "?", rt ? static_cast<unsigned>(rt->class_id) : 0u,
                          static_cast<double>(w.range), static_cast<double>(w.min_range),
                          rt ? static_cast<double>(rt->interval) : 0.0, w.cooldown_ticks, w.shots, w.ammo, u.target,
                          mode_name(u.behaviour), u.alive() ? "lebt" : "tot", rt ? rt->last_check : 0u,
                          active_slot(u) == i ? "ja" : "nein", u.last_attacker,
                          u.last_attacker != kNoUnit && u.target == u.last_attacker ? "ja" : "nein",
                          static_cast<double>(u.health), static_cast<double>(projectiles_.vitals(u).armor),
                          halted(u.id) ? " hält" : "", down(u.id) ? " liegt" : "");
            out.emplace_back(buf);
        }
        if (any) ++armed;
    });
}

void WeaponSystem::debug_pop_targets(std::vector<std::string>& out) const {
    char buf[512];
    last_units_->for_each([&](const Unit& u) {
        if (!is_pop_target(u)) return;
        auto it = pops_.find(u.id);
        const bool raised = it != pops_.end() && it->second.raised;
        const bool enabled = it == pops_.end() || it->second.enabled;
        const double timer = it != pops_.end() && it->second.timer_running ? it->second.timer : 0.0;
        const Vitals v = projectiles_.vitals(u);
        std::snprintf(buf, sizeof buf, "klappziel %u typ %d: %s %s gesundheit %.2f panzerung %.2f zeit %.1f", u.id,
                      u.type, !u.alive() ? "getroffen" : (raised ? "oben" : "unten"), enabled ? "aktiv" : "gesperrt",
                      static_cast<double>(u.health), static_cast<double>(v.armor), timer);
        out.emplace_back(buf);
    });
}

// Fangzustand je Bug (seit Welle 8): Netz und Rest in Sekunden (Gesundheit / (HP des Netztyps · 0.01)).
void WeaponSystem::debug_captures(std::vector<std::string>& out, int& held, int& collected) const {
    char buf[512];
    for (const CaptureState& c : projectiles_.captures()) {
        float rest = 0.0f;
        for (const Projectile& p : projectiles_.projectiles())
            if (p.id == c.net && p.holds == c.bug) {
                const float rate = attr_[p.type].stats.hp * kNetDecayFactor;
                rest = rate > 0.0f ? p.net_health / rate : 0.0f;
            }
        const char* state = c.collected ? "abgeholt" : (c.pickup_requested ? "angefordert" : "gefangen");
        std::snprintf(buf, sizeof buf, "fang %u typ %d schütze %u netz %u %s rest %.1f zustand %s sequenz 0x%x", c.bug,
                      c.bug_type, c.shooter, c.net, c.net_alive ? "hält" : "weg", static_cast<double>(rest), state,
                      static_cast<unsigned>(c.sequence));
        out.emplace_back(buf);
        if (c.collected)
            ++collected;
        else
            ++held;
    }
}

std::vector<std::string> WeaponSystem::debug_lines() const {
    std::vector<std::string> out;
    char buf[512];
    int armed = 0;
    if (last_units_) {
        debug_weapons(out, armed);
        debug_pop_targets(out);
    }
    int held = 0, collected = 0;
    debug_captures(out, held, collected);
    for (const Projectile& p : projectiles_.projectiles()) {
        if (p.holds != kNoUnit) continue;  // Netz am Bug: Zeile "fang"
        const char* const flight = flight_name(p.flight);
        std::snprintf(buf, sizeof buf, "geschoss %u typ %d von %u: %.1f,%.1f,%.1f alter %.2f flug %s ziel %u", p.id,
                      p.type, p.owner, static_cast<double>(p.position.x), static_cast<double>(p.position.y),
                      static_cast<double>(p.position.z), static_cast<double>(p.age), flight, p.target);
        out.emplace_back(buf);
    }
    const CombatCounters& cc = projectiles_.counters();
    const auto count = [&](const char* name, unsigned long long value) {
        std::snprintf(buf, sizeof buf, "%s: %llu", name, value);
        out.emplace_back(buf);
    };
    const auto number = [](uint64_t v) { return static_cast<unsigned long long>(v); };
    count("bewaffnet", static_cast<unsigned long long>(armed));
    count("geschosse", projectiles_.projectiles().size());
    count("versuche", number(counters_.attempts));
    count("schüsse", number(counters_.shots));
    count("fehlschüsse", number(counters_.misses));
    count("nahkampf", number(counters_.melee));
    count("treffer", number(cc.hits));
    count("tote", number(cc.kills));
    count("netze", number(counters_.nets));
    count("gefangen", static_cast<unsigned long long>(held));
    count("abgeholt", static_cast<unsigned long long>(collected));
    count("waffenwechsel", number(counters_.switches));
    count("angehalten", number(counters_.halts));
    count("niederschläge", number(counters_.knockdowns));
    count("zucken", number(counters_.flinches));
    // Munitionsdepots (seit der Integration von Welle 9), nach Kennung sortiert.
    std::vector<std::pair<UnitId, float>> dumps(dumps_.begin(), dumps_.end());
    std::sort(dumps.begin(), dumps.end());
    for (const auto& [id, stock] : dumps) {
        std::snprintf(buf, sizeof buf, "depot %u: vorrat %.0f", id, static_cast<double>(stock));
        out.emplace_back(buf);
    }
    return out;
}

void WeaponSystem::register_debug(debug::Registry& registry) {
    reg_ = debug::Registration(
        registry,
        registry.add("weapons",
                     "weapons: Waffen je Einheit (Typ, Reichweite, Takt, Abklingzeit, Schüsse, Munition, "
                     "Ziel, Waffe in der Hand, Angreifer, Vergeltung), Klappziele, Fangzustand je Bug (fang), "
                     "fliegende Geschosse, Summen der Treffer, Toten, Fänge, Wechsel, Halte, Niederschläge und Zucken",
                     [this](const debug::Args&, debug::Output& out) {
                         for (const std::string& l : debug_lines()) out.line(l);
                         return debug::Outcome::done();
                     }));
}

}  // namespace restta::game
