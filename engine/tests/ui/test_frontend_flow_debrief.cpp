// Front End seit Welle 7 (w7-kampagne): Nachbesprechung, Niederlage, Speichern und Laden, Besprechung aller Level.
#include "../test.h"

#include "frontend_flow_rig.h"

#include "assets/b2d.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/tasks.h"
#include "game/campaign.h"
#include "game/flow.h"
#include "game/research.h"
#include "game/units/loadout_table.h"
#include "game/units/platoon_presets.h"
#include "game/units/preset_table.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game_data/locale.h"
#include "game_data/platoon_file.h"
#include "input/input_frame.h"
#include "mission/level_table.h"
#include "mission/mission_result.h"
#include "ui/button.h"
#include "ui/editbox.h"
#include "ui/frame_widget.h"
#include "ui/frontend/campaign.h"
#include "ui/frontend/campaign_parts.h"
#include "ui/frontend/front_end.h"
#include "ui/frontend/frontend_screen.h"
#include "ui/frontend/frontend_table.h"
#include "ui/frontend/main_menu.h"
#include "ui/frontend/training_select.h"
#include "ui/screen.h"
#include "ui/text.h"

#include <array>
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

using namespace restta;
using namespace frontend_flow;
namespace fe = restta::ui::frontend;

namespace {

int strike_count(const game_data::PlatoonFile& p) {
    int n = 0;
    for (int slot = 36; slot <= 56; ++slot) n += p.units[static_cast<size_t>(slot)] ? 1 : 0;
    return n;
}

// Erster belegter Platz des Strike Teams (36 bis 56), -1 ohne.
int first_strike_slot(const game_data::PlatoonFile& p) {
    int first = -1;
    for (int slot = 36; slot <= 56 && first < 0; ++slot)
        if (p.units[static_cast<size_t>(slot)]) first = slot;
    return first;
}

// Rahmen der Nachbesprechung, dann 2 s Warten bis zum ersten Soldaten (first).
void check_debrief_start(Rig& r, fe::CampaignScreen* camp, int first) {
    // Rahmen wie 0x51e550: MissionDebrief links, MissionResults rechts, Strike Team versteckt.
    CHECK_EQ(camp->page_frame().root->rect.x0, 0.0f);
    if (camp->results_frame()) CHECK_EQ(camp->results_frame().root->rect.x0, 640.0f - camp->results_frame().width);
    CHECK(!camp->strike_team().root->visible());
    // Zählung (game::DebriefTally): 2 s Warten im Zustand 0, dann der erste Soldat.
    CHECK_EQ(camp->debrief_state(), 0);
    CHECK_EQ(camp->result_slot(), -1);
    for (int i = 0; i < 61; ++i) r.tick();
    CHECK_EQ(camp->debrief_state(), 1);
    CHECK_EQ(camp->result_slot(), first - 36);
    CHECK(r.widget(fe::kExitDebrief) == nullptr);  // erst im Zustand 2
}

// Werte des gezeigten Soldaten: Gefallener mit Faktor 0.
void check_shown_soldier(Rig& r, debug::Registry& reg, int first) {
    r.draw();
    const std::string fe_text = debug_text(reg, "frontend");
    CHECK(debug::contains_nocase(fe_text, "seite: 2 (Nachbesprechung)"));
    CHECK(debug::contains_nocase(fe_text, "nachbesprechung: Level C1M2"));
    CHECK(debug::contains_nocase(fe_text, "soldat " + std::to_string(first) + ": "));
    CHECK(debug::contains_nocase(fe_text, "gefallen"));
}

// Zählung bis ExitDebrief; je Soldat 1,5 s Zählen und 0,5 s Pause (keine Medaillen nach C1M2), Gefallene ebenso.
void count_to_exit(Rig& r, fe::CampaignScreen* camp, const game_data::PlatoonFile& before) {
    int ticks = 0;
    for (; ticks < 21 * 100 && !r.widget(fe::kExitDebrief); ++ticks) r.tick();
    CHECK(ticks >= (strike_count(before) - 1) * 60);
    CHECK_EQ(camp->debrief_state(), 2);
    REQUIRE(r.widget(fe::kExitDebrief) != nullptr);
    // Nach c1m2 keine Aufrüstungen (0x51fd40): alle UG-Knöpfe aus.
    CHECK(!camp->tally().upgrades());
    for (int id = fe::kUpgrade0; id <= fe::kUpgrade13; ++id) CHECK(r.widget(id) == nullptr);
}

// Debug-Befehl campaign in der Übersicht nach dem Sieg in C1M2 (Zug after).
void check_campaign_after_c1m2(debug::Registry& reg, const game_data::PlatoonFile& after) {
    const std::string camp_text = debug_text(reg, "campaign");
    CHECK(debug::contains_nocase(camp_text, "level: C1M3"));
    CHECK(debug::contains_nocase(camp_text, "naechster_level: C1M4"));
    CHECK(debug::contains_nocase(camp_text, "training: nein"));
    CHECK(debug::contains_nocase(camp_text, "letzter_einsatz: C1M2"));
    CHECK(debug::contains_nocase(camp_text, "ausgang: Sieg"));
    CHECK(debug::contains_nocase(camp_text, "gespeichert: inplay.plt ("));
    CHECK(debug::contains_nocase(camp_text, "plaetze: " + std::to_string(strike_count(after)) + " belegt"));
}

// Front End im Modus mode nach Ausgang o: Hauptmenü, Debug-Text der Kampagne, nichts geschrieben, dann ExitGame.
void check_lost_mode(Rig& r, debug::Registry& reg, int64_t mode, mission::MissionOutcome o) {
    r.start(mode);
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    const std::string text = debug_text(reg, "campaign");
    CHECK(debug::contains_nocase(text, "letzter_einsatz: C1M2"));
    CHECK(
        debug::contains_nocase(text, o == mission::MissionOutcome::Lost ? "ausgang: Niederlage" : "ausgang: Abbruch"));
    CHECK(r.host.written.empty());
    REQUIRE(r.click(fe::kExitGame));
}

struct BriefingCount {
    int maps = 0;
    int texts = 0;
};

// Besprechung des Levels e für den Zug der ersten Wurzel: Karte, Text, Zugplätze mit Grenze +0x90.
void check_level_briefing(Rig& r, const mission::LevelEntry& e, BriefingCount& count) {
    r.host.level_span = mission::level_table();
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kContinueGame));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    REQUIRE(r.click(fe::kOverviewLaunch));
    if (files::iequals(e.name, "ENDGAME")) {
        // ENDGAME springt ohne Besprechung in den Einsatz (Kopf von front_end.cpp, 0x58caa8).
        REQUIRE(r.host.selected.size() == 1);
        CHECK_EQ(r.host.selected[0].first, std::string("ENDGAME"));
        return;
    }
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageBriefing));
    // Belegt: alle 24 Level außer ENDGAME haben eine Karte in FrontEndTacMaps.b2d und einen Missionstext.
    const bool has_map = !camp->map_rect().empty();
    count.maps += has_map ? 1 : 0;
    if (!has_map) std::printf("  Karte fehlt: %s\n", std::string(e.name).c_str());
    const fe::LevelTeamLimit* lim = fe::level_team_limit(e.name);
    REQUIRE(lim != nullptr);
    CHECK_EQ(camp->strike_limit(), lim->max_units);
    CHECK_EQ(camp->strike_count(), 4);
    r.draw();
    bool briefing = false;
    for (const DrawnText& t : r.host.text_renderer.drawn) briefing = briefing || t.block;
    count.texts += briefing ? 1 : 0;
    const std::string counter = "4/" + std::to_string(lim->max_units);
    CHECK(r.host.text_renderer.find(counter) != nullptr);
}

}  // namespace

TEST("ui: frontend Nachbesprechung schreibt inplay.plt mit dem nächsten Level (Modus 1, Sieg C1M2)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_debrief", &data);
    if (!data) REQUIRE(put_platoon(root, game_data::kSlotInPlay, campaign_platoon("c1m2")));
    Rig r(root, data, test::temp_dir("frontend_debrief_saves"));
    r.host.level_span = mission::level_table();
    const auto before = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
    REQUIRE(before.ok());
    REQUIRE(files::iequals(before->current_level, "c1m2"));
    const int first = first_strike_slot(*before);
    REQUIRE(first >= 36);
    r.host.result = won_result(*before, "C1M2", first);
    r.start(game::kFrontEndCampaign);
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    REQUIRE(camp->debriefing().has_value());
    const game::Debriefing d = *camp->debriefing();
    CHECK_EQ(d.fallen, 1);
    CHECK_EQ(d.recruits, 0);  // nach C1M2 kein Nachschub (0x51fa36)
    CHECK(d.points_awarded);
    CHECK_EQ(d.after.upgrade_points, before->upgrade_points + d.score);
    check_debrief_start(r, camp, first);
    check_shown_soldier(r, reg, first);
    count_to_exit(r, camp, *before);
    REQUIRE(r.click(fe::kExitDebrief));
    // Geschrieben: inplay.plt mit C1M3, ohne den Gefallenen, byte-gleich wieder gelesen.
    REQUIRE(!r.host.written.empty());
    CHECK_EQ(r.host.written.back().first, std::string("inplay.plt"));
    const auto after = check_written(r.host.written.back().second);
    REQUIRE(after.has_value());
    CHECK_EQ(after->current_level, std::string("C1M3"));
    CHECK_EQ(after->upgrade_points, before->upgrade_points + d.score);
    CHECK_EQ(strike_count(*after), strike_count(*before) - 1);
    // Die Dateischicht sieht den neuen Stand (erste Wurzel, 13.14).
    const auto reread = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
    REQUIRE(reread.ok());
    CHECK_EQ(reread->current_level, std::string("C1M3"));
    // Übersicht mit dem nächsten Level, LaunchTeam meldet ihn.
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    check_campaign_after_c1m2(reg, *after);
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    CHECK_EQ(static_cast<fe::CampaignScreen*>(r.top())->page(), static_cast<int>(fe::CampaignScreen::kPageBriefing));
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string("C1M3"));
    CHECK(!r.host.selected[0].second);
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend Niederlage und Abbruch führen ins Hauptmenü und schreiben nichts (Tabelle 3.7)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_debrief_lost", &data);
    if (!data) REQUIRE(put_platoon(root, game_data::kSlotInPlay, campaign_platoon("C1M2")));
    Rig r(root, data, test::temp_dir("frontend_debrief_lost_saves"));
    const auto before = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
    REQUIRE(before.ok());
    mission::MissionResult res = won_result(*before, "C1M2", -1);
    for (const mission::MissionOutcome o : {mission::MissionOutcome::Lost, mission::MissionOutcome::Aborted}) {
        res.outcome = o;
        r.host.result = res;
        // Die Wurzel legt nach Niederlage und Abbruch Modus 0 an (game/flow.cpp, 0x402bc8); kommt trotzdem Modus 1,
        // führt auch er ins Hauptmenü.
        for (const int64_t mode : {game::kFrontEndMainMenu, game::kFrontEndCampaign}) check_lost_mode(r, reg, mode, o);
    }
    CHECK(r.host.written.empty());
    const auto after = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
    REQUIRE(after.ok());
    CHECK_EQ(after->current_level, before->current_level);
}

TEST("ui: frontend Nachbesprechung: Ergebnis eines anderen Levels schreibt nichts fort") {
    bool data = false;
    const std::string root = game_root("frontend_debrief_other", &data);
    const std::string saves = test::temp_dir("frontend_debrief_other_saves");
    const game_data::PlatoonFile p = campaign_platoon("C1M3");
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));  // erste Wurzel: Zug schon in C1M3
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.host.result = won_result(p, "C1M2", -1);  // altes Ergebnis aus C1M2
    r.start(game::kFrontEndCampaign);
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    CHECK(!static_cast<fe::CampaignScreen*>(r.top())->debriefing().has_value());
    REQUIRE(r.click(fe::kExitDebrief));
    CHECK(r.host.written.empty());
    const auto again = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
    REQUIRE(again.ok());
    CHECK_EQ(again->current_level, std::string("C1M3"));
    CHECK_EQ(again->upgrade_points, p.upgrade_points);
}

TEST("ui: frontend Speichern unter einem Namen und Laden ergibt denselben Zug (0x25)") {
    bool data = false;
    const std::string root = game_root("frontend_loadsave", &data);
    if (!data) REQUIRE(put_platoon(root, game_data::kSlotInPlay, campaign_platoon("C1M4")));
    const std::string saves = test::temp_dir("frontend_loadsave_saves");
    game_data::PlatoonFile saved;
    {
        Rig r(root, data, saves);
        r.start(game::kFrontEndMainMenu);
        REQUIRE(r.click(fe::kContinueGame));
        REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
        REQUIRE(r.click(fe::kOverviewSave));
        REQUIRE(r.top_kind() == fe::LoadSaveScreen::kKind);
        auto* ls = static_cast<fe::LoadSaveScreen*>(r.top());
        CHECK(!r.enabled(fe::kSaveOk));
        REQUIRE(r.click(fe::kLoadSlot0 + 1));
        CHECK_EQ(ls->selection(), 1);
        REQUIRE(ls->name_box() != nullptr);
        ls->name_box()->set_text("Mein Stand");
        r.tick();
        CHECK(r.enabled(fe::kSaveOk));
        REQUIRE(r.click(fe::kSaveOk));
        REQUIRE(!r.host.written.empty());
        CHECK_EQ(r.host.written.back().first, std::string("sg1.plt"));
        const auto p = check_written(r.host.written.back().second);
        REQUIRE(p.has_value());
        CHECK_EQ(p->save_name, std::string("Mein Stand"));
        saved = *p;
        CHECK_EQ(r.top_kind(), fe::OverviewScreen::kKind);  // wie Hauptmenü mit 0: Weiterspielen
    }
    Rig r(root, data, saves);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kLoadGame));
    REQUIRE(r.top_kind() == fe::LoadSaveScreen::kKind);
    auto* ls = static_cast<fe::LoadSaveScreen*>(r.top());
    CHECK_EQ(ls->slot_text(1), std::string("Mein Stand"));
    CHECK(r.widget(fe::kLoadSlot0) == nullptr);  // leerer Platz beim Laden aus
    REQUIRE(r.click(fe::kLoadSlot0 + 1));
    r.tick();
    CHECK(r.enabled(fe::kLoadOk));
    REQUIRE(r.click(fe::kLoadOk));
    REQUIRE(!r.host.written.empty());
    CHECK_EQ(r.host.written.back().first, std::string("inplay.plt"));  // LS_LOAD_OK schreibt den laufenden Zug
    auto loaded = check_written(r.host.written.back().second);
    REQUIRE(loaded.has_value());
    loaded->created.clear();
    saved.created.clear();
    CHECK(*loaded == saved);
    CHECK_EQ(r.top_kind(), fe::OverviewScreen::kKind);
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.selected.size() == 1);
    CHECK(files::iequals(r.host.selected[0].first, saved.current_level));
}

TEST("ui: frontend Besprechung aller 25 Level: Karte, Text, Zugplätze mit Grenze +0x90") {
    bool data = false;
    const std::string root = game_root("frontend_briefings", &data);
    if (!data) SKIP("RESTTA_DATA fehlt");
    const game_data::PlatoonFile base = campaign_platoon("C1M2");
    BriefingCount count;
    for (const mission::LevelEntry& e : mission::level_table()) {
        const std::string saves = test::temp_dir(("frontend_brief_" + std::string(e.name)).c_str());
        game_data::PlatoonFile p = base;
        p.current_level = std::string(e.name);
        REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
        Rig r(root, data, saves);
        check_level_briefing(r, e, count);
    }
    CHECK_EQ(count.maps, 24);
    CHECK_EQ(count.texts, 24);
}

TEST("ui: frontend Spielstände der Installation byte-gleich gelesen und geschrieben") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    int n = 0;
    for (const std::string& name : fs.list("platoons")) {
        if (name.size() < 4 || !files::iequals(std::string_view(name).substr(name.size() - 4), ".plt")) continue;
        const auto bytes = fs.read_all("platoons/" + name);
        REQUIRE(bytes.has_value());
        CHECK(check_written(*bytes).has_value());
        ++n;
    }
    CHECK(n >= 2);  // inplay.plt und training.plt
}

TEST("ui: frontend Nachbesprechung liest platoon_slot 0..20 wie 36..56") {
    mission::MissionResult r;
    r.level = "C1M3";
    r.outcome = mission::MissionOutcome::Won;
    mission::SoldierResult a;
    a.platoon_slot = 36;
    a.alive = false;
    a.kills = 3;
    a.bugholes = 1;
    a.captured = 2;
    a.experience = 55;
    mission::SoldierResult b;
    b.platoon_slot = 2;  // Zählung von game/units/unit.h
    b.kills = 5;
    r.soldiers = {a, b};
    r.retries = 1;
    r.platoon_medals = mission::kAwardCapture;
    const game::CampaignResult c = fe::CampaignScreen::campaign_result(r);
    CHECK(c.won);
    CHECK_EQ(c.platoon_medals, mission::kAwardCapture);
    CHECK(c.dead[0]);
    CHECK_EQ(c.stats[0].kills, 3);
    CHECK_EQ(c.stats[0].bugholes, 1);
    CHECK_EQ(c.stats[0].captured, 2);
    CHECK_EQ(c.stats[0].experience, 55);
    CHECK(!c.dead[2]);
    CHECK_EQ(c.stats[2].kills, 5);
    CHECK_EQ(c.retries, 1);
}

TEST("ui: frontend Nachbesprechung: a mod's research on the second page is bought and saved") {
    bool data = false;
    const std::string root = game_root("frontend_debrief_research", &data);
    if (!data) SKIP("RESTTA_DATA fehlt");  // needs the upgrade frame of the game
    game::Research tree;
    game::ResearchEntry rounds;
    rounds.id = "test:rounds";
    rounds.name = "Heavy rounds";
    rounds.cost = 20;
    rounds.needs = {"base_11"};
    tree.entries.push_back(rounds);

    game_data::PlatoonFile p = campaign_platoon("C1M3");
    p.upgrade_points = 500;
    const std::string saves = test::temp_dir("frontend_debrief_research_saves");
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.host.research_tree = &tree;
    r.host.result = won_result(p, "C1M3", -1);
    r.start(game::kFrontEndCampaign);
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    for (int i = 0; i < 61; ++i) r.tick();
    r.key(platform::Key::Space);
    for (int i = 0; i < 100 && !r.widget(fe::kExitDebrief); ++i) r.tick();
    REQUIRE(camp->debrief_state() == game::DebriefTally::kUpgrades);
    REQUIRE(camp->tally().upgrades());
    const int points = camp->debriefing()->after.upgrade_points;

    // Page 1: the game's rows. Page 2: the one of the mod, locked until base_11 (38 points) is bought.
    r.draw();
    CHECK(r.host.text_renderer.find("<  1/2  >") != nullptr);
    CHECK(r.host.text_renderer.find("Heavy rounds") == nullptr);
    r.key(platform::Key::PageDown);
    r.draw();
    CHECK(r.host.text_renderer.find("Heavy rounds") != nullptr);
    CHECK(r.widget(fe::kUpgrade0) == nullptr);
    // Hovering the gray row names what it waits for.
    r.move(static_cast<int>(camp->upgrades_frame().root->rect.x0) + 120, 52);
    r.tick();
    CHECK(!r.host.tooltips.empty() && r.host.tooltips.back().starts_with("Requires: "));
    r.key(platform::Key::PageDown);  // round to page 1
    REQUIRE(r.click(fe::kUpgrade0 + 10));
    r.key(platform::Key::PageDown);
    REQUIRE(r.click(fe::kUpgrade0));
    CHECK_EQ(camp->debriefing()->after.upgrade_points, points - 38 - 20);
    CHECK(camp->mod_researched(camp->mod_research_row("test:rounds")));

    REQUIRE(r.click(fe::kExitDebrief));
    REQUIRE(!r.host.written.empty());
    const auto after = check_written(r.host.written.back().second);
    REQUIRE(after.has_value());
    CHECK_EQ(after->upgrade_points, points - 38 - 20);
    CHECK(game::researched(tree, game::units::kUpgradeCount, *after,
                           game::units::TypeCatalog{game::units::type_table()}));
}
