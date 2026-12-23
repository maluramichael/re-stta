// Tests des Durchlaufs aller Einsätze (app/sweep.h, Startschalter --sweep, Entscheidung 13.19, Paket w7-ablauf): Liste
// der Level, Ablauf über drei Level mit Attrappen (Start, N Ticks, Ende mit Neustart auf den nächsten, nach dem letzten
// Programmende), Logzeilen, Zählung der Ereignisse und Einheiten, Ladefehler, Ende durch das Skript, Programmende vor
// dem letzten Level, Debug-Befehl sweep, Fehlerzählung. Dazu ein Lauf mit echter Wurzel (game/flow), echtem
// Einsatz-Task (mission/mission_task) und dem MissionHost der Engine (app/mission_host) über drei Level; die Szene ist
// eine Attrappe mit dem Laufzeitzustand der Engine (app::MissionRuntime) und derselben Anbindung wie app::Engine
// (hook_sweep).
#include "test.h"

#include "app/flow_host.h"
#include "app/front_end_host.h"
#include "app/mission_host.h"
#include "app/mission_scene.h"
#include "app/sweep.h"
#include "app/tick_runner.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/frame_clock.h"
#include "core/log.h"
#include "core/result.h"
#include "core/tasks.h"
#include "core/timers.h"
#include "game/events.h"
#include "game/flow.h"
#include "game/units/unit.h"
#include "game_data/locale.h"
#include "input/input_frame.h"
#include "input/input_task.h"
#include "mission/level_table.h"
#include "mission/mission_task.h"
#include "render/display.h"

#include <array>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using app::Sweep;
using app::SweepHooks;
using app::SweepLevel;

namespace {

namespace u = game::units;

// Aufzeichnung der Einhänger des Durchlaufs.
struct Probe {
    std::vector<std::string> lines;
    std::vector<std::string> selected;
    int quits = 0;
    uint64_t errors = 0;

    SweepHooks hooks() {
        SweepHooks h;
        h.log = [this](std::string_view l) { lines.emplace_back(l); };
        h.errors = [this] { return errors; };
        h.select = [this](const SweepLevel& l) { selected.push_back(l.name + (l.training ? " T" : "")); };
        h.quit = [this] { ++quits; };
        return h;
    }
    bool has(std::string_view line) const {
        for (const std::string& l : lines)
            if (l == line) return true;
        return false;
    }
    size_t index(std::string_view prefix) const {
        for (size_t i = 0; i < lines.size(); ++i)
            if (lines[i].rfind(prefix, 0) == 0) return i;
        return lines.size();
    }
};

std::vector<SweepLevel> three_levels() {
    return {{"C1M1A", true}, {"C1M2", false}, {"C1M3", false}};
}

// Einheiten eines Einsatzes: zwei Soldaten des Strike-Teams (einer im Wegnetz), ein lebender und ein toter Bug, eine
// Struktur.
void fill_units(u::UnitList& units) {
    u::Unit s;
    s.platoon_slot = 0;
    s.place(vec3{10.0f, 10.0f, 0.0f}, 0.0f);
    units.add(s);
    s.platoon_slot = 1;
    s.place(vec3{-5.0f, 10.0f, 0.0f}, 0.0f);
    units.add(s);
    u::Unit bug;
    bug.kind = u::UnitKind::Bug;
    bug.side = u::Side::Computer;
    units.add(bug);
    bug.flags = u::UnitDead;
    units.add(bug);
    u::Unit target;
    target.kind = u::UnitKind::Structure;
    target.side = u::Side::Computer;
    units.add(target);
}

// Im Wegnetz: x >= 0 (Attrappe von nav::NavMesh::region_at).
bool nav_right(vec3 p) {
    return p.x >= 0.0f;
}

}  // namespace

TEST("app: Durchlauf: Liste der Level in Reihenfolge der Leveltabelle, Training aus den Trainingsknöpfen") {
    const auto table = mission::level_table();
    const auto training = mission::training_levels();
    const std::vector<SweepLevel> all = app::sweep_levels(table, training);
    REQUIRE(all.size() == table.size());
    CHECK_EQ(all.size(), size_t{25});
    int trainings = 0;
    for (size_t i = 0; i < all.size(); ++i) {
        CHECK_EQ(all[i].name, std::string(table[i].name));
        trainings += all[i].training ? 1 : 0;
    }
    CHECK_EQ(trainings, static_cast<int>(training.size()));
    CHECK_EQ(all.front().name, std::string("C1M1A"));
    CHECK(all.front().training);
    CHECK(app::sweep_levels({}, training).empty());
}

namespace {

// Ein Einsatz m von three_levels() im Durchlauf über drei Level: Start, vier Ticks, Ende im fünften.
void check_level_run(Sweep& s, const Probe& p, size_t m) {
    const std::string name = three_levels()[m].name;
    s.mission_created(name);
    CHECK(s.state() == Sweep::State::Loading);
    CHECK(p.has("Durchlauf: Start " + std::to_string(m + 1) + "/3 " + name));
    u::UnitList units;
    fill_units(units);
    game::EventQueue events;
    // Vier Ticks laufen weiter, der fünfte beendet.
    for (int t = 1; t <= 4; ++t) {
        events.begin_tick(static_cast<uint64_t>(t));
        CHECK(!s.tick(units, events, mission::MissionOutcome::Running, nav_right));
        CHECK(s.state() == Sweep::State::Running);
        CHECK_EQ(s.ticks(), t);
    }
    events.begin_tick(5);
    const bool restart = s.tick(units, events, mission::MissionOutcome::Running, nav_right);
    CHECK(p.has("Durchlauf: " + name +
                " fertig, 5 Ticks, Einheiten 4 (Strike-Team 2, davon im Wegnetz 1), Bugs 1, Schaden 0, Tote 0, "
                "Fehler 0"));
    if (m < 2) {
        CHECK(restart);  // Ende mit Neustart verlangen
        CHECK(s.state() == Sweep::State::Ending);
        REQUIRE(p.selected.size() == m + 2);  // nächster Level vor dem Abbau gewählt
        CHECK_EQ(p.selected.back(), three_levels()[m + 1].name);
        // Schlussblende: die Welt läuft weiter, der Durchlauf zählt nicht mehr.
        CHECK(!s.tick(units, events, mission::MissionOutcome::Running, nav_right));
        CHECK_EQ(s.ticks(), 5);
        s.scene_closed(true);
        CHECK(s.state() == Sweep::State::Waiting);
        CHECK_EQ(p.quits, 0);
    } else {
        CHECK(!restart);  // nach dem letzten kein Neustart, sondern Programmende
        CHECK(s.state() == Sweep::State::Done);
        CHECK_EQ(p.quits, 1);
    }
}

}  // namespace

TEST("app: Durchlauf über drei Level: Start, N Ticks, Ende mit Neustart, nach dem letzten Programmende") {
    Probe p;
    Sweep s(three_levels(), 5, p.hooks());
    CHECK_EQ(s.target_ticks(), 5);
    REQUIRE(s.start());
    REQUIRE(p.selected.size() == 1);
    CHECK_EQ(p.selected[0], std::string("C1M1A T"));  // wie --mission mit Training
    CHECK(s.state() == Sweep::State::Waiting);

    for (size_t m = 0; m < 3; ++m) check_level_run(s, p, m);
    CHECK(p.has("Durchlauf: 3 von 3 Einsätzen gelaufen"));
    CHECK_EQ(s.finished(), size_t{3});
    CHECK(!s.active());
    // Abbau beim Herunterfahren: keine weiteren Zeilen.
    const size_t n = p.lines.size();
    s.halt();
    s.scene_closed(true);
    CHECK_EQ(p.lines.size(), n);
    CHECK_EQ(s.exit_code(0), 0);
    // Reihenfolge der Zeilen: Kopf, dann je Einsatz Start vor fertig.
    CHECK(p.index("Durchlauf: 3 Einsätze je 5 Ticks") == 0);
    CHECK(p.index("Durchlauf: Start 2/3 C1M2") < p.index("Durchlauf: C1M2 fertig"));
    CHECK(p.index("Durchlauf: C1M1A fertig") < p.index("Durchlauf: Start 2/3 C1M2"));
    for (const std::string& l : p.lines) std::printf("    %s\n", l.c_str());
}

TEST("app: Durchlauf zählt Schaden und Tote aus den Ereignissen, Fehler seit der Startzeile") {
    Probe p;
    Sweep s({{"C1M3", false}}, 3, p.hooks());
    REQUIRE(s.start());
    p.errors = 7;  // Fehler vor dem Einsatz zählen nicht
    s.mission_created("C1M3");
    u::UnitList units;
    fill_units(units);
    game::EventQueue events;
    // Ereignis aus einem Ladeschritt (vor dem ersten begin_tick): bleibt bis zum ersten Tick und zählt.
    game::GameEvent hit;
    hit.kind = game::EventKind::UnitDamaged;
    hit.value = 2.5f;
    events.push(hit);
    p.errors = 8;  // ein Fehler beim Laden
    events.begin_tick(100);
    CHECK(!s.tick(units, events, mission::MissionOutcome::Running, {}));
    events.push(hit);
    events.push(game::EventKind::UnitKilled, 4, 1);
    events.push(game::EventKind::WeaponFired, 1);
    events.begin_tick(101);
    CHECK(!s.tick(units, events, mission::MissionOutcome::Running, {}));
    CHECK_EQ(s.events().damaged, uint32_t{2});
    CHECK_NEAR(s.events().damage, 5.0, 1e-9);
    CHECK_EQ(s.events().killed, uint32_t{1});
    CHECK_EQ(s.mission_errors(), uint64_t{1});
    events.push(hit);
    p.errors = 9;
    events.begin_tick(102);
    s.tick(units, events, mission::MissionOutcome::Running, {});  // letzter Level: Programmende
    // Ohne Abfrage des Wegnetzes "?" (die Integration setzt sie, EngineMissionScene::set_nav_query).
    CHECK(
        p.has("Durchlauf: C1M3 fertig, 3 Ticks, Einheiten 4 (Strike-Team 2, davon im Wegnetz ?), Bugs 1, Schaden 3, "
              "Tote 1, Fehler 2"));
    CHECK(p.has("Durchlauf: 1 von 1 Einsätzen gelaufen"));

    // Zählung der Einheiten allein.
    u::UnitList units2;
    fill_units(units2);
    const app::SweepCounts with = app::count_units(units2, nav_right);
    CHECK_EQ(with.units, 4);
    CHECK_EQ(with.strike_team, 2);
    CHECK_EQ(with.strike_in_nav, 1);
    CHECK_EQ(with.bugs, 1);
    const app::SweepCounts without = app::count_units(units2, {});
    CHECK_EQ(without.strike_in_nav, -1);
    u::Unit* first = units2.find(1);
    REQUIRE(first != nullptr);
    first->flags |= u::UnitDead;  // tote Soldaten zählen nicht
    CHECK_EQ(app::count_units(units2, nav_right).strike_team, 1);
    CHECK_EQ(app::count_units(units2, nav_right).strike_in_nav, 0);
}

TEST("app: Durchlauf: Ladefehler beendet mit Logzeile und Exit-Code ungleich 0") {
    Probe p;
    Sweep s(three_levels(), 10, p.hooks());
    REQUIRE(s.start());
    s.mission_created("C1M1A");
    const u::UnitList units;
    const game::EventQueue events;
    for (int t = 0; t < 10; ++t) s.tick(units, events, mission::MissionOutcome::Running, {});
    s.scene_closed(true);
    s.mission_created("C1M2");
    // Die Szene wird abgebaut, bevor start() lief (MissionTask::abort_load nach Error in load_step).
    s.scene_closed(false);
    CHECK(s.state() == Sweep::State::Failed);
    CHECK_EQ(p.quits, 1);
    CHECK(p.has("Durchlauf: Ladefehler in C1M2 (2/3), Ende mit Exit-Code 5"));
    CHECK_EQ(s.exit_code(0), app::kExitSweepLoadFailed);
    CHECK(app::kExitSweepLoadFailed != 0);
    // Danach nichts mehr: kein weiterer Start, keine Zählung.
    s.mission_created("C1M3");
    CHECK(!s.tick(units, events, mission::MissionOutcome::Running, {}));
    CHECK(p.index("Durchlauf: Start 3/3") == p.lines.size());
    s.halt();
    CHECK_EQ(s.exit_code(0), app::kExitSweepLoadFailed);

    // Leere Tabelle: Start scheitert.
    Probe q;
    Sweep empty({}, 10, q.hooks());
    CHECK(!empty.start());
    CHECK(empty.exit_code(0) != 0);
}

TEST("app: Durchlauf: Ausgang des Skripts vor N Ticks endet ebenfalls mit Neustart") {
    Probe p;
    Sweep s(three_levels(), 300, p.hooks());
    REQUIRE(s.start());
    s.mission_created("C1M1A");
    const u::UnitList units;
    const game::EventQueue events;
    for (int t = 0; t < 41; ++t) CHECK(!s.tick(units, events, mission::MissionOutcome::Running, {}));
    // Die Steuerung meldet einen Sieg im 42. Tick (Phase D): der Durchlauf verlangt im selben Tick den Neustart, bevor
    // der Einsatz-Task den Sieg sieht (sonst ginge die Wurzel ins Front End und der Durchlauf stünde).
    CHECK(s.tick(units, events, mission::MissionOutcome::Won, {}));
    CHECK(p.has("Durchlauf: C1M1A: Skript meldet Ausgang gewonnen nach 42 von 300 Ticks, Ende mit Neustart"));
    CHECK(p.index("Durchlauf: C1M1A fertig, 42 Ticks") < p.lines.size());
    REQUIRE(p.selected.size() == 2);
    CHECK_EQ(p.selected[1], std::string("C1M2"));
    s.scene_closed(true);
    for (const std::string_view name : {"C1M2", "C1M3"}) {
        s.mission_created(name);
        for (int t = 0; t < 300; ++t) s.tick(units, events, mission::MissionOutcome::Running, {});
        s.scene_closed(true);
    }
    CHECK(s.state() == Sweep::State::Done);
    CHECK(p.has("Durchlauf: 3 von 3 Einsätzen gelaufen"));
    CHECK(p.has("Durchlauf: davon 1 vor 300 Ticks vom Skript beendet: C1M1A"));
    CHECK_EQ(s.exit_code(0), 0);
}

TEST("app: Durchlauf: Programmende vor dem letzten Level ergibt Exit-Code 6, Ende von außen ebenso") {
    {
        Probe p;
        Sweep s(three_levels(), 10, p.hooks());
        REQUIRE(s.start());
        s.mission_created("C1M1A");
        const u::UnitList units;
        const game::EventQueue events;
        s.tick(units, events, mission::MissionOutcome::Running, {});
        s.halt();  // --frames oder Fenster zu: Schleife zu Ende
        CHECK(p.has("Durchlauf: abgebrochen nach 0 von 3 Einsätzen (Programmende)"));
        CHECK_EQ(s.exit_code(0), app::kExitSweepUnfinished);
        s.scene_closed(true);  // Abbau beim Herunterfahren: keine Zeile mehr
        CHECK_EQ(p.quits, 0);
    }
    {
        Probe p;
        Sweep s(three_levels(), 10, p.hooks());
        REQUIRE(s.start());
        s.mission_created("C1M1A");
        const u::UnitList units;
        const game::EventQueue events;
        s.tick(units, events, mission::MissionOutcome::Running, {});
        s.scene_closed(true);  // der Einsatz endete ohne das Ende des Durchlaufs
        CHECK(s.state() == Sweep::State::Failed);
        CHECK_EQ(p.quits, 1);
        CHECK_EQ(s.exit_code(0), app::kExitSweepUnfinished);
    }
}

TEST("app: Durchlauf: Debug-Befehl sweep (nur lesen)") {
    debug::Registry reg;
    const Sweep* current = nullptr;
    CHECK(app::register_sweep_debug(reg, [&] { return current; }) != 0);
    const debug::Handler* cmd = reg.find("sweep");
    REQUIRE(cmd != nullptr);
    const debug::Args args;
    debug::Output none;
    CHECK((*cmd)(args, none).kind() == debug::Outcome::Kind::Done);
    REQUIRE(!none.lines().empty());
    CHECK_EQ(none.lines()[0], std::string("aktiv: nein"));

    Probe q;
    Sweep run(three_levels(), 300, q.hooks());
    current = &run;
    REQUIRE(run.start());
    run.mission_created("C1M1A");
    const u::UnitList units;
    game::EventQueue events;
    for (int t = 0; t < 300; ++t) run.tick(units, events, mission::MissionOutcome::Running, {});
    run.scene_closed(true);
    run.mission_created("C1M2");
    events.begin_tick(1);
    events.push(game::EventKind::UnitKilled, 2, 1);
    for (int t = 0; t < 17; ++t) run.tick(units, events, mission::MissionOutcome::Running, {});
    q.errors = 2;
    debug::Output out;
    (*cmd)(args, out);
    const std::vector<std::string> want = {
        "aktiv: ja", "zustand: läuft", "einsatz: 2/3",           "level: C1M2", "ticks: 17", "ziel_ticks: 300",
        "fertig: 1", "fehler: 2",      "schaden: 0 (summe 0.0)", "tote: 1"};
    CHECK(out.lines() == want);
    for (const std::string& l : out.lines()) std::printf("    sweep| %s\n", l.c_str());
}

TEST("app: Durchlauf: Fehlerzeilen über die eigene Logsenke (LogErrorCounter)") {
    app::LogErrorCounter c;
    const log::Level before = log::level();
    log::set_level(log::Level::Info);
    log::set_sink(&app::LogErrorCounter::sink, &c);
    log::info("Test: keine Fehlerzeile");
    log::warn("Test: Warnung zählt nicht");
    log::error("Test: Fehlerzeile 1 (erwartet)");
    log::error("Test: Fehlerzeile 2 (erwartet)");
    log::set_sink(nullptr, nullptr);
    log::set_level(before);
    CHECK_EQ(c.count(), uint64_t{2});
    app::LogErrorCounter::sink(log::Level::Error, "x", nullptr);  // ohne Zähler ohne Wirkung
}

// Lauf mit Wurzel, Einsatz-Task und MissionHost

namespace {

constexpr double kStep = 1.0 / 30.0;

struct SweepBench;

// Szene: Laufzeitzustand der Engine, Ladeschritte ohne Inhalt; je Phase die Einhänger des Laufzeitzustands wie
// app::EngineMissionScene (Phase E zuletzt), Meldung beim Abbau wie MissionSceneServices::closing.
class SweepScene final : public mission::MissionScene {
public:
    SweepScene(SweepBench& b, const mission::LevelEntry& level, bool fail_load);
    ~SweepScene() override;
    SweepScene(const SweepScene&) = delete;
    SweepScene& operator=(const SweepScene&) = delete;
    SweepScene(SweepScene&&) = delete;
    SweepScene& operator=(SweepScene&&) = delete;
    int load_step_count() const override { return 2; }
    std::string_view load_step_name(int step) const override { return step == 0 ? "Karte" : "Skript"; }
    Status load_step(int step, Diagnostics*) override {
        if (fail_ && step == 1) return Error{"Datei fehlt (Attrappe)"};
        return Ok{};
    }
    void start() override { started_ = true; }
    void input(const input::InputFrame&, const FrameTime& t) override {
        rt_.begin_tick(t.tick);
        rt_.run(app::MissionStage::Input, t);
    }
    void world_phase(int phase, const FrameTime& t) override {
        rt_.begin_tick(t.tick);
        if (phase == 4) ++world_ticks_;
        rt_.run(static_cast<app::MissionStage>(static_cast<int>(app::MissionStage::A) + phase), t);
    }
    void draw(const DrawTime&) override {}
    mission::MissionOutcome outcome() const override { return rt_.outcome(); }

    app::MissionRuntime& runtime() { return rt_; }
    int world_ticks() const { return world_ticks_; }

private:
    SweepBench& b_;
    app::MissionRuntime rt_;
    bool fail_ = false;
    bool started_ = false;
    int world_ticks_ = 0;
};

// Engine ohne Fenster: Wurzel mit --sweep (FlowOptions::start_mission), Einsatz-Task Klasse 4 am MissionHost der
// Engine, Eingabe-Task Klasse 2, Front End nur als Attrappe (darf nie entstehen), TickRunner statt MainLoop.
struct SweepBench {
    explicit SweepBench(int ticks, std::string fail = {})
        : fs(test::temp_dir("app_sweep_bench")),
          front(fs, locale),
          host(front),
          runner(kernel, ft, mt, clock),
          flow(kernel, ft, clock, flow_host, game::FlowOptions{false, true}),
          fail_level(std::move(fail)) {
        load_levels();
        runner.configure(app::LoopConfig{});
        runner.start(0.0);
        app::connect_training_flag(front, flow_host);
        link_flow();
        link_mission_host();
        register_tasks();
        start_sweep(ticks);
    }
    ~SweepBench() {
        sweep->halt();
        flow.shutdown();
        kernel.flush();
    }
    SweepBench(const SweepBench&) = delete;
    SweepBench& operator=(const SweepBench&) = delete;
    SweepBench(SweepBench&&) = delete;
    SweepBench& operator=(SweepBench&&) = delete;

    // Die drei Level des Durchlaufs aus der Leveltabelle.
    void load_levels() {
        const auto table = mission::level_table();
        for (const std::string_view name : {"C1M1A", "C1M2", "C1M3"}) {
            const mission::LevelEntry* e = mission::level_by_name(table, name);
            REQUIRE(e != nullptr);
            levels.push_back(*e);
        }
    }
    // Einhänger der Ablaufsteuerung wie in app::Engine.
    void link_flow() {
        app::FlowLinks& fl = flow_host.links();
        fl.display = &display;
        fl.set_world_paused = [this](bool p) { runner.set_world_paused(p); };
        fl.settle_clock = [this] { runner.settle(now); };
        fl.request_quit = [this] { runner.request_quit(); };
    }
    // Einhänger des MissionHost der Engine, mit make_scene wie app::Engine::make_scene mit --sweep.
    void link_mission_host() {
        app::EngineMissionHost::Links& l = host.links();
        l.levels = [this] { return std::span<const mission::LevelEntry>(levels); };
        l.add_phase = [this](app::Phase p, app::PhaseFn fn) { return runner.add_phase(p, std::move(fn)); };
        l.remove_phase = [this](uint32_t h) { runner.remove(h); };
        l.set_input_receiver = [this](app::InputReceiver r) { receiver = std::move(r); };
        l.settle_clock = [this] { runner.settle(now); };
        l.set_world_paused = [this](bool p) { runner.set_world_paused(p); };
        l.loading_frame = [this] {
            runner.draw_loading(now);
            return !runner.quit_requested();
        };
        l.log = [this](std::string_view line) { task_lines.emplace_back(line); };
        l.kernel = &kernel;
        l.transition = [this] { return flow.transition(); };
        l.fade = [this] { return flow.fade(); };
        l.input_task = [this]() { return input::find_input_task(kernel, flow.input_task()); };
        l.sampler = &sampler;
        l.display_size = [](int& w, int& h) {
            w = 640;
            h = 480;
        };
        // Wie app::Engine::make_scene mit --sweep: Startzeile, Szene, Zähler in Phase E (hook_sweep), Abbau meldet.
        l.make_scene = [this](const mission::LevelEntry& level) -> std::unique_ptr<mission::MissionScene> {
            if (sweep) sweep->mission_created(level.name);
            made.emplace_back(level.name);
            auto s = std::make_unique<SweepScene>(*this, level, fail_level == level.name);
            SweepScene* sc = s.get();
            sc->runtime().add(app::MissionStage::E, [this, sc](const FrameTime&) {
                app::MissionRuntime& rt = sc->runtime();
                if (!sweep || rt.end_requested()) return;
                if (sweep->tick(rt.units(), rt.events(), rt.status().outcome, {})) {
                    restart_ticks.push_back(sc->world_ticks());
                    rt.request_end(mission::MissionOutcome::Restart);
                }
            });
            return s;
        };
    }
    // Eingabephase und Task-Klassen (Front End nur als Attrappe).
    void register_tasks() {
        runner.add_phase(app::Phase::Input, [this](const FrameTime& t) {
            const input::InputFrame in = sampler.end_tick(t.seconds);
            if (receiver) {
                const app::InputReceiver copy = receiver;
                copy(in, t);
            }
        });
        kernel.register_class(
            game::kFrontEndClass,
            [this]() {
                ++front_ends;
                return std::make_unique<IdleTask>();
            },
            "Attrappe Front End");
        input::register_input_task_class(kernel);
        mission::register_mission_class(kernel, host);
        flow.register_classes();
    }
    // Durchlauf über alle Level mit ticks Ticks je Einsatz.
    void start_sweep(int ticks) {
        SweepHooks h;
        h.log = [this](std::string_view line) { lines.emplace_back(line); };
        h.errors = [] { return uint64_t{0}; };
        h.select = [this](const SweepLevel& lv) { front.preselect_mission(lv.name, lv.training, "Durchlauf"); };
        h.quit = [this] { runner.request_quit(); };
        sweep = std::make_unique<Sweep>(app::sweep_levels(levels, mission::training_levels()), ticks, std::move(h));
    }

    struct IdleTask final : Task {
        int64_t on_message(TaskKernel&, Msg, const MsgArgs&) override { return 0; }
    };

    // Wie Engine::start und Engine::run: erster Level gewählt, Wurzel angelegt, Durchläufe bis zum Ende.
    int run(int limit = 4000) {
        REQUIRE(sweep->start());
        REQUIRE(static_cast<bool>(flow.start()));
        kernel.flush();
        for (int i = 0; i < limit && !runner.quit_requested(); ++i) {
            now = static_cast<double>(passes++) * kStep + 0.001;
            runner.pass(now);
        }
        sweep->halt();
        return sweep->exit_code(0);
    }
    bool line(std::string_view prefix) const {
        for (const std::string& l : lines)
            if (l.rfind(prefix, 0) == 0) return true;
        return false;
    }
    size_t task_count(std::string_view text) const {
        size_t n = 0;
        for (const std::string& l : task_lines) n += l.find(text) != std::string::npos;
        return n;
    }

    files::FileSystem fs;
    game_data::LocaleTable locale;
    app::EngineFrontEndHost front;
    app::EngineMissionHost host;
    TaskKernel kernel;
    FrameTimers ft;
    MsTimers mt;
    FrameClock clock;
    app::TickRunner runner;
    input::InputSampler sampler;
    render::Display display;
    app::EngineFlowHost flow_host;
    game::Flow flow;
    std::vector<mission::LevelEntry> levels;
    std::string fail_level;
    std::unique_ptr<Sweep> sweep;
    app::InputReceiver receiver;
    std::vector<std::string> lines, task_lines, made;
    std::vector<int> restart_ticks;
    std::vector<bool> closed_started;
    int front_ends = 0;
    double now = 0.0;
    int passes = 0;
};

SweepScene::SweepScene(SweepBench& b, const mission::LevelEntry& level, bool fail_load)
    : b_(b), rt_(std::string(level.name), 1), fail_(fail_load) {}
SweepScene::~SweepScene() {
    b_.closed_started.push_back(started_);
    if (b_.sweep) b_.sweep->scene_closed(started_);
}

}  // namespace

TEST("app: Durchlauf mit Wurzel, Einsatz-Task und MissionHost der Engine über drei Level (Neustart je Einsatz)") {
    SweepBench b(10);
    const int code = b.run();
    CHECK_EQ(code, 0);
    CHECK(b.runner.quit_requested());
    // Drei Einsätze in Reihenfolge, jeder genau einmal geladen; kein Front End (wie --mission), also keine Filme.
    CHECK(b.made == (std::vector<std::string>{"C1M1A", "C1M2", "C1M3"}));
    CHECK_EQ(b.front_ends, 0);
    // Je Einsatz 10 Ticks ab dem ersten Tick der Szene, dann Neustart (Ergebnis 4) mit den Zeilen des Originals.
    CHECK(b.restart_ticks == (std::vector<int>{10, 10}));
    CHECK_EQ(b.task_count("wants to restart the mission!"), size_t{2});
    CHECK_EQ(b.task_count("Einsatz beendet: C1M1A, Neustart, Ergebnis 4"), size_t{1});
    CHECK_EQ(b.task_count("Einsatz beendet: C1M2, Neustart, Ergebnis 4"), size_t{1});
    CHECK_EQ(b.task_count("Einsatz geladen: C1M3"), size_t{1});
    for (const std::string_view name : {"C1M1A", "C1M2", "C1M3"}) {
        CHECK(b.line("Durchlauf: Start "));
        CHECK(b.line("Durchlauf: " + std::string(name) +
                     " fertig, 10 Ticks, Einheiten 0 (Strike-Team 0, davon im Wegnetz ?), Bugs 0, Schaden 0, Tote 0, "
                     "Fehler 0"));
    }
    CHECK(b.line("Durchlauf: Start 1/3 C1M1A"));
    CHECK(b.line("Durchlauf: Start 2/3 C1M2"));
    CHECK(b.line("Durchlauf: Start 3/3 C1M3"));
    CHECK(b.line("Durchlauf: 3 von 3 Einsätzen gelaufen"));
    // Training aus der Wahl (0x5bb1a4): C1M1A ja, danach die Kampagne nicht mehr.
    CHECK(!b.flow_host.campaign_fresh_start());
    REQUIRE(b.front.selection().has_value());
    CHECK_EQ(b.front.selection()->level, std::string("C1M3"));
    // Die ersten beiden Szenen wurden nach dem Start abgebaut (keine Ladefehler).
    REQUIRE(b.closed_started.size() >= 2);
    CHECK(b.closed_started[0]);
    CHECK(b.closed_started[1]);
    for (const std::string& l : b.lines) std::printf("    %s\n", l.c_str());
}

TEST("app: Durchlauf mit Wurzel und Einsatz-Task: Ladefehler im zweiten Level beendet mit Exit-Code 5") {
    SweepBench b(10, "C1M2");
    const int code = b.run();
    CHECK_EQ(code, app::kExitSweepLoadFailed);
    CHECK(b.runner.quit_requested());
    CHECK(b.made == (std::vector<std::string>{"C1M1A", "C1M2"}));
    CHECK(b.line("Durchlauf: Ladefehler in C1M2 (2/3), Ende mit Exit-Code 5"));
    CHECK(!b.line("Durchlauf: Start 3/3"));
    CHECK_EQ(b.task_count("Einsatz C1M2 abgebrochen: Ladeschritt Skript fehlgeschlagen"), size_t{1});
}
