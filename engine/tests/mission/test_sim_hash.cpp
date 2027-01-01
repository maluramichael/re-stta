// Tests der Prüfsumme des Spielzustands (mission/sim_hash.h): gleicher Zustand gleicher Wert, jede Änderung eines
// Felds der Logik ein anderer Wert, Zwischenbilder ohne Einfluss.
#include "test.h"

#include "mission/sim_hash.h"

#include <functional>
#include <set>
#include <string>
#include <utility>
#include <vector>

using restta::vec3;
using restta::game::FirePatch;
using restta::mission::sim_hash;
namespace units = restta::game::units;

namespace {

units::UnitList sample() {
    units::UnitList list;
    units::Unit a;
    a.type = 3;
    a.label = "Reid";
    a.place(vec3{1.0f, 2.0f, 3.0f}, 0.5f);
    a.flags = units::UnitStrikeTeam;
    a.weapons[0].type = 7;
    a.weapons[0].ammo = 30;
    list.add(a);
    units::Unit b;
    b.type = 34;
    b.kind = units::UnitKind::Bug;
    b.side = units::Side::Computer;
    b.place(vec3{10.0f, 0.0f, 0.0f}, -1.0f);
    list.add(b);
    return list;
}

uint64_t hash_of(const units::UnitList& list) {
    return sim_hash(list, 0x1234u, 17);
}

using Change = std::pair<const char*, std::function<void(units::Unit&)>>;

// Je ein Feld der Logik und eine Änderung daran.
std::vector<Change> field_changes() {
    return {
        {"type", [](units::Unit& u) { u.type = 4; }},
        {"kind", [](units::Unit& u) { u.kind = units::UnitKind::Vehicle; }},
        {"side", [](units::Unit& u) { u.side = units::Side::Computer; }},
        {"flags", [](units::Unit& u) { u.flags |= units::UnitSelected; }},
        {"label", [](units::Unit& u) { u.label = "Owen"; }},
        {"model", [](units::Unit& u) { u.model = "m.pow"; }},
        {"platoon_slot", [](units::Unit& u) { u.platoon_slot = 40; }},
        {"squads", [](units::Unit& u) { u.squads = 1u << 2; }},
        {"owner", [](units::Unit& u) { u.owner = 2; }},
        {"position.x", [](units::Unit& u) { u.position.x += 0.001f; }},
        {"position.y", [](units::Unit& u) { u.position.y += 0.001f; }},
        {"position.z", [](units::Unit& u) { u.position.z += 0.001f; }},
        {"yaw", [](units::Unit& u) { u.yaw += 0.001f; }},
        {"velocity", [](units::Unit& u) { u.velocity.y = 1.0f; }},
        {"velocity -0", [](units::Unit& u) { u.velocity.y = -0.0f; }},  // Bitmuster zählt
        {"radius", [](units::Unit& u) { u.radius = 0.6f; }},
        {"height", [](units::Unit& u) { u.height = 2.1f; }},
        {"max_speed", [](units::Unit& u) { u.max_speed = 5.0f; }},
        {"state", [](units::Unit& u) { u.state = units::UnitState::Moving; }},
        {"behaviour", [](units::Unit& u) { u.behaviour = units::Behaviour::Stealth; }},
        {"health", [](units::Unit& u) { u.health = 0.5f; }},
        {"max_health", [](units::Unit& u) { u.max_health = 2.0f; }},
        {"order.kind", [](units::Unit& u) { u.order.kind = units::OrderKind::Move; }},
        {"order.point", [](units::Unit& u) { u.order.point.x = 5.0f; }},
        {"order.target", [](units::Unit& u) { u.order.target = 2; }},
        {"order.formation", [](units::Unit& u) { u.order.formation = 2; }},
        {"order.facing", [](units::Unit& u) { u.order.facing.y = 1.0f; }},
        {"order.serial", [](units::Unit& u) { u.order.serial = 9; }},
        {"target", [](units::Unit& u) { u.target = 2; }},
        {"killer", [](units::Unit& u) { u.killer = 2; }},
        {"last_attacker", [](units::Unit& u) { u.last_attacker = 2; }},
        {"last_hit_tick", [](units::Unit& u) { u.last_hit_tick = 100; }},
        {"weapon.type", [](units::Unit& u) { u.weapons[0].type = 8; }},
        {"weapon.range", [](units::Unit& u) { u.weapons[0].range = 50.0f; }},
        {"weapon.min_range", [](units::Unit& u) { u.weapons[0].min_range = 1.0f; }},
        {"weapon.ammo", [](units::Unit& u) { u.weapons[0].ammo = 29; }},
        {"weapon.max_ammo", [](units::Unit& u) { u.weapons[0].max_ammo = 30; }},
        {"weapon.cooldown", [](units::Unit& u) { u.weapons[0].cooldown_ticks = 3; }},
        {"weapon.shots", [](units::Unit& u) { u.weapons[0].shots = 1; }},
        {"weapon 4", [](units::Unit& u) { u.weapons[3].ammo = 1; }},
        {"active_weapon", [](units::Unit& u) { u.active_weapon = 1; }},
        {"anim", [](units::Unit& u) { u.anim = units::UnitAnim::Walk; }},
        {"anim_since_tick", [](units::Unit& u) { u.anim_since_tick = 5; }},
    };
}

// Änderung c an Einheit id der Probe: anderer Wert, bei Einheit 1 auch kein schon gesehener.
void check_change(const Change& c, units::UnitId id, std::set<uint64_t>& seen) {
    units::UnitList list = sample();
    units::Unit* u = list.find(id);
    REQUIRE(u != nullptr);
    const uint64_t before = hash_of(list);
    c.second(*u);
    const uint64_t after = hash_of(list);
    // Einheit 2 hat manche Werte schon (side): dort darf der Wert gleich bleiben.
    if (id == 1 && after == before) test::fail(__FILE__, __LINE__, std::string("ohne Wirkung: ") + c.first);
    if (id == 1 && !seen.insert(after).second) test::fail(__FILE__, __LINE__, std::string("Wert doppelt: ") + c.first);
}

}  // namespace

TEST("mission: sim_hash gleicher Zustand gleicher Wert") {
    const units::UnitList a = sample(), b = sample();
    CHECK_EQ(hash_of(a), hash_of(b));
    CHECK(hash_of(a) != 0);
    CHECK(sim_hash(a, 0x1235u, 17) != hash_of(a));
    CHECK(sim_hash(a, 0x1234u, 18) != hash_of(a));
}

TEST("mission: sim_hash jede Änderung eines Felds der Logik gibt einen anderen Wert") {
    const std::vector<Change> changes = field_changes();
    std::set<uint64_t> seen = {hash_of(sample())};
    for (const Change& c : changes)
        for (const units::UnitId id : {units::UnitId{1}, units::UnitId{2}}) check_change(c, id, seen);
}

TEST("mission: sim_hash Zwischenbilder zählen nicht, Anlegen und Entfernen schon") {
    units::UnitList list = sample();
    const uint64_t before = hash_of(list);
    list.find(1)->draw_position.store(10, vec3{100.0f, 0.0f, 0.0f});
    list.find(1)->draw_yaw.store(10, units::Heading{3.0f});
    CHECK_EQ(hash_of(list), before);

    const units::UnitId id = list.add(units::Unit{});
    const uint64_t added = hash_of(list);
    CHECK(added != before);
    list.remove(id);
    // Die verbrauchte Kennung bleibt sichtbar: spätere Einheiten bekämen andere Kennungen.
    CHECK(hash_of(list) != before);
    CHECK(hash_of(list) != added);
}

TEST("mission: sim_hash counts the burning ground, without any it stays as it was") {
    const units::UnitList list = sample();
    CHECK_EQ(sim_hash(list, 0x1234u, 17, {}), hash_of(list));
    std::vector<FirePatch> fires(1);
    const uint64_t burning = sim_hash(list, 0x1234u, 17, {fires, {}});
    CHECK(burning != hash_of(list));
    CHECK(sim_hash(list, 0x1234u, 17, {{}, fires}) != burning);
    fires[0].left = 5.0;
    CHECK(sim_hash(list, 0x1234u, 17, {fires, {}}) != burning);
}
