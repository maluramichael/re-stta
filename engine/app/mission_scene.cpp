// Szene des Einsatzes (app/mission_scene.h).
#include "app/mission_scene.h"

#include "app/screenshot.h"

#include "core/log.h"
#include "game/units/attr_table.h"
#include "game/units/platoon_presets.h"
#include "game/units/promote_table.h"
#include "game/units/type_catalog.h"
#include "render/scene_sink.h"

#include <cmath>
#include <cstdio>
#include <ctime>
#include <utility>

namespace restta::app {

namespace {

constexpr std::string_view kStepNames[kMissionLoadSteps] = {
    "Zug", "Szene", "Texturen", "Karte", "Wegnetz", "Verwaltung", "Ton", "Objekte", "Strike-Team", "Skript",
};

// Vorlage 0 des Trainings wie der Knopf TR_1 (platoon_new_preset_4af160(0), Tabelle 0x58bf4c), für --mission ohne
// platoons/training.plt. Tabellen der Installation wie beim Neuen Zug im Front End (game/units/platoon_presets.h).
Result<game_data::PlatoonFile> training_preset_zero(const files::FileSystem& fs, const game_data::LocaleTable* locale,
                                                    uint32_t seed, Diagnostics* diag) {
    auto attr = game::units::load_db_attr(fs, diag);
    if (!attr) return Error{attr.error()};
    auto promote = game::units::load_promote(fs, diag);
    if (!promote) return Error{promote.error()};
    const game::units::LoadoutCatalog catalog = game::units::loadout_catalog(game::units::type_table());
    const game::units::TypeCatalog types(game::units::type_table());
    const game_data::LocaleTable empty;
    const game::units::PresetContext ctx{*attr, *promote, catalog, types,
                                         game::units::locale_name_source(locale ? *locale : empty)};
    // Eigener Zufall mit der Saat des Einsatzes. ABWEICHUNG: Im Original zieht das Front End beim Anlegen des Zugs aus
    // dem gemeinsamen rand() des Spiels; der Einsatz-Zufall (MissionRuntime::rng) bleibt so unberührt.
    MsvcRand rng(seed);
    const std::time_t now = std::time(nullptr);
    std::tm tm{};
    if (const std::tm* lt = std::localtime(&now)) tm = *lt;
    return game::units::new_platoon_from_preset(0, {ctx, rng, diag}, tm);
}

}  // namespace

world::MissionViewSettings mission_view_settings(const mission::LevelEntry& level) {
    world::MissionViewSettings s;
    // Leveltabelle 0x596478 +0x58 (Sichtweite) und +0x24 (Levelfarbe, daraus die Nebelfarbe), seit der Vorbereitung
    // von Welle 6 in LevelEntry (Befund w5-kamera).
    s.view_distance = level.view_distance;
    s.fog_colour = world::mission_fog_colour(level.level_colour);
    return s;
}

EngineMissionScene::EngineMissionScene(const MissionSceneServices& services, const mission::LevelEntry& level,
                                       ActiveSceneSlot active)
    : services_(services),
      active_(active),
      map_(level.name),
      view_settings_(mission_view_settings(level)),
      runtime_(std::string(level.name), services.seed),
      level_(&level) {
    if (active_) *active_ = this;
    // Entscheidung 13.12: ein MsvcRand je Einsatz, Saat aus --seed oder der Uhrzeit.
    log::info("Zufall: Saat %u (%s), Einsatz %s", services_.seed,
              services_.seed_from_command_line ? "--seed" : "Uhrzeit", map_.c_str());
}

EngineMissionScene::~EngineMissionScene() {
    // Seit Welle 7: Meldung vor dem Abbau (Ladefehler oder Ende für --sweep), Laufzeitzustand noch vollständig.
    if (services_.closing) services_.closing(*this);
    // Systeme der Integration zuerst: sie zeigen auf Welt, Kamera, Einheiten und Ereignisse dieser Szene.
    ext_.reset();
    if (active_ && *active_ == this) *active_ = nullptr;
    // Puffer der Karte frei (Destroy von fn_4edb00 gibt die Szene frei); ohne GL-Kontext ruft release kein GL.
    if (services_.terrain) services_.terrain->release();
    if (services_.released) services_.released();
}

int EngineMissionScene::load_step_count() const {
    return kMissionLoadSteps;
}

std::string_view EngineMissionScene::load_step_name(int step) const {
    return step >= 0 && step < kMissionLoadSteps ? kStepNames[step] : std::string_view("?");
}

void EngineMissionScene::add_load_hook(MissionLoadStep step, LoadHook hook) {
    load_hooks_[static_cast<size_t>(step)].push_back(std::move(hook));
}

Status EngineMissionScene::run_load_hooks(MissionLoadStep step, Diagnostics* diag) {
    for (const LoadHook& h : load_hooks_[static_cast<size_t>(step)]) {
        if (!h) continue;
        if (const Status st = h(diag); !st) return st;
    }
    return Ok{};
}

Status EngineMissionScene::load_step(int step, Diagnostics* diag) {
    if (step < 0 || step >= kMissionLoadSteps) return Error{"unbekannter Ladeschritt"};
    const MissionLoadStep s = static_cast<MissionLoadStep>(step);
    Status own = Ok{};
    switch (s) {
        case MissionLoadStep::Platoon:
            own = load_platoon(diag);
            break;
        case MissionLoadStep::Map:
            own = load_map(diag);
            break;
        // Einhängestellen ohne eigene Arbeit der Engine (Kopf von app/mission_scene.h): Szene (Ansicht steht seit dem
        // Konstruktor), Texturen, Wegnetz, Verwaltung, Ton, Objekte, Strike-Team, Skript.
        default:
            break;
    }
    if (!own) return own;
    return run_load_hooks(s, diag);
}

Status EngineMissionScene::load_platoon(Diagnostics* diag) {
    // fn_4edb00 Abschnitt 1: fn_4af440(0x5bb1a8) lädt den Zug des Einsatzes (training.plt bzw. inplay.plt).
    if (!services_.files) return Error{"keine Dateischicht"};
    const files::FileSystem& fs = *services_.files;
    Result<MissionPlatoon> p = Error{"kein Zug"};
    if (services_.platoon) {
        p = *services_.platoon;  // teleporter for testers
    } else if (!services_.platoon_path.empty()) {
        // Fester Trupp (--platoon, Vorbereitung Welle 9): Datei am nativen Pfad, ohne Rückfall auf die Vorgabe.
        if (const std::optional<std::string> text = read_native_file(services_.platoon_path)) {
            const std::vector<uint8_t> bytes(text->begin(), text->end());
            p = mission_platoon_from_bytes(bytes, services_.platoon_path, diag);
        } else {
            p = Error{services_.platoon_path + ": nicht lesbar (--platoon)"};
        }
    } else {
        p = load_mission_platoon(
            fs, services_.training, [&]() { return training_preset_zero(fs, services_.locale, services_.seed, diag); },
            diag);
    }
    if (!p) {
        // Kein Abbruch: Ohne Zug fehlt nur das Strike-Team (die Einheiten legt die Integration an).
        log::warn("Einsatz %s: kein Zug (%s)", map_.c_str(), p.error().c_str());
        return Ok{};
    }
    platoon_ = p.take();
    size_t soldiers = 0;
    for (const auto& u : platoon_->file.units) soldiers += u ? 1 : 0;
    log::info("Einsatz %s: Zug %s aus %s (%zu Soldaten)", map_.c_str(), platoon_->file.save_name.c_str(),
              platoon_->source.c_str(), soldiers);
    return Ok{};
}

Status EngineMissionScene::load_map(Diagnostics* diag) {
    // terrain_load_4efc80: Karte (terrain.ter, Höhenfeld, Kartenobjekte, Himmel, Texturen anmelden), danach das
    // Terrainnetz (fn_543820, fn_544720; Puffer im TerrainRenderer) und die Kamera auf dem Höhenfeld.
    if (!services_.files) return Error{"keine Dateischicht"};
    world_.set_view_distance(view_settings_.view_distance);
    if (const Status st = world_.load(*services_.files, map_, services_.textures, diag); !st) return st;
    map_loaded_ = true;
    const world::MapFile& m = world_.map();
    log::info("Karte %s: %zu Modelle, %zu Instanzen, %zu Materialien", map_.c_str(), m.models.size(),
              m.instances.size(), m.materials.size());
    for (const world::Instance& in : m.instances) {
        const vec3 p = transform_point(in.to_world, m.models[in.model].bounds.center);
        log::debug("Karte %s: Instanz %s (%s), Mitte (%.1f, %.1f, %.1f), Radius %.1f", map_.c_str(), in.name.c_str(),
                   in.class_name.c_str(), p.x, p.y, p.z, m.models[in.model].bounds.radius * in.scale);
    }

    auto batch = world::build_terrain_batch(world_.map(), world_.heightfield(), services_.textures, diag);
    if (!batch) return Error{batch.error()};
    batch_ = batch.take();
    log::info("Terrainnetz %s: %zu Kacheln", map_.c_str(), batch_.tiles.size());
    if (!services_.terrain) {
        log::warn("Terrainnetz %s: kein TerrainRenderer, Terrain wird nicht gezeichnet", map_.c_str());
    } else if (const Status st = services_.terrain->upload(batch_); !st) {
        return st;
    }

    camera_ = std::make_unique<world::GameCamera>(world_.heightfield());
    camera_->set_ground_height([this](float x, float y) { return world_.ground_height(x, y); });
    return Ok{};
}

std::optional<float> EngineMissionScene::ground_height(float x, float y) const {
    if (!map_loaded_) return std::nullopt;
    return world_.ground_height(x, y);
}

void EngineMissionScene::start() {
    if (!camera_) return;
    vec2 target_xy;
    const char* rule = nullptr;
    if (const auto team = strike_team_centre(runtime_.units())) {
        // architektur.md 14 Verbindungen 4: Startpose über dem Strike-Team, sobald es Einheiten gibt (13.9 erweitert).
        target_xy = vec2{team->x, team->y};
        rule = "Strike-Team";
    } else {
        // Entscheidung 13.9 in der Fassung der Integration Welle 5: Ziel über der Kartenobjekt-Instanz, die der Mitte
        // der Kartenobjekte am nächsten liegt und höchstens den Startabstand der Kamera als Radius hat (passt ins
        // Bild), auf Bodenhöhe; ohne solche Instanz über der Mitte selbst. Winkel und Abstand aus den Vorgaben von
        // input::CameraPose. Grund: Über der Mitte allein zeigte c1m1a nur Hallenboden.
        const vec3 c = world_.objects_centre();
        const vec3 t = world_.nearest_object(vec2{c.x, c.y}, input::CameraControl::kMidDistance).value_or(c);
        target_xy = vec2{t.x, t.y};
        rule = "Kartenobjekt (13.9)";
    }
    control_.cut(camera_->start_pose(target_xy));
    input_.reset();
    pose_.reset(control_.pose());
    (void)control_.take_jump();
    started_ = true;
    const input::CameraPose& p = control_.pose();
    log::info(
        "Kamera %s (%s): Ziel (%.1f, %.1f, %.1f), Auge (%.1f, %.1f, %.1f), Abstand %.1f, Gieren %.2f, Nicken %.2f",
        map_.c_str(), rule, p.target.x, p.target.y, p.target.z, p.eye.x, p.eye.y, p.eye.z, p.distance, p.yaw, p.pitch);
}

FrameTime EngineMissionScene::mission_time(const FrameTime& t) {
    if (!ticks_before_) ticks_before_ = t.tick - 1;
    FrameTime m = t;
    m.tick = t.tick - *ticks_before_;
    // Not a difference of two sums: 1/30 s is no whole number of ms, their rounding depends on the tick of the program.
    m.total_ms = static_cast<uint64_t>(std::llround(m.tick * t.seconds * 1000.0));
    return m;
}

DrawTime EngineMissionScene::mission_time(const DrawTime& t) const {
    DrawTime m = t;
    m.tick = ticks_before_ ? t.tick - *ticks_before_ : 0;
    return m;
}

void EngineMissionScene::input(const input::InputFrame& in, const FrameTime& program_time) {
    if (!started_ || !services_.renderer) return;
    const FrameTime t = mission_time(program_time);
    // Phase Input (architektur.md 14 Verbindungen 2): Ereignisse des Ticks beginnen, dann HUD und Gesten (Einhänger
    // der Phase Input), dann Kamera.
    runtime_.begin_tick(t.tick);
    if (modal_ && modal_(in)) return report_end();  // a choice of the dialog may end the mission
    runtime_.run(MissionStage::Input, t);
    for (const InputHook& h : input_hooks_)
        if (h) h(in, t);
    camera_tick(in, t);
    report_end();  // der Einsatz-Task fragt outcome() direkt nach der Eingabe
}

void EngineMissionScene::report_end() {
    if (end_reported_ || runtime_.outcome() == mission::MissionOutcome::Running) return;
    end_reported_ = true;
    if (services_.ended) services_.ended(*this);
}

void EngineMissionScene::leave_eye_view() {
    if (!pose_before_eye_) return;
    control_.cut(*pose_before_eye_);
    pose_before_eye_.reset();
    input_.state().special_mode = 0;
    input_.state().command = 0;
    view_settings_.fov = world::MissionViewSettings{}.fov;
    fov_.reset(view_settings_.fov);
}

bool EngineMissionScene::eye_view_tick(const input::InputFrame& in, const FrameTime& t, const input::ActionSink& sink) {
    const std::optional<EyeView> view = eye_source_ ? eye_source_() : std::nullopt;
    if (!view) {
        leave_eye_view();
        return false;
    }
    const bool first = !pose_before_eye_;
    if (first) pose_before_eye_ = control_.pose();
    // The bindings still run (keypad, cancel), what they do to the camera goes to a copy.
    input::CameraControl resting = control_;
    input_.state().special_mode = view->mode;
    input_.state().command = view->command;
    const render::Display& d = services_.renderer->display();
    input_.tick({in, t.seconds, d.logical_width(), d.logical_height()}, resting, *camera_, sink);
    view_settings_.fov = view->fov;
    if (first) {
        control_.cut(view->pose);
        fov_.reset(view->fov);
    } else {
        control_.set_pose(view->pose);
        fov_.store(t.tick, view->fov);
    }
    return true;
}

void EngineMissionScene::camera_tick(const input::InputFrame& in, const FrameTime& t) {
    const render::Display& d = services_.renderer->display();
    const float before = control_.pose().distance;
    // Aktionen ohne Kamera (Befehle, Modi, Trupps) gehen an das HUD (set_action_sink, Integration Welle 6); ohne
    // Empfänger ins Debug-Log.
    const input::ActionSink sink = [this](const input::ActionEvent& e) {
        if (action_sink_)
            action_sink_(e);
        else
            log::debug("Einsatz: Aktion %u", static_cast<unsigned>(e.action));
    };
    if (camera_->script_active()) {
        leave_eye_view();
        // Skriptfahrt (Integration Welle 7, world/camera_script.cpp): step_script statt follow, die Eingabe der Kamera
        // ruht (die Engine sperrt sie über set_input_enabled). Beim Beginn ein Sprung, danach Zwischenbilder. Das Ende
        // der Fahrt meldet ScriptSignal "camera" (0x931), das Skript liest es in Phase D.
        input::CameraPose p = control_.pose();
        const bool done = camera_->step_script(p, t.seconds);
        if (script_ride_)
            control_.set_pose(p);
        else
            control_.cut(p);
        script_ride_ = true;
        if (done) {
            game::GameEvent e;
            e.kind = game::EventKind::ScriptSignal;
            e.text = std::string(mission::kSignalCamera);
            runtime_.events().push(std::move(e));
        }
    } else if (script_ride_ = false; !eye_view_tick(in, t, sink)) {
        input_.tick({in, t.seconds, d.logical_width(), d.logical_height()}, control_, *camera_, sink);
    }
    control_.publish(pose_, t.tick);
    camera_tick_ = t.tick;
    // Integration Welle 9 (w9-zeitraffer, w9-schnappschuss): Treffertests der Maus, Kamerapunkt der Wanzenlöcher und
    // die Klickziele unit:/world: rechnen auf der Pose des Ticks, nicht auf dem zuletzt gezeichneten Zwischenbild
    // (architektur.md 3). Sonst liefe die Simulation kopflos anders als mit Fenster und eine Wiederholung wiche ab.
    last_view_ = world::make_camera_view(control_.pose(), d.logical_width(), d.logical_height(), view_settings_);
    has_view_ = true;
    if (!pose_before_eye_ && control_.pose().distance != before)
        log::info("Kamera: Abstand %.1f -> %.1f (Tick %u)", before, control_.pose().distance, t.tick);
}

void EngineMissionScene::world_phase(int phase, const FrameTime& program_time) {
    if (!started_ || phase < 0 || phase > 4) return;
    const FrameTime t = mission_time(program_time);
    // Ist die Eingabe gesperrt (Eingabe-Task Klasse 2), fehlt der Aufruf von input(): Ereignisse trotzdem je Tick.
    runtime_.begin_tick(t.tick);
    runtime_.run(static_cast<MissionStage>(static_cast<int>(MissionStage::A) + phase), t);
    if (phase == 4 && services_.renderer && camera_) {
        // Kamera auch bei gesperrter Eingabe weiterführen (Skriptfahrt, Folgen): Im Original läuft sie im Art-8-
        // Zeitgeber des Einsatzes (camera_control_timer_4f3950), den die Sperre des Eingabe-Tasks nicht anhält. Ohne
        // Eingabe in diesem Tick mit leerem InputFrame; sonst nur erneut veröffentlichen (Änderungen der Phasen A bis
        // E, ein zweites store im selben Tick setzt nur den Wert "nachher").
        if (camera_tick_ != t.tick)
            camera_tick(input::InputFrame{}, t);
        else
            control_.publish(pose_, t.tick);
    }
    // Nach der letzten Welt-Phase fragt der Einsatz-Task outcome() (mission/mission_task.cpp check_outcome): Ergebnis
    // vorher festhalten, solange die Szene vollständig ist.
    if (phase == 4) report_end();
}

void EngineMissionScene::draw(const DrawTime& program_time) {
    if (!started_ || !services_.renderer || !services_.renderer->ready()) return;
    const DrawTime t = mission_time(program_time);
    render::Renderer& r = *services_.renderer;
    const render::Display& d = r.display();
    const input::CameraPose pose = pose_.at(t);
    world::MissionViewSettings settings = view_settings_;
    settings.fov = fov_.at(t);
    input::CameraPose shown = pose;
    follow_.on = follow_.video_seconds && !pose_before_eye_ && !camera_->script_active();
    if (follow_.on)
        follow_.aim(shown, runtime_.units(), t,
                    [this](vec3 p) { return world_.ground_below(p.x, p.y, p.z + 200.0f).value_or(p.z - 1000.0f); });
    if (picture_pose_) picture_pose_(shown);
    const world::CameraView cv = world::make_camera_view(shown, d.logical_width(), d.logical_height(), settings);
    if (follow_.on) follow_.view = cv;
    render::RendererSceneSink sink(r, services_.terrain);
    // Ansichtsknoten view_draw 0x5363c0 mit den Zeichenrückrufen aus fn_4edb00 (render/scene_sink.h).
    sink.set_view(cv.view);
    world::visible_tiles(batch_, cv.frustum, tiles_);
    const std::span<const render::Lamp> lamps = lamp_source_ ? lamp_source_(t) : std::span<const render::Lamp>{};
    if (services_.terrain) services_.terrain->set_lamps(lamps, torch_);
    sink.draw_terrain(tiles_);
    world_.draw(sink, cv, &stats_.world, lamps);
    // Einheiten und Geschosse der Integration (game/units/unit_draw, game/projectiles) in dieselbe Ansicht.
    for (const DrawHook& h : draw_hooks_)
        if (h) h(sink, cv, t);
    sink.flush(false);
    sink.flush_alpha();
    stats_.terrain = services_.terrain ? services_.terrain->stats() : render::TerrainDrawStats{};
    stats_.visible_tiles = static_cast<uint32_t>(tiles_.size());
    stats_.frame_tick = t.tick;
    stats_.pose = pose;
}

}  // namespace restta::app
