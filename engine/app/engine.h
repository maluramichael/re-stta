// app::Engine: besitzt die Dienste für die ganze Laufzeit, baut sie in der Startreihenfolge auf (app/startup.h,
// start-schleife.md 3.1) und beim Beenden umgekehrt ab (architektur.md 6). Subsysteme bekommen Referenzen auf genau
// die Dienste, die sie brauchen, nie die ganze Engine.
//
// Stand Welle 4 (w4-zusammenbau): Dateien, Einstellungen (restta.ini, Ort nach Entscheidung 13.6), Locale, Fenster,
// Renderer mit Texturregister und GL-Texturbackend, Ton-Gerät, Eingabe-Abtastung, Task-Kern, Zeitgeber, Spiel-Uhr,
// Hauptschleife, Profiler, Startablauf, Ablaufsteuerung (game/flow.h, Wurzel mit Blende und Übergang) über
// EngineFlowHost, FrontEndHost der Engine. Die Oberfläche der Nachbarpakete (Front-End-Klasse 0x22, ScreenManager,
// Schrift, Canvas-Adapter, Mauszeiger, Tonsystem) steckt die Integration über add_class_registrar, front_end().links(),
// flow_host().links() und set_own_cursor ein.
//
// Integration Welle 4 (link_services in engine.cpp): Klasse 0x22 (ui::frontend::register_front_end_class), Schrift
// ui::FontSet (geladen bei "ROOT: Load Fonts", zusammen mit den Zeigerbildern und dem Tooltip-Rahmen), Zeichenfläche
// render::CanvasRenderer, Bildschirmverwaltung ui::ScreenManager, Leveltabelle mission::level_table(), Mauszeiger
// ui::MouseCursor (Systemzeiger versteckt) und audio::SoundSystem am Ton-Gerät (Effekte, Musik, Lautstärke der
// Blenden). Der Mauszeiger ist eine eigene Ebene nach der Blende der Wurzel.
//
// Startschritte (Einhänger der Engine, sonst gilt die Vorgabe aus app/startup.cpp):
//   Settings     restta.ini lesen bzw. anlegen (config::choose_settings_location, load_or_create_settings_at);
//                Registry nur lesend und nur ohne restta.ini (13.4)
//   CommandLine  Warnungen der Startschalter ins Log; Startschalter überschreiben Einstellungen für diesen Lauf
//   EngineInit   Uhr beruhigen (frame_stats_warmup 0x533f50 am Ende von engine_init 0x533910)
//   Language     Locale in der Sprache der Einstellungen (0x401700, 0x401a70); Fehler: Log, leere Tabelle, weiter
//   Window       Fenster 640x480 (create_main_window 0x401fe0), danach Renderer (OpenGL 2.1); scheitert eins, endet
//                der Start mit Exit-Code ungleich 0 (architektur.md 9)
//   Display      Front End 640x480 über den FlowHost, Fenster zentrieren (game_init 0x401e70)
//   RootStart    Ablaufsteuerung anlegen, Klassen eintragen, Wurzel anlegen (connect_root); alle ROOT-Marken und die
//                Zeilen "Video übersprungen" schreibt die Wurzel, genau einmal
// Herunterfahren: Root beendet die Wurzel und schließt das Ton-Gerät; Display gibt Texturen, Renderer und Fenster frei
// (in dieser Reihenfolge, solange der GL-Kontext lebt).
//
// Welle 5 (w5-zusammenbau): EngineMissionHost (app/mission_host.h) setzt mission::MissionHost um (Wahl des Einsatzes
// aus dem Front End, loading_frame, Eingabe-Empfänger, Welt-Phasen, Zeichenebene Welt); der Ladebildschirm 0x3b
// erscheint, solange der Übergang der Wurzel lebt (LoadingLayer); das Fenster wird über platform::Window::center
// zentriert (FlowLinks::center_window); Tooltip und Ladegruppen des FrontEndHost gehen an Mauszeiger und Tonsystem.
// Integration Welle 5 (architektur.md 14, Verbindungen; link_services in engine.cpp): Klasse 4 über
// mission::register_mission_class(kernel, mission_host()), Klasse 2 über input::register_input_task_class(kernel) mit
// Zeigerbild und Tooltip am Mauszeiger, Szene app::EngineMissionScene (app/mission_scene.h) über
// mission_host().links().make_scene, render::TerrainRenderer als Mitglied (angelegt nach Renderer::init, Freigabe in
// close_graphics vor Renderer::shutdown). Die Eingabe-Phase geht über set_input_receiver (EngineMissionHost); seit
// Welle 6 reicht der Einsatz sie dort über input::InputTask::deliver weiter (route_input).
//
// Je Tick (Phase::Input): InputSampler::end_tick mit dem Cursorbereich der logischen Fläche und dem Briefkasten der
// Anzeige, der InputFrame geht an genau einen Empfänger (set_input_receiver, Vorgabe: das Front End; der Einsatz
// schaltet über EngineMissionHost::add_input auf sich und mit dem letzten remove zurück).
// Je Bild (add_draw_layers, in dieser Reihenfolge): Renderer::begin_frame, Welt (EngineMissionHost::draw_world, die
// Zeichner des Einsatzes), Oberfläche (FrontEndHost-Zeichner auf dem Canvas der Integration, danach Flush wie am Ende
// eines Ansichtsknotens), Ladebildschirm des Übergangs (ui::LoadingScreen, danach Flush), Blende der Wurzel
// (fadeblank.ppm, nur wenn game::fade_draws), Mauszeiger samt Tooltip, Renderer::end_frame, Bildschirmfoto (--shot),
// Ereignisse der Testschalter (--click, --key). Dieselben Ebenen zeichnet MainLoop::loading_frame beim Laden.
//
// Welle 6 (w6-zusammenbau): --mission NAME wählt den Einsatz vor dem Anlegen der Wurzel (EngineFrontEndHost::
// preselect_mission) und startet die Wurzel ohne Front End (game::FlowOptions::start_mission); --seed N gibt jedem
// Einsatz dieselbe Saat (sonst die Uhrzeit, mission_seed). EngineMissionHost bekommt Kern, Locale, Blende und den
// Eingabe-Task: Ladetexte über den Übergang, Schlussblende, Tick ohne Pause, Eingabe im Einsatz über
// InputTask::deliver. Eigene Spielstände nach 13.14 (set_save_root: erste Wurzel der Dateischicht, Ziel von
// EngineFrontEndHost::write_platoon). Nach dem Ende eines Einsatzes gibt die Engine beim GraphicsReload der Wurzel die
// Texturen frei (purge_mission_textures) und lädt die Oberfläche neu. Die Szene (app/mission_scene.h) hat Einhänge-
// stellen je Ladeschritt, Phase und Zeichnen; mission_scene() und mission_view() sind für die Integration und die
// Klickziele (world: hier, unit: aus w6-einsatzeinheiten).
//
// Debug-Schnittstelle (3.12., app/debug_console.h): nur mit --script oder --debug-dir. Dann hängt die Engine einen
// Beobachter an die Schrift (Befehl texts), merkt sich die Bildschirmverwaltung des Front Ends (ui, click), setzt die
// Logsenke (waitfor log) und ruft je Bild in der Ebene der Testschalter DebugConsole::after_frame (nach end_frame, vor
// dem swap: shot liest das fertige Bild). Die Befehle der Engine stehen in app/debug_engine.cpp. Ohne die Schalter gibt
// es nichts davon.
//
// Welle 7 (w7-ablauf): Ergebnis jedes Einsatzes (MissionSceneServices::ended -> EngineMissionHost::store_result) geht
// über EngineFrontEndHost::Links::last_mission_result an das Front End; jede Wahl eines Einsatzes setzt 0x5bb1a4 der
// Wurzel (connect_training_flag), damit ein Sieg im Training in die Trainingsauswahl führt (13.18). --sweep [N]
// (app/sweep.h, 13.19): Startschritt CommandLine legt den Durchlauf an und wählt den ersten Level wie --mission;
// make_scene schreibt die Startzeile und hängt in Phase E der Szene den Zähler ein (nach N Ticks
// MissionRuntime::request_end(Restart), der nächste Level ist dann schon gewählt); der Abbau der Szene meldet
// Ladefehler; run() liefert den Exit-Code des Durchlaufs. Fehlerzeilen zählt die Debug-Konsole bzw. ohne sie eine
// eigene Logsenke (LogErrorCounter).
#pragma once

#include "app/command_line.h"
#include "app/debug_console.h"
#include "app/display_control.h"
#include "app/flow_host.h"
#include "app/front_end_host.h"
#include "app/game_dir.h"
#include "app/help_counter.h"
#include "app/internal_menu.h"
#include "app/loop.h"
#include "app/mission_host.h"
#include "app/mission_scene.h"
#include "app/mission_systems.h"
#include "app/movie_output.h"
#include "app/performance.h"
#include "app/recorder.h"
#include "app/replay.h"
#include "app/route_states.h"
#include "app/showcase.h"
#include "app/soldier_preview.h"
#include "app/startup.h"
#include "app/sweep.h"
#include "app/teleport.h"
#include "audio/sound_system.h"
#include "config/settings.h"
#include "core/files.h"
#include "core/frame_clock.h"
#include "core/profile.h"
#include "core/tasks.h"
#include "core/timers.h"
#include "game/flow.h"
#include "game_data/locale.h"
#include "gfx/texture_registry.h"
#include "input/input_frame.h"
#include "mods/menu_scripts.h"
#include "mods/mod_set.h"
#include "platform/platform.h"
#include "render/canvas_renderer.h"
#include "render/gl_texture_backend.h"
#include "render/renderer.h"
#include "ui/cursor.h"
#include "ui/screen_manager.h"
#include "ui/text.h"

#include <atomic>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace restta::app {

// Die Reihenfolge der Mitglieder ist die Reihenfolge des Aufbaus (architektur.md 6), keine Füllbytes-Ordnung.
class Engine {  // NOLINT(clang-analyzer-optin.performance.Padding)
public:
    // Empfänger des InputFrame je Tick (Front End oder Einsatz) mit der Zeit des Ticks (app/mission_host.h).
    using InputReceiver = app::InputReceiver;

    explicit Engine(const CommandLine& command_line);
    ~Engine();  // ruft stop()
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;
    Engine(Engine&&) = delete;
    Engine& operator=(Engine&&) = delete;

    // Startablauf. false: ein Schritt ist gescheitert (Log), Exit-Code ungleich 0.
    bool start();
    // Hauptschleife mit den Grenzen aus Startschaltern und Einstellungen. Rückgabe: Exit-Code.
    int run();
    // Herunterfahren (einmalig, auch nach gescheitertem Start).
    void stop();

    // Einstellungen der Schleife: Startschalter (--frames, --ticks, --novsync) vor restta.ini ([Display] VSync,
    // MaxFps).
    LoopConfig loop_config() const;

    // Einhänger für die Integration
    // Klasse beim Kern eintragen, bevor die Wurzel angelegt wird (z.B. ui::frontend::register_front_end_class).
    void add_class_registrar(ClassRegistrar registrar) { registrars_.push_back(std::move(registrar)); }
    // Empfänger der Eingabe-Phase; leer = das Front End (front_end().deliver_input).
    void set_input_receiver(InputReceiver receiver) { input_receiver_ = std::move(receiver); }
    // Eigener Mauszeiger der Oberfläche (ui::MouseCursor): versteckt den Systemzeiger über dem Fenster wie
    // main_wndproc 0x4021b0 (SetCursor(nullptr)); aus zeigt ihn wieder. Vorgabe aus, bis die Integration den Zeiger
    // zeichnet. Wirkt sofort bzw. beim Öffnen des Fensters.
    void set_own_cursor(bool on);
    bool own_cursor() const { return own_cursor_; }

    // Zustand und Dienste
    const CommandLine& command_line() const { return command_line_; }
    const std::string& game_dir() const { return game_dir_; }
    bool has_game_data() const { return has_game_data_; }
    const config::Settings& settings() const { return settings_; }
    const config::SettingsLocation& settings_location() const { return settings_location_; }
    // Intro-Filme überspringen: Startschalter -skipintro oder nomovies, sonst die Einstellung SkipIntro (Vorgabe an).
    bool no_movies() const { return command_line_.no_movies || settings_.skip_intro; }

    Profiler& profiler() { return profiler_; }
    files::FileSystem& files() { return files_; }
    const game_data::LocaleTable& locale() const { return locale_; }
    game_data::Language language() const { return language_; }
    platform::Window& window() { return window_; }
    render::Renderer& renderer() { return renderer_; }
    gfx::TextureRegistry& textures() { return textures_; }
    platform::AudioDevice& audio() { return audio_; }
    input::InputSampler& input() { return input_; }
    TaskKernel& kernel() { return kernel_; }
    FrameTimers& frame_timers() { return frame_timers_; }
    MsTimers& ms_timers() { return ms_timers_; }
    FrameClock& game_clock() { return game_clock_; }
    MainLoop& loop() { return loop_; }
    Startup& startup() { return startup_; }
    EngineFlowHost& flow_host() { return flow_host_; }
    game::Flow* flow() { return flow_.get(); }  // ab dem Startschritt RootStart
    EngineFrontEndHost& front_end() { return front_end_; }
    EngineMissionHost& mission_host() { return mission_host_; }
    const ui::FontSet& fonts() const { return fonts_; }
    ui::MouseCursor& cursor() { return cursor_; }
    audio::SoundSystem& sound() { return sound_; }
    bool sound_ready() const { return sound_live_.load(); }
    // Debug-Schnittstelle; nullptr ohne --script und --debug-dir.
    DebugConsole* debug_console() { return debug_.get(); }
    // Seit der Vorbereitung von Welle 9: Hintergrundmodus (--background, --headless oder RESTTA_BACKGROUND,
    // app/background.h), Anzeige (app/display_control.h, nach dem Öffnen des Fensters, sonst nullptr) und
    // Aufzeichnung bzw. Wiederholung der Eingabe (app/replay.h).
    bool background() const { return background_; }
    DisplayControl* display_control() { return display_.get(); }
    const InternalMenu* internal_menu() const { return menu_.get(); }
    ReplayControl& replay() { return replay_; }
    // Szene des laufenden Einsatzes (nullptr ohne) und ihre zuletzt gezeichnete Ansicht (Quelle der Klickziele unit:
    // und world:; nullptr vor dem ersten Bild).
    EngineMissionScene* mission_scene() { return active_scene_; }
    const world::CameraView* mission_view() const;
    // Durchlauf aller Einsätze (--sweep); nullptr ohne.
    const Sweep* sweep() const { return sweep_.get(); }
    // Logzeilen der Stufe Error seit dem Start (Debug-Konsole bzw. eigene Senke; ohne beide 0).
    uint64_t log_errors() const;

private:
    // Aufbau im Konstruktor (engine.cpp, engine_links.cpp, engine_draw.cpp).
    void link_flow_host();
    void link_draw_layers();
    void set_start_steps();
    void link_services();
    void link_front_end();
    std::unique_ptr<ui::ScreenHost> make_screens();
    void link_mission_host();
    void register_mission_classes();
    std::unique_ptr<mission::MissionScene> make_mission_scene(const mission::LevelEntry& level);
    MissionSceneServices mission_scene_services(const mission::LevelEntry& level);
    MissionSystemsServices mission_systems_services();
    void link_flow_reload();
    // Startschritt CommandLine.
    bool apply_command_line();
    void apply_replay_header(const InputLogHeader& h);
    bool choose_start_mission();
    void load_surface();
    bool load_settings();
    void read_settings_file();
    // Startfenster ohne eigene Wahl: größtes ganzes Vielfaches von 640x480 (nur dieser Lauf, gespeichert wird nichts).
    void choose_start_size();
    void set_save_root();
    void load_active_mods();  // nach set_save_root, vor der Locale
    SaveList save_list();     // Spielstände für das interne Menü
    void purge_mission_textures();
    void load_locale();
    bool open_window();
    void open_audio();
    // Tonsystem auf rate und channels einstellen (nach dem Gerät, bei der Aufnahme ohne Gerät).
    void start_sound(int rate, int channels);
    void close_audio();
    void close_graphics();
    void on_event(const platform::Event& e);
    void on_input(const FrameTime& t);
    void draw_surface_layer(const DrawTime& t);
    void draw_mod_previews(const DrawTime& t);
    ui::TextureId mod_image(std::string_view path);  // kNoTexture without the file
    void frame_outputs(const DrawTime& t);           // nach end_frame: Fotos, Videoaufnahme, Mausfang
    void frame_script(const DrawTime& t);            // Debug-Schnittstelle und Testschalter je Bild
    void draw_loading_screen(const DrawTime& t);
    void draw_fade();
    void draw_cursor();
    void draw_internal_menu();
    void draw_performance();  // present hook of the main loop
    // Ctrl+F11: true when the event is used up; the new level goes into restta.ini.
    bool performance_event(const platform::Event& e);
    void make_internal_menu();
    bool menu_allowed() const;
    bool swallow_closing_key(const platform::Event& e);
    TeleportMenu teleport_menu();
    // Teleporter for testers (app/teleport.h): from the front end or from a running mission into level.
    void teleport(const mission::LevelEntry& level, TeleportKit kit);
    void wire_mission_menu(MissionSystemsServices& ms);
    void save_settings_file();
    // app/engine_options.cpp: the options page of the front end.
    void wire_options_page(EngineFrontEndHost::Links& fe);
    void store_options(const ui::frontend::OptionsValues& v);
    void apply_volumes(const ui::ingame::MenuVolumes& v);  // heard at once, nothing stored
    bool menu_event(const platform::Event& e);
    // The menu holds the world while it is open and gives back the pause of before.
    void follow_menu_pause();
    void store_menu_changes();
    // Schaufenster (app/showcase.h): Ereignisse des echten Fensters filtern, Ende des Skripts aufschieben, Einblendung.
    void on_window_event(const platform::Event& e);
    void request_end();
    void draw_showcase_overlay();
    void sync_cheats();  // benutzte Entwicklerbefehle aus dem Log in den Hilfenzähler
    void take_shot(uint64_t frame);
    void take_shot_tick(uint64_t tick);  // --shot-tick: restta_shot_t<TICK>.png neben die Exe
    // --sweep im Startschritt CommandLine: Durchlauf anlegen, ersten Level wählen. false bei Fehler (Exit-Code 1).
    bool start_sweep();
    // --sweep in make_scene: Startzeile, Zähler in Phase E der Szene.
    void hook_sweep(EngineMissionScene& scene);
    // Zählungen des Einsatzes für die Logzeile je --shot und den Befehl stats; leer ohne gestartete Szene.
    std::string mission_stats_line(uint64_t frame) const;
    // Debug-Schnittstelle (app/debug_engine.cpp).
    void open_debug();
    void register_debug_commands();
    void debug_layers(std::vector<ui::DebugLayer>& out) const;
    std::string debug_state_text() const;
    std::string debug_stats_text() const;
    render::TextureResolver texture_resolver();

    // Reihenfolge der Mitglieder = Reihenfolge des Aufbaus (architektur.md 6), Abbau umgekehrt.
    CommandLine command_line_;
    bool background_ = false;  // vor allem anderen bestimmt (setzt RESTTA_BACKGROUND für Kindprozesse)
    std::string game_dir_;
    bool has_game_data_ = false;
    Profiler profiler_;
    files::FileSystem files_;
    mods::ModSet mods_;  // aktive Mods (mods/mod_set.h), in files_ eingehängt
    config::Settings settings_;
    config::SettingsLocation settings_location_;
    game_data::LocaleTable locale_;
    game_data::Language language_ = game_data::Language::English;
    platform::Window window_;
    render::Renderer renderer_;
    render::CanvasRenderer canvas_{renderer_};  // Zeichenfläche der Oberfläche (begin_frame je Bild)
    render::GlTextureBackend gl_textures_;      // vor textures_: das Register hält einen Zeiger darauf
    gfx::TextureRegistry textures_;
    // Lua mods outside the mission (mods/menu_scripts.h), nullptr without mods. The 3D soldiers of all mods: created
    // at the first one, the mission queues its own for the frame.
    std::unique_ptr<mods::MenuScripts> menu_scripts_;
    std::unique_ptr<SoldierPreview> preview_;
    std::span<const mods::ModDraw> preview_draws_;
    SoldierPreview::Soldiers preview_soldiers_;
    ui::FontSet fonts_;       // die vier Schriften, geladen bei "ROOT: Load Fonts"
    ui::MouseCursor cursor_;  // eigener Mauszeiger, Bilder mit den Schriften geladen
    LoadingLayer loading_;    // Ladebildschirm des Übergangs 0x3b (Rahmen und Texturen je Übergang neu)
    // Terrain des Einsatzes (render/terrain_renderer.h, w5-terrain-gl): angelegt in open_window nach Renderer::init,
    // Puffer frei in close_graphics vor Renderer::shutdown; Texturrückruf wie beim Renderer (texture_resolver).
    std::unique_ptr<render::TerrainRenderer> terrain_;
    // Szene des laufenden Einsatzes (gehört dem Einsatz-Task; setzt und löscht sich selbst), für die Logzeile je
    // --shot.
    EngineMissionScene* active_scene_ = nullptr;
    std::atomic<int> tone_frames_{0};  // vor audio_: der Ton-Thread liest es bis audio_.close()
    // Vor audio_: der Ton-Thread ruft sound_.mixer().render, solange sound_live_ gesetzt ist (bis audio_.close()).
    audio::SoundSystem sound_;
    std::atomic<bool> sound_live_{false};
    platform::AudioDevice audio_;
    input::InputSampler input_;
    TaskKernel kernel_;
    FrameTimers frame_timers_;
    MsTimers ms_timers_;
    FrameClock game_clock_;  // Spiel-Uhr, logische Zeit ab 0 (app/tick_runner.h)
    MainLoop loop_;
    EngineFlowHost flow_host_;
    std::unique_ptr<game::Flow> flow_;  // nach Kern, Zeitgebern und Uhr: die Wurzel hängt daran
    EngineFrontEndHost front_end_;
    EngineMissionHost mission_host_{front_end_};  // MissionHost für Klasse 4 (Integration Welle 5)
    // Filmausgabe des Bildschirms 0x32 (Vorbereitung Welle 7, app/movie_output.h, Umsetzung w7-film); nach Texturen
    // und Ton angelegt, vor ihnen abgebaut.
    std::unique_ptr<EngineMovieOutput> movies_;
    std::vector<ClassRegistrar> registrars_;
    InputReceiver input_receiver_;
    Startup startup_;
    // Sniper scope: no cursor, the motion of the mouse stays in the window.
    void set_mouse_captured(bool on);
    void apply_mouse_capture();  // the F10 menu sets the mouse free
    bool mouse_captured_ = false;
    bool own_cursor_ = false;
    bool start_mission_ = false;  // --mission gültig: Wurzel ohne Front End (Startschritt CommandLine)
    bool purge_pending_ = false;  // Szene eines Einsatzes abgebaut: Texturen beim nächsten GraphicsReload frei
    // sprites/effects/fadeblank.ppm, beim ersten Zeichnen bzw. bei GraphicsReload angemeldet
    render::TextureId fade_texture_ = render::kNoTexture;
    // Debug-Schnittstelle: Bildschirmverwaltung des Front-End-Tasks (gehört dem Task; vergessen über
    // ScreenManager::set_on_destroy) und die Konsole selbst (nur mit Schalter).
    ui::ScreenManager* screens_ = nullptr;
    // --sweep (Welle 7): Durchlauf und, ohne Debug-Konsole, eigene Logsenke für die Fehlerzählung (vor debug_: die
    // Konsole wird zuerst abgebaut und gibt dabei die Senke frei).
    std::unique_ptr<Sweep> sweep_;
    LogErrorCounter log_errors_;
    bool own_log_sink_ = false;
    std::unique_ptr<RouteStates> route_states_;  // autopilot, created with the first route_state
    std::unique_ptr<DebugConsole> debug_;
    // Vorbereitung Welle 9: Wiederholung vor dem Fenster (liest --replay im Startschritt CommandLine), Anzeige nach dem
    // Fenster angelegt, vor ihm abgebaut (close_graphics).
    ReplayControl replay_;
    std::unique_ptr<DisplayControl> display_;
    // Internes Menü (Handbuch 37, app/internal_menu.h): Taste MenuKey (F10), nur in einem Lauf mit Fenster und ohne
    // Automatik.
    std::unique_ptr<InternalMenu> menu_;
    PerformanceDisplay performance_;
    std::optional<std::pair<const mission::LevelEntry*, TeleportKit>>
        jump_;                                            // chosen in the menu, done after it closed
    std::optional<MissionPlatoon> teleport_platoon_;      // squad of the jump, also for a restart
    platform::Key closing_key_ = platform::Key::Unknown;  // closed the menu: nothing of it reaches the game
    bool menu_paused_before_ = false;                     // Zustand von loop_.world_paused() beim Öffnen
    uint64_t last_shot_tick_ = 0;                         // --shot-tick: zuletzt aufgenommener Tick
    // Hilfen des Laufs (app/help_counter.h) und Schaufenster (app/showcase.h, nur mit -showcase).
    HelpCounter helps_;
    std::unique_ptr<Showcase> showcase_;
    double record_tempo() const;  // logic ticks per video frame (-showcase-tempo)
    std::unique_ptr<Recorder> recorder_;
    std::string video_step_;  // Befehl "step": Einblendung der Aufnahme  // nur mit -showcase-record (app/recorder.h)
};

}  // namespace restta::app
