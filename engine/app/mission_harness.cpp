// Testrahmen "Gefecht mit echten Systemen" (app/mission_harness.h, Paket w10-gefecht-test).
//
// Aufbau wie die Engine im kopflosen Lauf (--headless --speed 0), nur ohne Fenster und OpenGL:
//   app::TickRunner (Zeitraffer 0, nach jedem Tick die Befehle wie DebugConsole::after_tick)
//   mission::MissionTask über app::EngineMissionHost (Ladeschritte, Eingabe, Welt-Phasen, Ausgang, Abbau)
//   input::InputTask (Sperre der Eingabe bei Kamerafahrten und Sequenzen) mit InputSampler
//   app::EngineMissionScene und app::MissionSystems selbst, keine eigene Verdrahtung der Spielsysteme
// Nullwege statt Fenster: Texturregister ohne Backend, Tonsystem ohne init (wie --headless), kein TerrainRenderer, ein
// nie initialisierter Renderer nur für die logische Fläche 640x480 (Kamera, Treffertests, HUD). Gezeichnet wird nie.
// Die Blende der Wurzel gibt es, aber sie läuft nie weiter: Nach dem Ausgang rechnet die Welt wie während der
// Schlussblende weiter (stop_on_end = false), mit stop_on_end endet der Lauf im Tick des Ausgangs.
#include "app/mission_harness.h"

#include "app/command_line.h"
#include "app/front_end_host.h"
#include "app/mission_host.h"
#include "app/mission_scene.h"
#include "app/mission_systems.h"
#include "app/tick_runner.h"
#include "core/debug_commands.h"
#include "core/frame_clock.h"
#include "core/log.h"
#include "core/tasks.h"
#include "core/timers.h"
#include "game/fade.h"
#include "game/flow.h"
#include "game_data/locale.h"
#include "input/input_task.h"
#include "mission/level_table.h"
#include "mission/sim_hash.h"
#include "ui/debug_ui.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace restta::app {

namespace {

constexpr int kWidth = 640, kHeight = 480;         // logische Fläche (Vorgabe der Anzeige)
constexpr int kDefaultWait = 900;                  // Ticks von waitfor ohne Angabe (wie die Engine)
constexpr std::string_view kEcho = "dbg| ";        // Vorsatz der Befehlsausgaben im Log (wie DebugConsole)
constexpr std::string_view kTickGate = "ab_tick";  // intern: warten bis zum Tick der Zeile
constexpr size_t kMaxTickDigits = 9;               // passt in int (Argument von ab_tick)
constexpr bool kNumberedLines = true;              // Zeilennummern in den Meldungen des Skripts
constexpr bool kUnblocked = false;                 // Task der Einsatzwurzel nicht gesperrt

struct FightCommand {
    uint64_t tick = 0;
    std::string text;  // Befehlszeile ohne Tick
    std::string name;  // klein geschrieben
};

bool is_flow_word(std::string_view name) {
    return name == "repeat" || name == "while" || name == "if" || name == "else" || name == "end";
}

// Zahl am Anfang der Zeile: die Zeile des Befehls ist "TICK BEFEHL ...". pos steht danach hinter der Zahl.
std::optional<uint64_t> leading_tick(const std::string& line, size_t& pos) {
    uint64_t tick = 0;
    size_t digits = 0;
    for (; pos < line.size() && line[pos] >= '0' && line[pos] <= '9'; ++pos, ++digits)
        tick = tick * 10 + static_cast<uint64_t>(line[pos] - '0');
    if (digits == 0 || digits > kMaxTickDigits) return std::nullopt;
    return tick;
}

// Grund, warum der Befehl in einem Prüflauf nicht laufen darf; leer, wenn er darf.
std::string_view forbidden_reason(const FightCommand& c, const debug::ParsedLine& parsed) {
    // 13.46: Entwicklerbefehle nie in Prüfläufen.
    if (c.name == "teleport" || c.name == "god") return "Entwicklerbefehl";
    if (c.name == "abort" && !parsed.args.empty()) return "abort ohne Argumente";
    if (c.name == kTickGate) return "interner Befehl";
    return {};
}

Result<FightCommand> parse_command(size_t number, const std::string& line) {
    const auto bad = [&](const std::string& why) {
        return Error{"run_fight: Befehlszeile " + std::to_string(number) + " unlesbar (" + why + "): " + line};
    };
    size_t pos = line.find_first_not_of(" \t");
    if (pos == std::string::npos) return bad("leer");
    FightCommand c;
    const std::optional<uint64_t> tick = leading_tick(line, pos);
    if (!tick) return bad("kein Tick");
    c.tick = *tick;
    if (pos >= line.size() || (line[pos] != ' ' && line[pos] != '\t')) return bad("kein Befehl nach dem Tick");
    pos = line.find_first_not_of(" \t", pos);
    if (pos == std::string::npos) return bad("kein Befehl nach dem Tick");
    c.text = line.substr(pos);
    auto parsed = debug::parse_line(c.text);
    if (!parsed) return bad(parsed.error());
    c.name = parsed->name;
    if (c.name.empty()) return bad("kein Befehl nach dem Tick");
    if (const std::string_view why = forbidden_reason(c, *parsed); !why.empty()) return bad(std::string(why));
    return c;
}

Result<std::vector<FightCommand>> parse_commands(const std::vector<std::string>& lines) {
    std::vector<FightCommand> out;
    out.reserve(lines.size());
    for (size_t i = 0; i < lines.size(); ++i) {
        Result<FightCommand> c = parse_command(i + 1, lines[i]);
        if (!c) return Error{c.error()};
        out.push_back(std::move(*c));
    }
    return out;
}

// Logzeilen des Laufs ab Stufe info. Belegt die eine Senke des Logs für die Dauer des Laufs.
class LogCapture {
public:
    LogCapture() : level_(log::level()) {
        if (level_ > log::Level::Info) log::set_level(log::Level::Info);
        log::set_sink(&LogCapture::sink, this);
    }
    ~LogCapture() {
        log::set_sink(nullptr, nullptr);
        log::set_level(level_);
    }
    LogCapture(const LogCapture&) = delete;
    LogCapture& operator=(const LogCapture&) = delete;
    LogCapture(LogCapture&&) = delete;
    LogCapture& operator=(LogCapture&&) = delete;

    const std::vector<std::string>& lines() const { return lines_; }

private:
    static void sink(log::Level level, const char* text, void* user) {
        if (level >= log::Level::Info) static_cast<LogCapture*>(user)->lines_.emplace_back(text);
    }
    log::Level level_;
    std::vector<std::string> lines_;
};

// Das Register des Laufs als aktives (debug::active), damit sich die Befehle der Systeme dort anmelden.
class ActiveRegistry {
public:
    explicit ActiveRegistry(debug::Registry& r) : before_(debug::active()) { debug::set_active(&r); }
    ~ActiveRegistry() { debug::set_active(before_); }
    ActiveRegistry(const ActiveRegistry&) = delete;
    ActiveRegistry& operator=(const ActiveRegistry&) = delete;
    ActiveRegistry(ActiveRegistry&&) = delete;
    ActiveRegistry& operator=(ActiveRegistry&&) = delete;

private:
    debug::Registry* before_;
};

class Fight {
public:
    Fight(const files::FileSystem& fs, const FightSetup& setup, const MissionChoice& choice,
          std::vector<FightCommand> commands);
    ~Fight();
    Fight(const Fight&) = delete;
    Fight& operator=(const Fight&) = delete;
    Fight(Fight&&) = delete;
    Fight& operator=(Fight&&) = delete;

    Result<FightReport> run();

private:
    render::Renderer& renderer() { return setup_.graphics.renderer ? *setup_.graphics.renderer : renderer_; }
    gfx::TextureRegistry& textures() { return setup_.graphics.textures ? *setup_.graphics.textures : textures_; }
    void link_host();
    void register_commands();
    void register_basic_commands();
    debug::Outcome wait_for(const debug::Args& a);
    debug::Outcome click(const debug::Args& a, debug::Output& out);
    std::unique_ptr<mission::MissionScene> make_scene(const mission::LevelEntry& level);
    void on_input(const FrameTime& t);
    void after_tick(uint64_t tick);
    void collect(bool aborted);
    void teardown();
    std::vector<ui::DebugLayer> layers() const;
    std::string state_text() const;
    std::function<bool()> log_condition(std::string needle) const;

    const files::FileSystem& fs_;
    const FightSetup& setup_;
    const MissionChoice& choice_;
    const std::vector<FightCommand> commands_;

    // Reihenfolge zählt: Register und Logsenke leben länger als alles, was sich anmeldet bzw. schreibt; Dienste und
    // Host länger als der Kern mit seinen Tasks.
    LogCapture log_;
    debug::Registry registry_;
    ActiveRegistry active_{registry_};
    game_data::LocaleTable locale_;
    gfx::TextureRegistry textures_;
    audio::SoundSystem sound_;  // ohne init: stumm wie --headless, die Sprachabläufe laufen trotzdem
    render::Renderer renderer_;
    input::InputSampler sampler_;
    EngineFrontEndHost front_;
    EngineMissionHost host_;
    TaskKernel kernel_;
    FrameTimers frame_timers_;
    MsTimers ms_timers_;
    FrameClock clock_;
    TickRunner runner_;
    debug::Runner script_;
    debug::Output out_;

    InputReceiver receiver_;
    EngineMissionScene* scene_ = nullptr;  // setzt und löscht die Szene selbst (ActiveSceneSlot)
    TaskId mission_, input_, fade_;
    std::optional<platform::Event> release_;  // Loslassen des laufenden Klicks, nach dem nächsten Tick
    uint64_t tick_ = 0;
    bool abort_ = false;
    bool commands_failed_ = false;
    FightReport report_;
};

Fight::Fight(const files::FileSystem& fs, const FightSetup& setup, const MissionChoice& choice,
             std::vector<FightCommand> commands)
    : fs_(fs),
      setup_(setup),
      choice_(choice),
      commands_(std::move(commands)),
      textures_(fs, nullptr),
      front_(fs, locale_),
      host_(front_),
      runner_(kernel_, frame_timers_, ms_timers_, clock_),
      script_(registry_, "run_fight", kNumberedLines),
      out_([](std::string_view line, bool) {
          log::info("%.*s%.*s", static_cast<int>(kEcho.size()), kEcho.data(), static_cast<int>(line.size()),
                    line.data());
      }) {}

Fight::~Fight() {
    teardown();
}

void Fight::link_host() {
    EngineMissionHost::Links& l = host_.links();
    l.levels = [] { return mission::level_table(); };
    l.make_scene = [this](const mission::LevelEntry& level) { return make_scene(level); };
    l.add_phase = [this](Phase p, PhaseFn fn) { return runner_.add_phase(p, std::move(fn)); };
    l.remove_phase = [this](uint32_t h) { runner_.remove(h); };
    l.set_input_receiver = [this](InputReceiver r) { receiver_ = std::move(r); };
    l.set_world_paused = [this](bool paused) { runner_.set_world_paused(paused); };
    l.kernel = &kernel_;
    l.fade = [this] { return fade_; };
    l.input_task = [this] { return input::find_input_task(kernel_, input_); };
    l.sampler = &sampler_;
    l.display_size = [](int& w, int& h) {
        w = kWidth;
        h = kHeight;
    };
}

std::unique_ptr<mission::MissionScene> Fight::make_scene(const mission::LevelEntry& level) {
    MissionSceneServices s;
    s.files = &fs_;
    s.renderer = &renderer();
    s.terrain = setup_.graphics.terrain;
    s.textures = [this](std::string_view path) { return textures().get_id(path); };
    s.locale = &locale_;
    s.training = host_.training();
    s.seed = setup_.seed;
    s.seed_from_command_line = true;
    if (!setup_.platoon.empty()) s.platoon_path = fs_.find(setup_.platoon).value_or(setup_.platoon);
    // Wie die Engine: Ergebnis beim ersten Ausgang als Logzeile "Ergebnis des Einsatzes: ...".
    s.ended = [this](const EngineMissionScene& sc) { host_.store_result(sc.runtime().result(sc.training())); };
    auto scene = std::make_unique<EngineMissionScene>(s, level, &scene_);
    MissionSystemsServices ms;
    ms.files = &fs_;
    ms.mods = setup_.mods;
    ms.textures = &textures();
    ms.sound = &sound_;
    ms.language_ext = std::string(game_data::language_ext(game_data::Language::English));
    ms.locale = &locale_;
    ms.renderer = &renderer();
    ms.set_input_enabled = [this](bool on) { return host_.set_input_enabled(on); };
    ms.input_enabled = [this] { return host_.input_enabled(); };
    scene->attach(std::make_unique<MissionSystems>(*scene, std::move(ms)));
    return scene;
}

// Phase Input wie Engine::on_input: ein InputFrame je Tick an den Empfänger des Einsatzes.
void Fight::on_input(const FrameTime& t) {
    const input::InputFrame in = sampler_.end_tick(t.seconds);
    if (release_) {
        sampler_.on_event(*release_);  // das Drücken ist gelesen, Loslassen im nächsten Tick
        release_.reset();
    }
    if (receiver_) {
        const InputReceiver copy = receiver_;  // Abmelden im Rückruf setzt receiver_ neu
        copy(in, t);
    }
}

std::vector<ui::DebugLayer> Fight::layers() const {
    std::vector<ui::DebugLayer> out;
    if (scene_ && scene_->extension()) scene_->extension()->debug_layers(out);
    return out;
}

// Die Zeilen des Befehls "state" (app/debug_engine.cpp), die zum Einsatz gehören.
std::string Fight::state_text() const {
    if (!scene_) return "einsatz: nein\n";
    const MissionRuntime& rt = scene_->runtime();
    std::string s = "einsatz: " + scene_->map_name() + (scene_->started() ? " läuft" : " lädt") + "\n";
    s += "gewählt: " + std::to_string(rt.units().selected().size()) + "\n";
    s += "ziel: " + std::to_string(rt.status().objective) + " (zeile " + std::to_string(rt.status().objective_line) +
         ")\n";
    s += "dialog: " + (rt.status().dialogue.empty() ? std::string("-") : rt.status().dialogue) + "\n";
    s += std::string("ausgang: ") + mission_outcome_text(rt.outcome()) +
         (rt.status().outcome_reason.empty() ? std::string() : " (" + rt.status().outcome_reason + ")") + "\n";
    s += "saat: " + std::to_string(rt.seed()) + "\n";
    s += std::string("eingabe_frei: ") + (host_.input_enabled() ? "ja" : "nein") + "\n";
    return s;
}

std::function<bool()> Fight::log_condition(std::string needle) const {
    // Wie waitfor log der Engine: seit dem Start, ohne die eigenen Zeilen "dbg| ". Je Abfrage nur die neuen Zeilen.
    return [this, needle = std::move(needle), next = size_t{0}, found = false]() mutable {
        for (; !found && next < log_.lines().size(); ++next) {
            const std::string_view line = log_.lines()[next];
            if (!line.starts_with(kEcho) && debug::contains_nocase(line, needle)) found = true;
        }
        return found;
    };
}

// Befehle, die sonst die Engine anmeldet (app/debug_engine.cpp); die Befehle der Spielsysteme (select, order, team,
// objectives, retrieval, sequences, units, ...) melden diese selbst an. Zeiten zählen in Ticks wie im Zeitraffer.
void Fight::register_commands() {
    register_basic_commands();
    registry_.add("waitfor", "waitfor ui|log|state \"X\" [TIMEOUT]",
                  [this](const debug::Args& a, debug::Output&) { return wait_for(a); });
    registry_.add("click", "click NAME [right]",
                  [this](const debug::Args& a, debug::Output& out) { return click(a, out); });
}

void Fight::register_basic_commands() {
    registry_.add(std::string(kTickGate), "ab_tick N: intern", [this](const debug::Args& a, debug::Output&) {
        const uint64_t want = static_cast<uint64_t>(a.integer(0).value_or(0));
        if (tick_ >= want) return debug::Outcome::done();
        return debug::Outcome::pending([this, want] { return tick_ >= want; }, 0, "Tick der Zeile");
    });
    registry_.add("abort", "abort: Einsatz abbrechen", [this](const debug::Args&, debug::Output&) {
        abort_ = true;
        return debug::Outcome::pending([] { return false; }, 0, "Abbruch");
    });
    // Here every step is one tick, so wait and waitticks are the same.
    for (const char* name : {"wait", "waitticks"})
        registry_.add(name, "wait N: N Ticks warten", [](const debug::Args& a, debug::Output&) {
            const auto n = a.integer(0);
            if (!n || *n < 0 || a.size() != 1) return debug::Outcome::failed("wait N erwartet eine Zahl ab 0");
            return debug::Outcome::frames(*n);
        });
    registry_.add("echo", "echo TEXT", [](const debug::Args& a, debug::Output& out) {
        out.line(a.join(0));
        return debug::Outcome::done();
    });
    registry_.add("state", "state: Zustand des Einsatzes", [this](const debug::Args&, debug::Output& out) {
        out.line(state_text());
        return debug::Outcome::done();
    });
    // Bilder gibt es hier nicht; angenommen, damit die Abschnitte der Abnahmeskripte unverändert laufen.
    for (const char* name : {"shot", "texts", "step"})
        registry_.add(name, "ohne Wirkung (kein Bild)", [](const debug::Args&, debug::Output& out) {
            out.line("ohne Bild");
            return debug::Outcome::done();
        });
}

debug::Outcome Fight::wait_for(const debug::Args& a) {
    if (a.size() < 2 || a.size() > 3) return debug::Outcome::failed("waitfor ui|log|state \"X\" [TIMEOUT]");
    const std::optional<int> timeout = a.size() == 3 ? a.integer(2) : std::optional<int>(kDefaultWait);
    if (!timeout || *timeout < 1) return debug::Outcome::failed("waitfor: TIMEOUT ist keine Zahl ab 1");
    const std::string& kind = a[0];
    const std::string& what = a[1];  // Lambdas fangen eine Kopie
    std::function<bool()> cond;
    if (kind == "ui")
        cond = [this, what] { return ui::resolve_click(layers(), what).ok; };
    else if (kind == "log")
        cond = log_condition(what);
    else if (kind == "state")
        cond = [this, what] { return debug::contains_nocase(state_text(), what); };
    else
        return debug::Outcome::failed("waitfor: Art ui, log oder state, nicht " + kind);
    if (cond()) return debug::Outcome::done();
    return debug::Outcome::pending(std::move(cond), *timeout, "waitfor " + kind + " " + what);
}

// Klick auf einen Knopf des HUD wie der Befehl click der Engine: Bewegen und Drücken jetzt, Loslassen nach dem
// Tick, der das Drücken gelesen hat; Weg über InputSampler, Eingabe-Task und HUD.
debug::Outcome Fight::click(const debug::Args& a, debug::Output& out) {
    if (a.empty() || a.size() > 2) return debug::Outcome::failed("click NAME [right]");
    const uint8_t button = a.size() == 2 && a[1] == "right" ? platform::MouseRight : platform::MouseLeft;
    const std::vector<ui::DebugLayer> ls = layers();
    const ui::ClickPoint cp = ui::resolve_click(ls, a[0]);
    if (!cp.ok) return debug::Outcome::failed("click " + a[0] + ": " + cp.error);
    out.print("klick %s -> %d,%d", a[0].c_str(), cp.x, cp.y);
    platform::Event move;
    move.type = platform::EventType::MouseMove;
    move.x = cp.x;
    move.y = cp.y;
    platform::Event down = move;
    down.type = platform::EventType::MouseDown;
    down.button = button;
    platform::Event up = down;
    up.type = platform::EventType::MouseUp;
    sampler_.on_event(move);
    sampler_.on_event(down);
    release_ = up;
    const uint64_t t0 = tick_;
    return debug::Outcome::pending([this, t0] { return tick_ >= t0 + 2; }, kDefaultWait, "Klick verarbeitet");
}

// Nach jedem Tick (und einmal vor dem ersten), wie DebugConsole::after_tick im Zeitraffer.
void Fight::after_tick(uint64_t tick) {
    tick_ = tick;
    if (!commands_failed_ && script_.step(out_) == debug::Runner::State::Failed) {
        commands_failed_ = true;
        log::warn("run_fight: Befehle in Tick %llu abgebrochen, Lauf beendet", static_cast<unsigned long long>(tick));
    }
    const bool ended = !scene_ || (setup_.stop_on_end && scene_->outcome() != mission::MissionOutcome::Running);
    const bool stopped = setup_.probe && scene_ && !setup_.probe(*scene_, tick);
    if (abort_ || commands_failed_ || ended || stopped || tick >= setup_.ticks) runner_.request_quit();
}

void Fight::collect(bool aborted) {
    report_.ticks_run = runner_.ticks() - setup_.idle_ticks;
    if (!scene_) return;
    const MissionRuntime& rt = scene_->runtime();
    const mission::MissionOutcome o = rt.outcome();
    report_.won = o == mission::MissionOutcome::Won;
    report_.lost = o == mission::MissionOutcome::Lost || o == mission::MissionOutcome::LieutenantDead;
    if (o != mission::MissionOutcome::Running)
        report_.outcome = mission_outcome_text(o);
    else if (aborted)
        report_.outcome = mission_outcome_text(mission::MissionOutcome::Aborted);
    const auto result = rt.result(scene_->training());
    for (const mission::SoldierResult& s : result.soldiers)
        ++(s.alive ? report_.soldiers_alive : report_.soldiers_dead);
    report_.enemies_dead = result.enemies_killed;
    // "kamera=führt": Eine Sequenz hält die Kamera (Zeilen von mission::SequencePlayer).
    if (const auto lines = debug::run_query(registry_, "sequences"))
        report_.sequence_running = debug::any_line_contains(*lines, "kamera=führt");
    report_.sim_hash = mission::sim_hash(rt.units(), rt.rng().state(), rt.events().next_seq() - 1);
}

// Abbau wie beim Ende des Programms: der Einsatz-Task zerstört seine Szene (und damit MissionSystems) selbst.
void Fight::teardown() {
    for (TaskId* id : {&mission_, &input_, &fade_}) {
        if (*id && kernel_.get(*id)) kernel_.destroy_now(*id, 0);
        *id = TaskId{};
    }
    kernel_.flush();
}

Result<FightReport> Fight::run() {
    Diagnostics diag;
    if (auto loc = game_data::load_locale(fs_, game_data::Language::English, &diag))
        locale_ = loc.take();
    else
        log::warn("Locale: %s, weiter mit leerer Tabelle", loc.error().c_str());
    renderer().display().set_logical_size(kWidth, kHeight);
    sampler_.set_view(kWidth, kHeight);
    sampler_.set_cursor_area(input::Rect{0, 0, kWidth, kHeight});

    register_commands();
    link_host();
    mission::register_mission_class(kernel_, host_);
    input::register_input_task_class(kernel_);
    game::register_fade_class(kernel_, game::FadeServices{});

    LoopConfig config;
    config.speed = 0;
    config.headless = true;
    config.max_ticks = static_cast<int>(setup_.idle_ticks);
    runner_.configure(config);
    while (runner_.ticks() < setup_.idle_ticks) runner_.run_due_ticks(0.0);
    config.max_ticks = 0;
    // The ticks of the fight (FightSetup::commands, FightReport) count from the start of the mission.
    config.after_tick = [this](uint64_t tick) {
        after_tick(tick > setup_.idle_ticks ? tick - setup_.idle_ticks : 0);
    };
    runner_.configure(config);
    runner_.add_phase(Phase::Input, [this](const FrameTime& t) { on_input(t); });  // vor den Einhängern des Einsatzes

    front_.preselect_mission(choice_.level->name, choice_.training, "run_fight");
    input_ = kernel_.spawn(input::kInputTaskClass, TaskId{});
    fade_ = kernel_.spawn(game::kFadeClass, TaskId{});
    mission_ = kernel_.spawn(game::kMissionClass, TaskId{});  // Create lädt den Einsatz
    if (!scene_ || !scene_->started()) {
        std::string why = "Einsatz nicht geladen";
        for (const std::string& l : log_.lines())
            if (l.find(" abgebrochen: ") != std::string::npos) why = l;
        return Error{"run_fight: " + why};
    }
    // Was die Wurzel nach dem Übergang tut: Sperre und Pause aufheben (game/flow.cpp on_transition_next).
    kernel_.set_blocked(mission_, kUnblocked);
    runner_.set_world_paused(false);

    for (const FightCommand& c : commands_) {
        if (!is_flow_word(c.name) && !registry_.find(c.name)) return Error{"run_fight: unbekannter Befehl: " + c.text};
        if (c.tick > 0) script_.add_line(std::string(kTickGate) + " " + std::to_string(c.tick));
        script_.add_line(c.text);
    }

    runner_.start(0.0);  // ruft after_tick(0): Befehle vor dem ersten Tick
    while (!runner_.quit_requested()) runner_.run_due_ticks(0.0);

    if (abort_) log::info("run_fight: Abbruch nach %llu Ticks", static_cast<unsigned long long>(runner_.ticks()));
    collect(abort_);
    teardown();
    report_.log = log_.lines();
    return std::move(report_);
}

}  // namespace

Result<FightReport> run_fight(const files::FileSystem& fs, const FightSetup& setup) {
    auto choice = resolve_mission(setup.level, mission::level_table(), mission::training_levels());
    if (!choice) return Error{"run_fight: " + choice.error()};
    auto commands = parse_commands(setup.commands);
    if (!commands) return Error{commands.error()};
    // Auf dem Heap: Register, Kern und Dienste sind zusammen groß.
    const auto fight = std::make_unique<Fight>(fs, setup, *choice, commands.take());
    return fight->run();
}

}  // namespace restta::app
