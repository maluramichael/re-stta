// Prüfsumme des Spielzustands (Kopf in sim_hash.h): FNV-1a über 64 Bit, Feld für Feld in fester Reihenfolge, Zahlen als
// Werte mit fester Breite (nie die Struktur am Stück, damit Füllbytes und Speicherlage nicht eingehen). Neue Felder
// der Logik in game::units::Unit gehören hier dazu (Test tests/mission/test_sim_hash.cpp prüft jedes Feld einzeln).
#include "mission/sim_hash.h"

#include <bit>
#include <string_view>

namespace restta::mission {

namespace {

class Fnv {
public:
    void u32(uint32_t v) {
        for (int i = 0; i < 4; ++i) byte(static_cast<uint8_t>(v >> (8 * i)));
    }
    void u64(uint64_t v) {
        u32(static_cast<uint32_t>(v));
        u32(static_cast<uint32_t>(v >> 32));
    }
    void i32(int32_t v) { u32(static_cast<uint32_t>(v)); }
    void f32(float v) { u32(std::bit_cast<uint32_t>(v)); }
    void f64(double v) { u64(std::bit_cast<uint64_t>(v)); }
    void vec(const vec3& v) {
        f32(v.x);
        f32(v.y);
        f32(v.z);
    }
    // Länge vorweg: sonst fielen "ab" + "c" und "a" + "bc" zusammen.
    void text(std::string_view s) {
        u32(static_cast<uint32_t>(s.size()));
        for (const char c : s) byte(static_cast<uint8_t>(c));
    }
    uint64_t value() const { return hash_; }

private:
    void byte(uint8_t b) {
        hash_ ^= b;
        hash_ *= 0x100000001b3ull;
    }
    uint64_t hash_ = 0xcbf29ce484222325ull;
};

// Only with waypoints, so hashes without them stay.
void add_route(Fnv& h, const game::units::Unit& u) {
    if (u.route.points.empty()) return;
    h.u32(u.order.route ? 1u : 0u);
    for (const vec3& p : u.route.points) h.vec(p);
    h.i32(u.route.next);
    h.u32(u.route.back ? 1u : 0u);
    h.u32(u.route.once ? 1u : 0u);
}

// What the original has not: only when set, so a run without mods and attack-move keeps its hash.
void add_extras(Fnv& h, const game::units::Unit& u) {
    if (u.order.attack_move) h.u32(1);
    if (u.order.from_mod) h.u32(2);
    for (const game::units::StatFactor& f : u.factors.by_stat) {
        if (f.ticks == 0) continue;
        h.f32(f.factor);
        h.u32(f.ticks);
    }
}

void add_unit(Fnv& h, const game::units::Unit& u) {
    h.u32(u.id);
    h.i32(static_cast<int32_t>(u.type));
    h.u32(static_cast<uint32_t>(u.kind));
    h.u32(static_cast<uint32_t>(u.side));
    h.u32(u.flags);
    h.text(u.label);
    h.text(u.model);
    h.i32(u.platoon_slot);
    h.u32(u.squads);
    h.u32(u.owner);

    h.vec(u.position);
    h.f32(u.yaw);
    h.vec(u.velocity);
    h.f32(u.radius);
    h.f32(u.height);
    h.f32(u.max_speed);
    h.u32(u.charging ? 1u : 0u);

    h.u32(static_cast<uint32_t>(u.state));
    h.u32(static_cast<uint32_t>(u.behaviour));
    h.f32(u.health);
    h.f32(u.max_health);

    h.u32(static_cast<uint32_t>(u.order.kind));
    h.vec(u.order.point);
    h.u32(u.order.target);
    h.i32(u.order.formation);
    h.vec(u.order.facing);
    h.u32(u.order.serial);

    h.u32(u.target);
    h.u32(u.killer);
    h.u32(u.last_attacker);
    h.u64(u.last_hit_tick);
    for (const game::units::WeaponState& w : u.weapons) {
        h.i32(static_cast<int32_t>(w.type));
        h.f32(w.range);
        h.f32(w.min_range);
        h.i32(w.ammo);
        h.i32(w.max_ammo);
        h.i32(w.cooldown_ticks);
        h.u32(w.shots);
    }
    h.i32(u.active_weapon);
    for (size_t i = 0; i < u.tech.size(); ++i) {
        const game::units::TechSlot& t = u.tech[i];
        if (i >= 2 && t.type == game::units::kNoType) continue;  // the slots of mods, so that old hashes stay
        h.i32(static_cast<int32_t>(t.type));
        h.u32(t.used ? 1u : 0u);
    }
    h.i32(u.order.tech_slot);
    add_route(h, u);
    add_extras(h, u);

    h.u32(static_cast<uint32_t>(u.anim));
    h.u64(u.anim_since_tick);
}

void add_fires(Fnv& h, uint32_t mark, std::span<const game::FirePatch> fires) {
    if (fires.empty()) return;
    h.u32(mark);
    h.u32(static_cast<uint32_t>(fires.size()));
    for (const game::FirePatch& f : fires) {
        h.u32(f.id);
        h.u32(f.owner);
        h.i32(static_cast<int32_t>(f.weapon));
        h.vec(f.centre);
        h.f32(f.radius);
        h.f64(f.left);
        h.f64(f.delay);
    }
}

}  // namespace

uint64_t sim_hash(const game::units::UnitList& units, uint32_t rng_state, uint64_t events_total,
                  const FireState& fires) {
    Fnv h;
    h.u32(static_cast<uint32_t>(units.size()));
    h.u32(units.id_limit());
    units.for_each([&](const game::units::Unit& u) { add_unit(h, u); });
    h.u32(rng_state);
    h.u64(events_total);
    add_fires(h, 1, fires.patches);
    add_fires(h, 2, fires.coming);
    return h.value();
}

}  // namespace restta::mission
