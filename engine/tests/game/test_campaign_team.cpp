// Tests für das Zusammenstellen des Strike Teams (game/campaign.h: move_soldier, step_specialist, auto_select).
// Ohne Spieldaten: erfundene Attributzeilen für ein paar Typen des Katalogs. Mit RESTTA_DATA: AutoSelect auf einem
// neuen Kampagnenzug gegen die interface.txt der Einsätze von Kapitel 1.
#include "test.h"

#include "core/files.h"
#include "core/random.h"
#include "game/campaign.h"
#include "game/units/loadout.h"
#include "game/units/platoon_presets.h"
#include "game/units/preset_table.h"
#include "game/units/promote_table.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game_data/mission_interface.h"
#include "ui/frontend/frontend_table.h"

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <string>

using namespace restta;
namespace u = restta::game::units;

namespace {

u::TypeId type_named(std::string_view name) {
    const u::TypeCatalog types{u::type_table()};
    const auto t = types.index_of(name);
    REQUIRE(t.has_value());
    return static_cast<u::TypeId>(*t);
}

// Attributzeilen: Sanitäter und Pionier (je männlich und weiblich) als Spezialisten.
struct Fake {
    u::AttrTable attr;
    u::LoadoutCatalog catalog = u::loadout_catalog(u::type_table());
    game_data::InterfaceTable it{};
    u::PlatoonUpgrades upgrades;
    u::LoadoutContext loadout{attr, catalog, {}};
    u::TypeId medic = type_named("ST_UNIT_TYPE_TERRAN_MEDIC");
    u::TypeId engineer = type_named("ST_UNIT_TYPE_TERRAN_COMBATENG");

    Fake() {
        for (u::TypeId t : {medic, engineer}) {
            set(t, 0x11);
            set(static_cast<u::TypeId>(t + 1), 0x13);
        }
        set(u::kDefaultSoldierType, 0x1);
        set(u::kDefaultSoldierTypeFem, 0x3);
    }
    void set(u::TypeId t, uint32_t flags) {
        attr.rows[static_cast<size_t>(t)].id = t;
        attr.rows[static_cast<size_t>(t)].flags = flags;
        attr.present[static_cast<size_t>(t)] = true;
    }
    game::TeamContext ctx(int max_units, int max_leaders) const {
        return game::TeamContext{loadout, it, upgrades, max_units, max_leaders};
    }
};

u::Soldier named(std::string_view name, int rank = 0) {
    u::Soldier s;
    s.name = std::string(name);
    s.rank = rank;
    s.stats = {10, 20, 30, 100, 5, 6, 7};
    return s;
}

void put(u::PlatoonSoldiers& p, int slot, u::Soldier s) {
    s.slot = slot;
    p[static_cast<size_t>(slot)] = std::move(s);
}

const u::Soldier& at(const u::PlatoonSoldiers& p, int slot) {
    REQUIRE(p[static_cast<size_t>(slot)].has_value());
    return *p[static_cast<size_t>(slot)];
}

}  // namespace

TEST("game: Team Umsetzen zwischen Reserve und Strike Team (0x826), Grenze der Plätze") {
    Fake f;
    u::PlatoonSoldiers p{};
    put(p, 0, named("R"));
    put(p, 36, named("A"));
    put(p, 37, named("B"));
    // Reserve auf einen leeren Platz: nur unter der Grenze.
    CHECK(!game::move_soldier(p, 0, 38, f.ctx(2, 0)));
    CHECK(p[0].has_value());
    CHECK(game::move_soldier(p, 0, 38, f.ctx(3, 0)));
    CHECK(!p[0].has_value());
    CHECK_EQ(at(p, 38).name, std::string("R"));
    // Strike Team auf Strike Team und zurück in die Reserve: Tausch ohne Grenze.
    CHECK(game::move_soldier(p, 38, 36, f.ctx(0, 0)));
    CHECK_EQ(at(p, 36).name, std::string("R"));
    CHECK_EQ(at(p, 38).name, std::string("A"));
    CHECK(game::move_soldier(p, 36, 5, f.ctx(0, 0)));
    CHECK_EQ(at(p, 5).name, std::string("R"));
    CHECK(!p[36].has_value());
    // Nichts zu tun: leerer Ausgang, gleicher Platz, außerhalb.
    CHECK(!game::move_soldier(p, 36, 37, f.ctx(12, 0)));
    CHECK(!game::move_soldier(p, 37, 37, f.ctx(12, 0)));
    CHECK(!game::move_soldier(p, 37, 57, f.ctx(12, 0)));
}

TEST("game: Team Truppführerplätze vergeben und nehmen die Ausbildung (0x826, 0x4b0df0)") {
    Fake f;
    u::PlatoonSoldiers p{};
    put(p, 36, named("A"));
    put(p, 37, named("B"));
    // Ohne erlaubten Führerplatz geht nichts.
    CHECK(!game::move_soldier(p, 36, 54, f.ctx(12, 0)));
    // Leerer Führerplatz: der erste mögliche Spezialist (kleinste Typnummer über 0, passend zum Geschlecht).
    CHECK(game::move_soldier(p, 36, 54, f.ctx(12, 1)));
    const u::TypeId first = std::min(f.medic, f.engineer), second = std::max(f.medic, f.engineer);
    CHECK_EQ(at(p, 54).specialist, first);
    // Pfeile: hoch zum zweiten Typ, nicht weiter, wieder zurück.
    u::Soldier s = at(p, 54);
    CHECK_EQ(game::next_specialist(s, 1, f.ctx(12, 1)), second);
    CHECK_EQ(game::next_specialist(s, -1, f.ctx(12, 1)), u::kNoType);
    CHECK(game::step_specialist(s, 1, f.ctx(12, 1)));
    CHECK_EQ(s.specialist, second);
    CHECK(!game::step_specialist(s, 1, f.ctx(12, 1)));
    // [excluded] überspringt der Wechsel.
    f.it[static_cast<size_t>(second)].excluded = true;
    CHECK_EQ(game::next_specialist(at(p, 54), 1, f.ctx(12, 1)), u::kNoType);
    f.it[static_cast<size_t>(second)].excluded = false;
    // Auf einen belegten Platz: der Soldat dort übernimmt die Ausbildung, der Gezogene verliert sie.
    CHECK(game::move_soldier(p, 54, 37, f.ctx(12, 1)));
    CHECK_EQ(at(p, 54).name, std::string("B"));
    CHECK_EQ(at(p, 54).specialist, first);
    CHECK_EQ(at(p, 37).name, std::string("A"));
    CHECK_EQ(at(p, 37).specialist, u::kNoType);
    // Vom Führerplatz in die Reserve: ohne Ausbildung.
    CHECK(game::move_soldier(p, 54, 0, f.ctx(12, 1)));
    CHECK_EQ(at(p, 0).specialist, u::kNoType);
    // Normaler Soldat: keine Pfeile.
    CHECK_EQ(game::next_specialist(at(p, 0), 1, f.ctx(12, 1)), u::kNoType);
}

TEST("game: Team AutoSelect füllt das Strike Team bis zur Grenze mit den Besten (0x521ae0 Schritt 1)") {
    Fake f;
    u::PlatoonSoldiers p{};
    put(p, 36, named("Lt", 5));
    for (int i = 0; i < 8; ++i) put(p, i, named("R" + std::to_string(i), i == 6 ? 3 : 0));
    game::auto_select(p, f.ctx(4, 0));
    CHECK_EQ(game::count_strike_rank_slots(p), 4);
    CHECK_EQ(at(p, 36).name, std::string("Lt"));
    CHECK_EQ(at(p, 37).name, std::string("R6"));  // der beste Reservist zuerst
    // Zu viele: die Schlechtesten gehen zurück in die Reserve.
    game::auto_select(p, f.ctx(2, 0));
    CHECK_EQ(game::count_strike_rank_slots(p), 2);
    CHECK_EQ(at(p, 36).name, std::string("Lt"));
    CHECK_EQ(at(p, 37).name, std::string("R6"));
    int total = 0;
    for (const auto& s : p) total += s ? 1 : 0;
    CHECK_EQ(total, 9);
}

TEST("game: Team AutoSelect besetzt Führerplätze mit Pflicht-Spezialisten (Schritt 3)") {
    Fake f;
    u::PlatoonSoldiers p{};
    put(p, 36, named("Lt", 5));
    put(p, 0, named("R", 1));
    put(p, 1, named("S", 0));
    f.it[static_cast<size_t>(f.medic)].mandatory = true;
    f.it[static_cast<size_t>(f.medic)].mandatory_count = 1;
    game::auto_select(p, f.ctx(1, 1));
    CHECK_EQ(at(p, 54).name, std::string("R"));
    CHECK_EQ(at(p, 54).specialist, f.medic);
    CHECK_EQ(at(p, 54).flags, 0u);
    // Ohne Führerplatz meldet der Schritt, statt abzubrechen.
    u::PlatoonSoldiers q{};
    put(q, 36, named("Lt", 5));
    Diagnostics diag;
    game::auto_select(q, f.ctx(1, 0), &diag);
    REQUIRE(!diag.empty());
    CHECK_EQ(diag.front().code, std::string(game::kCampaignDiagAutoSelect));
}

TEST("game: Team AutoSelect auf dem neuen Zug erfüllt die Pflicht der Einsätze von Kapitel 1 (Daten)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt (st_db_attr.txt, st_promote.txt, interface.txt)");
    const files::FileSystem fs(dir);
    auto attr = u::load_db_attr(fs);
    auto promote = u::load_promote(fs);
    REQUIRE(attr.ok());
    REQUIRE(promote.ok());
    const u::LoadoutCatalog catalog = u::loadout_catalog(u::type_table());
    const u::TypeCatalog types{u::type_table()};
    const u::PresetContext pc{*attr, *promote, catalog, types, {}};
    MsvcRand rng(1);
    const std::tm now{};
    const game_data::PlatoonFile fresh = u::new_platoon_from_template({"Lt", "Zug", 0, 2}, pc, rng, now);
    const u::LoadoutContext loadout{*attr, catalog, {}};
    const u::PlatoonUpgrades upgrades = game::platoon_upgrades(fresh, types);
    for (const char* level : {"c1m2", "c1m3", "c1m4", "c1m5", "c1m6", "c1m7"}) {
        auto mi = game_data::load_mission_interface(fs, level);
        REQUIRE(mi.ok());
        const game_data::InterfaceTable it = game_data::resolve_mission_interface(*mi, types, nullptr);
        const ui::frontend::LevelTeamLimit* lim = ui::frontend::level_team_limit(level);
        REQUIRE(lim != nullptr);
        const game::TeamContext ctx{loadout, it, upgrades, lim->max_units, lim->leader_94};
        u::PlatoonSoldiers p = u::soldiers_from_platoon(fresh, types);
        int before = 0;
        for (const auto& s : p) before += s ? 1 : 0;
        Diagnostics diag;
        game::auto_select(p, ctx, &diag);
        const game::LaunchCheck c = game::check_launch(p, it, *attr, lim->max_units, lim->leader_94);
        if (!c.ok || !diag.empty())
            std::printf("    %s: %zu fehlen, %zu Hinweise, %d/%d + %d/%d\n", level, c.missing.size(), diag.size(),
                        c.strike, c.max_units, c.leaders, c.max_leaders);
        CHECK(c.ok);
        CHECK_EQ(c.strike, lim->max_units);
        int after = 0;
        for (const auto& s : p) after += s ? 1 : 0;
        CHECK_EQ(after, before);  // niemand geht verloren
        // Zweimal hintereinander bleibt der Start frei.
        game::auto_select(p, ctx);
        CHECK(game::check_launch(p, it, *attr, lim->max_units, lim->leader_94).ok);
    }
}
