// Tests aus app/mission_host.h ohne Hauptschleife (Teil von test_mission_host.cpp, dort die Tests an der TickRunner):
// MissionHost ohne Einhänger, Ladebildschirm des Übergangs (gestreckt, mit den Rahmen der Installation), Ort und
// Schreiben eigener Spielstände (13.14), Zug des Einsatzes, Klickziele art:name und world:, Laufzeitzustand der Szene
// und das Trainingskennzeichen der Wurzel (13.18).
#include "test.h"

#include "app/debug_console.h"
#include "app/flow_host.h"
#include "app/front_end_host.h"
#include "app/mission_host.h"
#include "app/mission_scene.h"
#include "app/tick_runner.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/math.h"
#include "core/random.h"
#include "core/result.h"
#include "core/tasks.h"
#include "game/events.h"
#include "game/transition.h"
#include "game/units/unit.h"
#include "game_data/locale.h"
#include "game_data/platoon_file.h"
#include "input/input_frame.h"
#include "mission/commands.h"
#include "mission/level_table.h"
#include "mission/mission_task.h"
#include "ui/canvas.h"
#include "ui/loading_screen.h"
#include "world/camera.h"

#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using app::EngineFrontEndHost;
using app::EngineMissionHost;
using app::LoadingLayer;

namespace {

// Werte des Parameters training (mission_selected, preselect_mission, load_mission_platoon).
constexpr bool kTraining = true;
constexpr bool kCampaign = false;

// Szene, die nichts tut (Attrappe der Schnittstelle mission::MissionScene).
class IdleScene final : public mission::MissionScene {
public:
    int load_step_count() const override { return 0; }
    std::string_view load_step_name(int) const override { return {}; }
    Status load_step(int, Diagnostics*) override { return Ok{}; }
    void start() override {}
    void input(const input::InputFrame&, const FrameTime&) override {}
    void world_phase(int, const FrameTime&) override {}
    void draw(const DrawTime&) override {}
    mission::MissionOutcome outcome() const override { return mission::MissionOutcome::Running; }
};

// EventQueue::begin_tick einmal je Tick; Ereignisse leben zwei Ticks.
void check_runtime_events(app::MissionRuntime& rt) {
    rt.begin_tick(1);
    rt.events().push(game::EventKind::CameraRotated);
    rt.begin_tick(1);  // zweiter Aufruf im selben Tick ohne Wirkung
    rt.begin_tick(2);
    CHECK_EQ(rt.events().events().size(), size_t{1});
    rt.begin_tick(3);
    CHECK(rt.events().events().empty());
    CHECK_EQ(rt.tick(), uint64_t{3});
}

// Befehle über den DirectCommandSink der Szene; Strike-Team-Mitte für die Startpose.
void check_runtime_commands(app::MissionRuntime& rt) {
    CHECK(!app::strike_team_centre(rt.units()).has_value());
    game::units::Unit u;
    u.platoon_slot = 0;
    u.place(vec3{10.0f, 20.0f, 1.0f}, 0.0f);
    const game::units::UnitId a = rt.units().add(u);
    u.platoon_slot = 1;
    u.place(vec3{14.0f, 24.0f, 3.0f}, 0.0f);
    rt.units().add(u);
    game::units::Unit bug;
    bug.side = game::units::Side::Computer;
    bug.place(vec3{100.0f, 100.0f, 0.0f}, 0.0f);
    rt.units().add(bug);
    const auto centre = app::strike_team_centre(rt.units());
    REQUIRE(centre.has_value());
    CHECK_NEAR(centre->x, 12.0f, 1e-5f);
    CHECK_NEAR(centre->y, 22.0f, 1e-5f);
    REQUIRE(rt.units().select(a));
    mission::Command cmd;
    cmd.kind = mission::CommandKind::Move;
    cmd.point = vec3{50.0f, 60.0f, 0.0f};
    rt.commands().issue(cmd);
    CHECK_EQ(rt.commands().last_count(), 1);
    CHECK(rt.units().find(a)->order.kind == game::units::OrderKind::Move);
    CHECK_EQ(rt.events().events().back().kind, game::EventKind::OrderIssued);
}

}  // namespace

TEST("app: MissionHost ohne Einhänger: Szene nullptr, Übergang ungültig, loading_frame weiter") {
    const files::FileSystem fs(test::temp_dir("app_mission_host_bare"));
    const game_data::LocaleTable locale;
    const EngineFrontEndHost front(fs, locale);
    EngineMissionHost host(front);
    const mission::LevelEntry& c1m1a = mission::level_table()[0];
    CHECK(host.make_scene(c1m1a) == nullptr);  // Szene steckt erst die Integration von Welle 5 ein
    CHECK(!host.transition());
    CHECK(host.loading_frame());
    host.settle_clock();
    host.set_world_paused(true);
    host.log_line("Zeile ohne Einhänger");
    host.checkpoint("MISSION: probe");
    // Welt-Phase und Eingabe ohne Schleife: Griffe gibt es trotzdem, remove wirkt.
    const uint32_t p = host.add_world_phase(0, [](const FrameTime&) {});
    const uint32_t i = host.add_input([](const input::InputFrame&, const FrameTime&) {});
    CHECK(p != 0 && i != 0);
    CHECK(host.input_active());
    host.remove(i);
    host.remove(p);
    CHECK(!host.input_active());
    CHECK_EQ(host.phase_count(), size_t{0});

    // Mit Einhänger: die Szene der Integration.
    std::string asked;
    host.links().make_scene = [&](const mission::LevelEntry& l) -> std::unique_ptr<mission::MissionScene> {
        asked = std::string(l.name);
        return std::make_unique<IdleScene>();
    };
    CHECK(host.make_scene(c1m1a) != nullptr);
    CHECK_EQ(asked, std::string("C1M1A"));
}

TEST("app: Ladebildschirm auf größerer Anzeige gestreckt (Anzeige / 640, / 480)") {
    ui::RecordingCanvas rec;
    app::ScaledCanvas c(rec, 1.25f, 1.6f);
    c.quad(ui::TextureId{3}, ui::RectF::xywh(8, 10, 32, 20), ui::RectF{0, 0, 0.5f, 1}, 0x80ffffffu);
    c.quad_rotated({ui::TextureId{3}, ui::RectF::xywh(0, 0, 4, 4), ui::RectF{0, 0, 1, 1}, 0xffffffffu, 0.5f, 2, 5});
    c.push_clip(ui::RectF::xywh(0, 0, 640, 480));
    c.set_layer(300);
    c.pop_clip();
    const std::vector<ui::DrawCall>& calls = rec.calls();
    REQUIRE(calls.size() == 5);
    CHECK(calls[0].dst == (ui::RectF{10, 16, 50, 48}));
    CHECK(calls[0].uv == (ui::RectF{0, 0, 0.5f, 1}));  // UV und Farbe bleiben
    CHECK(calls[0].colour == 0x80ffffffu);
    CHECK_NEAR(calls[1].pivot_x, 2.5f, 1e-6f);
    CHECK_NEAR(calls[1].pivot_y, 8.0f, 1e-6f);
    CHECK_NEAR(calls[1].angle, 0.5f, 1e-6f);
    CHECK(calls[2].dst == (ui::RectF{0, 0, 800, 768}));
    CHECK_EQ(calls[3].layer, 300);
    CHECK(rec.clip_depth() == 0);
}

TEST("app: Ladebildschirm mit den Rahmen der Installation (load_1, load_bar)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    std::map<std::string, ui::TextureId> ids;
    LoadingLayer layer(fs, [&ids](std::string_view path) {
        const auto [it, added] = ids.emplace(std::string(path), static_cast<ui::TextureId>(ids.size() + 1));
        return it->second;
    });
    game::TransitionState s;
    s.flag_a = 2;
    s.flag_b = 1;
    REQUIRE(layer.update(&s, TaskId{1, 1}, nullptr));
    REQUIRE(layer.screen() != nullptr);
    REQUIRE(layer.screen()->frame(0) != nullptr);                     // load_1
    REQUIRE(layer.screen()->frame(ui::kLoadingBarFrame) != nullptr);  // load_bar
    ui::RecordingCanvas a;
    layer.draw(a, 640, 480);
    const std::vector<ui::DrawCall> qa = a.quads();
    REQUIRE(qa.size() > 2);  // schwarz, Bilder von load_1, Balken
    CHECK(qa[0].dst == ui::RectF::xywh(0, 0, 640, 480));
    CHECK(!ids.empty());

    // Auf 800x600 gestreckt: dieselben Aufrufe, Lagen mal 1,25.
    ui::RecordingCanvas b;
    layer.draw(b, 800, 600);
    const std::vector<ui::DrawCall> qb = b.quads();
    REQUIRE(qb.size() == qa.size());
    CHECK(qb[0].dst == ui::RectF::xywh(0, 0, 800, 600));
    for (size_t i = 0; i < qa.size(); ++i) {
        CHECK_NEAR(qb[i].dst.x0, qa[i].dst.x0 * 1.25f, 1e-3f);
        CHECK_NEAR(qb[i].dst.y1, qa[i].dst.y1 * 1.25f, 1e-3f);
        CHECK(qb[i].texture == qa[i].texture);
    }

    // Derselbe Übergang: kein Neubau; ein anderer: neu gebaut; keiner: frei.
    const ui::LoadingScreen* first = layer.screen();
    REQUIRE(layer.update(&s, TaskId{1, 1}, nullptr));
    CHECK(layer.screen() == first);
    s.flag_b = 2;
    REQUIRE(layer.update(&s, TaskId{2, 1}, nullptr));
    CHECK_NEAR(layer.screen()->progress(), 1.0f, 1e-6f);
    CHECK(!layer.update(nullptr, TaskId{}, nullptr));
    CHECK(!layer.active());
}

TEST("app: Ort der eigenen Spielstände nach 13.14") {
    using app::choose_save_root;
    using app::SavePlace;
    int asked = 0;
    const auto yes = [&](const std::string&) {
        ++asked;
        return true;
    };
    const auto no = [&](const std::string&) {
        ++asked;
        return false;
    };
    // --settings: daneben, der Spielordner wird nicht einmal geprüft (Prüfläufe schreiben dort nie).
    auto a = choose_save_root("D:/Spiel", "C:/Profil/AppData/Roaming/restta", "C:/Temp/lauf/", yes);
    CHECK(a.place == SavePlace::SettingsDir);
    CHECK_EQ(a.dir, std::string("C:/Temp/lauf/"));
    CHECK_EQ(asked, 0);
    auto b = choose_save_root("D:/Spiel", "C:/u", "", yes);
    CHECK(b.place == SavePlace::GameDir);
    CHECK_EQ(b.dir, std::string("D:/Spiel"));
    CHECK_EQ(asked, 1);
    auto c = choose_save_root("D:/Spiel", "C:/u", "", no);
    CHECK(c.place == SavePlace::UserDir);
    CHECK_EQ(c.dir, std::string("C:/u"));
    auto d = choose_save_root("D:/Spiel", "", "", no);  // kein Benutzerordner bekannt
    CHECK(d.place == SavePlace::GameDir);

    CHECK(app::valid_platoon_file_name("training.plt"));
    CHECK(app::valid_platoon_file_name("sg3.plt"));
    for (const std::string_view bad : {"", ".", "..", "../x.plt", "a/b.plt", "a\\b.plt", "C:x.plt", "x..plt"})
        CHECK(!app::valid_platoon_file_name(bad));
}

TEST("app: write_platoon schreibt nach platoons/ unter der Wurzel der eigenen Stände") {
    const std::string game = test::temp_dir("app_wp_spiel");
    const std::string own = test::temp_dir("app_wp_eigen");
    files::FileSystem fs(own);  // wie die Engine: eigene Stände zuerst, dann der Spielordner
    fs.add_root(game);
    const game_data::LocaleTable locale;
    EngineFrontEndHost front(fs, locale);
    int changed = 0;
    front.links().files_changed = [&] {
        ++changed;
        fs.clear_cache();
    };
    game_data::PlatoonFile p;
    p.save_name = "Probe";
    p.current_level = "C1M1A";
    const std::vector<uint8_t> bytes = game_data::write_platoon(p, "Thu Dec  3 12:00:00 2026\n");
    REQUIRE(!bytes.empty());

    CHECK(!front.write_platoon("training.plt", bytes));  // ohne Wurzel
    front.set_save_root(app::SaveRoot{own, app::SavePlace::SettingsDir});
    CHECK(!front.write_platoon("../training.plt", bytes));
    CHECK(!front.write_platoon("training.plt", {}));
    CHECK_EQ(changed, 0);
    REQUIRE(front.write_platoon("training.plt", bytes));
    CHECK_EQ(changed, 1);
    // Geschrieben unter der eigenen Wurzel, nie im Spielordner.
    CHECK(files::FileSystem(own).exists("platoons/training.plt"));
    CHECK(!files::FileSystem(game).exists("platoons/training.plt"));
    auto back = game_data::load_platoon(fs, game_data::kSlotTraining);
    REQUIRE(back.ok());
    CHECK_EQ(back->save_name, std::string("Probe"));
    // Über die Schnittstelle des Front Ends (ui/frontend/front_end.h).
    ui::frontend::FrontEndHost& as_host = front;
    CHECK(as_host.write_platoon("sg1.plt", bytes));
    CHECK(files::FileSystem(own).exists("platoons/sg1.plt"));
}

TEST("app: Zug des Einsatzes: training.plt bzw. Vorlage 0, sonst inplay.plt; eigene Stände zuerst") {
    const std::string game = test::temp_dir("app_zug_spiel");
    const std::string own = test::temp_dir("app_zug_eigen");
    CHECK_EQ(app::mission_platoon_slot(true), game_data::kSlotTraining);
    CHECK_EQ(app::mission_platoon_slot(false), game_data::kSlotInPlay);
    game_data::PlatoonFile camp;
    camp.save_name = "Kampagne";
    camp.current_level = "C2M3";
    REQUIRE(files::FileSystem(game).write_all(game_data::platoon_path(game_data::kSlotInPlay),
                                              game_data::write_platoon(camp, "Thu Dec  3 12:00:00 2026\n")));
    files::FileSystem fs(own);
    fs.add_root(game);
    int presets = 0;
    const auto preset = [&]() -> Result<game_data::PlatoonFile> {
        ++presets;
        game_data::PlatoonFile p;
        p.save_name = "Vorlage";
        return p;
    };

    auto c = app::load_mission_platoon(fs, kCampaign, preset);
    REQUIRE(c.ok());
    CHECK_EQ(c->file.save_name, std::string("Kampagne"));
    CHECK(!c->from_preset);
    CHECK_EQ(c->source, std::string("platoons/inplay.plt"));

    auto t = app::load_mission_platoon(fs, kTraining, preset);  // training.plt fehlt: Vorlage 0
    REQUIRE(t.ok());
    CHECK(t->from_preset);
    CHECK_EQ(t->file.save_name, std::string("Vorlage"));
    CHECK_EQ(presets, 1);

    // Eigener Stand liegt vor dem des Spielordners.
    game_data::PlatoonFile mine = camp;
    mine.save_name = "Eigen";
    REQUIRE(files::FileSystem(own).write_all(game_data::platoon_path(game_data::kSlotInPlay),
                                             game_data::write_platoon(mine, "Thu Dec  3 12:00:00 2026\n")));
    fs.clear_cache();
    auto e = app::load_mission_platoon(fs, kCampaign, preset);
    REQUIRE(e.ok());
    CHECK_EQ(e->file.save_name, std::string("Eigen"));

    // Kampagne ohne inplay.plt: Fehler (keine Vorlage außerhalb des Trainings).
    const files::FileSystem empty(test::temp_dir("app_zug_leer"));
    CHECK(!app::load_mission_platoon(empty, kCampaign, preset).ok());
    CHECK(!app::load_mission_platoon(empty, kTraining, {}).ok());
    CHECK_EQ(presets, 1);
}

TEST("app: Klickziele art:name über ein eigenes Register (click, drag, waitfor ui)") {
    debug::Registry reg;
    reg.add_target("unit", "unit:LABEL|ID",
                   [](std::string_view name, std::string& error) -> std::optional<debug::Point> {
                       if (name == "Reid") return debug::Point{100, 200};
                       if (name == "Fern") return debug::Point{900, 10};
                       error = "keine Einheit " + std::string(name);
                       return std::nullopt;
                   });
    const app::TargetPoint a = app::resolve_target_point(reg, "unit:Reid", 640, 480);
    CHECK(a.target);
    CHECK(a.ok);
    CHECK_EQ(a.x, 100);
    CHECK_EQ(a.y, 200);
    const app::TargetPoint b = app::resolve_target_point(reg, "UNIT:Bug", 640, 480);
    CHECK(b.target);
    CHECK(!b.ok);
    CHECK(b.error.find("keine Einheit Bug") != std::string::npos);
    const app::TargetPoint c = app::resolve_target_point(reg, "unit:Fern", 640, 480);  // nur Bildschirmpunkte (13.13)
    CHECK(c.target);
    CHECK(!c.ok);
    // Keine Klickziele dieser Form: der Aufrufer versucht X,Y und Namen.
    for (const std::string_view other : {"Training", "320,240", "world:1,2", "0x93"}) {
        const app::TargetPoint d = app::resolve_target_point(reg, other, 640, 480);
        CHECK(!d.target);
        CHECK(d.error.empty());
    }
}

TEST("app: Klickziel world: Weltpunkt zum Bildschirmpunkt der zuletzt gezeichneten Ansicht") {
    // Ansicht von Hand: Welt gleich Sichtraum (Blick entlang -z), Mitte 320,240, Maßstab 100 (render/projection.h).
    world::CameraView cv;
    cv.width = 640;
    cv.height = 480;
    cv.view.near_z = 1.0f;
    cv.view.far_z = 1200.0f;
    cv.view.depth_min = 0.2f;
    cv.view.depth_max = 0.9999f;
    cv.view.scale_x = 100.0f;
    cv.view.scale_y = -100.0f;
    cv.view.center_x = 320.0f;
    cv.view.center_y = 240.0f;
    std::string error;
    auto mid = app::world_to_screen(cv, vec3{0.0f, 0.0f, -10.0f}, error);
    REQUIRE(mid.has_value());
    CHECK(*mid == (debug::Point{320, 240}));  // geradeaus: Mitte der Fläche (Konvention world/camera.h)
    auto right_up = app::world_to_screen(cv, vec3{1.0f, 1.0f, -10.0f}, error);
    REQUIRE(right_up.has_value());
    CHECK(*right_up == (debug::Point{330, 230}));  // x rechts, y oben im Sichtraum, y unten auf dem Bildschirm
    CHECK(!app::world_to_screen(cv, vec3{0.0f, 0.0f, 5.0f}, error).has_value());      // hinter der Kamera
    CHECK(!app::world_to_screen(cv, vec3{0.0f, 0.0f, -0.5f}, error).has_value());     // vor der nahen Ebene
    CHECK(!app::world_to_screen(cv, vec3{100.0f, 0.0f, -10.0f}, error).has_value());  // außerhalb
    CHECK(error.find("außerhalb") != std::string::npos);
    // Verschobene Kamera: world_to_view bildet die Welt ab.
    cv.world_to_view = mat4::translate(vec3{-5.0f, 0.0f, 0.0f});
    auto moved = app::world_to_screen(cv, vec3{5.0f, 0.0f, -10.0f}, error);
    REQUIRE(moved.has_value());
    CHECK(*moved == (debug::Point{320, 240}));

    // "X,Y[,Z]" in m; ohne Z die Bodenhöhe.
    const app::GroundQuery ground = [](float x, float) -> std::optional<float> {
        if (x < 0.0f) return std::nullopt;
        return 7.5f;
    };
    auto p = app::parse_world_point("290.2,153.7", ground, error);
    REQUIRE(p.has_value());
    CHECK_NEAR(p->x, 290.2f, 1e-4f);
    CHECK_NEAR(p->z, 7.5f, 1e-6f);
    auto q = app::parse_world_point("1,2,3", ground, error);
    REQUIRE(q.has_value());
    CHECK_NEAR(q->z, 3.0f, 1e-6f);
    CHECK(!app::parse_world_point("-1,2", ground, error).has_value());  // außerhalb der Karte
    CHECK(!app::parse_world_point("1,2", {}, error).has_value());
    CHECK(!app::parse_world_point("1", ground, error).has_value());
    CHECK(!app::parse_world_point("1,x", ground, error).has_value());
    CHECK(!app::parse_world_point("1,2,3,4", ground, error).has_value());
}

TEST("app: Laufzeitzustand des Einsatzes: Saat, Ereignisse je Tick, Phasen, Befehle, Ausgang") {
    app::MissionRuntime rt("C1M1A", 1);
    CHECK_EQ(rt.seed(), uint32_t{1});
    CHECK_EQ(rt.status().level, std::string("C1M1A"));
    MsvcRand same(1);
    CHECK_EQ(rt.rng().next(), same.next());  // Zufall wie srand(1)

    // Phasen in Reihenfolge des Anmeldens, Abmelden aus dem Einhänger heraus.
    std::vector<std::string> order;
    uint32_t self = 0;
    rt.add(app::MissionStage::A, [&](const FrameTime&) { order.push_back("A1"); });
    self = rt.add(app::MissionStage::A, [&](const FrameTime&) {
        order.push_back("A2");
        rt.remove(self);
    });
    rt.add(app::MissionStage::D, [&](const FrameTime&) { order.push_back("D"); });
    CHECK_EQ(rt.count(app::MissionStage::A), size_t{2});
    const FrameTime t;
    for (int s = 0; s < app::kMissionStageCount; ++s) rt.run(static_cast<app::MissionStage>(s), t);
    CHECK(order == (std::vector<std::string>{"A1", "A2", "D"}));
    CHECK_EQ(rt.count(app::MissionStage::A), size_t{1});

    check_runtime_events(rt);
    check_runtime_commands(rt);

    CHECK(rt.outcome() == mission::MissionOutcome::Running);
    rt.status().outcome = mission::MissionOutcome::Won;
    CHECK(rt.outcome() == mission::MissionOutcome::Won);
}

TEST("app: Training setzt 0x5bb1a4 der Wurzel, Kampagne nicht (connect_training_flag, 13.18)") {
    const files::FileSystem fs(test::temp_dir("app_training_flag"));
    const game_data::LocaleTable locale;
    EngineFrontEndHost front(fs, locale);
    app::EngineFlowHost flow;
    // Ohne Verbindung (wie vor Welle 7): die Wahl lässt 0x5bb1a4 stehen, die Nachbesprechung zeigte den Kampagnenzug.
    front.mission_selected("C1M1A", kTraining);
    CHECK(!flow.campaign_fresh_start());

    app::connect_training_flag(front, flow);
    front.mission_selected("C1M1A", kTraining);  // Trainingsauswahl 0x52abf0 Fall 5: 1
    CHECK(flow.campaign_fresh_start());
    front.mission_selected("C1M2", kCampaign);  // Kampagne (Hauptmenü 0x529c00 setzte 0): 0
    CHECK(!flow.campaign_fresh_start());
    // --mission und --sweep wählen über preselect_mission ebenso.
    front.preselect_mission("C1M1B", kTraining);
    CHECK(flow.campaign_fresh_start());
    front.preselect_mission("C1M3", kCampaign, "Durchlauf");
    CHECK(!flow.campaign_fresh_start());
    REQUIRE(front.selection().has_value());
    CHECK_EQ(front.selection()->level, std::string("C1M3"));
}
