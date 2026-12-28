// Verbindungen der Dienste (app/engine.h, Integration Welle 4 bis 9): FlowHost, FrontEndHost, MissionHost mit der
// Szene des Einsatzes und den Systemen der Integration. Jeder Partner bekommt Rückrufe auf genau die Dienste, die er
// braucht.
#include "app/engine.h"

#include "core/log.h"
#include "game/fade.h"
#include "input/input_task.h"
#include "mission/level_table.h"
#include "mission/mission_task.h"
#include "ui/frontend/front_end.h"
#include "ui/screen_manager.h"

#include <ctime>
#include <memory>
#include <string>

namespace restta::app {

namespace {

// Ton des Front Ends: Effekte, Musik und Ladegruppen, nur solange das Tonsystem läuft (live).
void link_front_end_sound(EngineFrontEndHost::Links& fe, audio::SoundSystem& sound, const std::atomic<bool>& live) {
    fe.play_effect = [&sound, &live](int id) {
        if (!live) return;
        // Logzeile je Effekt des Front Ends (Knopfklick, Abnahme Meilenstein 4: "Effekt beim Klick abgespielt").
        const audio::Channel ch = sound.play(id);
        log::info("Effekt %d %s", id, ch != audio::kNoChannel ? "abgespielt" : "nicht abgespielt");
    };
    // Der Front-End-Kontext schließt vorher alle Ströme (sound_stream_close_all_4f5230 vor 0x4f5260 in 0x529c00).
    fe.play_music = [&sound, &live](int track) {
        if (!live) return;
        const bool ok = sound.music_play(track);
        log::info("Musik %d %s", track, ok ? "gestartet" : "nicht gestartet");
    };
    fe.stop_music = [&sound, &live] {
        if (!live) return;
        // Wie beim Schließen des Tons (close_audio): gelieferte Frames der laufenden Stücke ins Log, bevor das Front
        // End sie schließt (seit Welle 6 schließt es beim Ende von 0x22 selbst, close_audio sieht dann kein Stück
        // mehr).
        for (int track = 0; track < 30; ++track)
            if (sound.music_active(track))
                log::info("Musik %d: %llu Frames geliefert", track,
                          static_cast<unsigned long long>(sound.music_frames(track)));
        sound.music_stop_all();
    };
    fe.load_effects = [&sound, &live](uint32_t mask) {
        if (!live) return;
        const int n = sound.load_effects(mask);
        log::info("Tonsystem: %d Effekte der Ladegruppe 0x%x geladen", n, mask);
    };
    fe.free_effects = [&sound, &live](uint32_t mask) {
        if (live) sound.free_effects(mask);
    };
}

}  // namespace

void Engine::link_flow_host() {
    FlowLinks& fl = flow_host_.links();
    fl.profiler = &profiler_;
    fl.locale = &locale_;
    fl.files = &files_;
    fl.request_quit = [this] { loop_.request_quit(); };
    fl.set_world_paused = [this](bool paused) { loop_.set_world_paused(paused); };
    fl.settle_clock = [this] { loop_.settle_clock(); };
    // main_window_center 0x403a20 (game_init 0x401e70, Wurzel bei jedem Wechsel der Anzeige); Lage im Log.
    fl.center_window = [this] { window_.center(); };
    // Ton-Gerät: Wurzel Art 1 öffnet den Ton (sound_init_4f3ab0 vor "ROOT: Platman Init"), Art 2 schließt ihn
    // (0x55c290). Die Integration hängt audio::SoundSystem davor bzw. dahinter.
    fl.init_sound = [this] { open_audio(); };
    fl.close_sound = [this] { close_audio(); };
    fl.reload_fade_image = [this] {
        // GraphicsReload der Blende (Renderertabelle +0x7c): Bild neu anmelden, erst wenn GL bereit ist.
        if (renderer_.ready()) fade_texture_ = textures_.get_id(game::kFadeImagePath);
    };

    // FrontEndHost
    front_end_.links().settle_clock = [this] { loop_.settle_clock(); };
}

void Engine::link_services() {
    // Integration Welle 4: die Umsetzungen der Nachbarpakete hinter FrontEndHost und FlowHost.
    add_class_registrar([this](TaskKernel& k) { ui::frontend::register_front_end_class(k, front_end_); });
    link_front_end();
    connect_training_flag(front_end_, flow_host_);
    link_mission_host();
    link_flow_reload();
}

void Engine::link_front_end() {
    EngineFrontEndHost::Links& fe = front_end_.links();
    // Filme (Vorbereitung Welle 7): Ausgabe des Filmbildschirms 0x32.
    movies_ = std::make_unique<EngineMovieOutput>(files_, &textures_, &sound_);
    movies_->set_time_source(&loop_.time());  // Filmzeit aus den Ticks der Schleife (Karte 3472)
    fe.movie_output = [this]() -> ui::MovieOutput* { return movies_.get(); };
    fe.text = [this]() -> const ui::TextRenderer* { return fonts_.loaded() ? &fonts_ : nullptr; };
    fe.levels = [] { return mission::level_table(); };
    fe.training_levels = [] { return mission::training_levels(); };
    fe.make_screens = [this] { return make_screens(); };
    link_front_end_sound(fe, sound_, sound_live_);
    // Je Bild: Canvas beginnt nach Renderer::begin_frame (Ebene 0, Clip-Stapel leer).
    fe.canvas = [this]() -> ui::Canvas* {
        if (!renderer_.ready()) return nullptr;
        canvas_.begin_frame();
        return &canvas_;
    };
    // Welle 5: Tooltip am Mauszeiger und Ladegruppen der Effekte (0x4f4550, 0x4f4590 aus 0x52abf0). Seit Welle 6 ruft
    // das Front End load_effects und free_effects selbst (Ladegruppe 8), open_audio lädt nichts mehr vor.
    fe.set_tooltip = [this](std::string_view text) { cursor_.set_tooltip(text); };
    // Welle 6: nach write_platoon findet die Dateischicht den neuen Stand (Zwischenspeicher der Ordner leeren).
    fe.files_changed = [this] { files_.clear_cache(); };
    // Welle 7 (w7-ablauf): Ergebnis des letzten Einsatzes für die Nachbesprechung; jede Wahl eines Einsatzes setzt
    // 0x5bb1a4 der Wurzel (Training nach dem Sieg zurück in die Trainingsauswahl, 13.18).
    fe.last_mission_result = [this] { return mission_host_.last_result(); };
    // Integration Welle 9: --seed gilt auch für neue Züge (Abnahmeläufe über eine neue Kampagne wiederholbar).
    fe.random_seed = [this] { return command_line_.seed; };
    fe.image = [this](std::string_view path) { return textures_.get_id(path); };
    fe.menu_scripts = [this] { return menu_scripts_.get(); };
    fe.research = [this] { return &mods_.research; };
    fe.career_rules = [this] { return &mods_.career; };
    fe.equipment_rules = [this] { return &mods_.equipment; };
    fe.platoon_rules = [this] { return &mods_.platoon; };
    wire_options_page(fe);
}

std::unique_ptr<ui::ScreenHost> Engine::make_screens() {
    auto m =
        std::make_unique<ui::ScreenManager>(files_, [this](std::string_view path) { return textures_.get_id(path); });
    // Effekt-Lautstärke folgt der Blende der Bildschirme (fadeblank_message_403b00).
    m->set_volume_sink([this](float v) {
        if (sound_live_) sound_.set_master_fade(v);
    });
    const render::Display& d = renderer_.display();
    m->set_fade_rect(
        ui::RectF::xywh(0, 0, static_cast<float>(d.logical_width()), static_cast<float>(d.logical_height())));
    if (debug_) {
        // Debug-Schnittstelle (ui, click): die Verwaltung gehört dem Front-End-Task, der sie beim Wechsel in den
        // Einsatz abbaut; dann vergessen.
        ui::ScreenManager* raw = m.get();
        screens_ = raw;
        m->set_on_destroy([this, raw] {
            if (screens_ == raw) screens_ = nullptr;
        });
    }
    return m;
}

void Engine::link_mission_host() {
    EngineMissionHost::Links& ml = mission_host_.links();
    ml.levels = [] { return mission::level_table(); };
    ml.loading_frame = [this] { return loop_.loading_frame(); };
    ml.settle_clock = [this] { loop_.settle_clock(); };
    ml.set_world_paused = [this](bool paused) { loop_.set_world_paused(paused); };
    ml.add_phase = [this](Phase phase, PhaseFn fn) { return loop_.add_phase(phase, std::move(fn)); };
    ml.remove_phase = [this](uint32_t handle) { loop_.remove_phase(handle); };
    ml.set_input_receiver = [this](InputReceiver receiver) {
        log::info("Eingabe-Phase: %s", receiver ? "Einsatz" : "Front End");
        set_input_receiver(std::move(receiver));
    };
    ml.transition = [this] { return flow_ ? flow_->transition() : TaskId{}; };
    ml.log = [](std::string_view line) { log::info("%.*s", static_cast<int>(line.size()), line.data()); };
    ml.checkpoint = [this](std::string_view name) {
        profiler_.checkpoint("%.*s", static_cast<int>(name.size()), name.data());
    };
    // Welle 6 (w6-zusammenbau): Ladetexte über den Übergang, Schlussblende über die Blende der Wurzel, Eingabe im
    // Einsatz über den Eingabe-Task Klasse 2 (app/mission_host.h route_input).
    ml.kernel = &kernel_;
    ml.locale_text = [this](int line) { return std::string(locale_.line(line)); };
    ml.fade = [this] { return flow_ ? flow_->fade() : TaskId{}; };
    ml.input_task = [this]() -> input::InputTask* {
        return flow_ ? input::find_input_task(kernel_, flow_->input_task()) : nullptr;
    };
    ml.sampler = &input_;
    ml.display_size = [this](int& w, int& h) {
        const render::Display& d = renderer_.display();
        w = d.logical_width();
        h = d.logical_height();
    };
    register_mission_classes();
    ml.make_scene = [this](const mission::LevelEntry& level) { return make_mission_scene(level); };
}

void Engine::register_mission_classes() {
    // Integration Welle 5 (architektur.md 14, Verbindungen 1 und 2): Einsatz-Task Klasse 4, Eingabe-Task Klasse 2 und
    // die Szene des Einsatzes (Welt, Terrain, Kamera, Eingabe).
    add_class_registrar([this](TaskKernel& k) { mission::register_mission_class(k, mission_host_); });
    // Klasse 2: Zeigerbild und Tooltip gehen an den Mauszeiger. Die Bilder lädt load_surface bei "ROOT: Load Fonts"
    // (darum kein reload_graphics). Seit Welle 6 geht die Eingabe-Phase im Einsatz über InputTask::deliver (Sperre bei
    // Skriptfahrten der Kamera, Cursorbereich), im Front End weiter direkt an EngineFrontEndHost.
    add_class_registrar([this](TaskKernel& k) {
        input::InputTaskHooks hooks;
        hooks.cursor_shape = [this](int shape) { cursor_.set_shape(shape); };
        hooks.tooltip = [this](std::string_view text) { cursor_.set_tooltip(text); };
        input::register_input_task_class(k, std::move(hooks));
    });
}

std::unique_ptr<mission::MissionScene> Engine::make_mission_scene(const mission::LevelEntry& level) {
    // --sweep: Startzeile vor allem anderen dieses Einsatzes (Fehler zählen ab hier, auch beim Laden).
    if (sweep_) sweep_->mission_created(level.name);
    const MissionSceneServices s = mission_scene_services(level);
    // Szenenwechsel Front End <-> Einsatz: die eine Stelle für Sprünge (Karte 3472, Handbuch 28).
    loop_.time().jump(loop_.time().tick(), JumpReason::SceneChange);
    if (debug_) debug_->restart_watch();
    auto scene = std::make_unique<EngineMissionScene>(s, level, &active_scene_);
    // Tooltip des Front Ends ("Launch Team!") nicht in den Einsatz mitnehmen (Bruch Integration Welle 6: der Knopf
    // meldet beim Abbau kein Verlassen, der Text blieb am Zeiger stehen).
    cursor_.set_tooltip({});
    scene->attach(std::make_unique<MissionSystems>(*scene, mission_systems_services()));
    // --sweep: Zähler nach den Einhängern der Systeme in Phase E (Ereignisse des Ticks sind dann gesammelt).
    if (sweep_) hook_sweep(*scene);
    return scene;
}

MissionSceneServices Engine::mission_scene_services(const mission::LevelEntry& level) {
    MissionSceneServices s;
    s.files = &files_;
    s.renderer = &renderer_;
    s.terrain = terrain_.get();
    s.textures = [this](std::string_view path) { return textures_.get_id(path); };
    // Welle 6: Zug, Saat (13.12, je Einsatz neu), Freigabe der Texturen nach dem Ende.
    s.locale = &locale_;
    s.training = mission_host_.training();
    const SeedChoice seed = mission_seed(command_line_, std::time(nullptr));
    s.seed = seed.seed;
    s.seed_from_command_line = seed.from_command_line;
    // Vorbereitung Welle 9: fester Trupp (--platoon) und Kopf der Eingabeaufzeichnung (app/replay.h).
    s.platoon_path = command_line_.platoon_path;
    InputLogHeader h;
    h.level = std::string(level.name);
    h.seed = seed.seed;
    h.training = s.training;
    h.platoon = command_line_.platoon_path;
    h.area_width = renderer_.display().logical_width();
    h.area_height = renderer_.display().logical_height();
    replay_.mission_started(h);
    s.platoon = teleport_platoon_;
    s.released = [this] { purge_pending_ = true; };
    // Welle 7 (w7-ablauf): Ergebnis beim ersten Ausgang ungleich Running (vor Schlussblende und Abbau), Training
    // wie beim Anlegen (die Wahl kann beim Ende schon auf dem nächsten Einsatz stehen); Abbau der Szene an den
    // Durchlauf (Ladefehler).
    s.ended = [this](const EngineMissionScene& sc) {
        mission_host_.store_result(sc.runtime().result(sc.training()));
        // A restart keeps the squad of a jump, every other end drops it.
        if (sc.runtime().outcome() != mission::MissionOutcome::Restart) teleport_platoon_.reset();
    };
    s.closing = [this](const EngineMissionScene& sc) {
        if (!sc.started()) {  // the level did not load: the next mission is an ordinary one
            teleport_platoon_.reset();
            (void)flow_host_.take_teleported();
        }
        if (sweep_) sweep_->scene_closed(sc.started());
        replay_.mission_ended();  // --record schreibt die Aufzeichnung (app/replay.h)
    };
    return s;
}

// Integration Welle 6 (architektur.md 14, Verbindungen 1 bis 4): Einheiten, Bewegung, Waffen, Bugs, Skript, HUD, Ton
// des Einsatzes und Zeichnen der Einheiten an den Einhängestellen der Szene.
MissionSystemsServices Engine::mission_systems_services() {
    MissionSystemsServices ms;
    ms.files = &files_;
    ms.textures = &textures_;
    ms.sound = &sound_;
    ms.time = &loop_.time();
    ms.language_ext = std::string(game_data::language_ext(language_));
    ms.locale = &locale_;
    ms.renderer = &renderer_;
    ms.set_input_enabled = [this](bool on) { return mission_host_.set_input_enabled(on); };
    ms.input_enabled = [this] { return mission_host_.input_enabled(); };
    ms.capture_mouse = [this](bool on) { set_mouse_captured(on); };
    ms.cursor_shape = [this](int shape) { cursor_.set_shape(shape); };
    ms.particle_detail = settings_.options.level_18;
    ms.attack_move = [this] { return settings_.attack_move; };
    wire_mission_menu(ms);
    ms.dev = command_line_.dev;
    ms.mods = &mods_;
    ms.mod_image = [this](std::string_view path) { return mod_image(path); };
    ms.queue_previews = [this](std::span<const mods::ModDraw> draws, SoldierPreview::Soldiers soldiers) {
        preview_draws_ = draws;
        preview_soldiers_ = std::move(soldiers);
    };
    return ms;
}

// What the pause menu and the result screen of a mission need from the engine.
void Engine::wire_mission_menu(MissionSystemsServices& ms) {
    ms.set_world_paused = [this](bool on) { loop_.set_world_paused(on); };
    ms.set_tooltip = [this](std::string_view text) { cursor_.set_tooltip(text); };
    ms.volumes = [this] {
        const config::GameOptions& o = settings_.options;
        return ui::ingame::MenuVolumes{o.volume_effects, o.volume_music, o.volume_speech};
    };
    ms.set_volumes = [this](const ui::ingame::MenuVolumes& v) {
        config::GameOptions& o = settings_.options;
        o.volume_effects = v.effects;
        o.volume_music = v.music;
        o.volume_speech = v.speech;
        apply_volumes(v);
        save_settings_file();
        make_internal_menu();  // it holds its own copy of the settings
    };
    ms.result_screen = !sweep_;
}

void Engine::link_flow_reload() {
    FlowLinks& fl = flow_host_.links();
    // GraphicsReload der Wurzel (fonts_load_402dc0): nach einem Einsatz zuerst die Texturen des Einsatzes frei
    // (">Purging all texture data...", fn_4edb00 Destroy, direkt vor diesem Rundruf), dann die Oberfläche neu.
    fl.load_fonts = [this] {
        if (purge_pending_) purge_mission_textures();
        load_surface();
    };
    fl.level_index = [](std::string_view name) { return mission::level_index(mission::level_table(), name); };
    fl.set_sfx_volume = [this](float v) {
        if (sound_live_) sound_.set_master_fade(v);
    };
    fl.close_sound_streams = [this] {
        if (sound_live_) sound_.music_stop_all();
    };
}

}  // namespace restta::app
