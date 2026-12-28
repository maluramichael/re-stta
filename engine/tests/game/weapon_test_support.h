// Gemeinsames der Waffentests: Einheiten anlegen und die Werte der Installation laden (RESTTA_DATA).
#pragma once

#include "test.h"

#include "core/files.h"
#include "core/frame_clock.h"
#include "core/random.h"
#include "game/events.h"
#include "game/projectiles.h"
#include "game/units/attr_table.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"
#include "game/units/weapon_mods.h"
#include "game/weapons.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace restta::game::units {

// Was make_unit anlegt: Einheit an pos mit voller Gesundheit; radius: Vorgabe der Einheit, wenn nicht angegeben.
struct UnitSpec {
    TypeId type = kNoType;
    UnitKind kind = UnitKind::Soldier;
    Side side = Side::Human;
    vec3 pos;
    float health = 100.0f;
    float radius = Unit{}.radius;
};

inline Unit make_unit(const UnitSpec& spec) {
    Unit u;
    u.type = spec.type;
    u.kind = spec.kind;
    u.side = spec.side;
    u.health = spec.health;
    u.max_health = spec.health;
    u.radius = spec.radius;
    u.place(spec.pos, 0.0f);
    return u;
}

struct InstalledWeaponData {
    Result<AttrTable> attr;
    Result<WeaponMods> mods;
};

// Lädt st_db_attr.txt und ST_WeaponMods; ohne RESTTA_DATA überspringt der Test, bei Ladefehlern bricht er ab.
inline InstalledWeaponData load_installed_weapon_data() {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    InstalledWeaponData data{load_db_attr(fs), load_weapon_mods(fs)};
    REQUIRE(data.attr.ok());
    REQUIRE(data.mods.ok());
    return data;
}

// Erfundene Attributzeile id, als vorhanden markiert.
inline AttrRecord& attr_row(AttrTable& t, TypeId id) {
    t.present[static_cast<size_t>(id)] = true;
    AttrRecord& r = t.rows[static_cast<size_t>(id)];
    r.id = id;
    return r;
}

constexpr TypeId kSmartRifle = 190;       // Smart Rifle, Klasse 0xa0, HP -6, ARM -6, SPD 10, kein Flag 0x100
constexpr TypeId kSmartRifleBullets = 7;  // ihre Munition

// Smart Rifle mit Werten wie st_db_attr.txt und dem Verweis auf kSmartRifleBullets; die Munition legt der Test an.
inline AttrRecord& add_smart_rifle(AttrTable& t) {
    AttrRecord& sr = attr_row(t, kSmartRifle);
    sr.flags = kFlagPlayerItem | kFlagWeapon;
    sr.stats.hp = -6;
    sr.stats.arm = -6;
    sr.stats.range = 30;
    sr.stats.spd = 10;
    sr.stats.ammo = -1;
    sr.num_clips = 5;
    sr.links = {kSmartRifleBullets};
    return sr;
}

}  // namespace restta::game::units

namespace restta::game {

// Schalter für WeaponSystem::enable_targets, raise_targets und make_weapon.
constexpr bool kTargetsOff = false;
constexpr bool kTargetsUp = true;
constexpr bool kWithHarness = true;

// Waffen und Geschosse über erfundenen Attributzeilen; step() sammelt alle Ereignisse in Reihenfolge in log.
struct WeaponFixture {
    units::AttrTable attr;
    units::WeaponMods mods;
    units::TypeCatalog catalog{units::type_table()};
    MsvcRand rng{1};
    ProjectileSystem proj;
    WeaponSystem weapons;
    units::UnitList units;
    EventQueue events;
    FrameTime time;
    uint64_t tick = 0;
    std::vector<GameEvent> log;
    uint64_t cursor = 0;

    explicit WeaponFixture(units::AttrTable a, units::WeaponMods m = {})
        : attr(std::move(a)), mods(std::move(m)), proj(attr, mods), weapons({catalog, attr, mods, rng, proj}) {}

    units::UnitId add(const units::UnitSpec& spec) { return units.add(units::make_unit(spec)); }
    units::Unit& at(units::UnitId id) { return *units.find(id); }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            ++tick;
            events.begin_tick(tick);
            proj.tick(units, events, time, tick);     // Phase A
            weapons.tick(units, events, time, tick);  // Phase C
            events.read(cursor, [this](const GameEvent& e) { log.push_back(e); });
        }
    }
    int count(EventKind k) const {
        int n = 0;
        for (const GameEvent& e : log) n += e.kind == k;
        return n;
    }
};

}  // namespace restta::game
