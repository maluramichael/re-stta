// Tests für ui/ingame/hud.h und ui/ingame/hud_table.h: Lage der Leisten, Knöpfe und ihre Befehle, Sperren,
// Belegung, Zielzeile, Sprechkopf, Debug-Ebene und -Befehl; mit RESTTA_DATA Bau aus hud/hud.b2d und die Exe-Tabellen.
#include "test.h"

#include "exe_image.h"

#include "assets/b2d.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "ingame_hud_fixture.h"
#include "input/bindings.h"
#include "input/camera_control.h"
#include "input/input_frame.h"
#include "input_feed.h"
#include "mission/commands.h"
#include "mission/script.h"
#include "ui/canvas.h"
#include "ui/debug_ui.h"
#include "ui/ingame/hud.h"
#include "ui/ingame/hud_table.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

namespace restta {
namespace {

namespace units = game::units;
namespace ingame = ui::ingame;

using namespace test_hud;

}  // namespace

TEST("ui: ingame HUD baut die Leisten an der Lage des Originals") {
    const Built b(640, 480);
    const ingame::Hud& hud = b.hud;
    CHECK(hud.built());
    // rects_update_screen_4ad1f0: StrikeTeam rechts unten, Command links unten, UnitInfo oben links.
    const ui::Button* s1 = hud.button(ingame::kSlotButtonFirst);
    REQUIRE(s1 != nullptr);
    CHECK_EQ(s1->control_name(), std::string("slot_1"));
    CHECK_NEAR(s1->screen_rect().x0, 640 - 321 + 54, 1e-4);
    CHECK_NEAR(s1->screen_rect().y0, 480 - 138 + 12, 1e-4);
    const ui::Button* c2 = hud.button(ingame::kCommandButtonFirst + 1);
    REQUIRE(c2 != nullptr);
    CHECK_NEAR(c2->screen_rect().x0, 47, 1e-4);
    CHECK_NEAR(c2->screen_rect().y0, 480 - 332 + 80, 1e-4);
    const ui::Button* f1 = hud.button(ingame::kFormButtonFirst);
    REQUIRE(f1 != nullptr);
    CHECK_NEAR(f1->screen_rect().x0, 640 - 321 - (61 - 18) + 8, 1e-4);
    const ui::Button* agg = hud.button(ingame::kAggButtonFirst + 3);
    REQUIRE(agg != nullptr);
    CHECK_NEAR(agg->screen_rect().x0, 119, 1e-4);
    // Ohne gewählte Einheit sind Command und UnitInfo aus, die Formationsleiste zu.
    CHECK(!c2->parent()->visible());
    CHECK(!f1->parent()->visible());
    CHECK(s1->parent()->visible());
    CHECK(b.hud.over_hud(640 - 10, 480 - 10));
    CHECK(!b.hud.over_hud(320, 200));
}

TEST("ui: ingame HUD Stop-Knopf gibt Stop") {
    Built b;
    World w;
    w.list.select(w.a);
    b.hud.update(w.list, w.status);
    CHECK_EQ(b.hud.current_unit(), w.a);
    click_button(b.hud, w, ingame::kCommandButtonFirst + static_cast<int>(ingame::StdCommand::Stop));
    CHECK(w.list.find(w.a)->order.kind == units::OrderKind::Stop);
    CHECK(w.list.find(w.b)->order.kind == units::OrderKind::None);
    const game::GameEvent* hc = w.last(game::EventKind::HudCommand);
    REQUIRE(hc != nullptr);
    CHECK_EQ(hc->a, 1);
    CHECK_EQ(hc->b, 1);
    CHECK_EQ(w.count(game::EventKind::OrderIssued), 1);
    CHECK(b.hud.pending() == ingame::PendingCommand::None);
}

TEST("ui: ingame HUD Move-Knopf wählt den Zeigermodus, Hold wirkt sofort") {
    Built b;
    World w;
    w.list.select(w.a);
    w.list.select(w.b);
    b.hud.update(w.list, w.status);
    click_button(b.hud, w, ingame::kCommandButtonFirst + static_cast<int>(ingame::StdCommand::Move));
    CHECK(b.hud.pending() == ingame::PendingCommand::Move);
    CHECK_EQ(w.count(game::EventKind::OrderIssued), 0);
    const game::GameEvent* hc = w.last(game::EventKind::HudCommand);
    REQUIRE(hc != nullptr);
    CHECK_EQ(hc->a, 0);
    click_button(b.hud, w, ingame::kCommandButtonFirst + static_cast<int>(ingame::StdCommand::Hold));
    CHECK(b.hud.pending() == ingame::PendingCommand::None);
    CHECK(w.list.find(w.a)->order.kind == units::OrderKind::Hold);
    CHECK(w.list.find(w.b)->order.kind == units::OrderKind::Hold);
}

TEST("ui: ingame HUD Modusknöpfe setzen Behaviour") {
    Built b;
    World w;
    w.list.select(w.a);
    b.hud.update(w.list, w.status);
    // agg_1..4 senden 0x21e(0..3): Stealth, Normal, Aggressive, Berserk.
    click_button(b.hud, w, ingame::kAggButtonFirst + 0);
    CHECK(w.list.find(w.a)->behaviour == units::Behaviour::Stealth);
    click_button(b.hud, w, ingame::kAggButtonFirst + 2);
    CHECK(w.list.find(w.a)->behaviour == units::Behaviour::Aggressive);
    click_button(b.hud, w, ingame::kAggButtonFirst + 3);
    CHECK(w.list.find(w.a)->behaviour == units::Behaviour::Berserk);
    click_button(b.hud, w, ingame::kAggButtonFirst + 1);
    CHECK(w.list.find(w.a)->behaviour == units::Behaviour::Normal);
    CHECK_EQ(w.count(game::EventKind::ModeChanged), 4);
    CHECK(w.list.find(w.b)->behaviour == units::Behaviour::Normal);
    // Stufen hin und zurück.
    for (int l = 0; l < 4; ++l) CHECK_EQ(ingame::level_from_behaviour(ingame::behaviour_from_level(l)), l);
}

TEST("ui: ingame HUD gesperrte Knöpfe tun nichts") {
    Built b;
    World w;
    w.list.select(w.a);
    // Nur Move und die Auswahl frei; ein gesetztes oberes Bit sperrt die übrigen Gruppen (Modi, Formationen).
    w.status.hud_enabled = ingame::command_bit(0) | ingame::kHudSelection;
    b.hud.update(w.list, w.status);
    const ui::Button* stop = b.hud.button(ingame::kCommandButtonFirst + 1);
    REQUIRE(stop != nullptr);
    CHECK(!stop->enabled);
    CHECK(b.hud.button(ingame::kCommandButtonFirst)->enabled);
    click_button(b.hud, w, ingame::kCommandButtonFirst + 1);
    click_button(b.hud, w, ingame::kAggButtonFirst);
    CHECK(w.list.find(w.a)->order.kind == units::OrderKind::None);
    CHECK(w.list.find(w.a)->behaviour == units::Behaviour::Normal);
    CHECK_EQ(w.count(game::EventKind::HudCommand), 0);
    // Die Belegung drückt gesperrte Knöpfe ebenso nicht (0x727 mit a = 1).
    input::ActionEvent e;
    e.action = input::Action::HudCommand;
    e.a = 1;
    e.b = 1;
    ingame::HudContext ctx = w.ctx();
    CHECK(b.hud.on_action(e, ctx));
    CHECK(w.list.find(w.a)->order.kind == units::OrderKind::None);
    CHECK(b.hud.button(ingame::kSlotButtonFirst)->enabled);
    CHECK(!b.hud.button(ingame::kAggButtonFirst)->enabled);
    // Mit einem anderen oberen Bit, aber ohne kHudSelection sind die Plätze gesperrt.
    w.status.hud_enabled = ingame::command_bit(0) | ingame::kHudAggression;
    b.hud.update(w.list, w.status);
    CHECK(!b.hud.button(ingame::kSlotButtonFirst)->enabled);
    CHECK(b.hud.button(ingame::kAggButtonFirst)->enabled);
    // Nur Befehlsbits (Skript ohne Kenntnis der Gruppen): Stop gesperrt, Modi und Plätze frei.
    w.status.hud_enabled = ingame::command_bit(0);
    b.hud.update(w.list, w.status);
    CHECK(!b.hud.button(ingame::kCommandButtonFirst + 1)->enabled);
    CHECK(b.hud.button(ingame::kAggButtonFirst)->enabled);
    CHECK(b.hud.button(ingame::kSlotButtonFirst)->enabled);
    click_button(b.hud, w, ingame::kAggButtonFirst);
    CHECK(w.list.find(w.a)->behaviour == units::Behaviour::Stealth);
}

TEST("ui: ingame HUD Knöpfe über debug_ui resolve_click auffindbar") {
    Built b;
    World w;
    w.list.select(w.a);
    b.hud.update(w.list, w.status);
    std::vector<ui::DebugLayer> layers;
    b.hud.debug_layers(layers);
    REQUIRE(layers.size() == 1);
    CHECK_EQ(layers[0].title, std::string("hud"));
    CHECK(layers[0].input);
    const ui::ClickPoint p = ui::resolve_click(layers, "command_2");
    CHECK(p.ok);
    const ui::RectF r = rect_of(b.hud, ingame::kCommandButtonFirst + 1);
    CHECK(r.contains(static_cast<float>(p.x), static_cast<float>(p.y)));
    CHECK(ui::resolve_click(layers, "slot_2").ok);
    // Formationsleiste zu: form_1 nicht klickbar; Kennung 26 ist command_2.
    CHECK(!ui::resolve_click(layers, "form_1").ok);
    CHECK(ui::resolve_click(layers, "26").ok);
    // Gesperrt: nicht klickbar.
    w.status.hud_enabled = 0;
    b.hud.update(w.list, w.status);
    const ui::ClickPoint q = ui::resolve_click(layers, "command_2");
    CHECK(!q.ok);
    CHECK(!q.error.empty());
}

TEST("ui: ingame HUD Platz- und Gruppenknöpfe wählen") {
    Built b;
    World w;
    b.hud.update(w.list, w.status);
    CHECK_EQ(b.hud.slot_unit(0), w.a);
    CHECK_EQ(b.hud.slot_unit(1), w.b);
    click_button(b.hud, w, ingame::kSlotButtonFirst + 1);
    CHECK(w.list.selected() == std::vector<units::UnitId>{w.b});
    CHECK_EQ(w.count(game::EventKind::SelectionChanged), 1);
    // Strg schaltet um (L_4a8651: 0x120 bzw. 0x11f).
    b.hud.update(w.list, w.status);
    click_button(b.hud, w, ingame::kSlotButtonFirst, Modifier::Ctrl);
    CHECK((w.list.selected() == std::vector<units::UnitId>{w.a, w.b}));
    click_button(b.hud, w, ingame::kSlotButtonFirst + 1, Modifier::Ctrl);
    CHECK(w.list.selected() == std::vector<units::UnitId>{w.a});
    // group_1 wählt die Plätze 1..6 und 19.
    w.list.clear_selection();
    b.hud.update(w.list, w.status);
    click_button(b.hud, w, ingame::kGroupButtonFirst);
    CHECK((w.list.selected() == std::vector<units::UnitId>{w.a, w.b}));
    // f öffnet die Formationsleiste, form_2 wählt TPL_SingleFile.
    b.hud.update(w.list, w.status);
    click_button(b.hud, w, ingame::kFormationIconButton);
    CHECK(b.hud.formation_panel_shown());
    click_button(b.hud, w, ingame::kFormButtonFirst + 1);
    CHECK_EQ(b.hud.formation(), 1);
}

TEST("ui: ingame HUD Belegung übersetzt Aktionen") {
    Built b;
    World w;
    w.list.select(w.a);
    b.hud.update(w.list, w.status);
    ingame::HudContext ctx = w.ctx();
    auto act = [&](input::Action a, int x, int y = 0) {
        input::ActionEvent e;
        e.action = a;
        e.a = x;
        e.b = y;
        return b.hud.on_action(e, ctx);
    };
    CHECK(act(input::Action::HudCommand, 1, static_cast<int>(ingame::StdCommand::Stop)));  // Taste S
    CHECK(w.list.find(w.a)->order.kind == units::OrderKind::Stop);
    CHECK(act(input::Action::Formation, 0));  // Taste V: 0x728(0) = Stealth
    CHECK(w.list.find(w.a)->behaviour == units::Behaviour::Stealth);
    CHECK(act(input::Action::HudSlot, 3));  // F4: Formation 3
    CHECK_EQ(b.hud.formation(), 3);
    CHECK(act(input::Action::HudCommand, 1, 0));  // Taste M: Move wählen
    CHECK(b.hud.pending() == ingame::PendingCommand::Move);
    CHECK(act(input::Action::CancelCommand, 0));
    CHECK(b.hud.pending() == ingame::PendingCommand::None);
    // Trupps: Alt+2 speichert, 2 wählt, Strg+3 fügt hinzu.
    CHECK(act(input::Action::SquadAlt, 2));
    CHECK_EQ(w.list.find(w.a)->squads, 1u << 2);
    w.list.clear_selection();
    w.list.select(w.b);
    CHECK(act(input::Action::SquadAlt, 3));
    CHECK(act(input::Action::SquadSelect, 2));
    CHECK(w.list.selected() == std::vector<units::UnitId>{w.a});
    // #3755: dieselbe Ziffer mehrmals wählt nur. Kein Befehl, kein Schritt, die Lage bleibt.
    const auto order_before = w.list.find(w.a)->order.kind;
    const auto position_before = w.list.find(w.a)->position;
    for (int i = 0; i < 10; ++i) CHECK(act(input::Action::SquadSelect, 2));
    CHECK(w.list.find(w.a)->order.kind == order_before);
    CHECK_EQ(w.list.find(w.a)->position.x, position_before.x);
    CHECK_EQ(w.list.find(w.a)->position.y, position_before.y);
    CHECK(w.list.selected() == std::vector<units::UnitId>{w.a});
    CHECK(act(input::Action::SquadAssign, 3));
    CHECK((w.list.selected() == std::vector<units::UnitId>{w.a, w.b}));
    // Tab schaltet das HUD aus und wieder an.
    CHECK(act(input::Action::HudMessage715, 0));
    CHECK(!b.hud.shown());
    CHECK(act(input::Action::HudMessage715, 0));
    CHECK(b.hud.shown());
    // Kamera-Aktionen gehören nicht dem HUD.
    CHECK(!act(input::Action::CameraZoomIn, 0));
}

TEST("ui: ingame HUD Zielzeile, Sprechkopf und Zeichnen") {
    Built b;
    World w;
    b.hud.set_locale([](int line) { return line == 0x262 ? std::string("Ziel") : std::string(); });
    w.status.objective_line = 0x262;
    w.status.dialogue = "C1M1A_Dialogue_SS1";
    w.status.dialogue_number = 1;
    b.hud.update(w.list, w.status);
    CHECK_EQ(b.hud.objective_text(), std::string("Ziel"));
    // Nach dem Blinken (30 Ticks) steht die Zeile jedes Bild.
    for (int i = 0; i < ingame::Hud::kObjectiveBlinkTicks; ++i) b.hud.update(w.list, w.status);
    ui::RecordingCanvas canvas;
    RecordingText text;
    b.hud.draw(canvas, text);
    REQUIRE(text.drawn.size() == 1);
    CHECK_EQ(text.drawn[0].text, std::string("Ziel"));
    CHECK_NEAR(text.drawn[0].x, 1.0, 1e-6);
    CHECK_NEAR(text.drawn[0].y, 1.0, 1e-6);
    CHECK(text.drawn[0].font == ui::FontId::TextBlocks);
    CHECK_EQ(text.drawn[0].colour, 0xffcfe1ffu);
    CHECK_EQ(canvas.clip_depth(), 0);
    // Sprechkopf: erste Box von TalkingHeadPanel (32x14 bei 0,0) rechtsbündig (widget_draw_530ae0).
    const ui::RectF panel_box = ui::RectF::xywh(640 - 264, 0, 32, 14);
    const auto quads = canvas.quads();
    CHECK(std::any_of(quads.begin(), quads.end(), [&](const ui::DrawCall& c) { return c.dst == panel_box; }));
    // Ohne Dialog fehlt er nach dem Ausblenden (0,25 s, 8 Ticks ohne Quelle des Tons).
    w.status.dialogue.clear();
    w.status.dialogue_number = -1;
    for (int i = 0; i < 8; ++i) b.hud.update(w.list, w.status);
    b.hud.update(w.list, w.status);
    ui::RecordingCanvas c2;
    b.hud.draw(c2, text);
    const auto q2 = c2.quads();
    CHECK(std::none_of(q2.begin(), q2.end(), [&](const ui::DrawCall& c) { return c.dst == panel_box; }));
    // Gewählte Einheit: Command sichtbar, Stop-Bild aus commands_std über command_2.
    w.list.select(w.a);
    b.hud.update(w.list, w.status);
    ui::RecordingCanvas c3;
    b.hud.draw(c3, text);
    const ui::RectF stop = rect_of(b.hud, ingame::kCommandButtonFirst + 1);
    const auto q3 = c3.quads();
    CHECK(std::any_of(q3.begin(), q3.end(), [&](const ui::DrawCall& c) {
        return c.dst == stop && c.uv == ui::RectF{0, 0, 1, 1} && c.texture == kTex;
    }));
}

TEST("ui: ingame HUD Debug-Befehl hud") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    Built b;
    World w;
    w.list.select(w.a);
    b.hud.update(w.list, w.status);
    b.hud.register_debug(reg);
    const debug::Handler* h = reg.find("hud");
    REQUIRE(h != nullptr);
    debug::Output out;
    const debug::Outcome o = (*h)(debug::Args{}, out);
    CHECK(o.kind() == debug::Outcome::Kind::Done);
    const auto& lines = out.lines();
    auto has = [&](std::string_view s) {
        return std::any_of(lines.begin(), lines.end(),
                           [&](const std::string& l) { return l.find(s) != std::string::npos; });
    };
    CHECK(has("hud: an"));
    CHECK(has("auswahl: 1"));
    CHECK(has("knopf: command_2 befehl 1 stop frei"));
    CHECK(has("knopf: form_1 formation TPL_ArrowHead versteckt"));
    CHECK(has("zeiger: -"));
}

TEST("ui: ingame HUD Rahmen aus der Installation (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    ingame::Hud hud;
    const Status st = hud.load(fs, test_textures(), 1040, 827);
    REQUIRE(st.ok());
    // Alle 59 Knöpfe der Namenstabelle haben eine PB-Zeile in den vier Leisten.
    for (int id = 0; id < ingame::kHudButtonCount; ++id) {
        const ui::Button* b = hud.button(id);
        CHECK(b != nullptr);
        if (b) CHECK_EQ(b->control_name(), std::string(ingame::hud_button_names()[static_cast<size_t>(id)].name));
    }
    // Lage wie das Referenzbild 3175-d3d-off-95s.png (1040x827): slot_1 bei (1040 - 321 + 54, 827 - 138 + 12).
    CHECK_NEAR(hud.button(ingame::kSlotButtonFirst)->screen_rect().x0, 773, 1e-4);
    CHECK_NEAR(hud.button(ingame::kSlotButtonFirst)->screen_rect().y0, 701, 1e-4);
    CHECK_NEAR(hud.button(ingame::kCommandButtonFirst)->screen_rect().y0, 827 - 332 + 80, 1e-4);
    // Jeder Rahmen der Liste steht in hud.b2d.
    auto doc = assets::load_b2d(fs, ingame::kHudB2dPath);
    REQUIRE(doc.ok());
    for (const ingame::HudFrameEntry& f : ingame::hud_frames()) CHECK(doc->find_frame(f.name) != nullptr);
    auto head = assets::load_b2d(fs, ingame::kTalkingHeadB2dPath);
    REQUIRE(head.ok());
    CHECK(head->find_frame(ingame::kTalkingHeadFrame) != nullptr);
}

TEST("ui: ingame HUD Exe-Tabellen gegen die Exe (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    CHECK_EQ(exe.cstring(0x56c92c), std::string(ingame::kHudB2dPath));
    CHECK_EQ(exe.cstring(0x56c8fc), std::string(ingame::kGreyoutSpritePath));
    CHECK_EQ(exe.cstring(0x58d15c), std::string(ingame::kTalkingHeadB2dPath));
    CHECK_EQ(exe.cstring(0x58d148), std::string(ingame::kTalkingHeadFrame));
    const auto frames = ingame::hud_frames();
    CHECK_EQ(frames.size(), size_t{22});
    for (size_t i = 0; i < frames.size(); ++i) {
        const uint32_t a = 0x56bd58 + static_cast<uint32_t>(i) * 12;
        CHECK_EQ(exe.cstring(exe.u32(a)), std::string(frames[i].name));
        CHECK_EQ(exe.i32(a + 4), frames[i].a);
        CHECK_EQ(exe.i32(a + 8), frames[i].b);
    }
    const auto names = ingame::hud_button_names();
    CHECK_EQ(names.size(), size_t{59});
    for (size_t i = 0; i < names.size(); ++i) {
        const uint32_t a = 0x56be60 + static_cast<uint32_t>(i) * 8;
        CHECK_EQ(exe.cstring(exe.u32(a)), std::string(names[i].name));
        CHECK_EQ(exe.i32(a + 4), names[i].id);
    }
    CHECK_EQ(exe.u32(0x56c038), 0u);  // Ende der Namenstabelle
    const auto tpl = ingame::formation_templates();
    for (size_t i = 0; i < tpl.size(); ++i)
        CHECK_EQ(exe.cstring(exe.u32(0x56bd38 + static_cast<uint32_t>(i) * 4)), std::string(tpl[i]));
}

TEST("ui: ingame HUD compass points up looking north and left looking east") {
    std::string b2d(kTestB2d);
    b2d += "[F11]\r\nD=\"compass\" 64 64\r\nB0=\"c\" 1 0 0 0 64 64 0 0 0.0 0.0 1.0 1.0\r\n";
    const auto parsed = assets::parse_b2d(b2d);
    REQUIRE(parsed.ok());
    assets::B2dDocument doc = parsed.value();
    doc.path = "hud/hud.b2d";
    Built b;
    REQUIRE(b.hud.build({doc, &b.head}, test_textures(), 640, 480));
    input::CameraControl camera;
    // Drawn angle of the only turned quad: clockwise on screen, 0 = the arrow of the picture points up.
    const auto angle = [&] {
        b.hud.set_compass(camera.pose());
        ui::RecordingCanvas canvas;
        const RecordingText text;
        b.hud.draw(canvas, text);
        for (const ui::DrawCall& c : canvas.calls())
            if (c.kind == ui::DrawCall::Kind::QuadRotated) return c.angle;
        return 100.0f;
    };
    camera.drag_rotate(0, 0);  // start heading, north: the view follows the orbit (look yaw = yaw + pi)
    CHECK_NEAR(std::sin(angle()), 0.0, 1e-3);
    CHECK_NEAR(std::cos(angle()), 1.0, 1e-3);
    camera.drag_rotate(157, 0);  // 0.01 rad per count: orbit yaw 1.572, looking east
    CHECK_NEAR(std::sin(angle()), -1.0, 1e-3);
    CHECK_NEAR(std::cos(angle()), 0.0, 1e-3);
}

TEST("ui: ingame HUD shows the mines on the button Lay mines and locks it without any") {
    // The invented HUD has no special buttons: give the command frame one.
    std::string b2d(kTestB2d);
    b2d.insert(b2d.find("[F2]"), "PB4=\"command_14\" \"my_button\" 0 12 152 32 32\r\n");
    const auto parsed = assets::parse_b2d(b2d);
    REQUIRE(parsed.ok());
    assets::B2dDocument doc = parsed.value();
    doc.path = "hud/hud.b2d";
    Built b;
    REQUIRE(b.hud.build({doc, &b.head}, test_textures(), 640, 480));
    World w;
    int a = 100, other = 95;
    b.hud.set_special_commands(
        [&](const units::Unit& u) { return u.id == w.a ? ingame::special_bit(ingame::SpecialCommand::LayMines) : 0u; });
    b.hud.set_mine_source([&](const units::Unit& u) { return u.id == w.a ? a : other; });
    w.list.select(w.a);
    b.hud.update(w.list, w.status);
    const int button = b.hud.special_button(ingame::SpecialCommand::LayMines);
    REQUIRE(button >= 0);
    const ui::RectF r = rect_of(b.hud, button);
    auto number = [&]() -> std::optional<RecordingText::Drawn> {
        ui::RecordingCanvas canvas;
        const RecordingText text;
        b.hud.draw(canvas, text);
        for (const auto& d : text.drawn)
            if (d.colour == 0xffffff00u) return d;
        return std::nullopt;
    };
    auto n = number();
    REQUIRE(n.has_value());
    CHECK_EQ(n->text, std::string("100"));
    CHECK_NEAR(n->x, r.x1 - 1.0f, 1e-4);
    CHECK_NEAR(n->y, r.y1 - 8.0f, 1e-4);
    CHECK(n->font == ui::FontId::TextBlocks);
    // The most of all selected units counts (+0x2e30), and it falls with the supply.
    w.list.select(w.b);
    a = 90;
    b.hud.update(w.list, w.status);
    CHECK_EQ(number()->text, std::string("95"));
    a = 0;
    other = 0;
    b.hud.update(w.list, w.status);
    CHECK(!number().has_value());
    CHECK_EQ(b.hud.special_button(ingame::SpecialCommand::LayMines), -1);
}

TEST("ui: ingame HUD shows the air strikes and medevac boats left on their buttons") {
    std::string b2d(kTestB2d);
    b2d.insert(b2d.find("[F2]"),
               "PB4=\"command_14\" \"my_button\" 0 12 152 32 32\r\n"
               "PB5=\"command_15\" \"my_button\" 0 47 152 32 32\r\n");
    const auto parsed = assets::parse_b2d(b2d);
    REQUIRE(parsed.ok());
    assets::B2dDocument doc = parsed.value();
    doc.path = "hud/hud.b2d";
    Built b;
    REQUIRE(b.hud.build({doc, &b.head}, test_textures(), 640, 480));
    World w;
    const uint32_t both =
        ingame::special_bit(ingame::SpecialCommand::Airstrike) | ingame::special_bit(ingame::SpecialCommand::Medevac);
    b.hud.set_special_commands([&](const units::Unit&) { return both; });
    int strikes = 3, boats = 2;
    b.hud.set_stock_source(
        [&](ingame::SpecialCommand c) { return c == ingame::SpecialCommand::Airstrike ? strikes : boats; });
    w.list.select(w.a);
    b.hud.update(w.list, w.status);
    // The number in the lower right corner of the button of this command, empty without one.
    auto number = [&](ingame::SpecialCommand c) -> std::string {
        const ui::RectF r = rect_of(b.hud, b.hud.special_button(c));
        ui::RecordingCanvas canvas;
        const RecordingText text;
        b.hud.draw(canvas, text);
        for (const auto& d : text.drawn)
            if (d.colour == 0xffffff00u && d.x == r.x1 - 1.0f && d.y == r.y1 - 8.0f) return d.text;
        return {};
    };
    CHECK_EQ(number(ingame::SpecialCommand::Airstrike), std::string("3"));
    CHECK_EQ(number(ingame::SpecialCommand::Medevac), std::string("2"));
    // One of each used; at 0 the number is gone.
    strikes = 2;
    boats = 1;
    CHECK_EQ(number(ingame::SpecialCommand::Airstrike), std::string("2"));
    CHECK_EQ(number(ingame::SpecialCommand::Medevac), std::string("1"));
    strikes = 0;
    boats = 0;
    CHECK_EQ(number(ingame::SpecialCommand::Airstrike), std::string());
    CHECK_EQ(number(ingame::SpecialCommand::Medevac), std::string());
}

}  // namespace restta
