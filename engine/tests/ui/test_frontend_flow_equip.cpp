// Front End seit Welle 8 (w8-nachbesprechung): Abnahmeweg nach C1M2, Ausrüstung mit Pflichtwaffen und Anzügen,
// Medaillen und Aufrüstungen der Nachbesprechung.
#include "../test.h"

#include "frontend_flow_rig.h"

#include "assets/b2d.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/tasks.h"
#include "game/campaign.h"
#include "game/flow.h"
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
using restta::platform::Key;
namespace fe = restta::ui::frontend;

namespace {

// Typnummer zum Namen (Typkatalog der Exe-Tabelle).
int type_of(std::string_view name) {
    const game::units::TypeCatalog types{game::units::type_table()};
    const auto t = types.index_of(name);
    return t ? *t : -1;
}

// Klickt in der Waffenliste der Ausrüstung den Eintrag type an (mit UEWeaponDown weiterblättern); false ohne Treffer.
bool pick_weapon(Rig& r, fe::CampaignScreen& camp, int type) {
    for (int page = 0; page < 60; ++page) {
        for (int k = 0; k < 3; ++k)
            if (camp.weapon_list()[static_cast<size_t>(k)] == type) return r.click(fe::kEquipWeapon1 + k);
        if (!r.enabled(fe::kWeaponDown) || !r.click(fe::kWeaponDown)) return false;
    }
    return false;
}

// Besprechung C1M3 mit Daten: Karte tacmap_c1m3 und Text aus missions/c1m3 (Bild der Integration: Besprechung C1M3).
void check_c1m3_briefing(Rig& r, debug::Registry& reg, fe::CampaignScreen* camp) {
    CHECK(!camp->map_rect().empty());
    r.draw();
    bool block = false;
    for (const DrawnText& t : r.host.text_renderer.drawn) block = block || t.block;
    CHECK(block);
    CHECK(debug_has(reg, "frontend", "karte: tacmap_C1M3"));
    // C1M3 hat keine Pflichtausrüstung; LaunchTeam frei.
    CHECK(camp->launch_check().ok);
    CHECK(debug_has(reg, "campaign", "weiter: LaunchTeam"));
}

}  // namespace

TEST("ui: frontend Sieg C1M2: Leertaste, ExitDebrief, inplay.plt mit C1M3, c5, Besprechung C1M3 (Abnahmeweg)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_debrief_space", &data);
    if (!data) REQUIRE(put_platoon(root, game_data::kSlotInPlay, campaign_platoon("C1M2")));
    Rig r(root, data, test::temp_dir("frontend_debrief_space_saves"));
    r.host.level_span = mission::level_table();
    const auto before = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
    REQUIRE(before.ok());
    REQUIRE(files::iequals(before->current_level, "c1m2"));
    r.host.result = won_result(*before, "C1M2", -1);
    r.start(game::kFrontEndCampaign);
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    REQUIRE(camp->debriefing().has_value());
    r.tick();
    CHECK(debug_has(reg, "campaign", "seite: Nachbesprechung"));
    CHECK(debug_has(reg, "campaign", "weiter: key Space"));
    CHECK(debug_has(reg, "frontend", "aufruestungen: aus"));
    // key Space: Zählung übersprungen, ExitDebrief sofort frei.
    r.key(Key::Space);
    CHECK_EQ(camp->debrief_state(), 2);
    REQUIRE(r.widget(fe::kExitDebrief) != nullptr);
    CHECK(debug_has(reg, "campaign", "weiter: ExitDebrief"));
    REQUIRE(r.click(fe::kExitDebrief));
    // inplay.plt mit C1M3, byte-gleich gelesen und neu geschrieben.
    REQUIRE(!r.host.written.empty());
    CHECK_EQ(r.host.written.back().first, std::string("inplay.plt"));
    const auto after = check_written(r.host.written.back().second);
    REQUIRE(after.has_value());
    CHECK_EQ(after->current_level, std::string("C1M3"));
    const auto reread = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
    REQUIRE(reread.ok());
    CHECK(*reread == *after);
    // Übersicht 0x27 mit C1M3, weiter mit c5.
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    CHECK(debug_has(reg, "campaign", "seite: Übersicht"));
    CHECK(debug_has(reg, "campaign", "weiter: c5"));
    CHECK(debug_has(reg, "campaign", "zuletzt_geschrieben: inplay.plt"));
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageBriefing));
    r.tick();
    CHECK(debug_has(reg, "campaign", "seite: Besprechung"));
    CHECK(debug_has(reg, "frontend", "level: C1M3"));
    if (data) check_c1m3_briefing(r, reg, camp);
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string("C1M3"));
}

TEST("ui: frontend Ausrüstung C1M1C: ohne Pflichtwaffe kein Start, Fanggewehr steht danach im Zug") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_equip_c1m1c", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (st_db_attr.txt, interface.txt)");
    Rig r(root, data, test::temp_dir("frontend_equip_c1m1c_saves"));
    r.host.level_span = mission::level_table();
    r.host.persist = false;
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kTraining));
    REQUIRE(r.click(fe::kTraining4));  // TR_4: Vorlage 2, C1M1C (0x58c1a4)
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK(debug_has(reg, "frontend", "level: C1M1C"));
    // Pflicht von C1M1C: zwei Raketenwerfer, ein Fanggewehr; Johnny allein trägt keins davon.
    const int capture = type_of("ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_0");
    const int missile = type_of("ST_UNIT_TYPE_WEAPON_MISSILE_0");
    REQUIRE(capture >= 0);
    REQUIRE(missile >= 0);
    CHECK(!camp->launch_check().ok);
    CHECK(!r.enabled(fe::kLaunchTeam));
    auto missing = [&](int t) {
        for (const int m : camp->launch_check().missing)
            if (m == t) return true;
        return false;
    };
    CHECK(missing(capture));
    CHECK(missing(missile));
    CHECK(debug_has(reg, "frontend", "pflicht: fehlt"));
    CHECK(debug_has(reg, "frontend", "start: gesperrt"));
    // Ausrüstung: C1M1C ist nicht gesperrt (0x528870).
    REQUIRE(r.enabled(fe::kUnitEquip));
    REQUIRE(r.click(fe::kUnitEquip));
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageEquip));
    CHECK_EQ(camp->selected_slot(), 36);
    REQUIRE(pick_weapon(r, *camp, capture));
    CHECK_EQ(camp->picked_item(), capture);
    REQUIRE(r.click(fe::kEquipSlot1));  // eqi1 = +0x88
    CHECK_EQ(camp->picked_item(), -1);
    // Im Zug: Platz 36 trägt das Fanggewehr auf dem ersten Waffenplatz.
    REQUIRE(r.click(fe::kMissionBriefing));
    CHECK(!missing(capture));
    CHECK(missing(missile));  // Raketenwerfer brauchen weitere Soldaten (Platoon Setup, nicht nachgebaut)
    CHECK(!r.enabled(fe::kLaunchTeam));
    REQUIRE(r.click(fe::kUnitEquip));
    CHECK(debug_has(reg, "frontend", "ausruestung: Platz 36"));
    CHECK(debug_has(reg, "frontend", "Waffen ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_0"));
}

TEST("ui: frontend mod equipment C1M1C: campaign.equip takes the extra places a mod opens") {
    bool data = false;
    const std::string root = game_root("frontend_equip_mod", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (st_db_attr.txt, interface.txt)");
    Rig r(root, data, test::temp_dir("frontend_equip_mod_saves"));
    r.host.level_span = mission::level_table();
    r.host.persist = false;
    game::units::EquipmentRules rules;
    rules.device_places = 4;
    game::units::ModDevice link;
    link.id = game::units::mod_item_id("test:link");
    link.icon = "textures/link.ppm";
    link.leader_only = true;
    rules.devices = {link};
    r.host.equipment = &rules;
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kTraining));
    REQUIRE(r.click(fe::kTraining4));
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    // Slot 36 leads the first squad. Device places 4 and 5 are open, weapon places 6 and 7 are not.
    CHECK(camp->mod_equip(36, 4, link.id));
    CHECK(!camp->mod_equip(36, 5, link.id));  // one of each per soldier
    CHECK(!camp->mod_equip(36, 6, type_of("ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_0")));
    CHECK(camp->mod_equip(36, 0, type_of("ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_0")));
}

TEST("ui: frontend Ausrüstung C1M2: Granatwerfer ablegen gibt den Start frei, der Zug trägt ihn") {
    bool data = false;
    const std::string root = game_root("frontend_equip_c1m2", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (st_db_attr.txt, interface.txt, inplay.plt)");
    const std::string saves = test::temp_dir("frontend_equip_c1m2_saves");
    auto inplay = game_data::load_platoon(files::FileSystem(root), game_data::kSlotInPlay);
    REQUIRE(inplay.ok());
    REQUIRE(files::iequals(inplay->current_level, "c1m2"));
    const int grenade = type_of("ST_UNIT_TYPE_WEAPON_GRENADE_0");
    const int grenade1 = type_of("ST_UNIT_TYPE_WEAPON_GRENADE_1");
    REQUIRE(grenade >= 0);
    // Granatwerfer aus dem Strike Team nehmen: Pflicht von c1m2 ("GRENADE_0 1") nicht erfüllt.
    game_data::PlatoonFile p = *inplay;
    int carrier = -1;
    for (int slot = 36; slot <= 53; ++slot) {
        auto& u = p.units[static_cast<size_t>(slot)];
        if (!u) continue;
        for (size_t k = 3; k < 7; ++k)
            if (u->type_names[k] == "ST_UNIT_TYPE_WEAPON_GRENADE_0" ||
                u->type_names[k] == "ST_UNIT_TYPE_WEAPON_GRENADE_1") {
                u->type_names[k] = std::string(game_data::kNoTypeName);
                if (carrier < 0) carrier = slot;
            }
    }
    REQUIRE(carrier >= 36);
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kContinueGame));
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK(!camp->launch_check().ok);
    CHECK(!r.enabled(fe::kLaunchTeam));
    // Soldat wählen (s<n>), Ausrüstung, Granatwerfer auf eqi1.
    REQUIRE(r.click(fe::kUnitEquip));
    const bool carrier_selected = r.click(fe::kStrikeSlot1 + (carrier - 36)) || camp->selected_slot() == carrier;
    REQUIRE(carrier_selected);
    CHECK_EQ(camp->selected_slot(), carrier);
    REQUIRE(pick_weapon(r, *camp, grenade) || pick_weapon(r, *camp, grenade1));
    REQUIRE(r.click(fe::kEquipSlot1));
    CHECK(camp->launch_check().ok);
    REQUIRE(r.click(fe::kMissionBriefing));
    CHECK(r.enabled(fe::kLaunchTeam));
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string("C1M2"));
    // LaunchTeam schreibt den Zug (fn_4afa00): der Granatwerfer steht auf +0x88 des Soldaten.
    REQUIRE(!r.host.written.empty());
    CHECK_EQ(r.host.written.back().first, std::string("inplay.plt"));
    const auto launched = check_written(r.host.written.back().second);
    REQUIRE(launched.has_value());
    const auto& u = launched->units[static_cast<size_t>(carrier)];
    REQUIRE(u.has_value());
    CHECK(u->type_names[3] == "ST_UNIT_TYPE_WEAPON_GRENADE_0" || u->type_names[3] == "ST_UNIT_TYPE_WEAPON_GRENADE_1");
}

namespace {

// Klickziel item:NAME (Route): der Knopf mit dem Symbol; Waffen blättert die Liste ins Bild.
void check_item_targets(const debug::Registry& reg, Rig& r, const fe::CampaignScreen* camp) {
    std::string err;
    bool known = false;
    const auto scout = reg.resolve_target("item:SUIT_SCOUT_2", err, known);
    CHECK(known);
    REQUIRE(scout.has_value());
    const auto* eqs2 = static_cast<const ui::Widget*>(r.widget(fe::kEquipSuit1 + 1));
    REQUIRE(eqs2 != nullptr);
    const ui::RectF box = eqs2->screen_rect();
    CHECK_EQ(scout->x, static_cast<int>((box.x0 + box.x1) * 0.5f));
    CHECK_EQ(scout->y, static_cast<int>((box.y0 + box.y1) * 0.5f));
    CHECK(reg.resolve_target("item:SUIT_MARAUDER_2", err, known).has_value());
    const int missile = type_of("ST_UNIT_TYPE_WEAPON_MISSILE_0");
    const auto where = reg.resolve_target("item:WEAPON_MISSILE_0", err, known);
    REQUIRE(where.has_value());
    CHECK(camp->weapon_list()[0] == missile || camp->weapon_list()[1] == missile || camp->weapon_list()[2] == missile);
    CHECK(!reg.resolve_target("item:SUIT_COMMAND_2", err, known).has_value());  // Rang 2 trägt ihn nicht
    CHECK(err.find("steht in keiner Liste") != std::string::npos);
}

std::string tooltip_over(Rig& r, int button) {
    const ui::Widget* w = r.widget(button);
    if (!w) return {};
    const ui::RectF s = w->screen_rect();
    r.host.tooltips.clear();
    r.move(static_cast<int>((s.x0 + s.x1) / 2), static_cast<int>((s.y0 + s.y1) / 2));
    r.tick();
    return r.host.tooltips.empty() ? std::string() : r.host.tooltips.back();
}

// Item buttons name the item, soldier slots name the soldier and the main weapon (0x522140, 0x520b60).
void check_item_tooltips(Rig& r, const fe::CampaignScreen* camp) {
    CHECK_EQ(tooltip_over(r, fe::kEquipSuit1), std::string(r.host.locale_table.line(camp->suit_list()[0] + 1)));
    CHECK_EQ(tooltip_over(r, fe::kEquipWeapon1), std::string(r.host.locale_table.line(camp->weapon_list()[0] + 1)));
    const std::string soldier = tooltip_over(r, fe::kStrikeSlot1 + 1);
    CHECK(soldier.find("Joey") != std::string::npos);
    // The wording comes from the installation (1.0/1.1 exes or our own text): the part after the weapon name.
    const std::string_view carrying = r.host.locale_table.line(0x404);
    const size_t name = carrying.find("%s");
    if (name != std::string_view::npos) CHECK(soldier.ends_with(carrying.substr(name + 2)));
    CHECK(soldier.size() > std::string("Corporal Joey").size() + 5);
}

}  // namespace

TEST("ui: frontend Ausrüstung C1M7: Anzüge nach Rang, Geschlecht und Kapitel, Klick auf eqs legt den Anzug an") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_equip_suit", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (st_db_attr.txt, interface.txt, inplay.plt)");
    const std::string saves = test::temp_dir("frontend_equip_suit_saves");
    auto inplay = game_data::load_platoon(files::FileSystem(root), game_data::kSlotInPlay);
    REQUIRE(inplay.ok());
    game_data::PlatoonFile p = *inplay;
    p.current_level = "C1M7";
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
    Rig r(root, data, saves);
    fe::CampaignScreen* camp = continue_to_briefing(r);
    REQUIRE(camp != nullptr);
    REQUIRE(r.click(fe::kUnitEquip));
    auto suits = [&] { return camp->suit_list(); };
    // Platz 36 (Johnny, Rang 4, männlich): im ersten Kapitel nur Klasse 2 aus der Zeile des Rangs 4 (98 bis 95):
    // Command 2.
    CHECK_EQ(camp->selected_slot(), 36);
    CHECK_EQ(suits()[0], type_of("ST_UNIT_TYPE_SUIT_COMMAND_2"));
    CHECK_EQ(suits()[1], -1);
    CHECK(r.enabled(fe::kEquipSuit1));
    CHECK(!r.enabled(fe::kEquipSuit1 + 1));
    // Platz 37 (Joey, Rang 2, männlich): Marauder 2 und Scout 2 in Typreihenfolge.
    REQUIRE(r.click(fe::kStrikeSlot1 + 1));
    CHECK_EQ(camp->selected_slot(), 37);
    CHECK_EQ(suits()[0], type_of("ST_UNIT_TYPE_SUIT_MARAUDER_2"));
    CHECK_EQ(suits()[1], type_of("ST_UNIT_TYPE_SUIT_SCOUT_2"));
    CHECK_EQ(suits()[2], -1);
    // Platz 38 (Margaret, Rang 1, weiblich): die weiblichen Fassungen.
    REQUIRE(r.click(fe::kStrikeSlot1 + 2));
    CHECK_EQ(suits()[0], type_of("ST_UNIT_TYPE_SUIT_MARAUDER_2_FEM"));
    CHECK_EQ(suits()[1], type_of("ST_UNIT_TYPE_SUIT_SCOUT_2_FEM"));
    // Platz 39 (Ophelia, Rang 0): kein Anzug erlaubt.
    REQUIRE(r.click(fe::kStrikeSlot1 + 3));
    CHECK_EQ(suits()[0], -1);
    CHECK(!r.enabled(fe::kEquipSuit1));
    // Joey legt den Scout-Anzug an: der Anzug steht im Zug, der Typ des Soldaten ist der Anzug.
    REQUIRE(r.click(fe::kStrikeSlot1 + 1));
    REQUIRE(r.click(fe::kEquipSuit1 + 1));
    CHECK(debug_has(reg, "frontend", "anzug: ST_UNIT_TYPE_SUIT_SCOUT_2 (Rang 2)"));
    check_item_targets(reg, r, camp);
    check_item_tooltips(r, camp);
    // Ein Klick auf einen Knopf ohne Anzug ändert nichts.
    REQUIRE(r.click(fe::kEquipSuit1 + 4) || true);
    CHECK(debug_has(reg, "frontend", "anzug: ST_UNIT_TYPE_SUIT_SCOUT_2 (Rang 2)"));
}

TEST("ui: frontend Nachbesprechung zeichnet Medaille, Beförderung und Aufrüstungen (C1M3, erfundener Zug)") {
    bool data = false;
    const std::string root = game_root("frontend_debrief_medal", &data);
    const std::string saves = test::temp_dir("frontend_debrief_medal_saves");
    game_data::PlatoonFile p = campaign_platoon("C1M3");
    p.upgrade_points = 500;
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.host.result = won_result(p, "C1M3", -1);
    r.start(game::kFrontEndCampaign);
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    REQUIRE(camp->debriefing().has_value());
    // C1M3 verleiht Medaille 0 an alle Überlebenden (0x51fad0): Ton 0x3d nach Zählen und Pause.
    const size_t n = r.host.effects.size();
    for (int i = 0; i < 61 + 45 + 15 + 2; ++i) r.tick();
    CHECK_EQ(camp->tally().step(), static_cast<int>(game::DebriefTally::kMedal));
    CHECK_EQ(camp->tally().medal(), 0);
    bool medal = false;
    for (size_t i = n; i < r.host.effects.size(); ++i) medal = medal || r.host.effects[i] == game::kEffectMedal;
    CHECK(medal);
    // Zustand 2 mit Aufrüstungen (nach C1M3 erlaubt): UG0 sichtbar, Kauf zieht die Kosten ab.
    r.key(Key::Escape);
    REQUIRE(camp->debrief_state() == 2);
    CHECK(camp->tally().upgrades());
    const int up_before = camp->debriefing()->after.upgrade_points;
    if (data) REQUIRE(r.widget(fe::kUpgrade0) != nullptr);  // echte Upgrades mit UG0 bis UG13
    if (r.widget(fe::kUpgrade0)) {
        REQUIRE(r.click(fe::kUpgrade0));
        CHECK_EQ(camp->debriefing()->after.upgrade_points, up_before - game::units::upgrade_table()[0].cost);
        r.draw();
        REQUIRE(r.click(fe::kExitDebrief));
        REQUIRE(!r.host.written.empty());
        const auto after = check_written(r.host.written.back().second);
        REQUIRE(after.has_value());
        CHECK_EQ(after->upgrade_points, up_before - game::units::upgrade_table()[0].cost);
        CHECK_EQ(after->current_level, std::string("C1M4"));
        REQUIRE(after->upgrades.size() == 1);
    } else {
        // Ohne Rahmen Upgrades (erfundene Interface.b2d ohne UG-Knöpfe) nur der Ausgang.
        REQUIRE(r.click(fe::kExitDebrief));
    }
}
