// app::Engine (app/engine.h).
#include "app/engine.h"

#include "app/background.h"
#include "app/route_host.h"
#include "app/screenshot.h"
#include "assets/b2d.h"
#include "audio/sound_tables.h"
#include "core/log.h"
#include "core/tone.h"
#include "game/fade.h"
#include "input/input_task.h"
#include "input/keyboard_layout.h"
#include "mission/level_table.h"
#include "mission/mission_task.h"
#include "render/canvas_clip.h"
#include "render/scene_state.h"
#include "ui/cursor_table.h"
#include "ui/frontend/front_end.h"
#include "ui/screen_manager.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <memory>

namespace restta::app {

namespace {

const char* event_name(platform::EventType t) {
    using platform::EventType;
    switch (t) {
        case EventType::Quit:
            return "Quit";
        case EventType::KeyDown:
            return "KeyDown";
        case EventType::KeyUp:
            return "KeyUp";
        case EventType::Text:
            return "Text";
        case EventType::MouseMove:
            return "MouseMove";
        case EventType::MouseDown:
            return "MouseDown";
        case EventType::MouseUp:
            return "MouseUp";
        case EventType::MouseWheel:
            return "MouseWheel";
        case EventType::FocusGained:
            return "FocusGained";
        case EventType::FocusLost:
            return "FocusLost";
        case EventType::Resized:
            return "Resized";
        case EventType::MouseDelta:
            return "MouseDelta";
        case EventType::DisplayToggle:
            return "DisplayToggle";
    }
    return "?";
}

void log_event(const char* prefix, const platform::Event& e) {
    if (log::level() > log::Level::Debug) return;
    if (e.type == platform::EventType::MouseDelta) {
        log::debug("%sMouseDelta dx=%d dy=%d", prefix, e.dx, e.dy);
    } else {
        log::debug("%s%s key=0x%02x text=%u x=%d y=%d button=%u wheel=%d", prefix, event_name(e.type),
                   static_cast<unsigned>(e.key), e.codepoint, e.x, e.y, e.button, e.wheel);
    }
}

// Dateizugriff der Wiederholung (app/replay.h) über native Pfade: Schreiben wie Bildschirmfotos (write_native_file),
// Lesen am Stück mit der CRT.
ReplayControl::Links replay_links() {
    ReplayControl::Links l;
    l.write_file = [](const std::string& path, const std::string& text) {
        return write_native_file(path,
                                 std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(text.data()), text.size()));
    };
    l.read_file = [](const std::string& path) -> std::optional<std::string> {
        std::FILE* f = std::fopen(path.c_str(), "rb");
        if (!f) return std::nullopt;
        std::string text;
        char buf[4096];
        size_t n = 0;
        do {
            n = std::fread(buf, 1, sizeof buf, f);
            text.append(buf, n);
        } while (n == sizeof buf);
        std::fclose(f);
        return text;
    };
    return l;
}

}  // namespace

std::string find_game_dir(const std::string& data_dir) {
    if (!data_dir.empty()) return data_dir;
    std::string exe = platform::exe_dir();
    if (looks_like_game_dir(exe)) return exe;
    if (const char* env = std::getenv("RESTTA_DATA"); env && *env && looks_like_game_dir(env)) return env;
    return platform::current_dir();
}

Engine::Engine(const CommandLine& command_line)
    : command_line_(command_line),
      background_(command_line.background_requested() || background_mode()),
      game_dir_(find_game_dir(command_line.data_dir)),
      has_game_data_(looks_like_game_dir(game_dir_)),
      files_(game_dir_),
      textures_(files_, &gl_textures_),
      loading_(files_, [this](std::string_view path) { return textures_.get_id(path); }),
      loop_(window_, kernel_, frame_timers_, ms_timers_, game_clock_),
      front_end_(files_, locale_),
      startup_(profiler_),
      replay_(command_line, replay_links()) {
    // Hintergrundmodus (Handbuch 18, app/background.h): --background und --headless setzen RESTTA_BACKGROUND, damit
    // Kindprozesse ihn erben; die Wirkung setzt w9-anzeige um.
    if (command_line_.background_requested() && !platform::set_env(kBackgroundEnv, "1"))
        log::warn("Hintergrundmodus: %s nicht gesetzt", kBackgroundEnv);
    if (command_line_.dev) log::warn("Entwicklerbefehle an (--dev): kein Abnahmelauf");
    // Hilfen, die schon die Startschalter bedeuten (app/help_counter.h); benutzte Cheats kommen im Lauf dazu.
    helps_.add_from_command_line(command_line_);
    if (command_line_.showcase)
        showcase_ = std::make_unique<Showcase>(
            Showcase::Options{command_line_.showcase_sound, command_line_.showcase_hold, command_line_.speed_factor()});
    if (!command_line_.record_video_path.empty())
        recorder_ = std::make_unique<Recorder>(command_line_.record_video_path, 30);
    // FlowHost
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

    // Hauptschleife
    loop_.set_event_sink([this](const platform::Event& e) { on_window_event(e); });
    loop_.add_phase(Phase::Input, [this](const FrameTime& t) { on_input(t); });
    // Zeichenebenen in dieser Reihenfolge (architektur.md 3; renderer.md 3.2; app/mission_host.h DrawLayers).
    DrawLayers layers;
    layers.begin_frame = [this](const DrawTime&) {
        if (renderer_.ready()) renderer_.begin_frame();
    };
    layers.world = [this](const DrawTime& t) {
        // Welt des Einsatzes (Kartenobjekte, Terrain über render::SceneSink, später Modelle); die Szene schickt ihre
        // Durchgänge selbst ab (flush, flush_alpha), bevor die Oberfläche kommt.
        if (renderer_.ready()) mission_host_.draw_world(t);
    };
    layers.surface = [this](const DrawTime&) {
        // Oberfläche und HUD; danach wie am Ende eines Ansichtsknotens (view_draw 0x5363c0) alles abschicken, damit
        // die Blende darüber liegt (der HUD-Durchgang sortiert nach Textur, nicht nach Einreichung).
        if (!renderer_.ready()) return;
        if (front_end_.draw_surface()) {
            // HUD des Einsatzes auf demselben Canvas (Integration Welle 6, app/mission_systems.h).
            if (active_scene_ && active_scene_->extension() && fonts_.loaded())
                active_scene_->extension()->draw_surface(canvas_, fonts_);
            renderer_.flush(false);
            renderer_.flush_alpha();
            renderer_.flush_hud();
        }
    };
    layers.loading = [this](const DrawTime& t) { draw_loading_screen(t); };
    layers.fade = [this](const DrawTime&) { draw_fade(); };
    layers.cursor = [this](const DrawTime&) {
        draw_cursor();
        draw_internal_menu();
        draw_showcase_overlay();
    };
    layers.end_frame = [this](const DrawTime&) {
        if (renderer_.ready()) renderer_.end_frame();
    };
    layers.shot = [this](const DrawTime& t) {
        if (wants_shot(command_line_, t.frame)) take_shot(t.frame);
        // --shot-tick (Vorbereitung Welle 9): Bild nach dem Tick, je Tick höchstens einmal (die Schleife zeichnet im
        // Speed-Modus nach diesem Tick über LoopConfig::draw_wanted).
        if (t.tick != last_shot_tick_ && wants_shot_tick(command_line_, t.tick)) {
            last_shot_tick_ = t.tick;
            take_shot_tick(t.tick);
        }
        // -showcase-record: das ganze Fenster samt Rändern, je Tick einmal.
        if (recorder_ && recorder_->due(t.tick) && renderer_.ready()) {
            int w = 0, h = 0;
            const std::vector<uint8_t> rgb = renderer_.read_window_rgb(w, h);
            audio::Mixer* mixer = sound_live_ ? &sound_.mixer() : nullptr;
            if (!recorder_->capture({t.tick, w, h, rgb}, mixer)) loop_.request_quit();
        }
        // Anzeige je Bild (Mausfang, app/display_control.h): nur im laufenden Einsatz mit freier Eingabe.
        if (display_) {
            const bool playing = active_scene_ && active_scene_->started() && !loop_.world_paused() && !debug_;
            display_->frame(playing, renderer_.display().viewport());
        }
    };
    layers.scripted = [this](const DrawTime& t) {
        // Debug-Schnittstelle (nur mit --script oder --debug-dir): nach end_frame und vor dem swap, damit shot das
        // fertige Bild liest und texts die Texte genau dieses Bildes sieht.
        if (debug_) debug_->after_frame(t.frame);
        // Testschalter --click und --key: Ereignisse nach diesem Bild, die Eingabe sieht sie im nächsten Tick.
        if (command_line_.clicks.empty() && command_line_.keys.empty()) return;
        for (const platform::Event& e : scripted_events(command_line_, t.frame, renderer_.display())) {
            log_event("Testschalter: ", e);
            on_event(e);
        }
    };
    add_draw_layers([this](DrawFn fn) { return loop_.add_draw(std::move(fn)); }, layers);

    // Startschritte
    startup_.set(StartStep::Settings, [this] { return load_settings(); });
    startup_.set(StartStep::CommandLine, [this] {
        for (const std::string& w : command_line_.warnings) log::warn("%s", w.c_str());
        const int last = last_scripted_frame(command_line_);
        if (command_line_.frames > 0 && last > command_line_.frames)
            log::warn("Testschalter planen bis Bild %d, --frames endet nach Bild %d", last, command_line_.frames);
        // Debug-Schnittstelle: Skript lesen, Live-Ordner vorbereiten. Ohne lesbares Skript kein Start (Exit-Code 1).
        if (debug_ && !debug_->open()) return false;
        // --replay (Vorbereitung Welle 9, app/replay.h): Level, Saat und Zug aus dem Kopf der Aufzeichnung gehen vor
        // --mission, --seed und --platoon. Kaputte oder fehlende Datei: kein Start (Exit-Code 1).
        if (const Status st = replay_.load(); !st) {
            log::error("%s", st.error().c_str());
            return false;
        }
        if (const InputLogHeader* h = replay_.replay_header()) {
            command_line_.mission = h->level;
            command_line_.seed = h->seed;
            command_line_.platoon_path = h->platoon;
            // Integration Welle 9 (w9-schnappschuss): logische Fläche der Aufnahme wie --res, sonst entschiede
            // restta.ini (Treffertests der Maus hängen an der Fläche).
            if (h->area_width > 0 && h->area_height > 0) {
                command_line_.res_width = h->area_width;
                command_line_.res_height = h->area_height;
            }
            log::info("Wiederholung: %s, Saat %u, Zug %s", h->level.c_str(), h->seed,
                      h->platoon.empty() ? "Vorgabe" : h->platoon.c_str());
        }
        // --sweep zusammen mit --mission: Fehler (app/command_line.h), kein Start (Exit-Code 1).
        if (const Status st = check_sweep(command_line_); !st) {
            log::error("%s", st.error().c_str());
            return false;
        }
        // -showcase zusammen mit --headless: Fehler; Schalter des Schaufensters ohne -showcase: nur eine Warnung.
        if (const Status st = check_showcase(command_line_); !st) {
            log::error("%s", st.error().c_str());
            return false;
        }
        for (const std::string& w : showcase_orphans(command_line_)) log::warn("%s", w.c_str());
        // --sweep [N] (seit Welle 7, 13.19): erster Level wie --mission, die übrigen über den Neustart der Wurzel.
        if (command_line_.sweep > 0) {
            if (!start_sweep()) return false;
        } else if (!command_line_.mission.empty()) {
            // --mission NAME (seit Welle 6): Level und Training aus der Leveltabelle; unbekannt: kein Start (Exit 1).
            auto m = resolve_mission(command_line_.mission, mission::level_table(), mission::training_levels());
            if (!m) {
                log::error("%s", m.error().c_str());
                return false;
            }
            front_end_.preselect_mission(m->level->name, m->training);
            start_mission_ = true;
        }
        if (command_line_.seed) log::info("Startschalter --seed: Saat %u für jeden Einsatz", *command_line_.seed);
        return true;
    });
    startup_.set(StartStep::EngineInit, [this] {
        loop_.settle_clock();
        return true;
    });
    startup_.set(StartStep::Language, [this] {
        load_locale();
        return true;
    });
    startup_.set(StartStep::Window, [this] { return open_window(); });
    startup_.set(StartStep::Display, [this] {
        // game_init 0x401e70: Front End 640x480 (Flags 0x83), Fehlschlag nur im Log; Fenster zentrieren.
        if (!flow_host_.set_display_front_end()) log::error("Unable to reinitialise the driver!");
        flow_host_.center_window();
        return true;
    });
    connect_root(
        startup_, kernel_,
        [this]() -> game::Flow* {
            game::FlowOptions o;
            o.play_movies = !no_movies();
            o.start_mission = start_mission_;  // --mission: Wurzel startet ohne Front End in den Einsatz
            flow_ = std::make_unique<game::Flow>(kernel_, frame_timers_, game_clock_, flow_host_, o);
            return flow_.get();
        },
        registrars_, [this] { close_audio(); });
    startup_.set(StopStep::Display, [this] { close_graphics(); });

    link_services();
    if (command_line_.debug_interface()) open_debug();
}

void Engine::link_services() {
    // Integration Welle 4: die Umsetzungen der Nachbarpakete hinter FrontEndHost und FlowHost.
    add_class_registrar([this](TaskKernel& k) { ui::frontend::register_front_end_class(k, front_end_); });

    EngineFrontEndHost::Links& fe = front_end_.links();
    // Filme (Vorbereitung Welle 7): Ausgabe des Filmbildschirms 0x32.
    movies_ = std::make_unique<EngineMovieOutput>(files_, &textures_, &sound_);
    movies_->set_time_source(&loop_.time());  // Filmzeit aus den Ticks der Schleife (Karte 3472)
    fe.movie_output = [this]() -> ui::MovieOutput* { return movies_.get(); };
    fe.text = [this]() -> const ui::TextRenderer* { return fonts_.loaded() ? &fonts_ : nullptr; };
    fe.levels = [] { return mission::level_table(); };
    fe.training_levels = [] { return mission::training_levels(); };
    fe.make_screens = [this]() -> std::unique_ptr<ui::ScreenHost> {
        auto m = std::make_unique<ui::ScreenManager>(files_,
                                                     [this](std::string_view path) { return textures_.get_id(path); });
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
    };
    fe.play_effect = [this](int id) {
        if (!sound_live_) return;
        // Logzeile je Effekt des Front Ends (Knopfklick, Abnahme Meilenstein 4: "Effekt beim Klick abgespielt").
        const audio::Channel ch = sound_.play(id);
        log::info("Effekt %d %s", id, ch != audio::kNoChannel ? "abgespielt" : "nicht abgespielt");
    };
    // Der Front-End-Kontext schließt vorher alle Ströme (sound_stream_close_all_4f5230 vor 0x4f5260 in 0x529c00).
    fe.play_music = [this](int track) {
        if (!sound_live_) return;
        const bool ok = sound_.music_play(track);
        log::info("Musik %d %s", track, ok ? "gestartet" : "nicht gestartet");
    };
    fe.stop_music = [this] {
        if (!sound_live_) return;
        // Wie beim Schließen des Tons (close_audio): gelieferte Frames der laufenden Stücke ins Log, bevor das Front
        // End sie schließt (seit Welle 6 schließt es beim Ende von 0x22 selbst, close_audio sieht dann kein Stück
        // mehr).
        for (int track = 0; track < 30; ++track)
            if (sound_.music_active(track))
                log::info("Musik %d: %llu Frames geliefert", track,
                          static_cast<unsigned long long>(sound_.music_frames(track)));
        sound_.music_stop_all();
    };
    // Je Bild: Canvas beginnt nach Renderer::begin_frame (Ebene 0, Clip-Stapel leer).
    fe.canvas = [this]() -> ui::Canvas* {
        if (!renderer_.ready()) return nullptr;
        canvas_.begin_frame();
        return &canvas_;
    };
    // Welle 5: Tooltip am Mauszeiger und Ladegruppen der Effekte (0x4f4550, 0x4f4590 aus 0x52abf0). Seit Welle 6 ruft
    // das Front End load_effects und free_effects selbst (Ladegruppe 8), open_audio lädt nichts mehr vor.
    fe.set_tooltip = [this](std::string_view text) { cursor_.set_tooltip(text); };
    fe.load_effects = [this](uint32_t mask) {
        if (!sound_live_) return;
        const int n = sound_.load_effects(mask);
        log::info("Tonsystem: %d Effekte der Ladegruppe 0x%x geladen", n, mask);
    };
    fe.free_effects = [this](uint32_t mask) {
        if (sound_live_) sound_.free_effects(mask);
    };
    // Welle 6: nach write_platoon findet die Dateischicht den neuen Stand (Zwischenspeicher der Ordner leeren).
    fe.files_changed = [this] { files_.clear_cache(); };
    // Welle 7 (w7-ablauf): Ergebnis des letzten Einsatzes für die Nachbesprechung; jede Wahl eines Einsatzes setzt
    // 0x5bb1a4 der Wurzel (Training nach dem Sieg zurück in die Trainingsauswahl, 13.18).
    fe.last_mission_result = [this] { return mission_host_.last_result(); };
    // Integration Welle 9: --seed gilt auch für neue Züge (Abnahmeläufe über eine neue Kampagne wiederholbar).
    fe.random_seed = [this] { return command_line_.seed; };
    fe.image = [this](std::string_view path) { return textures_.get_id(path); };
    connect_training_flag(front_end_, flow_host_);

    // MissionHost (Klasse 4)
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
    ml.make_scene = [this](const mission::LevelEntry& level) -> std::unique_ptr<mission::MissionScene> {
        // --sweep: Startzeile vor allem anderen dieses Einsatzes (Fehler zählen ab hier, auch beim Laden).
        if (sweep_) sweep_->mission_created(level.name);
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
        {
            InputLogHeader h;
            h.level = std::string(level.name);
            h.seed = seed.seed;
            h.training = s.training;
            h.platoon = command_line_.platoon_path;
            h.area_width = renderer_.display().logical_width();
            h.area_height = renderer_.display().logical_height();
            replay_.mission_started(h);
        }
        s.released = [this] { purge_pending_ = true; };
        // Welle 7 (w7-ablauf): Ergebnis beim ersten Ausgang ungleich Running (vor Schlussblende und Abbau), Training
        // wie beim Anlegen (die Wahl kann beim Ende schon auf dem nächsten Einsatz stehen); Abbau der Szene an den
        // Durchlauf (Ladefehler).
        s.ended = [this](const EngineMissionScene& sc) {
            mission_host_.store_result(sc.runtime().result(sc.training()));
        };
        s.closing = [this](const EngineMissionScene& sc) {
            if (sweep_) sweep_->scene_closed(sc.started());
            replay_.mission_ended();  // --record schreibt die Aufzeichnung (app/replay.h)
        };
        // Szenenwechsel Front End <-> Einsatz: die eine Stelle für Sprünge (Karte 3472, Handbuch 28).
        loop_.time().jump(loop_.time().tick(), JumpReason::SceneChange);
        if (debug_) debug_->restart_watch();
        auto scene = std::make_unique<EngineMissionScene>(s, level, &active_scene_);
        // Tooltip des Front Ends ("Launch Team!") nicht in den Einsatz mitnehmen (Bruch Integration Welle 6: der Knopf
        // meldet beim Abbau kein Verlassen, der Text blieb am Zeiger stehen).
        cursor_.set_tooltip({});
        // Integration Welle 6 (architektur.md 14, Verbindungen 1 bis 4): Einheiten, Bewegung, Waffen, Bugs, Skript,
        // HUD, Ton des Einsatzes und Zeichnen der Einheiten an den Einhängestellen der Szene.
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
        wire_mission_menu(ms);
        ms.dev = command_line_.dev;
        ms.mods = &mods_;
        scene->attach(std::make_unique<MissionSystems>(*scene, std::move(ms)));
        // --sweep: Zähler nach den Einhängern der Systeme in Phase E (Ereignisse des Ticks sind dann gesammelt).
        if (sweep_) hook_sweep(*scene);
        return scene;
    };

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

void Engine::load_surface() {
    // fonts_load_402dc0 bei "ROOT: Load Fonts"; die Zeigerbilder (load_cursor_sprites_47a190) und der Tooltip-Rahmen
    // (tooltip_boxes_load_47a2a0) gehören im Original zum Zeigerverwalter (Klasse 2), hier zur selben Stelle.
    if (!has_game_data_) {
        log::warn("Schriften: kein Spielordner");
        return;
    }
    const ui::TextureLookup lookup = [this](std::string_view path) { return textures_.get_id(path); };
    const std::string_view ext = game_data::language_ext(language_);
    Diagnostics diag;
    if (const Status st = fonts_.load(files_, ext, lookup, &diag); !st) {
        log::error("Schriften: %s", st.error().c_str());
    } else {
        log::info("Schriften: %s geladen", fonts_.file().c_str());
    }
    for (const Diagnostic& d : diag) log::warn("Schriften: %s (%s)", d.text.c_str(), d.code.c_str());

    cursor_.load(lookup);
    Diagnostics cd;
    if (auto common = assets::load_b2d(files_, ui::kTooltipB2dPath, &cd)) {
        cursor_.load_tooltip_frame(*common, lookup);
    } else {
        log::warn("Mauszeiger: %s, Tooltip ohne Rahmen", common.error().c_str());
    }
    for (const Diagnostic& d : cd) log::debug("Mauszeiger, Zeile %d: %s (%s)", d.line, d.text.c_str(), d.code.c_str());
    set_own_cursor(true);
}

Engine::~Engine() {
    stop();
    // Eigene Logsenke des Durchlaufs (start_sweep) vor dem Zähler freigeben.
    if (own_log_sink_) log::set_sink(nullptr, nullptr);
}

bool Engine::start() {
    log::info("restta, Spielordner %s", game_dir_.c_str());
    if (!has_game_data_) log::warn("Kein Spielordner (Locale, units, missions fehlen), weiter ohne Daten");
    StartupOptions o;
    o.no_movies = no_movies();
    o.cbugeye = command_line_.cbugeye;
    o.root_from_flow = true;
    return startup_.start(o);
}

LoopConfig Engine::loop_config() const {
    LoopConfig c;
    c.vsync = settings_.display.vsync && !command_line_.no_vsync;
    c.max_fps = settings_.display.max_fps;
    c.max_frames = command_line_.frames;
    c.max_ticks = command_line_.ticks;
    // Speed-Modus (Vorbereitung Welle 9, 13.41 und 13.42; Umsetzung in der Schleife w9-zeitraffer).
    c.speed = command_line_.speed_factor();
    c.headless = command_line_.headless;
    // Das Schaufenster treibt das Skript auch bei Tempo 1 je Tick (feste Schritte: der sichtbare Lauf verhält sich wie
    // der unsichtbare, Handbuch 31) und kann das Tempo mit den Tasten ändern, darum gelten die Rückrufe von Anfang an.
    if (command_line_.speed_mode() || showcase_) {
        c.draw_wanted = [this](uint64_t tick) {
            return recorder_ || wants_shot_tick(command_line_, tick) || (debug_ && debug_->wants_draw());
        };
        c.after_tick = [this](uint64_t tick) {
            if (debug_) debug_->after_tick(tick);
        };
    }
    if (command_line_.speed_mode()) c.vsync = false;
    return c;
}

int Engine::run() {
    int code = loop_.run(loop_config());
    const bool recorded = !recorder_ || recorder_->finish();
    if (sweep_) {
        // --sweep: nach der Schleife keine Meldungen mehr (Abbau beim Herunterfahren); Exit-Code des Durchlaufs.
        sweep_->halt();
        code = sweep_->exit_code(code);
    }
    // Läufe mit Skript nennen ihre Hilfen am Ende (Handbuch 30: jede verbliebene Hilfe zählt, Ziel null).
    if (debug_ || showcase_) {
        sync_cheats();
        log::info("%s", helps_.summary().c_str());
    }
    // Debug-Schnittstelle: quit CODE, Fehler im Skript (3) oder Skript nicht fertig (4) bestimmen den Exit-Code.
    if (debug_) code = debug_->finish(code);
    return code == 0 && !recorded ? 1 : code;
}

void Engine::stop() {
    startup_.stop();
}

void Engine::set_own_cursor(bool on) {
    own_cursor_ = on;
    if (!window_.is_open()) return;  // open_window setzt den Modus
    window_.set_cursor_mode(on ? platform::CursorMode::Hidden : platform::CursorMode::Normal);
    log::info("Systemzeiger %s", on ? "versteckt (eigener Zeiger der Oberfläche)" : "sichtbar");
}

void Engine::set_mouse_captured(bool on) {
    mouse_captured_ = on;
    apply_mouse_capture();
}

void Engine::apply_mouse_capture() {
    if (!window_.is_open() || background_) return;  // a hidden window never takes the mouse of the desktop
    const platform::CursorMode free = own_cursor_ ? platform::CursorMode::Hidden : platform::CursorMode::Normal;
    const bool menu = menu_ && menu_->is_open();
    window_.set_cursor_mode(mouse_captured_ && !menu ? platform::CursorMode::Captured : free);
}

bool Engine::load_settings() {
    if (command_line_.settings_path.empty() && !has_game_data_) {
        // Ohne Spielordner keine restta.ini irgendwo im Arbeitsverzeichnis anlegen.
        log::warn("Einstellungen: kein Spielordner, Vorgaben (keine %s angelegt)", config::kSettingsFile);
        return true;
    }
    // Hintergrundmodus (13.45): restta.ini nur mit --settings lesen und schreiben, sonst Vorgaben im Speicher.
    if ((background_ || showcase_) && command_line_.settings_path.empty()) {
        // Auch das Schaufenster liest und schreibt restta.ini nie (Handbuch 31).
        log::info("Einstellungen: %s ohne --settings, Vorgaben (keine %s)",
                  showcase_ ? "Schaufenster" : "Hintergrundmodus", config::kSettingsFile);
    } else {
        settings_location_ = config::choose_settings_location(game_dir_, platform::user_config_dir(),
                                                              command_line_.settings_path, config::dir_writable);
        config::RegistrySource legacy;
        Diagnostics diag;
        settings_ = config::load_or_create_settings_at(settings_location_, legacy, &diag);
        log::info("Einstellungen: %s (%s)", settings_location_.path().c_str(),
                  config::settings_place_name(settings_location_.place));
        for (const Diagnostic& d : diag) {
            if (d.line > 0)
                log::warn("Einstellungen, Zeile %d: %s (%s)", d.line, d.text.c_str(), d.code.c_str());
            else
                log::warn("Einstellungen: %s (%s)", d.text.c_str(), d.code.c_str());
        }
    }
    // Anwenden (options_apply 0x402fe0): Benutzerauflösung für den Wechsel ins Spiel, Detailstufe der Texturen
    // (fn_4edb00 wie gfx::detail_flags). Ton und Lautstärken wendet das Tonsystem der Integration an.
    // Startfenster ohne eigene Wahl: größtes ganzes Vielfaches von 640x480 (nur dieser Lauf, gespeichert wird nichts).
    if (!background_ && !command_line_.headless && !command_line_.showcase && !command_line_.res_width &&
        settings_.display.width == config::kMinWidth && settings_.display.height == config::kMinHeight) {
        const int scale = platform::fitting_scale(config::kMinWidth, config::kMinHeight);
        if (const auto size = auto_start_size(settings_.display, command_line_, background_, scale)) {
            command_line_.res_width = size->first;
            command_line_.res_height = size->second;
            log::info("Anzeige: Startfenster ohne eigene Größe, Faktor %d (%dx%d)", scale, size->first, size->second);
        }
    }
    const config::DisplaySettings shown = effective_display(settings_.display, command_line_);  // mit --res
    flow_host_.links().game_width = shown.width;
    flow_host_.links().game_height = shown.height;
    const gfx::DetailFlags detail = gfx::detail_flags(settings_.options.detail_10);
    if (detail.applies) textures_.set_low_res_effects(detail.effects_low_res);
    set_save_root();
    load_active_mods();
    return true;
}

void Engine::set_save_root() {
    // Entscheidung 13.14: eigene Spielstände (platoons/) mit --settings neben der Einstellungsdatei (nie in den
    // Spielordner), sonst im Spielordner, wenn beschreibbar, sonst im Benutzerordner. Dieser Ort ist die erste Wurzel
    // der Dateischicht: eigene Stände werden zuerst gelesen, und write_all schreibt nur dorthin. Die Referenzen auf
    // files_ (Texturregister, Front End, Ladebildschirm) bleiben gültig, nur der Inhalt wird neu gesetzt.
    std::string settings_dir = command_line_.settings_path.empty() ? std::string() : settings_location_.dir;
    // Schaufenster ohne --settings: eigener Ordner im Benutzerordner. Der Lauf speichert Platz 1 und schreibt
    // inplay.plt; im Spielordner überschriebe er den Zug der Kampagne, die der Projektinhaber spielt.
    // An autopilot route without --settings (started from the launcher) writes every slot: own folder as well.
    const bool route = !command_line_.script_path.empty() && is_route_path(command_line_.script_path);
    if (!route && !(command_line_.autopilot_from.empty() && command_line_.autopilot_to.empty()))
        log::warn("-autopilot-from und -autopilot-to wirken nur mit einer Route (--script tests/playthrough)");
    if ((showcase_ || route) && settings_dir.empty() && !platform::user_config_dir().empty()) {
        platform::make_dir(platform::user_config_dir());  // ein Ordner je Aufruf: erst restta, dann showcase
        settings_dir = platform::user_config_dir() + (showcase_ ? "showcase/" : "autopilot/");
        platform::make_dir(settings_dir);
    }
    const SaveRoot root = choose_save_root(game_dir_, platform::user_config_dir(), settings_dir, config::dir_writable);
    front_end_.set_save_root(root);
    if (root.place == SavePlace::UserDir) {
        const char* local = std::getenv("LOCALAPPDATA");
        const int n = take_virtual_store_saves(game_dir_, local ? local : "", root.dir);
        if (n > 0) log::info("Spielstände: %d aus dem VirtualStore übernommen", n);
    }
    if (root.place != SavePlace::GameDir) {
        files_ = files::FileSystem(root.dir);
        files_.add_root(game_dir_);
    }
    log::info("Spielstände: platoons/ unter %s (%s), zuerst gelesen", root.dir.c_str(), save_place_name(root.place));
}

// Datenmods (docs/modding.md): mods/ neben der Exe bzw. --mods. Unbeaufsichtigte Läufe (--sweep, -showcase,
// --record, --replay) bleiben ohne Mods, solange --mods sie nicht ausdrücklich verlangt.
void Engine::load_active_mods() {
    mods_ = {};
    const bool unattended = command_line_.sweep > 0 || command_line_.showcase || !command_line_.record_path.empty() ||
                            !command_line_.replay_path.empty();
    if (command_line_.no_mods || (unattended && command_line_.mods_dir.empty())) return;
    const std::string dir = command_line_.mods_dir.empty() ? platform::exe_dir() + "mods" : command_line_.mods_dir;
    const auto language = game_data::language_from_ext(settings_.language).value_or(game_data::Language::English);
    mods_ = mods::load_mods(dir, std::string(game_data::language_ext(language)));
    mods::apply_mods(mods_, files_);
    mods::log_mods(mods_);
}

// Spielstände für den Reiter Saves des internen Menüs: platoons/*.plt außer den Dateien der Kampagne (inplay.plt) und
// des Trainings (training.plt). Löschen geht über die Fundstelle in der Dateischicht (eigener Ordner oder Spielordner).
SaveList Engine::save_list() {
    SaveList saves;
    for (const std::string& name : files_.list("platoons")) {
        if (name.size() < 4 || !files::iequals(std::string_view(name).substr(name.size() - 4), ".plt") ||
            files::iequals(name, "inplay.plt") || files::iequals(name, "training.plt"))
            continue;
        saves.names.push_back(name);
    }
    saves.remove = [this](const std::string& name) {
        const auto path = files_.find("platoons/" + name);
        const bool ok = path && platform::remove_file(*path);
        files_.clear_cache();
        return ok;
    };
    return saves;
}

void Engine::purge_mission_textures() {
    // fn_4edb00 Destroy: ">Purging all texture data..." (die Zeile schreibt der Einsatz-Task) und Texturen frei beim
    // Renderer (SPPD_PurgeTextures, gfx::TextureRegistry::purge: alle Kennungen ungültig, die nächste ist wieder 1).
    // Danach lädt der Rundruf GraphicsReload der Wurzel Schriften, Zeiger und Blende neu (load_surface,
    // reload_fade_image); der Ladebildschirm baut seinen Bildschirm beim nächsten Übergang neu.
    purge_pending_ = false;
    if (!renderer_.ready()) return;
    const size_t n = textures_.size();
    loading_.clear();
    textures_.purge();
    fade_texture_ = render::kNoTexture;
    // GlBackend merkt sich gebundene Texturen; freigegebene GL-Namen können neu vergeben werden.
    renderer_.restore_gl_state();
    log::info("Texturen des Einsatzes frei: %zu Kennungen verworfen", n);
}

const world::CameraView* Engine::mission_view() const {
    return active_scene_ ? active_scene_->last_view() : nullptr;
}

uint64_t Engine::log_errors() const {
    if (debug_) return debug_->log_errors();
    return own_log_sink_ ? log_errors_.count() : 0;
}

bool Engine::start_sweep() {
    // Fehlerzeilen zählen: Der Log hat genau eine Senke. Mit Debug-Schnittstelle hält sie DebugConsole (zählt selbst),
    // sonst setzt die Engine eine eigene (freigegeben im Destruktor).
    if (!debug_) {
        log::set_sink(&LogErrorCounter::sink, &log_errors_);
        own_log_sink_ = true;
    }
    SweepHooks h;
    h.errors = [this] { return log_errors(); };
    h.select = [this](const SweepLevel& l) { front_end_.preselect_mission(l.name, l.training, "Durchlauf"); };
    h.quit = [this] { loop_.request_quit(); };
    sweep_ = std::make_unique<Sweep>(sweep_levels(mission::level_table(), mission::training_levels()),
                                     command_line_.sweep, std::move(h));
    if (!sweep_->start()) return false;
    // Wie --mission: Wurzel ohne Front End und ohne Filme (game/flow.h FlowOptions::start_mission).
    start_mission_ = true;
    return true;
}

void Engine::hook_sweep(EngineMissionScene& scene) {
    // Ende der Phase E je Tick (erst nach dem Entsperren durch die Wurzel, also ab dem ersten Tick des Einsatzes).
    // Den Ausgang der Steuerung liest der Durchlauf aus MissionStatus (Phase D), damit ein Sieg oder eine Niederlage
    // des Skripts vor N Ticks ebenfalls mit Neustart endet, bevor der Einsatz-Task ihn sieht.
    EngineMissionScene* sc = &scene;
    scene.runtime().add(MissionStage::E, [this, sc](const FrameTime&) {
        if (!sweep_) return;
        MissionRuntime& rt = sc->runtime();
        if (rt.end_requested()) return;
        if (sweep_->tick(rt.units, rt.events, rt.status.outcome, sc->nav_query()))
            rt.request_end(mission::MissionOutcome::Restart);
    });
}

void Engine::load_locale() {
    // Sprache über die Endung (locale_find_by_ext 0x401960), nicht über einen Index: config ordnet eng, ger, fre, spa,
    // die Sprachtabelle 0x5ac3d0 eng, ger, spa, fre. Unbekannt: Englisch wie das Original.
    language_ = game_data::language_from_ext(settings_.language).value_or(game_data::Language::English);
    front_end_.set_language(language_);
    input_.set_layout(input::layout_from_locale_index(static_cast<int>(language_)));
    const std::string_view ext = game_data::language_ext(language_);
    if (!has_game_data_) {
        log::warn("Locale: kein Spielordner, leere Tabelle");
        return;
    }
    Diagnostics diag;
    auto r = game_data::load_locale(files_, language_, &diag);
    if (!r) {
        // Original: bt_fatal "[LOCALE]: Can't open locale file!!" (0x401760). ABWEICHUNG: weiter mit leerer Tabelle.
        log::error("Locale %.*s: %s, weiter mit leerer Tabelle", static_cast<int>(ext.size()), ext.data(),
                   r.error().c_str());
        locale_ = game_data::LocaleTable{};
    } else {
        locale_ = r.take();
        for (const auto& [line, content] : mods_.texts) locale_.set_line(line, content);
        log::info("Locale %.*s: %d Zeilen mit Text, davon %d aus %.*s", static_cast<int>(ext.size()), ext.data(),
                  locale_.filled_lines(), locale_.overlay_lines(),
                  static_cast<int>(game_data::kLocaleOverlayFile.size()), game_data::kLocaleOverlayFile.data());
    }
    for (const Diagnostic& d : diag) log::debug("Locale, Zeile %d: %s (%s)", d.line, d.text.c_str(), d.code.c_str());
}

bool Engine::open_window() {
    // Größe aus --res bzw. restta.ini (Vorgabe 640x480 wie das Front End, game_init 0x401e70), im Hintergrund ohne
    // Aktivierung, kopflos nur der GL-Kontext (13.42); den Modus stellt DisplayControl ein.
    if (!window_.open(start_window_config(settings_.display, command_line_, background_))) return false;
    // Anzeige (Vorbereitung Welle 9, app/display_control.h): Modus, Alt+Enter, Mausfang; Umsetzung w9-anzeige.
    DisplayControl::Links dl;
    dl.window = &window_;
    dl.background = background_ || command_line_.debug_interface() || showcase_;  // kein Mausfang, kein Alt+Enter
    if (!background_ && !settings_location_.file.empty()) {
        dl.save = [this](const config::DisplaySettings& d) {
            settings_.display = d;
            files::FileSystem dir(settings_location_.dir);
            if (!config::save_settings(dir, settings_location_.file, settings_))
                log::warn("Einstellungen: %s nicht geschrieben", settings_location_.path().c_str());
        };
    }
    display_ = std::make_unique<DisplayControl>(std::move(dl));
    // Internes Menü (Handbuch 37): nie im Hintergrund, mit Skript, Aufzeichnung oder Wiederholung (Handbuch 18, 30).
    make_internal_menu();
    display_->apply_start(settings_.display, command_line_);
    display_->attach_display(renderer_.display());  // Skalierung und Ränder dieses Laufs
    // "display shot PFAD": das Fenster samt Rändern (shot liest nur die logische Fläche).
    display_->set_window_shot([this](std::string_view path) -> std::optional<std::string> {
        if (!debug_ || !renderer_.ready()) return std::nullopt;
        int w = 0, h = 0;
        const std::vector<uint8_t> rgb = renderer_.read_window_rgb(w, h);
        std::string native = debug_->resolve_path(path);
        if (!write_png_file(native, w, h, rgb)) return std::nullopt;
        return native;
    });
    const platform::GlInfo gl = window_.gl_info();
    log::info("OpenGL: %s | %s | %s", gl.vendor.c_str(), gl.renderer.c_str(), gl.version.c_str());
    log::info("OpenGL 2.0 (glCreateShader): %s", platform::gl_proc("glCreateShader") ? "da" : "fehlt");
    if (const Status st = renderer_.init(window_); !st) {
        log::error("Renderer: %s", st.error().c_str());  // ohne OpenGL 2.1 geht nichts (architektur.md 9)
        return false;
    }
    // Anzeige für die Wurzel (Front End bzw. Benutzerauflösung über SPPD_Modify), erst mit laufendem Renderer.
    flow_host_.links().display = &renderer_.display();
    // Texturen des Spiels über das Register (texture_slot_load_10010f40 erst beim Zeichnen).
    renderer_.set_texture_resolver(texture_resolver());
    renderer_.set_texture_alpha_query([this](render::TextureId id) { return textures_.is_alpha(id); });
    // Terrain des Einsatzes: eigener GL-Teil neben dem Renderer, gleicher Texturrückruf (architektur.md 10).
    terrain_ = std::make_unique<render::TerrainRenderer>(renderer_);
    terrain_->set_texture_resolver(texture_resolver());
    if (own_cursor_) set_own_cursor(true);
    return true;
}

void Engine::open_audio() {
    // Aufnahme: kein Gerät, den Mischer liest app/recorder.h je Tick. --nosound und --headless gelten dafür nicht.
    if (recorder_) {
        start_sound(kRecordAudioRate, 2);
        return;
    }
    // Ton-Gerät immer öffnen (Stille), Sinuston nur mit --tone. Kein Gerät ist kein Fehler: das Spiel läuft ohne Ton.
    // Beide Backends liefern Rate und Kanalzahl wie verlangt, nur die Puffergröße kann abweichen.
    // Schaufenster ohne -showcase-sound: wie kopflos ohne Gerät, damit der sichtbare Lauf dieselben Takte hat wie der
    // unsichtbare (Handbuch 31: sonst kein Ton).
    if (!command_line_.sound_enabled() || command_line_.headless || (showcase_ && !command_line_.showcase_sound)) {
        log::info("Ton aus (Startschalter)");
        return;
    }
    // Mischrate aus der Option +0x20 wie sound_init_4f3ab0, Stereo.
    platform::AudioSpec want;
    want.rate = audio::sound_rate_for_quality(settings_.options.sound_quality);
    auto tone = std::make_shared<SineTone>(440.0, want.rate);
    const int ch = want.channels;
    std::atomic<int>& left_frames = tone_frames_;
    std::atomic<bool>& live = sound_live_;
    audio::SoundSystem& sound = sound_;
    // Hintergrundmodus (13.45): mischen wie sonst, damit Zählungen und Logzeilen gleich bleiben, Ausgabe stumm.
    const bool silent = background_;
    // Bis SoundSystem::init den Mischer eingestellt hat (Mixer::configure), liefert der Rückruf Stille; danach rendert
    // er den Mischer. Mit --tone überdeckt der Sinus die ersten 0,5 s.
    if (!audio_.open(want, [tone, ch, silent, &left_frames, &live, &sound](int16_t* out, int frames) {
            if (live.load(std::memory_order_acquire)) {
                sound.mixer().render(out, frames);
            } else {
                std::memset(out, 0, static_cast<size_t>(frames) * ch * sizeof(int16_t));
            }
            const int left = left_frames.load();
            if (left > 0) {
                const int n = left < frames ? left : frames;
                tone->render(out, n, ch);
                left_frames -= n;
            }
            if (silent) std::memset(out, 0, static_cast<size_t>(frames) * ch * sizeof(int16_t));
        })) {
        return;
    }
    if (command_line_.tone) tone_frames_ = want.rate / 2;

    const platform::AudioSpec spec = audio_.spec();
    start_sound(spec.rate, spec.channels);
}

void Engine::start_sound(int rate, int channels) {
    audio::SoundConfig sc;
    sc.language_ext = std::string(game_data::language_ext(language_));
    sc.master = settings_.options.value_28;
    sc.sfx = settings_.options.volume_effects;
    sc.music = settings_.options.volume_music;
    sc.dialogue = settings_.options.volume_speech;
    if (recorder_) sc.master /= 2;  // Aufnahme: bei voller Lautstärke übersteuert der Mix (Musik plus Waffen)
    Diagnostics diag;
    const Status st = sound_.init(files_, sc, rate, channels, &diag);
    for (const Diagnostic& d : diag) log::warn("Ton, Zeile %d: %s (%s)", d.line, d.text.c_str(), d.code.c_str());
    if (!st) {
        // Original: game_init scheitert ohne sounddef.txt. ABWEICHUNG: weiter ohne Tonsystem (Gerät bleibt still).
        log::error("Tonsystem: %s, weiter ohne Ton", st.error().c_str());
        return;
    }
    sound_live_.store(true, std::memory_order_release);
    // Die Effekte des Front Ends (Ladegruppe 8) lädt seit Welle 6 der Front-End-Task selbst beim Anlegen von 0x22 und
    // gibt sie beim Beenden frei (w6-oberflaeche, sound_table_597c80_by_mask_4f4550(8), 0x52aef9); das Vorladen hier
    // entfällt (Integration Welle 6: sonst zweimal geladen und nach dem Freigeben des Front Ends nicht mehr gezählt).
    log::info("Tonsystem: %d Hz, %d Kanäle, gestartet", rate, channels);
}

void Engine::close_audio() {
    // Erst das Gerät (danach ruft der Ton-Thread nichts mehr), dann das Tonsystem (architektur.md 6, w4-ton).
    if (sound_live_) {
        for (int track = 0; track < 30; ++track) {
            if (!sound_.music_active(track)) continue;
            log::info("Musik %d: %llu Frames geliefert", track,
                      static_cast<unsigned long long>(sound_.music_frames(track)));
        }
    }
    audio_.close();
    sound_live_.store(false, std::memory_order_release);
    if (sound_.ready()) sound_.shutdown();
}

void Engine::close_graphics() {
    display_.reset();  // gibt einen Mausfang frei, solange das Fenster lebt
    // Solange der GL-Kontext lebt: erst die Texturen des Registers (Kennungen bleiben, unload_all), dann alles, was
    // das Backend noch hält, dann der Renderer, zuletzt das Fenster. Danach zeichnet niemand mehr; darum braucht
    // es hier kein GlBackend::invalidate_texture (der Renderer bietet es nur für eigene Hilfstexturen an).
    loading_.clear();
    if (renderer_.ready()) {
        // Puffer und Shader des Terrains, solange der GL-Kontext lebt (der Einsatz gibt sie beim Beenden der Wurzel
        // schon frei; hier für den Fall, dass er noch lebt).
        if (terrain_) terrain_->release();
        textures_.unload_all();
        gl_textures_.shutdown();
        renderer_.shutdown();
    }
    window_.close();
}

void Engine::on_event(const platform::Event& e) {
    log_event("Ereignis ", e);
    // Anzeige zuerst (Vorbereitung Welle 9): Alt+Enter verbraucht sie, Klicks schärfen den Mausfang.
    if (display_ && display_->on_event(e)) return;
    if (menu_event(e)) return;
    input_.on_event(e);
    // Esc beendet nur, solange kein Empfänger die Eingabe bekommt (ohne Front End); sonst gehört Esc den Menüs.
    if (e.type == platform::EventType::KeyDown && e.key == platform::Key::Escape && !input_receiver_ &&
        front_end_.input_count() == 0)
        loop_.request_quit();
}

// Die Menütaste (MenuKey, Vorgabe F10) öffnet und schließt das interne Menü; solange es offen ist, steht der Einsatz
// und das Menü bekommt Tasten und Mausklicks (ein Klick darf nicht in das Spiel dahinter gehen). Geänderte
// Einstellungen gehen sofort in restta.ini.
bool Engine::menu_event(const platform::Event& e) {
    if (!menu_) return false;
    const bool was_open = menu_->is_open();
    bool used = false;
    if (e.type == platform::EventType::KeyDown) {
        if (e.repeat && e.key == menu_->key()) return true;
        used = menu_->on_key(e.key);
    } else if (was_open && (e.type == platform::EventType::MouseDown || e.type == platform::EventType::MouseUp ||
                            e.type == platform::EventType::MouseWheel)) {
        used = true;
    } else if (was_open && e.type == platform::EventType::KeyUp) {
        used = true;
    }
    if (menu_->is_open() != was_open) {
        if (menu_->is_open()) {
            menu_paused_before_ = loop_.world_paused();
            loop_.set_world_paused(true);
        } else {
            loop_.set_world_paused(menu_paused_before_);
        }
        if (mouse_captured_) apply_mouse_capture();
    }
    if (const auto next = menu_->take_changes(settings_)) {
        settings_ = *next;
        save_settings_file();
    }
    return used;
}

void Engine::make_internal_menu() {
    menu_ = std::make_unique<InternalMenu>(
        settings_,
        MenuMode{.developer = command_line_.dev,
                 .allowed = !background_ && !showcase_ && !command_line_.debug_interface() &&
                            command_line_.record_path.empty() && command_line_.replay_path.empty()},
        save_list());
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
        if (sound_live_) {
            sound_.set_sfx(v.effects);
            sound_.set_music(v.music);
            sound_.set_dialogue(v.speech);
        }
        save_settings_file();
        make_internal_menu();  // it holds its own copy of the settings
    };
    ms.result_screen = !sweep_;
}

void Engine::save_settings_file() {
    if (settings_location_.file.empty()) return;
    files::FileSystem dir(settings_location_.dir);
    if (!config::save_settings(dir, settings_location_.file, settings_))
        log::warn("Einstellungen: %s nicht geschrieben", settings_location_.path().c_str());
}

void Engine::draw_internal_menu() {
    if (!menu_ || !menu_->is_open() || !renderer_.ready() || !fonts_.loaded()) return;
    const render::Display& d = renderer_.display();
    menu_->draw(canvas_, fonts_, d.logical_width(), d.logical_height());
    renderer_.flush_hud();
}

// Ereignisse des echten Fensters. Im Schaufenster ändern sie den Lauf nicht (Handbuch 31): Esc beendet, "+" und "-"
// ändern das Tempo, Schließen und Fokus gehen durch, alles andere fällt weg. Die Ereignisse des Skripts und der
// Testschalter laufen nicht hierher, sondern direkt in on_event.
void Engine::on_window_event(const platform::Event& e) {
    if (!showcase_) {
        on_event(e);
        return;
    }
    const ShowcaseInput in = showcase_input(e, command_line_.showcase_sound);
    switch (in) {
        case ShowcaseInput::Quit:
            log::info("Schaufenster: Esc, Ende");
            loop_.request_quit();
            return;
        case ShowcaseInput::Drop:
            return;
        case ShowcaseInput::Faster:
        case ShowcaseInput::Slower:
            if (const std::optional<int> speed = showcase_->on_input(in)) {
                loop_.set_speed(*speed);
                log::info("Schaufenster: Tempo %s", showcase_speed_text(*speed).c_str());
            }
            return;
        case ShowcaseInput::Pass:
            break;
    }
    on_event(e);
}

// Das Skript will enden (quit). Im Schaufenster steht erst "fertig, Hilfen: n" etwa 10 Sekunden da (mit -showcase-hold
// bleibt das Fenster offen); der Exit-Code des Skripts gilt trotzdem (DebugConsole::finish).
void Engine::request_end() {
    if (!showcase_) {
        loop_.request_quit();
        return;
    }
    sync_cheats();
    log::info("Schaufenster: fertig, %s", helps_.summary().c_str());
    showcase_->finish(platform::now_seconds(), debug_ ? debug_->exit_code().value_or(0) : 0);
}

// Entwicklerbefehle, die der Autopilot benutzt hat, stehen als Logzeile "Entwicklerbefehl: teleport|god ..." im Log.
void Engine::sync_cheats() {
    if (!command_line_.dev || !debug_) return;
    for (const char* name : {"teleport", "god"})
        if (debug_->log_contains(std::string("Entwicklerbefehl: ") + name + " ")) helps_.add_cheat(name);
}

void Engine::draw_showcase_overlay() {
    if (!renderer_.ready() || !fonts_.loaded()) return;
    if (recorder_ && !video_step_.empty()) {
        const std::string place =
            active_scene_ ? "Mission " + std::string(active_scene_->level().name) : std::string("Menu");
        const std::vector<std::string> lines{place, video_step_};
        if (debug_) fonts_.set_observer({});
        const render::Display& d = renderer_.display();
        draw_showcase_lines(canvas_, fonts_, lines, {d.logical_width(), d.logical_height(), true});
        if (debug_) fonts_.set_observer([this](const ui::DrawnText& t) { debug_->record_text(t); });
        renderer_.flush_hud();
    }
    if (!showcase_) return;
    if (showcase_->quit_due(platform::now_seconds())) {
        log::info("Schaufenster: Ende nach 10 s");
        loop_.request_quit();
        return;
    }
    sync_cheats();
    showcase_->set_mission(active_scene_ ? std::string(active_scene_->level().name) : std::string());
    const std::vector<std::string> lines = showcase_->overlay(helps_.count());
    // Die Einblendung gehört nicht zu den Texten des Spiels: der Befehl texts und waitfor text sollen sie nie sehen.
    if (debug_) fonts_.set_observer({});
    const render::Display& d = renderer_.display();
    draw_showcase_lines(canvas_, fonts_, lines, {d.logical_width(), d.logical_height()});
    if (debug_) fonts_.set_observer([this](const ui::DrawnText& t) { debug_->record_text(t); });
    renderer_.flush_hud();
}

void Engine::on_input(const FrameTime& t) {
    // Spielcursor in logischen Pixeln der Spielfläche, Fensterpunkte über den Briefkasten der Anzeige
    // (eingabe.md 3.3; Cursorbereich wie set_4_fields_2ac_533820 0x533820, im Front End 0, 0, 640, 480).
    const render::Display& d = renderer_.display();
    input_.set_cursor_area(input::Rect{0, 0, d.logical_width(), d.logical_height()});
    const render::DisplayRect v = d.viewport();
    const input::Rect letterbox{v.x, v.y, v.width, v.height};
    input_.set_view(d.window_width(), d.window_height(), &letterbox);

    if (sound_live_) sound_.update();  // Rückmeldungen des Mischers je Tick
    // Aufzeichnung bzw. Wiederholung im Einsatz (Vorbereitung Welle 9, app/replay.h; Umsetzung w9-schnappschuss).
    const input::InputFrame in =
        replay_.filter(input_.end_tick(t.seconds), active_scene_ != nullptr && active_scene_->started(), t.tick);
    if (own_cursor_) cursor_.tick(in, static_cast<float>(t.seconds));
    const input::MouseFrame& m = in.mouse();
    if (m.pressed || m.released || !in.presses().empty())
        log::debug("Eingabe Tick %u: Maus gedrückt 0x%x losgelassen 0x%x gehalten 0x%x, %zu Tasten, Spielcursor %d,%d",
                   t.tick, static_cast<unsigned>(m.pressed), static_cast<unsigned>(m.released),
                   static_cast<unsigned>(m.buttons), in.presses().size(), m.x, m.y);
    if (input_receiver_) {
        // Kopie: der Einsatz darf im Rückruf seinen letzten Eingabe-Griff abmelden, das setzt input_receiver_ neu.
        const InputReceiver receiver = input_receiver_;
        receiver(in, t);
    } else {
        front_end_.deliver_input(in, static_cast<float>(t.seconds));
    }
}

void Engine::draw_loading_screen(const DrawTime& t) {
    // Ladebildschirm 0x3b (Zeichenrückruf ui_draw_progress_panel_52c760), solange der Übergang der Wurzel lebt: nach
    // der Oberfläche, vor der Blende der Wurzel, die ihn ein- und ausblendet. Läuft auch in MainLoop::loading_frame
    // (frame_step_402410), dort mit dem Fortschritt aus TransitionFlagA/B.
    if (!renderer_.ready()) return;
    const TaskId id = flow_ ? flow_->transition() : TaskId{};
    const game::TransitionState* s = flow_ ? game::transition_state(kernel_, id) : nullptr;
    const bool was = loading_.active();
    const bool now = loading_.update(s, id, fonts_.loaded() ? &fonts_ : nullptr);
    if (now != was) {
        log::info("Ladebildschirm %s (Bild %llu)", now ? "an" : "aus", static_cast<unsigned long long>(t.frame));
    }
    if (!now) return;
    const render::Display& d = renderer_.display();
    canvas_.begin_frame();
    loading_.draw(canvas_, d.logical_width(), d.logical_height());
    renderer_.flush(false);
    renderer_.flush_alpha();
    renderer_.flush_hud();
}

void Engine::draw_fade() {
    // Blende der Wurzel (debug_overlay_draw_403e30): nur in Modus 1 und 2, als letzte Ebene vor end_frame.
    if (!renderer_.ready() || !flow_) return;
    const game::FadeState* s = flow_->fade_state();
    if (!s || !game::fade_draws(*s)) return;
    if (fade_texture_ == render::kNoTexture) fade_texture_ = textures_.get_id(game::kFadeImagePath);
    const render::Display& d = renderer_.display();
    // Tiefe der Wurzelansicht: debug_overlay_draw_403e30 ruft msg_35fff_404040 (Tabelle 0x560990, Eintrag 1, Schlüssel
    // 1000) und zeichnet über quad_submit_53a900 in deren Tiefe, also vor HUD (310, 320) und Bildschirmen (300). Ein
    // festes z = 1.0 lag in der Einsatzansicht auf der Nahebene (Tiefe 0.2) hinter dem HUD und blendete es nicht mit.
    constexpr int kRootLayer = 1000;
    const float z = render::depth_to_screen_z(render::derive_terms(renderer_.view()), render::layer_depth(kRootLayer));
    const auto quad = fade_overlay_quad(game::fade_overlay_alpha(*s), d.logical_width(), d.logical_height(), z);
    renderer_.submit_screen_polygon(quad, fade_texture_);
    renderer_.flush_hud();  // vor dem Mauszeiger abschicken (der HUD-Durchgang bündelt nach Textur)
}

void Engine::draw_cursor() {
    // Eigene Ebene nach der Blende der Wurzel: Der Zeiger liegt auf Ebene 900 (Tabelle 0x560990, Eintrag 2) vor den
    // Bildschirmen (300) und ihrer Blende. Ob das Original den Zeiger auch über der Blende der Wurzel zeichnet, ist
    // offen (Bericht w4-zusammenbau); hier liegt er darüber, wo die Tiefe es zulässt.
    if (!renderer_.ready() || !own_cursor_ || mouse_captured_ || !front_end_.links().canvas) return;
    cursor_.draw(canvas_);
    cursor_.draw_tooltip(canvas_, fonts_);
    renderer_.flush_hud();
}

void Engine::take_shot_tick(uint64_t tick) {
    if (!renderer_.ready()) return;
    const render::Display& d = renderer_.display();
    const int w = d.logical_width(), h = d.logical_height();
    const std::vector<uint8_t> rgb = renderer_.read_logical_rgb();
    const std::string path = platform::exe_dir() + "restta_shot_t" + std::to_string(tick) + ".png";
    if (!write_png_file(path, w, h, rgb)) {
        log::error("Bildschirmfoto Tick %llu: nicht geschrieben", static_cast<unsigned long long>(tick));
        return;
    }
    log::info("Bildschirmfoto Tick %llu: %s (%dx%d)", static_cast<unsigned long long>(tick), path.c_str(), w, h);
    const std::string line = mission_stats_line(loop_.frames());
    if (!line.empty()) log::info("%s", line.c_str());
}

void Engine::take_shot(uint64_t frame) {
    if (!renderer_.ready()) return;
    const double t0 = platform::now_seconds();
    const render::Display& d = renderer_.display();
    const int w = d.logical_width(), h = d.logical_height();
    // Fläche am Stück (Renderer::read_logical_rgb, seit Vorbereitung Welle 5); gleiche Pixelwahl wie
    // read_logical_pixel, das capture_rgb Pixel für Pixel las (7 bis 10 s je Foto).
    const std::vector<uint8_t> rgb = renderer_.read_logical_rgb();
    const std::string path = write_shot(platform::exe_dir(), frame, w, h, rgb);
    if (path.empty()) {
        log::error("Bildschirmfoto Bild %llu: nicht geschrieben", static_cast<unsigned long long>(frame));
        return;
    }
    log::info("Bildschirmfoto Bild %llu: %s (%dx%d, %.2f s)", static_cast<unsigned long long>(frame), path.c_str(), w,
              h, platform::now_seconds() - t0);
    // Im Einsatz: Zählungen des Bildes (architektur.md 14 Verbindungen 4).
    const std::string line = mission_stats_line(frame);
    if (!line.empty()) log::info("%s", line.c_str());
}

std::string Engine::mission_stats_line(uint64_t frame) const {
    const EngineMissionScene* s = active_scene_;
    if (!s || !s->started()) return {};
    const MissionSceneStats& st = s->stats();
    const render::FrameStats& rs = renderer_.stats();
    char buf[1024];
    std::snprintf(buf, sizeof buf,
                  "Einsatz %s, Bild %llu (Tick %llu): Terrain %u sichtbare Kacheln, %u gezeichnet, %u Aufrufe, %u "
                  "Dreiecke; Kartenobjekte %u gezeichnet, %u verworfen, %u Polygone, Himmel %s; Renderer im Bild %u "
                  "Polygone, %u ganz weggeschnitten; Kamera Ziel (%.1f, %.1f, %.1f) Abstand %.1f",
                  s->map_name().c_str(), static_cast<unsigned long long>(frame),
                  static_cast<unsigned long long>(st.frame_tick), st.visible_tiles, st.terrain.tiles, st.terrain.draws,
                  st.terrain.triangles, st.world.instances_drawn, st.world.instances_culled, st.world.polygons,
                  st.world.sky ? "ja" : "nein", rs.polygons, rs.culled, static_cast<double>(st.pose.target.x),
                  static_cast<double>(st.pose.target.y), static_cast<double>(st.pose.target.z),
                  static_cast<double>(st.pose.distance));
    return buf;
}

render::TextureResolver Engine::texture_resolver() {
    return [this](render::TextureId id) -> render::GlTextureRef {
        if (!textures_.ensure_loaded(id)) return {};
        return render::GlTextureRef{render::GlTextureBackend::gl_name(textures_.backend_handle(id)),
                                    textures_.has_mipmaps(id)};
    };
}

}  // namespace restta::app
