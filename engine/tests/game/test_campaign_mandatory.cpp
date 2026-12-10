// Tests zur Pflichtausrüstung beim Einsatzstart (game::complete_mandatory, game::runtime_weapons) und gegen die
// interface.txt der Installation (mit RESTTA_DATA).
#include "test.h"

#include "core/files.h"
#include "core/random.h"
#include "exe_image.h"
#include "game/campaign.h"
#include "game/nova_bomb.h"
#include "game/units/loadout.h"
#include "game/units/platoon_presets.h"
#include "game/units/preset_table.h"
#include "game/units/promote_table.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game_data/mission_interface.h"
#include "game_data/platoon_file.h"

#include <cstdio>
#include <ctime>
#include <string>

using namespace restta;
namespace u = restta::game::units;

namespace {

// Tabellen ohne Spieldateien: leere Attributzeilen, Typkatalog der Exe-Tabelle.
struct Bare {
    u::AttrTable attr;
    u::LoadoutCatalog catalog = u::loadout_catalog(u::type_table());
};

u::Soldier named() {
    u::Soldier s;
    s.name = "S";
    return s;
}

}  // namespace

TEST("game: Pflicht beim Einsatzstart: erfüllt bleibt, sonst Zahl und Spezialist ohne den Leutnant umzurüsten") {
    Bare t;
    // Erfundene Attributzeilen: 122/123 Soldaten, 116/117 Pionier (Spezialist), 150 Waffe.
    auto row = [&](u::TypeId id, uint32_t flags) {
        t.attr.rows[static_cast<size_t>(id)].id = id;
        t.attr.rows[static_cast<size_t>(id)].flags = flags;
        t.attr.present[static_cast<size_t>(id)] = true;
    };
    row(122, 0);
    row(123, 0x2);
    row(116, u::kFlagSpecialist | u::kFlagPlayerItem);
    row(117, u::kFlagSpecialist | u::kFlagPlayerItem | 0x2);
    row(150, u::kFlagWeapon | u::kFlagPlayerItem);
    const u::LoadoutContext loadout{t.attr, t.catalog, {}};
    u::PlatoonSoldiers s;
    for (const int slot : {0, 36, 37, 38}) {
        s[static_cast<size_t>(slot)] = named();
        s[static_cast<size_t>(slot)]->base = 122;
    }
    game_data::InterfaceTable it{};
    const u::PlatoonUpgrades up;
    const game::TeamContext ctx{loadout, it, up, 18, 1};
    const u::TypeId lieutenant = s[36]->equipment[1];
    CHECK(!game::complete_mandatory(s, ctx));
    CHECK(s[0].has_value());
    CHECK(!s[54].has_value());
    // Spezialist (C2M2): kommt auf den Führerplatz, kein Soldat bekommt den Typ als Waffe.
    it[116].mandatory = true;
    it[116].mandatory_count = 1;
    CHECK(game::complete_mandatory(s, ctx));
    REQUIRE(s[54].has_value());
    CHECK_EQ(s[54]->specialist, 116);
    CHECK_EQ(s[36]->equipment[1], lieutenant);
    CHECK_EQ(s[36]->specialist, u::kNoType);
    CHECK(game::check_launch(s, it, t.attr, 18, 1).ok);
    CHECK(!game::complete_mandatory(s, ctx));
}

TEST("game: Pflicht beim Einsatzstart: reicht das Team nicht, wird vorher aufgefüllt") {
    Bare t;
    auto row = [&](u::TypeId id, uint32_t flags) {
        t.attr.rows[static_cast<size_t>(id)].id = id;
        t.attr.rows[static_cast<size_t>(id)].flags = flags;
        t.attr.present[static_cast<size_t>(id)] = true;
    };
    row(122, 0);
    const u::LoadoutContext loadout{t.attr, t.catalog, {}};
    u::PlatoonSoldiers s;
    for (const int slot : {0, 1, 36}) {
        s[static_cast<size_t>(slot)] = named();
        s[static_cast<size_t>(slot)]->base = 122;
    }
    game_data::InterfaceTable it{};
    it[122].mandatory = true;  // drei Soldaten, im Team steht einer
    it[122].mandatory_count = 3;
    const u::PlatoonUpgrades up;
    CHECK(game::complete_mandatory(s, game::TeamContext{loadout, it, up, 3, 0}));
    CHECK(s[37].has_value());
    CHECK(s[38].has_value());
    CHECK(!s[0].has_value());
}

TEST("game: Nova-Bombe aus dem Technikplatz steht in einem Waffenplatz der Einheit") {
    u::Soldier s;
    s.equipment = {10, u::kNoType, u::kNoType, u::kNoType};
    CHECK_EQ(game::runtime_weapons(s)[1], u::kNoType);
    s.equipment = {10, 11, u::kNoType, game::kNovaBombType};
    CHECK_EQ(game::runtime_weapons(s)[0], 10);
    CHECK_EQ(game::runtime_weapons(s)[1], game::kNovaBombType);
    s.equipment = {u::kNoType, 11, game::kNovaBombType, u::kNoType};
    CHECK_EQ(game::runtime_weapons(s)[0], game::kNovaBombType);
    CHECK_EQ(game::runtime_weapons(s)[1], 11);
}

TEST("game: Kampagne Pflichtausrüstung der Installation (Vorlagen, Spielstände, alle interface.txt)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto attr = u::load_db_attr(fs);
    auto promote = u::load_promote(fs);
    REQUIRE(attr.ok());
    REQUIRE(promote.ok());
    const u::LoadoutCatalog catalog = u::loadout_catalog(u::type_table());
    const u::TypeCatalog types{u::type_table()};
    const u::PresetContext pc{*attr, *promote, catalog, types, {}};
    auto table_of = [&](std::string_view level) {
        auto mi = game_data::load_mission_interface(fs, level);
        return mi ? game_data::resolve_mission_interface(*mi, types) : game_data::InterfaceTable{};
    };
    // Grenzen +0x90 und +0x94 der Leveltabelle 0x596478 aus der Exe.
    test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("keine Nvidia-Exe");
    auto limits_of = [&](std::string_view level) {
        for (uint32_t i = 0; i < 25; ++i) {
            const uint32_t e = 0x596478 + i * 0xc8;
            if (files::iequals(exe.cstring(exe.u32(e + 4)), level))
                return std::pair<int, int>{exe.i32(e + 0x90), exe.i32(e + 0x94)};
        }
        return std::pair<int, int>{0, 0};
    };
    auto check = [&](const game_data::PlatoonFile& p, std::string_view level) {
        const auto [max_units, max_leaders] = limits_of(level);
        const u::PlatoonSoldiers s = u::soldiers_from_platoon(p, types);
        const game::LaunchCheck c = game::check_launch(s, table_of(level), *attr, max_units, max_leaders);
        std::string missing;
        for (const int t : c.missing) missing += " " + std::string(types.name_of(t));
        for (const int t : c.too_many) missing += " zu viel " + std::string(types.name_of(t));
        std::printf("  %s: %s (Plätze %d/%d, Führer %d/%d)%s\n", std::string(level).c_str(), c.ok ? "frei" : "gesperrt",
                    c.strike, c.max_units, c.leaders, c.max_leaders, missing.c_str());
        return c;
    };
    // Trainingsvorlagen 0..3 auf ihrem Level: der Weg TR_1 bis TR_4 muss starten können (C1M1B und C1M1D sind
    // gesperrte Level ohne Ausrüstung, C1M1A ist Meilenstein 6).
    for (int preset = 0; preset < 4; ++preset) {
        MsvcRand rng(1);
        const std::tm now{};
        auto p = u::new_platoon_from_preset(preset, pc, rng, now);
        REQUIRE(p.ok());
        const game::LaunchCheck c = check(*p, p->current_level);
        // C1M1C (Vorlage 2) verlangt das Fanggewehr; der Ausrüstungsbildschirm ist dort frei (0x528870).
        if (!files::iequals(p->current_level, "c1m1c")) CHECK(c.ok);
    }
    // Spielstände der Installation auf ihrem Level (inplay.plt: C1M2, Weg der Abnahme von Meilenstein 7).
    for (const int slot : {game_data::kSlotInPlay, game_data::kSlotTraining}) {
        auto p = game_data::load_platoon(fs, slot);
        if (!p) continue;
        check(*p, p->current_level);
    }
    // Neuer Kampagnenzug (C1M2).
    MsvcRand rng(1);
    const std::tm now{};
    const game_data::PlatoonFile fresh =
        u::new_platoon_from_template(u::PlatoonTemplate{"Rico", "Alpha", 0, 2}, pc, rng, now);
    check(fresh, fresh.current_level);
    // Direktstart mit Vorlage: nach complete_mandatory fehlt in keinem Einsatz etwas.
    for (const std::string_view level : {"c1m1b", "c1m1c", "c1m2", "c1m5", "c2m1", "c2m2", "c3m1", "c3m2", "c3m7"}) {
        const auto [max_units, max_leaders] = limits_of(level);
        u::PlatoonSoldiers s = u::soldiers_from_platoon(fresh, types);
        const game_data::InterfaceTable it = table_of(level);
        const u::LoadoutContext loadout{*attr, catalog, {}};
        const u::PlatoonUpgrades up = game::platoon_upgrades(fresh, types);
        CHECK(game::complete_mandatory(s, {loadout, it, up, max_units, max_leaders}));
        const game::LaunchCheck c = game::check_launch(s, it, *attr, max_units, max_leaders);
        std::printf("  %s ergänzt: Pflicht fehlt %zu\n", std::string(level).c_str(), c.missing.size());
        CHECK(c.missing.empty());
    }
}
