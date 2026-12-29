// Tests für das Zusammenstellen des Strike Teams (game/campaign.h: move_soldier, step_specialist, auto_select).
// Ohne Spieldaten: erfundene Attributzeilen für ein paar Typen des Katalogs. Mit RESTTA_DATA: AutoSelect auf einem
// neuen Kampagnenzug gegen die interface.txt der Einsätze von Kapitel 1.
#include "test.h"

#include "campaign_test_support.h"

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
        for (const u::TypeId t : {medic, engineer}) {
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
    const Fake f;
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
    const Fake f;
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

TEST("game: Team AutoSelect drops the specialists a mission no longer allows") {
    const Fake f;
    u::PlatoonSoldiers p{};
    put(p, 54, named("A"));
    put(p, 55, named("B"));
    game::auto_select(p, f.ctx(0, 1));
    CHECK(p[54].has_value());
    CHECK(!p[55].has_value());
    REQUIRE(p[0].has_value());
    CHECK_EQ(at(p, 0).name, std::string("B"));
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
    const game::InstalledCampaign in(dir);
    const u::PresetContext pc = in.presets();
    MsvcRand rng(1);
    const std::tm now{};
    const game_data::PlatoonFile fresh = u::new_platoon_from_template({"Lt", "Zug", 0, 2}, {pc, rng}, now);
    const u::LoadoutContext loadout = in.loadout();
    const u::PlatoonUpgrades upgrades = game::platoon_upgrades(fresh, in.types);
    for (const char* level : {"c1m2", "c1m3", "c1m4", "c1m5", "c1m6", "c1m7"}) {
        auto mi = game_data::load_mission_interface(in.fs, level);
        REQUIRE(mi.ok());
        const game_data::InterfaceTable it = game_data::resolve_mission_interface(*mi, in.types, nullptr);
        const ui::frontend::LevelTeamLimit* lim = ui::frontend::level_team_limit(level);
        REQUIRE(lim != nullptr);
        const game::TeamContext ctx{loadout, it, upgrades, lim->max_units, lim->leader_94};
        u::PlatoonSoldiers p = u::soldiers_from_platoon(fresh, in.types);
        int before = 0;
        for (const auto& s : p) before += s ? 1 : 0;
        Diagnostics diag;
        game::auto_select(p, ctx, &diag);
        const game::LaunchCheck c = game::check_launch(p, it, in.attr, {lim->max_units, lim->leader_94});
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
        CHECK(game::check_launch(p, it, in.attr, {lim->max_units, lim->leader_94}).ok);
    }
}

namespace {

// Die 18 Anzüge 92 bis 109 wie in st_db_attr.txt: Flags 5 (männlich) bzw. 7 (weiblich), Klasse 0 bis 2 je Paar.
void add_suits(Fake& f) {
    for (int t = 92; t <= 109; ++t) {
        f.set(static_cast<u::TypeId>(t), (t % 2) ? 0x7u : 0x5u);
        f.attr.rows[static_cast<size_t>(t)].class_index = ((t - 92) / 2) % 3;
    }
}

}  // namespace

TEST("game: Anzugliste der Ausrüstung: Rang, Geschlecht und Kapitel (slot_rule_check_4b0f30)") {
    Fake f;
    add_suits(f);
    u::Soldier m = named("M", 2);  // Rang 2, männliches Gesicht (22)
    m.face = 22;
    // Kapitel 1 (0): nur Klasse 2 aus der Zeile des Rangs 2 (108, 109, 106, 107, 102, 103, 100, 101): Marauder 2,
    // Scout 2.
    CHECK(game::suit_choices(m, 0, f.attr) == (std::vector<u::TypeId>{102, 108}));
    // Kapitel 2 (1): Klasse 1 und 2: dazu Marauder 1 (100) und Scout 1 (106).
    CHECK(game::suit_choices(m, 1, f.attr) == (std::vector<u::TypeId>{100, 102, 106, 108}));
    // Kapitel 3 (2): alle Klassen der Zeile, gleiche Menge wie Kapitel 2, denn die Zeile des Rangs 2 hat keine Klasse
    // 0.
    CHECK(game::suit_choices(m, 2, f.attr) == (std::vector<u::TypeId>{100, 102, 106, 108}));
    // Rang 3 hat Klasse 0: Command 0 ist nicht in der Zeile, Marauder 0 (98) und Scout 0 (104) schon.
    u::Soldier m3 = named("M3", 3);
    m3.face = 22;
    CHECK(game::suit_choices(m3, 2, f.attr) == (std::vector<u::TypeId>{96, 98, 100, 102, 104, 106, 108}));
    CHECK(game::suit_choices(m3, 0, f.attr) == (std::vector<u::TypeId>{96, 102, 108}));
    // Weiblich (Gesicht 84): die Typen mit Flag 2.
    u::Soldier w = named("W", 2);
    w.face = 84;
    CHECK(game::suit_choices(w, 0, f.attr) == (std::vector<u::TypeId>{103, 109}));
    // Rang 0 und Rang 7: keine Anzüge; ein Spezialist trägt keinen.
    u::Soldier r0 = named("R0", 0);
    r0.face = 22;
    CHECK(game::suit_choices(r0, 2, f.attr).empty());
    u::Soldier r7 = named("R7", 7);
    r7.face = 22;
    CHECK(game::suit_choices(r7, 2, f.attr).empty());
    u::Soldier sp = named("SP", 2);
    sp.face = 22;
    sp.specialist = f.medic;
    CHECK(game::suit_choices(sp, 0, f.attr).empty());
    // Ein Kapitel außerhalb 0..2 lässt nichts durch (das Original vergleicht dann gegen keinen der drei Fälle).
    CHECK(game::suit_choices(m, 3, f.attr).empty());
}

TEST("game: Anzug anlegen setzt den Anzug und die Vorgaben seines Typs, die Werte kommen mit dem Anzug") {
    Fake f;
    add_suits(f);
    // ARM des Anzugs 108 (Scout 2) wie in st_db_attr.txt: 25; RANGE 20.
    f.attr.rows[108].stats.arm = 25;
    f.attr.rows[108].stats.range = 20;
    f.attr.rows[u::kDefaultSoldierType].stats.hp = 50;
    u::Soldier s = named("Scout", 2);
    s.face = 22;
    s.stats = {10, 20, 30, 40, 5, 6, 0};  // ARM 0
    const bool female = u::face_is_female(s.face);
    u::assign_type(s, {108, u::sex_from(female), &f.upgrades}, f.loadout);
    CHECK_EQ(s.suit, u::TypeId{108});
    CHECK_EQ(s.effective_type(), u::TypeId{108});
    const u::SoldierStats st = u::effective_stats(s, f.attr);
    CHECK_EQ(st[static_cast<size_t>(u::SoldierStat::Arm)], 25.0f);
    CHECK_EQ(st[static_cast<size_t>(u::SoldierStat::Range)], 50.0f);
    CHECK_EQ(st[static_cast<size_t>(u::SoldierStat::Hp)], 40.0f);  // der Anzug ändert HP nicht (Spalte 0)
}
