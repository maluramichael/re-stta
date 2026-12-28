// Front End seit Welle 9 und 10: Platoon Setup, Kampagne von vorn, Gesichter, Namensdatei und Typsymbole.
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

// Ziehen mit der linken Taste von der Mitte des Widgets from zur Mitte des Widgets to (Platoon Setup, 0x824..0x826).
bool drag(Rig& r, int from, int to) {
    const ui::Widget* a = r.widget(from);
    const ui::Widget* b = r.widget(to);
    if (!a || !b) return false;
    const ui::RectF ra = a->screen_rect(), rb = b->screen_rect();
    r.move(static_cast<int>((ra.x0 + ra.x1) / 2), static_cast<int>((ra.y0 + ra.y1) / 2));
    r.button(true);
    r.tick();
    r.move(static_cast<int>((rb.x0 + rb.x1) / 2), static_cast<int>((rb.y0 + rb.y1) / 2));
    r.tick();
    r.button(false);
    r.tick();
    r.tick();
    return true;
}

fe::CampaignScreen* campaign_top(Rig& r) {
    return r.top_kind() == fe::CampaignScreen::kKind ? static_cast<fe::CampaignScreen*>(r.top()) : nullptr;
}

// Von der Übersicht in die Besprechung, bei Bedarf AutoSelect, LaunchTeam. true, wenn der Einsatz level gewählt ist.
bool launch_from_overview(Rig& r, std::string_view level) {
    if (r.top_kind() != fe::OverviewScreen::kKind || !r.click(fe::kOverviewLaunch)) return false;
    fe::CampaignScreen* camp = campaign_top(r);
    if (!camp || camp->page() != fe::CampaignScreen::kPageBriefing || camp->map_rect().empty()) return false;
    if (!r.click(fe::kAutoSelect)) return false;
    if (!camp->launch_check().ok || !r.enabled(fe::kLaunchTeam) || camp->strike_count() == 0) return false;
    return r.click(fe::kLaunchTeam) && r.host.selected.size() == 1 && r.host.selected[0].first == level &&
           !r.host.selected[0].second;
}

// Neuer Zug mit dem Leutnant "cd": Abzeichen mit NP_PlatoonLeft im Kreis auf 8 (der Zugname folgt), zurück, NP_OK.
void new_platoon_with_insignia(Rig& r) {
    REQUIRE(r.click(fe::kNewGame));
    auto* np = static_cast<fe::NewPlatoonScreen*>(r.top());
    np->lieutenant_box()->set_text("cd");
    CHECK_EQ(np->insignia(), 0);
    REQUIRE(r.click(fe::kNpPlatoonLeft));  // im Kreis auf 8, der Zugname folgt
    CHECK_EQ(np->insignia(), 8);
    CHECK_EQ(np->platoon_box()->text(),
             std::string(r.host.locale_table.line(fe::NewPlatoonScreen::kLinePlatoonNameBase, 8)).substr(0, 14));
    REQUIRE(r.click(fe::kNpPlatoonRight));
    r.draw();  // Abzeichen, Begrüßung und Überschriften
    REQUIRE(r.click(fe::kNpOk));
}

// AutoSelect füllt auf 12 und gibt den Start frei; die beiden Pflichtzeilen sind danach erfüllt.
void check_auto_select(Rig& r, fe::CampaignScreen* camp) {
    REQUIRE(r.click(fe::kAutoSelect));
    CHECK_EQ(camp->strike_count(), 12);
    CHECK(camp->launch_check().ok);
    for (const auto& q : camp->required()) {
        CHECK(q.reached);
        CHECK_EQ(q.have, q.need);
    }
    const ui::RecordingCanvas drawn = r.draw();
    int grey = 0;
    for (const DrawnText& t : r.host.text_renderer.drawn)
        grey += t.text.rfind("2/2 ", 0) == 0 || t.text.rfind("1/1 ", 0) == 0 ? 1 : 0;
    CHECK_EQ(grey, 2);
}

// Hauptmenü, neue Kampagne mit dem Leutnant "cd", Start von C1M2.
void start_new_campaign(const std::string& root, bool data, const std::string& saves) {
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kNewGame));
    static_cast<fe::NewPlatoonScreen*>(r.top())->lieutenant_box()->set_text("cd");
    r.tick();
    REQUIRE(r.click(fe::kNpOk));
    REQUIRE(launch_from_overview(r, "C1M2"));
    check_ended(r, game::kFrontEndStartMission);
}

// Speichern auf Platz 1, zurück ins Hauptmenü, Laden: weiter mit C1M4.
void save_and_load_after_c1m3(Rig& r, debug::Registry& reg) {
    REQUIRE(r.click(fe::kOverviewSave));
    REQUIRE(r.click(fe::kLoadSlot0 + 1));
    REQUIRE(r.click(fe::kSaveOk));
    CHECK_EQ(r.host.written.back().first, std::string("sg1.plt"));
    const auto saved = check_written(r.host.written.back().second);
    REQUIRE(saved.has_value());
    CHECK(files::iequals(saved->current_level, "C1M4"));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    REQUIRE(r.click(fe::kOverviewBack));
    REQUIRE(r.click(fe::kLoadGame));
    REQUIRE(r.click(fe::kLoadSlot0 + 1));
    REQUIRE(r.click(fe::kLoadOk));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    CHECK(debug_has(reg, "campaign", "level: C1M4"));
    CHECK_EQ(r.host.written.back().first, std::string("inplay.plt"));
}

// Der Einsatz level endet mit einem Sieg (Modus 1 mit inplay.plt vom Start, ein Soldat ist gefallen): Nachbesprechung,
// Übersicht mit next, nach C1M3 Speichern und Laden, dann Besprechung und Start von next mit AutoSelect.
void win_and_launch_next(Rig& r, debug::Registry& reg, const char* level, const char* next) {
    r.host.level_span = mission::level_table();
    const auto before = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
    REQUIRE(before.ok());
    REQUIRE(files::iequals(before->current_level, level));
    r.host.result = won_result(*before, level, 38);
    r.start(game::kFrontEndCampaign);
    fe::CampaignScreen* camp = campaign_top(r);
    REQUIRE(camp != nullptr);
    REQUIRE(camp->debriefing().has_value());
    CHECK_EQ(camp->debriefing()->fallen, 1);
    r.draw();
    r.key(Key::Space);
    REQUIRE(r.click(fe::kExitDebrief));
    REQUIRE(!r.host.written.empty());
    CHECK_EQ(r.host.written.back().first, std::string("inplay.plt"));
    const auto after = check_written(r.host.written.back().second);
    REQUIRE(after.has_value());
    CHECK(files::iequals(after->current_level, next));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    if (std::string_view(level) == "C1M3") save_and_load_after_c1m3(r, reg);
    // Übersicht und Besprechung des nächsten Levels, Start mit AutoSelect.
    REQUIRE(launch_from_overview(r, next));
}

}  // namespace

TEST("ui: frontend Platoon Setup: Reserve, Soldatenblatt, Ziehen, AutoSelect, ExitCampaign verwirft (Daten)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_setup", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (Interface.b2d, common.b2d, interface.txt)");
    Rig r(root, data, test::temp_dir("frontend_setup_saves"));
    r.host.level_span = mission::level_table();
    r.start(game::kFrontEndMainMenu);
    new_platoon_with_insignia(r);
    REQUIRE(r.click(fe::kOverviewLaunch));
    fe::CampaignScreen* camp = campaign_top(r);
    REQUIRE(camp != nullptr);
    CHECK_EQ(camp->selected_slot(), 36);  // der Leutnant
    REQUIRE(r.click(fe::kUnitDescription));
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPagePlatoon));
    const int reserve = camp->roster_count();
    CHECK(reserve > 0);
    CHECK(camp->roster_slots()[0].used);
    CHECK(!camp->roster_slots()[0].icon.empty());
    // Soldatenblatt links, Reserve rechts: beide überlappen nicht.
    CHECK_NEAR(camp->page_frame().root->rect.x0, 0.0, 0.01);
    CHECK(camp->roster().root->rect.x0 > 200.0f);
    r.draw();
    bool name = false;
    for (const DrawnText& t : r.host.text_renderer.drawn) name = name || t.text.find("cd") != std::string::npos;
    CHECK(name);
    CHECK(debug_has(reg, "frontend", "seite: 3 (Platoon Setup)"));
    // Ziehen: ein Reservist auf den zweiten Platz des Strike Teams.
    REQUIRE(drag(r, fe::kRosterSlot1, fe::kStrikeSlot1 + 1));
    CHECK_EQ(camp->strike_count(), 2);
    CHECK_EQ(camp->roster_count(), reserve - 1);
    // Die Auswahl hängt am gezogenen Soldaten.
    CHECK_EQ(camp->selected_slot(), 37);
    // Kasten der Leiste (slot_list_draw_529020): C1M2 verlangt zwei Raketen- und einen Granatwerfer.
    REQUIRE(camp->required().size() == 2);
    for (const auto& q : camp->required()) CHECK(!q.reached);
    // AutoSelect füllt auf 12 und gibt den Start frei.
    check_auto_select(r, camp);
    // Ausrüstung mit Reserve daneben.
    REQUIRE(r.click(fe::kUnitEquip));
    CHECK_NEAR(camp->page_frame().root->rect.x0, 0.0, 0.01);
    CHECK_EQ(camp->roster_count(), 1 + reserve - 12);
    r.draw();
    // ExitCampaign verwirft: wieder nur der Leutnant im Strike Team.
    REQUIRE(r.click(fe::kExitCampaign));
    REQUIRE(r.click(fe::kOverviewLaunch));
    camp = campaign_top(r);
    REQUIRE(camp != nullptr);
    CHECK_EQ(camp->strike_count(), 1);
    CHECK(!camp->launch_check().ok);
}

TEST("ui: frontend Kampagne von vorn: C1M2 bis C1M7 und C2M1, Speichern und Laden nach C1M3 (Daten)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_chain", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (Interface.b2d, interface.txt, Missionstexte)");
    const std::string saves = test::temp_dir("frontend_chain_saves");
    // Hauptmenü, neue Kampagne, C1M2.
    start_new_campaign(root, data, saves);
    const char* levels[] = {"C1M2", "C1M3", "C1M4", "C1M5", "C1M6", "C1M7", "C2M1"};
    for (int i = 0; i + 1 < 7; ++i) {
        // Der Einsatz endet mit einem Sieg: Modus 1 mit inplay.plt vom Start, ein Soldat ist gefallen.
        Rig r(root, data, saves);
        win_and_launch_next(r, reg, levels[i], levels[i + 1]);
    }
    // Die gespeicherte Datei bleibt auf dem Stand nach C1M3.
    const auto sg1 = game_data::load_platoon(files::FileSystem(saves), 1);
    REQUIRE(sg1.ok());
    CHECK(files::iequals(sg1->current_level, "C1M4"));
}

// Seit Welle 10 (w10-frontend)

namespace {

// Das Porträt (face, lit), wie es gezeichnet sein muss: 64x64 mit der ganzen Textur in Weiß an (x, y) (0x4aebb0).
struct Portrait {
    int face;
    bool lit;
    float x, y;
};

bool portrait_drawn(Rig& r, const ui::RecordingCanvas& c, const Portrait& p) {
    const std::string_view path = game::units::face_image(p.face, p.lit);
    if (path.empty()) return false;
    const ui::DrawCall* q = quad_with(c, r.host.image(path), ui::RectF::xywh(p.x, p.y, 64, 64));
    return q != nullptr && q->uv == ui::RectF{0, 0, 1, 1} && q->colour == 0xffffffffu;
}

// Lage des Bildes id im Rahmen frame der Interface.b2d des Laufs (echt oder erfunden).
ui::RectF bitmap_at(Rig& r, int frame, int id) {
    auto doc = assets::load_b2d(r.host.fs, fe::kInterfaceB2d);
    REQUIRE(doc.ok());
    const assets::B2dFrame* f = doc->find_frame(fe::frame_list()[static_cast<size_t>(frame)].name);
    REQUIRE(f != nullptr);
    const assets::B2dBitmap* b = f->find_id(id);
    REQUIRE(b != nullptr);
    return fe::parts::bitmap_rect(b);
}

// Erfundene Namensdatei: alle Vorlagennamen "V<Adresse>", Rekruten "R<i> N<j>" bzw. "W<i> N<j>".
std::string fake_name_file() {
    std::string out = "[preset]\n";
    for (const game::units::PresetUnit& e : game::units::template_units()) {
        if (!e.used()) continue;
        char key[16];
        std::snprintf(key, sizeof key, "0x%x", e.name.source);
        out += std::string(key) + "=V" + std::to_string(e.name.source) + "\n";
    }
    const std::pair<std::string_view, char> tables[] = {{game::units::kNameSectionFirstMale, 'R'},
                                                        {game::units::kNameSectionLastMale, 'N'},
                                                        {game::units::kNameSectionFirstFemale, 'W'},
                                                        {game::units::kNameSectionLastFemale, 'N'}};
    for (const auto& [section, letter] : tables) {
        out += "[" + std::string(section) + "]\n";
        for (int i = 0; i < 79; ++i)
            out += "line" + std::to_string(i) + "=" + std::string(1, letter) + std::to_string(i) + "\n";
    }
    return out;
}

// Neuer Zug mit der erfundenen Namensdatei: die Reservisten 0 bis 17 heißen wie die Vorlagen ("V<Adresse>").
void check_preset_names(const std::string& root, bool data, const std::string& saves, debug::Registry& reg) {
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.start(game::kFrontEndMainMenu);
    CHECK(debug_has(reg, "frontend", "namensdatei: gelesen"));
    REQUIRE(r.click(fe::kNewGame));
    auto* np = static_cast<fe::NewPlatoonScreen*>(r.top());
    np->platoon_box()->set_text("ab");  // ohne Locale ist die Vorgabe des Abzeichens leer
    np->lieutenant_box()->set_text("cd");
    r.tick();
    REQUIRE(r.click(fe::kNpOk));
    REQUIRE(!r.host.written.empty());
    const auto p = check_written(r.host.written[0].second);
    REQUIRE(p.has_value());
    for (int slot = 0; slot < 18; ++slot) {
        const auto& unit = p->units[static_cast<size_t>(slot)];
        REQUIRE(unit.has_value());
        CHECK_EQ(unit->name,
                 "V" + std::to_string(game::units::template_units()[static_cast<size_t>(slot)].name.source));
    }
}

}  // namespace

TEST("ui: frontend Gesicht des Leutnants: Bild 2, NP_NameLeft/Right im Kreis 2..0x13 (0x526d40)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_face_new", &data);
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kNewGame));
    auto* np = static_cast<fe::NewPlatoonScreen*>(r.top());
    CHECK_EQ(np->face(), 2);
    const ui::RectF o = np->frame().root->screen_rect();
    const ui::RectF at = bitmap_at(r, fe::kFrameNewPlatoon, 2);
    CHECK(portrait_drawn(r, r.draw(), {2, false, o.x0 + at.x0, o.y0 + at.y0}));
    CHECK(debug_has(reg, "frontend", "gesicht: 2 Common/ProfileIcons/Male/PIML_0.ppm (Textur)"));
    REQUIRE(r.click(fe::kNpNameLeft));  // unter 2 auf 0x13
    CHECK_EQ(np->face(), 0x13);
    CHECK(portrait_drawn(r, r.draw(), {0x13, false, o.x0 + at.x0, o.y0 + at.y0}));
    REQUIRE(r.click(fe::kNpNameRight));
    CHECK_EQ(np->face(), 2);
    for (int i = 0; i < 13; ++i) REQUIRE(r.click(fe::kNpNameRight));
    CHECK_EQ(np->face(), 15);  // erstes weibliches Gesicht
    CHECK(portrait_drawn(r, r.draw(), {15, false, o.x0 + at.x0, o.y0 + at.y0}));
    np->platoon_box()->set_text("ab");  // ohne Locale ist die Vorgabe des Abzeichens leer
    np->lieutenant_box()->set_text("cd");
    r.tick();
    REQUIRE(r.click(fe::kNpOk));
    REQUIRE(!r.host.written.empty());
    const auto p = check_written(r.host.written[0].second);
    REQUIRE(p.has_value());
    CHECK_EQ(p->profile, 15);
    REQUIRE(p->units[36].has_value());
    CHECK_EQ(p->units[36]->ints_a[4], 15);
    CHECK_EQ(p->units[36]->type_names[0], std::string("ST_UNIT_TYPE_TERRAN_MI_0_FEM"));
}

TEST("ui: frontend Soldatenblatt zeigt das Gesicht an Bild 401, mit Anzug hervorgehoben (Daten)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_face_sheet", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (Rahmen UnitDescription)");
    const std::string saves = test::temp_dir("frontend_face_sheet_saves");
    game_data::PlatoonFile p = campaign_platoon("C1M2");
    p.units[36]->ints_a[4] = 4;
    p.units[0]->ints_a[4] = 23;
    p.units[0]->type_names[1] = "ST_UNIT_TYPE_SUIT_MARAUDER_0";  // Anzug
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kContinueGame));
    REQUIRE(r.click(fe::kOverviewLaunch));
    fe::CampaignScreen* camp = campaign_top(r);
    REQUIRE(camp != nullptr);
    REQUIRE(r.click(fe::kUnitDescription));
    const ui::RectF o = camp->page_frame().root->screen_rect();
    const ui::RectF at = bitmap_at(r, fe::kFrameUnitDescription, 401);
    REQUIRE(r.click(fe::kStrikeSlot1));  // Platz 36
    CHECK(portrait_drawn(r, r.draw(), {4, false, o.x0 + at.x0, o.y0 + at.y0}));
    CHECK(debug_has(reg, "frontend", "gesicht: 4 Common/ProfileIcons/Male/PIML_2.ppm (Textur)"));
    REQUIRE(r.click(fe::kRosterSlot1));  // Platz 0, mit Anzug
    CHECK(portrait_drawn(r, r.draw(), {23, true, o.x0 + at.x0, o.y0 + at.y0}));
    CHECK(debug_has(reg, "frontend", "gesicht: 23 Common/ProfileIcons/Male/PIM_1_H.ppm (Textur)"));
}

TEST("ui: frontend the value sheet counts the passive devices of mods (data)") {
    bool data = false;
    const std::string root = game_root("frontend_sheet_device", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (Rahmen UnitDescription)");
    const std::string saves = test::temp_dir("frontend_sheet_device_saves");
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, campaign_platoon("C1M2")));
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    game::units::EquipmentRules rules;
    rules.device_places = 4;
    game::units::ModDevice plate;
    plate.id = game::units::mod_item_id("test:plate");
    plate.percent[3] = 100.0f;  // HP
    rules.devices = {plate};
    r.host.equipment = &rules;
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kContinueGame));
    REQUIRE(r.click(fe::kOverviewLaunch));
    fe::CampaignScreen* camp = campaign_top(r);
    REQUIRE(camp != nullptr);
    REQUIRE(r.click(fe::kUnitDescription));
    REQUIRE(r.click(fe::kStrikeSlot1));  // Platz 36
    const ui::RectF o = camp->page_frame().root->screen_rect();
    const ui::RectF at = bitmap_at(r, fe::kFrameUnitDescription, 323);
    const auto hp = [&] {
        r.draw();
        for (const DrawnText& d : r.host.text_renderer.drawn)
            if (d.x == o.x0 + at.x0 && d.y == o.y0 + at.y0) return std::stoi(d.text);
        return -1;
    };
    const int plain = hp();
    REQUIRE(plain > 0);
    REQUIRE(camp->mod_equip(36, 4, plate.id));
    CHECK(hp() >= 2 * plain);
}

TEST("ui: frontend the value sheet counts targeting systems and binoculars (data)") {
    bool data = false;
    const std::string root = game_root("frontend_sheet_tech", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (Rahmen UnitDescription)");
    const std::string saves = test::temp_dir("frontend_sheet_tech_saves");
    // Places 36 to 38: nothing, a targeting system, binoculars on the first device place.
    game_data::PlatoonFile p = campaign_platoon("C1M2");
    const std::array<const char*, 3> items{"", "ST_UNIT_TYPE_TECH_TARGETING_SYSTEM_1",
                                           "ST_UNIT_TYPE_TECH_FIELD_BINOCULARS_1"};
    for (size_t i = 0; i < items.size(); ++i) {
        p.units[36 + i] = p.units[36];
        p.units[36 + i]->type_names[3 + 2] = items[i];  // equipment place 2, after base, suit and specialist
    }
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kContinueGame));
    REQUIRE(r.click(fe::kOverviewLaunch));
    fe::CampaignScreen* camp = campaign_top(r);
    REQUIRE(camp != nullptr);
    REQUIRE(r.click(fe::kUnitDescription));
    const ui::RectF o = camp->page_frame().root->screen_rect();
    // ACC (picture 321) and RANGE (322), the number without the green or red part behind it.
    const auto value = [&](int picture) {
        const ui::RectF at = bitmap_at(r, fe::kFrameUnitDescription, picture);
        r.draw();
        for (const DrawnText& d : r.host.text_renderer.drawn)
            if (d.x == o.x0 + at.x0 && d.y == o.y0 + at.y0) return std::stoi(d.text);
        return -1;
    };
    REQUIRE(r.click(fe::kStrikeSlot1));
    const int acc = value(321), range = value(322);
    REQUIRE(acc > 0);
    REQUIRE(range > 0);
    REQUIRE(r.click(fe::kStrikeSlot1 + 1));
    CHECK(value(321) > acc);
    CHECK_EQ(value(322), range);
    REQUIRE(r.click(fe::kStrikeSlot1 + 2));
    CHECK_EQ(value(321), acc);
    CHECK(value(322) > range);
}

TEST("ui: frontend Nachbesprechung zeigt das Gesicht des gezählten Soldaten an Bild 20 (0x51f080)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_face_debrief", &data);
    const std::string saves = test::temp_dir("frontend_face_debrief_saves");
    game_data::PlatoonFile p = campaign_platoon("C1M2");
    p.units[36]->ints_a[4] = 7;
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.host.result = won_result(p, "C1M2", -1);
    r.start(game::kFrontEndCampaign);
    fe::CampaignScreen* camp = campaign_top(r);
    REQUIRE(camp != nullptr);
    for (int i = 0; i < 90 && camp->result_slot() != 0; ++i) r.tick();
    REQUIRE(camp->result_slot() == 0);
    REQUIRE(camp->results_frame().root != nullptr);
    const ui::RectF o = camp->results_frame().root->screen_rect();
    const ui::RectF at = bitmap_at(r, fe::kFrameMissionResults, 20);
    CHECK(portrait_drawn(r, r.draw(), {7, false, o.x0 + at.x0, o.y0 + at.y0}));
    CHECK(debug_has(reg, "frontend", "gesicht: 7 "));
}

TEST("ui: frontend Reservisten und Rekruten heißen wie in der Namensdatei (13.10)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_names", &data);
    const std::string saves = test::temp_dir("frontend_names_saves");
    REQUIRE(files::FileSystem(saves).write_text(game::units::kNameFile, fake_name_file()));
    check_preset_names(root, data, saves, reg);
    // Nachschub nach C1M3: Vor- und Nachname aus den Tabellen des Geschlechts.
    game_data::PlatoonFile p = campaign_platoon("C1M3");
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.host.result = won_result(p, "C1M3", -1);
    r.start(game::kFrontEndCampaign);
    fe::CampaignScreen* camp = campaign_top(r);
    REQUIRE(camp != nullptr);
    REQUIRE(camp->debriefing().has_value());
    CHECK_EQ(camp->debriefing()->recruits, 6);
    int named = 0;
    for (int slot = 0; slot < 36; ++slot) {
        const auto& unit = camp->debriefing()->after.units[static_cast<size_t>(slot)];
        if (!unit || p.units[static_cast<size_t>(slot)]) continue;
        const char first = game::units::face_is_female(unit->ints_a[4]) ? 'W' : 'R';
        named += unit->name.front() == first && unit->name.find(" N") != std::string::npos ? 1 : 0;
    }
    CHECK_EQ(named, 6);
}

TEST("ui: frontend Speichern ändert den laufenden Zug nicht, der Zugname bleibt nach dem Laden (0x525b70)") {
    bool data = false;
    const std::string root = game_root("frontend_name_after_load", &data);
    const std::string saves = test::temp_dir("frontend_name_after_load_saves");
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, campaign_platoon("C1M4")));
    {
        Rig r(root, data, saves);
        r.host.level_span = mission::level_table();
        r.start(game::kFrontEndMainMenu);
        REQUIRE(r.click(fe::kContinueGame));
        REQUIRE(r.click(fe::kOverviewSave));
        REQUIRE(r.click(fe::kLoadSlot0 + 1));
        static_cast<fe::LoadSaveScreen*>(r.top())->name_box()->set_text("c1m4");
        r.tick();
        REQUIRE(r.click(fe::kSaveOk));
        const auto slot = check_written(r.host.written.back().second);
        REQUIRE(slot.has_value());
        CHECK_EQ(slot->save_name, std::string("c1m4"));
        CHECK_EQ(slot->platoon_name, std::string("Alpha"));
        // Der laufende Zug behält seinen Namen: Er geht beim Start so nach inplay.plt.
        REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
        REQUIRE(r.click(fe::kOverviewLaunch));
        REQUIRE(r.click(fe::kLaunchTeam));
        CHECK_EQ(r.host.written.back().first, std::string("inplay.plt"));
        const auto running = check_written(r.host.written.back().second);
        REQUIRE(running.has_value());
        CHECK_EQ(running->save_name, std::string("Test"));
        CHECK_EQ(running->platoon_name, std::string("Alpha"));
    }
    // Laden: inplay.plt ist der Stand samt seinem Namen, der Zug heißt weiter "Alpha".
    debug::Registry reg;
    const ActiveRegistry active(reg);
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kLoadGame));
    REQUIRE(r.click(fe::kLoadSlot0 + 1));
    r.tick();
    REQUIRE(r.click(fe::kLoadOk));
    const auto loaded = check_written(r.host.written.back().second);
    REQUIRE(loaded.has_value());
    CHECK_EQ(loaded->save_name, std::string("c1m4"));
    CHECK_EQ(loaded->platoon_name, std::string("Alpha"));
    CHECK(debug_has(reg, "campaign", "zug: Rico, Alpha, 5 Soldaten"));
}

TEST("ui: frontend Typsymbol wie unit_type_icons_load_4b08e0: ohne Groß/Klein, letztes Bild, nur mit Textur") {
    const std::string dir = test::temp_dir("frontend_type_icon");
    files::FileSystem fs(dir);
    REQUIRE(fs.write_text(fe::kCommonB2d,
                          "[T0]\nF=\".\\icons.ppm\"\nUId=5\n"
                          "[F0]\nD=\"UnitTypeIcons\" 200 40\n"
                          "B0=\"TYPE_A\" 5 1 0 0 32 32 0 0 0 0 0.1 0.1\n"
                          "B1=\"TYPE_A\" 5 2 40 0 32 32 0 0 0 0 0.1 0.1\n"
                          "B2=\"TYPE_B\" 5 3 80 0 32 32 0 0 0 0 0.1 0.1\n"
                          "B3=\"TYPE_B\" -1 4 120 0 32 32 0 0 0 0 0 0\n"));
    auto doc = assets::load_b2d(fs, fe::kCommonB2d);
    REQUIRE(doc.ok());
    ui::Group root(ui::RectF::xywh(0, 0, 640, 480));
    ui::FrameSpec spec;
    spec.b2d_path = fe::kCommonB2d;
    spec.frame = fe::kUnitTypeIcons;
    spec.buttons = false;
    const ui::FrameRefs refs = ui::build_frame_widget(root, *doc, spec, [](std::string_view) { return 9u; });
    REQUIRE(static_cast<bool>(refs));
    const ui::FrameBox* a = fe::parts::type_icon_box(refs, &*doc, "type_a");
    REQUIRE(a != nullptr);
    CHECK_EQ(a->id, 2);                                                 // das letzte der Datei
    CHECK(fe::parts::type_icon_box(refs, &*doc, "TYPE_B") == nullptr);  // der Treffer hat keine Textur
    CHECK(fe::parts::type_icon_box(refs, &*doc, "TYPE_C") == nullptr);
    CHECK(fe::parts::type_icon_box(refs, &*doc, "") == nullptr);
    CHECK(fe::parts::type_icon_box(refs, nullptr, "TYPE_A") == nullptr);
}
