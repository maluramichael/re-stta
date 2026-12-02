// app::Engine (app/engine.h).
#include "app/engine.h"

#include "app/screenshot.h"
#include "assets/b2d.h"
#include "audio/sound_tables.h"
#include "core/log.h"
#include "core/tone.h"
#include "game/fade.h"
#include "input/keyboard_layout.h"
#include "mission/level_table.h"
#include "ui/cursor_table.h"
#include "ui/frontend/front_end.h"
#include "ui/screen_manager.h"

#include <cstdlib>
#include <cstring>
#include <memory>

namespace restta::app {

namespace {

const char* event_name(platform::EventType t) {
    using platform::EventType;
    switch (t) {
    case EventType::Quit: return "Quit";
    case EventType::KeyDown: return "KeyDown";
    case EventType::KeyUp: return "KeyUp";
    case EventType::Text: return "Text";
    case EventType::MouseMove: return "MouseMove";
    case EventType::MouseDown: return "MouseDown";
    case EventType::MouseUp: return "MouseUp";
    case EventType::MouseWheel: return "MouseWheel";
    case EventType::FocusGained: return "FocusGained";
    case EventType::FocusLost: return "FocusLost";
    case EventType::Resized: return "Resized";
    case EventType::MouseDelta: return "MouseDelta";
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

}  // namespace

bool looks_like_game_dir(const std::string& dir) {
    const files::FileSystem fs(dir);
    return fs.is_dir("Locale") && fs.is_dir("units") && fs.is_dir("missions");
}

std::string find_game_dir(const std::string& data_dir) {
    if (!data_dir.empty()) return data_dir;
    const std::string exe = platform::exe_dir();
    if (looks_like_game_dir(exe)) return exe;
    if (const char* env = std::getenv("RESTTA_DATA"); env && *env && looks_like_game_dir(env)) return env;
    return platform::current_dir();
}

Engine::Engine(const CommandLine& command_line)
    : command_line_(command_line),
      game_dir_(find_game_dir(command_line.data_dir)),
      has_game_data_(looks_like_game_dir(game_dir_)),
      files_(game_dir_),
      textures_(files_, &gl_textures_),
      loop_(window_, kernel_, frame_timers_, ms_timers_, game_clock_),
      front_end_(files_, locale_),
      startup_(profiler_) {
    // ---------------------------------------------------------------- FlowHost
    FlowLinks& fl = flow_host_.links();
    fl.profiler = &profiler_;
    fl.locale = &locale_;
    fl.files = &files_;
    fl.request_quit = [this] { loop_.request_quit(); };
    fl.set_world_paused = [this](bool paused) { loop_.set_world_paused(paused); };
    fl.settle_clock = [this] { loop_.settle_clock(); };
    // Ton-Gerät: Wurzel Art 1 öffnet den Ton (sound_init_4f3ab0 vor "ROOT: Platman Init"), Art 2 schließt ihn
    // (0x55c290). Die Integration hängt audio::SoundSystem davor bzw. dahinter.
    fl.init_sound = [this] { open_audio(); };
    fl.close_sound = [this] { close_audio(); };
    fl.reload_fade_image = [this] {
        // GraphicsReload der Blende (Renderertabelle +0x7c): Bild neu anmelden, erst wenn GL bereit ist.
        if (renderer_.ready()) fade_texture_ = textures_.get_id(game::kFadeImagePath);
    };

    // ---------------------------------------------------------------- FrontEndHost
    front_end_.links().settle_clock = [this] { loop_.settle_clock(); };

    // ---------------------------------------------------------------- Hauptschleife
    loop_.set_event_sink([this](const platform::Event& e) { on_event(e); });
    loop_.add_phase(Phase::Input, [this](const FrameTime& t) { on_input(t); });
    // Zeichenebenen in dieser Reihenfolge (architektur.md 3; renderer.md 3.2).
    loop_.add_draw([this](const DrawTime&) {
        if (renderer_.ready()) renderer_.begin_frame();
    });
    loop_.add_draw([this](const DrawTime&) {
        // Oberfläche und HUD; danach wie am Ende eines Ansichtsknotens (view_draw 0x5363c0) alles abschicken, damit
        // die Blende darüber liegt (der HUD-Durchgang sortiert nach Textur, nicht nach Einreichung).
        if (!renderer_.ready()) return;
        if (front_end_.draw_surface()) {
            renderer_.flush(false);
            renderer_.flush_alpha();
            renderer_.flush_hud();
        }
    });
    loop_.add_draw([this](const DrawTime&) { draw_fade(); });
    loop_.add_draw([this](const DrawTime&) { draw_cursor(); });
    loop_.add_draw([this](const DrawTime&) {
        if (renderer_.ready()) renderer_.end_frame();
    });
    loop_.add_draw([this](const DrawTime& t) {
        if (wants_shot(command_line_, t.frame)) take_shot(t.frame);
    });
    loop_.add_draw([this](const DrawTime& t) {
        // Testschalter --click und --key: Ereignisse nach diesem Bild, die Eingabe sieht sie im nächsten Tick.
        if (command_line_.clicks.empty() && command_line_.keys.empty()) return;
        for (const platform::Event& e : scripted_events(command_line_, t.frame, renderer_.display())) {
            log_event("Testschalter: ", e);
            on_event(e);
        }
    });

    // ---------------------------------------------------------------- Startschritte
    startup_.set(StartStep::Settings, [this] { return load_settings(); });
    startup_.set(StartStep::CommandLine, [this] {
        for (const std::string& w : command_line_.warnings) log::warn("%s", w.c_str());
        const int last = last_scripted_frame(command_line_);
        if (command_line_.frames > 0 && last > command_line_.frames)
            log::warn("Testschalter planen bis Bild %d, --frames endet nach Bild %d", last, command_line_.frames);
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
            flow_ = std::make_unique<game::Flow>(kernel_, frame_timers_, game_clock_, flow_host_, o);
            return flow_.get();
        },
        registrars_, [this] { close_audio(); });
    startup_.set(StopStep::Display, [this] { close_graphics(); });

    link_services();
}

void Engine::link_services() {
    // Integration Welle 4: die Umsetzungen der Nachbarpakete hinter FrontEndHost und FlowHost.
    add_class_registrar([this](TaskKernel& k) { ui::frontend::register_front_end_class(k, front_end_); });

    EngineFrontEndHost::Links& fe = front_end_.links();
    fe.text = [this]() -> const ui::TextRenderer* { return fonts_.loaded() ? &fonts_ : nullptr; };
    fe.levels = [] { return mission::level_table(); };
    fe.training_levels = [] { return mission::training_levels(); };
    fe.make_screens = [this]() -> std::unique_ptr<ui::ScreenHost> {
        auto m = std::make_unique<ui::ScreenManager>(
            files_, [this](std::string_view path) { return textures_.get_id(path); });
        // Effekt-Lautstärke folgt der Blende der Bildschirme (fadeblank_message_403b00).
        m->set_volume_sink([this](float v) {
            if (sound_live_) sound_.set_master_fade(v);
        });
        const render::Display& d = renderer_.display();
        m->set_fade_rect(ui::RectF::xywh(0, 0, static_cast<float>(d.logical_width()),
                                         static_cast<float>(d.logical_height())));
        return m;
    };
    fe.play_effect = [this](int id) {
        if (sound_live_) sound_.play(id);
    };
    // Der Front-End-Kontext schließt vorher alle Ströme (sound_stream_close_all_4f5230 vor 0x4f5260 in 0x529c00).
    fe.play_music = [this](int track) {
        if (!sound_live_) return;
        const bool ok = sound_.music_play(track);
        log::info("Musik %d %s", track, ok ? "gestartet" : "nicht gestartet");
    };
    fe.stop_music = [this] {
        if (sound_live_) sound_.music_stop_all();
    };
    // Je Bild: Canvas beginnt nach Renderer::begin_frame (Ebene 0, Clip-Stapel leer).
    fe.canvas = [this]() -> ui::Canvas* {
        if (!renderer_.ready()) return nullptr;
        canvas_.begin_frame();
        return &canvas_;
    };

    FlowLinks& fl = flow_host_.links();
    fl.load_fonts = [this] { load_surface(); };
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
        log::info("Schriften: %s geladen", std::string(assets::font_file_path(ext)).c_str());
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

Engine::~Engine() { stop(); }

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
    return c;
}

int Engine::run() { return loop_.run(loop_config()); }

void Engine::stop() { startup_.stop(); }

void Engine::set_own_cursor(bool on) {
    own_cursor_ = on;
    if (!window_.is_open()) return;  // open_window setzt den Modus
    window_.set_cursor_mode(on ? platform::CursorMode::Hidden : platform::CursorMode::Normal);
    log::info("Systemzeiger %s", on ? "versteckt (eigener Zeiger der Oberfläche)" : "sichtbar");
}

bool Engine::load_settings() {
    if (command_line_.settings_path.empty() && !has_game_data_) {
        // Ohne Spielordner keine restta.ini irgendwo im Arbeitsverzeichnis anlegen.
        log::warn("Einstellungen: kein Spielordner, Vorgaben (keine %s angelegt)", config::kSettingsFile);
        return true;
    }
    settings_location_ = config::choose_settings_location(game_dir_, platform::user_config_dir(),
                                                          command_line_.settings_path, config::dir_writable);
    config::RegistrySource legacy;
    Diagnostics diag;
    settings_ = config::load_or_create_settings_at(settings_location_, legacy, &diag);
    log::info("Einstellungen: %s (%s)", settings_location_.path().c_str(),
              config::settings_place_name(settings_location_.place));
    for (const Diagnostic& d : diag) {
        if (d.line > 0) log::warn("Einstellungen, Zeile %d: %s (%s)", d.line, d.text.c_str(), d.code.c_str());
        else log::warn("Einstellungen: %s (%s)", d.text.c_str(), d.code.c_str());
    }
    // Anwenden (options_apply 0x402fe0): Benutzerauflösung für den Wechsel ins Spiel, Detailstufe der Texturen
    // (fn_4edb00 wie gfx::detail_flags). Ton und Lautstärken wendet das Tonsystem der Integration an.
    flow_host_.links().game_width = settings_.display.width;
    flow_host_.links().game_height = settings_.display.height;
    const gfx::DetailFlags detail = gfx::detail_flags(settings_.options.detail_10);
    if (detail.applies) textures_.set_low_res_effects(detail.effects_low_res);
    return true;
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
        log::info("Locale %.*s: %d Zeilen mit Text, davon %d aus %.*s", static_cast<int>(ext.size()), ext.data(),
                  locale_.filled_lines(), locale_.overlay_lines(),
                  static_cast<int>(game_data::kLocaleOverlayFile.size()), game_data::kLocaleOverlayFile.data());
    }
    for (const Diagnostic& d : diag) log::debug("Locale, Zeile %d: %s (%s)", d.line, d.text.c_str(), d.code.c_str());
}

bool Engine::open_window() {
    platform::WindowConfig wc;  // 640x480 wie das Front End (game_init 0x401e70)
    wc.fullscreen = command_line_.fullscreen || settings_.display.fullscreen;
    wc.activate = !command_line_.background;
    if (!window_.open(wc)) return false;  // Grund steht im Log
    const platform::GlInfo gl = window_.gl_info();
    log::info("OpenGL: %s | %s | %s", gl.vendor.c_str(), gl.renderer.c_str(), gl.version.c_str());
    log::info("OpenGL 2.0 (glCreateShader): %s", platform::gl_proc("glCreateShader") ? "da" : "fehlt");
    if (Status st = renderer_.init(window_); !st) {
        log::error("Renderer: %s", st.error().c_str());  // ohne OpenGL 2.1 geht nichts (architektur.md 9)
        return false;
    }
    // Anzeige für die Wurzel (Front End bzw. Benutzerauflösung über SPPD_Modify), erst mit laufendem Renderer.
    flow_host_.links().display = &renderer_.display();
    // Texturen des Spiels über das Register (texture_slot_load_10010f40 erst beim Zeichnen).
    renderer_.set_texture_resolver([this](render::TextureId id) -> render::GlTextureRef {
        if (!textures_.ensure_loaded(id)) return {};
        return render::GlTextureRef{render::GlTextureBackend::gl_name(textures_.backend_handle(id)),
                                    textures_.has_mipmaps(id)};
    });
    renderer_.set_texture_alpha_query([this](render::TextureId id) { return textures_.is_alpha(id); });
    if (own_cursor_) set_own_cursor(true);
    return true;
}

void Engine::open_audio() {
    // Ton-Gerät immer öffnen (Stille), Sinuston nur mit --tone. Kein Gerät ist kein Fehler: das Spiel läuft ohne Ton.
    // Beide Backends liefern Rate und Kanalzahl wie verlangt, nur die Puffergröße kann abweichen.
    if (!command_line_.sound_enabled()) {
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
    // Bis SoundSystem::init den Mischer eingestellt hat (Mixer::configure), liefert der Rückruf Stille; danach rendert
    // er den Mischer. Mit --tone überdeckt der Sinus die ersten 0,5 s.
    if (!audio_.open(want, [tone, ch, &left_frames, &live, &sound](int16_t* out, int frames) {
            if (live.load(std::memory_order_acquire)) {
                sound.mixer().render(out, frames);
            } else {
                std::memset(out, 0, static_cast<size_t>(frames) * ch * sizeof(int16_t));
            }
            const int left = left_frames.load();
            if (left <= 0) return;
            const int n = left < frames ? left : frames;
            tone->render(out, n, ch);
            left_frames -= n;
        })) {
        return;
    }
    if (command_line_.tone) tone_frames_ = want.rate / 2;

    const platform::AudioSpec spec = audio_.spec();
    audio::SoundConfig sc;
    sc.language_ext = std::string(game_data::language_ext(language_));
    sc.master = settings_.options.value_28;
    sc.sfx = settings_.options.volume_effects;
    sc.music = settings_.options.volume_music;
    sc.dialogue = settings_.options.volume_speech;
    Diagnostics diag;
    const Status st = sound_.init(files_, sc, spec.rate, spec.channels, &diag);
    for (const Diagnostic& d : diag) log::warn("Ton, Zeile %d: %s (%s)", d.line, d.text.c_str(), d.code.c_str());
    if (!st) {
        // Original: game_init scheitert ohne sounddef.txt. ABWEICHUNG: weiter ohne Tonsystem (Gerät bleibt still).
        log::error("Tonsystem: %s, weiter ohne Ton", st.error().c_str());
        return;
    }
    sound_live_.store(true, std::memory_order_release);
    // Effekte des Front Ends (sound_table_597c80_by_mask_4f4550(8) beim Anlegen von 0x22) gleich vorladen; play lädt
    // sonst beim ersten Abspielen nach.
    const int n = sound_.load_effects(audio::kFrontEndLoadMask);
    log::info("Tonsystem: %d Hz, %d Kanäle, %d Effekte der Ladegruppe 0x%x geladen", spec.rate, spec.channels, n,
              audio::kFrontEndLoadMask);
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
    // Solange der GL-Kontext lebt: erst die Texturen des Registers (Kennungen bleiben, unload_all), dann alles, was
    // das Backend noch hält, dann der Renderer, zuletzt das Fenster. Danach zeichnet niemand mehr; darum braucht
    // es hier kein GlBackend::invalidate_texture (der Renderer bietet es nur für eigene Hilfstexturen an).
    if (renderer_.ready()) {
        textures_.unload_all();
        gl_textures_.shutdown();
        renderer_.shutdown();
    }
    window_.close();
}

void Engine::on_event(const platform::Event& e) {
    log_event("Ereignis ", e);
    input_.on_event(e);
    // Esc beendet nur, solange kein Empfänger die Eingabe bekommt (ohne Front End); sonst gehört Esc den Menüs.
    if (e.type == platform::EventType::KeyDown && e.key == platform::Key::Escape && !input_receiver_ &&
        front_end_.input_count() == 0)
        loop_.request_quit();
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
    const input::InputFrame in = input_.end_tick(t.seconds);
    if (own_cursor_) cursor_.tick(in, static_cast<float>(t.seconds));
    const input::MouseFrame& m = in.mouse();
    if (m.pressed || m.released || !in.presses().empty())
        log::debug("Eingabe Tick %u: Maus gedrückt 0x%x losgelassen 0x%x gehalten 0x%x, %zu Tasten, Spielcursor %d,%d",
                   t.tick, static_cast<unsigned>(m.pressed), static_cast<unsigned>(m.released),
                   static_cast<unsigned>(m.buttons), in.presses().size(), m.x, m.y);
    if (input_receiver_) input_receiver_(in, static_cast<float>(t.seconds));
    else front_end_.deliver_input(in, static_cast<float>(t.seconds));
}

void Engine::draw_fade() {
    // Blende der Wurzel (debug_overlay_draw_403e30): nur in Modus 1 und 2, als letzte Ebene vor end_frame.
    if (!renderer_.ready() || !flow_) return;
    const game::FadeState* s = flow_->fade_state();
    if (!s || !game::fade_draws(*s)) return;
    if (fade_texture_ == render::kNoTexture) fade_texture_ = textures_.get_id(game::kFadeImagePath);
    const render::Display& d = renderer_.display();
    const auto quad = fade_overlay_quad(game::fade_overlay_alpha(*s), d.logical_width(), d.logical_height());
    renderer_.submit_screen_polygon(quad, fade_texture_);
    renderer_.flush_hud();  // vor dem Mauszeiger abschicken (der HUD-Durchgang bündelt nach Textur)
}

void Engine::draw_cursor() {
    // Eigene Ebene nach der Blende der Wurzel: Der Zeiger liegt auf Ebene 900 (Tabelle 0x560990, Eintrag 2) vor den
    // Bildschirmen (300) und ihrer Blende. Ob das Original den Zeiger auch über der Blende der Wurzel zeichnet, ist
    // offen (Bericht w4-zusammenbau); hier liegt er darüber, wo die Tiefe es zulässt.
    if (!renderer_.ready() || !own_cursor_ || !front_end_.links().canvas) return;
    cursor_.draw(canvas_);
    cursor_.draw_tooltip(canvas_, fonts_);
    renderer_.flush_hud();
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
    log::info("Bildschirmfoto Bild %llu: %s (%dx%d, %.2f s)", static_cast<unsigned long long>(frame), path.c_str(),
              w, h, platform::now_seconds() - t0);
}

}  // namespace restta::app
