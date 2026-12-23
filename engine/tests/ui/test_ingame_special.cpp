// Tests für die Ergänzungen von w8-hud an ui/ingame/hud.h: Sonderbefehle (call retrieval, Truck, Ext COM), HudState
// wie +0x3060, zusammengesetzter Zieltext, Munitionsbalken, Markierung der aktiven Waffe und Leer-Symbol in UnitInfo;
// mit RESTTA_DATA Bau aus hud/hud.b2d und common/common.b2d und Belege gegen die Exe.
#include "test.h"

#include "exe_image.h"

#include "assets/b2d.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "input/bindings.h"
#include "input/input_frame.h"
#include "input_feed.h"
#include "mission/commands.h"
#include "mission/script.h"
#include "ui/canvas.h"
#include "ui/ingame/hud.h"
#include "ui/ingame/hud_table.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace restta {
namespace {

namespace units = game::units;
namespace ingame = ui::ingame;

// Erfundene B2D-Datei: die vier Pflichtrahmen, command_11 bis command_15, weapon_1/2 und Box 1000 in UnitInfo, dazu
// commands_std (Box 10 bis 12), commands_unique (Box 12), ammo_bar, white32 (Lage und Größen wie hud.b2d).
constexpr std::string_view kSpecialB2d =
    "; Blue Tongue 2D file\r\n"
    "[T0]\r\nF=\".\\a.ppm\"\r\nUId=1\r\n"
    "[F0]\r\nD=\"StrikeTeam\" 321 138\r\n"
    "B0=\"bg\" 1 0 32 0 185 138 0 0 0.0 0.0 0.5 0.5\r\n"
    "PB0=\"slot_1\" \"my_button\" 0 54 12 32 32\r\n"
    "PB1=\"slot_2\" \"my_button\" 0 97 12 32 32\r\n"
    "PB2=\"f\" \"my_button\" 0 1 112 31 22\r\n"
    "[F1]\r\nD=\"Command\" 89 332\r\n"
    "B0=\"bg\" 1 0 0 76 89 256 0 0 0.0 0.0 0.5 1.0\r\n"
    "PB0=\"command_1\" \"my_button\" 0 12 80 32 32\r\n"
    "PB1=\"command_11\" \"my_button\" 0 12 45 32 32\r\n"
    "PB2=\"command_12\" \"my_button\" 0 47 45 32 32\r\n"
    "PB3=\"command_13\" \"my_button\" 0 12 9 32 32\r\n"
    "PB4=\"command_14\" \"my_button\" 0 12 259 32 32\r\n"
    "PB5=\"command_15\" \"my_button\" 0 47 259 32 32\r\n"
    "[F2]\r\nD=\"UnitInfo\" 155 156\r\n"
    "B0=\"ammo\" -1 1000 42 47 40 6 0 0 0.0 0.0 0.0 0.0\r\n"
    "B1=\"bg\" 1 0 5 12 150 144 0 0 0.0 0.0 0.5 0.5\r\n"
    "PB0=\"weapon_1\" \"my_button\" 0 43 13 32 32\r\n"
    "PB1=\"weapon_2\" \"my_button\" 0 78 13 32 32\r\n"
    "[F3]\r\nD=\"formation_panel\" 61 123\r\n"
    "PB0=\"form_1\" \"my_button\" 0 8 30 20 20\r\n"
    "PB1=\"form_2\" \"my_button\" 0 30 26 20 20\r\n"
    "PB2=\"form_3\" \"my_button\" 0 8 52 20 20\r\n"
    "[F4]\r\nD=\"my_button\" 32 96\r\n"
    "B0=\"n\" 1 100 0 0 32 32 0 0 0.5 0.2 0.125 0.125\r\n"
    "B1=\"p\" 1 101 0 32 32 32 0 0 0.5 0.2 0.125 0.125\r\n"
    "B2=\"h\" 1 102 0 64 32 32 0 0 0.5 0.2 0.125 0.125\r\n"
    "[F5]\r\nD=\"white32\" 32 32\r\nB0=\"w\" 1 0 0 0 32 32 0 0 0.0 0.0 1.0 1.0\r\n"
    "[F6]\r\nD=\"commands_std\" 409 70\r\n"
    "B0=\"move\" 1 0 1 3 32 32 0 0 0.0 0.0 1.0 1.0\r\n"
    "B1=\"bounce\" 1 10 1 36 32 32 0 0 0.10 0.0 0.1 0.1\r\n"
    "B2=\"bug\" 1 11 34 36 32 32 0 0 0.20 0.0 0.1 0.1\r\n"
    "B3=\"truck\" 1 12 67 36 32 32 0 0 0.30 0.0 0.1 0.1\r\n"
    "[F7]\r\nD=\"commands_unique\" 305 68\r\n"
    "B0=\"Heal\" 1 0 1 1 32 32 0 0 0.0 0.5 0.1 0.1\r\n"
    "B1=\"CallRetrieval\" 1 12 137 36 32 32 0 0 0.45 0.55 0.1 0.1\r\n"
    "[F8]\r\nD=\"GreyOutFrame\" 32 32\r\nB0=\"g\" 1 0 0 0 32 32 0 0 0.6 0.6 0.125 0.125\r\n"
    "[F9]\r\nD=\"ammo_bar\" 40 6\r\nB0=\"ab\" 1 0 0 0 40 6 6 149 0.25 0.5 0.2 0.025\r\n";

// Erfundene common.b2d mit MiscIcons (Box 4 = Leer-Symbol, wie MISC_NO_AMMO).
constexpr std::string_view kSpecialCommon =
    "; Blue Tongue 2D file\r\n"
    "[T0]\r\nF=\"a.ppm\"\r\nUId=3\r\n"
    "[F0]\r\nD=\"MiscIcons\" 302 64\r\n"
    "B0=\"skull\" 3 3 102 0 32 32 0 0 0.3 0.0 0.1 0.5\r\n"
    "B1=\"noammo\" 3 4 136 0 32 32 0 0 0.6 0.0 0.1 0.5\r\n"
    "[F1]\r\nD=\"RankIcons\" 32 32\r\nB0=\"r0\" 3 0 0 0 16 16 0 0 0.9 0.9 0.01 0.01\r\n"
    "[F2]\r\nD=\"TalkingHeadIcons\" 64 64\r\nB0=\"t0\" 3 0 0 0 64 64 0 0 0.8 0.8 0.01 0.01\r\n";

constexpr ui::TextureId kTex = 9;
constexpr int kW = 640, kH = 480;

ui::TextureLookup test_textures() {
    return [](std::string_view) { return kTex; };
}

using Feed = test_ui::InputFeed;

// Leutnant in Platz 0 (UnitLeader), ein Soldat in Platz 1; Quelle der Sonderbefehle mit Schaltern wie in
// app/mission_systems.cpp (call retrieval nur am Leutnant).
struct World {
    units::UnitList list;
    game::EventQueue events;
    mission::DirectCommandSink sink{list, &events};
    units::UnitId leader = 0, trooper = 0;
    mission::MissionStatus status;
    bool retrieval = false;
    bool truck = false;
    bool ext = false;
    uint32_t extra = 0;  // weitere Sonderbefehle (Bits wie special_bit)

    World() {
        units::Unit u;
        u.kind = units::UnitKind::Soldier;
        u.side = units::Side::Human;
        u.flags = units::UnitStrikeTeam | units::UnitLeader;
        u.platoon_slot = 0;
        leader = list.add(u);
        u.flags = units::UnitStrikeTeam;
        u.platoon_slot = 1;
        trooper = list.add(u);
        status.level = "TEST";
    }
    ingame::HudContext ctx() { return ingame::HudContext{list, sink, events}; }
    ingame::SpecialCommandSource source() {
        return [this](const units::Unit& u) -> uint32_t {
            uint32_t bits = 0;
            if (retrieval && u.has(units::UnitLeader))
                bits |= ingame::special_bit(ingame::SpecialCommand::CallRetrieval);
            if (truck) bits |= ingame::special_bit(ingame::SpecialCommand::Truck);
            if (ext)
                bits |= ingame::special_bit(ingame::SpecialCommand::Bounce) |
                        ingame::special_bit(ingame::SpecialCommand::BugPickup);
            return bits | extra;
        };
    }
    int count(game::EventKind k) const {
        int n = 0;
        for (const game::GameEvent& e : events.events()) n += e.kind == k ? 1 : 0;
        return n;
    }
    std::vector<game::GameEvent> all(game::EventKind k) const {
        std::vector<game::GameEvent> out;
        for (const game::GameEvent& e : events.events())
            if (e.kind == k) out.push_back(e);
        return out;
    }
};

struct Built {
    assets::B2dDocument doc, common;
    ingame::Hud hud;
    Built() {
        auto d = assets::parse_b2d(kSpecialB2d);
        REQUIRE(d.ok());
        doc = d.take();
        doc.path = "hud/hud.b2d";
        auto c = assets::parse_b2d(kSpecialCommon);
        REQUIRE(c.ok());
        common = c.take();
        common.path = "common/common.b2d";
        REQUIRE(hud.build({doc, nullptr, &common}, test_textures(), kW, kH));
    }
};

void click_button(ingame::Hud& hud, World& w, int id) {
    const ui::Button* b = hud.button(id);
    REQUIRE(b != nullptr);
    const ui::RectF r = b->screen_rect();
    Feed f;
    // Fläche des HUD (sonst begrenzt der Abtaster den Zeiger auf seine Vorgabe 640 x 480).
    f.sampler.set_view(hud.width(), hud.height());
    f.sampler.set_cursor_area(input::Rect{0, 0, hud.width(), hud.height()});
    f.move(static_cast<int>((r.x0 + r.x1) / 2), static_cast<int>((r.y0 + r.y1) / 2));
    f.press(platform::MouseLeft);
    ingame::HudContext ctx = w.ctx();
    hud.tick_input(f.frame(), ctx);
    f.release(platform::MouseLeft);
    hud.tick_input(f.frame(), ctx);
}

// Aktion mit ihren beiden Werten (ActionEvent::a und ::b).
struct HudAct {
    input::Action action{};
    int a = 0;
    int b = 0;
};

bool act(ingame::Hud& hud, World& w, const HudAct& step) {
    input::ActionEvent e;
    e.action = step.action;
    e.a = step.a;
    e.b = step.b;
    ingame::HudContext ctx = w.ctx();
    return hud.on_action(e, ctx);
}

bool usable(const ingame::Hud& hud, int id) {
    const ui::Button* b = hud.button(id);
    if (!b || !b->enabled) return false;
    for (const ui::Widget* p = b; p; p = p->parent())
        if (!p->visible()) return false;
    return true;
}

bool has_line(const std::vector<std::string>& lines, std::string_view s) {
    return std::any_of(lines.begin(), lines.end(),
                       [&](const std::string& l) { return l.find(s) != std::string::npos; });
}

// TextRenderer-Attrappe ohne Ausgabe.
class NoText final : public ui::TextRenderer {
public:
    int width(ui::FontId, std::string_view) const override { return 0; }
    int line_height(ui::FontId) const override { return 0; }
    std::vector<std::string_view> wrap(ui::FontId, std::string_view t, float) const override { return {t}; }
    float draw(ui::Canvas&, std::string_view, float, float, const ui::TextStyle&) const override { return 0; }
    float draw_block(ui::Canvas&, std::string_view, const ui::RectF&, const ui::TextStyle&) const override { return 0; }
};

// Erstes Viereck mit Farbe colour, dessen uv bei (u0, v0) beginnt.
const ui::DrawCall* find_quad(const std::vector<ui::DrawCall>& quads, float u0, float v0, ui::Argb colour) {
    for (const ui::DrawCall& q : quads)
        if (q.colour == colour && std::abs(q.uv.x0 - u0) < 1e-4f && std::abs(q.uv.y0 - v0) < 1e-4f) return &q;
    return nullptr;
}

}  // namespace

TEST("ui: ingame HUD Sonderbefehl call retrieval am Leutnant") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    Built b;
    World w;
    w.retrieval = true;
    b.hud.set_special_commands(w.source());
    w.list.select(w.leader);
    b.hud.update(w.list, w.status);
    CHECK_EQ(b.hud.current_unit(), w.leader);
    CHECK_EQ(b.hud.special_commands(), ingame::special_bit(ingame::SpecialCommand::CallRetrieval));
    // Erster Sonderbefehl in command_14 (panel_slot_buttons_update_4ab6f0), sichtbar und frei.
    CHECK_EQ(b.hud.special_button(ingame::SpecialCommand::CallRetrieval), ingame::kSpecialButtonFirst);
    CHECK_EQ(b.hud.button(ingame::kSpecialButtonFirst)->control_name(), std::string("command_14"));
    CHECK(usable(b.hud, ingame::kSpecialButtonFirst));
    CHECK(!usable(b.hud, ingame::kSpecialButtonFirst + 1));  // command_15 leer
    // Bild: commands_unique Box 12 auf command_14.
    {
        ui::RecordingCanvas canvas;
        const NoText text;
        b.hud.draw(canvas, text);
        const std::vector<ui::DrawCall> quads = canvas.quads();  // Kopie halten, icon zeigt hinein
        const ui::DrawCall* icon = find_quad(quads, 0.45f, 0.55f, 0xffffffffu);
        REQUIRE(icon != nullptr);
        const ui::RectF br = b.hud.button(ingame::kSpecialButtonFirst)->screen_rect();
        CHECK_NEAR(icon->dst.x0, br.x0, 1e-4);
        CHECK_NEAR(icon->dst.y0, br.y0, 1e-4);
        CHECK_NEAR(icon->dst.width(), 32.0, 1e-4);
    }
    // Klick: genau ein RetrievalCalled mit dem Leutnant, kein SpecialCommand.
    click_button(b.hud, w, ingame::kSpecialButtonFirst);
    const auto called = w.all(game::EventKind::RetrievalCalled);
    REQUIRE(called.size() == 1);
    CHECK_EQ(called[0].unit, w.leader);
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 0);
    const auto hc = w.all(game::EventKind::HudCommand);
    REQUIRE(hc.size() == 1);
    CHECK_EQ(hc[0].a, 13);
    CHECK(b.hud.pending() == ingame::PendingCommand::None);
    // Debug "hud": Name und Knopf als Klickziel.
    const auto lines = b.hud.debug_lines();
    CHECK(has_line(lines, "sonderbefehle: call_retrieval"));
    CHECK(has_line(lines, "sonderbefehl: call_retrieval knopf command_14 frei"));
    b.hud.register_debug(reg);
    const debug::Handler* h = reg.find("hud");
    REQUIRE(h != nullptr);
    debug::Output out;
    CHECK((*h)(debug::Args{}, out).kind() == debug::Outcome::Kind::Done);
    CHECK(has_line(out.lines(), "sonderbefehl: call_retrieval knopf command_14 frei"));
}

TEST("ui: ingame HUD ohne Bit oder ohne Quelle kein Sonderbefehl") {
    Built b;
    World w;
    w.list.select(w.leader);
    // Ohne Quelle: keine Sonderbefehle.
    b.hud.update(w.list, w.status);
    CHECK_EQ(b.hud.special_commands(), 0u);
    CHECK(!usable(b.hud, ingame::kSpecialButtonFirst));
    CHECK(has_line(b.hud.debug_lines(), "sonderbefehle: -"));
    CHECK(!has_line(b.hud.debug_lines(), "sonderbefehl: "));
    const NoText text;
    {
        ui::RecordingCanvas canvas;
        b.hud.draw(canvas, text);
        CHECK(find_quad(canvas.quads(), 0.45f, 0.55f, 0xffffffffu) == nullptr);
    }
    // Quelle ohne Bit (Ruf nicht frei): kein freier Knopf, Klick und Strg+R tun nichts.
    b.hud.set_special_commands(w.source());
    b.hud.update(w.list, w.status);
    CHECK_EQ(b.hud.special_commands(), 0u);
    CHECK_EQ(b.hud.special_button(ingame::SpecialCommand::CallRetrieval), -1);
    CHECK(!usable(b.hud, ingame::kSpecialButtonFirst));
    click_button(b.hud, w, ingame::kSpecialButtonFirst);
    CHECK(act(b.hud, w, {input::Action::HudCommand, 0, ingame::kSpecialCallRetrieval}));
    CHECK(act(b.hud, w, {input::Action::HudCommand, 1, 13}));
    CHECK_EQ(w.count(game::EventKind::RetrievalCalled), 0);
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 0);
    // ORIGINAL: Am Leutnant steht das Bild trotzdem gesperrt in command_14 (Referenzbild 3175-d3d-off-95s.png).
    CHECK(has_line(b.hud.debug_lines(), "sonderbefehl: call_retrieval knopf command_14 gesperrt (nicht frei)"));
    {
        ui::RecordingCanvas canvas;
        b.hud.draw(canvas, text);
        CHECK(find_quad(canvas.quads(), 0.45f, 0.55f, 0xffffffffu) == nullptr);  // nicht in voller Farbe
        bool dimmed = false;
        for (const ui::DrawCall& q : canvas.quads())
            dimmed = dimmed || (std::abs(q.uv.x0 - 0.45f) < 1e-4f && std::abs(q.uv.y0 - 0.55f) < 1e-4f &&
                                q.colour == ui::dimmed_colour(0xffffffffu));
        CHECK(dimmed);
    }
    // Bit frei, aber ein Soldat statt des Leutnants gewählt: ebenso nichts.
    w.retrieval = true;
    w.list.clear_selection();
    w.list.select(w.trooper);
    b.hud.update(w.list, w.status);
    CHECK_EQ(b.hud.special_commands(), 0u);
    CHECK(!usable(b.hud, ingame::kSpecialButtonFirst));
    // Gesperrt über hud_enabled (Bit 13 gibt command_14 frei, wie die übrigen Befehlsbits).
    w.list.clear_selection();
    w.list.select(w.leader);
    w.status.hud_enabled = ingame::command_bit(0) | ingame::kHudSelection;
    b.hud.update(w.list, w.status);
    CHECK(!usable(b.hud, ingame::kSpecialButtonFirst));
    CHECK(has_line(b.hud.debug_lines(), "sonderbefehl: call_retrieval knopf command_14 gesperrt"));
    click_button(b.hud, w, ingame::kSpecialButtonFirst);
    CHECK_EQ(w.count(game::EventKind::RetrievalCalled), 0);
}

TEST("ui: ingame HUD Strg+R ruft die Rückholung wie 0x727 mit a = 0") {
    Built b;
    World w;
    w.retrieval = true;
    b.hud.set_special_commands(w.source());
    w.list.select(w.leader);
    b.hud.update(w.list, w.status);
    // Ein anderer Index (0 "heal") hat keinen Knopf.
    CHECK(act(b.hud, w, {input::Action::HudCommand, 0, 0}));
    CHECK_EQ(w.count(game::EventKind::RetrievalCalled), 0);
    CHECK(act(b.hud, w, {input::Action::HudCommand, 0, ingame::kSpecialCallRetrieval}));
    const auto called = w.all(game::EventKind::RetrievalCalled);
    REQUIRE(called.size() == 1);
    CHECK_EQ(called[0].unit, w.leader);
    // Taste mit a = 1 und b = 13 drückt command_14 wie ein Befehlsknopf.
    CHECK(act(b.hud, w, {input::Action::HudCommand, 1, 13}));
    CHECK_EQ(w.count(game::EventKind::RetrievalCalled), 2);
}

TEST("ui: ingame HUD Truck schaltet an und aus") {
    Built b;
    World w;
    w.truck = true;
    b.hud.set_special_commands(w.source());
    w.list.select(w.trooper);
    b.hud.update(w.list, w.status);
    const int truck = ingame::kCommandButtonFirst + static_cast<int>(ingame::StdCommand::TruckControl);
    CHECK_EQ(b.hud.special_button(ingame::SpecialCommand::Truck), truck);
    CHECK_EQ(b.hud.button(truck)->control_name(), std::string("command_13"));
    CHECK(usable(b.hud, truck));
    CHECK(!b.hud.truck_on());
    click_button(b.hud, w, truck);
    b.hud.update(w.list, w.status);
    CHECK(b.hud.truck_on());
    click_button(b.hud, w, truck);
    const auto sc = w.all(game::EventKind::SpecialCommand);
    REQUIRE(sc.size() == 2);
    CHECK_EQ(sc[0].a, static_cast<int32_t>(ingame::SpecialCommand::Truck));
    CHECK_EQ(sc[0].b, 1);
    CHECK_EQ(sc[0].unit, w.trooper);
    CHECK_EQ(sc[1].a, static_cast<int32_t>(ingame::SpecialCommand::Truck));
    CHECK_EQ(sc[1].b, 0);
    CHECK_EQ(w.count(game::EventKind::RetrievalCalled), 0);
    // ORIGINAL: owner_set_mode_f70_4ade10(1) setzt den Truck beim Eintritt in den Modus auf "steht".
    click_button(b.hud, w, truck);
    CHECK(b.hud.truck_on());
    w.truck = false;
    b.hud.update(w.list, w.status);
    CHECK(!usable(b.hud, truck));
    w.truck = true;
    b.hud.update(w.list, w.status);
    CHECK(!b.hud.truck_on());
    // Ohne Bit bleibt command_13 gesperrt (unit_command_mask kennt Bit 12 nicht).
    World w2;
    Built b2;
    w2.list.select(w2.trooper);
    b2.hud.set_special_commands(w2.source());
    b2.hud.update(w2.list, w2.status);
    CHECK(!usable(b2.hud, truck));
}

TEST("ui: ingame HUD Ext COM1 und 2 schicken SpecialCommand") {
    Built b;
    World w;
    w.ext = true;
    b.hud.set_special_commands(w.source());
    w.list.select(w.trooper);
    b.hud.update(w.list, w.status);
    click_button(b.hud, w, ingame::kCommandButtonFirst + static_cast<int>(ingame::StdCommand::Bounce));
    click_button(b.hud, w, ingame::kCommandButtonFirst + static_cast<int>(ingame::StdCommand::BugRetrieval));
    const auto sc = w.all(game::EventKind::SpecialCommand);
    REQUIRE(sc.size() == 2);
    CHECK_EQ(sc[0].a, static_cast<int32_t>(ingame::SpecialCommand::Bounce));
    CHECK_EQ(sc[0].b, 1);
    CHECK_EQ(sc[1].a, static_cast<int32_t>(ingame::SpecialCommand::BugPickup));
    CHECK_EQ(sc[1].b, 1);
    CHECK(has_line(b.hud.debug_lines(), "sonderbefehle: bounce|bug_pickup"));
    CHECK(has_line(b.hud.debug_lines(), "sonderbefehl: bounce knopf command_11 frei"));
}

TEST("ui: ingame HUD HudState bei Formation 3 und gespeicherter Gruppe 2") {
    Built b;
    World w;
    w.list.select(w.leader);
    b.hud.update(w.list, w.status);
    CHECK(act(b.hud, w, {input::Action::HudSlot, 2}));   // F3: 0x731(2), L_4a8030
    CHECK(act(b.hud, w, {input::Action::SquadAlt, 2}));  // Alt+2: "Group 2 stored", L_4a7a91
    CHECK(act(b.hud, w, {input::Action::SquadAlt, 0}));  // n = 0 setzt kein Bit (nur 1..9)
    const auto hs = w.all(game::EventKind::HudState);
    REQUIRE(hs.size() == 2);
    CHECK_EQ(hs[0].a, 0x4);    // Formation 3: 1 << (3 - 1)
    CHECK_EQ(hs[1].a, 0x200);  // Gruppe 2: 1 << (2 + 7)
    CHECK_EQ(b.hud.hud_state(), 0x204u);
    CHECK(has_line(b.hud.debug_lines(), "hudstate: 0x00000204"));
    // Jeder Druck meldet seine Bits erneut (das Skript nimmt sie mit owner_flags3060_take_4ae310).
    CHECK(act(b.hud, w, {input::Action::HudSlot, 2}));
    REQUIRE(w.all(game::EventKind::HudState).size() == 3);
    CHECK_EQ(w.all(game::EventKind::HudState)[2].a, 0x4);
}

TEST("ui: ingame HUD Knopf form_3 meldet HudState") {
    Built b;
    World w;
    w.list.select(w.leader);
    b.hud.update(w.list, w.status);
    // Leiste zu: form_3 versteckt, ein Klick tut nichts.
    click_button(b.hud, w, ingame::kFormButtonFirst + 2);
    CHECK_EQ(w.count(game::EventKind::HudState), 0);
    // Knopf f öffnet die Leiste (L_4a816d), form_3 setzt Bit 2 (L_4a882b "Form%d pressed").
    click_button(b.hud, w, ingame::kFormationIconButton);
    b.hud.update(w.list, w.status);
    CHECK(b.hud.formation_panel_shown());
    click_button(b.hud, w, ingame::kFormButtonFirst + 2);
    const auto hs = w.all(game::EventKind::HudState);
    REQUIRE(hs.size() == 1);
    CHECK_EQ(hs[0].a, 0x4);
    CHECK_EQ(b.hud.formation(), 2);
}

TEST("ui: ingame HUD zusammengesetzter Zieltext verdrängt die Zeile") {
    Built b;
    World w;
    b.hud.set_locale([](int line) { return line == 0x292 ? std::string("Zeile") : std::string(); });
    w.status.objective_line = 0x292;
    b.hud.update(w.list, w.status);
    CHECK_EQ(b.hud.objective_text(), std::string("Zeile"));
    for (int i = 0; i < ingame::Hud::kObjectiveBlinkTicks + 1; ++i) b.hud.update(w.list, w.status);
    CHECK(!has_line(b.hud.debug_lines(), " blinkt"));
    // Text des Skripts (C1M2: 0x292, Zahl, 0x293) geht vor und blinkt neu.
    w.status.objective_text = "Ziel 4 Rest";
    b.hud.update(w.list, w.status);
    CHECK_EQ(b.hud.objective_text(), std::string("Ziel 4 Rest"));
    CHECK(has_line(b.hud.debug_lines(), " blinkt"));
    CHECK(has_line(b.hud.debug_lines(), "zieltext_quelle: text"));
    // Neue Zahl: neuer Text, wieder blinkend.
    for (int i = 0; i < ingame::Hud::kObjectiveBlinkTicks + 1; ++i) b.hud.update(w.list, w.status);
    w.status.objective_text = "Ziel 3 Rest";
    b.hud.update(w.list, w.status);
    CHECK_EQ(b.hud.objective_text(), std::string("Ziel 3 Rest"));
    CHECK(has_line(b.hud.debug_lines(), " blinkt"));
    // show_objective löscht den Text: die Zeile gilt wieder.
    w.status.objective_text.clear();
    b.hud.update(w.list, w.status);
    CHECK_EQ(b.hud.objective_text(), std::string("Zeile"));
    CHECK(has_line(b.hud.debug_lines(), "zieltext_quelle: zeile"));
}

namespace {

// Teil des Munitions-TEST: Balken, Markierung der aktiven Waffe und Leer-Symbol im Bild.
void check_ammo_drawing(const ingame::Hud& hud, const NoText& text) {
    ui::RecordingCanvas canvas;
    hud.draw(canvas, text);
    const auto quads = canvas.quads();
    // Balken: Mitte von Box 1000 (42 + 20, 47 + 3) minus halbe Bildgröße, Breite 40 · 0,25, u gekürzt.
    const ui::DrawCall* bar = find_quad(quads, 0.25f, 0.5f, 0xffffffffu);
    REQUIRE(bar != nullptr);
    CHECK_NEAR(bar->dst.x0, 42.0, 1e-4);
    CHECK_NEAR(bar->dst.y0, 47.0, 1e-4);
    CHECK_NEAR(bar->dst.width(), 10.0, 1e-4);
    CHECK_NEAR(bar->dst.height(), 6.0, 1e-4);
    CHECK_NEAR(bar->uv.width(), 0.05, 1e-5);
    CHECK_NEAR(bar->uv.y1, 0.525, 1e-5);
    // Aktive Waffe: white32 in 0xffffa800 eine Einheit links oben vor weapon_1, 32 x 32.
    const ui::RectF w1 = hud.button(ingame::kWeaponButtonFirst)->screen_rect();
    const ui::DrawCall* mark = find_quad(quads, 0.0f, 0.0f, ingame::kActiveWeaponColour);
    REQUIRE(mark != nullptr);
    CHECK_NEAR(mark->dst.x0, w1.x0 - 1.0f, 1e-4);
    CHECK_NEAR(mark->dst.y0, w1.y0 - 1.0f, 1e-4);
    CHECK_NEAR(mark->dst.width(), 32.0, 1e-4);
    // Leer-Symbol (MiscIcons Box 4) auf weapon_2, nicht auf weapon_1.
    const ui::RectF w2 = hud.button(ingame::kWeaponButtonFirst + 1)->screen_rect();
    int empties = 0;
    for (const ui::DrawCall& q : quads)
        if (std::abs(q.uv.x0 - 0.6f) < 1e-4f && std::abs(q.uv.y0 - 0.0f) < 1e-4f) {
            ++empties;
            CHECK_NEAR(q.dst.x0, w2.x0, 1e-4);
            CHECK_NEAR(q.dst.y0, w2.y0, 1e-4);
        }
    CHECK_EQ(empties, 1);
}

// Teil des Munitions-TEST: unbegrenzte, leere und fehlende Waffe.
void check_unlimited_ammo(Built& b, World& w, units::Unit& u, const NoText& text) {
    // Unbegrenzte Munition: voller Balken, kein Leer-Symbol; leere erste Waffe ohne Balken.
    u.weapons[0].ammo = -1;
    u.weapons[1].type = units::kNoType;
    b.hud.update(w.list, w.status);
    CHECK_NEAR(b.hud.ammo_fraction(), 1.0, 1e-6);
    CHECK(!b.hud.weapon_empty(1));
    u.weapons[0].ammo = 0;
    b.hud.update(w.list, w.status);
    CHECK_NEAR(b.hud.ammo_fraction(), 0.0, 1e-6);
    CHECK(b.hud.weapon_empty(0));
    ui::RecordingCanvas canvas2;
    b.hud.draw(canvas2, text);
    CHECK(find_quad(canvas2.quads(), 0.25f, 0.5f, 0xffffffffu) == nullptr);
    // Ohne Waffe weder Balken noch Markierung.
    u.weapons[0].type = units::kNoType;
    b.hud.update(w.list, w.status);
    CHECK_EQ(b.hud.active_weapon(), -1);
    CHECK(has_line(b.hud.debug_lines(), "munition: -"));
}

}  // namespace

TEST("ui: ingame HUD Munitionsbalken, aktive Waffe und Leer-Symbol") {
    Built b;
    World w;
    units::Unit* u = w.list.find(w.leader);
    u->weapons[0].type = 150;
    u->weapons[0].ammo = u->weapons[0].max_ammo = 40;  // wie WeaponSystem::equip
    u->weapons[1].type = 151;
    u->weapons[1].ammo = u->weapons[1].max_ammo = 10;
    w.list.select(w.leader);
    b.hud.update(w.list, w.status);
    CHECK_NEAR(b.hud.ammo_fraction(), 1.0, 1e-6);
    CHECK_EQ(b.hud.active_weapon(), 0);
    CHECK(!b.hud.weapon_empty(0));
    CHECK(!b.hud.weapon_empty(1));
    u->weapons[0].ammo = 10;
    u->weapons[1].ammo = 0;
    b.hud.update(w.list, w.status);
    CHECK_NEAR(b.hud.ammo_fraction(), 0.25, 1e-6);
    CHECK(!b.hud.weapon_empty(0));
    CHECK(b.hud.weapon_empty(1));
    CHECK(has_line(b.hud.debug_lines(), "munition: anteil 0.250 aktiv 1"));
    CHECK(has_line(b.hud.debug_lines(), "munition_2: 0/10 leer"));

    const NoText text;
    check_ammo_drawing(b.hud, text);

    // Waffe 2 in der Hand (Unit::active_weapon): Balken und Markierung folgen; ein leerer Platz zählt nicht.
    u->weapons[1].ammo = 5;
    u->active_weapon = 1;
    b.hud.update(w.list, w.status);
    CHECK_EQ(b.hud.active_weapon(), 1);
    CHECK_NEAR(b.hud.ammo_fraction(), 0.5, 1e-6);
    CHECK(has_line(b.hud.debug_lines(), "munition: anteil 0.500 aktiv 2"));
    u->active_weapon = 3;
    b.hud.update(w.list, w.status);
    CHECK_EQ(b.hud.active_weapon(), 0);
    u->active_weapon = 0;

    check_unlimited_ammo(b, w, *u, text);
}

TEST("ui: ingame HUD Sonderbefehle aus der Installation (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    // Bilder: CallRetrieval ist Box 12 in commands_unique, MISC_NO_AMMO Box 4 in MiscIcons, Box 1000 in UnitInfo 40 x 6
    // wie das Bild in ammo_bar.
    auto doc = assets::load_b2d(fs, ingame::kHudB2dPath);
    REQUIRE(doc.ok());
    const assets::B2dFrame* unique = doc->find_frame("commands_unique");
    REQUIRE(unique != nullptr);
    bool call = false;
    for (const assets::B2dBitmap& bm : unique->bitmaps)
        if (bm.id == ingame::kSpecialCallRetrieval) call = bm.name == "CallRetrieval";
    CHECK(call);
    const assets::B2dFrame* info = doc->find_frame("UnitInfo");
    REQUIRE(info != nullptr);
    bool box1000 = false;
    for (const assets::B2dBitmap& bm : info->bitmaps)
        if (bm.id == ingame::kAmmoBarBox) box1000 = bm.w == 40 && bm.h == 6;
    CHECK(box1000);
    const assets::B2dFrame* ammo = doc->find_frame("ammo_bar");
    REQUIRE(ammo != nullptr);
    REQUIRE(!ammo->bitmaps.empty());
    CHECK_EQ(ammo->bitmaps.front().w, 40);
    auto common = assets::load_b2d(fs, ingame::kCommonB2dPath);
    REQUIRE(common.ok());
    const assets::B2dFrame* misc = common->find_frame(ingame::kMiscIconsFrame);
    REQUIRE(misc != nullptr);
    bool no_ammo = false;
    for (const assets::B2dBitmap& bm : misc->bitmaps)
        if (bm.id == ingame::kNoAmmoIcon) no_ammo = bm.name == "MISC_NO_AMMO";
    CHECK(no_ammo);

    // Bau aus der Installation: call retrieval am Leutnant liegt auf command_14 und ist frei.
    ingame::Hud hud;
    REQUIRE(hud.load(fs, test_textures(), 1040, 827).ok());
    World w;
    w.retrieval = true;
    hud.set_special_commands(w.source());
    units::Unit* u = w.list.find(w.leader);
    u->weapons[0].type = 150;
    u->weapons[0].ammo = 20;
    w.list.select(w.leader);
    hud.update(w.list, w.status);
    CHECK_EQ(hud.special_button(ingame::SpecialCommand::CallRetrieval), ingame::kSpecialButtonFirst);
    CHECK(usable(hud, ingame::kSpecialButtonFirst));
    CHECK(has_line(hud.debug_lines(), "sonderbefehl: call_retrieval knopf command_14 frei"));
    click_button(hud, w, ingame::kSpecialButtonFirst);
    CHECK_EQ(w.count(game::EventKind::RetrievalCalled), 1);
}

TEST("ui: ingame HUD Belege der Sonderbefehle gegen die Exe (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    CHECK_EQ(exe.cstring(0x56d430), std::string(ingame::kMiscIconsFrame));
    // Logzeilen des Originals (mit Zeilenende), die das HUD gleich schreibt (command_buttons_update_4a98f0).
    CHECK_EQ(exe.cstring(0x56c96c), std::string("call retrieval\n"));
    CHECK_EQ(exe.cstring(0x56ca30), std::string("C1M4: move/stop the truck\n"));
    CHECK_EQ(exe.cstring(0x56caa0), std::string("Ext COM1 pressed: bounce\n"));
    // L_4aa6c7 (Fall 12 der Tabelle 0x4ab070): test ah, 1 (Schalter 0x100 in +0x28), push 0x56c96c, push 0x928.
    CHECK_EQ(exe.u32(0x4aa6c7) & 0xffffffu, 0x28458bu);
    CHECK_EQ(exe.u32(0x4aa6d0), 0x56c96cu);
    CHECK_EQ(exe.u32(0x4aa6df), 0x928u);
    // L_4a8880: mov eax, [ebp + 0x3060]; shl edx, cl; or; mov [ebp + 0x3060], eax. Gruppe: lea ecx, [edi + 7]
    // (0x4a7ac7).
    CHECK_EQ(exe.u32(0x4a8882), 0x3060u);
    CHECK_EQ(exe.u32(0x4a7ac7) & 0xffffffu, 0x074f8du);
    CHECK_EQ(exe.cstring(0x56c8b0), std::string("Group %d stored\n"));
}

TEST("ui: ingame HUD Sonderbefehle der Spieler: Taste wählt den Zeigermodus, der Klick gibt das Ziel") {
    const debug::Registry reg;
    Built b;
    World w;
    w.extra = ingame::special_bit(ingame::SpecialCommand::Heal) | ingame::special_bit(ingame::SpecialCommand::Cloak);
    b.hud.set_special_commands(w.source());
    w.list.select(w.leader);
    b.hud.update(w.list, w.status);
    // Index im Original: Heal 0 (Taste H), Cloak 10 (Taste J), Airstrike 13, Artillery 16.
    CHECK_EQ(ingame::original_special_index(ingame::SpecialCommand::Heal), 0);
    CHECK_EQ(ingame::original_special_index(ingame::SpecialCommand::Cloak), 10);
    CHECK_EQ(ingame::original_special_index(ingame::SpecialCommand::Airstrike), 13);
    CHECK_EQ(ingame::original_special_index(ingame::SpecialCommand::Artillery), 16);
    CHECK_EQ(ingame::original_special_index(ingame::SpecialCommand::CallRetrieval), 12);
    // Taste H: 0x727(0, 0) findet den Sonderbefehl 0, der Knopf liegt in command_14 (Index aufsteigend).
    CHECK_EQ(b.hud.special_button(ingame::SpecialCommand::Heal), ingame::kSpecialButtonFirst);
    CHECK(act(b.hud, w, {input::Action::HudCommand, 0, 0}));
    CHECK(b.hud.pending() == ingame::PendingCommand::Special);
    CHECK(b.hud.pending_special() == ingame::SpecialCommand::Heal);
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 0);  // noch kein Ziel
    {
        ingame::HudContext ctx = w.ctx();
        // Heal nimmt eine Einheit: ein Bodenpunkt allein passt nicht, der Modus bleibt.
        CHECK(!b.hud.give_special_target(units::kNoUnit, vec3{1, 2, 3}, ctx));
        CHECK(b.hud.pending() == ingame::PendingCommand::Special);
        CHECK(b.hud.give_special_target(w.trooper, std::nullopt, ctx));
    }
    CHECK(b.hud.pending() == ingame::PendingCommand::None);
    const auto healed = w.all(game::EventKind::SpecialCommand);
    REQUIRE(healed.size() == 1);
    CHECK_EQ(healed[0].a, static_cast<int32_t>(ingame::SpecialCommand::Heal));
    CHECK_EQ(healed[0].unit, w.leader);
    CHECK_EQ(healed[0].other, w.trooper);
    CHECK_EQ(healed[0].b, 1);
    // Abbrechen (Leertaste, Esc) verwirft den Modus ohne Ereignis.
    CHECK(act(b.hud, w, {input::Action::HudCommand, 0, 0}));
    CHECK(b.hud.pending() == ingame::PendingCommand::Special);
    CHECK(act(b.hud, w, {input::Action::CancelCommand, 0}));
    CHECK(b.hud.pending() == ingame::PendingCommand::None);
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 1);
    // Ein Befehl ohne Ziel (Cloak, Taste J: 0x727(0, 10)) wirkt sofort.
    CHECK(act(b.hud, w, {input::Action::HudCommand, 0, 10}));
    CHECK(b.hud.pending() == ingame::PendingCommand::None);
    const auto cloak = w.all(game::EventKind::SpecialCommand);
    REQUIRE(cloak.size() == 2);
    CHECK_EQ(cloak[1].a, static_cast<int32_t>(ingame::SpecialCommand::Cloak));
    // Ein Sonderbefehl, den die Einheit nicht hat (Repair, Taste H sendet auch 0x727(0, 1)): nichts.
    CHECK(act(b.hud, w, {input::Action::HudCommand, 0, 1}));
    CHECK(b.hud.pending() == ingame::PendingCommand::None);
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 2);
}

TEST("ui: ingame HUD Sonderbefehle mit Punkt oder Einheit als Ziel") {
    const debug::Registry reg;
    Built b;
    World w;
    w.extra =
        ingame::special_bit(ingame::SpecialCommand::LayMines) | ingame::special_bit(ingame::SpecialCommand::Airstrike);
    b.hud.set_special_commands(w.source());
    w.list.select(w.trooper);  // der Leutnant hätte zusätzlich den gesperrten Ruf in der Leiste
    b.hud.update(w.list, w.status);
    ingame::HudContext ctx = w.ctx();
    // LayMines (6) will einen Punkt der Karte: eine Einheit allein genügt nicht.
    CHECK(act(b.hud, w, {input::Action::HudCommand, 0, 6}));
    CHECK(b.hud.pending_special() == ingame::SpecialCommand::LayMines);
    CHECK(!b.hud.give_special_target(w.trooper, std::nullopt, ctx));
    CHECK(b.hud.give_special_target(w.trooper, vec3{10, 20, 1}, ctx));  // Punkt unter dem Zeiger
    auto events = w.all(game::EventKind::SpecialCommand);
    REQUIRE(events.size() == 1);
    CHECK_EQ(events[0].other, units::kNoUnit);
    CHECK_NEAR(events[0].pos.x, 10, 1e-6);
    // Airstrike (13): Einheit oder Punkt, die Einheit geht vor.
    CHECK(act(b.hud, w, {input::Action::HudCommand, 0, 13}));
    CHECK_EQ(b.hud.special_button(ingame::SpecialCommand::Airstrike), ingame::kSpecialButtonFirst + 1);
    CHECK(usable(b.hud, ingame::kSpecialButtonFirst + 1));
    CHECK(b.hud.pending() == ingame::PendingCommand::Special);
    CHECK(b.hud.give_special_target(w.trooper, vec3{10, 20, 1}, ctx));
    events = w.all(game::EventKind::SpecialCommand);
    REQUIRE(events.size() == 2);
    CHECK_EQ(events[1].other, w.trooper);
    CHECK(act(b.hud, w, {input::Action::HudCommand, 0, 13}));
    CHECK(b.hud.give_special_target(units::kNoUnit, vec3{30, 40, 2}, ctx));
    events = w.all(game::EventKind::SpecialCommand);
    REQUIRE(events.size() == 3);
    CHECK_EQ(events[2].other, units::kNoUnit);
    CHECK_NEAR(events[2].pos.y, 40, 1e-6);
    // Ohne Modus nimmt die Funktion nichts an.
    CHECK(!b.hud.give_special_target(w.trooper, vec3{1, 1, 1}, ctx));
}

TEST("ui: ingame HUD Luftschlag ohne Vorrat steht gesperrt in der Leiste") {
    const debug::Registry reg;
    Built b;
    World w;
    const uint32_t strike = ingame::special_bit(ingame::SpecialCommand::Airstrike);
    b.hud.set_special_commands(w.source());
    b.hud.set_locked_special_commands([&](const units::Unit& u) { return u.id == w.trooper ? strike : 0u; });
    w.list.select(w.trooper);
    b.hud.update(w.list, w.status);
    CHECK(has_line(b.hud.debug_lines(), "sonderbefehl: airstrike knopf command_14 gesperrt"));
    CHECK(!usable(b.hud, ingame::kSpecialButtonFirst));
    CHECK(act(b.hud, w, {input::Action::HudCommand, 0, 13}));
    CHECK(b.hud.pending() == ingame::PendingCommand::None);
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 0);
    // Mit Vorrat gibt die Quelle das Bit, der Knopf ist frei.
    w.extra = strike;
    b.hud.update(w.list, w.status);
    CHECK(usable(b.hud, ingame::kSpecialButtonFirst));
}

TEST("ui: ingame HUD Medevac takes the fallen, without a boat the press answers at once") {
    const debug::Registry reg;
    Built b;
    World w;
    w.extra = ingame::special_bit(ingame::SpecialCommand::Medevac);
    b.hud.set_special_commands(w.source());
    uint32_t spent = 0;
    b.hud.set_spent_special_commands([&](const units::Unit&) { return spent; });
    w.list.select(w.trooper);
    b.hud.update(w.list, w.status);
    ingame::HudContext ctx = w.ctx();
    CHECK(!b.hud.wants_fallen());
    CHECK(act(b.hud, w, {input::Action::HudCommand, 0, 7}));
    CHECK(b.hud.wants_fallen());
    w.list.find(w.leader)->flags |= units::UnitDead;
    CHECK(b.hud.give_special_target(w.leader, std::nullopt, ctx));
    CHECK(!b.hud.wants_fallen());
    auto events = w.all(game::EventKind::SpecialCommand);
    REQUIRE(events.size() == 1);
    CHECK_EQ(events[0].other, w.leader);

    spent = w.extra;
    b.hud.update(w.list, w.status);
    CHECK(act(b.hud, w, {input::Action::HudCommand, 0, 7}));
    CHECK(b.hud.pending() == ingame::PendingCommand::None);
    events = w.all(game::EventKind::SpecialCommand);
    REQUIRE(events.size() == 2);
    CHECK_EQ(events[1].other, units::kNoUnit);
}

}  // namespace restta
