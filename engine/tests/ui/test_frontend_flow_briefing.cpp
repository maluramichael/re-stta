// Front End seit Welle 6 (w6-oberflaeche): Ladegruppe, Tooltip, Versionszeile, Zugdateien des Trainings,
// Besprechung mit Karte, Strike Team und Debug-Befehl frontend.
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
#include "game_data/platoon_layout.h"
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

// Hauptmenü -> Training -> TR_1 -> Übersicht -> c5: Kampagnenseite 0x28 mit der Besprechung von C1M1A.
fe::CampaignScreen* to_training_campaign(Rig& r) {
    r.start(game::kFrontEndMainMenu);
    if (!r.click(fe::kTraining) || !r.click(fe::kTraining1) || !r.click(fe::kOverviewLaunch)) return nullptr;
    return r.top_kind() == fe::CampaignScreen::kKind ? static_cast<fe::CampaignScreen*>(r.top()) : nullptr;
}

// MissionBrief ohne rect_update bei (0, 0); MissionMap und Xenograph bei (640 - w, 0); Modus 0 zeigt die Karte.
void check_briefing_frames(fe::CampaignScreen* camp) {
    REQUIRE(static_cast<bool>(camp->page_frame()));
    CHECK_EQ(camp->page_frame().root->rect.x0, 0.0f);
    CHECK_EQ(camp->page_frame().root->rect.y0, 0.0f);
    REQUIRE(static_cast<bool>(camp->map_frame()));
    CHECK_EQ(camp->map_frame().root->rect.x0, 640.0f - camp->map_frame().width);
    CHECK_EQ(camp->map_frame().root->rect.y0, 0.0f);
    CHECK(camp->map_frame().root->visible());
    REQUIRE(static_cast<bool>(camp->xenograph_frame()));
    CHECK(!camp->xenograph_frame().root->visible());
    CHECK_EQ(camp->map_mode(), 0);
}

// Ziele in Bild 1, Besprechung in Bild 2, beide als Block mit Schrift 1 in 0xffcfe1ff.
void check_briefing_blocks(const Rig& r, const assets::B2dFrame* brief, bool data) {
    int blocks = 0;
    for (const DrawnText& d : r.host.text_renderer.drawn) {
        if (!d.block) continue;
        ++blocks;
        CHECK(d.font == ui::FontId::TextBlocks);
        CHECK_EQ(d.colour, 0xffcfe1ffu);
    }
    CHECK_EQ(blocks, 2);
    for (const int id : {1, 2}) {
        const assets::B2dBitmap* b = brief->find_id(id);
        REQUIRE(b != nullptr);
        bool found = false;
        for (const DrawnText& d : r.host.text_renderer.drawn)
            found = found || (d.block && d.box == ui::RectF::xywh(static_cast<float>(b->x), static_cast<float>(b->y),
                                                                  static_cast<float>(b->w), static_cast<float>(b->h)));
        CHECK(found);
    }
    if (!data) {
        CHECK(r.host.text_renderer.find("\nZiel A, Ziel B\n") != nullptr);
        CHECK(r.host.text_renderer.find("\nZeile 1\nZeile 2\nZeile 3\nZeile 4\nZeile 5\n") != nullptr);
    }
}

// Überschrift der Karte (Locale 0x434) mit Schrift 2 mittig über Bild 1000 von MissionMap.
void check_map_title(const Rig& r, const assets::B2dDocument& doc) {
    const assets::B2dFrame* mapf = doc.find_frame("MissionMap");
    REQUIRE(mapf != nullptr);
    const assets::B2dBitmap* t = mapf->find_id(1000);
    REQUIRE(t != nullptr);
    const std::string map_title(r.host.locale_table.line(fe::CampaignScreen::kLineMapTitle));
    if (!map_title.empty()) {
        const DrawnText* d = r.host.text_renderer.find(map_title);
        REQUIRE(d != nullptr);
        CHECK(d->font == ui::FontId::BigItalic);
        CHECK(d->align == ui::TextAlign::Center);
        CHECK_EQ(d->colour, 0xff3b3b3bu);
        const int centre_x = t->x + t->w / 2;
        CHECK_EQ(d->x, 640.0f - static_cast<float>(mapf->width) + static_cast<float>(centre_x));
    }
}

// Karte: Bild 0 von tacmap_c1m1a mittig in Bild 1 von MissionMap (0x51d900).
void check_map_quads(const ui::RecordingCanvas& c, fe::CampaignScreen* camp, bool data) {
    const ui::RectF want = data ? ui::RectF::xywh(363, 12, 256, 256) : ui::RectF::xywh(391, 90, 200, 100);
    CHECK(camp->map_rect() == want);
    CHECK(quad_with(c, static_cast<ui::TextureId>(kTextureBase + 24), want) != nullptr);
    if (!data) {
        // Marke 1 (Mitte 15, 24, Symbol 14x14) und zwei Marken 3; Deckkraft im ersten Bild (sin(2t) + 1) * 127.5.
        CHECK(quad_with(c, static_cast<ui::TextureId>(kTextureBase + 24),
                        ui::RectF::xywh(391 + 15 - 7, 90 + 24 - 7, 14, 14)) != nullptr);
        CHECK(quad_with(c, static_cast<ui::TextureId>(kTextureBase + 24),
                        ui::RectF::xywh(391 + 55 - 7, 90 + 64 - 7, 14, 14)) != nullptr);
        CHECK(quad_with(c, static_cast<ui::TextureId>(kTextureBase + 24),
                        ui::RectF::xywh(391 + 75 - 7, 90 + 85 - 7, 14, 14)) != nullptr);
    }
}

// Plätze 36 bis 56 des Zugs p gegen die Knöpfe des Strike Teams st; gibt die Zahl der belegten Plätze zurück.
int check_strike_slots(fe::CampaignScreen* camp, const ui::FrameRefs& st, const game_data::PlatoonFile& p) {
    int used = 0;
    for (int i = 0; i < restta::game_data::kStrikeTeamSlots; ++i) {
        const auto& u = p.units[static_cast<size_t>(restta::game_data::strike_slot(i))];
        const fe::CampaignScreen::StrikeSlot& s = camp->strike_slots()[static_cast<size_t>(i)];
        CHECK_EQ(s.used, u.has_value());
        if (!u) continue;
        ++used;
        CHECK_EQ(s.rank, u->ints_a[0]);
        const ui::Button* b = st.button(fe::kStrikeSlot1 + i);
        if (!b) continue;  // die erfundene Datei hat nur s1, s2, s19 bis s21
        CHECK(!b->image(ui::ButtonState::Pressed).has_value());
        CHECK(!b->image(ui::ButtonState::Hover).has_value());
        CHECK_EQ(b->image(ui::ButtonState::Normal).has_value(), !s.icon.empty());
        CHECK_EQ(b->hover_fallback(), 0xffc8c8ffu);
        CHECK_EQ(b->pressed_fallback(), 0xffc8c8c8u);
        if (!(u->flags & 2u)) {
            // Typsymbol des letzten gültigen Grundtyps; die erfundene Datei und common.b2d haben beide Trooper-Typen.
            std::string base;
            for (int k = 2; k >= 0 && base.empty(); --k)
                if (u->type_names[static_cast<size_t>(k)] != game_data::kNoTypeName)
                    base = u->type_names[static_cast<size_t>(k)];
            CHECK_EQ(s.icon, base);
        }
    }
    return used;
}

}  // namespace

TEST("ui: frontend Ladegruppe 8 beim Anlegen und Beenden (0x52abf0)") {
    bool data = false;
    const std::string root =
        game_root("frontend_groups", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.host.effect_groups.size() == 1);
    CHECK(r.host.effect_groups[0].first);
    CHECK_EQ(r.host.effect_groups[0].second, 8u);
    REQUIRE(r.click(fe::kExitGame));
    check_ended(r, game::kFrontEndQuit);
    REQUIRE(r.host.effect_groups.size() == 2);
    CHECK(!r.host.effect_groups[1].first);
    CHECK_EQ(r.host.effect_groups[1].second, 8u);
}

TEST("ui: frontend Tooltip je Takt über dem Knopf, Text Locale 0xd8 + 1 + Kennung (0x52b3f3)") {
    bool data = false;
    const std::string root =
        game_root("frontend_tooltip", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    if (!data) r.host.locale_table.set_line(fe::kLineTooltipBase + 1 + fe::kTraining, "Tipp Training");
    r.start(game::kFrontEndMainMenu);
    ui::Widget* w = r.widget(fe::kTraining);
    REQUIRE(w != nullptr);
    const ui::RectF s = w->screen_rect();
    r.move(static_cast<int>(s.x0) + 3, static_cast<int>(s.y0) + 3);
    r.tick();
    REQUIRE(!r.host.tooltips.empty());
    const std::string want(r.host.locale_table.line(fe::kLineTooltipBase, fe::kTraining));
    CHECK_EQ(r.host.tooltips.back(), want);
    if (!data) CHECK_EQ(want, std::string("Tipp Training"));
    // Ruht der Zeiger, kommt der Text in jedem Takt neu (der Mauszeiger löscht ihn bei jeder Bewegung).
    const size_t n = r.host.tooltips.size();
    r.tick();
    CHECK_EQ(r.host.tooltips.size(), n + 1);
    // Abseits der Knöpfe kein Tooltip.
    r.move(3, 3);
    r.tick();
    r.tick();
    CHECK_EQ(r.host.tooltips.size(), n + 1);
}

TEST("ui: frontend Versionszeile des Hauptmenüs (0x52a000: 0x58b900 mit 0x560bb0)") {
    bool data = false;
    const std::string root =
        game_root("frontend_version", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    CHECK_EQ(fe::MainMenuScreen::version_line(), std::string("Ver: 1.1"));
    r.draw();
    const DrawnText* v = r.host.text_renderer.find("Ver: 1.1");
    REQUIRE(v != nullptr);
    CHECK(v->font == ui::FontId::TextBlocks);
    CHECK(v->align == ui::TextAlign::Right);
    CHECK_EQ(v->x, 320.0f);
    CHECK_EQ(v->y, 480.0f - static_cast<float>(r.host.text_renderer.line_height(ui::FontId::TextBlocks)));
    CHECK_EQ(v->colour, 0xffffffffu);
    CHECK(!v->shadow);
}

TEST("ui: frontend Training schreibt training.plt nach der Auswahl und bei LaunchTeam, byte-gleich lesbar") {
    bool data = false;
    const std::string root =
        game_root("frontend_write_training", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kTraining));
    CHECK(r.host.written.empty());
    REQUIRE(r.click(fe::kTraining1));
    REQUIRE(r.host.written.size() == 1);
    CHECK_EQ(r.host.written[0].first, std::string("training.plt"));
    const auto p = check_written(r.host.written[0].second);
    REQUIRE(p.has_value());
    CHECK(files::iequals(p->current_level, "C1M1A"));  // Vorlage 0 (0x58c198)
    int used = 0;
    for (const auto& u : p->units) used += u ? 1 : 0;
    CHECK(used > 0);
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.written.size() == 2);
    CHECK_EQ(r.host.written[1].first, std::string("training.plt"));
    const auto q = check_written(r.host.written[1].second);
    REQUIRE(q.has_value());
    // Gleicher Zug, nur die Kopfzeile l2 trägt die Zeit des Schreibens.
    game_data::PlatoonFile a = *p, b = *q;
    a.created.clear();
    b.created.clear();
    CHECK(a == b);
    CHECK_EQ(r.host.selected.size(), size_t{1});
}

TEST("ui: frontend TR_1 bis TR_4 nehmen die Vorlagen 0, 3, 1, 2 (0x58c198)") {
    bool data = false;
    const std::string root = game_root("frontend_presets", &data);
    for (int k = 0; k < 4; ++k) {
        Rig r(root, data);
        r.start(game::kFrontEndTraining);
        REQUIRE(r.click(fe::kTraining1 + k));
        REQUIRE(r.host.written.size() == 1);
        const auto p = check_written(r.host.written[0].second);
        REQUIRE(p.has_value());
        CHECK(files::iequals(p->current_level, kFakeTraining[static_cast<size_t>(k)]));
    }
}

TEST("ui: frontend neuer Zug schreibt inplay.plt aus der Vorlage (0x4af050)") {
    bool data = false;
    const std::string root =
        game_root("frontend_write_new", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kNewGame));
    auto* np = static_cast<fe::NewPlatoonScreen*>(r.top());
    np->platoon_box()->set_text("");
    fill(r, np->platoon_box(), {Key::A, Key::B}, "ab");
    fill(r, np->lieutenant_box(), {Key::C, Key::D}, "cd");
    r.tick();
    REQUIRE(r.click(fe::kNpOk));
    REQUIRE(r.host.written.size() == 1);
    CHECK_EQ(r.host.written[0].first, std::string("inplay.plt"));
    const auto p = check_written(r.host.written[0].second);
    REQUIRE(p.has_value());
    CHECK_EQ(p->lieutenant, std::string("cd"));
    CHECK_EQ(p->platoon_name, std::string("ab"));
    CHECK_EQ(p->current_level, std::string("c1m2"));
    CHECK_EQ(p->profile, 2);            // NP_Name beginnt bei 2
    REQUIRE(p->units[36].has_value());  // Platz 36 nimmt den Namen der Vorlage
    CHECK_EQ(p->units[36]->name, std::string("cd"));
}

TEST("ui: frontend Besprechung 0x29: Text links, Karte rechts, Texte mit Schrift 1") {
    bool data = false;
    const std::string root =
        game_root("frontend_briefing", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    fe::CampaignScreen* camp = to_training_campaign(r);
    REQUIRE(camp != nullptr);
    REQUIRE(camp->page() == fe::CampaignScreen::kPageBriefing);
    check_briefing_frames(camp);

    const ui::RecordingCanvas c = r.draw();
    const files::FileSystem fs(r.host.fs);
    const auto doc = assets::load_b2d(fs, fe::kInterfaceB2d);
    REQUIRE(doc.ok());
    const assets::B2dFrame* brief = doc->find_frame("MissionBrief");
    REQUIRE(brief != nullptr);
    check_briefing_blocks(r, brief, data);
    check_map_title(r, *doc);
    check_map_quads(c, camp, data);
    // Xenograph und zurück (set_mode_b30_51e0c0).
    REQUIRE(r.click(fe::kXenograph));
    CHECK_EQ(camp->map_mode(), 1);
    CHECK(!camp->map_frame().root->visible());
    CHECK(camp->xenograph_frame().root->visible());
    REQUIRE(r.click(fe::kMissionMap));
    CHECK_EQ(camp->map_mode(), 0);
    CHECK(camp->map_frame().root->visible());
}

TEST("ui: frontend Besprechung rollt zwischen 0 und +0x20 (BriefUp, BriefDown)") {
    bool data = false;
    const std::string root =
        game_root("frontend_scroll", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    fe::CampaignScreen* camp = to_training_campaign(r);
    REQUIRE(camp != nullptr);
    if (!data) CHECK_EQ(camp->scroll_max(), 4);  // 7 Zeilen, 3 passen mit Schrift 0 (Höhe 12) in 35
    for (int i = 0; i < camp->scroll_max() + 2; ++i) REQUIRE(r.click(fe::kBriefDown));
    CHECK_EQ(camp->scroll(), camp->scroll_max());
    for (int i = 0; i < camp->scroll_max() + 2; ++i) REQUIRE(r.click(fe::kBriefUp));
    CHECK_EQ(camp->scroll(), 0);
    if (!data) {
        REQUIRE(r.click(fe::kBriefDown));
        REQUIRE(r.click(fe::kBriefDown));
        r.draw();
        CHECK(r.host.text_renderer.find("Zeile 2\nZeile 3\nZeile 4\nZeile 5\n") != nullptr);
    }
}

// ORIGINAL: fn_51cc70 rechnet +0x20 mit Schrift 0; passen alle Zeilen, ist +0x20 die Zahl aller Zeilen.
TEST("ui: frontend Rollgrenze der Besprechung wie fn_51cc70") {
    const FakeText t;                                   // eine Zeile je '\n', Schrift 0 mit Höhe 12
    const std::string_view text = "\na\nb\nc\nd\ne\n";  // 7 Zeilen
    CHECK_EQ(fe::CampaignScreen::briefing_scroll_max(t, text, 100, 35), 4);  // 0, 12, 24 < 35: 3 passen
    CHECK_EQ(fe::CampaignScreen::briefing_scroll_max(t, text, 100, 36), 4);  // 36 ist nicht kleiner als 36
    CHECK_EQ(fe::CampaignScreen::briefing_scroll_max(t, text, 100, 37), 3);
    CHECK_EQ(fe::CampaignScreen::briefing_scroll_max(t, text, 100, 1000), 7);  // alle passen: alle
    CHECK_EQ(fe::CampaignScreen::briefing_scroll_max(t, text, 100, 0), 7);     // keine passt
    CHECK_EQ(fe::CampaignScreen::skip_lines(t, {ui::FontId::TextBlocks, 100}, "a\nb\nc", 0),
             std::string_view("a\nb\nc"));
    CHECK_EQ(fe::CampaignScreen::skip_lines(t, {ui::FontId::TextBlocks, 100}, "a\nb\nc", 1), std::string_view("b\nc"));
    CHECK_EQ(fe::CampaignScreen::skip_lines(t, {ui::FontId::TextBlocks, 100}, "a\nb\nc", 3), std::string_view());
}

TEST("ui: frontend Strike Team 0x2b zeigt die Plätze 36 bis 56 des Zugs") {
    bool data = false;
    const std::string root =
        game_root("frontend_strike", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    fe::CampaignScreen* camp = to_training_campaign(r);
    REQUIRE(camp != nullptr);
    REQUIRE(!r.host.written.empty());
    const auto p = check_written(r.host.written[0].second);
    REQUIRE(p.has_value());
    const ui::FrameRefs& st = camp->strike_team();
    REQUIRE(static_cast<bool>(st));
    CHECK_EQ(st.root->rect.x0, 640.0f - st.width);
    CHECK_EQ(st.root->rect.y0, 480.0f - st.height);
    const int used = check_strike_slots(camp, st, *p);
    CHECK(used > 0);
    CHECK_EQ(camp->strike_count(), used);
    CHECK_EQ(camp->strike_limit(), 1);  // C1M1A +0x90
    // C1M1A +0x94 = 0: drei freie Führerplätze werden ausgeschaltet.
    for (int k = 0; k < 3; ++k)
        if (!camp->strike_slots()[static_cast<size_t>(18 + k)].used) CHECK(!r.enabled(fe::kStrikeSlot19 + k));
    const ui::RecordingCanvas c = r.draw();
    const std::string counter = std::to_string(used) + "/1";
    const DrawnText* d = r.host.text_renderer.find(counter);
    REQUIRE(d != nullptr);
    CHECK(d->shadow);
    CHECK_EQ(d->colour, used <= 1 ? 0xffcfe1ffu : 0xffff0000u);
    // Rangsymbol rechts oben im ersten belegten Platz (x = rechts - Breite - 2, y = oben + 2).
    if (const ui::Button* b = st.button(fe::kStrikeSlot1); b && camp->strike_slots()[0].used) {
        const ui::RectF sr = b->screen_rect();
        bool rank = false;
        for (const ui::DrawCall& q : c.quads()) rank = rank || (q.dst.x1 == sr.x1 - 2.0f && q.dst.y0 == sr.y0 + 2.0f);
        CHECK(rank);
    }
    // Symbolart wechselt im Kreis 0 bis 4 (STToggleIconDisplay).
    if (r.widget(fe::kStToggleIconDisplay)) {
        REQUIRE(r.click(fe::kStToggleIconDisplay));
        CHECK_EQ(camp->icon_mode(), 1);
    }
}

TEST("ui: frontend draw_text_rotated dreht jede Glyphe um den Startpunkt (0x538550 mit 0x5bcb18)") {
    ui::FontSet fonts;
    assets::Font f;
    assets::Glyph& g = f.glyphs[static_cast<uint8_t>('A')];
    g.present = true;
    g.w = 6;
    g.h = 8;
    g.u = 0.25f;
    g.v = 0.5f;
    g.du = 0.01f;
    g.dv = 0.02f;
    f.max_w = 6;
    f.max_h = 8;
    fonts.set_font(ui::FontId::BigItalic, f, 7);
    ui::RecordingCanvas c;
    CHECK(fe::draw_text_rotated(fonts, c, "AA", {ui::FontId::BigItalic, {100, 50}, 1.5707964f, 0xff3b3b3b}));
    const auto q = c.quads();
    REQUIRE(q.size() == 2);
    CHECK(q[0].kind == ui::DrawCall::Kind::QuadRotated);
    CHECK(q[0].dst == ui::RectF::xywh(100, 50, 6, 8));
    CHECK(q[1].dst == ui::RectF::xywh(106, 50, 6, 8));
    CHECK_EQ(q[1].pivot_x, 100.0f);
    CHECK_EQ(q[1].pivot_y, 50.0f);
    CHECK_EQ(q[0].angle, 1.5707964f);
    CHECK_EQ(q[0].colour, 0xff3b3b3bu);
    // Ohne FontSet keine Glyphen: nichts gezeichnet.
    const FakeText t;
    ui::RecordingCanvas none;
    CHECK(!fe::draw_text_rotated(t, none, "AA", {ui::FontId::BigItalic, {0, 0}, 1.0f, 0}));
    CHECK(none.calls().empty());
}
TEST("ui: frontend Debug-Befehl frontend zeigt Zug, geschriebene Züge und Kampagnenseite") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_debug", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    fe::CampaignScreen* camp = to_training_campaign(r);
    REQUIRE(camp != nullptr);
    const debug::Handler* h = reg.find("frontend");
    REQUIRE(h != nullptr);
    debug::Output out;
    CHECK((*h)(debug::Args{}, out).kind() == debug::Outcome::Kind::Done);
    std::string all;
    for (const std::string& l : out.lines()) all += l + "\n";
    CHECK(debug::contains_nocase(all, "level: C1M1A"));
    CHECK(debug::contains_nocase(all, "training: ja"));
    CHECK(debug::contains_nocase(all, "zugdatei: training.plt"));
    CHECK(debug::contains_nocase(all, "geschrieben: training.plt ("));
    CHECK(debug::contains_nocase(all, "seite: 1 (Besprechung)"));
    CHECK(debug::contains_nocase(all, "strike: " + std::to_string(camp->strike_count()) + "/1"));
    CHECK(debug::contains_nocase(all, "platz 36: "));
    // Nach dem Ende des Front Ends ist der Befehl abgemeldet.
    REQUIRE(r.click(fe::kLaunchTeam));
    CHECK(reg.find("frontend") == nullptr);
}
TEST("ui: frontend Übersicht zeichnet die Geschichte mit Schrift 1 (fn_5298f0, Kommas)") {
    bool data = false;
    const std::string root = game_root("frontend_story", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (planets.b2d)");
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kTraining));
    REQUIRE(r.click(fe::kTraining1));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    r.draw();
    int blocks = 0;
    for (const DrawnText& d : r.host.text_renderer.drawn) {
        if (!d.block) continue;
        ++blocks;
        CHECK(d.font == ui::FontId::TextBlocks);
    }
    CHECK_EQ(blocks, 1);
}
