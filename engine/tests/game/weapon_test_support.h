// Gemeinsames der Waffentests: Einheiten anlegen und die Werte der Installation laden (RESTTA_DATA).
#pragma once

#include "test.h"

#include "core/files.h"
#include "game/units/attr_table.h"
#include "game/units/unit.h"
#include "game/units/weapon_mods.h"

#include <string>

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

}  // namespace restta::game::units
