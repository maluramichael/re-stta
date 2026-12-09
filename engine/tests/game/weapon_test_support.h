// Gemeinsames der Waffentests: Einheiten anlegen und die Werte der Installation laden (RESTTA_DATA).
#pragma once

#include "test.h"

#include "core/files.h"
#include "game/units/attr_table.h"
#include "game/units/unit.h"
#include "game/units/weapon_mods.h"

#include <string>

namespace restta::game::units {

// Einheit an pos mit voller Gesundheit; radius: Vorgabe der Einheit, wenn nicht angegeben.
inline Unit make_unit(TypeId type, UnitKind kind, Side side, vec3 pos, float health, float radius = Unit{}.radius) {
    Unit u;
    u.type = type;
    u.kind = kind;
    u.side = side;
    u.health = health;
    u.max_health = health;
    u.radius = radius;
    u.place(pos, 0.0f);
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
