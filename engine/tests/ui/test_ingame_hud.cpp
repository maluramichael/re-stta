// Tests für ui/ingame/hud.h und ui/ingame/hud_table.h: Lage der Leisten, Knöpfe und ihre Befehle, Sperren,
// Belegung, Zielzeile, Sprechkopf, Debug-Ebene und -Befehl; mit RESTTA_DATA Bau aus hud/hud.b2d und die Exe-Tabellen.
#include "test.h"

#include "exe_image.h"

#include "assets/b2d.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "game/events.h"
#include "game/units/unit.h"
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

// Kleine erfundene B2D-Datei mit den Rahmen, die das HUD braucht (Größen wie hud.b2d, wenige Knöpfe).
constexpr std::string_view kTestB2d =
    "; Blue Tongue 2D file\r\n"
    "[T0]\r\nF=\".\\a.ppm\"\r\nUId=1\r\n"
    "[F0]\r\nD=\"StrikeTeam\" 321 138\r\n"
    "B0=\"h1\" -1 1000 55 45 30 2 0 0 0.0 0.0 0.0 0.0\r\n"
    "B1=\"h2\" -1 1001 98 45 30 2 0 0 0.0 0.0 0.0 0.0\r\n"
    "B2=\"bg\" 1 0 32 0 185 138 0 0 0.0 0.0 0.5 0.5\r\n"
    "PB0=\"slot_2\" \"my_button\" 0 97 12 32 32\r\n"
    "PB1=\"group_1\" \"my_button\" 0 87 21 9 18\r\n"
    "PB2=\"f\" \"my_button\" 0 1 112 31 22\r\n"
    "PB3=\"slot_1\" \"my_button\" 0 54 12 32 32\r\n"
    "[F1]\r\nD=\"Command\" 89 332\r\n"
    "B0=\"bg\" 1 0 0 76 89 256 0 0 0.0 0.0 0.5 1.0\r\n"
    "PB0=\"command_1\" \"my_button\" 0 12 80 32 32\r\n"
    "PB1=\"command_2\" \"my_button\" 0 47 80 32 32\r\n"
    "PB2=\"command_3\" \"my_button\" 0 12 116 32 32\r\n"
    "PB3=\"command_4\" \"my_button\" 0 47 116 32 32\r\n"
    "[F2]\r\nD=\"UnitInfo\" 155 156\r\n"
    "B0=\"bg\" 1 0 5 12 150 144 0 0 0.0 0.0 0.5 0.5\r\n"
    "PB0=\"agg_4\" \"my_button\" 0 119 33 16 16\r\n"
    "PB1=\"agg_3\" \"my_button\" 0 131 53 16 16\r\n"
    "PB2=\"agg_1\" \"my_button\" 0 136 99 16 16\r\n"
    "PB3=\"agg_2\" \"my_button\" 0 138 75 16 16\r\n"
    "[F3]\r\nD=\"formation_panel\" 61 123\r\n"
    "PB0=\"form_1\" \"my_button\" 0 8 30 20 20\r\n"
    "PB1=\"form_2\" \"my_button\" 0 30 26 20 20\r\n"
    "[F4]\r\nD=\"my_button\" 32 96\r\n"
    "B0=\"n\" 1 100 0 0 32 32 0 0 0.5 0.2 0.125 0.125\r\n"
    "B1=\"p\" 1 101 0 32 32 32 0 0 0.5 0.2 0.125 0.125\r\n"
    "B2=\"h\" 1 102 0 64 32 32 0 0 0.5 0.2 0.125 0.125\r\n"
    "[F5]\r\nD=\"white32\" 32 32\r\nB0=\"w\" 1 0 0 0 32 32 0 0 0.0 0.0 1.0 1.0\r\n"
    "[F6]\r\nD=\"commands_std\" 409 70\r\n"
    "B0=\"move\" 1 0 1 3 32 32 0 0 0.0 0.0 1.0 1.0\r\n"
    "B1=\"stop\" 1 1 34 3 32 32 0 0 0.0 0.0 1.0 1.0\r\n"
    "[F7]\r\nD=\"GreyOutFrame\" 32 32\r\nB0=\"g\" 1 0 0 0 32 32 0 0 0.6 0.6 0.125 0.125\r\n"
    "[F8]\r\nD=\"health_small\" 30 2\r\nB0=\"hs\" 1 0 0 0 30 2 0 0 0.0 0.8 0.1 0.01\r\n"
    "[F9]\r\nD=\"InfoBar\" 301 11\r\nB0=\"ib\" 1 0 0 0 174 11 0 0 0.0 0.5 0.6 0.04\r\n"
    "[F10]\r\nD=\"agression_icon\" 36 77\r\n"
    "B0=\"a1\" 1 1 0 0 16 16 0 0 0.70 0.23 0.06 0.06\r\n"
    "B1=\"a0\" 1 0 0 20 16 16 0 0 0.78 0.23 0.06 0.06\r\n"
    "B2=\"a5\" 1 5 20 0 16 16 0 0 0.70 0.16 0.06 0.06\r\n";

// Erfundener Sprechkopf (Rahmen TalkingHeadPanel 264x78).
constexpr std::string_view kTestHead =
    "; Blue Tongue 2D file\r\n"
    "[T0]\r\nF=\"..\\Hud\\a.ppm\"\r\nUId=2\r\n"
    "[F0]\r\nD=\"TalkingHeadPanel\" 264 78\r\n"
    "B0=\"l\" 2 0 0 0 32 14 0 0 0.12 0.09 0.12 0.05\r\n"
    "B1=\"face\" 2 1 189 14 64 64 0 0 0.71 0.06 0.25 0.25\r\n";

constexpr ui::TextureId kTex = 7;

ui::TextureLookup test_textures() {
    return [](std::string_view) { return kTex; };
}

using Feed = test_ui::InputFeed;

// Erfundenes Strike-Team: Einheiten in den Plätzen 0 und 1, eine gegnerische Zielscheibe.
struct World {
    units::UnitList list;
    game::EventQueue events;
    mission::DirectCommandSink sink{list, &events};
    units::UnitId a = 0, b = 0, enemy = 0;
    mission::MissionStatus status;

    World() {
        units::Unit u;
        u.kind = units::UnitKind::Soldier;
        u.side = units::Side::Human;
        u.flags = units::UnitStrikeTeam;
        u.platoon_slot = 0;
        u.health = 0.5f;
        a = list.add(u);
        u.platoon_slot = 1;
        u.health = 1.0f;
        b = list.add(u);
        units::Unit t;
        t.kind = units::UnitKind::Structure;
        t.side = units::Side::Computer;
        t.flags = units::UnitNoSelect;
        enemy = list.add(t);
        status.level = "TEST";
    }
    ingame::HudContext ctx() { return ingame::HudContext{list, sink, events}; }
    int count(game::EventKind k) const {
        int n = 0;
        for (const game::GameEvent& e : events.events()) n += e.kind == k ? 1 : 0;
        return n;
    }
    const game::GameEvent* last(game::EventKind k) const {
        const game::GameEvent* r = nullptr;
        for (const game::GameEvent& e : events.events())
            if (e.kind == k) r = &e;
        return r;
    }
};

struct Built {
    assets::B2dDocument doc, head;
    ingame::Hud hud;
    explicit Built(int w = 640, int h = 480) {
        auto d = assets::parse_b2d(kTestB2d);
        REQUIRE(d.ok());
        doc = d.take();
        doc.path = "hud/hud.b2d";  // Texturpfade gelten relativ zum Ordner der Datei (B2dDocument::texture_path)
        auto t = assets::parse_b2d(kTestHead);
        REQUIRE(t.ok());
        head = t.take();
        head.path = "Common/TalkingHead.b2d";
        REQUIRE(hud.build({doc, &head}, test_textures(), w, h));
    }
};

ui::RectF rect_of(const ingame::Hud& hud, int id) {
    const ui::Button* b = hud.button(id);
    return b ? b->screen_rect() : ui::RectF{};
}

// Linksklick in die Mitte des Knopfs: Drücken in einem Tick, Loslassen im nächsten (wie click der Debug-Schnittstelle).
// Taste, die beim Klick gehalten wird.
enum class Modifier { None, Ctrl };

void click_button(ingame::Hud& hud, World& w, int id, Modifier mod = Modifier::None) {
    const bool ctrl = mod == Modifier::Ctrl;
    const ui::RectF r = rect_of(hud, id);
    Feed f;
    f.move(static_cast<int>((r.x0 + r.x1) / 2), static_cast<int>((r.y0 + r.y1) / 2));
    if (ctrl) f.key_down(platform::Key::LeftCtrl);
    f.press(platform::MouseLeft);
    ingame::HudContext ctx = w.ctx();
    hud.tick_input(f.frame(), ctx);
    f.release(platform::MouseLeft);
    if (ctrl) f.key_up(platform::Key::LeftCtrl);
    hud.tick_input(f.frame(), ctx);
}

// TextRenderer-Attrappe: zeichnet nichts, merkt sich die Texte.
class RecordingText final : public ui::TextRenderer {
public:
    struct Drawn {
        std::string text;
        float x, y;
        ui::FontId font;
        ui::Argb colour;
    };
    mutable std::vector<Drawn> drawn;
    int width(ui::FontId, std::string_view text) const override { return static_cast<int>(text.size()) * 6; }
    int line_height(ui::FontId) const override { return 10; }
    std::vector<std::string_view> wrap(ui::FontId, std::string_view text, float) const override { return {text}; }
    float draw(ui::Canvas&, std::string_view text, float x, float y, const ui::TextStyle& s) const override {
        drawn.push_back({std::string(text), x, y, s.font, s.colour});
        return static_cast<float>(text.size()) * 6;
    }
    float draw_block(ui::Canvas&, std::string_view, const ui::RectF&, const ui::TextStyle&) const override { return 0; }
};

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
    CHECK_EQ(w.list.find(w.a)->squad, 2);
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

namespace {
// Invented frames of the tactical map with the names and places of the original's files. The picture frame carries an
// untextured icon box first, as some briefing maps do.
constexpr std::string_view kMapSmall =
    "; Blue Tongue 2D file\r\n[T0]\r\nF=\".\\a.ppm\"\r\nUId=0\r\n"
    "[F0]\r\nD=\"tacmap_on\" 238 141\r\n"
    "B0=\"on_timer_display\" -1 1 195 3 32 10 0 0 0.0 0.0 0.0 0.0\r\n"
    "PB0=\"sb\" \"sb_button\" 0 152 3 11 10\r\n"
    "PB1=\"h1\" \"hide_button\" 0 163 3 13 10\r\n"
    "PB2=\"p1\" \"pan_button\" 0 67 15 160 120\r\n"
    "[F1]\r\nD=\"tacmap_off\" 238 14\r\n"
    "B0=\"timer\" -1 1 195 3 32 10 0 0 0.0 0.0 0.0 0.0\r\n"
    "PB0=\"hb\" \"hb_button\" 0 152 3 11 10\r\n"
    "PB1=\"hs\" \"hs_button\" 0 165 3 11 10\r\n"
    "[F2]\r\nD=\"camera_icon\" 32 32\r\nB0=\"c\" 0 0 0 0 32 32 0 0 0.0 0.0 1.0 1.0\r\n"
    "[F3]\r\nD=\"pointers\" 3 3\r\nB0=\"building\" 0 0 0 0 3 3 0 0 0.5 0.5 0.1 0.1\r\n"
    "[F4]\r\nD=\"radar_frame\" 32 32\r\nB0=\"r\" 0 0 0 0 32 32 0 0 0.0 0.0 1.0 1.0\r\n";
constexpr std::string_view kMapBig =
    "; Blue Tongue 2D file\r\n[T0]\r\nF=\".\\a.ppm\"\r\nUId=0\r\n"
    "[F0]\r\nD=\"big_map\" 360 341\r\n"
    "B0=\"timer\" -1 1 317 3 32 10 0 0 0.0 0.0 0.0 0.0\r\n"
    "PB0=\"bh\" \"bh_button\" 0 285 3 13 10\r\n"
    "PB1=\"bs\" \"bs_button\" 0 274 3 11 10\r\n"
    "PB2=\"mb\" \"map_button\" 0 29 15 320 320\r\n"
    "[F1]\r\nD=\"pointers\" 84 63\r\n"
    "B0=\"trooper\" 0 2 28 0 5 5 0 0 0.0 0.0 0.1 0.1\r\n"
    "B1=\"camera\" 0 6 53 1 31 30 0 0 0.0 0.0 1.0 1.0\r\n";
constexpr std::string_view kMapPictures =
    "; Blue Tongue 2D file\r\n[T0]\r\nF=\".\\a.ppm\"\r\nUId=0\r\n"
    "[F0]\r\nD=\"tacmap_TEST\" 256 256\r\n"
    "B0=\"icon\" -1 2 10 10 8 8 0 0 0.0 0.0 0.0 0.0\r\n"
    "B1=\"map\" 0 0 0 0 256 256 0 0 0.0 0.0 1.0 1.0\r\n";

assets::B2dDocument parsed(std::string_view text, std::string_view path) {
    auto d = assets::parse_b2d(text);
    REQUIRE(d.ok());
    assets::B2dDocument doc = d.take();
    doc.path = std::string(path);
    return doc;
}

void add_test_map(ingame::Hud& hud) {
    const assets::B2dDocument small = parsed(kMapSmall, "hud/small_tactmap.b2d");
    const assets::B2dDocument big = parsed(kMapBig, "hud/big_tactmap.b2d");
    const assets::B2dDocument pictures = parsed(kMapPictures, "Interface/FrontEndTacMaps.b2d");
    REQUIRE(hud.add_map({small, big, pictures}, test_textures(), "TEST"));
    hud.tactical_map().set_field({257, 257});
    hud.set_ground([](float, float) { return std::optional<float>(7.0f); });
}

// Left click at a point of the HUD area (times factor = logical pixels of a w x h screen).
void click_hud(ingame::Hud& hud, World& w, float x, float y) {
    const float f = hud.scale().factor;
    const int width = static_cast<int>(hud.scale().width * f), height = static_cast<int>(hud.scale().height * f);
    Feed feed;
    feed.sampler.set_view(width, height);
    feed.sampler.set_cursor_area({0, 0, width, height});
    feed.move(static_cast<int>(x * f), static_cast<int>(y * f));
    feed.press(platform::MouseLeft);
    ingame::HudContext ctx = w.ctx();
    hud.tick_input(feed.frame(), ctx);
    feed.release(platform::MouseLeft);
    hud.tick_input(feed.frame(), ctx);
}

void f10(ingame::Hud& hud, World& w) {
    input::ActionEvent e;
    e.action = input::Action::TacMapCycle;
    ingame::HudContext ctx = w.ctx();
    CHECK(hud.on_action(e, ctx));
}

TEST("ui: ingame HUD tactical map cycles with F10 and follows its buttons, also scaled") {
    for (const int screen : {640, 1280}) {
        Built b(screen, screen * 3 / 4);
        World w;
        add_test_map(b.hud);
        const ingame::TacticalMap& map = b.hud.tactical_map();
        const float right = b.hud.scale().width;
        const float f = b.hud.scale().factor;
        CHECK(map.view() == ingame::MapView::Clock);
        f10(b.hud, w);
        CHECK(map.view() == ingame::MapView::Big);
        CHECK(b.hud.over_hud(static_cast<int>((right - 100) * f), static_cast<int>(200 * f)));
        f10(b.hud, w);
        CHECK(map.view() == ingame::MapView::Small);
        CHECK(!b.hud.over_hud(static_cast<int>((right - 100) * f), static_cast<int>(200 * f)));
        f10(b.hud, w);
        CHECK(map.view() == ingame::MapView::Clock);
        Feed key;  // T, the engine's second key (F10 opens the internal menu by default)
        key.key_down(platform::Key::T);
        ingame::HudContext ctx = w.ctx();
        b.hud.tick_input(key.frame(), ctx);
        key.key_up(platform::Key::T);
        b.hud.tick_input(key.frame(), ctx);
        CHECK(map.view() == ingame::MapView::Big);
        b.hud.tactical_map().set_view(ingame::MapView::Clock);

        click_hud(b.hud, w, right - 238 + 170, 8);  // hs
        CHECK(map.view() == ingame::MapView::Small);
        click_hud(b.hud, w, right - 238 + 157, 8);  // sb
        CHECK(map.view() == ingame::MapView::Big);
        click_hud(b.hud, w, right - 360 + 279, 8);  // bs
        CHECK(map.view() == ingame::MapView::Small);
        click_hud(b.hud, w, right - 238 + 169, 8);  // h1
        CHECK(map.view() == ingame::MapView::Clock);
        click_hud(b.hud, w, right - 238 + 157, 8);  // hb
        CHECK(map.view() == ingame::MapView::Big);
        click_hud(b.hud, w, right - 360 + 291, 8);  // bh
        CHECK(map.view() == ingame::MapView::Clock);
    }
}

TEST("ui: ingame HUD tactical map orders the selection to a click on the big map") {
    for (const int screen : {640, 1280}) {
        Built b(screen, screen * 3 / 4);
        World w;
        add_test_map(b.hud);
        const float left = b.hud.scale().width - 331;  // picture of the big map: (width - 331, 15), 320 x 320
        f10(b.hud, w);
        click_hud(b.hud, w, left + 100, 215);
        CHECK_EQ(w.count(game::EventKind::OrderIssued), 0);  // nobody selected
        w.list.select(w.a);
        click_hud(b.hud, w, left + 100, 215);
        const units::UnitOrder& order = w.list.find(w.a)->order;
        CHECK(order.kind == units::OrderKind::Move);
        CHECK_NEAR(order.point.x, 400.0f, 1.0f);
        CHECK_NEAR(order.point.y, 480.0f, 1.0f);
        CHECK_NEAR(order.point.z, 7.0f, 1e-4);
        CHECK(w.list.find(w.b)->order.kind == units::OrderKind::None);
    }
}

TEST("ui: ingame HUD tactical map draws picture, units and camera where they are") {
    Built b;
    World w;
    add_test_map(b.hud);
    w.list.find(w.a)->position = {400, 480, 0};
    b.hud.tactical_map().set_camera({640, 590, 30}, {640, 640, 0});
    f10(b.hud, w);
    b.hud.update(w.list, w.status);
    ui::RecordingCanvas canvas;
    RecordingText text;
    b.hud.draw(canvas, text);
    const auto quads = canvas.quads();
    const auto drawn = [&](const ui::RectF& r) {
        return std::any_of(quads.begin(), quads.end(), [&](const ui::DrawCall& c) { return c.dst == r; });
    };
    CHECK(drawn(ui::RectF::xywh(309, 15, 320, 320)));  // picture
    CHECK(drawn(ui::RectF::xywh(406, 212, 5, 5)));     // trooper piece centred on (409, 215)
    CHECK(drawn(ui::RectF::xywh(453, 160, 31, 30)));   // camera centred on (469, 175)
    CHECK_EQ(canvas.clip_depth(), 0);
    CHECK_EQ(canvas.unbalanced_pops(), 0);
    CHECK(std::any_of(text.drawn.begin(), text.drawn.end(), [](const auto& t) { return t.text == "00:00"; }));
    // Small map: the window of 160 x 120 picture pixels around the camera, at (width - 238 + 67, 15).
    f10(b.hud, w);
    ui::RecordingCanvas small;
    b.hud.draw(small, text);
    const auto q = small.quads();
    CHECK(std::any_of(q.begin(), q.end(), [](const ui::DrawCall& c) {
        return c.dst == ui::RectF::xywh(469, 15, 160, 120) && c.uv.x0 == 48.0f / 256 && c.uv.y0 == 68.0f / 256;
    }));
    // A cinematic hides the map and F10 does nothing then.
    b.hud.set_letterbox(true);
    b.hud.update(w.list, w.status);
    f10(b.hud, w);
    CHECK(b.hud.tactical_map().view() == ingame::MapView::Small);
    CHECK(!b.hud.over_hud(500, 50));
}

}  // namespace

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

}  // namespace restta
